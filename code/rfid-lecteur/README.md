# Étape 3 — Le masque RFID (coffre du cirque)

Après l'appel du 404, les joueurs cherchent le masque de comédie de Gangle, puis le posent sur le **coffre du cirque**. Une étiquette RFID cachée dans le masque est lue par un lecteur dissimulé sous le couvercle. Le bon masque fait démarrer le M5Stack (étape 4), tout seul, par MQTT.

| Fichier | Rôle |
|---|---|
| `rfid-lecteur.ino` | Firmware de l'ESP32 (lecture, états, MQTT) |
| `config.h` | Wi-Fi, broker, étiquettes acceptées, broches |

> **Non compilé ni testé** : aucun outil Arduino ni aucun matériel ici. Le code suit l'API habituelle des bibliothèques MFRC522 et PubSubClient. Si une erreur de compilation ou un comportement bizarre apparaît, envoie-la-moi.

## Matériel

| Pièce | Remarque |
|---|---|
| ESP32 DevKit (30 ou 38 broches) | Fournit le Wi-Fi nécessaire à MQTT. Un Arduino Uno seul ne convient pas. |
| Lecteur **RC522** (13,56 MHz) | Se branche en **3,3 V uniquement** : le 5 V le détruit. |
| Étiquettes **NTAG213** (autocollants) ou cartes Mifare | Une pour le masque, une de secours. Les clés « porte-clés bleu » du RC522 conviennent aussi. |
| 2 LED (rouge, verte) + 2 résistances 220 Ω | Voyants sur le coffre ou à l'intérieur |
| Buzzer **actif** (facultatif) | Un buzzer *passif* ne sonnera pas avec ce code |
| Relais + gâche électrique (facultatif) | Ouvre réellement le coffre à la validation |

## Branchement

```
RC522            ESP32
-----            -----
3.3V    ──────── 3V3
GND     ──────── GND
SDA(SS) ──────── GPIO 5
SCK     ──────── GPIO 18
MOSI    ──────── GPIO 23
MISO    ──────── GPIO 19
RST     ──────── GPIO 22
IRQ     ──────── (non connecté)

LED rouge  : GPIO 25 ─ résistance 220 Ω ─ LED ─ GND
LED verte  : GPIO 26 ─ résistance 220 Ω ─ LED ─ GND
Buzzer     : GPIO 27 ─ buzzer actif ─ GND
Relais     : GPIO au choix (PIN_RELAY dans config.h), alimentation séparée pour la gâche
```

Les broches se changent dans `config.h`. Pour une gâche ou un électro-aimant 12 V : module relais, alimentation 12 V séparée, et une diode de roue libre aux bornes de la bobine. Ne jamais alimenter la gâche depuis l'ESP32.

## Installation

1. **Arduino IDE** > gestionnaire de cartes : installer « esp32 » (Espressif). Carte : `ESP32 Dev Module`.
2. Bibliothèques : **MFRC522** (GithubCommunity) et **PubSubClient**.
3. Ouvrir le dossier `rfid-lecteur` (le `.ino` et `config.h` ensemble).
4. Dans `config.h` : Wi-Fi, `MQTT_HOST` (le broker, port 1883) et la liste `UID_LIST`.
5. Téléverser, puis ouvrir le moniteur série (115 200 bauds). On doit lire `[rc522] version 0x92 (ok)` (ou 0x91, ou 0x88 sur des clones). `NON DETECTE` signifie un problème de câblage.

## Repérer l'UID du masque

Chaque étiquette a un identifiant unique (UID). Le lecteur n'accepte que ceux de `UID_LIST`.

1. Téléverser avec les UID d'exemple.
2. Approcher l'étiquette du lecteur : le moniteur série affiche `[uid] 04:A1:...`. À distance, le même UID est publié sur `cirque/rfid/uid` :

   ```
   mosquitto_sub -h 10.122.6.193 -t cirque/rfid/uid -v
   ```
3. Copier cet UID dans `UID_LIST` (format `"04:A1:B2:C3"`, majuscules), puis téléverser à nouveau.

Faire de même avec une étiquette de secours (si le masque se perd ou casse en pleine partie).

## Fonctionnement

