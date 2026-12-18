/* pins.h — brochage de l'écran TFT. C'EST LE SEUL FICHIER À ADAPTER AU CÂBLAGE.
 *
 * Toutes les broches ci-dessous sont sur le connecteur Arduino de la carte B-U585I-IOT02A, et ne servent à rien d'autre
 * dans le projet CubeMX. Correspondance broche MCU -> repère Arduino (d'après la description de la carte dans Zephyr,
 * qui reprend le schéma de ST ; à recouper avec le tableau « Arduino Uno V3 connectors » de l'UM2839) :
 *   TFT : SCK PE13=D13, MOSI PE15=D11, CS PE12=D10, DC PE14=D12, RES PE7=D4
 */
#ifndef PINS_H
#define PINS_H

#include "main.h"

typedef struct { GPIO_TypeDef *port; uint16_t pin; } PinDef;

/* Écriture rapide d'une broche (registre BSRR) : 2 niveaux de macro pour développer les paires (port, broche). */
#define PIN_HI(p)  PIN_HI_(p)
#define PIN_LO(p)  PIN_LO_(p)
#define PIN_HI_(port, pin)  ((port)->BSRR = (uint32_t)(pin))
#define PIN_LO_(port, pin)  ((port)->BSRR = (uint32_t)(pin) << 16)

/* ------------------------------------------------------------------ TFT ST7735 (SPI logiciel, 4 fils) */
#define TFT_SCK    GPIOE, GPIO_PIN_13   /* module : SCL */
#define TFT_MOSI   GPIOE, GPIO_PIN_15   /* module : SDA */
#define TFT_CS     GPIOE, GPIO_PIN_12   /* module : CS (celui de l'écran, pas celui de la carte SD) */
#define TFT_DC     GPIOE, GPIO_PIN_14   /* module : RS/DC */
/* RES : on peut le relier directement au 3,3 V (le logiciel envoie une commande de reset). Pour le piloter : TFT_RES_USED 1. */
#define TFT_RES_USED  1
#define TFT_RES    GPIOE, GPIO_PIN_7    /* module : RES, sur D4 */

/* Réglages de l'écran */
#define TFT_MADCTL      0xC8    /* orientation + ordre des couleurs. Rouge et bleu inversés : essayer 0xC0 */
#define TFT_INVERT      0       /* 1 si les couleurs sont inversées (fond blanc au lieu de noir) */
#define TFT_COL_OFFSET  0       /* certains modules 1,8" demandent un décalage (2 / 1 ou 2 / 3) */
#define TFT_ROW_OFFSET  0

/* ------------------------------------------------------------------ bouton et accéléromètre */
#define USER_BTN_PORT  USER_Button_GPIO_Port    /* PC13, bouton bleu de la carte (déjà défini par CubeMX) */
#define USER_BTN_PIN   USER_Button_Pin

/* Bouton externe (poussoir 4 pattes) : une patte sur D2, la patte en diagonale sur GND. Rappel interne vers le 3,3 V :
 * appuyé = niveau bas. Rien de branché = jamais appuyé. */
#define EXT_BTN_PORT   GPIOD
#define EXT_BTN_PIN    GPIO_PIN_15              /* D2 */

/* Axe d'inclinaison : angle = atan2(ax, az). Si l'angle réagit dans le mauvais sens ou sur le mauvais côté,
 * changer TILT_AXIS_A / TILT_AXIS_B (0 = x, 1 = y, 2 = z) et TILT_SIGN (+1 ou -1). */
#define TILT_AXIS_A    0
#define TILT_AXIS_B    2
#define TILT_SIGN      (+1)

#endif
