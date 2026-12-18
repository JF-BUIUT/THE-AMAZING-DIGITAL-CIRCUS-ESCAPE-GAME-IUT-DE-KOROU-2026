# Firmware de la boîte STM32

Carte B-U585I-IOT02A (STM32U585), écran TFT ST7735 1,8" et un bouton. La carte communique avec le Raspberry Pi par le port série USB du ST-LINK.

## Ce que fait la boîte

- Lieux 606 et 707 validés : le morceau de coordonnées s'affiche tout de suite.
- Mission du 808 : la boîte envoie une trame toutes les 3 secondes, au milieu de messages de bruit. La trame utile est `ACK=n` (n entre 2 et 6), écrite en hexadécimal puis en base64. Les joueurs appuient n fois sur le bouton, la boîte vérifie 2 secondes après le dernier appui et affiche le dernier morceau.

## Fichiers

| Fichier | Rôle |
|---|---|
| `Core/Src/app.c` | Boucle principale, relie la logique au matériel |
| `Core/Src/escape_logic.c` | Règles de l'épreuve, en C sans dépendance matérielle |
| `Core/Src/ui.c` | Écrans affichés sur le TFT |
| `Core/Src/gfx.c` | Tampon d'image et police de caractères |
| `Core/Src/tft_st7735.c` | Pilote de l'écran (SPI logiciel) |
| `Core/Src/serial_link.c` | Liaison série avec le Pi |
| `Core/Src/imu.c` | Accéléromètre, encore lu mais plus utilisé par le jeu |
| `Core/Inc/escape_config.h` | Coordonnées et difficulté |
| `Core/Inc/pins.h` | Broches |
| `test/test_logic.c` | Test automatique de la logique sur PC |
| `test/host_sim.c` | La logique sur PC, pour tester le pont sans la carte |
| `test/render.c` | Dessine les écrans en images sur PC |
| `apply_to_project.py` | Ajoute ces fichiers à un projet CubeMX |
| `pc-reseau.html` | Page sur laquelle les joueurs décodent les trames |

## Compiler et flasher

Ce dossier contient les fichiers ajoutés au projet CubeMX, pas le projet complet : le fichier `.ioc` et `main.c` n'y sont pas.

1. Ouvrir un projet CubeMX (CMake) pour la B-U585I-IOT02A avec les périphériques par défaut (USART1, I2C, LED et bouton USER).
2. Y ajouter les fichiers :

```bash
python3 apply_to_project.py CHEMIN/VERS/EscameGame
```

3. Compiler avec `cmake --build build/Debug` ou depuis l'IDE.
4. Brancher le port ST-LINK et flasher avec STM32CubeProgrammer.

## Tester sur PC

Depuis le dossier `test/` :

```bash
gcc -Wall -I../Core/Inc test_logic.c ../Core/Src/escape_logic.c -o test_logic && ./test_logic
```

Résultat attendu : `2800 verifications, 0 echec(s)`. Le programme rejoue l'épreuve 200 fois et contrôle 14 points à chaque fois.

## Liaison série

115200 bauds. Côté Pi, c'est [`../pi/stm32_mqtt_bridge.py`](../pi/stm32_mqtt_bridge.py) qui lit et écrit.

| Sens | Ligne | Effet |
|---|---|---|
| Carte vers Pi | `T <sous-topic> <message>` | Publié sur `cirque/stm32/<sous-topic>` |
| Carte vers Pi | `H`, toutes les 5 s | Signe de vie. Sans nouvelles pendant 15 s, `etat` passe à `hors_ligne` |
| Pi vers carte | `C <commande>` | `reset`, `etape1`, `etape2`, `etape3`, `gagner`, `test` |

## Page `pc-reseau.html`

Ouverte depuis un fichier, elle se connecte à `ws://10.122.6.193:9001`. L'option `?mqtt=ws://IP:9001` change de broker et `?demo` permet de l'essayer sans broker.

## Câblage et notice

Câblage : [compte rendu de Yali](../../cr-individuels/CR-Yali.md), partie 3. Notice de l'épreuve : [enigmes/10-stm32-trames-messages](../../enigmes/10-stm32-trames-messages/README.md).
