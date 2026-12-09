# Compte rendu individuel : Jonael

> ✏️ **À relire par Jonael** : ce compte rendu est rédigé à la première personne à partir des fichiers du projet, de l'historique des modifications et des résultats des parties. Ajuster les formulations, ajouter ce qui manque (photos du montage, captures d'écran, temps passé).

## 1. Introduction

Mon rôle dans le projet « L'Incroyable Cirque Numérique » a été de concevoir et réaliser **le portail web du jeu** (l'écran que regardent les joueurs et qui garde l'état de la partie), **les premières épreuves**, et **la téléphonie** : le serveur Asterisk, le téléphone IP, les voix des personnages et le pont qui relie le portail au téléphone. Yali s'est occupé du serveur MQTT, du M5Stack et de la boîte STM32 (voir [son compte rendu](CR-Yali.md)).

Mon objectif était un jeu **autonome** : les joueurs avancent seuls, guidés par des appels téléphoniques, et le maître du jeu n'intervient qu'en cas de blocage.

## 2. Travail réalisé

### 2.1 Le portail web (`code/portail-web/`)

**Choix de conception.** Une **seule page HTML hors-ligne** (HTML + CSS + JavaScript, sans bibliothèque ni internet) :
- elle ne dépend d'aucun service externe : le jeu fonctionne même si le réseau de l'école tombe ;
- les sons (musique, bruitages) sont **synthétisés** par le navigateur (Web Audio) ;
- le fichier source `index.src.html` est commenté ; un script `build-portail.mjs` fabrique `index.html` **sans commentaires**, pour que les joueurs ne trouvent rien d'utile avec `Ctrl+U` ou `F12`.

**Organisation du code** (objets JavaScript) :

| Objet | Rôle |
|---|---|
| `CONFIG`, `Store` | Paramètres d'URL, sauvegarde de la partie dans le navigateur (F5 sans danger) |
| `Sound`, `Caine` | Sons synthétisés, voix et bulle de dialogue de Caine |
| `Stability`, chrono | Jauge de santé mentale, chrono, annonces à 10, 5 et 1 minute |
| `Bonneteau`, zones Ragatha / Jax | Premières épreuves (voir `enigmes/01` à `03`) |
| `LIEUX`, `Monde` | Les trois lieux de la carte, leur état et leurs indices |
| `Phone` | File d'appels sortants, états « ça sonne / en ligne / personne » |
| `Terminal` | Console de pirate (`enigmes/06`) |
| `Porte`, `Scores`, `Fin` | Porte EXIT à l'écran, classement, QR code et prévention |
| `MQTT` | Mini-client MQTT 3.1.1 sur WebSocket **écrit à la main** (aucune bibliothèque) |
| `GM` | Panneau du maître du jeu (F9) |

**La machine à états des lieux.** Chaque lieu passe par des états : `0` fermé → `1` mission à donner → `2` épreuve ouverte → `3` code trouvé → `4` validé. Le portail publie l'état de chaque ligne en MQTT (message retenu `telephone/ligne/<n>`), et Asterisk le lit avant de répondre : c'est ce qui permet au même numéro de jouer la mission, demander le code ou dire « ligne fermée ».

