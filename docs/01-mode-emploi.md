# 1. Mode d'emploi du jeu

Ce document s'adresse au **maître du jeu (MJ)** : la personne qui prépare la salle, lance la partie et dépanne les joueurs.

## 1. Matériel nécessaire

| Élément | Remarque |
|---|---|
| Raspberry Pi (3, 4 ou 5) + alimentation | Serveur de jeu, branché au réseau de la salle (Wi-Fi ou câble) |
| Téléphone IP SIP (ici un modèle de type Yealink T28) | Branché **par câble Ethernet directement sur le Raspberry Pi** (voir [06-installation-raspberry.md](06-installation-raspberry.md)) |
| PC « portail » + écran | Affiche le portail en plein écran (Chrome ou Edge), avec casque ou haut-parleurs |
| Deuxième PC (même réseau) | Faux bureau d'Audacity pour l'énigme de Ragatha (page `?pc`) |
| M5Stack (Core) | Porte EXIT ; Wi-Fi 2,4 GHz sur le même réseau que le Pi |
| Boîte STM32 (reliée en USB au Pi) | Épreuve des trames / messages (voir CR de Yali) |
| Smartphone avec internet | Pour scanner le QR code de fin (le rickroll est sur YouTube) |
| Fiches imprimées | `outils/fiche-mj/`, `outils/fiche-morse/`, `outils/flyer/` |
| Une salle avec un code à 4 chiffres affiché (**2580**) | La salle correspond aux coordonnées GPS décodées par les joueurs |

## 2. Préparation (avant l'arrivée des joueurs)

