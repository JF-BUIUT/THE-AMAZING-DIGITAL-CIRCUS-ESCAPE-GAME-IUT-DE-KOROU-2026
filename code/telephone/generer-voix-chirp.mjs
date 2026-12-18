// generer-voix-chirp.mjs : génère tous les messages vocaux du téléphone avec les voix Google Chirp 3 HD.
// Usage (dans le dossier telephone) :  node --env-file=../.env generer-voix-chirp.mjs
// .env (à la racine du projet) doit contenir :  GOOGLE_TTS_KEY=...   (clé avec l'API « Cloud Text-to-Speech » activée ; jamais affichée)
// Node 20.6 ou plus récent. Aucune dépendance.
// Sortie : sons_chirp\*.wav (8 kHz, mono, 16 bits, volume normalisé : format Asterisk).
// Si tous réussissent, sons\ est remplacé par ces fichiers (les tout premiers sons sont gardés dans sons_windows\).
// Les textes sont ceux de messages.md. Une voix par personnage ; ce modèle ne reçoit pas de consigne de ton
// (chuchoter, trembler) : le caractère vient de la voix choisie, du rythme (speakingRate) et du texte.
// Un message peut contenir des tonalités de touches de téléphone (DTMF) : { dtmf: '9173' } dans la liste des parties,
// ou du code morse : { morse: '87 -52.' } (chiffres, point, tiret et virgule ; un espace sépare deux mots).
import { mkdir, writeFile, copyFile, cp, access, readdir, rm } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const cle = process.env.GOOGLE_TTS_KEY;
if (!cle) { console.error('GOOGLE_TTS_KEY est introuvable. Lance avec :  node --env-file=.env generer-voix-chirp.mjs'); process.exit(2); }

const ICI = path.dirname(fileURLToPath(import.meta.url));
const SORTIE = path.join(ICI, 'sons_chirp');
const URL_API = 'https://texttospeech.googleapis.com/v1/text:synthesize';

// Code tapé par Caine et intercepté par Kinger (606) : identique à CODE_606 (extensions.conf) et CONFIG.codes[606] (portail)
const CODE_KINGER = '9173';
// Position GPS 5.160787 / -52.653880 (latitude, longitude) : c'est la salle où le MJ cache le code à 4 chiffres de la porte EXIT.
// Elle est envoyée en morse, EN TROIS MORCEAUX donnés au fil des épreuves : Kinger (606) = morceau 1, Zooble (707) = morceau 2,
// Pomni (808) = morceau 3. Mis bout à bout : 5.160787-52.653880. L'espace dans le morceau 2 est une longue pause entre les deux nombres.
const MORCEAUX = ['5.1607', '87 -52.', '653880'];
if (MORCEAUX.join('').replace(/ /g, '') !== '5.160787-52.653880') throw new Error('Les morceaux ne redonnent pas la position GPS');
// Durée d'un point en morse (secondes) : un tiret = 3 points, pause entre deux signes = 1 point, entre deux chiffres = 3, entre deux nombres = 7.
// À 0,12 s c'était trop rapide pour être noté à l'oreille : 0,25 s = environ 5 mots par minute, le rythme d'un débutant.
const UNITE_MORSE = 0.25;

