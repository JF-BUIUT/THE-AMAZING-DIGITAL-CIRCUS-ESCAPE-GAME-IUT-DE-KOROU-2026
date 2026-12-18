// generer-voix-portail.mjs : donne à Caine une vraie voix dans le portail (voix Google Chirp 3 HD).
// Il lit index.html, repère les phrases que Caine peut dire, génère un fichier audio (MP3) pour chacune
// dans voix\ et écrit voix\manifest.json. Le portail joue ces fichiers ; une phrase sans fichier
// (texte écrit par le MJ avec « dire: », indices composés dynamiquement) retombe sur la voix du navigateur.
//
// Usage (dans le dossier portail-web) :
//   node generer-voix-portail.mjs --liste                       # affiche les phrases repérées, sans appeler l'API
//   node --env-file=.env generer-voix-portail.mjs               # génère les fichiers manquants (reprise possible)
//   node --env-file=.env generer-voix-portail.mjs --force       # régénère tout
//   node --env-file=.env generer-voix-portail.mjs --voix=Fenrir # autre voix que Puck
// .env : GOOGLE_TTS_KEY=...  (clé avec l'API « Cloud Text-to-Speech » activée ; jamais affichée). Node 20.6+.
// IMPORTANT : place le fichier .env à la RACINE du projet (dossier "ESCAPE GAME"), pas dans portail-web, et lance
//   node --env-file=../.env generer-voix-portail.mjs     (le portail est servi tel quel par le Pi : un .env dedans serait lisible)
import { readFile, writeFile, mkdir, access, readdir } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const ICI = path.dirname(fileURLToPath(import.meta.url));
const DOSSIER = path.join(ICI, 'voix');
const args = process.argv.slice(2);
const option = (n, d) => (args.find((a) => a.startsWith(`--${n}=`)) || '').split('=')[1] || d;
const LISTE = args.includes('--liste'), FORCE = args.includes('--force');
const VOIX = option('voix', 'Puck'), VITESSE = Number(option('vitesse', '1.08'));

// ---- empreintes : ces deux fonctions doivent rester IDENTIQUES à celles de index.html ----
const cleanSpeech = (t) => t.replace(/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}\u{2B00}-\u{2BFF}\u{FE0F}★☆✦➜▶◀■□]/gu, ' ').replace(/\.{2,}|…/g, ', ');
const speechKey = (t) => cleanSpeech(t).replace(/\s+/g, ' ').trim();
const hash53 = (s, seed = 0) => {
  let h1 = 0xdeadbeef ^ seed, h2 = 0x41c6ce57 ^ seed;
  for (let i = 0; i < s.length; i++) { const c = s.charCodeAt(i); h1 = Math.imul(h1 ^ c, 2654435761); h2 = Math.imul(h2 ^ c, 1597334677); }
  h1 = Math.imul(h1 ^ (h1 >>> 16), 2246822507) ^ Math.imul(h2 ^ (h2 >>> 13), 3266489909);
  h2 = Math.imul(h2 ^ (h2 >>> 16), 2246822507) ^ Math.imul(h1 ^ (h1 >>> 13), 3266489909);
  return (4294967296 * (2097151 & h2) + (h1 >>> 0)).toString(36);
};

