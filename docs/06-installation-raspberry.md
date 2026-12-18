# 6. Installer le serveur de jeu sur un Raspberry Pi neuf

Cette page permet de **refaire toute l'installation** à partir d'un Raspberry Pi vierge. Les fichiers de configuration de référence sont dans [`config-pi/`](../config-pi/) ; les programmes dans [`code/`](../code/).

## 0. Ce qu'on installe

| Service | Rôle | Port |
|---|---|---|
| `mosquitto` | Broker MQTT | 1883 (MQTT), 9001 (WebSocket pour le portail) |
| `nginx` | Sert le portail web et `/sortie.html` | 80 |
| `asterisk` | Téléphonie IP (PJSIP) | 5060 UDP + RTP |
| `cirque-pont` | Pont MQTT ⇄ Asterisk, QR code, détection du scan | — |
| `cirque-scores` | Enregistre les équipes et leurs scores dans un fichier CSV | — |
| `cirque-stm32` | Pont USB série ⇄ MQTT pour la boîte STM32 | — |

## 1. Système

1. Installer **Raspberry Pi OS** (Debian Bookworm ou plus récent, version « Lite » suffisante) avec Raspberry Pi Imager. Dans les réglages d'Imager : nom d'utilisateur, **SSH activé**, Wi-Fi.
2. Se connecter en SSH : `ssh <utilisateur>@<adresse du Pi>`.
3. Donner une **adresse IP fixe** au Pi (réservation DHCP dans le routeur) : le portail et le M5Stack la contiennent.

## 2. Installation automatique des services principaux

Depuis le PC, copier les dossiers `code/telephone` et `code/portail-web` sur le Pi (même dossier parent), puis :

```bash
cd telephone
sudo bash install-rpi.sh <mot-de-passe-sip-du-telephone>
```

Ce script (voir [`code/telephone/install-rpi.sh`](../code/telephone/install-rpi.sh), commenté) :

1. installe `asterisk`, `mosquitto`, `mosquitto-clients`, `ffmpeg`, `qrencode`, `nginx` ;
2. copie le portail dans `/var/www/html/` ;
3. écrit `/etc/mosquitto/conf.d/cirque.conf` (voir [`config-pi/mosquitto/cirque.conf`](../config-pi/mosquitto/cirque.conf)) ;
4. installe `pjsip.conf` (en y mettant le mot de passe choisi) et `extensions.conf` dans `/etc/asterisk/` ;
5. installe le pont `/usr/local/bin/pont-cirque.sh` et le service `cirque-pont`.

> Le mot de passe SIP n'est jamais dans le dépôt : `pjsip.conf` contient `MOT_DE_PASSE_TEL`, remplacé à l'installation.

## 3. Sons des personnages

Les sons d'Asterisk sont des WAV 8 kHz mono, déjà fournis dans [`code/telephone/sons/`](../code/telephone/sons/). Les copier dans le dossier d'Asterisk :

```bash
sudo mkdir -p /usr/share/asterisk/sounds/cirque
sudo cp telephone/sons/*.wav /usr/share/asterisk/sounds/cirque/
sudo chown -R asterisk:asterisk /usr/share/asterisk/sounds/cirque
sudo asterisk -rx 'core reload'
```

Pour **régénérer** les voix (changement de texte, de coordonnées GPS…) : voir [enigmes/07](../enigmes/07-porte-exit-morse-gps/README.md) et `code/telephone/generer-voix-chirp.mjs` (nécessite une clé Google Cloud Text-to-Speech dans un fichier `.env` **jamais publié**, modèle : `outils/.env.example`).

## 4. Réseau du téléphone IP (câble direct sur le Pi)

Le téléphone est branché **directement** sur le port Ethernet du Pi, sans routeur. Le Pi lui distribue une adresse. Avec NetworkManager (Bookworm) :

