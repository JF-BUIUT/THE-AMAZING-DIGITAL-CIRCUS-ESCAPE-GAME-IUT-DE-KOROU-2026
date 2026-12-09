# L'Incroyable Cirque Numérique : compte rendu final

Escape game connecté de 3 à 5 joueurs, inspiré de *The Amazing Digital Circus*. Tout le jeu tourne sur un **Raspberry Pi** : un portail web, une téléphonie IP (Asterisk), un bus **MQTT**, un **M5Stack**, une **boîte STM32** et un **QR code** piégé en fin de partie.

> **Auteurs** : Jonael (portail web, première énigme, téléphonie Asterisk) · Yali (serveur MQTT, M5Stack, boîte STM32, épreuve des trames / messages)
> ✏️ *À compléter : noms complets, groupe / promo, enseignant, année.*

> **Vidéo de mise en place** : voir [`videos/`](videos/README.md) (✏️ lien à ajouter).

## Lire le compte rendu

| # | Document | Contenu |
|---|---|---|
| 0 | [Introduction commune](docs/00-introduction.md) | Projet, scénario, architecture, technologies, répartition |
| 1 | [Mode d'emploi du jeu](docs/01-mode-emploi.md) | Préparer la salle, lancer une partie, dépanner |
| 2 | [Solutions des énigmes](docs/02-solutions.md) | Toutes les réponses (⚠️ spoilers) |
| 3 | [Mise en place des énigmes](docs/03-mise-en-place.md) | Un dossier par énigme dans [`enigmes/`](enigmes/), tous les messages MQTT |
| 4 | [Retours des testeurs](docs/04-retours-cobayes.md) | Résultats des parties du 3 et 4 décembre, améliorations (JPO, Saint-Malo) |
| 5 | [Conclusion commune](docs/05-conclusion.md) | Bilan, perspectives |
| 6 | [Installer le Raspberry Pi](docs/06-installation-raspberry.md) | Refaire tout le serveur de jeu depuis zéro |
| – | [CR de Jonael](cr-individuels/CR-Jonael.md) · [CR de Yali](cr-individuels/CR-Yali.md) | Comptes rendus individuels |

## Contenu du dépôt

```text
.
├── README.md                     ← vous êtes ici
├── docs/                         ← introduction, mode d'emploi, solutions, retours, conclusion, installation
├── cr-individuels/               ← un compte rendu par personne
├── enigmes/                      ← UN DOSSIER PAR ÉNIGME (explications + renvois vers le code)
│   ├── 01-bonneteau/   02-ragatha-spectrogramme/   03-jax-texte-cache/   04-panneau-admin-et-404/
│   ├── 05-kinger-dtmf/ 06-zooble-console/          07-porte-exit-morse-gps/
│   ├── 08-porte-m5stack/ 09-fin-qr-code/ 10-stm32-trames-messages/ socle-telephonie/
├── code/
│   ├── portail-web/              ← le portail (source commentée, build, voix, page de sortie)
│   ├── telephone/                ← Asterisk, pont MQTT, voix, sons, installation du Pi
│   ├── m5stack-exit/             ← firmware du M5Stack et simulateur
│   ├── rfid-lecteur/             ← lecteur RFID (prévu, non utilisé dans la version finale)
│   ├── pi/                       ← ponts Python du Pi (STM32 et scores)
│   └── stm32/                    ← ✏️ firmware de la boîte STM32 (à ajouter par Yali)
├── config-pi/                    ← fichiers de configuration du serveur, sans mot de passe
├── outils/                       ← fiches imprimables, scripts de déploiement
├── resultats/                    ← scores réels des équipes
└── videos/                       ← vidéo de mise en place
```

## Démarrage rapide (pour essayer le portail sans matériel)

1. Télécharger le dépôt, ouvrir `code/portail-web/index.html` dans Chrome ou Edge (aucune installation, aucun internet).
2. Cliquer pour entrer, puis **F9** pour le panneau du maître du jeu : il permet de **simuler les appels téléphoniques** et de passer les étapes.
3. Pour le vrai jeu : suivre [docs/06-installation-raspberry.md](docs/06-installation-raspberry.md), puis [docs/01-mode-emploi.md](docs/01-mode-emploi.md).

## Technologies

Raspberry Pi · MQTT (Mosquitto, WebSocket) · serveur web nginx · téléphonie IP SIP (Asterisk, PJSIP, G.711, DTMF) · M5Stack (ESP32) · STM32 (USB série) · QR code · synthèse vocale (Google Chirp 3 HD) · JavaScript, Python, Bash, C/C++ (Arduino), configuration Asterisk.

## Sécurité du dépôt

Aucun mot de passe, aucune clé d'API n'est publié : les fichiers de configuration contiennent des valeurs d'exemple (`MOT_DE_PASSE_TEL`, `MOT_DE_PASSE_DU_WIFI`). La clé de génération des voix se place dans un fichier `.env` **local** (modèle : [`outils/.env.example`](outils/.env.example)), jamais envoyé sur GitHub.