// ---- extraction des chaînes de caractères du script de index.html ----
export function extraire(source) {
  const debut = source.lastIndexOf('<script>'), fin = source.lastIndexOf('</script>');
  const js = source.slice(debut + 8, fin > debut ? fin : undefined);
  const trouvees = [];
  const ECHAP = { n: '\n', t: ' ', '\\': '\\', "'": "'", '"': '"', '`': '`' };
  const lireChaine = (i, q) => {                                   // i pointe sur le guillemet ouvrant ; renvoie [valeur, indice après]
    let v = '', j = i + 1;
    while (j < js.length && js[j] !== q) { if (js[j] === '\\') { v += ECHAP[js[j + 1]] ?? js[j + 1]; j += 2; } else v += js[j++]; }
    return [v, j + 1];
  };
  const sauterCode = (i, fermant) => {                             // saute du code jusqu'à l'accolade fermante correspondante (dans ${ ... })
    let prof = 0;
    while (i < js.length) {
      const c = js[i];
      if (c === '"' || c === "'") i = lireChaine(i, c)[1];
      else if (c === '`') i = lireModele(i)[1];
      else if (c === '{') { prof++; i++; }
      else if (c === '}') { if (prof === 0) return i + 1; prof--; i++; }
      else i++;
    }
    return i;
  };
  const lireModele = (i) => {                                      // gabarit `...` : renvoie [texte, fin, aInterpolation]
    let v = '', j = i + 1, interp = false;
    while (j < js.length && js[j] !== '`') {
      if (js[j] === '\\') { v += ECHAP[js[j + 1]] ?? js[j + 1]; j += 2; }
      else if (js[j] === '$' && js[j + 1] === '{') { interp = true; j = sauterCode(j + 2); }
      else v += js[j++];
    }
    return [interp ? '' : v, j + 1, interp];
  };
  const avantRegex = '(,=:[!&|?{};+-*%<>~^'.split('');
  let i = 0, dernier = '(', muet = false;                           // muet : entre /* voix:non */ et /* voix:oui */ (textes affichés, jamais lus)
  while (i < js.length) {
    const c = js[i];
    if (c === '/' && js[i + 1] === '/') { while (i < js.length && js[i] !== '\n') i++; continue; }
    if (c === '/' && js[i + 1] === '*') {
      const e = js.indexOf('*/', i + 2), com = js.slice(i, e < 0 ? js.length : e);
      if (com.includes('voix:non')) muet = true; else if (com.includes('voix:oui')) muet = false;
      i = e < 0 ? js.length : e + 2; continue;
    }
    if (c === '"' || c === "'") { const [v, e] = lireChaine(i, c); if (!muet) trouvees.push(v); i = e; dernier = 'a'; continue; }
    if (c === '`') { const [v, e, interp] = lireModele(i); if (!interp && !muet) trouvees.push(v); i = e; dernier = 'a'; continue; }
    if (c === '/' && avantRegex.includes(dernier)) {                // littéral d'expression régulière : on le saute en entier
      let j = i + 1, classe = false;
      while (j < js.length && (js[j] !== '/' || classe)) { if (js[j] === '\\') j++; else if (js[j] === '[') classe = true; else if (js[j] === ']') classe = false; j++; }
      i = j + 1; while (/[a-z]/.test(js[i] || '')) i++; dernier = 'a'; continue;
    }
    if (!/\s/.test(c)) dernier = c;
    i++;
  }
  return trouvees;
}

