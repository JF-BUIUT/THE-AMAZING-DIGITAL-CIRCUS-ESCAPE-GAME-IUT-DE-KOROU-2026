/* serial_link.h — liaison USB (port série virtuel du ST-LINK, USART1 115200) vers le PC qui relaie en MQTT.
 *   STM32 -> PC :  "T <sous-topic> <message>\n"   (ex. T signal NTA0MTU...)   et   "H\n" (signe de vie)
 *   PC -> STM32 :  "C <commande>\n"                (ex. C etape1, C reset, C gagner, C test, C tilt 15)
 */
#ifndef SERIAL_LINK_H
#define SERIAL_LINK_H

#include <stddef.h>

void serial_init(void);
void serial_send(const char *s);                 /* envoi bloquant */
int  serial_getline(char *buf, size_t cap);      /* 1 si une ligne complète est disponible (sans fin de ligne) */

#endif