// nom du fichier : { voix, vitesse, parties }   (parties : textes et tonalités ; "|" = petite pause dans un texte)
// Les noms de fichiers sont ceux utilisés par asterisk/extensions.conf.
const CAINE = { voix: 'Puck', vitesse: 1.1 };
const MESSAGES = {
  // --- 404 : Gangle ouvre la carte ---
  gangle_404: { voix: 'Leda', vitesse: 1.08, parties: ["Allô ? | Allô ?! | Est-ce que quelqu'un m'entend ? | C'est Gangle. | Vous avez fait planter le site de Caine ! | Il est furieux... | Écoutez-moi bien. | La sortie existe peut-être... | mais Caine a éparpillé les clés partout dans le cirque. | Quand je vais raccrocher, la carte du cirque va s'ouvrir sur l'écran. | Choisissez un lieu : | son occupant vous appellera, | décrochez quand ça sonne ! | Et quand vous aurez un code, | on vous rappellera pour le taper. | Vite ! | Il écoute tout... | Je crois qu'il arrive... | Non non non..."] },
  menu_404: { ...CAINE, parties: ["Pour réécouter ce message d'amour, | tapez UN ! | Sinon, raccrochez, | hi hi !"] },
  // --- messages communs (Caine) ---
  ligne_fermee: { ...CAINE, parties: ["Bip bip bip ! | Ce numéro n'est pas encore ouvert ! | Chaque chose en son temps, mes petits bouffons. | Regardez la carte ! | Hi hi !"] },
  lieu_fini: { ...CAINE, parties: ["Vous avez déjà réussi ici ! | Arrêtez de déranger mes employés, | et regardez la carte !"] },
  code_attente: { ...CAINE, parties: ["Tapez le code à quatre chiffres sur le clavier... | ou raccrochez, et rappelez quand vous l'aurez !"] },
  code_faux: { ...CAINE, parties: ["Faux ! | Archi-faux ! | Hi hi hi ! | Retapez le code !"] },
  inconnu: { ...CAINE, parties: ["Ce numéro n'existe pas ! | Exactement comme la sortie ! | Hi hi hi ! | Essayez encore !"] },
  caine_appel: { ...CAINE, parties: ["Allôôô ? | C'est CAINE ! | Je vois que vous jouez les petits hackers dans MON cirque ! | Bravo, bravo ! | Mais la porte EXIT est verrouillée par un code... | et ce code, je l'ai caché là où vous ne le trouverez jamais ! | Ha ha ha ! | ... | Hé, Pomni ! | Qu'est-ce que tu fais avec ce téléphone ?"] },
  caine_deal: { ...CAINE, parties: ["Allôôô ? | C'est CAINE ! | Je vois que vous patinez... | Moi, je suis beau joueur ! | Je vous propose un marché : | un indice, tout de suite, | contre deux minutes de votre précieux temps. | Tapez UN si vous acceptez ! | Tapez DEUX si vous êtes trop fiers. | Vous avez huit secondes. Hi hi !"] },
  caine_deal_oui: { ...CAINE, parties: ["Marché conclu ! | Deux minutes en moins... | pour un petit indice. | Regardez l'écran ! | Hi hi hi !"] },
  caine_deal_non: { ...CAINE, parties: ["Trop fiers ? | Tant pis ! | Mon offre est valable... jamais. | Bonne chance, bouffons !"] },
  caine_urgence: { ...CAINE, parties: ["Vous avez demandé les urgences ? | Ici, la seule urgence, c'est de s'AMUSER ! | Question surprise : combien de dents ai-je ? | ... | Personne ne sait ! | Moi non plus ! | Au revoir !"] },
  // --- lieu 2 : Kinger (606), avec les tonalités interceptées ---
  kinger_mission: { voix: 'Enceladus', vitesse: 1.08, parties: [
    "Chut ! | Pas si fort ! | C'est Kinger. | Je suis dans mon fort, | et j'ai mis la ligne de Caine sur écoute. | Oui ! | Moi ! | Écoutez bien ce que j'ai intercepté...",
    { dtmf: CODE_KINGER }, "Je répète.", { dtmf: CODE_KINGER },
    "Vous avez entendu ? | Ce sont des touches de téléphone ! | Chaque touche fait un son différent. | Retrouvez les quatre touches, | et tapez-les sur votre clavier, maintenant, ou en me rappelant au six cent six. | L'écran peut vous aider... | s'il n'est pas espionné."] },
  kinger_code: { voix: 'Enceladus', vitesse: 1.08, parties: ["Chut... | C'est Kinger. | Vous avez déchiffré les touches ? | Tapez les quatre chiffres. | Pour réentendre l'interception, tapez étoile."] },
  kinger_bravo: { voix: 'Enceladus', vitesse: 1.08, parties: ["C'est ça ! | Vous avez déchiffré la ligne de Caine ! | Je savais qu'il préparait quelque chose... | Je savais que je n'étais pas paranoïaque !"] },
  // Morceau n°1 du message codé : joué juste après le bravo, et à chaque rappel du 606 une fois le lieu terminé
  kinger_morceau: { voix: 'Enceladus', vitesse: 1.08, parties: [
    "Attendez, ne raccrochez pas ! | J'ai aussi capté un bout de message codé. | Je ne sais pas ce que ça veut dire, mais ça a l'air important. | Morceau numéro un. | Notez-le !",
    { morse: MORCEAUX[0] }, "Je répète.", { morse: MORCEAUX[0] },
    "Gardez-le, il vous servira plus tard. | Pour le réécouter, rappelez-moi au six cent six. | Ne faites confiance à personne. | Surtout pas à moi."] },
  // --- lieu 3 : Zooble (707) ---
  zooble_mission: { voix: 'Kore', vitesse: 0.98, parties: ["Ouais, c'est Zooble. | Je suis dans la salle des machines. | Caine a laissé sa console ouverte. | Niveau sécurité, c'est n'importe quoi. | Dans la console, il y a un coffre, | et dans le coffre, un code. | Sur l'écran, tapez : aide, | pour voir les commandes. | Quand vous aurez le code, rappelez-moi au sept cent sept, et tapez-le. | Et ne touchez pas à mes pièces."] },
  zooble_bravo: { voix: 'Kore', vitesse: 0.98, parties: ["Pas mal. | Vous avez hacké Caine. | Il va faire une crise. | Moi, j'adore."] },
  // Morceau n°2 du message codé (même principe que celui de Kinger)
  zooble_morceau: { voix: 'Kore', vitesse: 0.98, parties: [
    "J'allais oublier. | Dans la console de Caine, | il y avait un fichier audio bizarre. | Un message codé, apparemment. | Morceau numéro deux. | Notez-le.",
    { morse: MORCEAUX[1] }, "Je répète.", { morse: MORCEAUX[1] },
    "Gardez ça sous le coude. | Pour le réentendre, rappelez-moi au sept cent sept."] },
  zooble_code: { voix: 'Kore', vitesse: 0.98, parties: ["Ouais, Zooble. | T'as le code du coffre ? | Tape-le. | Étoile si tu veux réécouter. | Je répète pas trois fois."] },
  // --- lieu 4 : Pomni (808) ---
  pomni_mission: { voix: 'Achernar', vitesse: 0.98, parties: [
    "C'est Pomni ! | J'ai piraté la ligne de la porte EXIT ! | Caine a caché le code à quatre chiffres quelque part... | mais je ne peux pas vous dire où, il écoute ! | Vous avez déjà reçu deux morceaux de message codé. | Voici le dernier : le morceau numéro trois. | Notez bien !",
    { morse: MORCEAUX[2] }, "Je répète.", { morse: MORCEAUX[2] },
    "Mettez les trois morceaux bout à bout, dans l'ordre. | Si vous comprenez le message, | il vous mènera au code à quatre chiffres. | Quand vous l'avez, cliquez sur le bouton de l'écran : | je vous appellerai pour le taper. | Vite, avant qu'il ne revienne !"] },
  pomni_code: { voix: 'Achernar', vitesse: 0.98, parties: ["C'est Pomni ! | Vous avez trouvé le code à quatre chiffres ? | Tapez-le ! | Pour réécouter le dernier morceau du message codé, tapez étoile."] },
  pomni_bravo: { voix: 'Achernar', vitesse: 0.98, parties: ["Ça marche ! | La porte EXIT s'ouvre ! | Regardez l'écran : il faut l'attraper ! | On va enfin sortir... | Hein ? | On va sortir, hein ?"] },
  // --- easter eggs ---
  ragatha: { voix: 'Sulafat', vitesse: 1.0, parties: ["Coucou, c'est Ragatha ! | Je ne suis pas là pour le moment, je prends soin de tout le monde ! | N'oubliez pas : | respirez, | souriez, | et ne paniquez surtout pas ! | Un petit conseil : | si un message n'a aucun sens, | c'est peut-être qu'il est codé ! | À bientôt !"] },
  jax: { voix: 'Algenib', vitesse: 0.92, parties: ["Ouais ? | Non, c'est pas moi. | Vous appelez vraiment les gens ? | Sérieusement ? | Vous avez rien de mieux à faire que de chercher une sortie qui n'existe pas ? | Bon. | Bonne chance. | Vous en aurez besoin."] },
  bubble: { voix: 'Laomedeia', vitesse: 1.2, parties: ["Salut ! | C'est Bubble ! | Je m'ennuyais, | alors j'ai mangé le téléphone ! | Bon appétit, moi ! | Hi hi ! | Bloup !"] },
};

