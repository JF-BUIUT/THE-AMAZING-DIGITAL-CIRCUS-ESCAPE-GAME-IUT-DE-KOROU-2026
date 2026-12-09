# Énigme 8 : la porte EXIT sur le M5Stack

**Auteur : Yali (matériel et firmware M5Stack)** · **Support : M5Stack Core (ESP32), Wi-Fi, MQTT**

> ✏️ **À relire et compléter par Yali** : cette page a été préparée à partir des fichiers du dépôt (`code/m5stack-exit/`). Ajouter une **photo du montage**, le **modèle exact** du M5Stack (Core, Core2…), les **réglages réellement utilisés** le jour du test et les **problèmes rencontrés**.

## Ce que vivent les joueurs
Les trois **repères** jaunes sont dessinés au-dessus des boutons A, B et C. La porte EXIT traverse l'écran en courant ; il faut appuyer sur le bouton **au moment où elle passe dans son repère**. Trois réussites ouvrent la porte.

| Réussite | Vitesse | Largeur du repère | Particularité |
|---|---|---|---|
| 1 | 170 px/s | ±26 px | Trajet régulier |
| 2 | 250 px/s | ±18 px | La porte fait demi-tour de façon imprévisible |
| 3 | 350 px/s | ±12 px | Demi-tours fréquents et un **faux EXIT violet** (« EXLT ») |

- Une erreur fait perdre une réussite et bloque les boutons 0,7 s (impossible de marteler).
- **Coup de pouce** : chaque erreur élargit les repères de 12 % (jusqu'à +72 %) : la partie reste gagnable.
- Le jeu se joue à plusieurs : un joueur par bouton fonctionne très bien.

## Code et fichiers
| Fichier | Rôle |
|---|---|
| [`code/m5stack-exit/m5stack-exit.ino`](../../code/m5stack-exit/m5stack-exit.ino) | Firmware (jeu, sons, MQTT) |
| [`code/m5stack-exit/config.h`](../../code/m5stack-exit/config.h) | Wi-Fi, adresse du broker, options |
| [`code/m5stack-exit/simulateur.html`](../../code/m5stack-exit/simulateur.html) | Même jeu dans un navigateur, pour régler la difficulté sans matériel |
| [`code/m5stack-exit/README.md`](../../code/m5stack-exit/README.md) | Notice complète du M5Stack |

## Câblage
Le M5Stack Core est autonome : **aucun câblage externe**. Les trois boutons (A, B, C) et l'écran sont intégrés ; l'alimentation se fait par le câble USB-C (ou la batterie intégrée).

✏️ *Yali : ajouter ici le détail si un capteur, un buzzer ou un bouton a été branché en plus.*

## MQTT
| Topic | Sens | Valeurs |
|---|---|---|
| `cirque/m5/cmd` | reçu | `start`, `reset`, `gagner`, `facile`, `normal`, `son_on`, `son_off` |
| `cirque/m5/etat` | publié (retenu) | `attente`, `jeu`, `victoire`, `hors_ligne` (dernière volonté si le Wi-Fi tombe) |
| `cirque/m5/evenement` | publié | `start_mqtt`, `hit_1..3`, `rate_tot`, `rate_tard`, `faux`, `victoire` |
| `cirque/portail/cmd` | publié | `victoire` : le portail arrête le chrono et passe à la fin |

**Règle importante** : ne jamais publier `start` avec l'option « retenu » : le M5Stack se relancerait à chaque reconnexion.

## Installation
1. Arduino IDE, carte *M5Stack → M5Core* (ou M5Core2).
2. Bibliothèques : **M5Unified** (avec M5GFX) et **PubSubClient**.
3. Éditer `config.h` : `WIFI_SSID`, `WIFI_PASS` (**le même Wi-Fi que le Pi**, 2,4 GHz, WPA2 simple), `MQTT_HOST` (adresse du Pi), port **1883**.
4. Téléverser. **L'écran reste noir** jusqu'au message de départ : c'est normal.

## Tests sans le jeu complet
- Maintenir **A + C pendant 2 s** sur l'écran noir : lance une partie locale (`LOCAL_TEST_START`).
- Maintenir **B pendant 1,5 s** : affiche l'état (Wi-Fi, MQTT, jeu) pendant 6 s.
- Depuis un PC : `mosquitto_pub -h <adresse du Pi> -t cirque/m5/cmd -m start`.

## Ce qui n'est pas prouvé
La difficulté a été évaluée avec un joueur automatique dans le simulateur (parties de 2 à 20 s) ; **un joueur humain doit mettre plus de temps** (estimation 15 à 40 s en équipe). ✏️ *Yali : compléter avec les temps réellement constatés le 3 décembre.*
