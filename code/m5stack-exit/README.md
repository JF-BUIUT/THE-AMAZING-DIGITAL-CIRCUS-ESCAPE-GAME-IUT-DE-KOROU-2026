# Étape 4 — La porte EXIT (M5Stack)

Dernière énigme avant la fin : les joueurs tapent le code du **808** au téléphone, le portail allume le M5Stack, et ils doivent **attraper la porte EXIT qui s'enfuit**. À la 3e réussite, la porte s'ouvre, le M5Stack prévient le portail (qui affiche le QR code final) et invite les joueurs à le scanner. (Avec un lecteur RFID, poser le masque dessus peut aussi lancer la partie.)

**Avec le portail actuel** : le portail envoie `reset` puis `start` à `cirque/m5/cmd` quand le code du 808 est accepté, si le M5Stack est en ligne (`cirque/m5/etat` différent de `hors_ligne`). Sinon la porte EXIT se joue à l'écran. Un « Réinitialiser » du portail envoie aussi `reset` au M5Stack.

Fichiers :

| Fichier | Rôle |
|---|---|
| `m5stack-exit.ino` | Firmware du M5Stack (jeu, sons, MQTT) |
| `config.h` | Wi-Fi, adresse du broker, options |
| `simulateur.html` | Même jeu dans le navigateur, pour tester et régler la difficulté sans matériel |

## Le jeu en 30 secondes

Trois **repères** jaunes sont dessinés au-dessus des boutons A, B et C. La porte EXIT traverse l'écran en courant. Il faut appuyer sur le bouton **au moment où la porte passe dans son repère**.

| Réussite | Vitesse de la porte | Largeur du repère | Particularité |
|---|---|---|---|
| 1 | 170 px/s | ±26 px | Trajet régulier |
| 2 | 250 px/s | ±18 px | La porte change d'avis (demi-tour toutes les 1,2 à 2,2 s) |
| 3 | 350 px/s | ±12 px | Demi-tours fréquents (0,5 à 1,1 s) et un **faux EXIT violet** (« EXLT ») qui court en miroir |