const masquer = (s) => String(s).split(cle).join('[CLÉ]');
const attendre = (ms) => new Promise((r) => setTimeout(r, ms));

async function synthese(voix, vitesse, texte) {
  const corps = {
    input: { text: texte.replace(/\s*\|\s*/g, '... ') },
    voice: { languageCode: 'fr-FR', name: `fr-FR-Chirp3-HD-${voix}` },
    audioConfig: { audioEncoding: 'LINEAR16', sampleRateHertz: 24000, speakingRate: vitesse },
  };
  for (let essai = 1; essai <= 6; essai++) {
    let rep;
    try {
      rep = await fetch(URL_API, { method: 'POST', headers: { 'Content-Type': 'application/json', 'x-goog-api-key': cle }, body: JSON.stringify(corps) });
    } catch (e) { throw new Error(`réseau : ${masquer(e.message)}`); }
    if ([429, 500, 502, 503].includes(rep.status) && essai < 6) { await attendre(1500 * essai); continue; }   // erreur passagère : on réessaie
    const brut = await rep.text();
    if (!rep.ok) throw new Error(`HTTP ${rep.status} : ${masquer(brut).slice(0, 400)}`);
    const { audioContent } = JSON.parse(brut);
    if (!audioContent) throw new Error('réponse sans audio');
    return Buffer.from(audioContent, 'base64');
  }
  throw new Error('trop d\'erreurs temporaires');
}

