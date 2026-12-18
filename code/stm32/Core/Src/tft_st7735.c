/* tft_st7735.c — ST7735 1,8" 128x160 en SPI logiciel (mode 0, bit à bit sur les broches de pins.h). */
#include "tft_st7735.h"
#include "gfx.h"
#include "pins.h"

static void out_init(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = pin;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(port, &g);
}

static inline void tx8(uint8_t v)
{
    uint8_t m;
    for (m = 0x80; m; m >>= 1) {
        if (v & m) PIN_HI(TFT_MOSI); else PIN_LO(TFT_MOSI);
        PIN_HI(TFT_SCK);
        PIN_LO(TFT_SCK);
    }
}

static void cmd(uint8_t c)
{
    PIN_LO(TFT_DC); PIN_LO(TFT_CS);
    tx8(c);
    PIN_HI(TFT_CS);
}

static void data(const uint8_t *d, int n)
{
    PIN_HI(TFT_DC); PIN_LO(TFT_CS);
    while (n--) tx8(*d++);
    PIN_HI(TFT_CS);
}

static void cmd_d(uint8_t c, const uint8_t *d, int n)
{
    cmd(c);
    if (n) data(d, n);
}

void tft_init(void)
{
    static const uint8_t frm[] = { 0x01, 0x2C, 0x2D };
    static const uint8_t frm3[] = { 0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D };
    static const uint8_t pw1[] = { 0xA2, 0x02, 0x84 }, pw3[] = { 0x0A, 0x00 }, pw4[] = { 0x8A, 0x2A }, pw5[] = { 0x8A, 0xEE };
    static const uint8_t gam_p[] = { 0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D, 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10 };
    static const uint8_t gam_n[] = { 0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D, 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10 };
    uint8_t v;

    out_init(TFT_SCK); out_init(TFT_MOSI); out_init(TFT_CS); out_init(TFT_DC);
    PIN_LO(TFT_SCK); PIN_HI(TFT_CS);
#if TFT_RES_USED
    out_init(TFT_RES);
    PIN_HI(TFT_RES); HAL_Delay(10); PIN_LO(TFT_RES); HAL_Delay(20); PIN_HI(TFT_RES); HAL_Delay(120);
#endif
    cmd(0x01); HAL_Delay(150);                /* SWRESET */
    cmd(0x11); HAL_Delay(150);                /* SLPOUT */
    cmd_d(0xB1, frm, 3); cmd_d(0xB2, frm, 3); cmd_d(0xB3, frm3, 6);
    v = 0x07; cmd_d(0xB4, &v, 1);             /* INVCTR */
    cmd_d(0xC0, pw1, 3);
    v = 0xC5; cmd_d(0xC1, &v, 1);
    cmd_d(0xC2, pw3, 2); cmd_d(0xC3, pw4, 2); cmd_d(0xC4, pw5, 2);
    v = 0x0E; cmd_d(0xC5, &v, 1);             /* VMCTR1 */
#if TFT_INVERT
    cmd(0x21);
#else
    cmd(0x20);
#endif
    v = TFT_MADCTL; cmd_d(0x36, &v, 1);
    v = 0x05; cmd_d(0x3A, &v, 1);             /* 16 bits par pixel */
    cmd_d(0xE0, gam_p, 16); cmd_d(0xE1, gam_n, 16);
    cmd(0x13); HAL_Delay(10);                 /* NORON */
    cmd(0x29); HAL_Delay(100);                /* DISPON */
}

static void window(void)
{
    uint8_t ca[4] = { 0, TFT_COL_OFFSET, 0, (uint8_t)(TFT_COL_OFFSET + GFX_W - 1) };
    uint8_t ra[4] = { 0, TFT_ROW_OFFSET, 0, (uint8_t)(TFT_ROW_OFFSET + GFX_H - 1) };
    cmd_d(0x2A, ca, 4);
    cmd_d(0x2B, ra, 4);
    cmd(0x2C);                                /* RAMWR : les octets suivants sont des pixels */
    PIN_HI(TFT_DC); PIN_LO(TFT_CS);
}

void tft_flush(const uint16_t *fb)
{
    int i;
    window();
    for (i = 0; i < GFX_W * GFX_H; i++) {
        tx8((uint8_t)(fb[i] >> 8));
        tx8((uint8_t)fb[i]);
    }
    PIN_HI(TFT_CS);
}

void tft_fill(uint16_t color)
{
    int i;
    window();
    for (i = 0; i < GFX_W * GFX_H; i++) {
        tx8((uint8_t)(color >> 8));
        tx8((uint8_t)color);
    }
    PIN_HI(TFT_CS);
}
