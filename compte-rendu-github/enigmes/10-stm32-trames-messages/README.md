# Énigme 10 : la boîte STM32 (trames / messages)

**Auteur : Yali** · **Supports : carte STM32, liaison USB série, pont Python, MQTT**

> ✏️ **Cette page est à rédiger par Yali.** Voici le plan à suivre, et ce que le dépôt contient déjà.

## À écrire
1. **Ce que vivent les joueurs** : où est la boîte dans la salle, ce qu'ils voient/entendent, ce qu'ils doivent faire.
2. **La solution** : le code ou le message à retrouver, étape par étape (à recopier aussi dans [docs/02-solutions.md](../../docs/02-solutions.md), partie 11).
3. **Principe technique** : quelles trames ou quels messages circulent (format, débit, ce qui est envoyé par le STM32, ce qui est publié sur MQTT).
4. **Matériel et câblage** : carte exacte (la carte du dépôt `EscameGame.ioc` est une STM32U585), composants branchés, broches, **photo du montage**, schéma.
5. **Le firmware** : fichiers, comment le compiler (STM32CubeIDE / CMake), comment le flasher, **le placer dans `code/stm32/`**.
6. **Tests et débogage** : outils utilisés (terminal série, `mosquitto_sub`, analyseur logique…), problèmes rencontrés et solutions.
7. **Indices** prévus pour les joueurs.

## Ce que le dépôt contient déjà
| Fichier | Rôle |
|---|---|
| [`code/pi/stm32_mqtt_bridge.py`](../../code/pi/stm32_mqtt_bridge.py) | Pont **USB série ⇄ MQTT** lancé sur le Pi (service `cirque-stm32`) : une ligne `T <sous-topic> <message>` de la carte devient `cirque/stm32/<sous-topic>` ; les commandes `cirque/stm32/cmd` (`reset`, `etape1`, `etape2`, `etape3`, `gagner`, `test`, `tilt`) sont envoyées à la carte |
| [`config-pi/systemd/cirque-stm32.service`](../../config-pi/systemd/cirque-stm32.service) | Service systemd du pont |

Le pont arme les étapes 1, 2, 3 de la boîte selon les événements du portail (`lieu_1_valide`, `lieu_2_valide`, ligne 808 ouverte) et se remet à zéro quand le portail est réinitialisé. Si la carte ne donne plus signe de vie pendant 15 s : `cirque/stm32/etat = hors_ligne`.

> ⚠️ Le dossier `EscameGame` du PC (projet STM32CubeIDE) ne contient, dans la version disponible au moment de la rédaction, qu'un programme de démonstration (LED rouge fixe, LED verte qui clignote toutes les 500 ms). Y placer **le vrai firmware**.
