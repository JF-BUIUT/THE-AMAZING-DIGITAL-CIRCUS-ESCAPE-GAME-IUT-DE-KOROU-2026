# Énigme 4 : le panneau d'administration et le plantage 404

**Auteur : Jonael** · **Support : portail web + MQTT** · **Solution : `RIEZ DANSEZ`**

## Ce que vivent les joueurs
Quand les deux mots (RIEZ, DANSEZ) sont trouvés, un bouton s'allume : le panneau d'administration de Caine. Son mot de passe est « ma devise : les deux mots, dans l'ordre des zones ». Une fois saisi, Caine panique et le site « plante » : fausse page d'erreur de serveur Apache, puis écran **404** : « Composez le 404 sur le téléphone ».

## Comment c'est construit
- Le mot de passe est calculé à partir des deux mots de la configuration (`WORDS`) : changer `?mots=` change aussi le mot de passe.
- Un mot de passe faux publie `admin_refuse` ; le bon publie `admin_ouvert`, puis `numero_revele` au plantage.
- Au plantage, le portail passe à l'état `404` (message MQTT retenu `cirque/portail/etat`) et **ouvre la ligne téléphonique 404** : `cirque/telephone/ligne/404 = ouverte`. Asterisk lit cet état avant de répondre (voir `[etat-ligne]` dans `extensions.conf`). Tant que le portail n'a pas planté, le 404 répond « ligne fermée ».
- Le panneau du maître du jeu (F9) peut déclencher cette étape (« ⏭ Suivant »).

## Ce qui est testé
Chaîne complète en local avec appels simulés ; sur le Pi, un appel simulé sur le 404 ouvre bien la carte.
