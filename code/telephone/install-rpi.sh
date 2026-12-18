#!/usr/bin/env bash
# =====================================================================
#  Installation du Raspberry Pi pour l'escape game : Mosquitto (MQTT) + Asterisk (téléphone).
#  Usage, depuis le dossier "telephone" copié sur le Pi :
#      sudo bash install-rpi.sh <mot-de-passe-du-telephone>
#  Le mot de passe choisi ici est celui à saisir ensuite sur le téléphone (compte SIP 100).
#  Script d'installation d'origine, écrit pour Raspberry Pi OS / Debian (Bookworm ou plus récent). Le Pi final a ensuite
#  été complété à la main et mis à jour avec outils/maj-rpi.ps1 : voir docs/06-installation-raspberry.md.
# =====================================================================
set -euo pipefail

if [ "${EUID:-$(id -u)}" -ne 0 ]; then echo "Lancer avec sudo : sudo bash install-rpi.sh <mot-de-passe>"; exit 1; fi
PASS="${1:-}"
if [ -z "$PASS" ]; then echo "Usage : sudo bash install-rpi.sh <mot-de-passe-du-telephone>"; exit 1; fi
HERE="$(cd "$(dirname "$0")" && pwd)"
for f in pjsip.conf extensions.conf; do
  [ -f "$HERE/asterisk/$f" ] || { echo "Fichier introuvable : $HERE/asterisk/$f (copier tout le dossier telephone sur le Pi)"; exit 1; }
done

echo "==> 1/4  Installation des paquets"
apt-get update
DEBIAN_FRONTEND=noninteractive apt-get install -y asterisk mosquitto mosquitto-clients ffmpeg qrencode

echo "==> 1bis  Portail web (nginx, sur http://<adresse-du-pi>/) : facultatif, une erreur ici n'arrête pas le reste"
systemctl disable --now apache2 2>/dev/null || true     # Apache occupe le port 80 sur certaines images : on le libère pour nginx
if DEBIAN_FRONTEND=noninteractive apt-get install -y nginx; then
  for p in "$HERE/../portail-web/index.html" "$HERE/portail-web/index.html"; do
    if [ -f "$p" ]; then cp "$p" /var/www/html/index.html; echo "Portail installé depuis $p"; PORTAIL=1; break; fi
  done
  [ "${PORTAIL:-0}" = "1" ] || echo "Portail non trouvé : copier plus tard portail-web/index.html dans /var/www/html/ du Pi."
  for p in "$HERE/../portail-web/sortie.html" "$HERE/portail-web/sortie.html"; do      # page ouverte par le QR code de la fin
    if [ -f "$p" ]; then cp "$p" /var/www/html/sortie.html; chmod 644 /var/www/html/sortie.html; break; fi
  done
  for v in "$HERE/../portail-web/voix" "$HERE/portail-web/voix"; do      # voix pré-enregistrées de Caine (facultatif)
    if [ -d "$v" ]; then rm -rf /var/www/html/voix; cp -r "$v" /var/www/html/voix; chmod 755 /var/www/html/voix; chmod 644 /var/www/html/voix/*; echo "Voix de Caine installées depuis $v"; break; fi
  done
  systemctl enable nginx || true
  systemctl restart nginx || echo "ATTENTION : nginx ne démarre pas (voir : sudo journalctl -xeu nginx). Le reste continue."
else
  echo "ATTENTION : installation de nginx échouée. Le reste continue."
fi

echo "==> 2/4  Configuration de Mosquitto (MQTT sur 1883, WebSocket sur 9001 pour le portail)"
cat > /etc/mosquitto/conf.d/cirque.conf <<'EOF'
# Réseau fermé de l'escape game : pas d'authentification
listener 1883
protocol mqtt
listener 9001
protocol websockets
allow_anonymous true
EOF
systemctl enable mosquitto
systemctl restart mosquitto

echo "==> 3/4  Configuration d'Asterisk"
for f in pjsip.conf extensions.conf; do
  if [ -f "/etc/asterisk/$f" ] && [ ! -f "/etc/asterisk/$f.orig" ]; then cp "/etc/asterisk/$f" "/etc/asterisk/$f.orig"; fi
done
content="$(<"$HERE/asterisk/pjsip.conf")"
printf '%s\n' "${content//MOT_DE_PASSE_TEL/$PASS}" > /etc/asterisk/pjsip.conf
cp "$HERE/asterisk/extensions.conf" /etc/asterisk/extensions.conf
chown asterisk:asterisk /etc/asterisk/pjsip.conf /etc/asterisk/extensions.conf
chmod 640 /etc/asterisk/pjsip.conf
SOUNDS="$(asterisk -rx "core show settings" 2>/dev/null | sed -n "s/.*Data directory: *//p" | head -1)"
SOUNDS="${SOUNDS:-/usr/share/asterisk}/sounds/cirque"
mkdir -p "$SOUNDS"
chown -R asterisk:asterisk "$SOUNDS"
echo "Dossier des sons : $SOUNDS"
systemctl enable asterisk
systemctl restart asterisk

echo "==> 3bis  Pont MQTT / Asterisk / QR code (service cirque-pont)"
sed 's/\r$//' "$HERE/pont-cirque.sh" > /usr/local/bin/pont-cirque.sh && chmod 755 /usr/local/bin/pont-cirque.sh
sed 's/\r$//' "$HERE/cirque-pont.service" > /etc/systemd/system/cirque-pont.service
systemctl daemon-reload
systemctl enable cirque-pont
systemctl restart cirque-pont

echo "==> 4/4  Vérifications"
sleep 3
systemctl is-active mosquitto asterisk cirque-pont || true
mosquitto_pub -h 127.0.0.1 -t cirque/test -m "ok" && echo "MQTT : publication ok"
asterisk -rx "pjsip show endpoints" || true

IP="$(hostname -I | awk '{print $1}')"
cat <<EOF

Terminé. Adresse de ce Raspberry Pi : $IP  (elle doit être 10.122.6.193 : réservation DHCP dans le routeur)
Étapes suivantes :
  - Déposer les sons (WAV 8 kHz mono) dans $SOUNDS/
  - Configurer le téléphone : compte 100, mot de passe choisi, serveur $IP
  - Surveiller les messages du jeu :  mosquitto_sub -h $IP -t "cirque/#" -v
  - Afficher le portail sur l'écran des joueurs :  http://$IP/   (?gm pour le panneau du maître du jeu)
EOF
