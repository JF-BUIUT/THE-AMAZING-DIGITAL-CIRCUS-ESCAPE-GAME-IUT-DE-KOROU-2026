/* app.c — « Intrusion sur le réseau du chapiteau » : boucle principale de la boîte STM32. */
#include "app.h"
#include "main.h"
#include "escape_logic.h"
#include "gfx.h"
#include "ui.h"
#include "tft_st7735.h"
#include "imu.h"
#include "serial_link.h"
#include "pins.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Game G;
static int imu_ok;
static int manual_tilt_on, manual_tilt;
static GPIO_PinState btn_idle;

static int ext_pressed(void) { return HAL_GPIO_ReadPin(EXT_BTN_PORT, EXT_BTN_PIN) == GPIO_PIN_RESET; }

static void ext_init(void)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = EXT_BTN_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(EXT_BTN_PORT, &g);
}

static void emit_serial(const char *sub, const char *payload)
{
    char b[200];
    snprintf(b, sizeof b, "T %s %s\n", sub, payload);
    serial_send(b);
}

static void clocks_on(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE(); __HAL_RCC_GPIOB_CLK_ENABLE(); __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE(); __HAL_RCC_GPIOE_CLK_ENABLE(); __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE(); __HAL_RCC_GPIOH_CLK_ENABLE();
#ifdef __HAL_RCC_GPIOI_CLK_ENABLE
    __HAL_RCC_GPIOI_CLK_ENABLE();
#endif
}

static void redraw(void)
{
    ui_draw(&G);
    tft_flush(gfx_fb);
    G.dirty = 0;
}

/* Test matériel : commande « test » */
static void selftest(void)
{
    static const uint16_t cols[4] = { RGB565(255, 0, 0), RGB565(0, 255, 0), RGB565(0, 0, 255), RGB565(255, 255, 255) };
    char b[120];
    int i, ax, ay, az, deg = 0, ok;

    for (i = 0; i < 4; i++) { tft_fill(cols[i]); HAL_Delay(700); }
    ok = imu_ok && imu_tilt_deg(&deg);
    imu_raw(&ax, &ay, &az);
    snprintf(b, sizeof b, "imu=%s ax=%d ay=%d az=%d angle=%d bouton=%d externe=%d", ok ? "ok" : "ABSENT", ax, ay, az, deg,
             HAL_GPIO_ReadPin(USER_BTN_PORT, USER_BTN_PIN) != btn_idle, ext_pressed());
    emit_serial("test", b);
    redraw();
}

static void handle_line(char *line)
{
    char *c;
    if (line[0] != 'C' || line[1] != ' ') return;
    c = line + 2;
    if (game_command(&G, c)) return;
    if (!strcmp(c, "test")) { selftest(); return; }
    if (!strncmp(c, "tilt ", 5)) {            /* simulation de l'inclinaison depuis le PC : « tilt 15 » ou « tilt auto » */
        if (!strcmp(c + 5, "auto")) manual_tilt_on = 0;
        else { manual_tilt_on = 1; manual_tilt = atoi(c + 5); }
        return;
    }
    emit_serial("evenement", "commande_inconnue");
}

static void poll_button(uint32_t now)
{
    static uint32_t t_change;
    static uint8_t last_raw, stable;
    uint8_t raw = (HAL_GPIO_ReadPin(USER_BTN_PORT, USER_BTN_PIN) != btn_idle)      /* bouton bleu de la carte */
                  || ext_pressed();                                                  /* ou bouton externe sur D2 */
    if (raw != last_raw) { last_raw = raw; t_change = now; }
    if ((now - t_change) >= 30 && raw != stable) {
        stable = raw;
        if (stable) game_press(&G);
    }
}

void app_init(void)
{
    clocks_on();
    ext_init();
    serial_init();
    tft_init();
    imu_ok = imu_init();
    btn_idle = HAL_GPIO_ReadPin(USER_BTN_PORT, USER_BTN_PIN);   /* niveau au repos (la carte doit démarrer bouton relâché) */
    game_init(&G, emit_serial, HAL_GetTick() ^ HAL_GetUIDw0() ^ (HAL_GetUIDw1() << 7));
    emit_serial("evenement", imu_ok ? "imu_ok" : "imu_absent");
    redraw();
}

void app_loop(void)
{
    static uint32_t last_tick, last_draw, last_hb, last_led;
    uint32_t now = HAL_GetTick();
    char line[100];

    while (serial_getline(line, sizeof line)) handle_line(line);
    poll_button(now);

    if (now - last_tick >= 50) {
        int tilt = 0;
        uint32_t dt = now - last_tick;
        last_tick = now;
        if (manual_tilt_on) tilt = manual_tilt;
        else if (imu_ok) { if (!imu_tilt_deg(&tilt)) tilt = 0; }
        game_tick(&G, dt, tilt);
    }

    if ((now - last_draw) >= 100 && (G.dirty || ui_animated(&G))) {
        last_draw = now;
        redraw();
    }

    if (now - last_hb >= 5000) { last_hb = now; serial_send("H\n"); }                       /* signe de vie pour le pont */
    if (now - last_led >= 500) { last_led = now; HAL_GPIO_TogglePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin); }  /* LED verte : la boucle tourne */
}

void app_systick_1ms(void)
{
}