// ---- tri : ne garder que ce qui ressemble à une phrase prononçable ----
export function phrases(source) {
  const vues = new Map();
  for (const brut of extraire(source)) {
    const texte = brut.replace(/\s+/g, ' ').trim();
    const propre = speechKey(texte);
    if (propre.length < 15 || propre.length > 700) continue;
    if ((propre.match(/ /g) || []).length < 2) continue;           // au moins 3 mots
    if (!/[a-zàâçéèêëîïôûùüœ]/i.test(propre)) continue;
    if (propre.split(' ').every((m) => /^([A-G][#b]?\d?7?|[-.|])$/.test(m))) continue;   // partitions et accords de la musique
    if (/[{}<>;=\\]|=>|::|\$\{|\.(js|css|png)\b|https?:|[a-z]\(\)|\bpx\b/.test(propre)) continue;   // code, CSS, HTML
    if (/^[a-z]/.test(propre) && !/[.!?…]$/.test(propre)) continue; // fragment qui ne commence pas par une majuscule
    vues.set(hash53(propre), texte.replace(/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}\u{2B00}-\u{2BFF}\u{FE0F}]/gu, '').replace(/\s+/g, ' ').trim());
  }
  return vues;                                                      // empreinte -> texte à dire (avec ses « ... » pour les hésitations)
}

// ---- programme principal ----
if (process.argv[1] === fileURLToPath(import.meta.url)) {
  // La source commentée contient les repères /* voix:non */ ... /* voix:oui */ : index.html (sans commentaires) ne les a plus.
  const source = await readFile(path.join(ICI, await access(path.join(ICI, 'index.src.html')).then(() => 'index.src.html', () => 'index.html')), 'utf8');
  const liste = phrases(source);
  const caracteres = [...liste.values()].reduce((n, t) => n + t.length, 0);
  console.log(`${liste.size} phrases repérées (${caracteres} caractères).`);
  if (LISTE) { for (const [k, t] of liste) console.log(`${k}  ${t}`); process.exit(0); }

  const cle = process.env.GOOGLE_TTS_KEY;
  if (!cle) { console.error('GOOGLE_TTS_KEY est introuvable. Lance avec :  node --env-file=.env generer-voix-portail.mjs'); process.exit(2); }
  const masquer = (s) => String(s).split(cle).join('[CLÉ]');
  const attendre = (ms) => new Promise((r) => setTimeout(r, ms));
  const existe = (p) => access(p).then(() => true, () => false);

  async function synthese(texte) {
    const corps = { input: { text: texte }, voice: { languageCode: 'fr-FR', name: `fr-FR-Chirp3-HD-${VOIX}` }, audioConfig: { audioEncoding: 'MP3', speakingRate: VITESSE } };
    for (let essai = 1; essai <= 6; essai++) {
      let rep;
      try { rep = await fetch('https://texttospeech.googleapis.com/v1/text:synthesize', { method: 'POST', headers: { 'Content-Type': 'application/json', 'x-goog-api-key': cle }, body: JSON.stringify(corps) }); }
      catch (e) { throw new Error(`réseau : ${masquer(e.message)}`); }
      if ([429, 500, 502, 503].includes(rep.status) && essai < 6) { await attendre(1500 * essai); continue; }
      const brut = await rep.text();
      if (!rep.ok) throw new Error(`HTTP ${rep.status} : ${masquer(brut).slice(0, 400)}`);
      const { audioContent } = JSON.parse(brut);
      if (!audioContent) throw new Error('réponse sans audio');
      return Buffer.from(audioContent, 'base64');
    }
    throw new Error('trop d\'erreurs temporaires');
  }

  await mkdir(DOSSIER, { recursive: true });
  const manifeste = {};
  let faites = 0, i = 0;
  for (const [cleHash, texte] of liste) {
    i++;
    const fichier = `${cleHash}.mp3`, chemin = path.join(DOSSIER, fichier);
    if (!FORCE && (await existe(chemin))) { manifeste[cleHash] = fichier; continue; }
    try { await writeFile(chemin, await synthese(texte)); manifeste[cleHash] = fichier; faites++; }
    catch (e) {
      await writeFile(path.join(DOSSIER, 'manifest.json'), JSON.stringify(manifeste, null, 1));   // on garde ce qui est déjà fait
      console.error(`\nÉchec à la phrase ${i}/${liste.size} : ${e.message}\nRelancer la commande reprend là où elle s'est arrêtée.`);
      process.exit(1);
    }
    process.stdout.write(`\r${i}/${liste.size} phrases...`);
    await attendre(350);
  }
  await writeFile(path.join(DOSSIER, 'manifest.json'), JSON.stringify(manifeste, null, 1));
  console.log(`\nTerminé : ${faites} nouveau(x) fichier(s), ${Object.keys(manifeste).length} au total dans ${DOSSIER}.`);
  console.log('Envoi sur le Pi : .\\deployer-rpi.ps1 (à la racine du projet).');
}
