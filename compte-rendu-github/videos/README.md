# Vidéo de mise en place du jeu

> ✏️ **À COMPLÉTER** : la vidéo n'est pas encore tournée. Quand elle sera en ligne, mettre ici le lien (YouTube en « non répertorié », Drive, ou le serveur de l'école).

**Lien : _à ajouter_**

La vidéo sera aussi montrée à la **journée portes ouvertes (JPO)** de l'IUT : elle doit être claire, courte et lisible par quelqu'un qui n'a jamais vu le jeu.

## Plan proposé (4 à 6 minutes)

| # | Séquence | Durée | À montrer |
|---|---|---|---|
| 1 | Présentation | 20 s | Le titre, le scénario en deux phrases, l'équipe |
| 2 | Le matériel | 40 s | Le Raspberry Pi, le téléphone IP, le M5Stack, la boîte STM32, les deux PC |
| 3 | La mise en place | 1 min | Branchement dans l'ordre (Pi d'abord, puis le téléphone), vérification de `pjsip show contacts`, ouverture du portail et de `?pc`, **réinitialisation de la partie**, code **2580** affiché dans la salle |
| 4 | Le schéma | 30 s | L'architecture MQTT (le schéma de [docs/00-introduction.md](../docs/00-introduction.md)) |
| 5 | Une partie en accéléré | 1 min 30 | Bonneteau, Ragatha, Jax, plantage 404, premier appel du téléphone, console, morse, porte EXIT, QR code |
| 6 | Les coulisses | 40 s | `mosquitto_sub -t 'cirque/#' -v` pendant la partie, le panneau du maître du jeu |
| 7 | Conclusion | 20 s | Résultats (8 équipes sur 8 ont fini, 17 min en moyenne), ce qui reste à améliorer |

## Conseils de tournage
- Filmer l'écran avec une **capture d'écran** (pas avec un téléphone) pour le portail et le terminal.
- Filmer **le téléphone qui sonne** et les joueurs qui décrochent : c'est le moment le plus parlant.
- Enregistrer le son du téléphone et du portail sur des pistes séparées si possible.
- Mettre des **sous-titres** (salle bruyante, JPO).
