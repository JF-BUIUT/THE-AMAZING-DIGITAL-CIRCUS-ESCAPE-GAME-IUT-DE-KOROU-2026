/* gfx.h — petit moteur graphique 128x160 en mémoire (RGB565), indépendant du matériel. */
#ifndef GFX_MODULE_H
#define GFX_MODULE_H

#include <stdint.h>

#define GFX_W 128
#define GFX_H 160
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

#define C_BLACK  RGB565(0, 0, 0)
#define C_WHITE  RGB565(255, 255, 255)
#define C_GREY   RGB565(120, 130, 140)
#define C_GREEN  RGB565(57, 229, 140)
#define C_YELLOW RGB565(255, 194, 51)
#define C_RED    RGB565(255, 92, 92)
#define C_CYAN   RGB565(76, 195, 255)

extern uint16_t gfx_fb[GFX_W * GFX_H];

void gfx_clear(uint16_t c);
void gfx_pixel(int x, int y, uint16_t c);
void gfx_rect(int x, int y, int w, int h, uint16_t c);        /* rectangle plein */
void gfx_frame(int x, int y, int w, int h, uint16_t c);       /* contour 1 pixel */
void gfx_text(int x, int y, const char *s, uint16_t c, int scale);
int  gfx_text_w(const char *s, int scale);
void gfx_text_center(int y, const char *s, uint16_t c, int scale);
void gfx_text_right(int xr, int y, const char *s, uint16_t c, int scale);

#endif