// --- conversion WAV (n'importe quelle fréquence) -> 8 kHz mono 16 bits, volume normalisé à 90 % ---
function lireWav(buf) {
  let pos = 12, rate = 24000, data = null;
  while (pos + 8 <= buf.length) {
    const id = buf.toString('ascii', pos, pos + 4), len = buf.readUInt32LE(pos + 4);
    if (id === 'fmt ') rate = buf.readUInt32LE(pos + 12);
    if (id === 'data') { data = buf.subarray(pos + 8, Math.min(buf.length, pos + 8 + len)); break; }
    pos += 8 + len + (len & 1);
  }
  if (!data) throw new Error('fichier WAV invalide');
  const s = new Int16Array(data.length >> 1);
  for (let i = 0; i < s.length; i++) s[i] = data.readInt16LE(i * 2);
  return { rate, s };
}
function versTelephone({ rate, s }) {                              // -> 8 kHz, valeurs entre -0.9 et 0.9
  const n = Math.floor((s.length * 8000) / rate), out = new Float64Array(n), r = rate / 8000;
  for (let i = 0; i < n; i++) {                                     // moyenne des échantillons de chaque tranche : filtre simple
    const a = Math.floor(i * r), b = Math.min(s.length, Math.max(a + 1, Math.ceil((i + 1) * r)));
    let somme = 0; for (let j = a; j < b; j++) somme += s[j];
    out[i] = somme / (b - a);
  }
  let pic = 1; for (const v of out) pic = Math.max(pic, Math.abs(v));
  for (let i = 0; i < n; i++) out[i] *= 0.9 / pic;
  return out;
}
// Tonalités DTMF « interceptées » à 8 kHz : souffle de ligne, puis chaque touche (0,34 s) séparée de 0,42 s
const FREQ = { 1: [697, 1209], 2: [697, 1336], 3: [697, 1477], 4: [770, 1209], 5: [770, 1336], 6: [770, 1477], 7: [852, 1209], 8: [852, 1336], 9: [852, 1477], '*': [941, 1209], 0: [941, 1336], '#': [941, 1477] };
function tonalites(code) {
  const T = 0.34 * 8000, G = 0.42 * 8000, out = new Float64Array(Math.round(0.5 * 8000 + code.length * (T + G)));
  for (let i = 0; i < out.length; i++) out[i] = (Math.random() * 2 - 1) * 0.02;
  [...code].forEach((d, k) => {
    const [a, b] = FREQ[d], i0 = Math.round(0.5 * 8000 + k * (T + G));
    for (let j = 0; j < T; j++) { const t = j / 8000, env = Math.min(1, j / 60, (T - j) / 60); out[i0 + j] += 0.4 * env * (Math.sin(2 * Math.PI * a * t) + Math.sin(2 * Math.PI * b * t)); }
  });
  return out;
}
// Morse (point de UNITE_MORSE secondes, bip à 650 Hz, souffle de ligne) : un espace dans le texte = séparation entre deux mots
const MORSE = { 0: '-----', 1: '.----', 2: '..---', 3: '...--', 4: '....-', 5: '.....', 6: '-....', 7: '--...', 8: '---..', 9: '----.', '.': '.-.-.-', '-': '-....-', ',': '--..--' };
function morse(texte, unite = UNITE_MORSE, hz = 650) {
  const U = Math.round(unite * 8000), seg = []; let t = 0;
  for (const c of texte) {
    if (c === ' ') { t += 4 * U; continue; }
    for (const s of MORSE[c]) { const n = s === '.' ? U : 3 * U; seg.push([t, n]); t += n + U; }
    t += 2 * U;
  }
  const debut = 4000, out = new Float64Array(debut + t + 4000);
  for (let i = 0; i < out.length; i++) out[i] = (Math.random() * 2 - 1) * 0.015;
  for (const [a, n] of seg) { const r = Math.min(48, n >> 1); for (let j = 0; j < n; j++) out[debut + a + j] += 0.45 * Math.min(1, j / r, (n - j) / r) * Math.sin(2 * Math.PI * hz * j / 8000); }
  return out;
}
const silence = (s) => new Float64Array(Math.round(s * 8000));
function enEntiers(parts) {
  const n = parts.reduce((t, p) => t + p.length, 0), fin = new Int16Array(n); let k = 0;
  for (const p of parts) for (const v of p) fin[k++] = Math.round(Math.max(-1, Math.min(1, v)) * 32767);
  return fin;
}
function ecrireWav8k(s) {
  const tete = Buffer.alloc(44), octets = s.length * 2;
  tete.write('RIFF', 0); tete.writeUInt32LE(36 + octets, 4); tete.write('WAVEfmt ', 8); tete.writeUInt32LE(16, 16);
  tete.writeUInt16LE(1, 20); tete.writeUInt16LE(1, 22); tete.writeUInt32LE(8000, 24); tete.writeUInt32LE(16000, 28);
  tete.writeUInt16LE(2, 32); tete.writeUInt16LE(16, 34); tete.write('data', 36); tete.writeUInt32LE(octets, 40);
  const corps = Buffer.alloc(octets); for (let i = 0; i < s.length; i++) corps.writeInt16LE(s[i], i * 2);
  return Buffer.concat([tete, corps]);
}

