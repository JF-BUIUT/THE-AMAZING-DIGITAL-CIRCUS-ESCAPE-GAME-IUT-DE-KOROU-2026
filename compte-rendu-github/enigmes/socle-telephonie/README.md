# Le socle : téléphonie, appels et pont MQTT

**Auteur : Jonael** · **Supports : téléphone IP, Asterisk (PJSIP), Mosquitto, systemd**

Le téléphone est le fil conducteur du jeu : **c'est le cirque qui appelle les joueurs**. Cette partie n'est pas une énigme mais elle porte toutes les énigmes téléphoniques (5, 7 et la fin).

## Architecture
```mermaid
flowchart LR
  P[Portail web] -- "MQTT telephone/sonner 606" --> B[cirque-pont]
  B -- "asterisk -rx originate" --> A[Asterisk]
  A -- "SIP INVITE" --> T[Téléphone IP poste 100]
  T -- "DTMF RFC 4733" --> A
  A -- "mosquitto_pub appel / code / fin" --> M[(Mosquitto)]
  M --> P
  P -- "retenu telephone/ligne/n" --> M
  A -- "mosquitto_sub (lit l'état de la ligne)" --> M
```

Deux sens :
- **Portail → téléphone** : le portail publie `cirque/telephone/sonner <valeur>` ; le pont ([`pont-cirque.sh`](../../code/telephone/pont-cirque.sh)) traduit la valeur en une commande `channel originate PJSIP/100 extension <ext>@missions`.
- **Téléphone → portail** : Asterisk publie un message à chaque appel (`telephone/appel`), à chaque code tapé (`telephone/code 606:ok`) et à chaque raccrochage (`telephone/fin`).

## Les valeurs de `telephone/sonner`
| Valeur | Effet |
|---|---|
| `606`, `707`, `808` | Le personnage donne sa **mission** puis raccroche |
| `code707`, `code808` | Le personnage demande tout de suite le **code** à taper |
| `deal` | Offre de Caine (à 20 min de la fin) : un indice contre 2 min, 1 pour accepter |
| `caine` | Ancien appel de Caine seul (MJ) |

## Le plan de numérotation
[`code/telephone/asterisk/extensions.conf`](../../code/telephone/asterisk/extensions.conf) est commenté ligne à ligne. Les contextes :

| Contexte | Rôle |
|---|---|
| `[cirque]` | Appels **entrants** du téléphone (404, 606, 707, 808, easter eggs, numéro inconnu) |
| `[etat-ligne]` | Lit l'état d'une ligne publié par le portail (`fermee`, `mission`, `ouverte`, `finie`) avec `mosquitto_sub` |
| `[lieu]` | Logique d'un lieu : mission, saisie du code (`Read`, 3 essais), bravo, morceau de morse |
| `[missions]` | Appels **sortants** déclenchés par le portail |
| `[appel-caine]` | Ancien appel de Caine seul |

Extrait de la lecture du code (3 essais, étoile pour réécouter) :

```asterisk
same => n,Read(CODE,cirque/${ARG2}_code,4,,1,10)
same => n(verif),GotoIf($["${CODE:0:1}" = "*"]?mission)
same => n,GotoIf($["${CODE}" = ""]?rien)
same => n,GotoIf($["${CODE}" = "${CODE_${ARG1}}"]?bon)
same => n,System(mosquitto_pub -h ${MQTT_HOST} -t ${MQTT_PREFIX}/telephone/code -m ${ARG1}:ko &)
```

L'extension `h` (raccrochage) doit exister **dans chaque contexte** qu'un appel traverse, sinon le portail ne saurait jamais que la ligne est libre.

## Les voix
Les voix sont générées avec Google **Chirp 3 HD** (une voix par personnage) par [`generer-voix-chirp.mjs`](../../code/telephone/generer-voix-chirp.mjs), converties en WAV 8 kHz mono 16 bits (format de la téléphonie G.711). La liste des textes est dans [`messages.md`](../../code/telephone/messages.md). **La clé d'API n'est pas dans le dépôt** : elle se met dans un fichier `.env` local (modèle : [`outils/.env.example`](../../outils/.env.example)).

## Réglages du téléphone IP
Voir [docs/06-installation-raspberry.md](../../docs/06-installation-raspberry.md), parties 4 et 5 (compte SIP 100, DTMF, codecs, réseau en câble direct).

## Points d'attention appris en test
- Un appel **sortant du téléphone** (il compose un numéro) fonctionne **sans enregistrement SIP** ; un appel **entrant** (le Pi le fait sonner) **exige** que le téléphone soit enregistré. D'où le réenregistrement toutes les 2 minutes.
- Un seul appareil peut être enregistré sur le compte 100 (`max_contacts=1`, `remove_existing=yes` : le dernier gagne). Éteindre tout autre softphone.
- Les appels sont envoyés **un par un** par le portail (file d'attente) ; après deux essais de 32 s sans réponse, le portail affiche « Personne ? » avec un bouton « Refaire sonner ».
- Le Pi n'a pas de pile d'horloge : à l'allumage il peut avoir une heure erronée ; allumer le Pi, patienter 2 minutes, puis le téléphone.
