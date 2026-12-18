/* escape_config.h — réglages de l'épreuve « Intrusion sur le réseau du chapiteau ».
 * Seul fichier à modifier pour changer les coordonnées ou la difficulté. */
#ifndef ESCAPE_CONFIG_H
#define ESCAPE_CONFIG_H

/* Coordonnées GPS coupées en 3 morceaux (un par lieu : 606, 707, 808).
 *   latitude  = PIECE1 + PIECE2A   -> 5.160787
 *   longitude = PIECE2B + PIECE3   -> -52.653880
 * Caractères autorisés : chiffres, '.', '-' (7 bits ASCII). PIECE2A + PIECE2B : 8 caractères maximum. */
#define COORD_PIECE1   "5.1607"
#define COORD_PIECE2A  "87"
#define COORD_PIECE2B  "-52."
#define COORD_PIECE3   "653880"

/* Étape 1 : nombre d'appuis demandé (tiré au hasard entre ACK_MIN et ACK_MAX) */
#define ACK_MIN        2
#define ACK_MAX        6

/* Étapes 1 et 2 : silence (ms) après le dernier appui pour valider le nombre d'appuis */
#define PRESS_IDLE_MS  2000

/* Période (ms) des trames émises sur le réseau (étape 1 : vraie trame ou bruit) */
#define SIGNAL_PERIOD_MS 3000

/* Étape 3 : cible du « RSSI » (dBm), tolérance, durée à tenir (ms) */
#define TARGET_RSSI    (-42)
#define RSSI_TOL       2
#define HOLD_MS        3000

#endif
