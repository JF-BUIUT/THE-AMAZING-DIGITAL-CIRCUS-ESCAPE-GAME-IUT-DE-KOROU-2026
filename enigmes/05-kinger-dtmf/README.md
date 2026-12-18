# Énigme 5 : le Fort de Kinger, l'écoute DTMF (606)

**Auteur : Jonael** · **Supports : téléphone IP, Asterisk, portail web** · **Code : 9173**

## Ce que vivent les joueurs
Sur la carte du cirque, ils cliquent sur le Fort de Kinger : **le téléphone sonne**. Kinger chuchote qu'il a « intercepté » la ligne de Caine et fait entendre deux fois quatre tonalités de touches de téléphone. À l'écran : le même son (ondes), son **spectre** (chaque touche = deux traits), un **clavier** dont chaque touche joue son propre son, et le **manuel de Kinger** (tableau des fréquences). Il faut retrouver quatre chiffres, puis **rappeler le 606** et les taper.

## Principe technique : le DTMF
Chaque touche d'un téléphone émet **deux fréquences** simultanées (une pour la ligne, une pour la colonne). Le portail contient le tableau :

```js
const DTMF = { 1: [697, 1209], 2: [697, 1336], 3: [697, 1477], 4: [770, 1209], ... };
```
(dans [`index.src.html`](../../code/portail-web/index.src.html), repérer `const DTMF`).

Les tonalités sont **synthétisées** par le navigateur (Web Audio) pour l'écran, et **générées en WAV** pour le téléphone (`kinger_mission.wav`, dans [`code/telephone/sons/`](../../code/telephone/sons/)). Le code `9173` est dans `CONFIG.codes` (portail) et `CODE_606` (Asterisk).

## Chaîne complète
1. Clic sur le lieu → le portail publie `cirque/telephone/sonner 606`.
2. Le pont `cirque-pont` fait `asterisk -rx "channel originate PJSIP/100 extension 606@missions"` → le téléphone sonne.
3. Quand le joueur décroche, Asterisk joue `kinger_mission` et publie `cirque/telephone/appel 606` : le portail ouvre l'épreuve.
4. Les joueurs rappellent le **606** (c'est le seul lieu sans rappel automatique) : `Read()` attend 4 chiffres, compare à `CODE_606`, puis publie `cirque/telephone/code 606:ok` (ou `:ko`).
5. Le portail valide le lieu ; Kinger félicite, puis donne le **morceau 1** du message en morse (voir [énigme 7](../07-porte-exit-morse-gps/README.md)).

## Réglages et pièges
- Trois codes faux : l'appel raccroche. Chaque code faux coûte 1 point de santé mentale à l'écran.
- Le téléphone doit envoyer le DTMF en **RFC 2833 / RFC 4733** (mode `rfc4733` de PJSIP). Nous l'avons **vérifié en capturant le trafic réseau** entre le Pi et le téléphone : les événements DTMF arrivent en paquets RTP de type 101, négocié par Asterisk.
- **Piège de conception** : l'extension `Playback()` d'Asterisk **ignore les touches** pendant qu'elle parle ; pour accepter un code pendant le message, il faut `Read()` ou `Background()` avec le fichier son en paramètre (c'est ce que fait le dialplan).

## Niveaux de difficulté
- Non-spécialistes : comparer à l'oreille avec le clavier à l'écran.
- Spécialistes : lire le spectre et utiliser le tableau.

## Piste cyber
Écoute d'un canal non protégé : le code circule en clair dans le son. Les touches d'un téléphone sont identifiables par leurs fréquences.
