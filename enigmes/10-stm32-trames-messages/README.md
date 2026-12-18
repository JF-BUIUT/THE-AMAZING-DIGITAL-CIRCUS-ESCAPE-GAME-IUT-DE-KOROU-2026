# Énigme 10 : la boîte STM32 (trames / messages)

Auteur : Yali · Supports : carte STM32, liaison USB série, pont Python, MQTT

## Ce que vivent les joueurs

La boîte noire est la carte STM32 avec son écran et son bouton. Quand les joueurs réussissent le lieu 606 puis le lieu 707, l'écran affiche à chaque fois un morceau de coordonnées GPS. Au 808, Pomni leur dit que la boîte vient de capter un dernier signal. Ils ouvrent le PC réseau, décodent les trames qui défilent, comprennent ce que la boîte demande et appuient sur le bouton. La boîte affiche alors le dernier morceau, et la position complète les envoie dans la salle où se cache le code de la porte EXIT.

## La solution

1. Lieu 606 validé : la boîte affiche `5.1607`.
2. Lieu 707 validé : la boîte affiche `87` et `-52.`.
3. Au 808, copier une trame dans l'atelier de décodage, décoder le base64, puis le résultat hexadécimal en texte.
4. La bonne trame est `ACK=n`, avec n tiré au hasard entre 2 et 6. Les autres trames sont du bruit.
5. Appuyer n fois sur le bouton puis ne plus toucher pendant 2 secondes. La boîte affiche `653880`.
6. Assembler les morceaux : latitude 5.160787, longitude -52.653880.
7. Dans la salle de cette position, trouver le code 2580, puis cliquer sur « J'ai le code » : Pomni rappelle pour le taper.

## Principe technique

La carte envoie des lignes de texte sur le port série USB, à 115200 bauds. Le pont Python du Pi les publie en MQTT sous `cirque/stm32/`. Pendant l'épreuve, une trame part toutes les 3 secondes sur `cirque/stm32/signal`, avec son texte écrit en hexadécimal puis en base64. La première trame est toujours la bonne, ensuite des messages de bruit comme `PING` ou `KEEPALIVE` s'y mélangent. La page `pc-reseau.html` reçoit les trames en WebSocket sur le port 9001.

Le pont arme les étapes de la boîte selon les événements du portail (`lieu_1_valide`, `lieu_2_valide`, ligne 808 ouverte) et la remet à zéro quand le portail est réinitialisé. Si la carte ne donne plus signe de vie pendant 15 s, `cirque/stm32/etat` passe à `hors_ligne`.

## Matériel et câblage

Une carte B-U585I-IOT02A (STM32U585), un écran TFT ST7735 1,8" et un bouton poussoir, le tout en 3,3 V. Le câble micro-USB du port ST-LINK alimente la carte et la relie au Pi.

| Composant | Broche de la carte |
|---|---|
| Écran VCC | 3V3 |
| Écran GND | GND |
| Écran SCL | D13 (PE13) |
| Écran SDA | D11 (PE15) |
| Écran CS | D10 (PE12) |
| Écran RS/DC | D12 (PE14) |
| Écran RES | D4 (PE7) |
| Bouton | D2 (PD15) et GND, pull-up interne |

## Le firmware

Il est écrit en C avec la HAL de ST. Les sources, la compilation et le flash sont expliqués dans [code/stm32/](../../code/stm32/README.md).

## Tests et débogage

- Sur PC, `test_logic.c` rejoue l'épreuve 200 fois et contrôle 14 points à chaque fois, sans aucune erreur.
- Sur la carte, la commande `test` fait passer l'écran en rouge, vert, bleu puis blanc.
- Pour suivre les messages : `mosquitto_sub -h <adresse du Pi> -t 'cirque/stm32/#' -v`.
- Problème rencontré : mon premier afficheur, un shield DFRobot, n'a jamais répondu. Je l'ai remplacé par l'écran TFT.

## Indices

Ce sont les indices du portail pour cette épreuve.

1. Allez au PC réseau : cliquez sur une trame pour la copier dans l'atelier de décodage.
2. Deux couches à retirer : d'abord Base64, puis le résultat en hexadécimal vers texte. La bonne trame se lit en français ou presque.
3. Le nombre après ACK= est le nombre d'appuis sur le bouton bleu de la boîte. Puis ne touchez plus à rien pendant 2 secondes.
4. Rassemblez les trois choses affichées par la boîte, dans l'ordre. À quoi ressemblent ces nombres ?

## Fichiers

| Fichier | Rôle |
|---|---|
| [`code/stm32/`](../../code/stm32/README.md) | Firmware de la boîte et son test automatique |
| [`code/stm32/pc-reseau.html`](../../code/stm32/pc-reseau.html) | Page sur laquelle les joueurs décodent les trames |
| [`code/pi/stm32_mqtt_bridge.py`](../../code/pi/stm32_mqtt_bridge.py) | Pont USB série ⇄ MQTT lancé sur le Pi |
| [`config-pi/systemd/cirque-stm32.service`](../../config-pi/systemd/cirque-stm32.service) | Service systemd du pont |
