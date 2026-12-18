/* imu.c — lecture de l'ISM330DHCX (WHO_AM_I = 0x6B) sur I2C2, ou I2C1 à défaut ; adresse 0x6A ou 0x6B. */
#include "imu.h"
#include "escape_logic.h"
#include "pins.h"

extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;

#define REG_WHO_AM_I  0x0F
#define REG_CTRL1_XL  0x10
#define REG_CTRL3_C   0x12
#define REG_OUTX_L_A  0x28

static I2C_HandleTypeDef *bus;
static uint16_t addr;
static int16_t raw[3];

static int rd(uint8_t reg, uint8_t *buf, uint16_t n)
{
    return HAL_I2C_Mem_Read(bus, addr, reg, I2C_MEMADD_SIZE_8BIT, buf, n, 20) == HAL_OK;
}

static int wr(uint8_t reg, uint8_t v)
{
    return HAL_I2C_Mem_Write(bus, addr, reg, I2C_MEMADD_SIZE_8BIT, &v, 1, 20) == HAL_OK;
}

int imu_init(void)
{
    I2C_HandleTypeDef *buses[2] = { &hi2c2, &hi2c1 };
    static const uint16_t addrs[2] = { 0x6B << 1, 0x6A << 1 };
    int b, a;
    uint8_t id = 0;

    for (b = 0; b < 2; b++) {
        for (a = 0; a < 2; a++) {
            bus = buses[b]; addr = addrs[a];
            if (rd(REG_WHO_AM_I, &id, 1) && id == 0x6B) {
                wr(REG_CTRL3_C, 0x44);    /* BDU + incrément automatique d'adresse */
                wr(REG_CTRL1_XL, 0x40);   /* accéléromètre 104 Hz, ±2 g */
                return 1;
            }
        }
    }
    bus = 0;
    return 0;
}

int imu_tilt_deg(int *deg)
{
    uint8_t b[6];
    int i;
    float a, c, ang;
    if (!bus || !rd(REG_OUTX_L_A, b, 6)) return 0;
    for (i = 0; i < 3; i++) raw[i] = (int16_t)((b[2 * i + 1] << 8) | b[2 * i]);
    a = (float)raw[TILT_AXIS_A];
    c = (float)raw[TILT_AXIS_B];
    if (c < 0) c = -c;          /* carte posée dans un sens ou retournée : à plat, l'angle vaut 0 dans les deux cas */
    ang = atan2_approx(a, c) * 57.29578f * (float)TILT_SIGN;
    *deg = (int)(ang < 0 ? ang - 0.5f : ang + 0.5f);
    return 1;
}

void imu_raw(int *ax, int *ay, int *az)
{
    *ax = raw[0]; *ay = raw[1]; *az = raw[2];
}
