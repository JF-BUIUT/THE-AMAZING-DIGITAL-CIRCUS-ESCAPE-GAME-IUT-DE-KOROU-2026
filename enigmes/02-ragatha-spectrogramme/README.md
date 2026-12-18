# Énigme 2 : Ragatha et le spectrogramme

**Auteur : Jonael** · **Support : portail web + un deuxième PC** · **Solution : RIEZ**

## Ce que vivent les joueurs
Dans la zone de Ragatha, le portail ne fait que **jouer une berceuse** qui « sonne faux ». Pour comprendre pourquoi, il faut **voir** le son : sur un **autre PC** de la salle, un faux bureau montre le fichier `berceuse_de_ragatha.wav` dans une reproduction d'Audacity. Les joueurs doivent trouver eux-mêmes comment afficher le **spectrogramme** (clic sur le nom de la piste → Spectrogramme). Un mot est dessiné dans les fréquences aiguës.

## Comment c'est construit
- **Le son** est synthétisé dans le navigateur (Web Audio) par l'objet `Lullaby` de [`index.src.html`](../../code/portail-web/index.src.html) : une berceuse de boîte à musique dans les graves, plus **40 sinusoïdes aiguës (de 2,6 à 8,6 kHz)** dont l'intensité dessine le mot, lettre par lettre, dans le spectrogramme.
- **Le faux Audacity** (page `http://<adresse du Pi>/?pc`, à ouvrir en plein écran avec F11) reproduit les menus, la forme d'onde, la lecture et le menu de la piste avec Spectrogramme / Multi-vue. Le spectrogramme affiché est calculé à partir du **même son** : rien n'est triché.
- Variante avec le vrai Audacity : `?berceuse` propose le `.wav` à télécharger.
- Le mot se change avec `?mots=A,B` : tout s'adapte (berceuse, texte de Jax, mot de passe admin).

## Matériel
Un second ordinateur sur le même réseau que le Pi, un casque (ou des haut-parleurs) sur le PC portail.

## Indices (dans le portail)
1. « Il faut VOIR le son. Sur l'autre ordinateur, ouvrez le fichier dans Audacity. »
2. « Cliquez sur le menu à gauche de la piste, puis Spectrogramme. Le mot a 4 lettres. »

## Tests
Vérifié dans le navigateur : le mot est lisible dans le spectrogramme affiché par le faux Audacity. ✏️ *À refaire avec le vrai Audacity avant la JPO (les réglages par défaut du spectrogramme du vrai logiciel peuvent changer la lisibilité).*

## Piste cyber
Stéganographie audio : une information invisible à l'écoute normale, visible avec le bon outil d'analyse.
