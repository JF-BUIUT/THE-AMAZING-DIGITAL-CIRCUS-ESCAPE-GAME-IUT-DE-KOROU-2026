# 3. Mise en place des énigmes

Chaque énigme a **son dossier** dans [`enigmes/`](../enigmes/) avec : ce que les joueurs vivent, comment c'est construit, le code à reprendre, les réglages et les tests. Les programmes complets sont dans [`code/`](../code/) ; les dossiers d'énigmes pointent vers les bons fichiers et les bons passages.

| Dossier | Énigme | Technologies | Code principal |
|---|---|---|---|
| [`01-bonneteau`](../enigmes/01-bonneteau/README.md) | Bonneteau d'accueil | Page web | `code/portail-web/index.src.html` (objet `Bonneteau`) |
| [`02-ragatha-spectrogramme`](../enigmes/02-ragatha-spectrogramme/README.md) | Spectrogramme audio | Web Audio, faux Audacity | `index.src.html` (`?pc`, zone Ragatha) |
| [`03-jax-texte-cache`](../enigmes/03-jax-texte-cache/README.md) | Texte caché | Page web, DOM | `index.src.html` (zone Jax) |
| [`04-panneau-admin-et-404`](../enigmes/04-panneau-admin-et-404/README.md) | Mot de passe admin, plantage 404 | Page web, MQTT | `index.src.html` (`Game`) |
| [`05-kinger-dtmf`](../enigmes/05-kinger-dtmf/README.md) | Écoute des tonalités | Web Audio, Asterisk, téléphone IP | `index.src.html` (`DTMF`, `LIEUX`), `extensions.conf` |
| [`06-zooble-console`](../enigmes/06-zooble-console/README.md) | Console de pirate | Page web, base64, MD5 | `index.src.html` (`Terminal`, `FICHIERS`) |
| [`07-porte-exit-morse-gps`](../enigmes/07-porte-exit-morse-gps/README.md) | Morse → GPS → salle | Asterisk, synthèse vocale, fiche imprimée | `generer-voix-chirp.mjs`, `extensions.conf`, `outils/fiche-morse` |
| [`08-porte-m5stack`](../enigmes/08-porte-m5stack/README.md) | Jeu de timing | M5Stack, Wi-Fi, MQTT | `code/m5stack-exit/m5stack-exit.ino` |
| [`09-fin-qr-code`](../enigmes/09-fin-qr-code/README.md) | QR code piégé | nginx, Pi, MQTT | `sortie.html`, `pont-cirque.sh` |
| [`10-stm32-trames-messages`](../enigmes/10-stm32-trames-messages/README.md) | Trames / messages | STM32, USB série, MQTT | `code/stm32/`, `code/pi/stm32_mqtt_bridge.py` |
| [`socle-telephonie`](../enigmes/socle-telephonie/README.md) | Le fil conducteur : téléphone, appels, pont | Asterisk, MQTT, systemd | `code/telephone/` |

## Le bus MQTT : tous les messages

Préfixe : `cirque`. Les messages « retenus » sont conservés par le broker.

| Topic | Qui publie | Qui écoute | Contenu |
|---|---|---|---|
| `cirque/portail/etat` | portail (retenu) | pont STM32, tableaux de bord | `attente`, `phase1`…`phase3`, `chapiteau`, `404`, `carte`, `abstraction`, `fin_sortie`, `fin_qr`, `fin_scan`, `fin_prevention` |
| `cirque/portail/evenement` | portail | pont STM32, scores | `ticket_1`..`3`, `zone_1_resolue`, `lieu_1_valide`…, `appel_<n>`, `porte_attrapee`, `qr_scanne`, `sante_N`, `indice`… |
| `cirque/portail/cmd` | MJ, M5Stack, outils | portail | `reset`, `suivant`, `indice`, `victoire`, `sonner`, `scan`, `dire:<texte>`… |
| `cirque/portail/qr` | pont | portail | `scan` (un téléphone a ouvert `/sortie.html`) |
| `cirque/telephone/ligne/<n>` | portail (retenu) | Asterisk | `fermee`, `mission`, `ouverte`, `finie` |
| `cirque/telephone/sonner` | portail | pont | `606`, `707`, `808`, `code707`, `code808`, `deal`, `caine` |
| `cirque/telephone/appel` | Asterisk | portail | numéro appelé |
| `cirque/telephone/code` | Asterisk | portail | `606:ok`, `606:ko`… |
| `cirque/telephone/fin` | Asterisk | portail | `fin` (le téléphone a raccroché) |
| `cirque/telephone/deal` | Asterisk | portail | `oui` / `non` (offre de Caine) |
| `cirque/m5/cmd` | portail | M5Stack | `start`, `reset`, `gagner`, `facile`… |
| `cirque/m5/etat` | M5Stack (retenu) | portail | `attente`, `jeu`, `victoire`, `hors_ligne` |
| `cirque/m5/evenement` | M5Stack | — | `hit_1`..`3`, `rate_tot`, `rate_tard`, `faux`, `victoire` |
| `cirque/stm32/etat` | pont STM32 (retenu) | tableaux de bord | `hors_ligne`, `attente`, `etape3`, `termine` |
| `cirque/stm32/cmd` | MJ, outils | pont STM32 | `reset`, `etape1`..`3`, `gagner`, `test` |
| `cirque/stm32/signal` | pont STM32 | page `pc-reseau.html` | trames : texte en hexadécimal puis base64 |
| `cirque/stm32/evenement` | pont STM32 | — | `etape1_ok`, `etape3_armee`, `bouton_xN`, `erreur`, `epreuve_terminee`… |
| `cirque/scores` | portail (retenu) | scores | tableau JSON du classement |

Écouter tout le jeu : `mosquitto_sub -h <adresse du Pi> -t 'cirque/#' -v`.

## Changer les codes et les mots

| Quoi | Où |
|---|---|
| Les deux mots de la devise (RIEZ, DANSEZ) | paramètre d'URL `?mots=A,B` (le mot de passe admin les suit) |
| Les codes des lieux (9173, 1337, 2580) | `CONFIG.codes` dans `index.src.html` **et** `CODE_606`, `CODE_707`, `CODE_808` dans `extensions.conf` |
| La durée du chrono | `?duree=45` |
| L'adresse du broker | `?mqtt=ws://<adresse>:9001` |
| Les coordonnées GPS en morse | `MORCEAUX` dans `generer-voix-chirp.mjs` |

Après toute modification de `index.src.html`, fabriquer la page : `node build-portail.mjs` (génère `index.html` sans commentaires).
