# Introduction commune

> ✏️ **À COMPLÉTER par les deux auteurs** : relire et ajuster le ton ; ajouter le contexte exact du module (nom du cours, année, enseignant).

## 1. Le projet

Dans le cadre de notre formation (IUT, département Réseaux & Télécommunications), nous avons conçu et réalisé un **escape game connecté** : un jeu d'évasion de 3 à 5 joueurs dont le déroulement est piloté par des objets communicants et un serveur de jeu. Le cahier des charges impose :

- plusieurs technologies qui **communiquent entre elles** (MQTT, Raspberry Pi, M5Stack, serveur web, téléphonie IP…) ;
- un **serveur de jeu** qui centralise l'état de la partie ;
- une durée de jeu de **25 minutes** (nous avions d'abord prévu 45 minutes, voir le bilan dans [04-retours-cobayes.md](04-retours-cobayes.md)) ;
- des énigmes claires, avec des indices disponibles ;
- un compte rendu permettant à d'autres personnes de **refaire le jeu**.

Notre jeu s'appelle **« L'Incroyable Cirque Numérique »**. Il s'inspire de la série *The Amazing Digital Circus*.

## 2. Le scénario

Les joueurs sont « aspirés » dans un cirque numérique dirigé par **Caine**, une intelligence artificielle capricieuse. Pour s'échapper, ils doivent :

1. **entrer dans le système** : un bonneteau, puis deux énigmes informatiques (un spectrogramme audio et un texte caché dans une page web) donnent le mot de passe du panneau d'administration de Caine ;
2. **provoquer un plantage** (erreur 404) qui fait apparaître un **téléphone** : c'est le fil conducteur du jeu, car **c'est le cirque qui appelle les joueurs** ;
3. **résoudre trois lieux** de la carte : l'écoute de tonalités téléphoniques (DTMF), une console de pirate (base64, hachage MD5, dictionnaire), puis la porte EXIT, dont le code est caché dans un message en morse qui donne une position GPS ;
4. **attraper la porte EXIT** sur un M5Stack (jeu de timing) ;
5. tomber sur un **QR code piégé** : le scanner mène à un « rickroll », puis le jeu affiche un message de prévention (« il ne faut jamais scanner un QR code sans en être sûr »).

Le chemin complet est décrit dans [01-mode-emploi.md](01-mode-emploi.md) et toutes les solutions dans [02-solutions.md](02-solutions.md).

## 3. Architecture générale

```mermaid
flowchart LR
  subgraph Salle
    J[Joueurs] --- PC[PC portail<br/>navigateur plein écran]
    J --- TEL[Téléphone IP<br/>poste 100]
    J --- M5[M5Stack<br/>porte EXIT]
    J --- STM[Boîte STM32]
    J --- PH[Téléphone du joueur<br/>QR code]
  end
  subgraph Pi[Raspberry Pi - serveur de jeu]
    NG[nginx<br/>portail web]
    MQ[(Mosquitto<br/>MQTT 1883 + WS 9001)]
    AST[Asterisk<br/>PJSIP]
    PONT[cirque-pont]
    BR[pont STM32<br/>série vers MQTT]
    SC[scores<br/>equipes.csv]
  end
  PC -- HTTP --> NG
  PC <-- WebSocket 9001 --> MQ
  TEL <-- SIP / RTP --> AST
  AST <-- publish --> MQ
  PONT <-- subscribe / publish --> MQ
  PONT -- originate --> AST
  M5 <-- Wi-Fi, MQTT 1883 --> MQ
  STM -- USB série --> BR
  BR <--> MQ
  SC <--> MQ
  PH -- HTTP /sortie.html --> NG
  NG -- journal d'accès --> PONT
```

**Principe : le portail web est le « cerveau » du jeu.** Il garde l'état de la partie (lieux ouverts, codes, chrono, santé mentale) et publie chaque changement sur MQTT. Les autres modules n'ont qu'un rôle : produire un événement (un appel reçu, un code tapé, une porte attrapée) ou en exécuter un (faire sonner le téléphone, lancer le jeu du M5Stack).

### Technologies utilisées

| Technologie | Rôle dans le jeu |
|---|---|
| **Raspberry Pi** | Serveur de jeu : héberge tous les services ci-dessous |
| **MQTT (Mosquitto)** | Bus de messages entre tous les modules (ports 1883 et 9001 WebSocket) |
| **Serveur web nginx + page web** | Portail du jeu (une seule page hors-ligne), page de sortie du QR code |
| **Téléphonie IP (Asterisk, SIP/PJSIP, G.711)** | Appels des personnages, saisie des codes au clavier (DTMF), messages vocaux |
| **M5Stack (ESP32)** | Mini-jeu de timing « attraper la porte EXIT » |
| **STM32** | Boîte d'épreuve physique reliée au Pi par USB, pont série vers MQTT |
| **QR code** | Fin du jeu : redirection vers la page piégée |

### Qui parle à qui (liaisons entre technologies différentes)

1. Téléphone IP → Asterisk → **MQTT** → portail web (appel reçu, code tapé, fin d'appel).
2. Portail web → **MQTT** → pont `cirque-pont` → Asterisk → téléphone IP (faire sonner).
3. M5Stack → **MQTT** → portail web (victoire) et portail web → MQTT → M5Stack (démarrage).
4. STM32 → USB série → pont Python → **MQTT** → portail web (et l'inverse).
5. Téléphone du joueur → nginx → journal d'accès → pont → **MQTT** → portail web (QR code scanné).

## 4. Répartition du travail

| Personne | Parties réalisées |
|---|---|
| **Jonael** | Portail web (toutes les épreuves du portail, la carte, le chrono, le panneau du maître du jeu), première énigme, téléphonie Asterisk (plan de numérotation, voix, pont MQTT/Asterisk, QR code), fiches imprimables |
| **Yali** | Serveur MQTT (Mosquitto), tout ce qui concerne le M5Stack, boîte STM32 et épreuve des trames / messages |

Chaque auteur a rédigé son propre compte rendu : [CR de Jonael](../cr-individuels/CR-Jonael.md) et [CR de Yali](../cr-individuels/CR-Yali.md).

## 5. Organisation de ce dépôt

| Dossier | Contenu |
|---|---|
| `docs/` | Introduction, mode d'emploi, solutions, mise en place, retours des testeurs, conclusion, installation du Raspberry Pi |
| `cr-individuels/` | Un compte rendu par personne |
| `enigmes/` | **Un dossier par énigme** : explication de la conception, code à reprendre |
| `code/` | Tous les programmes sources (portail, téléphonie, M5Stack, ponts Python) |
| `config-pi/` | Fichiers de configuration du serveur (nginx, Mosquitto, systemd, réseau), sans mot de passe |
| `outils/` | Fiches à imprimer (maître du jeu, morse, flyer), scripts de déploiement |
| `resultats/` | Scores réels des équipes qui ont testé le jeu |
| `videos/` | Lien vers la vidéo de mise en place |
