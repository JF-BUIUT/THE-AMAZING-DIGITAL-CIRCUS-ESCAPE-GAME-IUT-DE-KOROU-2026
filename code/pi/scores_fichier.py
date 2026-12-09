#!/usr/bin/env python3
"""Garde sur le Pi le nom et le score de TOUTES les équipes dans un fichier CSV (hors du dossier web : les joueurs
ne peuvent pas le voir). Écoute <prefix>/scores/equipe (chaque nouvelle équipe) et <prefix>/scores (classement).
Rien n'est jamais effacé du fichier, même si le classement du portail est vidé."""
import argparse
import csv
import json
import os
import time

import paho.mqtt.client as mqtt

TITRES = ["date", "heure", "equipe", "temps", "indices", "erreurs", "score", "identifiant"]


def duree(s):
    s = int(s)
    return f"{s // 60:02d}:{s % 60:02d}"


def connus(fichier):
    if not os.path.exists(fichier):
        return set()
    with open(fichier, encoding="utf-8-sig", newline="") as f:
        return {r.get("identifiant") for r in csv.DictReader(f, delimiter=";")}


def ajouter(fichier, e):
    """Ajoute une équipe si elle n'y est pas déjà. Renvoie True si une ligne a été écrite."""
    if not isinstance(e, dict):
        return False
    try:
        nom = str(e["nom"]).strip()
        sec, ind, err, t = int(e["sec"]), int(e.get("ind", 0)), int(e.get("err", 0)), int(e["t"])
        quand = time.localtime(t / 1000)
    except (KeyError, TypeError, ValueError, OverflowError, OSError):
        return False
    if not nom or str(t) in connus(fichier):
        return False
    if nom[0] in "=+-@":          # évite qu'un tableur prenne un nom pour une formule
        nom = "'" + nom
    neuf = not os.path.exists(fichier)
    with open(fichier, "a", encoding="utf-8-sig" if neuf else "utf-8", newline="") as f:
        w = csv.writer(f, delimiter=";")
        if neuf:
            w.writerow(TITRES)
        w.writerow([time.strftime("%d/%m/%Y", quand), time.strftime("%H:%M", quand), nom, duree(sec), ind, err,
                    duree(sec + 60 * ind), t])
    print("enregistrée :", nom, flush=True)
    return True


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--prefix", default="cirque")
    ap.add_argument("--fichier", required=True)
    a = ap.parse_args()
    os.makedirs(os.path.dirname(os.path.abspath(a.fichier)), exist_ok=True)

    def on_connect(c, *_):
        c.subscribe([(f"{a.prefix}/scores/equipe", 1), (f"{a.prefix}/scores", 1)])
        print("MQTT connecté, fichier :", a.fichier, flush=True)

    def on_message(c, userdata, msg):
        try:
            data = json.loads(msg.payload.decode("utf-8"))
            for e in data if isinstance(data, list) else [data]:
                ajouter(a.fichier, e)
        except (ValueError, OSError) as ex:
            print("message ignoré :", ex, flush=True)

    try:
        c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="cirque-scores")
    except AttributeError:      # paho-mqtt 1.x
        c = mqtt.Client(client_id="cirque-scores")
    c.on_connect = on_connect
    c.on_message = on_message
    c.connect_async(a.host, a.port, 30)
    c.loop_forever(retry_first_connection=True)


if __name__ == "__main__":
    main()
