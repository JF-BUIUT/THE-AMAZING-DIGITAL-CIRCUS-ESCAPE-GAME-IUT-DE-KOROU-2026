# 4. Retours des testeurs (« cobayes ») et améliorations

Les parties jouées les **3 et 4 décembre 2026** ont été enregistrées automatiquement par le Raspberry Pi (fichier [`resultats/equipes.csv`](../resultats/equipes.csv)). Cette page analyse ces données, puis propose les changements pour la version JPO et la version Saint-Malo.

> ✏️ **À COMPLÉTER par les auteurs** : les remarques **orales ou écrites** des joueurs (ce qu'ils ont aimé, ce qui les a bloqués, les bugs vus) ne sont pas dans les fichiers du Pi. Les ajouter dans la section 3. Je n'ai volontairement rien inventé.

## 1. Résultats enregistrés

Le **temps** est celui du chrono du jeu : il démarre au clic sur « COMMENCER L'AVENTURE » et s'arrête quand la porte EXIT est attrapée (la scène finale, environ 1 min 30, n'est pas comptée). **Score = temps + 1 minute par indice demandé** (plus il est bas, mieux c'est).

| Date | Équipe | Temps | Indices | Erreurs | Score |
|---|---|---|---|---|---|
| 03/12 15:38 | TEST *(test des concepteurs)* | 16:59 | 0 | 1 | 16:59 |
| 03/12 15:41 | YALI *(test des concepteurs)* | 00:19 | 0 | 0 | 00:19 |
| 03/12 17:44 | rt3 | 21:24 | 3 | 2 | 24:24 |
| 03/12 19:03 | rt2 | 25:00 | 1 | 0 | 26:00 |
| 03/12 19:28 | GCCD3 | 13:42 | 0 | 3 | 13:42 |
| 03/12 19:56 | GCCD6 | 14:00 | 1 | 0 | 15:00 |
| 03/12 20:26 | GCCD5 | 16:24 | 0 | 2 | 16:24 |
| 03/12 21:19 | GEII2 | 16:09 | 2 | 2 | 18:09 |
| 04/12 14:04 | sylvio *(hors classement final)* | 11:48 | 0 | 1 | 11:48 |
| 04/12 14:34 | Team-AC *(hors classement final)* | 17:31 | 0 | 2 | 17:31 |

Les deux premières lignes (TEST, YALI) sont des essais des concepteurs, et les deux dernières (sylvio, Team-AC) ne font pas partie du classement final : ces quatre lignes sont exclues des statistiques ci-dessous.

## 2. Analyse

Sur les **6 équipes** du classement final (3 décembre) :

| Mesure | Valeur |
|---|---|
| Temps moyen | **17 min 47 s** |
| Temps médian | **16 min 17 s** |
| Plus rapide / plus lent | 13 min 42 s (GCCD3) / 25 min (rt2) |
| Indices demandés | 7 au total, 0 pour 2 équipes sur 6 |
| Erreurs (points de santé mentale perdus) | 9 au total, 1,5 par équipe |
| Parties terminées | 6 sur 6 |

**Ce que montrent les chiffres**

1. **Toutes les équipes sont arrivées au bout.** Le jeu est donc jouable de bout en bout par des joueurs qui ne l'avaient jamais vu.
2. **Le jeu est plus court que prévu.** Nous avions conçu un jeu de 45 minutes ; les équipes ont mis 14 à 25 minutes (environ 18 en moyenne), auxquelles s'ajoutent le briefing et la fin (environ 4 minutes). Par rapport aux **25 minutes** du cahier des charges, 5 équipes sur 6 sont **sous** la durée imposée.
3. **La plupart des équipes ont eu besoin d'indices** (4 sur 6 en ont demandé au moins un, 7 au total). À croiser avec leurs remarques.
4. **Les équipes « techniques » ne sont pas les plus rapides.** Les deux équipes les plus lentes (rt3 et rt2) semblent être des équipes de R&T, d'après leurs noms. À vérifier : elles se sont peut-être attardées sur les énigmes informatiques (console, spectrogramme) alors que d'autres équipes ont suivi les indices à l'oreille.
5. La partie de **rt2 dure exactement 25:00** : c'est suspect (arrêt par le chrono ? clic sur « Victoire » du MJ ?). ✏️ *À confirmer par les auteurs.*

## 3. Remarques des joueurs

✏️ **À COMPLÉTER** (tableau à remplir à partir des échanges avec les équipes) :

| Équipe | Ce qui a plu | Ce qui a bloqué | Bugs ou interventions du MJ |
|---|---|---|---|
| rt3 | | | |
| rt2 | | | |
| GCCD3 | | | |
| GCCD6 | | | |
| GCCD5 | | | |
| GEII2 | | | |

## 4. Incidents techniques que nous avons rencontrés

Ces points viennent de nos propres tests et de la mise au point du matériel (ils sont détaillés dans [le CR de Jonael](../cr-individuels/CR-Jonael.md)) :

| Incident | Cause | Correction |
|---|---|---|
| Le téléphone IP ne sonnait pas alors qu'on pouvait appeler le serveur | Il n'était plus **enregistré** auprès d'Asterisk (un appel sortant du téléphone n'a pas besoin d'enregistrement, un appel entrant si) | Réenregistrement toutes les **2 minutes** (au lieu d'1 heure) : il redevient joignable seul |
| Le Pi démarre avec une mauvaise heure | Pas de pile d'horloge (RTC) : l'heure saute à la synchronisation réseau | Brancher le Pi en premier, attendre, puis le téléphone ; idéalement ajouter un module RTC |
| Le portail affichait « Personne n'a décroché » alors que les joueurs étaient au téléphone | Le portail ignorait qu'un appel était en cours | Nouvel état « EN LIGNE » |
| Le morse était trop rapide et trop long | Un seul message de 6 chiffres à pleine vitesse | Vitesse divisée par 2 et message découpé en **3 morceaux** donnés au fil des épreuves |
| L'appel demandait de rappeler soi-même pour taper un code | Conception initiale | Le téléphone **rappelle tout seul** dès que le code est affiché |
| Chiffres tapés non pris en compte pendant un test | Test mal conçu (la voix ignorait les touches) ; le téléphone envoyait bien du **DTMF RFC 4733** | Vérifié en capturant le trafic réseau |

