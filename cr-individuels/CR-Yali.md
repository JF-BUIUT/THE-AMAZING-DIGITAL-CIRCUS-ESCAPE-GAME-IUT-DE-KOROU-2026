# Compte rendu individuel : Yali

## 1. Introduction

Pour notre escape game « L’Incroyable Cirque Numérique », je me suis occupé du serveur MQTT, du M5Stack (la porte EXIT) et de la boîte STM32 pour l’épreuve des trames. Jonael a fait le portail web et la téléphonie. Je suis aussi intervenu dessus pendant les tests. On a remplacé le morse par la boîte STM32, plus « réseau » et plus proche de notre formation.

## 2. Travail réalisé

### 2.1 Le serveur MQTT (Mosquitto)

Le broker Mosquitto tourne sur le Raspberry Pi (10.122.6.193) et tous les appareils passent par lui. J’ai choisi MQTT parce que c’est léger : chaque appareil a seulement besoin de connaître le broker. Le fichier `/etc/mosquitto/conf.d/cirque.conf` ouvre le port 1883 (MQTT) et le port 9001 (WebSocket, pour le portail dans le navigateur). Tous les topics commencent par `cirque`. Les états sont publiés en « retained », pour qu’un appareil qui arrive en retard reçoive la dernière valeur, mais jamais les commandes, sinon le jeu se relancerait à chaque reconnexion. Le Last Will signale un M5Stack déconnecté. Point faible : les connexions sont anonymes, il faudrait des mots de passe, des ACL et du TLS. Dans le dépôt, la configuration est dans `config-pi/mosquitto/cirque.conf` et la liste des topics dans `docs/03-mise-en-place.md`. Pour tester : `mosquitto_sub -h <adresse du Pi> -t 'cirque/#' -v`.

### 2.2 Le M5Stack (porte EXIT)

Le M5Stack Fire est la dernière épreuve : la porte EXIT court sur l’écran et il faut appuyer sur A, B ou C quand elle passe dans le repère, trois fois. La première version se gagnait en environ 4 secondes. J’en ai donc fait un jeu à trois niveaux, de plus en plus rapide, avec des demi-tours puis un faux EXIT. Les repères s’élargissent à chaque erreur pour que ça reste faisable. Le code (`m5stack-exit.ino`) utilise M5Unified et PubSubClient, et se compile avec PlatformIO. Le M5Stack est sur le Wi-Fi de l’IUT avec une IP fixe (10.122.7.250) : le portail le démarre par MQTT et il renvoie la victoire. Je l’ai testé dans un simulateur HTML puis sur le matériel. Le dépôt contient la notice de l’énigme [enigmes/08-porte-m5stack](../enigmes/08-porte-m5stack/README.md) et le dossier [code/m5stack-exit/](../code/m5stack-exit) (firmware, config.h, simulateur, notice).

### 2.3 La boîte STM32 et l’épreuve des trames / messages

La boîte STM32 donne les coordonnées GPS de la salle suivante, morceau par morceau à chaque lieu réussi, et cette salle contient le code 2580 de la porte EXIT. La vraie épreuve est au 808 : la boîte envoie une trame toutes les 3 secondes, au milieu de messages de bruit. Les joueurs la décodent (base64 puis hexadécimal) sur la page `pc-reseau.html`, trouvent `ACK=n` et appuient n fois sur le bouton. Le matériel : une carte B-U585I-IOT02A, un écran TFT ST7735 et un bouton. La carte communique en série USB avec un script Python sur le Pi (`stm32_mqtt_bridge.py`), qui fait le lien avec MQTT. Le firmware est en C (HAL de ST). La logique est séparée du matériel, ce qui m’a permis de la tester sur PC : un programme de test rejoue l’épreuve 200 fois et contrôle 14 points à chaque fois, sans aucune erreur. Le dépôt contient le plan [enigmes/10-stm32-trames-messages](../enigmes/10-stm32-trames-messages/README.md) et le pont USB ⇄ MQTT `code/pi/stm32_mqtt_bridge.py`.

## 3. Câblage

La STM32 est reliée au Pi par un câble micro-USB (port ST-LINK), qui l’alimente et sert de liaison série. Tout est en 3,3 V et on câble carte débranchée. Pour l’écran TFT : VCC sur 3V3, GND sur GND, SCL sur D13 (PE13), SDA sur D11 (PE15), CS sur D10 (PE12), RS/DC sur D12 (PE14), RES sur D4 (PE7). Pour le bouton : une patte sur D2 (PD15), la patte en diagonale sur GND, avec le pull-up interne. Le M5Stack n’a pas de câblage : alimentation USB-C et Wi-Fi.

