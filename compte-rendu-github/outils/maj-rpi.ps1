# Mise a jour rapide du Raspberry Pi (portail, voix, plan de numerotation, sons, pont) : sans reinstaller les paquets.
# Usage :  .\maj-rpi.ps1                      (adresse 10.122.6.193, utilisateur yali)
#          .\maj-rpi.ps1 -Adresse 192.168.137.37
# Le mot de passe SSH est demande plusieurs fois, sauf si une cle SSH est installee. Le PC doit etre sur le meme reseau que le Pi.
param(
  [string] $Utilisateur = 'yali',
  [string] $Adresse = '10.122.6.193'
)
$ErrorActionPreference = 'Stop'
$ici = Split-Path -Parent $MyInvocation.MyCommand.Path
$cible = "$Utilisateur@$Adresse"
$opt = @('-o', 'ConnectTimeout=8', '-o', 'StrictHostKeyChecking=accept-new')

Write-Host "1/4  Fabrication de index.html (sans commentaires)"
Push-Location "$ici\portail-web"; node build-portail.mjs; Pop-Location

Write-Host "2/4  Envoi vers $cible"
ssh @opt $cible 'rm -rf ~/depot && mkdir -p ~/depot/sons'
$logo = @(); if (Test-Path "$ici\portail-web\logo.png") { $logo = @("$ici\portail-web\logo.png") }
scp @opt -q -r "$ici\portail-web\index.html" "$ici\portail-web\sortie.html" "$ici\portail-web\voix" @logo "$ici\telephone\asterisk\extensions.conf" "$ici\telephone\pont-cirque.sh" "$ici\telephone\cirque-pont.service" "${cible}:depot/"
scp @opt -q "$ici\telephone\sons\*.wav" "${cible}:depot/sons/"

Write-Host "3/4  Installation sur le Pi"
$distant = @'
set -e
mkdir -p ~/sauvegardes
sudo tar czf ~/sauvegardes/avant-maj-$(date +%Y%m%d-%H%M%S).tar.gz /var/www/html /etc/asterisk/extensions.conf /usr/local/bin/pont-cirque.sh /usr/share/asterisk/sounds/cirque 2>/dev/null || true
sudo chown -R $(id -un) ~/sauvegardes
echo "Sauvegarde du Pi faite dans ~/sauvegardes"
cd ~/depot
D=$(sudo asterisk -rx 'core show settings' | sed -n 's/.*Data directory: *//p' | head -1); D=${D:-/usr/share/asterisk}; S=$D/sounds/cirque
sudo cp index.html sortie.html /var/www/html/
if [ -f logo.png ]; then sudo cp logo.png /var/www/html/ && sudo chmod 644 /var/www/html/logo.png; fi
sudo rm -rf /var/www/html/voix && sudo cp -r voix /var/www/html/voix
sudo chmod 755 /var/www/html/voix && sudo chmod 644 /var/www/html/voix/* /var/www/html/index.html /var/www/html/sortie.html
sudo mkdir -p $S && sudo rm -f $S/*.wav && sudo cp sons/*.wav $S/ && sudo chown -R asterisk:asterisk $S && sudo chmod 644 $S/*.wav
sudo cp extensions.conf /etc/asterisk/extensions.conf && sudo chown asterisk:asterisk /etc/asterisk/extensions.conf
sudo asterisk -rx 'dialplan reload'
sed -i 's/\r$//' pont-cirque.sh cirque-pont.service
sudo install -m 755 pont-cirque.sh /usr/local/bin/pont-cirque.sh
sudo install -m 644 cirque-pont.service /etc/systemd/system/cirque-pont.service
sudo systemctl daemon-reload && sudo systemctl enable cirque-pont >/dev/null 2>&1 && sudo systemctl restart cirque-pont
cd ~ && rm -rf ~/depot
sleep 2
systemctl is-active nginx mosquitto asterisk cirque-pont
echo "Sons installes dans $S : $(ls $S | wc -l) fichiers"
'@
ssh @opt $cible ($distant -replace "`r", '')

Write-Host "4/4  Termine. Portail : http://$Adresse/   (ajouter ?gm pour le panneau du maitre du jeu)"