// --nouveaux : ne génère que les messages qui n'existent pas encore dans sons\ (les autres sont gardés tels quels)
const NOUVEAUX = process.argv.includes('--nouveaux');
const SONS = path.join(ICI, 'sons'), SAUVE = path.join(ICI, 'sons_windows');
const existe = async (p) => access(p).then(() => true, () => false);
await rm(SORTIE, { recursive: true, force: true });
await mkdir(SORTIE, { recursive: true });
for (const [nom, m] of Object.entries(MESSAGES)) {
  if (NOUVEAUX && (await existe(path.join(SONS, `${nom}.wav`)))) continue;
  process.stdout.write(`${nom.padEnd(16)} voix ${m.voix.padEnd(10)} `);
  try {
    const morceaux = [];
    for (const p of m.parties) {
      if (typeof p === 'string') { morceaux.push(versTelephone(lireWav(await synthese(m.voix, m.vitesse, p)))); await attendre(500); }
      else if (p.morse) morceaux.push(silence(0.3), morse(p.morse), silence(0.5));
      else morceaux.push(silence(0.3), tonalites(p.dtmf), silence(0.5));
    }
    const wav = ecrireWav8k(enEntiers(morceaux));
    await writeFile(path.join(SORTIE, `${nom}.wav`), wav);
    console.log(`${((wav.length - 44) / 16000).toFixed(1)} s`);
  } catch (e) { console.log('ÉCHEC'); console.error(`  ${e.message}`); process.exit(1); }
  await attendre(500);
}

// Tout a réussi : sons\ devient exactement la nouvelle liste (les tout premiers sons restent dans sons_windows\) ; avec --nouveaux, on ajoute seulement
if ((await existe(SONS)) && !(await existe(SAUVE))) await cp(SONS, SAUVE, { recursive: true });
if (!NOUVEAUX) await rm(SONS, { recursive: true, force: true });
await mkdir(SONS, { recursive: true });
for (const f of await readdir(SORTIE)) if (f.endsWith('.wav')) await copyFile(path.join(SORTIE, f), path.join(SONS, f));
console.log(`\nTerminé : ${Object.keys(MESSAGES).length} messages dans ${SONS}.`);
console.log('Envoi sur le Pi : .\\deployer-rpi.ps1 (à la racine du projet).');
