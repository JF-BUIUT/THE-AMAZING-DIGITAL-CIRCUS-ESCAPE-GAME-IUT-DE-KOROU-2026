# Compte rendu individuel : Yali

> ✏️ **Ce compte rendu est à rédiger par Yali.** Les sections ci-dessous suivent la grille de notation (explications, programmes commentés, câblage, tests et débogage, avancement, améliorations). Les parties « Ce que le dépôt contient déjà » sont préremplies à partir des fichiers ; **à vérifier et corriger** par Yali.

## 1. Introduction
✏️ Votre rôle dans le projet : serveur MQTT, tout ce qui concerne le M5Stack, l'épreuve des trames / messages (boîte STM32). Ce que vous deviez faire, et pourquoi ces choix.

## 2. Travail réalisé

### 2.1 Le serveur MQTT (Mosquitto)
✏️ À expliquer : pourquoi MQTT (publication / abonnement, léger, WebSocket pour le navigateur), installation, choix du broker, sécurité (réseau fermé, pas d'authentification : limite et parade possible : mot de passe + TLS).

**Ce que le dépôt contient déjà** :
- Configuration : [`config-pi/mosquitto/cirque.conf`](../config-pi/mosquitto/cirque.conf) (port 1883 en MQTT, 9001 en WebSocket pour le portail, accès anonyme).
- Liste de tous les topics : [docs/03-mise-en-place.md](../docs/03-mise-en-place.md).
- Test : `mosquitto_sub -h <adresse du Pi> -t 'cirque/#' -v`.

### 2.2 Le M5Stack (porte EXIT)
✏️ À expliquer : le principe du jeu de timing, les choix de difficulté, le code, les essais.

**Ce que le dépôt contient déjà** : [enigmes/08-porte-m5stack](../enigmes/08-porte-m5stack/README.md) et le dossier [`code/m5stack-exit/`](../code/m5stack-exit/) (firmware, `config.h`, simulateur, notice).

### 2.3 La boîte STM32 et l'épreuve des trames / messages
✏️ À expliquer : l'énigme, la solution, les trames échangées, le matériel, le câblage, le firmware (à ajouter dans `code/stm32/`), les tests.

**Ce que le dépôt contient déjà** : [enigmes/10-stm32-trames-messages](../enigmes/10-stm32-trames-messages/README.md) (plan à remplir) et le pont USB ⇄ MQTT [`code/pi/stm32_mqtt_bridge.py`](../code/pi/stm32_mqtt_bridge.py).

## 3. Câblage
✏️ **Obligatoire dans la notation.** Pour chaque module : un **schéma** (ou une photo annotée) et un **tableau des connexions** (broche de la carte → composant). Exemple de tableau à remplir :

| Module | Broche / port | Relié à | Remarque |
|---|---|---|---|
| STM32 | USB (ST-LINK) | Raspberry Pi, port USB | Liaison série + alimentation |
| STM32 | ✏️ | ✏️ | ✏️ |
| M5Stack | USB-C | Alimentation | Pas de câblage externe |

## 4. Programmes sources
✏️ Lister chaque fichier, son rôle et vérifier qu'il est **commenté**.

| Fichier | Rôle |
|---|---|
| `code/m5stack-exit/m5stack-exit.ino` | Firmware M5Stack |
| `code/pi/stm32_mqtt_bridge.py` | Pont USB série ⇄ MQTT |
| `code/stm32/…` | ✏️ Firmware STM32 (à ajouter) |

## 5. Tests, résultats et débogage
✏️ **Demandé explicitement** : « l'analyse des résultats de test de programmes, la démarche pour débugger et/ou améliorer le programme ». Décrire pour chaque module : ce qui a été testé, comment, ce qui n'a pas marché, comment vous avez trouvé la cause, la correction.

| Module | Test | Résultat | Problème → solution |
|---|---|---|---|
| MQTT | | | |
| M5Stack | | | |
| STM32 | | | |

Pistes de questions : le M5Stack se connecte-t-il au Wi-Fi de l'école ? La difficulté est-elle bonne avec de vrais joueurs ? Combien de temps l'épreuve a-t-elle duré en moyenne le 3 décembre ?

## 6. Avancement du projet
✏️ Ce qui fonctionne, ce qui fonctionne partiellement, ce qui n'a pas été fait.

## 7. Ce que je changerais après les tests
✏️ Améliorations pour la JPO et pour la version Saint-Malo.

## 8. Conclusion personnelle
✏️ Ce que vous avez appris, la plus grosse difficulté, ce dont vous êtes le plus fier.
