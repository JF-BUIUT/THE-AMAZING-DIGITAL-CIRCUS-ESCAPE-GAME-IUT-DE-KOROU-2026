/* ui.h — dessin des écrans du TFT à partir de l'état du jeu (aucune dépendance matérielle). */
#ifndef UI_H
#define UI_H

#include "escape_logic.h"

/* Dessine l'écran complet dans gfx_fb. */
void ui_draw(const Game *g);

/* 1 si l'écran change tout seul (animation) : il faut alors le redessiner régulièrement. */
int ui_animated(const Game *g);

#endif
