// build-portail.mjs : fabrique index.html (celui que les joueurs reçoivent) à partir de index.src.html (la source commentée).
// Il retire TOUS les commentaires (HTML, CSS, JavaScript) pour qu'on ne lise rien d'utile en ouvrant la source de la page (Ctrl+U, F12 > Sources).
// Le seul commentaire voulu (le mot de Jax) est créé par le portail au moment de l'épreuve, tout en haut du document.
// Usage (dans le dossier portail-web) :  node build-portail.mjs      -> écrit index.html
// À relancer après chaque modification de index.src.html (c'est index.src.html qu'on modifie, jamais index.html).
import { readFile, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const ICI = path.dirname(fileURLToPath(import.meta.url));
const source = await readFile(path.join(ICI, 'index.src.html'), 'utf8');

// ---- JavaScript : on parcourt le code en sautant les chaînes, les gabarits et les expressions régulières ----
const AVANT_REGEX = new Set('(,=:[!&|?{};+-*%<>~^'.split(''));
const MOTS_REGEX = /(?:^|[^\w$.])(return|typeof|case|in|of|else|do|delete|void|throw|new)$/;

function retirerCommentairesJs(js) {
  let sortie = '';
  const copierChaine = (i, q) => {                       // copie une chaîne '...' ou "..." telle quelle ; renvoie l'indice après
    let j = i + 1;
    while (j < js.length && js[j] !== q) j += js[j] === '\\' ? 2 : 1;
    sortie += js.slice(i, j + 1);
    return j + 1;
  };
  const copierModele = (i) => {                          // gabarit `...${ code }...` : le code dans ${ } est traité comme du code
    sortie += '`';
    let j = i + 1;
    while (j < js.length && js[j] !== '`') {
      if (js[j] === '\\') { sortie += js.slice(j, j + 2); j += 2; }
      else if (js[j] === '$' && js[j + 1] === '{') { sortie += '${'; j = code(j + 2, true); sortie += '}'; }
      else sortie += js[j++];
    }
    sortie += '`';
    return j + 1;
  };
  const code = (i, dansAccolade) => {                    // traite du code jusqu'à la fin, ou jusqu'à l'accolade fermante de ${ }
    let prof = 0, dernier = '(';
    while (i < js.length) {
      const c = js[i];
      if (c === '/' && js[i + 1] === '/') {                // commentaire de ligne
        sortie = sortie.replace(/[ \t]+$/, '');
        while (i < js.length && js[i] !== '\n') i++;
        if (sortie === '' || sortie.endsWith('\n')) i++;   // la ligne ne contenait que le commentaire : on la supprime aussi
        continue;
      }
      if (c === '/' && js[i + 1] === '*') {                // commentaire de bloc
        sortie = sortie.replace(/[ \t]+$/, '');
        const fin = js.indexOf('*/', i + 2);
        i = fin < 0 ? js.length : fin + 2;
        if (sortie === '' || sortie.endsWith('\n')) { const m = /^[ \t]*\n/.exec(js.slice(i)); if (m) i += m[0].length; }
        continue;
      }
      if (c === '"' || c === "'") { i = copierChaine(i, c); dernier = 'a'; continue; }
      if (c === '`') { i = copierModele(i); dernier = 'a'; continue; }
      if (c === '/' && (AVANT_REGEX.has(dernier) || MOTS_REGEX.test(sortie.slice(-12)))) {   // expression régulière : copiée en entier
        let j = i + 1, classe = false;
        while (j < js.length && (js[j] !== '/' || classe)) { if (js[j] === '\\') j++; else if (js[j] === '[') classe = true; else if (js[j] === ']') classe = false; j++; }
        j++; while (/[a-z]/.test(js[j] || '')) j++;
        sortie += js.slice(i, j); i = j; dernier = 'a'; continue;
      }
      if (dansAccolade) { if (c === '{') prof++; else if (c === '}') { if (prof === 0) return i + 1; prof--; } }
      sortie += c;
      if (!/\s/.test(c)) dernier = c;
      i++;
    }
    return i;
  };
  code(0, false);
  return sortie;
}

// ---- CSS et HTML ----
const retirerCommentairesCss = (css) => css.replace(/^[ \t]*\/\*[\s\S]*?\*\/[ \t]*\r?\n/gm, '').replace(/[ \t]*\/\*[\s\S]*?\*\//g, '');
const retirerCommentairesHtml = (html) => html.replace(/^[ \t]*<!--[\s\S]*?-->[ \t]*\r?\n/gm, '').replace(/[ \t]*<!--[\s\S]*?-->/g, '');

// ---- assemblage : <style>, <script> et le reste du document ----
const style0 = source.indexOf('<style>'), style1 = source.indexOf('</style>');
const script0 = source.lastIndexOf('<script>'), script1 = source.lastIndexOf('</script>');
if (style0 < 0 || style1 < style0 || script0 < style1 || script1 < script0) throw new Error('structure inattendue : <style> puis <script> attendus');
const morceaux = [
  retirerCommentairesHtml(source.slice(0, style0)),
  '<style>', retirerCommentairesCss(source.slice(style0 + 7, style1)), '</style>',
  retirerCommentairesHtml(source.slice(style1 + 8, script0)),
  '<script>', retirerCommentairesJs(source.slice(script0 + 8, script1)), '</script>',
  retirerCommentairesHtml(source.slice(script1 + 9)),
];
const resultat = morceaux.join('');

// ---- vérifications : le script produit doit rester du JavaScript valide, et plus aucun commentaire HTML ne doit rester ----
const jsFinal = resultat.slice(resultat.lastIndexOf('<script>') + 8, resultat.lastIndexOf('</script>'));
try { new Function(jsFinal); } catch (e) { throw new Error('le script produit est invalide : ' + e.message); }
if (/<!--/.test(resultat)) throw new Error('un commentaire HTML est resté');

await writeFile(path.join(ICI, 'index.html'), resultat);
const ko = (n) => (n / 1024).toFixed(0) + ' Ko';
console.log(`index.html écrit : ${ko(Buffer.byteLength(resultat))} (source commentée : ${ko(Buffer.byteLength(source))}).`);
