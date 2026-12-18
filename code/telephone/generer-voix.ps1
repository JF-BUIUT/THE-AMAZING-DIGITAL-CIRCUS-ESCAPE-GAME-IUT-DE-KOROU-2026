# Génère les messages vocaux du téléphone avec la voix française de Windows (Microsoft Hortense).
# Usage :  powershell -ExecutionPolicy Bypass -File .\generer-voix.ps1
# Sortie : dossier "sons\" (WAV 8 kHz, mono, 16 bits : le format attendu par Asterisk).
# Les textes sont ceux de messages.md. Pour des voix plus vivantes, remplacer ces fichiers par de vrais enregistrements
# (même nom, même format) : le reste du jeu n'a pas besoin de changer.
param([string] $Sortie = "$PSScriptRoot\sons")

Add-Type -AssemblyName System.Speech
$voix = 'Microsoft Hortense Desktop'
New-Item -ItemType Directory -Force $Sortie | Out-Null

# "|" dans un texte = petite pause (0,45 s)
function ToSsml([string]$t, [string]$pitch, [string]$rate, [string]$vol) {
  $corps = (($t -split '\|') | ForEach-Object { [Security.SecurityElement]::Escape($_.Trim()) }) -join '<break time="450ms"/>'
  return "<speak version=`"1.0`" xmlns=`"http://www.w3.org/2001/10/synthesis`" xml:lang=`"fr-FR`"><prosody pitch=`"$pitch`" rate=`"$rate`" volume=`"$vol`">$corps</prosody></speak>"
}

function Faire([string]$nom, [string]$pitch, [string]$rate, [string]$vol, [string]$texte) {
  $s = New-Object System.Speech.Synthesis.SpeechSynthesizer
  $s.SelectVoice($voix)
  $fmt = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(8000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)
  $chemin = Join-Path $Sortie "$nom.wav"
  $s.SetOutputToWaveFile($chemin, $fmt)
  $s.SpeakSsml((ToSsml $texte $pitch $rate $vol))
  $s.Dispose()
  Normaliser $chemin
  $ko = [math]::Round((Get-Item $chemin).Length / 16000, 1)
  Write-Host ("{0,-16} {1,5} s" -f "$nom.wav", $ko)
}

# Amplifie le son pour que son pic atteigne 90 % du maximum : au combiné d'un téléphone, la voix doit être forte
function Normaliser([string]$chemin) {
  $b = [IO.File]::ReadAllBytes($chemin)
  $pic = 1
  for ($i = 44; $i -lt $b.Length - 1; $i += 2) { $v = [Math]::Abs([int][BitConverter]::ToInt16($b, $i)); if ($v -gt $pic) { $pic = $v } }
  $g = (32767 * 0.9) / $pic
  for ($i = 44; $i -lt $b.Length - 1; $i += 2) {
    $v = [int][Math]::Round([BitConverter]::ToInt16($b, $i) * $g)
    $o = [BitConverter]::GetBytes([int16]$v); $b[$i] = $o[0]; $b[$i + 1] = $o[1]
  }
  [IO.File]::WriteAllBytes($chemin, $b)
}

# --- Gangle : chuchotée, paniquée (aiguë, rapide) ---
Faire 'gangle_404' 'high' 'fast' 'medium' @"
Allô ? | Allô ?! | Est-ce que quelqu'un m'entend ? | C'est Gangle. | Je me cache derrière le rideau, vite, vite... | Caine a trouvé la clé de la porte de sortie. | Il l'a enfermée dans mon masque de comédie ! | Mon masque ! | Il est toujours en train de rire... | Alors je l'ai caché. | Pour qu'il ne le reprenne pas. | Cherchez un endroit où il y a de la musique... | et regardez bien en dessous ! | Posez-le sur le coffre du cirque, | il saura quoi faire. | Vite ! | Il écoute tout. | Je crois qu'il arrive... | Non non non...
"@

# --- Caine : très aigu, survolté ---
Faire 'menu_404' 'x-high' 'fast' 'loud' "Pour réécouter ce message d'amour, | tapez UN ! | Sinon, raccrochez, | hi hi !"
Faire 'inconnu'  'x-high' 'fast' 'loud' "Ce numéro n'existe pas ! | Exactement comme la sortie ! | Hi hi hi ! | Essayez encore !"

# --- Ragatha : douce, un peu trop positive ---
Faire 'ragatha' 'medium' 'medium' 'medium' @"
Coucou, c'est Ragatha ! | Je ne suis pas là pour le moment, je prends soin de tout le monde ! | N'oubliez pas : | respirez, | souriez, | et ne paniquez surtout pas ! | Un petit conseil : | si vous cherchez Gangle, elle adore se cacher dans les endroits où il y a de la musique. | À bientôt !
"@

# --- Jax : grave, lent, blasé ---
Faire 'jax' 'x-low' 'slow' 'medium' @"
Ouais ? | Non, c'est pas moi. | Vous appelez vraiment les gens ? | Sérieusement ? | Vous avez rien de mieux à faire que de chercher une sortie qui n'existe pas ? | Bon. | Bonne chance. | Vous en aurez besoin.
"@

# --- Kinger : chuchoté, paniqué ---
Faire 'kinger' 'high' 'fast' 'soft' @"
Chut ! | Pas si fort ! | Ils nous écoutent ! | Ne dites rien ! | Je ne suis pas paranoïaque, | c'est juste que... | Vous avez entendu ? | Vous avez entendu ! | Raccrochez, vite, avant qu'il nous trouve !
"@

# --- Pomni : voix basse, anxieuse ---
Faire 'indice_pomni' 'low' 'slow' 'soft' @"
C'est Pomni. | Je suis perdue, moi aussi. | Mais je crois que... | le masque de Gangle est caché sous quelque chose qui joue de la musique. | Ne m'appelez plus, | Caine pourrait me repérer.
"@

Write-Host "`nTerminé : $Sortie"
Write-Host "Copier sur le Pi :  scp `"$Sortie\*.wav`" <utilisateur>@10.122.6.193:~/  puis  sudo mv ~/*.wav /var/lib/asterisk/sounds/cirque/ && sudo chown asterisk:asterisk /var/lib/asterisk/sounds/cirque/*.wav"