**Extrait (mini-client MQTT, publication d'un événement)** : toutes les actions importantes du jeu sont publiées avec `MQTT.pubT('portail/evenement', ...)`, ce qui permet de **rejouer et déboguer une partie** en écoutant `cirque/#`.

### 2.2 La téléphonie (`code/telephone/`)

- **Asterisk (PJSIP)** : un seul poste, le `100`, qui est le téléphone IP. Le plan de numérotation [`extensions.conf`](../code/telephone/asterisk/extensions.conf) est commenté (voir [enigmes/socle-telephonie](../enigmes/socle-telephonie/README.md)).
- **Le pont** [`pont-cirque.sh`](../code/telephone/pont-cirque.sh) (service systemd `cirque-pont`) fait trois choses : faire sonner le téléphone quand le portail le demande ; fabriquer le QR code de la fin ; signaler au portail qu'un téléphone a ouvert `/sortie.html`.
- **Les voix** : génération automatique de tous les messages avec Google Chirp 3 HD, une voix par personnage, converties au format du téléphone. Le morse est généré par le même script.
- **Évolution majeure en cours de projet** : au départ, les joueurs devaient **rappeler eux-mêmes** pour taper un code. Après nos premiers tests, j'ai fait en sorte que **le cirque appelle** : la mission quand on clique sur un lieu, le code dès qu'il est affiché. Seuls Kinger (dont le code se déchiffre) et la porte EXIT (le code est dans une salle) gardent un rappel manuel.

### 2.3 Les épreuves dont je suis l'auteur

Bonneteau, Ragatha (spectrogramme), Jax (texte caché), panneau admin, Kinger (DTMF), console de Zooble (base64, MD5), porte EXIT (morse → GPS), fin au QR code. Chacune est détaillée dans son dossier de [`enigmes/`](../enigmes/).

### 2.4 Les fiches imprimables (`outils/`)

Fiche du maître du jeu (2 pages A4 : liste de contrôle, numéros, codes, solutions + « guide de survie » pour les joueurs), fiche morse (1 page A4, PDF), flyer.

## 3. Câblage et réseau

Ma partie n'a pas de câblage électronique ; elle a une **architecture réseau**.

```text
 PC portail  ─(Wi-Fi école)─┐
 PC Audacity ─(Wi-Fi école)─┤
 M5Stack     ─(Wi-Fi école)─┼── Raspberry Pi (wlan0 : 10.122.6.193)
 Smartphone  ─(Wi-Fi école)─┘          │ eth0 : 192.168.50.1/24
                                       │ (DHCP intégré, câble Ethernet direct)
                                  Téléphone IP (192.168.50.136)
```

- Le téléphone est branché par **câble Ethernet directement sur le Pi** : il n'est donc pas dépendant du réseau de l'école. NetworkManager passe l'interface `eth0` en mode `shared` : le Pi lui distribue une adresse (`192.168.50.10–254`).
- Le Pi reste sur le **Wi-Fi de l'école** (accès SSH et portail) : seul son interface filaire est modifiée.
- Le profil réseau de référence est dans [`config-pi/reseau/`](../config-pi/reseau/).

Réglages du compte SIP du téléphone : voir [docs/06-installation-raspberry.md](../docs/06-installation-raspberry.md), partie 5.

## 4. Programmes sources

| Fichier | Rôle | Commentaires |
|---|---|---|
| `code/portail-web/index.src.html` | Portail complet (≈3 100 lignes) | Commenté par sections |
| `code/portail-web/build-portail.mjs` | Retire les commentaires pour fabriquer `index.html` | Commenté |
| `code/portail-web/generer-voix-portail.mjs` | Pré-enregistre les phrases de Caine | Commenté |
| `code/telephone/asterisk/extensions.conf` | Plan de numérotation | Commenté ligne à ligne |
| `code/telephone/asterisk/pjsip.conf` | Déclaration du poste 100 | Commenté |
| `code/telephone/pont-cirque.sh` | Pont MQTT / Asterisk / QR | Commenté |
| `code/telephone/generer-voix-chirp.mjs` | Voix et morse | Commenté |
| `code/telephone/install-rpi.sh` | Installation automatique du Pi | Commenté |
| `outils/maj-rpi.ps1`, `deployer-rpi.ps1` | Déploiement depuis Windows | Commenté |

## 5. Tests, résultats et débogage

### 5.1 Méthode
- **Tester sans matériel** : le portail se lance en double-cliquant sur `index.html` ; les appels sont **simulés** par le panneau MJ (F9) ou en publiant `cirque/portail/cmd appel:606`.
- **Tester Asterisk sans téléphone** : un canal « Local » simule un appelant qui compose un code : `channel originate Local/1@testsink extension code707@missions`, ce qui ne fait sonner aucun vrai téléphone.
- **Espionner le jeu** : `mosquitto_sub -h <Pi> -t 'cirque/#' -v` montre tous les événements, avec l'heure.
- **Capturer le réseau** : un petit script Python (socket brute sur `eth0`) affiche les paquets SIP et RTP échangés avec le téléphone.

### 5.2 Problèmes rencontrés et solutions

| # | Problème observé | Démarche | Solution |
|---|---|---|---|
| 1 | Le **code morse** était trop rapide et trop long pour être noté | Écoute du message complet, constat : 6 chiffres à 0,12 s par point | Point à **0,25 s** et message en **3 morceaux** donnés au fil des épreuves ; le script **vérifie** que l'assemblage redonne bien le GPS |
| 2 | Le portail affichait « **Personne n'a décroché** » alors que les joueurs étaient au téléphone | Lecture du journal MQTT : l'appel était bien reçu mais l'écran ne savait pas que la ligne était occupée | Nouvel état **« EN LIGNE »** (`liveLieu`) |
| 3 | Un appel **raccroché en plein milieu** laissait le portail muet | Constat : l'événement de fin n'était publié que si l'appel finissait normalement | L'extension `h` ajoutée **dans chaque contexte** du plan de numérotation |
| 4 | Le portail **sonnait pour rien** | Les missions sonnaient dès l'ouverture d'un lieu | Elles sonnent maintenant **au clic** sur le lieu ; le code sonne dès qu'il est affiché |
| 5 | Le **téléphone IP ne sonnait pas** alors qu'on pouvait appeler le serveur | `pjsip show contacts` vide + journal `Could not create dialog to invalid URI '100'` | Le téléphone n'était pas **enregistré** : un appel sortant n'en a pas besoin, un appel entrant si. Réenregistrement **toutes les 2 minutes** (`default/maximum_expiration=120`) |
| 6 | Les **chiffres tapés** semblaient ignorés pendant un test | Capture réseau : le téléphone envoie bien des événements DTMF (RFC 4733, type 101), en phase avec ce qu'Asterisk négocie | Le défaut venait de **mon test** : `Playback()` ignore les touches ; le vrai dialplan utilise `Read()`. Le test réel avec le code `1337` a fonctionné (`707:ok`) |
| 7 | **Enregistrement perdu** au redémarrage du Pi | Heure erronée au démarrage (pas de pile RTC), puis saut d'horloge | Procédure : allumer le Pi, attendre 2 min, puis le téléphone ; réenregistrement rapide |
| 8 | **Durée** du jeu différente de l'objectif | Les parties réelles ont duré 12 à 25 min (voir [04-retours-cobayes](../docs/04-retours-cobayes.md)) | Chrono réglable (`?duree=`) ; pistes d'amélioration dans le bilan |

### 5.3 Résultats des parties
Voir [04-retours-cobayes](../docs/04-retours-cobayes.md) : **8 équipes sur 8** ont terminé le jeu, en **17 min en moyenne** (de 11 min 48 s à 25 min).

### 5.4 Test avec le vrai téléphone (session du 1er décembre)
| Test | Résultat |
|---|---|
| Sonnerie de la mission de Kinger (606) | Sonne en 1 s, décroché, message joué en entier, fin remontée au portail |
| Appel « code » de Zooble | Sonne, voix jouée ; saisie de `1337` acceptée (`telephone/code 707:ok`), bravo et morceau de morse joués |
| Réception du DTMF | Confirmée par capture réseau |

## 6. Avancement du projet

| Élément | État |
|---|---|
| Portail web complet | ✅ Terminé, testé en parties réelles |
| Téléphonie Asterisk + pont | ✅ Terminée, testée avec le vrai téléphone |
| Voix et morse | ✅ Générés et déployés |
| Fiches imprimables | ✅ |
| Réseau du téléphone (câble direct) | ✅ |
| Rappel Pomni (808) et rejeu des morceaux en morse | ⚠️ Écrits et testés en simulation, pas encore testés avec un humain sur le vrai téléphone |
| Vidéo de mise en place | ❌ À tourner |

## 7. Ce que je changerais après les tests

1. Rendre les **indices plus visibles** pour les joueurs (peu demandés pendant les parties).
2. Ajouter un **module RTC** au Pi, ou régler l'heure par un serveur NTP local.
3. Prévoir un **réseau dédié** au jeu.
4. Adapter les coordonnées et la salle pour **Saint-Malo**.
5. Ajouter une **sauvegarde automatique** de la configuration du Pi.

## 8. Outils utilisés

Pour avancer rapidement, j'ai utilisé **un assistant d'intelligence artificielle (Claude Code)** pour écrire et déboguer une grande partie du code, rédiger les messages vocaux et analyser les journaux. Je définissais les besoins (parcours des joueurs, règles du jeu, changements après chaque test), je **testais moi-même** sur le matériel, et je validais chaque évolution. ✏️ *À relire : adapter cette phrase pour qu'elle reflète exactement votre travail et la règle de votre établissement sur l'usage de l'IA.*

Autres outils : navigateur Chrome/Edge (portail), Node.js (scripts de génération), SSH, `mosquitto_sub/pub`, `asterisk -rx`, Audacity, GitHub.

## 9. Conclusion personnelle

Ce projet m'a appris à **relier des technologies très différentes** (une page web, un serveur de téléphonie, un bus de messages et du matériel) en s'appuyant sur un seul protocole simple, MQTT. Le point le plus formateur a été le **débogage méthodique** : écouter le bus, capturer le réseau, tester sans le matériel réel, et ne corriger qu'une fois la cause trouvée (le téléphone qui « ne reçoit pas les appels » était en réalité un problème d'enregistrement, pas de son ni de réseau).

✏️ *Ajouter ici une phrase personnelle : ce qui a été difficile, ce dont vous êtes le plus fier.*
