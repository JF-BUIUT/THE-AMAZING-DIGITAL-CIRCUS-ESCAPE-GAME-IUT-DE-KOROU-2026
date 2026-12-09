# Messages vocaux du téléphone

**Les textes complets sont dans `generer-voix-chirp.mjs`** (constante `MESSAGES`) : c'est la seule source, le script fabrique les fichiers à partir d'elle. Pour changer un texte, modifie-le là puis relance :

```powershell
cd telephone
node --env-file=../.env generer-voix-chirp.mjs
```

Format attendu par Asterisk : WAV 8 kHz, mono, 16 bits (le script s'en charge). Pour remplacer une voix par un vrai enregistrement, garde le même nom de fichier et convertis-le avec `ffmpeg -i entree.mp3 -ar 8000 -ac 1 -c:a pcm_s16le sortie.wav`.

| Fichier | Numéro | Voix | Contenu |
|---|---|---|---|
| `gangle_404` | 404 | Gangle (Leda) | Le site a planté ; choisissez un lieu, son occupant vous appellera, décrochez ; on vous rappellera pour taper le code |
| `menu_404` | 404 | Caine (Puck) | « Tapez 1 pour réécouter » |
| `kinger_mission` | appel sortant 606 | Kinger (Enceladus) | L'écoute : **contient deux fois les tonalités 9173** |
| `kinger_code` | appel au 606 | Kinger | « Tapez les quatre chiffres ; étoile pour réentendre l'interception » |
| `kinger_bravo` | 606 | Kinger | « Je savais que je n'étais pas paranoïaque » (court ; le morceau 1 suit) |
| `kinger_morceau` | 606 (après le bravo, et rappel d'un lieu fini) | Kinger | Morceau n°1 du message codé : **morse `5.1607`, joué deux fois** (environ 1 min 15) |
| `zooble_mission` | appel sortant 707 | Zooble (Kore) | La console de Caine, taper « aide » |
| `zooble_code` | appel au 707, ou rappel de Zooble quand le code s'affiche | Zooble | « T'as le code du coffre ? Tape-le » |
| `zooble_bravo` | 707 | Zooble | « Pas mal, vous avez hacké Caine » (court ; le morceau 2 suit) |
| `zooble_morceau` | 707 (après le bravo, et rappel d'un lieu fini) | Zooble | Morceau n°2 du message codé : **morse `87 -52.`** (longue pause entre les deux nombres), joué deux fois |
| `caine_appel` | appel sortant 808 (début) | Caine | Se moque (« le code, je l'ai caché là où vous ne le trouverez jamais »), puis « Pomni, qu'est-ce que tu fais avec ce téléphone ? » |
| `caine_deal` | appel sortant « deal » | Caine | À 20 min de la fin : « un indice contre 2 minutes, tapez 1 pour accepter, 2 pour refuser » |
| `caine_deal_oui` | idem (après 1) | Caine | « Marché conclu ! Regardez l'écran » |
| `caine_deal_non` | idem (après 2 ou rien) | Caine | « Trop fiers ? Tant pis ! » |
| `pomni_mission` | appel sortant 808 (suite) | Pomni (Achernar) | Morceau n°3 du message codé : **morse `653880`, joué deux fois** (environ 1 min 25), sans dire que c'est du morse ni du GPS ; « mettez les trois morceaux bout à bout » ; cliquer sur le bouton de l'écran pour que Pomni rappelle |
| `pomni_code` | appel au 808, ou rappel de Pomni (bouton « J'ai le code ») | Pomni | « Tapez le code à 4 chiffres » ; étoile = réécouter le dernier morceau |
| `pomni_bravo` | 808 | Pomni | La porte EXIT s'ouvre, regardez l'écran |
| `ligne_fermee` | lieu fermé | Caine | « Ce numéro n'est pas encore ouvert » |
| `lieu_fini` | lieu fini | Caine | « Vous avez déjà réussi ici » |
| `code_attente` | tous les lieux | Caine | « Tapez le code à quatre chiffres » |
| `code_faux` | tous les lieux | Caine | « Faux ! Retapez le code » |
| `ragatha` | 101 | Ragatha (Sulafat) | Easter egg, petit conseil : un message sans sens est peut-être codé |
| `jax` | 202 | Jax (Algenib) | Easter egg |
| `bubble` | 303 | Bubble (Laomedeia) | Easter egg |
| `caine_urgence` | 911 | Caine | Easter egg |
| `inconnu` | autre | Caine | « Ce numéro n'existe pas » |

Pour ne générer que les messages manquants (sans refaire les autres) : `node --env-file=../.env generer-voix-chirp.mjs --nouveaux`.

Le message en morse est la position GPS `5.160787 -52.653880` découpée en trois morceaux (`MORCEAUX` dans `generer-voix-chirp.mjs` : `5.1607`, `87 -52.`, `653880`) ; la durée d'un point est `UNITE_MORSE` (0,25 s). Pour changer la position ou la vitesse, modifie ces constantes, supprime `sons/kinger_morceau.wav`, `sons/zooble_morceau.wav` et `sons/pomni_mission.wav`, relance avec `--nouveaux`, puis mets à jour l'indice 3 de la porte EXIT dans `index.src.html`, la fiche du MJ et la fiche morse.

Fonctionnement des appels : un lieu se joue avec trois contextes d'Asterisk (`[lieu]`) : mission (appel sortant au clic sur le lieu), saisie du code (appel sortant `code707` / `code808`, dès que le code est affiché ou demandé) et appel entrant (secours, réécoute du morceau d'un lieu fini).

Si tu changes le code de Kinger, modifie-le à **trois** endroits : `CODE_KINGER` dans `generer-voix-chirp.mjs`, `CODE_606` dans `asterisk/extensions.conf` et `CONFIG.codes` dans `portail-web/index.html`. Les autres codes sont à deux endroits (dialplan et portail).
