# Étape 1 — Le portail web du Cirque Numérique

Un seul fichier, `index.html`, **100 % hors-ligne** : sons, musique, voix et dessins sont générés par le navigateur.

**Important : on ne modifie jamais `index.html`.** C'est `index.src.html` (la source commentée) qu'on édite, puis `node build-portail.mjs` fabrique `index.html` en retirant tous les commentaires (pour que les joueurs ne lisent rien d'utile avec Ctrl+U ou F12). Le script de déploiement le fait tout seul. Le seul commentaire visible est celui du mot de Jax, ajouté par le portail tout en haut du document pendant l'épreuve de Jax.
Aucune connexion internet n'est nécessaire dans la salle.

## Lancer le portail

- Test rapide : double-clic sur `index.html` (Chrome ou Edge conseillés).
- Servi par le Raspberry Pi (voir `telephone/install-rpi.sh`) : `http://10.122.6.193/` depuis le PC de la salle.
- En salle, en plein écran (mode kiosque) :

```
"C:\Program Files\Google\Chrome\Application\chrome.exe" --kiosk http://10.122.6.193/
```

Pour quitter le mode kiosque : `Alt+F4`.
Le premier clic des joueurs sur l'écran de démarrage débloque le son (obligatoire dans les navigateurs).

> **Touche F12 et Ctrl+A** : l'énigme de Jax (zone 2 du chapiteau) peut se résoudre avec Ctrl+A (sélectionner tout) ou F12. Ctrl+A fonctionne toujours. Si tu désactives F12 (stratégie du navigateur), c'est sans conséquence.
>
> **Casque audio** : l'énigme de Ragatha (zone 1) demande d'entendre le son. Branche un casque ou des enceintes sur le PC du portail.

## Déroulé et solutions (pour le maître du jeu)

Le web est l'**intro** du jeu (environ 16 à 18 minutes). L'escape game commence quand l'écran affiche le 404 : le téléphone, le GPS en morse et la porte EXIT se jouent ensuite dans la salle.

| Étape | Ce que font les joueurs | Récompense |
|---|---|---|
| Démarrage | Cliquer pour « entrer dans le cirque », puis sur **▶ COMMENCER L'AVENTURE** : c'est ce bouton qui lance le chrono de 45 min (pas de départ automatique) | — |
| **Accueil** (environ 3 min) : une seule aventure | | |
| Le bonneteau | Suivre le chapeau qui cache le ticket pendant le mélange (6 échanges), puis cliquer dessus. Chaque erreur = −2 santé mentale | ticket 🎫 (1re case sous le numéro) |
| **Grand chapiteau** (environ 8 min) : 2 zones, jouables **en parallèle** | | |
| Zone 1 — Ragatha 🧸 | Le portail ne fait qu'**écouter** la berceuse. Le fichier .wav est **déjà posé sur un autre PC** (page `?pc`, faux bureau) : les joueurs l'ouvrent dans **Audacity** et trouvent le spectrogramme (nom de la piste > Spectrogramme) : un mot est dessiné dans les fréquences aiguës | **RIEZ** |
| Zone 2 — Jax 🐰 | Une page de fausses pubs (qui se multiplient quand on les ferme). Un texte invisible est caché en bas : **Ctrl+A** le révèle (ou F12 → commentaire HTML). On le tape dans la fenêtre « Désinscription » | **DANSEZ** |
| Panneau admin | Quand les 2 mots sont trouvés, un bouton s'allume. Mot de passe : la devise de Caine, **les 2 mots dans l'ordre des zones** : `RIEZ DANSEZ` | → 404 |
| Finale | Caine panique, le site « plante » : fausse page d'erreur Apache, puis écran **404** : « Composez le 404 sur le téléphone » | → appel du 404 |
| **Carte du cirque** (après l'appel du 404) | 3 lieux : écoute DTMF (606, code 9173), console (707, code 1337), porte EXIT (808 : Pomni donne le 3e morceau d'un message codé sans en dire la nature ; mis bout à bout, les 3 morceaux donnent en morse la position GPS 5.160787, -52.653880, révélés par les indices ; il faut aller dans cette salle pour y trouver le code 2580). C'est le cirque qui appelle : la mission quand on clique sur un lieu, puis le code à taper dès qu'il est affiché (707) ou demandé par le bouton « J'ai le code » (808) ; seul Kinger (606) se rappelle à la main | → QR code piégé |

**La suite après le 404 (carte, téléphone, épreuves, fin au QR code) est décrite dans `../DEROULE.md`.** Le portail y réagit aux appels en direct : il faut qu'il soit servi par le Pi (MQTT connecté).

Dans chaque zone les joueurs saisissent le mot trouvé dans un champ « Mot trouvé ». Un mot bon ou faux se vérifie tout de suite (accents et majuscules sans importance).

- **Santé mentale à zéro** : mini-abstraction (monstre de pixels), puis l'aventure en cours recommence (le chapiteau revient sur son plan, les zones résolues sont conservées). Les erreurs coûtent de la santé mentale dans le bonneteau et à chaque code faux au téléphone.
- **Indices** : en accueil, après 55 s sans progrès. Dans le chapiteau, après 2 min 30 sans progrès, Caine donne l'indice de la première zone non résolue. Le MJ peut en demander un avec F9 (dans une zone ouverte : l'indice de cette zone). Chaque zone a 2 niveaux d'indices (2 zones : Ragatha et Jax). Celui de Ragatha explique comment utiliser Audacity.
- **Préparer l'autre PC (Ragatha)** : un ordinateur de la salle (même réseau que le Pi) où tu ouvres `http://<adresse du Pi>/?pc` en plein écran (F11). C'est un faux bureau : fichier `berceuse_de_ragatha.wav`, `LISEZ-MOI.txt` et une reproduction d'Audacity (menus, lecture, forme d'onde, menu de la piste avec Spectrogramme / Multi-vue). Rien à installer, les joueurs ne téléchargent rien, et le mot suit `?mots=`. Variante avec le vrai Audacity : `?berceuse` pour télécharger le .wav.
- **Tickets sous le numéro** : 1 pour le bonneteau, puis 1 par mot trouvé au chapiteau.
- **Classement du jour** : à la fin, résultat de l'équipe (temps, indices, erreurs, score = temps + 1 min par indice) et top 10, conservé par le Pi dans le message MQTT retenu `cirque/scores` (sans MQTT, dans le navigateur). Commandes MJ : « Vider le classement », « Aller au classement » (ou `classement`, `classement_effacer` sur `cirque/portail/cmd`).
- **Offre de Caine** : à 20 min de la fin, il appelle et propose un indice contre 2 min (1 = oui, 2 = non), une seule fois ; MJ : « Offre de Caine » (ou `deal`).
- **Fausses pistes** : le panneau EXIT qui s'enfuit, le webring, le livre d'or (Gangle y a perdu son *masque de comédie* : simple clin d'œil).
- **Chrono** : annonces à 10, 5 et 1 min. À zéro : fin « Abstraction totale ».
- **F5 sans danger** : la progression, les zones résolues et le chrono sont sauvegardés dans le navigateur.
- **Mots personnalisés** : `?mots=RIEZ,DANSEZ` (2 mots de 3 à 9 lettres, sans accents). Tout s'adapte : berceuse de Ragatha, texte caché de Jax et mot de passe admin. Par défaut les mots sont encodés dans le code pour ne pas être lisibles d'un coup d'œil.

## Panneau du maître du jeu : touche `F9`

Indice, **suivant / résoudre une zone** (dans le chapiteau, il valide la première zone non résolue ; une fois les 2 trouvées, il lance le 404), révéler le 404, déclencher une abstraction, pause/reprise du chrono, ±5 min, victoire,
son/voix on/off, **réinitialiser la partie** (à faire avant chaque nouvelle équipe), et « Faire parler Caine » (texte libre).

## Paramètres d'URL (optionnels)

| Paramètre | Effet |
|---|---|
| `?duree=60` | durée du chrono en minutes (`duree=0` = pas de chrono) |
| `?gm` | affiche le panneau MJ dès le chargement |
| `?son=0` / `?voix=0` | coupe le son / la voix de synthèse de Caine |
| `?mots=A,B` | change les 2 mots de la devise |
| `?mqtt=ws://10.122.6.193:9001` | adresse du broker MQTT (par défaut : le serveur qui héberge la page, port 9001). `?mqtt=` vide = désactivé |
| `?prefix=cirque` | préfixe des topics MQTT (défaut : `cirque`) |

Exemple : `index.html?mqtt=ws://10.122.6.193:9001&duree=45`

## MQTT (pour relier le portail au reste de la salle)

Le portail embarque un mini-client MQTT 3.1.1 sur WebSocket (aucune bibliothèque externe).

| Topic | Sens | Contenu |
|---|---|---|
| `cirque/portail/etat` | publié (retenu) | `attente`, `phase1`, `phase2`, `phase3`, `chapiteau`, `404`, `carte`, `abstraction`, `fin_sortie`, `fin_qr`, `fin_scan`, `fin_prevention` |
| `cirque/portail/evenement` | publié | `ticket_1`..`ticket_3`, `chapiteau`, `zone_1_resolue`, `zone_2_resolue`, `admin_ouvert`, `admin_refuse`, `numero_revele`, `carte`, `appel_<n>`, `piege_<id>`, `coffre_ouvert`, `lieu_1_valide`..`lieu_4_valide`, `porte_1`..`porte_3`, `porte_attrapee`, `qr_scanne`, `prevention`, `easter_egg_<id>`, `sante_N`, `indice`, `exit_clique` |
| `cirque/portail/cmd` | écouté | `reset`, `suivant`, `resoudre`, `indice`, `abstraction`, `pause`, `reprendre`, `zone1`, `zone2`, `carte`, `lieu1`..`lieu4`, `appel:<n>`, `code:<n>`, `sonner`, `scan`, `plus5`, `moins5`, `victoire`, `son_on`, `son_off`, `voix_on`, `voix_off`, `dire:<texte>` |
| `cirque/telephone/ligne/<n>` | publié (retenu) | `fermee`, `ouverte`, `finie` : lu par Asterisk avant de répondre |
| `cirque/telephone/appel`, `cirque/telephone/code` | écouté | publiés par Asterisk (`606`, `606:ok`...) |
| `cirque/telephone/sonner` | publié | `606`, `707`, `808` (missions), `code707`, `code808` (le personnage demande le code à taper), `deal` (offre de Caine), `caine` : le pont du Pi fait sonner le téléphone |
| `cirque/telephone/deal` | écouté | `oui` ou `non` : réponse à l'offre de Caine (publié par Asterisk) |
| `cirque/scores` | publié et écouté (retenu) | classement du jour, tableau JSON |
| `cirque/portail/qr` | écouté | `scan` : publié par le pont quand un téléphone ouvre `/sortie.html` |
| `cirque/m5/cmd`, `cirque/m5/etat` | publié / écouté | `start` lance la porte EXIT sur le M5Stack s'il est en ligne |

Le M5Stack publie `victoire` sur `cirque/portail/cmd` quand la porte est attrapée : le portail passe à la fin (QR code).
Les commandes publiées en « retenu » sont ignorées volontairement (pour éviter qu'un vieux `reset` se rejoue).
Les commandes `dire:` ne sont prononcées qu'une fois que les joueurs sont entrés dans le cirque.

Configuration Mosquitto (`mosquitto.conf`) pour accepter le navigateur (déjà faite par `telephone/install-rpi.sh`) :

```
listener 1883
listener 9001
protocol websockets
allow_anonymous true
```

Test depuis un PC : `mosquitto_pub -h 10.122.6.193 -t cirque/portail/cmd -m indice`

## Voix de Caine (facultatif)

Par défaut Caine parle avec la voix française de synthèse du navigateur. Pour une voix plus naturelle, `generer-voix-portail.mjs` pré-enregistre ses phrases avec les voix Google Chirp 3 HD (voix « Puck »). Le portail joue alors les fichiers du dossier `voix\` ; toute phrase sans fichier (texte libre `dire:`, indices composés par le jeu) retombe sur la voix du navigateur.

```powershell
node generer-voix-portail.mjs --liste                       # affiche les 102 phrases repérées, sans clé ni réseau
node --env-file=../.env generer-voix-portail.mjs            # génère les fichiers manquants (reprise possible)
node --env-file=../.env generer-voix-portail.mjs --voix=Fenrir --force   # autre voix, tout régénérer
```

- Prérequis : Node.js 20.6+, et un fichier `.env` **à la racine du projet** (modèle : `.env.example`), pas dans `portail-web` : le Pi sert ce dossier tel quel. Le script de déploiement n'envoie d'ailleurs que `index.html` et `voix\`.
- Après avoir changé un texte du jeu, relance le script : seules les nouvelles phrases sont générées.
- Les fichiers du dossier `voix/` (164 fichiers) ne sont **pas** dans ce dépôt : ils se régénèrent avec ce script (clé Google nécessaire). Sans eux, le portail retombe sur la voix de synthèse du navigateur : le jeu reste jouable.