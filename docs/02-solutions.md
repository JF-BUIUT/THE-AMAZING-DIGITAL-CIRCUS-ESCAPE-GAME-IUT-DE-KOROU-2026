# 2. Solutions des énigmes

> ⚠️ **Spoilers.** Ce document donne toutes les solutions. Les codes sont ceux de la configuration actuelle ; ils se changent dans `CONFIG.codes` (portail) et `CODE_xxx` (plan de numérotation Asterisk), voir [03-mise-en-place.md](03-mise-en-place.md).

## Vue d'ensemble

| # | Épreuve | Support | Solution |
|---|---|---|---|
| 1 | Bonneteau | Portail | Suivre le bon chapeau → un **ticket** |
| 2 | Ragatha | 2e PC (faux Audacity) | Mot **RIEZ** (dans le spectrogramme) |
| 3 | Jax | Portail | Mot **DANSEZ** (texte caché) |
| 4 | Panneau admin | Portail | Mot de passe **`RIEZ DANSEZ`** → plantage 404 |
| 5 | Appel du 404 | Téléphone | Composer le **404** → la carte s'ouvre |
| 6 | Lieu 1, Kinger (606) | Téléphone + portail | Code **9173** |
| 7 | Lieu 2, Zooble (707) | Console du portail | Code **1337** |
| 8 | Lieu 3, Pomni (808) | Téléphone + morse + salle | Morse → GPS → salle → code **2580** |
| 9 | Porte EXIT | M5Stack | Attraper la porte **3 fois** |
| 10 | Fin | QR code | Ne pas se faire piéger : message de prévention |
| 11 | Trames / messages | STM32 | Décoder la trame (base64 puis hexadécimal) → `ACK=n` → appuyer n fois sur le bouton |

---

## 1. Bonneteau

Trois chapeaux, un ticket caché sous l'un d'eux, 6 échanges. Il suffit de **suivre des yeux le chapeau** puis de cliquer dessus. Chaque erreur coûte 2 points de « santé mentale ». Récompense : un ticket, affiché sous le numéro d'urgence.

## 2. Zone Ragatha : le spectrogramme

Sur **un autre PC**, un faux bureau (page `?pc`) montre le fichier `berceuse_de_ragatha.wav` ouvert dans une reproduction d'**Audacity**. Le portail, lui, ne fait que *jouer* la berceuse.

**Solution** : dans Audacity, cliquer sur le **nom de la piste** → **Spectrogramme**. Un mot est dessiné dans les fréquences aiguës : **RIEZ**.

Principe : on peut « dessiner » du texte dans un spectrogramme en synthétisant un son dont l'énergie, à chaque instant, suit la forme des lettres. À l'oreille, on n'entend qu'une berceuse un peu sifflante ; à l'écran du spectrogramme, on lit le mot.

## 3. Zone Jax : le texte caché

Une page de fausses publicités qui se multiplient quand on les ferme. Jax prétend qu'il existe un mot de passe de désinscription, mais il « ment tout le temps ».

**Solution** : un texte invisible est caché en bas de la page. **Ctrl + A** (tout sélectionner) le fait apparaître, ou **F12** (outils du navigateur) puis lecture du commentaire HTML : « …le mot de passe de désinscription est **DANSEZ** ». On le tape dans la fenêtre « Désinscription ».

## 4. Panneau d'administration

Quand les deux mots sont trouvés, le panneau d'administration de Caine s'ouvre. Mot de passe : **la devise de Caine, les 2 mots dans l'ordre des zones** → `RIEZ DANSEZ`. Le site « plante » ensuite : fausse page d'erreur, puis un écran **404** : « Composez le 404 sur le téléphone ».

## 5. Le 404

Décrocher le téléphone et composer **404**. Gangle raconte ce qui s'est passé, puis raccroche : **la carte du cirque s'ouvre** (trois lieux).

## 6. Lieu 1 : le Fort de Kinger (606), l'écoute DTMF

Dès que les joueurs cliquent sur le lieu, **Kinger appelle** et fait entendre deux fois 4 tonalités de touches de téléphone.

**Solution** : chaque touche d'un téléphone produit **deux fréquences** (une grave pour la ligne, une aiguë pour la colonne) : c'est le **DTMF**.

| | 1209 Hz | 1336 Hz | 1477 Hz |
|---|---|---|---|
| **697 Hz** | 1 | 2 | 3 |
| **770 Hz** | 4 | 5 | 6 |
| **852 Hz** | 7 | 8 | 9 |
| **941 Hz** | * | 0 | # |