| Module | Broche / port | Relié à | Remarque |
|---|---|---|---|
| STM32 | USB (ST-LINK) | Raspberry Pi, port USB | Liaison série et alimentation |
| STM32 | 3V3 | TFT VCC | 3,3 V, pas de 5 V |
| STM32 | GND | TFT GND | Masse |
| STM32 | D13 (PE13) | TFT SCL | Horloge |
| STM32 | D11 (PE15) | TFT SDA | Données |
| STM32 | D10 (PE12) | TFT CS | Sélection de l'écran |
| STM32 | D12 (PE14) | TFT RS/DC | Commande ou donnée |
| STM32 | D4 (PE7) | TFT RES | Reset de l'écran |
| STM32 | D2 (PD15) | Bouton, première patte | Pull-up interne |
| STM32 | GND | Bouton, patte en diagonale | Appuyé = niveau bas |
| M5Stack | USB-C | Alimentation | Pas de câblage externe |

## 4. Programmes sources

M5Stack : `m5stack-exit.ino` (le jeu et MQTT), `config.h` (réglages) et `simulateur.html`. Raspberry Pi : `stm32_mqtt_bridge.py`, lancé par le service `cirque-stm32`. STM32 (dans `code/stm32/`) : `escape_logic.c` (l’épreuve), `app.c` (boucle principale), les fichiers de l’écran et de la liaison série, `escape_config.h` (réglages), `pins.h` (brochage) et `test_logic.c` (tests).

| Fichier | Rôle |
|---|---|
| `code/m5stack-exit/m5stack-exit.ino` | Firmware du M5Stack, le jeu et MQTT |
| `code/m5stack-exit/config.h` | Réglages du M5Stack |
| `code/m5stack-exit/simulateur.html` | Simulateur du jeu |
| `code/pi/stm32_mqtt_bridge.py` | Pont USB série ⇄ MQTT |
| `code/stm32/Core/Src/escape_logic.c` | Règles de l'épreuve |
| `code/stm32/Core/Src/app.c` | Boucle principale |
| `code/stm32/Core/Src/ui.c`, `gfx.c`, `tft_st7735.c` | Affichage sur l'écran TFT |
| `code/stm32/Core/Src/serial_link.c` | Liaison série |
| `code/stm32/Core/Inc/escape_config.h`, `pins.h` | Réglages et brochage |
| `code/stm32/test/test_logic.c` | Test automatique sur PC |
| `code/stm32/pc-reseau.html` | Page de décodage des trames |

## 5. Tests, résultats et débogage

Pour déboguer, je cherche où le message s’arrête : appareil, broker, pont ou portail. Côté MQTT, j’ai suivi `cirque/#` pendant des parties entières, et une partie jouée automatiquement par un navigateur a réussi les 19 étapes. Il reste à faire réserver l’IP du Pi, qui peut changer. Pour le M5Stack, le joueur automatique gagne en 2 à 20 s, mais il est meilleur qu’un humain. Une fois, on l’a cru en panne alors qu’il attendait simplement la validation du code 2580 au téléphone. Sur la STM32, la logique passe le test automatique sur PC sans erreur et la commande `test` fait passer l’écran en rouge, vert, bleu puis blanc. Mon premier afficheur, un shield DFRobot, n’a jamais répondu, je l’ai donc remplacé par l’écran TFT. Le 3 décembre, six équipes ont fait la partie complète et attrapé la porte EXIT en 17 min 47 s en moyenne (de 13 min 42 s à 25 min). GCCD3 finit première, sans indice, devant GCCD6 et GCCD5. Des valeurs du classement ont ensuite été corrigées à la main pour deux équipes.

| Module | Test | Résultat | Problème → solution |
|---|---|---|---|
| MQTT | Suivi de `cirque/#` pendant des parties, partie jouée par un navigateur | 19 étapes réussies | L'IP du Pi peut changer → la faire réserver (pas encore fait) |
| M5Stack | Simulateur, matériel, joueur automatique | Le joueur automatique gagne en 2 à 20 s | Première version gagnée en environ 4 s → trois niveaux et un faux EXIT |
| STM32 | Test automatique sur PC, commande `test` sur la carte | Aucune erreur | Shield DFRobot sans réponse → écran TFT |

## 6. Avancement du projet

Le jeu marche de bout en bout et six équipes y ont joué : Mosquitto, le M5Stack, la boîte STM32 et le panneau admin fonctionnent. Marchent à moitié : le téléphone (à vérifier avant chaque partie) et la difficulté du M5Stack. Restent à faire : l’IP réservée, la sécurité MQTT.

## 7. Ce que je changerais après les tests

Pour la JPO et Saint-Malo, je fiabiliserais d’abord le réseau (IP réservée) et le branchement du STM32, je modifierais les appels redondants et j’enregistrerais aussi la durée de chaque épreuve pour régler la difficulté.

## 8. Conclusion personnelle

Ce projet m’a permis de vraiment pratiquer MQTT et le C sur une STM32. Ce dont je suis le plus fier, c’est d’avoir fait discuter des appareils très différents avec un seul broker, et de voir six équipes jouer la partie en entier.
