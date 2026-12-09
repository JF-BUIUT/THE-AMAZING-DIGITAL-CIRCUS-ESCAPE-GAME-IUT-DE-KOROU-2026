"""Génère les 7 messages vocaux avec la synthèse vocale de Gemini (voix plus naturelles que celles de Windows).

Usage :  python generer-voix-gemini.py
La clé est lue dans C:\\Users\\JF\\Desktop\\env (ligne GEMINI_API_KEY=...). Elle n'est jamais écrite dans le projet.
Sortie : sons_gemini\\*.wav (WAV 8 kHz mono 16 bits, format Asterisk). Si les 7 réussissent, les anciens sons
sont sauvegardés dans sons_windows\\ et remplacés dans sons\\ (le dossier utilisé par deployer-rpi.ps1).

ATTENTION : écrit sans pouvoir tester l'API (clé bloquée au moment de l'écriture). Le format de la requête suit la
documentation de Gemini TTS ; si un nom de modèle ou de voix a changé, le script l'indique.
"""
import array, base64, json, pathlib, shutil, sys, time, urllib.error, urllib.request, wave

ENV = pathlib.Path(r"C:\Users\JF\Desktop\env")
ICI = pathlib.Path(__file__).resolve().parent
SORTIE = ICI / "sons_gemini"
MODELES = ["gemini-2.5-flash-preview-tts", "gemini-2.5-flash-tts", "gemini-2.5-pro-preview-tts"]   # essayés dans l'ordre

# nom du fichier : (voix Gemini, consigne de jeu en anglais, texte français). "|" = petite pause.
MESSAGES = {
    "gangle_404": ("Leda", "Say in French, in a frightened, breathless, fast whisper, like someone hiding and terrified of being overheard:",
        "Allô ? | Allô ?! | Est-ce que quelqu'un m'entend ? | C'est Gangle. | Je me cache derrière le rideau, vite, vite... | Caine a trouvé la clé de la porte de sortie. | Il l'a enfermée dans mon masque de comédie ! | Mon masque ! | Il est toujours en train de rire... | Alors je l'ai caché. | Pour qu'il ne le reprenne pas. | Cherchez un endroit où il y a de la musique... | et regardez bien en dessous ! | Posez-le sur le coffre du cirque, | il saura quoi faire. | Vite ! | Il écoute tout. | Je crois qu'il arrive... | Non non non..."),
    "menu_404": ("Puck", "Say in French, in a manic, gleeful, sing-song cartoon ringmaster voice, very energetic and slightly mocking:",
        "Pour réécouter ce message d'amour, | tapez UN ! | Sinon, raccrochez, | hi hi !"),
    "inconnu": ("Puck", "Say in French, in a manic, gleeful, sing-song cartoon ringmaster voice, very energetic and slightly mocking:",
        "Ce numéro n'existe pas ! | Exactement comme la sortie ! | Hi hi hi ! | Essayez encore !"),
    "ragatha": ("Sulafat", "Say in French, in a warm, sweet, overly cheerful and caring voice, like a kind rag doll who is hiding her worry:",
        "Coucou, c'est Ragatha ! | Je ne suis pas là pour le moment, je prends soin de tout le monde ! | N'oubliez pas : | respirez, | souriez, | et ne paniquez surtout pas ! | Un petit conseil : | si vous cherchez Gangle, elle adore se cacher dans les endroits où il y a de la musique. | À bientôt !"),
    "jax": ("Algenib", "Say in French, in a bored, sarcastic, deadpan, lazy and mocking voice, a cynical prankster who cannot be bothered:",
        "Ouais ? | Non, c'est pas moi. | Vous appelez vraiment les gens ? | Sérieusement ? | Vous avez rien de mieux à faire que de chercher une sortie qui n'existe pas ? | Bon. | Bonne chance. | Vous en aurez besoin."),
    "kinger": ("Enceladus", "Say in French, in a trembling, paranoid, breathy whisper, glancing around nervously, very scared:",
        "Chut ! | Pas si fort ! | Ils nous écoutent ! | Ne dites rien ! | Je ne suis pas paranoïaque, | c'est juste que... | Vous avez entendu ? | Vous avez entendu ! | Raccrochez, vite, avant qu'il nous trouve !"),
    "indice_pomni": ("Achernar", "Say in French, in a quiet, anxious, tired, hesitant low voice, someone lost and trying not to panic:",
        "C'est Pomni. | Je suis perdue, moi aussi. | Mais je crois que... | le masque de Gangle est caché sous quelque chose qui joue de la musique. | Ne m'appelez plus, | Caine pourrait me repérer."),
}


