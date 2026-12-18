# Étape 2 — Téléphone IP (Depaepe T28)

Les joueurs décrochent le téléphone, composent le **404** et écoutent Gangle. L'appel est aussi publié sur MQTT (`cirque/telephone/appel`), ce qui permet au reste de la salle de réagir (armer le lecteur RFID, changer l'écran du portail).

> **Le téléphone** : Depaepe T28 (réf. PE028A), un poste IP SIP de bureau : 6 comptes SIP, écran 320 x 160, 16 touches programmables, switch Ethernet 10/100, PoE, configuration par page web. Ses caractéristiques sont très proches du Yealink SIP-T28P, dont il semble être une version vendue sous une autre marque (je n'ai pas pu le confirmer). Les noms de menus et les identifiants par défaut ci-dessous sont ceux d'un Yealink : si les tiens diffèrent, regarde le mode d'emploi fourni. La partie Asterisk ne dépend pas du modèle : tout téléphone SIP fonctionne.

Fichiers :

| Fichier | Rôle |
|---|---|
| `asterisk/pjsip.conf` | Déclare le téléphone (poste 100) auprès d'Asterisk |
| `asterisk/extensions.conf` | Numéros 404, 505, 606, 707, 808 (lieux de la carte, avec codes), 101, 202, 303, 911 et « numéro inconnu » |
| `messages.md` | Liste des messages vocaux (les textes sont dans `generer-voix-chirp.mjs`) |
| `pont-cirque.sh`, `cirque-pont.service` | Pont MQTT / Asterisk / QR code (service systemd sur le Pi) |

## 1. Où faire tourner Asterisk

**Asterisk ne fonctionne pas sous Windows.** Il faut une machine Linux sur le réseau de la salle :

| Option | Avis |
|---|---|
| **Raspberry Pi** (3, 4 ou 5) avec Raspberry Pi OS | Recommandé : petit, silencieux, branché en permanence sur le réseau de la salle |
| Un vieux PC ou mini-PC sous Linux (Ubuntu / Debian) | Très bien aussi |
| WSL2 ou Docker sous Windows | À éviter : le réseau virtuel bloque souvent l'audio des appels (un seul sens, ou pas de son) |

Installation sur Debian / Ubuntu / Raspberry Pi OS :

```bash
sudo apt update
sudo apt install asterisk mosquitto mosquitto-clients ffmpeg
```

Mosquitto peut tourner sur la même machine (c'est le plus simple) : dans ce cas, `MQTT_HOST=127.0.0.1` suffit et l'adresse de cette machine sert aussi au portail, au lecteur RFID et au M5Stack.

## 2. Réseau

- Le Depaepe T28 se branche en **Ethernet** (pas de Wi-Fi) sur le même routeur que le reste de la salle.
- **Alimentation : attention.** Il accepte le PoE, mais selon la fiche du revendeur le bloc secteur est **en option** et n'est pas livré avec le téléphone (contenu : téléphone, combiné, câble Ethernet, mode d'emploi). Il faut donc soit un switch ou un injecteur PoE, soit un adaptateur secteur compatible. Vérifie ce que tu as avant le jour J.
- Le téléphone a une seconde prise réseau (switch intégré) : inutile ici, ne rien brancher dessus.
- Donne à la machine Asterisk une **adresse IP fixe** (réservation DHCP dans le routeur). Le téléphone doit pouvoir l'atteindre.

## 3. Configurer Asterisk

1. Copier `asterisk/pjsip.conf` dans `/etc/asterisk/pjsip.conf` (sauvegarder l'ancien) et changer `MOT_DE_PASSE_TEL`.
2. Copier `asterisk/extensions.conf` dans `/etc/asterisk/extensions.conf`.
3. Créer le dossier des sons et y déposer les fichiers audio (voir section 5) :

   ```bash
   sudo mkdir -p /var/lib/asterisk/sounds/cirque
   sudo chown asterisk:asterisk /var/lib/asterisk/sounds/cirque
   ```
4. Recharger :

   ```bash
   sudo asterisk -rx "core reload"
   sudo asterisk -rx "pjsip show endpoints"
   ```

## 4. Configurer le téléphone Yealink

Sur le téléphone, appuyer sur **OK** pour voir son adresse IP, puis l'ouvrir dans un navigateur : `http://<adresse-du-téléphone>`. Identifiants par défaut : `admin` / `admin` (à changer).

1. **Compte** (Account → Register) :
   - Register Name et User Name : `100`
   - Password : le mot de passe du `pjsip.conf`
   - SIP Server Host : l'adresse IP de la machine Asterisk, port `5060`, transport UDP
2. **Codecs** : garder **PCMU** et **PCMA** activés (G.711), désactiver les autres : c'est le seul format que le standard est configuré pour accepter. La fiche du revendeur ne liste pas les codecs, mais le G.711 est pris en charge par pratiquement tous les téléphones SIP.
2bis. **Décroché automatique** : le téléphone en a un. Vérifier qu'il est **désactivé**, sinon il décroche tout seul quand on l'appelle.
3. **Numérotation immédiate** (Dial Plan → Dial Now) : ajouter les règles `404`, `101`, `202`, `303` et `911`. Les joueurs n'auront alors pas à appuyer sur « Envoyer » ni sur `#` après avoir composé le numéro.
4. Régler le **volume du combiné** assez fort : le message doit rester audible dans une salle bruyante.
5. Facultatif : désactiver les touches et fonctions inutiles (annuaire, transfert) pour éviter que les joueurs se perdent dans les menus.

## 5. Fabriquer les voix

**Déjà fait : `generer-voix.ps1`** génère les 7 messages avec la voix française de Windows (Microsoft Hortense), au bon format et au bon volume, dans le dossier `sons\`. Un timbre et un rythme différents par personnage (Caine très aigu, Jax grave et lent, etc.). Pour les refaire après avoir modifié un texte : `powershell -ExecutionPolicy Bypass -File .\generer-voix.ps1`. Le script `deployer-rpi.ps1` envoie ensuite les fichiers sur le Pi.

**Voix Google Chirp 3 HD (plus naturelles) : `generer-voix-chirp.mjs`.** Il génère les 7 messages avec une voix par personnage, les convertit en 8 kHz et remplace les fichiers de `sons\` (les anciens sont gardés dans `sons_windows\`). Prérequis : Node.js 20.6+ et un fichier `.env` à la racine du projet (modèle : `.env.example`) avec `GOOGLE_TTS_KEY=...`.

```powershell
cd telephone
node --env-file=../.env generer-voix-chirp.mjs
```

Le script est maintenant utilisé en vrai : il a généré les 26 sons du jeu (option `--nouveaux` pour ne refaire que les messages manquants). Ce modèle ne reçoit pas de consigne de ton : un message « chuchoté » ne le sera pas vraiment. `tts.mjs` produit un seul fichier à partir d'un texte.
Pour des voix plus vivantes plus tard, remplacer les fichiers par de vrais enregistrements (même nom, même format).

### Autres méthodes

Les textes sont dans `messages.md`. Deux méthodes :

- **Vraies voix** (recommandé pour le charme) : faire enregistrer chaque message par des amis (téléphone ou micro), avec les indications de jeu.
- **Voix de synthèse** : une synthèse hors ligne comme Piper donne un résultat correct et gratuit pour tester.

Dans tous les cas, convertir en WAV 8 kHz mono 16 bits :

```bash
ffmpeg -i gangle_404.mp3 -ar 8000 -ac 1 -c:a pcm_s16le gangle_404.wav
```

La liste des 20 fichiers est dans `messages.md`. Ils vont dans `/usr/share/asterisk/sounds/cirque/` sur Raspberry Pi OS (le dossier de données d'Asterisk : `sudo asterisk -rx 'core show settings'`).

## 6. Tester

1. Écouter les messages MQTT depuis une machine du réseau :

   ```bash
   mosquitto_sub -h <adresse-du-broker> -t "cirque/#" -v
   ```
2. Décrocher et composer `404` : le message doit se jouer et `cirque/telephone/appel 404` doit apparaître.
3. Composer 101, 202, 303, 911, puis un numéro quelconque : chaque cas a son message.
4. Pendant le 404, taper `1` : le message se rejoue.

## Synchronisation avec le portail (version « carte du cirque »)

Le déroulé complet est dans `../DEROULE.md`. Côté téléphone :

- **Le portail décide quelles lignes sont ouvertes.** Il publie (message retenu) `cirque/telephone/ligne/<numéro>` = `fermee`, `ouverte` ou `finie`. Avant de répondre, Asterisk lit cet état avec `mosquitto_sub` (fonction `SHELL`). Sans aucun message, le 404 reste ouvert et les lieux fermés.
- **Asterisk prévient le portail** : `cirque/telephone/appel <numéro>` à chaque appel, `cirque/telephone/code <numéro>:ok` ou `:ko` quand un code est tapé. Le portail ouvre l'épreuve ou valide le lieu.
- **Le service `cirque-pont`** (`pont-cirque.sh`, installé dans `/usr/local/bin`) :
  - fait sonner le poste 100 quand le portail publie `cirque/telephone/sonner caine` ;
  - génère le QR code de la fin (`/var/www/html/qr-sortie.svg`, refait si l'adresse du Pi change) ;
  - publie `cirque/portail/qr scan` quand un téléphone ouvre `/sortie.html`.
  
  Pour suivre ce qu'il fait : `sudo journalctl -u cirque-pont -f`.
- **Simuler un appel sans téléphone**, depuis le Pi : `sudo asterisk -rx 'channel originate Local/505@cirque application Wait 5'`. Ou depuis le portail : panneau MJ (F9), champ « N° ».

**Zoiper sur iPhone** : pour que l'appel entrant de Caine fasse sonner le téléphone, Zoiper doit rester ouvert au premier plan (la version gratuite ne reçoit pas les appels en arrière-plan de façon fiable). Si rien ne sonne, le portail indique de composer le 808.

## État des tests

Cette notice a été écrite au début du projet. **Depuis, tout a été testé sur le vrai Raspberry Pi (Asterisk 20) avec un vrai téléphone IP** : sonnerie des missions, appel « code » avec saisie au clavier (DTMF RFC 4733 vérifié par capture réseau), fin d'appel remontée au portail. Voir [le compte rendu de Jonael](../../cr-individuels/CR-Jonael.md) (partie 5). Si `pjsip show contacts` n'affiche pas le poste 100 comme `Avail`, voir [docs/06-installation-raspberry.md](../../docs/06-installation-raspberry.md) (partie 5, réenregistrement).

> Remarque : cette notice parle de Zoiper et d'un téléphone Yealink / Depaepe T28 ; la version finale utilise un **téléphone IP branché en câble direct sur le Pi** (voir le document d'installation).
