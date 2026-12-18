# Énigme 7 : la porte EXIT (808), morse → GPS → salle → code

**Auteur : Jonael** · **Supports : téléphone IP, Asterisk, synthèse vocale, fiche imprimée, une salle** · **Code final : 2580**

## Ce que vivent les joueurs
Quand les lieux 1 et 2 sont finis, la porte EXIT apparaît sur la carte. En cliquant dessus, un « numéro inconnu » appelle : Caine se moque, puis Pomni pirate la ligne et donne le **troisième morceau** d'un message fait de bips. Les deux premiers morceaux ont été donnés en récompense par Kinger et Zooble. **Personne ne dit que c'est du morse, ni que c'est une position GPS** : le portail l'apprend progressivement par des indices.

| Indice | Contenu |
|---|---|
| 1 | Les bips sont un code de signaux courts et longs, en trois morceaux |
| 2 | C'est du **morse** (tableau des chiffres) |
| 3 | Les nombres obtenus, bout à bout, sont des **coordonnées GPS** |
| 4 | Une application de cartes donne une **salle** |
| 5 | Demander au maître du jeu |

## La solution
| Morceau | Source | Décodé |
|---|---|---|
| 1 | Kinger (606) | `5.1607` |
| 2 | Zooble (707) | `87` · longue pause · `-52.` |
| 3 | Pomni (808) | `653880` |

`5.1607` + `87` = **5.160787** (latitude) ; `-52.` + `653880` = **-52.653880** (longitude). Une application de cartes ouvre l'endroit, où un code à **4 chiffres** est affiché. Les joueurs cliquent sur « **J'ai le code : appelez-moi** » : Pomni rappelle, et le code se tape sur le téléphone.

## Comment c'est construit

### 1. Le message en morse
Le fichier [`code/telephone/generer-voix-chirp.mjs`](../../code/telephone/generer-voix-chirp.mjs) génère toutes les voix et le morse :

```js
const MORCEAUX = ['5.1607', '87 -52.', '653880'];
if (MORCEAUX.join('').replace(/ /g, '') !== '5.160787-52.653880') throw new Error('...');
const UNITE_MORSE = 0.25;   // durée d'un point, en secondes
```
- Un **point** dure `UNITE_MORSE` (0,25 s), un **tiret** 3 fois plus ; bip à **650 Hz**, léger souffle de ligne.
- Le morse est volontairement **lent** (environ 5 mots par minute) : à 0,12 s il était trop rapide pour être noté à l'oreille.
- Il est **découpé en trois morceaux** donnés au fil des épreuves (au lieu d'un long message de 1 minute 30 d'un coup, jugé trop long).
- Chaque morceau est dit **deux fois** (« Je répète »).
- Les morceaux sont rejouables : rappeler le 606 ou le 707 une fois le lieu terminé, ou le 808 puis la touche étoile.
- La table de morse ne contient **que les chiffres, le point, le tiret et la virgule** : la fiche imprimée aussi (pas de lettres).

### 2. Le dialplan Asterisk
Dans [`extensions.conf`](../../code/telephone/asterisk/extensions.conf), contexte `[lieu]` : après le « bravo » d'un lieu, le morceau est joué (`Playback(cirque/${ARG2}_morceau)`), sauf pour Pomni dont le morceau est dans la mission. Le contexte `[missions]` pour le 808 joue d'abord Caine (`caine_appel`), puis la mission de Pomni.

### 3. La fiche morse
[`outils/fiche-morse/fiche-morse.pdf`](../../outils/fiche-morse/fiche-morse.pdf) (1 page A4) : principe des points et tirets, tableau des chiffres, méthode en 4 étapes, grille de notes pour les 3 morceaux. Elle est donnée aux joueurs quand l'indice 2 est tombé.

### 4. La salle
Écrire **2580** bien visible dans la salle correspondant aux coordonnées. Le portail ne peut pas savoir que les joueurs ont trouvé le code : d'où le bouton « J'ai le code ».

## Réutiliser le jeu dans un autre lieu
1. Choisir la salle, relever ses **coordonnées GPS** (latitude, longitude, 6 décimales).
2. Éditer `MORCEAUX` dans `generer-voix-chirp.mjs` : découper la chaîne en 3 parties (le test d'égalité du script vérifie l'assemblage ; **mettre un espace entre deux nombres** pour obtenir une longue pause).
3. Supprimer `kinger_morceau.wav`, `zooble_morceau.wav` et `pomni_mission.wav`, puis `node --env-file=../.env generer-voix-chirp.mjs --nouveaux`.
4. Copier les `.wav` dans `/usr/share/asterisk/sounds/cirque/` du Pi.
5. Changer le code : `CONFIG.codes[808]` (portail) et `CODE_808` (dialplan), puis l'afficher dans la salle.
6. Mettre à jour l'indice 4 et les fiches (MJ et morse).

## Piste cyber
Encodage d'une information (morse) sans la protéger : n'importe qui qui l'entend peut la décoder. Les coordonnées GPS sont une donnée sensible (géolocalisation).
