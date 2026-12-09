# Énigme 9 : la fin, le QR code piégé

**Auteur : Jonael** · **Supports : portail web, nginx, Raspberry Pi, MQTT, smartphone d'un joueur**

## Ce que vivent les joueurs
Quand la porte EXIT est attrapée : « SORTIE TROUVÉE ! », confettis, puis un **QR code plein écran** : « Scannez pour quitter la simulation ». Un joueur scanne avec son téléphone : il est envoyé vers un **rickroll** (vidéo YouTube de Rick Astley). Sur l'écran principal, un **faux téléchargement** de 60 secondes (« Envoi de vos photos à Caine… »), puis :

> **« Il ne faut jamais scanner un QR code sans en être sûr. »**

avec 4 conseils, puis le résultat de l'équipe et le classement.

## Chaîne technique
```mermaid
sequenceDiagram
  participant P as Portail (navigateur)
  participant Pi as Raspberry Pi
  participant T as Téléphone du joueur
  P->>P: affiche /qr-sortie.svg (QR code)
  T->>Pi: GET /sortie.html (nginx)
  Pi->>Pi: pont lit le journal d'accès nginx
  Pi-->>P: MQTT cirque/portail/qr = scan
  T->>T: sortie.html redirige vers YouTube
  P->>P: 60 s de faux téléchargement, puis prévention
```

- **Le QR code** est généré par le pont ([`pont-cirque.sh`](../../code/telephone/pont-cirque.sh)) avec `qrencode` : il pointe vers `http://<adresse du Pi>/sortie.html` et est **régénéré** automatiquement si l'adresse du Pi change (vérification toutes les 30 s).
- **La page de sortie** ([`sortie.html`](../../code/portail-web/sortie.html)) redirige **instantanément** vers YouTube (`meta refresh` à 0 s et `location.replace`, avec un lien de secours).
- **La détection du scan** : le pont surveille `/var/log/nginx/access.log` (`tail -F | grep 'GET /sortie.html'`) et publie `cirque/portail/qr scan`. Le portail passe alors au faux téléchargement.
- **Sans scan** pendant 2 min 30, la bascule se fait toute seule ; le MJ peut aussi la déclencher (« Simuler le scan »).

## Prérequis
- Le smartphone du joueur doit pouvoir joindre **le Pi** (même réseau) **et internet** (pour YouTube).
- `qrencode` et `nginx` installés sur le Pi.

## Piste cyber
Hameçonnage par QR code (« quishing ») : un QR code peut mener n'importe où ; ici la leçon est donnée **après** le piège, de façon bienveillante (c'est un rickroll, pas un vrai danger).
