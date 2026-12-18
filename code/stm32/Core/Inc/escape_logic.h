/* escape_logic.h — logique de l'épreuve, en C pur (aucune dépendance matérielle : testable sur PC). */
#ifndef ESCAPE_LOGIC_H
#define ESCAPE_LOGIC_H

#include <stdint.h>
#include <stddef.h>

#define GAME_STAGES   3
#define S2_MAX_CHARS  8
#define FRAME_STAGE   3     /* seule étape jouée : les trames à décoder (appel 808) */

/* Envoi d'un message vers le réseau : sub = "signal", "info", "evenement" ou "etat" (sous-topic de cirque/stm32/). */
typedef void (*game_emit_fn)(const char *sub, const char *payload);

typedef struct {
    game_emit_fn emit;
    uint32_t rng;
    uint32_t t_ms;

    uint8_t armed[GAME_STAGES];   /* lieu terminé : l'étape peut se jouer */
    uint8_t done[GAME_STAGES];    /* morceau obtenu */
    uint8_t active;               /* 0 = aucune, sinon 1..3 */
    uint8_t locked;               /* étape réussie, en attente de la fin de l'animation */
    uint8_t dirty;                /* l'écran doit être redessiné */

    /* étapes 1 et 2 */
    uint8_t  presses;
    int16_t  press_t;
    uint8_t  ack;                 /* étape 1 : appuis attendus */
    uint8_t  bad;                 /* étape 2 : index (0..n-1) de la ligne corrompue */
    uint8_t  bad_bit;             /* étape 2 : bit (0..6) inversé */
    uint8_t  retrans;             /* étape 2 : retransmission faite */
    char     s2_text[S2_MAX_CHARS + 1];
    uint8_t  s2_n;

    /* étape 3 */
    int16_t  tilt_deg;
    int16_t  rssi;
    int16_t  hold_ms;

    int16_t  sig_t;
    uint8_t  sig_n;               /* nombre de trames déjà émises dans l'étape (la première est toujours la vraie) */
    int16_t  finish_t;
    char     msg[16];
    int16_t  msg_t;
    uint16_t errs;
} Game;

/* Cycle de vie */
void game_init(Game *g, game_emit_fn emit, uint32_t seed);
void game_reset(Game *g);
void game_arm(Game *g, int stage);            /* stage 1..3 */
void game_press(Game *g);                     /* appui sur USER */
void game_tick(Game *g, uint32_t dt_ms, int tilt_deg);
int  game_command(Game *g, const char *cmd);  /* "reset", "etape1".."etape3", "gagner" ; renvoie 1 si reconnue */

/* Aides pour l'affichage */
int  game_all_done(const Game *g);
void game_seg_text(const Game *g, char out[5]);                 /* 4 caractères pour le 7 segments */
void game_s2_line(const Game *g, int i, char out[9]);           /* ligne i de l'étape 2 : 7 bits + parité, en texte */

/* Outils exposés (utilisés aussi par les tests) */
size_t frame_encode(const char *text, char *out, size_t cap);   /* texte -> hexa -> base64 */
int    parity_bit7(unsigned c);                                 /* bit à ajouter pour une parité paire (7 bits de données) */
int    rssi_from_tilt(int deg);                                 /* inclinaison (degrés) -> faux RSSI (dBm) */
float  atan2_approx(float y, float x);                          /* radians, erreur < 0,25 degré */

#endif