def lire_cle():
    for ligne in ENV.read_text(encoding="utf-8").splitlines():
        if ligne.startswith("GEMINI_API_KEY="):
            return ligne.split("=", 1)[1].strip()
    sys.exit(f"GEMINI_API_KEY introuvable dans {ENV}")


def appeler(cle, modele, voix, texte):
    corps = {"contents": [{"parts": [{"text": texte}]}],
             "generationConfig": {"responseModalities": ["AUDIO"],
                                   "speechConfig": {"voiceConfig": {"prebuiltVoiceConfig": {"voiceName": voix}}}}}
    req = urllib.request.Request(f"https://generativelanguage.googleapis.com/v1beta/models/{modele}:generateContent",
                                 data=json.dumps(corps).encode("utf-8"),
                                 headers={"Content-Type": "application/json", "x-goog-api-key": cle}, method="POST")
    with urllib.request.urlopen(req, timeout=120) as r:
        rep = json.load(r)
    part = rep["candidates"][0]["content"]["parts"][0]["inlineData"]
    rate = 24000
    if "rate=" in part.get("mimeType", ""):
        rate = int(part["mimeType"].split("rate=")[1].split(";")[0])
    return base64.b64decode(part["data"]), rate


def synthese(cle, voix, consigne, texte):
    texte = texte.replace(" | ", "... ").replace("|", "...")
    erreur = None
    for modele in MODELES:
        for essai in range(4):
            try:
                return appeler(cle, modele, voix, f"{consigne} {texte}")
            except urllib.error.HTTPError as e:
                detail = e.read().decode("utf-8", "replace").replace(cle, "[CLÉ]")[:300]
                erreur = f"{modele}: HTTP {e.code} {detail}"
                if e.code == 429:                      # trop de requêtes : on attend puis on réessaie
                    time.sleep(20 * (essai + 1)); continue
                if e.code in (400, 404):               # modèle ou voix inconnus : on passe au suivant
                    break
                sys.exit("Échec : " + erreur)          # 403 etc. : inutile de continuer
            except (KeyError, IndexError):
                erreur = f"{modele}: réponse sans audio"; time.sleep(3)
    sys.exit("Échec : " + str(erreur))


def vers_8k(pcm, rate):
    s = array.array("h"); s.frombytes(pcm)
    n = max(1, round(rate / 8000))                      # 24 kHz -> 8 kHz : moyenne de 3 échantillons (filtre simple)
    out = array.array("h", (sum(s[i:i + n]) // n for i in range(0, len(s) - n + 1, n)))
    pic = max(1, max(abs(v) for v in out))
    g = 32767 * 0.9 / pic                               # volume : pic à 90 %
    return array.array("h", (int(v * g) for v in out))


def ecrire(chemin, echantillons):
    with wave.open(str(chemin), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(8000); w.writeframes(echantillons.tobytes())


def main():
    cle = lire_cle()
    SORTIE.mkdir(exist_ok=True)
    for nom, (voix, consigne, texte) in MESSAGES.items():
        print(f"{nom:14} voix {voix} ...", end=" ", flush=True)
        pcm, rate = synthese(cle, voix, consigne, texte)
        ech = vers_8k(pcm, rate)
        ecrire(SORTIE / f"{nom}.wav", ech)
        print(f"{len(ech) / 8000:.1f} s")
        time.sleep(4)                                   # reste sous les limites de requêtes par minute
    actuel = ICI / "sons"
    if actuel.exists():
        sauvegarde = ICI / "sons_windows"
        if not sauvegarde.exists():
            shutil.copytree(actuel, sauvegarde)
    actuel.mkdir(exist_ok=True)
    for f in SORTIE.glob("*.wav"):
        shutil.copy2(f, actuel / f.name)
    print(f"Terminé : {len(MESSAGES)} messages dans {actuel} (anciennes voix sauvegardées dans sons_windows).")


if __name__ == "__main__":
    main()
