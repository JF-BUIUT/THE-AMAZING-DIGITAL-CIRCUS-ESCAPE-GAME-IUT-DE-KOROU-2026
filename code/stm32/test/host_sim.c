/* host_sim.c — la logique du firmware, compilée sur PC, qui parle le même protocole que la carte sur stdin/stdout.
 * Sert à tester le pont MQTT et la page du PC réseau sans matériel.
 *   gcc -I../Core/Inc host_sim.c ../Core/Src/escape_logic.c -o host_sim
 *   (entrées en plus de celles de la carte : « C press » simule un appui sur USER)
 */
#include "escape_logic.h"
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void emit(const char *sub, const char *p) { printf("T %s %s\n", sub, p); fflush(stdout); }
static long ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000L + t.tv_nsec / 1000000L; }

int main(void)
{
    Game g;
    char line[128];
    size_t n = 0;
    long last = ms(), hb = ms();
    int tilt = 0;

    game_init(&g, emit, (uint32_t)time(NULL));
    for (;;) {
        struct pollfd pf = { 0, POLLIN, 0 };
        if (poll(&pf, 1, 50) > 0 && (pf.revents & POLLIN)) {
            char c;
            ssize_t r = read(0, &c, 1);
            if (r <= 0) return 0;
            if (c == '\n' || c == '\r') {
                line[n] = 0;
                if (n > 2 && line[0] == 'C' && line[1] == ' ') {
                    char *cmd = line + 2;
                    if (!strcmp(cmd, "press")) game_press(&g);
                    else if (!strncmp(cmd, "tilt ", 5)) tilt = strcmp(cmd + 5, "auto") ? atoi(cmd + 5) : 0;
                    else if (!game_command(&g, cmd)) emit("evenement", "commande_inconnue");
                }
                n = 0;
            } else if (n < sizeof line - 1) line[n++] = c;
        }
        if (ms() - last >= 50) { game_tick(&g, (uint32_t)(ms() - last), tilt); last = ms(); }
        if (ms() - hb >= 5000) { printf("H\n"); fflush(stdout); hb = ms(); }
    }
}
