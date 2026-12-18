/* ui.c — écrans du TFT : les trois morceaux (veille et fin) et les trames à décoder (appel 808). */
#include "ui.h"
#include "gfx.h"
#include "escape_config.h"
#include <stdio.h>
#include <string.h>

static void piece_text(int stage, char *out, size_t cap)
{
    if (stage == 1) snprintf(out, cap, "%s", COORD_PIECE1);
    else if (stage == 2) snprintf(out, cap, "%s %s", COORD_PIECE2A, COORD_PIECE2B);
    else snprintf(out, cap, "%s", COORD_PIECE3);
}

static void masked(int stage, char *out, size_t cap)
{
    size_t i;
    piece_text(stage, out, cap);
    for (i = 0; out[i]; i++) if (out[i] != ' ') out[i] = '.';
}

int ui_animated(const Game *g)
{
    return g->active == FRAME_STAGE || game_all_done(g);
}

static void screen_idle(const Game *g)
{
    int i;
    char b[24], l[8];
    gfx_text_center(6, "RESEAU CIRQUE", C_CYAN, 1);
    gfx_rect(8, 18, 112, 1, C_GREY);
    for (i = 1; i <= GAME_STAGES; i++) {
        int y = 30 + (i - 1) * 32;
        if (g->done[i - 1]) piece_text(i, b, sizeof b); else masked(i, b, sizeof b);
        snprintf(l, sizeof l, "%d", i);
        gfx_frame(4, y - 2, 18, 20, g->done[i - 1] ? C_GREEN : C_GREY);
        gfx_text(10, y + 3, l, g->done[i - 1] ? C_GREEN : C_GREY, 1);
        gfx_text(28, y, b, g->done[i - 1] ? C_WHITE : C_GREY, 2);
    }
    if (!game_all_done(g)) {          /* à la fin, seuls les trois morceaux restent : aucun indice sur leur sens */
        gfx_text_center(136, "EN VEILLE", C_GREY, 1);
        gfx_text_center(148, "ECOUTE LE RESEAU", C_GREY, 1);
    }
}

/* barre « validation » : elle se vide pendant les 2 secondes qui suivent le dernier appui ; à zéro la boîte vérifie */
static void press_bar(const Game *g, int y, int h)
{
    int w;
    if (g->press_t <= 0) return;
    w = (98 * g->press_t) / PRESS_IDLE_MS;
    gfx_frame(14, y, 100, h, C_GREY);
    gfx_rect(15, y + 1, w, h - 2, C_YELLOW);
}

static void screen_stage1(const Game *g)
{
    char b[24];
    uint32_t r = g->t_ms / 100u * 2654435761u + 12345u;
    int i;
    for (i = 0; i < 140; i++) {   /* neige verte */
        r = r * 1664525u + 1013904223u;
        gfx_rect((int)((r >> 8) % GFX_W), (int)((r >> 18) % GFX_H), 2, 2, RGB565(0, 50 + (r & 63), 0));
    }
    gfx_rect(4, 8, 120, 144, C_BLACK);
    gfx_frame(4, 8, 120, 144, C_GREEN);
    gfx_text_center(16, "SIGNAL BROUILLE", C_YELLOW, 1);
    gfx_text_center(30, "ECOUTE LE RESEAU", RGB565(153, 255, 221), 1);
    gfx_text_center(52, "VOS APPUIS", C_GREY, 1);
    snprintf(b, sizeof b, "%u", g->presses);
    gfx_text_center(66, b, C_WHITE, 5);
    press_bar(g, 108, 10);
    if (g->press_t > 0) gfx_text_center(132, "VERIFICATION...", C_GREY, 1);
}

void ui_draw(const Game *g)
{
    gfx_clear(C_BLACK);
    if (g->active == FRAME_STAGE) screen_stage1(g);
    else screen_idle(g);

    if (g->msg[0]) {
        int err = !strcmp(g->msg, "ERREUR");
        char b[24];
        gfx_rect(8, 44, 112, g->locked ? 62 : 28, C_BLACK);
        gfx_frame(8, 44, 112, g->locked ? 62 : 28, err ? C_RED : C_GREEN);
        gfx_text_center(strlen(g->msg) > 8 ? 56 : 52, g->msg, err ? C_RED : C_GREEN, strlen(g->msg) > 8 ? 1 : 2);
        if (g->locked && g->active) {
            piece_text(g->active, b, sizeof b);
            gfx_text_center(80, b, C_WHITE, 2);
        }
    }
}
