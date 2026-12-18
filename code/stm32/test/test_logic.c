/* Tests de la logique sur PC :  gcc -Wall -I../Core/Inc test_logic.c ../Core/Src/escape_logic.c -o t && ./t */
#include "escape_logic.h"
#include "escape_config.h"
#include <stdio.h>
#include <string.h>

static int n_check, n_fail, n_signal, part3;
static char jrn[8000];
#define CHECK(c) do { n_check++; if (!(c)) { n_fail++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

static void emit(const char *sub, const char *p)
{
    char want[160], pre[40];
    if (strlen(jrn) + strlen(p) + 40 < sizeof jrn) { strcat(jrn, sub); strcat(jrn, " "); strcat(jrn, p); strcat(jrn, "|"); }
    if (!strcmp(sub, "signal")) {
        int a;
        n_signal++;
        for (a = ACK_MIN; a <= ACK_MAX; a++) {
            snprintf(pre, sizeof pre, "ACK=%d", a);
            frame_encode(pre, want, sizeof want);
            if (!strcmp(want, p)) part3++;
        }
    }
}
static int has(const char *s) { return strstr(jrn, s) != NULL; }
static void run(Game *g, int ms) { for (int t = 0; t < ms; t += 100) game_tick(g, 100, 0); }
static void presses(Game *g, int k) { while (k--) game_press(g); run(g, PRESS_IDLE_MS + 200); }

int main(void)
{
    for (int seed = 1; seed <= 200; seed++) {
        Game g;
        jrn[0] = 0; n_signal = part3 = 0;
        game_init(&g, emit, (uint32_t)seed);
        CHECK(!g.done[0] && !g.done[1] && !g.done[2] && !g.active);
        game_press(&g); CHECK(g.presses == 0);

        /* 606 : le morceau s'affiche aussitôt, aucune trame */
        game_command(&g, "etape1"); CHECK(g.done[0] && !g.active && has("evenement etape1_ok"));
        run(&g, 5000); CHECK(n_signal == 0);
        game_command(&g, "etape2"); CHECK(g.done[1] && !g.active && has("evenement etape2_ok"));
        CHECK(!game_all_done(&g));

        /* 808 : trames puis appuis */
        game_command(&g, "etape3"); CHECK(g.active == 3 && !g.done[2] && has("etat etape3"));
        run(&g, 1000); CHECK(n_signal == 1 && part3 == 1);
        presses(&g, g.ack + 1); CHECK(!g.done[2] && has("evenement erreur") && g.presses == 0);
        presses(&g, g.ack); CHECK(g.locked && has("evenement etape3_ok"));
        run(&g, 2500); CHECK(game_all_done(&g) && has("etat termine") && has("evenement epreuve_terminee"));
        game_command(&g, "reset"); CHECK(!g.done[0] && !g.done[2] && !g.active);

        /* secours du maître du jeu */
        game_command(&g, "gagner"); game_command(&g, "gagner"); CHECK(g.done[0] && g.done[1] && !g.done[2]);
        game_command(&g, "gagner"); CHECK(game_all_done(&g));
    }
    printf("%d verifications, %d echec(s)\n", n_check, n_fail);
    return n_fail != 0;
}
