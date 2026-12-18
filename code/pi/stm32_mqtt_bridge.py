#!/usr/bin/env python3
"""Pont USB <-> MQTT pour la boîte STM32 (à lancer sur le PC auquel la carte est branchée en USB).

    pip install pyserial paho-mqtt
    python3 stm32_mqtt_bridge.py --host 10.122.6.193                 # port série détecté automatiquement
    python3 stm32_mqtt_bridge.py --host 10.122.6.193 --serial COM5   # ou /dev/ttyACM0

STM32 -> MQTT     « T <sous-topic> <message> »  devient  <prefix>/stm32/<sous-topic>   (etat est « retenu »)
MQTT -> STM32     <prefix>/stm32/cmd           reset | etape1 | etape2 | etape3 | gagner | test | tilt 15 | tilt auto
                  <prefix>/portail/evenement   lieu_1_valide | lieu_2_valide      ->  arme l'étape 1, 2
                  <prefix>/telephone/ligne/808 mission puis ouverte (mission de Pomni donnée)  ->  arme l'étape 3
                  <prefix>/portail/etat        attente (portail réinitialisé)      ->  remet la boîte à zéro
                  <prefix>/portail/cmd         reset                                           ->  remet la boîte à zéro
Si la carte ne donne plus signe de vie pendant 15 s : <prefix>/stm32/etat = hors_ligne.

Option de test sans carte :  --exec "./host_sim"   (le programme de test parle le même protocole sur stdin/stdout).
"""
import argparse
import re
import subprocess
import sys
import threading
import time

import paho.mqtt.client as mqtt


def log(*a):
    print(time.strftime("%H:%M:%S"), *a, flush=True)


# --------------------------------------------------------------------------- liaison avec la carte
class SerialLink:
    def __init__(self, port, baud):
        import serial
        from serial.tools import list_ports
        if port == "auto":
            cands = [p for p in list_ports.comports()
                     if "STM" in (p.manufacturer or "") + (p.description or "") + (p.product or "")
                     or "STLink" in (p.description or "") or "ST-LINK" in (p.description or "")]
            if not cands:
                cands = [p for p in list_ports.comports() if "ttyACM" in p.device or "usbmodem" in p.device]
            if not cands:
                sys.exit("Aucun port série de carte ST trouvé. Branchez la carte (câble USB du ST-LINK) ou indiquez --serial.")
            port = cands[0].device
        log("port série :", port)
        self.s = serial.Serial(port, baud, timeout=0.5)

    def readline(self):
        return self.s.readline().decode("utf-8", "replace").strip()

    def write(self, text):
        self.s.write(text.encode("utf-8"))


class ExecLink:
    def __init__(self, cmd):
        self.p = subprocess.Popen(cmd, shell=True, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)

    def readline(self):
        line = self.p.stdout.readline()
        if line == "":
            time.sleep(0.2)
            if self.p.poll() is not None:
                sys.exit("le programme de test s'est arrêté")
        return line.strip()

    def write(self, text):
        self.p.stdin.write(text)
        self.p.stdin.flush()


