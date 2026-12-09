# Crée le fichier de configuration Linphone (compte SIP 100) et l'envoie sur le Pi, pour l'importer avec un QR code.
# Usage :  .\preparer-linphone.ps1 -MotDePasse MonMotDePasse -UtilisateurPi <utilisateur-du-pi>
# Le fichier sera disponible sur  http://10.122.6.193/linphone.xml  (même serveur que le portail).
# Attention : le mot de passe SIP est écrit EN CLAIR dans ce fichier. À réserver à un réseau de jeu fermé.
param(
  [Parameter(Mandatory)] [string] $MotDePasse,
  [Parameter(Mandatory)] [string] $UtilisateurPi,
  [string] $Adresse = '10.122.6.193',
  [string] $Compte = '100',
  [string] $Nom = 'Pomni'
)
$ErrorActionPreference = 'Stop'
$esc = { param($s) [Security.SecurityElement]::Escape($s) }
$xml = @"
<?xml version="1.0" encoding="UTF-8"?>
<config xmlns="http://www.linphone.org/xsds/lpconfig.xsd" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:schemaLocation="http://www.linphone.org/xsds/lpconfig.xsd lpconfig.xsd">
  <section name="proxy_0">
    <entry name="reg_proxy" overwrite="true">&lt;sip:$(& $esc $Adresse);transport=udp&gt;</entry>
    <entry name="reg_identity" overwrite="true">"$(& $esc $Nom)" &lt;sip:$(& $esc $Compte)@$(& $esc $Adresse)&gt;</entry>
    <entry name="reg_expires" overwrite="true">3600</entry>
    <entry name="reg_sendregister" overwrite="true">1</entry>
    <entry name="publish" overwrite="true">0</entry>
  </section>
  <section name="auth_info_0">
    <entry name="username" overwrite="true">$(& $esc $Compte)</entry>
    <entry name="userid" overwrite="true">$(& $esc $Compte)</entry>
    <entry name="passwd" overwrite="true">$(& $esc $MotDePasse)</entry>
  </section>
</config>
"@
$ici = Split-Path -Parent $MyInvocation.MyCommand.Path
$fichier = Join-Path $ici 'linphone.xml'
[IO.File]::WriteAllText($fichier, $xml, (New-Object Text.UTF8Encoding($false)))
[xml]$verif = Get-Content $fichier -Raw      # lève une erreur si le XML est mal formé
Write-Host "Fichier créé : $fichier (XML valide)"

$cible = "$UtilisateurPi@$Adresse"
scp $fichier "${cible}:~/linphone.xml"
ssh -t $cible "sudo mv ~/linphone.xml /var/www/html/linphone.xml && sudo chmod 644 /var/www/html/linphone.xml && curl -s -o /dev/null -w 'HTTP %{http_code}\n' http://localhost/linphone.xml"
Write-Host ""
Write-Host "Adresse à mettre dans le QR code : http://$Adresse/linphone.xml"
Write-Host "Linphone : Assistant / Paramètres > Configuration à distance > Scanner un QR code."
