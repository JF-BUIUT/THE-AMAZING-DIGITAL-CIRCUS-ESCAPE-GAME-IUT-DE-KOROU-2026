/* Rend les écrans du TFT en images PPM (sur PC) :  gcc -I../Core/Inc render.c ../Core/Src/{ui,gfx,escape_logic}.c -o render && ./render dossier */
#include "ui.h"
#include "gfx.h"
#include "escape_config.h"
#include <stdio.h>
#include <stdlib.h>
static void emit(const char *a, const char *b) { (void)a; (void)b; }
static void save(const char *dir, const char *name)
{
    char p[300]; FILE *f; int x, y;
    snprintf(p, sizeof p, "%s/%s.ppm", dir, name);
    f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", GFX_W * 3, GFX_H * 3);
    for (y = 0; y < GFX_H * 3; y++) for (x = 0; x < GFX_W * 3; x++) {
        uint16_t c = gfx_fb[(y / 3) * GFX_W + x / 3];
        fputc((c >> 8) & 0xF8, f); fputc((c >> 3) & 0xFC, f); fputc((c << 3) & 0xF8, f);
    }
    fclose(f);
}
static void run(Game *g, int ms, int tilt) { for (int t = 0; t < ms; t += 100) game_tick(g, 100, tilt); }
int main(int argc, char **argv)
{
    const char *d = argc > 1 ? argv[1] : "."; Game g;
    game_init(&g, emit, 4242);
    ui_draw(&g); save(d, "1_veille");
    game_arm(&g, 1); ui_draw(&g); save(d, "2_apres_606");
    game_arm(&g, 2); ui_draw(&g); save(d, "3_apres_707");
    game_arm(&g, 3); run(&g, 300, 0); game_press(&g); game_press(&g); ui_draw(&g); save(d, "4_trames_808");
    g.presses = g.ack; g.press_t = PRESS_IDLE_MS; run(&g, 2100, 0); ui_draw(&g); save(d, "5_ack_ok");
    run(&g, 2500, 0); ui_draw(&g); save(d, "6_final");
    return 0;
}
