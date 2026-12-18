/* tft_st7735.h — pilote de l'écran ST7735 (SPI logiciel). */
#ifndef TFT_ST7735_H
#define TFT_ST7735_H

#include <stdint.h>

void tft_init(void);
void tft_flush(const uint16_t *fb);   /* envoie tout le tampon 128x160 (RGB565) à l'écran */
void tft_fill(uint16_t color);        /* remplit l'écran d'une couleur (test) */

#endif
