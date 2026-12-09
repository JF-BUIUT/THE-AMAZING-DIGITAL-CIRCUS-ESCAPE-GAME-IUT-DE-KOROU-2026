# Déploie tout le jeu sur le Raspberry Pi depuis ce PC (Windows 10/11, client OpenSSH intégré).
# Usage :  .\deployer-rpi.ps1 -Utilisateur yali -Adresse 192.168.137.37 -MotDePasseTel MonMotDePasse
# Il copie les dossiers telephone et portail-web, puis lance l'installation (Mosquitto, Asterisk, nginx, pont cirque-pont).
# Le mot de passe SSH du Pi sera demandé 2 fois (aucune fois si une clé SSH est installée).
param(
  [Parameter(Mandatory)] [string] $Utilisateur,
  [string] $Adresse = '192.168.137.37',
  [Parameter(Mandatory)] [string] $MotDePasseTel
)
$ErrorActionPreference = 'Stop'
$ici = Split-Path -Parent $MyInvocation.MyCommand.Path
$cible = "$Utilisateur@$Adresse"

Write-Host "1/3  Copie des fichiers vers $cible ..."
# Du portail, on n'envoie que index.html, sortie.html et les voix (dossier voix) : jamais de .env ni de scripts, car le Pi les servirait sur le réseau.
$stage = Join-Path $env:TEMP 'portail-web'
Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory $stage | Out-Null
if (Test-Path "$ici\portail-web\index.src.html") { Push-Location "$ici\portail-web"; node build-portail.mjs; Pop-Location }   # refait index.html (sans commentaires) depuis la source
Copy-Item "$ici\portail-web\index.html", "$ici\portail-web\sortie.html" $stage
if (Test-Path "$ici\portail-web\voix") { Copy-Item "$ici\portail-web\voix" $stage -Recurse }
scp -r "$ici\telephone" $stage "${cible}:~/"
Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue

Write-Host "2/3  Installation sur le Pi (quelques minutes) ..."
# Le mot de passe est passé entre guillemets simples : éviter les apostrophes dedans.
ssh -t $cible "cd ~/telephone && sudo bash install-rpi.sh '$MotDePasseTel'"

$sons = Join-Path $ici 'telephone\sons'
if (Test-Path "$sons\*.wav") {
  Write-Host "3/4  Envoi des messages vocaux ..."
  scp "$sons\*.wav" "${cible}:~/"
  # Le dossier des sons dépend de l'installation (souvent /usr/share/asterisk/sounds sur Raspberry Pi OS) : on le demande à Asterisk
  $distant = 'D=$(sudo asterisk -rx "core show settings" | sed -n "s/.*Data directory: *//p" | head -1); D=${D:-/usr/share/asterisk}; S=$D/sounds/cirque; sudo mkdir -p $S && sudo rm -f $S/*.wav && sudo mv ~/*.wav $S/ && sudo chown -R asterisk:asterisk $S && sudo chmod 644 $S/*.wav && echo "Sons installés dans $S" && ls -l $S'
  ssh -t $cible $distant
} else {
  Write-Host "3/4  Pas de messages vocaux : lancer d'abord  telephone\generer-voix.ps1"
}

Write-Host "4/4  Terminé. Portail : http://$Adresse/   (ajouter ?gm pour le panneau du maître du jeu)"
Write-Host "     À faire ensuite : configurer le téléphone (compte 100)."