| État | Voyant | Comportement |
|---|---|---|
| **désarmé** | rouge fixe | Ignore le masque (événement `trop_tot` et bip court si on le pose trop tôt). S'arme dès que `cirque/telephone/appel` vaut `404`. |
| **armé** | vert qui clignote | Bon masque : validation. Autre étiquette : rouge qui clignote, bip grave, `scan = inconnu`. |
| **validé** | vert fixe | `cirque/rfid/scan = masque_ok` publié (le M5Stack démarre), relais activé 3 s s'il existe. Plus aucune lecture jusqu'au reset. |

Détails utiles :
- Si le masque est **déjà posé** sur le lecteur au moment où il s'arme (par exemple si les joueurs l'ont trouvé avant d'appeler), il est accepté aussitôt.
- L'état est **mémorisé** : une coupure de courant en pleine partie ne ramène pas le lecteur au début. Pour une nouvelle équipe, envoyer `reset`.
- Si le RC522 se fige (ça arrive), le programme le relance seul au bout de 5 s.

## MQTT

| Topic | Sens | Valeurs |
|---|---|---|
| `cirque/rfid/cmd` | écouté | `armer`, `desarmer`, `reset`, `valider`, `test` (allume les deux LED) |
| `cirque/telephone/appel` | écouté | `404` arme le lecteur |
| `cirque/rfid/etat` | publié, retenu | `desarme`, `arme`, `valide`, `hors_ligne` |
| `cirque/rfid/scan` | publié | `masque_ok`, `inconnu` |
| `cirque/rfid/uid` | publié | UID de chaque étiquette présentée |
| `cirque/rfid/evenement` | publié | `arme_par_telephone`, `arme_par_mj`, `trop_tot`, `inconnu`, `valide`, `reset` |

Ne **jamais** publier ces commandes avec l'option « retenu » (`-r`) : le lecteur les rejouerait à chaque reconnexion.

La chaîne est donc : le téléphone publie `404` → le lecteur s'arme → le masque est lu → `cirque/rfid/scan = masque_ok` → le M5Stack démarre. Chaque maillon fonctionne aussi seul avec une commande du maître du jeu.

## Tests

```
mosquitto_sub -h 10.122.6.193 -t "cirque/#" -v
mosquitto_pub -h 10.122.6.193 -t cirque/rfid/cmd -m test        # LED rouge + verte
mosquitto_pub -h 10.122.6.193 -t cirque/telephone/appel -m 404  # arme (LED verte clignote)
```

Puis présenter le masque : la LED devient verte fixe et `cirque/rfid/scan masque_ok` apparaît. Le maître du jeu peut tout forcer : `armer`, `valider`, `reset`.

## Cacher l'étiquette dans le masque

- Coller l'étiquette **à plat**, sous la doublure ou à l'intérieur du front, pas pliée.
- Éviter le **métal** (peinture métallisée, ruban alu, vis) tout près : il bloque la lecture.
- Portée réelle : environ **2 à 3 cm**. Le lecteur est collé sous le couvercle du coffre, en bois ou plastique de 1 cm maximum. Tester avec le vrai masque, le vrai couvercle et tous les angles de pose.
- Marquer l'endroit de lecture sur le coffre (un cercle peint dans le thème du cirque) pour que les joueurs ne cherchent pas pendant dix minutes.
- Prévoir 2 ou 3 **leurres** à puce (faux masques, autres accessoires) : le lecteur répond « inconnu » et ça rend la recherche plus intéressante.

## Dépannage

| Problème | Piste |
|---|---|
| `NON DETECTE` au démarrage | Câblage SPI, alimentation 3,3 V, soudure des broches du RC522. |
| Rien ne se passe au scan | Étiquette trop loin, UID absent de `UID_LIST`, ou lecteur resté `valide` : envoyer `reset`. |
| Le lecteur ne s'arme pas à l'appel du 404 | `cirque/telephone/appel` n'est pas publié (vérifier Asterisk), ou le préfixe MQTT diffère. |
| `etat` reste `hors_ligne` | `MQTT_HOST` ou port faux, Mosquitto n'écoute pas sur le réseau (`listener 1883`, `allow_anonymous true`). |
| Pas de bip | Buzzer passif au lieu d'actif, ou `PIN_BUZZER` à `-1`. |
