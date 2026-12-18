# Énigme 6 : la Salle des machines, la console de Caine (707)

**Auteur : Jonael** · **Supports : portail web, Asterisk** · **Code : 1337**

## Ce que vivent les joueurs
Zooble appelle (mission), puis une **fausse console de commandes** s'ouvre à l'écran : rien n'est exécuté sur le Pi, c'est une simulation écrite en JavaScript. Les joueurs doivent ouvrir le coffre de Caine.

## Chemin de résolution
1. `aide` (liste des commandes), `ls` (fichiers : `LISEZMOI.txt`, `journal.log`, `note.txt`, `hash.txt`, `residents.txt`).
2. `cat note.txt` : un texte **encodé en base64** → `decode note.txt` donne le mot de passe de l'ancien coffre : **bouffon**.
3. `coffre bouffon` → « mot de passe expiré, changé à 03:13 » (indice dans `journal.log`).
4. `cat hash.txt` : une **empreinte MD5** → `crack hash.txt residents.txt` lance une **attaque par dictionnaire** (animée) : le mot est **bubble**.
5. `coffre bubble` → code **1337**. Zooble **rappelle toute seule** pour le faire taper.

Commandes bonus : `grep`, `md5`, `whoami`, `sudo`, `rm` (coûte 1 point), `ping`, `nmap`, `sl`, `hack`, `ls -a` (fichier caché). Tab complète les commandes et les noms de fichiers, la flèche haut rappelle la commande précédente.

## Comment c'est construit
- Les textes affichés sont dans l'objet `FICHIERS` et l'aide dans `CONSOLE_AIDE` ; la logique des commandes dans l'objet `Terminal` de [`index.src.html`](../../code/portail-web/index.src.html).
- **base64** : le portail utilise `atob()` du navigateur.
- **MD5** : réimplémenté en JavaScript (fonction `md5`) car le navigateur n'en fournit pas ; l'empreinte `a3fa9e0b6b24b1cada4b756c0d240444` est celle du mot `bubble`. La commande `md5 <mot>` permet de vérifier.
- **Attaque par dictionnaire** : `crack` calcule le MD5 de chaque mot de `residents.txt` et le compare à l'empreinte, avec une animation de progression.
- Quand le coffre s'ouvre, le portail publie `coffre_ouvert` et demande l'appel de code : `cirque/telephone/sonner code707`. Le pont lance `channel originate … extension code707@missions` : Zooble demande le code. Un code bon publie `707:ok`.

## Changer le mot de passe / le code
Le mot de passe du coffre et le nouveau mot (« bubble ») sont dans `Terminal` ; changer le mot impose de **recalculer l'empreinte MD5** (`md5 <mot>` dans la console) et de la mettre dans `hash.txt`. Le code se change dans `CONFIG.codes` **et** `CODE_707`.

## Piste cyber (la plus riche du jeu)
- **Encoder n'est pas chiffrer** : le base64 se décode sans clé.
- **Un mot de passe faible est retrouvé par dictionnaire** : même une empreinte MD5 ne protège pas un prénom.
- **Journaux révélateurs** : `journal.log` donne l'heure du changement et des tentatives.
- **Parade** : mot de passe long et aléatoire, hachage lent et salé (bcrypt, argon2), jamais de pense-bête en clair.
