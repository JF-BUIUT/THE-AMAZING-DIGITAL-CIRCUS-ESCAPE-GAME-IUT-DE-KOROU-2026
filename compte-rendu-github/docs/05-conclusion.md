# Conclusion commune

> ✏️ **À COMPLÉTER par les deux auteurs** après avoir relu les comptes rendus individuels. Le texte ci-dessous est une base à reprendre avec vos mots.

## Bilan

Nous avons réalisé un escape game complet, **« L'Incroyable Cirque Numérique »**, entièrement piloté par un **Raspberry Pi** qui sert de serveur de jeu. Quatre technologies (et même plus) s'y parlent par un seul protocole, **MQTT** :

- un **portail web** qui centralise l'état de la partie ;
- la **téléphonie IP** (Asterisk et un vrai téléphone de bureau) : le cirque appelle les joueurs ;
- un **M5Stack** pour la porte EXIT ;
- une **boîte STM32** reliée en USB ;
- un **QR code** qui boucle la partie sur un message de prévention.

**Résultat des tests** : les **8 équipes** qui ont joué les 3 et 4 décembre sont **toutes arrivées au bout du jeu**, en 17 minutes en moyenne (de 11 min 48 s à 25 min). Le jeu est donc jouable de bout en bout par des joueurs qui ne le connaissaient pas.

## Ce qui a bien fonctionné
- L'architecture **autour de MQTT** : chaque module reste simple (un événement en entrée, un événement en sortie), et on peut **déboguer toute une partie en écoutant le bus**.
- Un **portail hors-ligne** : aucune dépendance à internet, un seul fichier à déployer.
- Les **outils de test sans matériel** (appels simulés, panneau du maître du jeu, simulateur du M5Stack).
- Les **contenus de cybersécurité** réellement manipulés par les joueurs (DTMF, base64, MD5 et dictionnaire, stéganographie audio, quishing).

## Ce qui est à améliorer
- **La durée** : les parties ont duré 12 à 25 minutes, contre 45 minutes imaginées au départ. Si une durée plus longue est souhaitée (JPO), il faut ajouter de la matière ; si l'objectif est 25 minutes, nous y sommes.
- **La fiabilité du téléphone** : l'enregistrement du téléphone auprès d'Asterisk était la principale source de pannes (corrigé par un réenregistrement toutes les 2 minutes). Ajouter une horloge fiable (RTC) au Pi.
- **Les indices** : peu utilisés ; à rendre plus visibles.
- **La partie encore à tester** avec de vrais joueurs : rappel de Pomni et rejeu des morceaux de morse au téléphone.

## Perspectives
- **Version JPO** : parcours plus accessible aux non-spécialistes, vidéo de présentation.
- **Version Saint-Malo** : nouvelles coordonnées, nouvelle salle, nouveaux codes (procédure dans [enigmes/07](../enigmes/07-porte-exit-morse-gps/README.md)).
- Un **réseau dédié** au jeu et une **sauvegarde automatique** de la configuration.

## Ce que nous retenons
✏️ Quelques phrases communes : ce que le travail à deux a apporté, ce que nous referions autrement.
