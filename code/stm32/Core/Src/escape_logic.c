/* escape_logic.c — logique de l'épreuve (C pur). Voir escape_logic.h. */
#include "escape_logic.h"
#include "escape_config.h"
#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------------- outils */

size_t frame_encode(const char *text, char *out, size_t cap)
{
    static const char H[] = "0123456789abcdef";
    static const char B[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    unsigned char hex[96];
    size_t n = strlen(text), hn = 0, o = 0, i;

    if (n > 46) n = 46;
    for (i = 0; i < n; i++) {
        hex[hn++] = (unsigned char)H[(unsigned char)text[i] >> 4];
        hex[hn++] = (unsigned char)H[(unsigned char)text[i] & 15];
    }
    if (cap < 4 * ((hn + 2) / 3) + 1) { if (cap) out[0] = 0; return 0; }
    for (i = 0; i < hn; i += 3) {
        uint32_t v = (uint32_t)hex[i] << 16;
        if (i + 1 < hn) v |= (uint32_t)hex[i + 1] << 8;
        if (i + 2 < hn) v |= hex[i + 2];
        out[o++] = B[(v >> 18) & 63];
        out[o++] = B[(v >> 12) & 63];
        out[o++] = (i + 1 < hn) ? B[(v >> 6) & 63] : '=';
        out[o++] = (i + 2 < hn) ? B[v & 63] : '=';
    }
    out[o] = 0;
    return o;
}

int parity_bit7(unsigned c)
{
    unsigned n = 0, i;
    for (i = 0; i < 7; i++) n += (c >> i) & 1u;
    return (int)(n & 1u);   /* 1 si le nombre de bits à 1 est impair : le bit de parité complète à un total pair */
}

int rssi_from_tilt(int deg)
{
    if (deg < -45) deg = -45;
    if (deg > 45) deg = 45;
    return -90 + ((deg + 45) * 8) / 10;   /* -45° -> -90 dBm, +15° -> -42 dBm, +45° -> -18 dBm */
}

static float atan_unit(float z)   /* |z| <= 1 */
{
    float a = z < 0 ? -z : z;
    return z * (0.7853982f + 0.273f * (1.0f - a));
}

float atan2_approx(float y, float x)
{
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, a;
    if (ax == 0 && ay == 0) return 0;
    a = (ax >= ay) ? atan_unit(ay / ax) : 1.5707963f - atan_unit(ax / ay);
    if (x < 0) a = 3.1415927f - a;
    if (y < 0) a = -a;
    return a;
}

static uint32_t rnd(Game *g)
{
    uint32_t x = g->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    if (x == 0) x = 0x2545F491u;
    g->rng = x;
    return x;
}

static void ev(Game *g, const char *sub, const char *p) { if (g->emit) g->emit(sub, p); }

static void ev_stage(Game *g, int s, const char *suffix)
{
    char b[24];
    snprintf(b, sizeof b, "etape%d_%s", s, suffix);
    ev(g, "evenement", b);
}

static void send_text(Game *g, const char *sub, const char *text)
{
    char b[160];
    if (frame_encode(text, b, sizeof b)) ev(g, sub, b);
}

static void set_msg(Game *g, const char *m, int ms)
{
    snprintf(g->msg, sizeof g->msg, "%s", m);
    g->msg_t = (int16_t)ms;
    g->dirty = 1;
}

/* --------------------------------------------------------------- cycle de vie */

void game_init(Game *g, game_emit_fn emit, uint32_t seed)
{
    memset(g, 0, sizeof *g);
    g->emit = emit;
    g->rng = seed ? seed : 0x1badf00du;
    game_reset(g);
}

void game_reset(Game *g)
{
    game_emit_fn e = g->emit;
    uint32_t r = g->rng, t = g->t_ms;
    memset(g, 0, sizeof *g);
    g->emit = e; g->rng = r; g->t_ms = t;
    g->dirty = 1;
    ev(g, "etat", "attente");
}

int game_all_done(const Game *g)
{
    return g->done[0] && g->done[1] && g->done[2];
}

/* seule l'épreuve des trames (808) se joue : les lieux 606 et 707 donnent leur morceau dès que le code est bon */
static void start_stage(Game *g, int s)
{
    g->active = (uint8_t)s;
    g->locked = 0; g->presses = 0; g->press_t = 0;
    g->msg[0] = 0; g->msg_t = 0; g->finish_t = 0; g->sig_t = 800; g->sig_n = 0; g->dirty = 1;
    g->ack = (uint8_t)(ACK_MIN + rnd(g) % (ACK_MAX - ACK_MIN + 1));
    ev(g, "etat", "etape3");
    ev_stage(g, s, "demarree");
}

static void pick_active(Game *g)
{
    int s;
    if (g->active) return;
    for (s = 1; s <= GAME_STAGES; s++) {
        if (g->armed[s - 1] && !g->done[s - 1]) { start_stage(g, s); return; }
    }
    g->dirty = 1;
    if (game_all_done(g)) ev(g, "etat", "termine");
    else ev(g, "etat", "attente");
}

static void reveal(Game *g, int s)          /* 606 / 707 : le morceau s'affiche tout de suite */
{
    if (g->done[s - 1]) return;
    g->armed[s - 1] = 1;
    g->done[s - 1] = 1;
    g->dirty = 1;
    ev_stage(g, s, "ok");
    if (game_all_done(g)) { ev(g, "etat", "termine"); ev(g, "evenement", "epreuve_terminee"); }
}

void game_arm(Game *g, int stage)
{
    if (stage < 1 || stage > GAME_STAGES) return;
    if (stage != FRAME_STAGE) { reveal(g, stage); return; }
    if (g->armed[stage - 1] || g->done[stage - 1]) return;
    g->armed[stage - 1] = 1;
    ev_stage(g, stage, "armee");
    pick_active(g);
}

static void complete_stage(Game *g)
{
    if (!g->active) return;
    g->done[g->active - 1] = 1;
    g->active = 0; g->locked = 0; g->finish_t = 0; g->presses = 0; g->dirty = 1;
    pick_active(g);
    if (game_all_done(g)) ev(g, "evenement", "epreuve_terminee");
}

static void validate(Game *g, const char *m, int ms)
{
    g->locked = 1;
    set_msg(g, m, ms);
    g->finish_t = (int16_t)ms;
    ev_stage(g, g->active, "ok");
}

void game_press(Game *g)
{
    char b[24];
    if (g->active != FRAME_STAGE || g->locked) return;
    if (g->presses < 99) g->presses++;
    g->press_t = PRESS_IDLE_MS;
    g->dirty = 1;
    snprintf(b, sizeof b, "bouton_x%u", g->presses);
    ev(g, "evenement", b);
}

static void eval_presses(Game *g)
{
    if (g->presses == g->ack) {
        validate(g, "ACK OK", 2000);
    } else {
        g->errs++;
        set_msg(g, "ERREUR", 1500);
        ev(g, "evenement", "erreur");
    }
    g->presses = 0;
    g->dirty = 1;
}

void game_tick(Game *g, uint32_t dt_ms, int tilt_deg)
{
    static const char *const noise[] = { "PING", "KEEPALIVE", "BRUIT_BLANC", "CIRQUE_OK", "TEMP=23.4", "NTP_SYNC" };
    char b[40];
    int dt = dt_ms > 1000 ? 1000 : (int)dt_ms;

    (void)tilt_deg;                                  /* l'inclinaison ne sert plus */
    g->t_ms += dt_ms;
    if (g->msg_t > 0) { g->msg_t -= dt; if (g->msg_t <= 0) { g->msg[0] = 0; g->dirty = 1; } }
    if (g->finish_t > 0) { g->finish_t -= dt; if (g->finish_t <= 0) { complete_stage(g); return; } }
    if (!g->active) return;

    if (g->press_t > 0 && !g->locked) {
        g->press_t -= dt;
        if (g->press_t <= 0) eval_presses(g);
    }

    /* trames émises sur le réseau : la première est toujours la vraie */
    g->sig_t -= dt;
    if (g->sig_t <= 0) {
        g->sig_t = SIGNAL_PERIOD_MS;
        if (g->sig_n++ > 0 && rnd(g) % 100 < 45) send_text(g, "signal", noise[rnd(g) % 6]);
        else {
            snprintf(b, sizeof b, "ACK=%u", g->ack);          /* la trame ne donne que le nombre d'appuis */
            send_text(g, "signal", b);
        }
    }
}

int game_command(Game *g, const char *cmd)
{
    int s;
    while (*cmd == ' ') cmd++;
    if (!strcmp(cmd, "reset")) { game_reset(g); ev(g, "evenement", "reset"); return 1; }
    if (!strncmp(cmd, "etape", 5) && cmd[5] >= '1' && cmd[5] <= '3' && cmd[6] == 0) { game_arm(g, cmd[5] - '0'); return 1; }
    if (!strcmp(cmd, "gagner")) {   /* secours du MJ : valide l'étape en cours, ou la première non faite */
        s = g->active;
        if (!s) for (s = 1; s <= GAME_STAGES && g->done[s - 1]; s++) {}
        if (s < 1 || s > GAME_STAGES) return 1;
        g->armed[s - 1] = 1;
        if (s != FRAME_STAGE) { ev_stage(g, s, "forcee"); reveal(g, s); return 1; }
        if (g->active != s) { g->active = 0; start_stage(g, s); }
        ev_stage(g, s, "forcee");
        complete_stage(g);
        return 1;
    }
    return 0;
}

/* --------------------------------------------------------------- affichage */

void game_seg_text(const Game *g, char out[5])
{
    if (game_all_done(g)) {
        memcpy(out, ((g->t_ms / 400) % 2) ? "8888" : "    ", 5);
    } else if (g->active == 1 || g->active == 2) {
        snprintf(out, 5, "%4u", (unsigned)(g->presses % 100));
    } else if (g->active == 3) {
        int r = g->rssi;
        if (r < -99) r = -99;
        if (r > 999) r = 999;
        snprintf(out, 5, "%4d", r);
    } else {
        memcpy(out, "    ", 5);
    }
}

void game_s2_line(const Game *g, int i, char out[9])
{
    unsigned c;
    int k;
    if (i < 0 || i >= g->s2_n) { out[0] = 0; return; }
    c = (unsigned char)g->s2_text[i] & 0x7Fu;
    for (k = 0; k < 7; k++) out[k] = ((c >> (6 - k)) & 1u) ? '1' : '0';
    out[7] = parity_bit7(c) ? '1' : '0';
    out[8] = 0;
    if (i == g->bad && !g->retrans) out[g->bad_bit] = (out[g->bad_bit] == '1') ? '0' : '1';   /* bit inversé : parité fausse */
}
