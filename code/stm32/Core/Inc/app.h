/* app.h — application : relie la logique du jeu au matériel (TFT, 7 segments, bouton, accéléromètre, liaison USB). */
#ifndef APP_H
#define APP_H

void app_init(void);          /* à appeler une fois, après l'initialisation CubeMX */
void app_loop(void);          /* à appeler en boucle (while(1) de main) */
void app_systick_1ms(void);   /* à appeler depuis SysTick_Handler */

#endif
