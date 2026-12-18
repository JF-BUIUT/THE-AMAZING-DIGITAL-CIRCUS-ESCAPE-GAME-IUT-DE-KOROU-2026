// tts.mjs : synthèse vocale Google Cloud Text-to-Speech (voix Chirp 3 HD), sans dépendance.
// Usage : node --env-file=.env tts.mjs "Texte à dire" sortie.wav [frequence_hz]
// Le fichier .env doit contenir la ligne :  GOOGLE_TTS_KEY=...   (la clé n'est jamais affichée)
// Node 20.6 ou plus récent (option --env-file et fetch intégrés).
import { writeFile } from 'node:fs/promises';

const [texte, sortie, frequence] = process.argv.slice(2);
const cle = process.env.GOOGLE_TTS_KEY;

if (!texte || !sortie) {
  console.error('Usage : node --env-file=.env tts.mjs "Texte à dire" sortie.wav [frequence_hz]');
  process.exit(2);
}
if (!cle) {
  console.error('GOOGLE_TTS_KEY est introuvable. Ajoute  GOOGLE_TTS_KEY=...  dans le fichier .env et lance avec --env-file=.env');
  process.exit(2);
}

const URL_API = 'https://texttospeech.googleapis.com/v1/text:synthesize';
const corps = {
  input: { text: texte },
  voice: { languageCode: 'fr-FR', name: 'fr-FR-Chirp3-HD-Charon' },
  audioConfig: { audioEncoding: 'LINEAR16', sampleRateHertz: Number(frequence) || 24000, speakingRate: 1.0 },
};

const masquer = (s) => String(s).split(cle).join('[CLÉ]');   // sécurité : la clé ne sort jamais dans un message
const attendre = (ms) => new Promise((r) => setTimeout(r, ms));
const ESSAIS = 5;

for (let essai = 1; essai <= ESSAIS; essai++) {
  let reponse;
  try {
    reponse = await fetch(URL_API, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json', 'x-goog-api-key': cle },
      body: JSON.stringify(corps),
    });
  } catch (e) {
    console.error(`Erreur réseau : ${masquer(e.message)}`);
    process.exit(1);
  }

  if (reponse.status === 502 && essai < ESSAIS) {          // erreur passagère du serveur : on réessaie
    console.error(`Erreur 502 (essai ${essai}/${ESSAIS}), nouvel essai...`);
    await attendre(1000 * essai);
    continue;
  }

  const brut = await reponse.text();
  if (!reponse.ok) {
    console.error(`Erreur ${reponse.status} : ${masquer(brut).slice(0, 600)}`);
    process.exit(1);
  }

  const { audioContent } = JSON.parse(brut);
  if (!audioContent) {
    console.error('Réponse sans audio.');
    process.exit(1);
  }
  const octets = Buffer.from(audioContent, 'base64');      // LINEAR16 : l'API renvoie déjà un fichier WAV avec son en-tête
  await writeFile(sortie, octets);
  console.log(`${sortie} écrit (${octets.length} octets, ${corps.audioConfig.sampleRateHertz} Hz)`);
  process.exit(0);
}
