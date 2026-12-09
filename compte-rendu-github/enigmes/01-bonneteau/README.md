# Énigme 1 : le bonneteau

**Auteur : Jonael** · **Support : portail web** · **Durée visée : environ 3 minutes**

## Ce que vivent les joueurs
Après le briefing, trois chapeaux apparaissent. Un ticket est caché sous l'un d'eux, puis les chapeaux sont mélangés (6 échanges). Les joueurs doivent suivre le bon chapeau et cliquer dessus. Une erreur coûte 2 points de « santé mentale » ; réussir donne un **ticket** affiché sous le numéro d'urgence.

**Solution** : suivre des yeux le chapeau choisi. Voir [docs/02-solutions.md](../../docs/02-solutions.md).

## Comment c'est construit
Tout est dans la page web (HTML, CSS, JavaScript, pas de bibliothèque) :

- l'objet `Bonneteau` de [`code/portail-web/index.src.html`](../../code/portail-web/index.src.html) (rechercher `const Bonneteau`) gère le mélange (animation de permutation des positions), le clic et le résultat ;
- la jauge `Stability` (santé mentale) enlève 2 points à chaque erreur ;
- à la réussite, le portail publie `cirque/portail/evenement ticket_1` sur MQTT.

## Réglages
| Réglage | Où | Valeur |
|---|---|---|
| Nombre de mélanges | objet `Bonneteau` | 6 |
| Coût d'une erreur | objet `Stability` | 2 points |

## Tests et difficultés
- Nous avons réduit l'épreuve d'accueil à une seule aventure (le bonneteau) pour tenir en environ 3 minutes ; la version initiale avait trois aventures et durait 6 minutes.
- Test : ouvrir `code/portail-web/index.html` dans un navigateur, sans Raspberry Pi (le jeu fonctionne hors ligne ; MQTT est facultatif).