- Une **erreur** (appui hors repère, ou sur le faux EXIT) fait perdre une réussite, bloque les boutons 0,7 s (impossible de tout marteler) et affiche « TROP TOT » ou « TROP TARD » pour aider à se caler.
- **Coup de pouce progressif** : chaque erreur élargit les repères de 12 % (jusqu'à +72 %). La partie est donc toujours gagnable, même pour une équipe faible.
- Après 25 s sans réussite, un rappel clignote : « APPUIE QUAND ELLE PASSE ! ».
- Le jeu se joue à plusieurs : un joueur par bouton fonctionne très bien (« à toi ! », « maintenant ! »).

### Difficulté : ce qui est vérifié, et ce qui ne l'est pas

Une première version (la porte apparaît sous un bouton, il faut appuyer) se gagnait en environ 4 s, même en réduisant fortement le temps de réaction : trop facile. C'est pour cela que le jeu est devenu un jeu de **timing**.

J'ai testé la version actuelle dans le simulateur avec un joueur automatique qui anticipe l'arrivée de la porte avec une erreur de timing donnée (5 parties par niveau, toutes gagnées) :

| Précision du joueur automatique | Durée des parties | Appuis |
|---|---|---|
| Très précise (±35 ms) | 2 à 9 s | 3 à 11 |
| Moyenne (±60 ms) | 2 à 13 s | 3 à 15 |
| Faible (±100 ms) | 2 à 20 s | 9 à 21 |

Ce joueur automatique connaît la vitesse exacte de la porte : il est **plus précis qu'un humain**. Un joueur réel devrait mettre plus de temps, probablement 15 à 40 secondes en équipe, mais **je ne peux pas le mesurer sans vrais joueurs**. À tester avec 2 ou 3 personnes qui n'ont jamais vu le jeu.

Réglage : tout est dans les constantes en haut du `.ino` (`SPEED`, `TOL`, `TURN_MIN/TURN_MAX`) et dans `simulateur.html`, qui utilise les mêmes valeurs. Trop dur : agrandir `TOL` ou envoyer `facile`. Trop facile : réduire `TOL` ou augmenter `SPEED`.

## Déroulé à l'écran

1. **Écran éteint** (rétroéclairage coupé) jusqu'au message de départ.
2. **Démarrage** (1,7 s) : faux journal de connexion à `CAINE.EXE`, parasites.
3. **Consigne** (4,2 s, passable en appuyant sur un bouton) : une démonstration montre la porte et le bouton qui s'allume quand elle est dans le repère.
4. **Jeu** : 3 réussites, pastilles de progression en haut.
5. **Victoire** (publiée sur MQTT dès la 3e réussite) :
   - 0 – 1,2 s : « BRAVO ! », confettis
   - 1,2 – 2,4 s : la porte s'ouvre sur une grande lumière
   - 2,4 – 6,2 s : « RETOUR AU MONDE REEL », barre qui bloque à 99 %
   - 6,2 s : écran noir, puis « SORTIE TROUVEE ! SCANNE LE QR CODE affiche sur l'ecran principal »
6. L'écran reste sur ce message jusqu'au `reset`.

La séquence suit le **même chronométrage que le portail web** : celui-ci reçoit `victoire`, affiche « SORTIE TROUVÉE ! » puis le QR code (le troll se joue sur le portail, pas sur le M5Stack).

## MQTT

| Topic | Sens | Valeurs |
|---|---|---|
| `cirque/m5/cmd` | écouté | `start`, `reset`, `gagner`, `facile`, `normal`, `son_on`, `son_off` |
| `cirque/rfid/scan` | écouté | `masque_ok` lance la partie (le lecteur RFID peut donc démarrer le M5 directement) |
| `cirque/m5/etat` | publié, retenu | `attente`, `jeu`, `victoire`, `hors_ligne` (dernière volonté si le M5 perd le réseau) |
| `cirque/m5/evenement` | publié | `start_mqtt`, `start_rfid`, `hit_1..3`, `rate_tot`, `rate_tard`, `faux`, `victoire` |
| `cirque/portail/cmd` | publié | `victoire` : arrête le chrono du portail et lance sa fin |

Important :
- Ne **jamais** publier `start` avec l'option « retenu » (`-r`) : le M5 se lancerait à chaque reconnexion.
- Si le Wi-Fi tombe au moment de la victoire, le M5 republie `victoire` dès que la connexion revient.
- `facile` élargit tous les repères de 30 % (à utiliser pour une équipe en difficulté). `gagner` force la victoire (test ou dépannage).

## Installation

1. **Arduino IDE**, carte `M5Stack` > `M5Core` (ou `M5Core2` selon le modèle).
2. Bibliothèques (gestionnaire de bibliothèques) : **M5Unified** (installe aussi M5GFX) et **PubSubClient**.
3. Ouvrir le dossier `m5stack-exit` (le fichier `m5stack-exit.ino` et `config.h` doivent être ensemble).
4. Éditer `config.h` : `WIFI_SSID` et `WIFI_PASS` (le **même Wi-Fi que le Raspberry Pi**, en 2,4 GHz et WPA2 simple : pas de Wi-Fi d'entreprise, ni de page de connexion, ni d'isolation des appareils). `MQTT_HOST` est déjà réglé sur le Raspberry Pi (`10.122.6.193`), port **1883** (le port 9001 sert uniquement au navigateur).
5. Téléverser. L'écran reste noir : c'est normal.

> ✏️ **À mettre à jour par Yali** : cette notice a été écrite avant le test sur le vrai matériel. La logique de jeu a été validée dans le simulateur ; indiquer ici la version de la carte et des bibliothèques avec lesquelles le firmware a été compilé et testé le 3 décembre.

## Tests

Sans réseau : maintenir **A + C pendant 2 s** sur l'écran noir lance une partie (option `LOCAL_TEST_START`, à mettre à 0 en salle). Maintenir **B pendant 1,5 s** affiche 6 s d'état (Wi-Fi, MQTT, état du jeu).

Avec MQTT (depuis le PC) :

```
mosquitto_pub -h 10.122.6.193 -t cirque/m5/cmd -m start
mosquitto_pub -h 10.122.6.193 -t cirque/m5/cmd -m gagner
mosquitto_pub -h 10.122.6.193 -t cirque/m5/cmd -m reset
mosquitto_sub -h 10.122.6.193 -t "cirque/#" -v
```

## Réinitialisation entre deux équipes

`cirque/m5/cmd` = `reset` éteint l'écran et remet le M5 en attente. À envoyer en même temps que le « Réinitialiser » du portail.

## Dépannage

| Problème | Piste |
|---|---|
| Écran noir après le flash | Normal. Vérifier avec B (1,5 s) ou A + C (2 s). |
| `etat` reste `hors_ligne` | Mauvais `MQTT_HOST` ou port, ou Mosquitto n'écoute pas sur le réseau (`listener 1883`, `allow_anonymous true`). |
| Accents bizarres | Les textes n'ont volontairement pas d'accents (polices du M5Stack). |
| Pas de son | `son_on` en MQTT, ou volume `SOUND_VOLUME` dans `config.h`. |
| Écran saccadé | Normal sur un Core sans PSRAM si le sprite ne tient pas en mémoire : le jeu bascule sur un dessin direct plus lent. |