## 5. Ce qu'il faut changer

### Pour la version **JPO** (public varié, souvent débutant)

- **Rallonger ou assumer la durée** : si l'objectif est 25 minutes, c'est déjà bon ; pour une visite plus longue, ajouter une quatrième épreuve (la boîte STM32) ou imposer un ordre.
- **Rendre les indices visibles** : un bouton « Indice » bien visible pour les joueurs (et pas seulement pour le MJ), avec le coût en temps affiché.
- **Adoucir la console** (base64, MD5, dictionnaire) pour les non-informaticiens : mettre la liste de commandes sur la feuille d'aide dès le départ.
- **Filmer la mise en place** pour la vidéo de la JPO (voir `videos/`).
- **Un réseau dédié** au jeu (routeur Wi-Fi à nous) plutôt que le Wi-Fi de l'école, pour être indépendant d'une panne ou d'un portail captif.

### Pour la version **Saint-Malo**

- **Changer le lieu** : nouvelles coordonnées GPS, nouvelle salle et nouveau code (voir [l'énigme 7](../enigmes/07-porte-exit-morse-gps/README.md)), puis régénérer les 3 morceaux de morse.
- **Changer les adresses** : adresse IP du Pi (réservation DHCP), Wi-Fi du M5Stack (`config.h`).
- **Mettre le Pi à l'heure de façon fiable** (module RTC) et **tester le jeu complet une heure avant**.
- **Une partie complète de répétition** avec un enregistrement de tous les messages MQTT (`mosquitto_sub -t "cirque/#" -v`) pour retrouver rapidement l'origine d'un bug.

### Dans tous les cas

- Relire les temps réels avant de choisir la durée affichée du chrono (paramètre `?duree=`).
- Garder la procédure « avant chaque équipe : Réinitialiser la partie ».
