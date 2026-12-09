#!/usr/bin/env bash
# =====================================================================
#  Pont du Cirque Numérique (service systemd « cirque-pont », lancé en root sur le Raspberry Pi)
#   - QR code de la fin : /var/www/html/qr-sortie.svg pointe vers http://<adresse du Pi>/sortie.html
#     (refait au démarrage et dès que l'adresse du Pi change) ;
#   - <prefix>/telephone/sonner 606|707|808|deal -> fait sonner le poste 100 : le personnage du lieu donne sa mission
#     (contexte [missions] d'Asterisk) ; code707|code808 -> le personnage demande le code à taper ; « caine » -> ancien appel de Caine seul ;
#   - une visite de /sortie.html (le QR code a été scanné) -> <prefix>/portail/qr scan.
#  Prérequis : mosquitto-clients, qrencode, asterisk, nginx.
# =====================================================================
H=127.0.0.1
P=cirque
WEB=/var/www/html
LOG=/var/log/nginx/access.log

qr() {
  local ip url
  ip="$(hostname -I | awk '{print $1}')"
  [ -n "$ip" ] || return 1
  url="http://$ip/sortie.html"
  if [ "$(cat "$WEB/.qr-url" 2>/dev/null)" != "$url" ]; then
    qrencode -t SVG -m 2 -o "$WEB/qr-sortie.svg" "$url" && chmod 644 "$WEB/qr-sortie.svg" && echo "$url" > "$WEB/.qr-url"
    echo "QR code de sortie : $url"
  fi
}

# 1. QR code : au démarrage, puis toutes les 30 s si l'adresse change
( while true; do qr; sleep 30; done ) &

# 2. Sonnerie : le portail demande à faire sonner le téléphone
( while true; do
    mosquitto_sub -h "$H" -t "$P/telephone/sonner" | while read -r ext; do
      case "$ext" in
        606|707|808) echo "Sonnerie : mission $ext vers le poste 100"; asterisk -rx "channel originate PJSIP/100 extension $ext@missions" ;;
        code707|code808) echo "Sonnerie : saisie du code ($ext) vers le poste 100"; asterisk -rx "channel originate PJSIP/100 extension $ext@missions" ;;
        deal) echo "Sonnerie : offre de Caine vers le poste 100"; asterisk -rx "channel originate PJSIP/100 extension deal@missions" ;;
        caine) echo "Sonnerie : Caine appelle le poste 100"; asterisk -rx "channel originate PJSIP/100 extension s@appel-caine" ;;
      esac
    done
    sleep 2
  done ) &

# 3. Scan du QR code : chaque visite de /sortie.html est signalée au portail
( while true; do
    tail -n0 -F "$LOG" 2>/dev/null | grep --line-buffered 'GET /sortie.html' | while read -r _; do
      echo "QR code scanné"; mosquitto_pub -h "$H" -t "$P/portail/qr" -m scan
    done
    sleep 2
  done ) &

wait