Les joueurs peuvent comparer à l'oreille avec le clavier à l'écran (chaque touche joue son son) ou lire le **spectre** dans le portail (chaque touche = deux traits). Code : **9173**. Il se tape en **rappelant le 606** (c'est le seul lieu sans rappel automatique).

**Récompense** : Kinger donne le **morceau 1** du message codé.

## 7. Lieu 2 : la Salle des machines (707), la console

Zooble appelle, puis la console de Caine s'ouvre à l'écran. Rien n'est réellement exécuté : c'est une simulation.

| Étape | Commande | Ce qu'on découvre |
|---|---|---|
| 1 | `aide`, `ls` | liste des fichiers : `LISEZMOI.txt`, `journal.log`, `note.txt`, `hash.txt`, `residents.txt` (et `.sortie_secrete`, visible avec `ls -a`) |
| 2 | `cat note.txt` | un texte encodé |
| 3 | `decode note.txt` | **base64** : le mot de passe de l'ancien coffre est **bouffon** |
| 4 | `coffre bouffon` | « mot de passe expiré, changé à 03:13 » |
| 5 | `cat hash.txt` | une **empreinte MD5** du nouveau mot de passe |
| 6 | `crack hash.txt residents.txt` | attaque **par dictionnaire** animée : le mot trouvé est **bubble** |
| 7 | `coffre bubble` | le coffre s'ouvre : code **1337** |

Dès que le coffre est ouvert, **Zooble rappelle toute seule** : il suffit de taper `1337` au clavier du téléphone.

Commandes bonus : `grep`, `md5`, `whoami`, `sudo`, `rm` (coûte 1 point), `ping`, `nmap`, `sl`, `hack`, `ls -a` (fichier caché). La touche **Tab** complète les commandes.

**Récompense** : le **morceau 2** du message codé.

## 8. Lieu 3 : la porte EXIT (808), morse → GPS → salle

Quand les lieux 1 et 2 sont finis, la porte EXIT apparaît sur la carte. En cliquant dessus, un « numéro inconnu » appelle : Caine se moque, puis Pomni pirate la ligne et lit le **3e morceau** du message codé, sans savoir ce que c'est.

**Ni Pomni ni l'écran ne disent que c'est du morse ni du GPS** : les indices du portail l'apprennent progressivement.

Les trois morceaux, mis bout à bout (dans l'ordre Kinger, Zooble, Pomni), se décodent avec la **fiche morse** (chiffres, point, tiret) :

| Morceau | Source | Décodé |
|---|---|---|
| 1 | Kinger (606) | `5.1607` |
| 2 | Zooble (707) | `87` puis, après une longue pause, `-52.` |
| 3 | Pomni (808) | `653880` |

Bout à bout : `5.1607` + `87` = **5.160787** ; `-52.` + `653880` = **-52.653880**. Ce sont des **coordonnées GPS** (latitude, longitude). Une application de cartes donne un lieu : **la salle où les joueurs doivent aller**. Un code à 4 chiffres y est affiché : **2580**.

Les joueurs cliquent ensuite sur **« J'ai le code : appelez-moi »** : Pomni rappelle et le code se tape au clavier du téléphone.

> **Pour réutiliser le jeu dans un autre lieu** : changer les coordonnées dans `MORCEAUX` de `code/telephone/generer-voix-chirp.mjs`, régénérer les sons, et afficher le code dans la nouvelle salle (voir [enigmes/07-porte-exit-morse-gps](../enigmes/07-porte-exit-morse-gps/README.md)).

## 9. La porte EXIT sur le M5Stack

Trois **repères** sont affichés au-dessus des boutons A, B et C. La porte EXIT traverse l'écran en courant ; il faut appuyer sur le bouton **au moment où elle passe dans son repère**. Trois réussites sont nécessaires (de plus en plus rapides). Un faux « EXLT » violet apparaît à la dernière : ne pas appuyer dessus. Les erreurs élargissent les repères : la partie reste gagnable.

## 10. La fin : le QR code piégé

« SORTIE TROUVÉE ! » s'affiche, puis un **QR code** plein écran : « Scannez pour quitter la simulation ». Le scanner ouvre une page qui redirige vers un **rickroll** (YouTube). Pendant ce temps, l'écran des joueurs montre 60 secondes de faux téléchargement (« Envoi de vos photos à Caine… »), puis le message de prévention :

> **« Il ne faut jamais scanner un QR code sans en être sûr. »**

avec 4 conseils (ne rien saisir, vérifier l'adresse, etc.).

## 11. Trames / messages (STM32)

Au 808, la boîte envoie des trames que les joueurs lisent sur le PC réseau. Il faut décoder une trame (base64 puis hexadécimal), trouver `ACK=n` et appuyer n fois sur le bouton, n allant de 2 à 6. La boîte affiche alors le dernier morceau de coordonnées : latitude 5.160787, longitude -52.653880. Dans la salle de cette position se trouve le code 2580 de la porte EXIT. Les indices sont dans [la notice de l'énigme 10](../enigmes/10-stm32-trames-messages/README.md#indices).

---

## Apprentissage en cybersécurité

Plusieurs notions de sécurité sont **manipulées** par les joueurs, pas seulement citées :

| Notion | Où | Ce que les joueurs font |
|---|---|---|
| Écoute d'un signal, DTMF | Lieu 1 | Retrouver un code à partir de tonalités |
| Stéganographie audio | Ragatha | Lire un mot caché dans un spectrogramme |
| Informations cachées dans le code d'une page | Jax | Révéler du texte invisible, lire un commentaire HTML |
| Encodage ≠ chiffrement | Console | Décoder du base64 (aucune clé) |
| Hachage faible et attaque par dictionnaire | Console | Retrouver un mot de passe à partir d'une empreinte MD5 |
| Mauvaises pratiques de mot de passe | Jax (« mon mot de passe, c'est motdepasse ») | Constat : ne jamais faire ça |
| Hameçonnage par QR code | Fin | Se faire piéger, puis recevoir les bons réflexes |
| Journaux (logs) révélateurs | Console (`journal.log`) | Lire des tentatives de connexion échouées |

**Parades expliquées dans le jeu** : un vrai service ne demande jamais votre mot de passe ; ne jamais scanner un QR code inconnu ; ne rien saisir sur une page ouverte par un QR code.

✏️ *À renforcer si besoin pour la version finale : expliquer explicitement « utiliser un mot de passe long, absent des dictionnaires, et un hachage salé et lent (bcrypt, argon2) à la place du MD5 ».*