1. **Allumer le Raspberry Pi en premier**, attendre 2 minutes, **puis** brancher le téléphone IP (le Pi lui donne son adresse et le téléphone s'enregistre auprès d'Asterisk).
2. Vérifier que le téléphone est joignable : depuis un PC du même réseau, `ssh <utilisateur>@<adresse du Pi>` puis `sudo asterisk -rx 'pjsip show contacts'` doit afficher le poste `100` en **Avail**.
3. Sur le PC portail, ouvrir `http://<adresse du Pi>/` en plein écran (F11, ou mode kiosque). Cliquer une fois sur la page pour débloquer le son.
4. Sur le second PC, ouvrir `http://<adresse du Pi>/?pc` en plein écran (faux Audacity).
5. Allumer le M5Stack (il se connecte seul au Wi-Fi et à MQTT : l'écran reste noir tant que la partie n'a pas commencé).
6. Écrire **2580** de façon bien visible dans la salle qui correspond aux coordonnées GPS.
7. Ouvrir le **panneau MJ** avec la touche **F9** (ou `?gm` dans l'adresse). Vérifier l'état du M5Stack.
8. **Faire un appel test** : cliquer sur un lieu de la carte, vérifier que le téléphone sonne, puis cliquer sur **« ↺ Réinitialiser la partie »**.
9. Imprimer la fiche MJ et la fiche morse.

> **À faire avant chaque nouvelle équipe : « ↺ Réinitialiser la partie »** (panneau MJ). Cela referme toutes les lignes téléphoniques et remet le M5Stack et la boîte STM32 à zéro.

## 3. Déroulement d'une partie

| Phase | Ce que font les joueurs | Support |
|---|---|---|
| Démarrage | Lisent le briefing, cliquent sur **▶ COMMENCER L'AVENTURE** : le chrono démarre | Portail |
| Accueil | Bonneteau : suivre le chapeau, gagner un ticket | Portail |
| Grand chapiteau | Ragatha (spectrogramme sur l'autre PC) et Jax (texte caché) en parallèle : 2 mots | Portail + 2e PC |
| Panneau admin | Tapent `RIEZ DANSEZ` : le portail « plante » (404) | Portail |
| Appel du 404 | Composent le 404 : Gangle parle, la carte du cirque s'ouvre | Téléphone |
| Lieu 1, Fort de Kinger | Écoutent des tonalités de touches, retrouvent le code `9173`, le tapent en rappelant le 606 | Téléphone + portail |
| Lieu 2, Salle des machines | Console de pirate, code `1337` : Zooble rappelle pour le taper | Portail + téléphone |
| Lieu 3, Porte EXIT | Assemblent un message en morse (3 morceaux), décodent un GPS, vont dans la salle, trouvent `2580` | Téléphone + salle |
| Porte EXIT | Attrapent la porte 3 fois | M5Stack |
| Fin | QR code, scan, rickroll, faux téléchargement, message de prévention, classement | Portail |

Le chrono démarre au clic sur « COMMENCER » et s'arrête quand la porte EXIT est attrapée.

## 4. Le téléphone (rappel)

| Numéro | Personnage | Rôle |
|---|---|---|
| 404 | Gangle | Ouvre la carte (fermé tant que le portail n'a pas planté) |
| 606 | Kinger | Lieu 1, code à taper |
| 707 | Zooble | Lieu 2, code à taper |
| 808 | Pomni | Lieu 3, code à taper |
| 101, 202, 303, 911 | Ragatha, Jax, Bubble, Caine | Clins d'œil |
| autre | Caine | « Ce numéro n'existe pas » |

- **Les missions** : le téléphone sonne dès que les joueurs **cliquent sur un lieu** de la carte. Il suffit de décrocher.
- **Les codes** : dès que le code est affiché à l'écran, le téléphone sonne et le personnage demande de le taper. Exception : Kinger (les joueurs rappellent eux-mêmes le 606), et la porte EXIT (bouton « J'ai le code : appelez-moi »).
- **Si personne ne décroche** : deux essais de 32 s, puis le portail affiche « Personne ? » avec un bouton **« Refaire sonner »**.

## 5. Panneau du maître du jeu (touche F9)

| Problème | Action |
|---|---|
| Équipe bloquée | 💡 Indice |
| Étape à passer | ⏭ Suivant |
| Téléphone en panne | Champ « N° » : 📞 Simuler l'appel ou ✔ Code bon |
| Le téléphone n'a pas sonné | 🔔 Relancer l'appel |
| Personne ne scanne le QR code | 📲 Simuler le scan |
| Nouvelle équipe | ↺ Réinitialiser la partie |
| Chrono | Pause, reprise, ±5 min, victoire |
| Faire parler Caine | Texte libre |

## 6. Dépannage rapide

| Symptôme | Cause probable | Solution |
|---|---|---|
| Le téléphone ne sonne pas | Il n'est plus enregistré auprès d'Asterisk | `sudo asterisk -rx 'pjsip show contacts'` ; sinon débrancher/rebrancher le câble du téléphone, attendre 2 minutes. Vérifier que « Ne pas déranger » est sur **off** |
| On peut appeler le serveur mais le serveur n'appelle pas | Même cause (appel sortant du téléphone = sans enregistrement ; appel entrant = enregistrement obligatoire) | idem |
| Les chiffres tapés ne sont pas pris | Mauvais mode DTMF du téléphone | Régler le téléphone en **RFC 2833 / RFC 4733** |
| Le portail n'a pas de son | Navigateur | Cliquer une fois sur la page ; vérifier le volume |
| Le portail ne reçoit plus les appels | MQTT hors ligne | `sudo systemctl status mosquitto` ; recharger la page |
| Le M5Stack reste « hors_ligne » | Wi-Fi ou broker | Vérifier le Wi-Fi 2,4 GHz et que le broker écoute sur 1883 |
| Le QR code mène à une page d'erreur | Adresse du Pi changée | Le pont régénère le QR ; recharger le portail |

## 7. Aides pour les joueurs

- Les **indices du portail** : bouton Indice du MJ ou automatique après 2 min 30 sans progrès (3 paliers par lieu).
- La **fiche morse** (`outils/fiche-morse/fiche-morse.pdf`), à donner quand les joueurs ont compris que les bips sont du morse.
- La **fiche « guide de survie »** (page 2 de la fiche MJ) : tableau DTMF, aide Audacity, morse, commandes de la console.
