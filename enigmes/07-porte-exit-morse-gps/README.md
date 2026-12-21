# Énigme 7 : la porte EXIT (808), GPS → salle → code

**Auteur : Jonael** · **Supports : téléphone IP, Asterisk, synthèse vocale, fiche imprimée, une salle** · **Code final : 2580**

## Ce que vivent les joueurs
Quand les lieux 1 et 2 sont finis, la porte EXIT apparaît sur la carte. En cliquant dessus, un « numéro inconnu » appelle : Caine se moque, puis Pomni pirate la ligne et donne le **troisième morceau** d'un message fait de bips. Les deux premiers morceaux ont été donnés en récompense par Kinger et Zooble. **Personne ne dit que c'est du morse, ni que c'est une position GPS** : le portail l'apprend progressivement par des indices.

| Indice | Contenu |
|---|---|
| 1 | Les nombres obtenus, bout à bout, sont des **coordonnées GPS** |
| 2 | Une application de cartes donne une **salle** |
| 3 | Demander au maître du jeu |

## La solution
| Morceau | Source | Décodé |
|---|---|---|
| 1 | Kinger (606) | `5.1607` |
| 2 | Zooble (707) | `87` · longue pause · `-52.` |
| 3 | Pomni (808) | `653880` |

`5.1607` + `87` = **5.160787** (latitude) ; `-52.` + `653880` = **-52.653880** (longitude). Une application de cartes ouvre l'endroit, où un code à **4 chiffres** est affiché. Les joueurs cliquent sur « **J'ai le code : appelez-moi** » : Pomni rappelle, et le code se tape sur le téléphone.

## Comment c'est construit

### 1. Le dialplan Asterisk
Dans [`extensions.conf`](../../code/telephone/asterisk/extensions.conf), contexte `[lieu]` : après le « bravo » d'un lieu, le morceau est joué (`Playback(cirque/${ARG2}_morceau)`), sauf pour Pomni dont le morceau est dans la mission. Le contexte `[missions]` pour le 808 joue d'abord Caine (`caine_appel`), puis la mission de Pomni.

### 2. La salle
Écrire **2580** bien visible dans la salle correspondant aux coordonnées. Le portail ne peut pas savoir que les joueurs ont trouvé le code : d'où le bouton « J'ai le code ».

## Réutiliser le jeu dans un autre lieu
1. Choisir la salle, relever ses **coordonnées GPS** (latitude, longitude, 6 décimales).
2. Changer le code : `CONFIG.codes[808]` (portail) et `CODE_808` (dialplan), puis l'afficher dans la salle.
3. Mettre à jour l'indice 4 et les fiches (MJ).

## Piste cyber
Encodage d'une information sans la protéger : n'importe qui qui l'entend peut la décoder. Les coordonnées GPS sont une donnée sensible (géolocalisation).