```bash
sudo nmcli con mod 'Wired connection 1' ipv4.method shared ipv4.addresses 192.168.50.1/24
sudo nmcli con up 'Wired connection 1'
```

Le Pi est alors en `192.168.50.1` sur ce câble et distribue `192.168.50.10–254` (dnsmasq intégré à NetworkManager). Le Wi-Fi du Pi (accès SSH, portail) n'est **pas** modifié. Profil de référence : [`config-pi/reseau/Wired connection 1.nmconnection`](../config-pi/reseau/).

Retour en arrière :

```bash
sudo nmcli con mod 'Wired connection 1' ipv4.method auto ipv4.addresses '' ipv6.method auto && sudo nmcli con up 'Wired connection 1'
```

## 5. Réglages du téléphone IP

Ouvrir l'interface web du téléphone (son adresse s'affiche avec la touche OK ; depuis un PC sur le Wi-Fi, passer par un tunnel : `ssh -L 8081:<adresse du téléphone>:80 <utilisateur>@<adresse du Pi>` puis `http://localhost:8081`). Dans **Compte 1** :

| Champ | Valeur |
|---|---|
| Activer | **coché** |
| Username / Authenticate Name | `100` |
| Password | le mot de passe SIP choisi à l'installation |
| SIP Server | `192.168.50.1` (port 5060 par défaut) |
| Transport | UDP |
| Ne pas déranger | **off** |
| Type de sonnerie | une vraie sonnerie (pas « None ») |
| Codecs | G.711 (PCMU et PCMA) |
| DTMF | RFC 2833 / RFC 4733 |

**Vérification** : sur le Pi, `sudo asterisk -rx 'pjsip show contacts'` doit montrer `100/sip:100@192.168.50.x:5060 … Avail`.

### Réenregistrement rapide (important)

Dans `/etc/asterisk/pjsip.conf`, la section `[100]` de type `aor` contient :

```ini
default_expiration=120
maximum_expiration=120
minimum_expiration=60
```

Le téléphone se réenregistre ainsi **toutes les 2 minutes** : s'il perd son enregistrement (câble, redémarrage, saut d'horloge), il redevient joignable en moins de 2 minutes.

## 6. Ponts Python (STM32 et scores)

Copier `code/pi/` sur le Pi dans `/opt/cirque-stm32/`, puis installer les services :

```bash
sudo apt install python3-paho-mqtt python3-serial
sudo cp config-pi/systemd/cirque-*.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now cirque-pont cirque-scores cirque-stm32
```

Le service `cirque-scores` écrit les résultats des équipes dans `~/resultats-escape-game/equipes.csv`.

## 7. Vérifications

```bash
systemctl is-active mosquitto nginx asterisk cirque-pont cirque-scores cirque-stm32
mosquitto_sub -h 127.0.0.1 -t 'cirque/#' -v          # doit afficher les messages du jeu
sudo asterisk -rx 'pjsip show contacts'              # le téléphone en Avail
sudo journalctl -u cirque-pont -f                    # le pont : « Sonnerie : ... »
```

Test sans aucun joueur : depuis un PC, `mosquitto_pub -h <adresse du Pi> -t cirque/portail/cmd -m indice` doit déclencher un indice sur le portail.

## 8. Mise à jour depuis le PC (Windows)

[`outils/maj-rpi.ps1`](../outils/maj-rpi.ps1) construit le portail, **sauvegarde le Pi** dans `~/sauvegardes`, puis envoie portail, voix, plan de numérotation, sons et pont :

```powershell
.\maj-rpi.ps1 -Adresse <adresse du Pi>
```

## 9. Sauvegarde / « image » du Pi

- **Sauvegarde logicielle** (ce qui compte) : les fichiers de `config-pi/` et de `code/` suffisent à tout refaire avec cette page.
- **Image complète de la carte SD** : éteindre le Pi, mettre la carte dans le PC, la lire avec *Win32 Disk Imager* (ou `dd`). L'image contient des mots de passe : à ne pas publier.