# --------------------------------------------------------------------------- pont
class Bridge:
    def __init__(self, a):
        self.a = a
        self.pfx = a.prefix
        self.link = ExecLink(a.exec) if a.exec else SerialLink(a.serial, a.baud)
        self.last_seen = 0.0
        self.online = False
        self.last_etat = "attente"
        self.ligne808 = ""          # dernier état connu de la ligne de Pomni
        self.lock = threading.Lock()
        try:
            self.c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="stm32-pont")
        except AttributeError:      # paho-mqtt 1.x
            self.c = mqtt.Client(client_id="stm32-pont")
        if a.user:
            self.c.username_pw_set(a.user, a.password)
        self.c.will_set(f"{self.pfx}/stm32/etat", "hors_ligne", retain=True)
        self.c.on_connect = self.on_connect
        self.c.on_message = self.on_message

    def topic(self, sub):
        return f"{self.pfx}/stm32/{sub}"

    # --- MQTT
    def on_connect(self, c, userdata, flags, rc, *rest):
        ok = (rc == 0) if isinstance(rc, int) else not getattr(rc, "is_failure", False)
        if not ok:
            log("connexion MQTT refusée :", rc)
            return
        log("MQTT connecté à", self.a.host)
        for t in (self.topic("cmd"), f"{self.pfx}/portail/evenement", f"{self.pfx}/portail/cmd", f"{self.pfx}/telephone/ligne/808",
                  f"{self.pfx}/portail/etat"):
            c.subscribe(t)
        c.publish(self.topic("etat"), self.last_etat if self.online else "hors_ligne", retain=True)

    def on_message(self, c, userdata, msg):
        payload = msg.payload.decode("utf-8", "replace").strip()
        t = msg.topic
        avant808 = self.ligne808
        if t == f"{self.pfx}/telephone/ligne/808":
            self.ligne808 = payload
        if msg.retain:
            return                      # on ignore les messages retenus (évite de rejouer un « reset » à chaque connexion)
        cmd = None
        if t == self.topic("cmd"):
            cmd = payload
        elif t == f"{self.pfx}/portail/evenement":
            m = re.fullmatch(r"lieu_([12])_valide", payload)
            if m:
                cmd = f"etape{m.group(1)}"
        elif t == f"{self.pfx}/telephone/ligne/808" and payload == "ouverte" and avant808 == "mission":
            cmd = "etape3"          # la mission de Pomni vient d'être donnée (pas un simple rechargement du portail)
        elif t == f"{self.pfx}/portail/etat" and payload == "attente":
            cmd = "reset"           # « Réinitialiser » (F9) ou nouvelle partie : la boîte repart de zéro
        elif t == f"{self.pfx}/portail/cmd" and payload == "reset":
            cmd = "reset"
        if cmd:
            log("->", "STM32 :", cmd)
            with self.lock:
                self.link.write(f"C {cmd}\n")

    # --- carte
    def set_online(self, v):
        if v != self.online:
            self.online = v
            log("carte", "en ligne" if v else "HORS LIGNE")
            self.c.publish(self.topic("etat"), self.last_etat if v else "hors_ligne", retain=True)

    def serial_loop(self):
        while True:
            line = self.link.readline()
            if not line:
                continue
            self.last_seen = time.time()
            self.set_online(True)
            if line == "H":
                continue
            if line.startswith("T "):
                parts = line.split(" ", 2)
                if len(parts) == 3:
                    sub, payload = parts[1], parts[2]
                    if sub == "etat":
                        self.last_etat = payload
                    log("<-", sub, payload)
                    self.c.publish(self.topic(sub), payload, retain=(sub == "etat"))
            else:
                log("(ligne ignorée)", line)

    def watchdog_loop(self):
        while True:
            time.sleep(2)
            if self.online and time.time() - self.last_seen > 15:
                self.set_online(False)

    def run(self):
        self.c.connect(self.a.host, self.a.mqtt_port, 30)
        self.c.loop_start()
        threading.Thread(target=self.watchdog_loop, daemon=True).start()
        try:
            self.serial_loop()
        except KeyboardInterrupt:
            pass
        finally:
            self.c.publish(self.topic("etat"), "hors_ligne", retain=True).wait_for_publish(2)
            self.c.loop_stop()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--host", default="10.122.6.193", help="adresse du broker MQTT (le Raspberry Pi)")
    ap.add_argument("--mqtt-port", type=int, default=1883)
    ap.add_argument("--prefix", default="cirque")
    ap.add_argument("--user", default="")
    ap.add_argument("--password", default="")
    ap.add_argument("--serial", default="auto", help="port série de la carte (auto, COM5, /dev/ttyACM0...)")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--exec", default="", help="au lieu de la carte : lancer ce programme de test (protocole sur stdin/stdout)")
    Bridge(ap.parse_args()).run()


if __name__ == "__main__":
    main()
