#!/usr/bin/env python3
"""
ESP32 simulé : même API (HTTP et MQTT) et même logique de feux que carrefour_esp32.ino, pour tester sans carte.

  python esp32_simule.py 8080
  python pont_sumo_esp32.py --esp 127.0.0.1:8080

Avec MQTT (courtier Mosquitto sur le PC) :
  python esp32_simule.py 8080 --mqtt 127.0.0.1
  python pont_sumo_esp32.py --mqtt 127.0.0.1
"""
import argparse
import json
import random
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

import feux


def ms():
    return int(time.monotonic() * 1000)


class CarteVirtuelle(feux.Carrefour):
    """La logique des feux (feux.py) avec ce que la carte ajoute autour : trafic simulé, état en JSON, commandes."""

    def __init__(self):
        super().__init__(ms())
        self.verrou = threading.RLock()
        self.sim, self.dernier_sim = False, 0
        self.sumo_url = ""
        self.debut_ms = ms()
        self.mqtt = None                               # None = MQTT désactivé, sinon connecté (True/False)

    def avancer(self):
        now = ms()
        if self.sim and not self.sumo_actif(now) and now - self.dernier_sim >= 1500:
            self.dernier_sim = now
            a = random.randrange(2)
            self.trafic(a, self.voitures[a] + random.randint(1, 2))
        self.mettre_a_jour(now)

    def statut(self):
        now = ms()
        return {"mode": self.mode, "l": self.etat, "c": self.voitures, "sim": self.sim,
                "green": self.duree_vert, "phase": self.phase, "rem": self.temps_restant(now),
                "cycles": self.cycles, "passed": self.passes, "sumo": self.sumo_actif(now),
                "url": self.sumo_url if self.sumo_actif(now) else "",
                "cfg": {"g": self.vert // 1000, "y": self.orange // 1000, "r": self.rouge // 1000},
                "sys": {"up": (now - self.debut_ms) // 1000, "rssi": -55, "heap": 0, "mqtt": self.mqtt}}

    def presence_sumo(self, on, url=""):
        self.signal_sumo(on, ms())
        if url.startswith("http://") and len(url) < 80:
            self.sumo_url = url

    # Commandes MQTT : mêmes sujets que le firmware
    def commande_mqtt(self, sujet, v):
        v = v.strip()
        if sujet == "carrefour/cmd/mode" and v in feux.MODES:
            self.changer_mode(v, ms())
        elif sujet == "carrefour/cmd/manuel":
            self.vouloir(int(v))
        elif sujet == "carrefour/cmd/trafic":
            for axe, n in enumerate(v.split(",")[:2]):
                self.trafic(axe, int(n))
        elif sujet == "carrefour/cmd/sumo":
            on, _, url = v.partition("|")
            self.presence_sumo(on == "1", url)
        elif sujet == "carrefour/cmd/sim":
            self.sim = v == "1"
        elif sujet == "carrefour/cmd/config":
            self.regler(*(int(x) for x in v.split(",")))


C = CarteVirtuelle()


def page_esp32():
    import os
    chemin = os.path.join(os.path.dirname(os.path.abspath(__file__)), "carrefour_esp32", "page.h")
    with open(chemin, encoding="utf-8") as f:
        texte = f.read()
    return texte.split('R"rawliteral(', 1)[1].rsplit(')rawliteral"', 1)[0]


class Api(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def do_GET(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        code = 200
        with C.verrou:
            try:
                if u.path == "/":                              # même page que l'ESP32 (carrefour_esp32/page.h)
                    corps, type_ = page_esp32(), "text/html; charset=utf-8"
                elif u.path == "/api/status":
                    corps, type_ = json.dumps(C.statut()), "application/json"
                else:
                    corps, type_ = "ok", "text/plain"
                    if u.path == "/api/mode" and q.get("m") in feux.MODES:
                        if not C.changer_mode(q["m"], ms()):
                            corps, code = "sumo", 409
                    elif u.path == "/api/manual":
                        C.vouloir(int(q.get("g", 0)))
                    elif u.path == "/api/traffic":
                        C.trafic(int(q["g"]), int(q["n"]))
                    elif u.path == "/api/sumo":
                        C.presence_sumo(q.get("on") == "1", q.get("url", ""))
                    elif u.path == "/api/sim":
                        C.sim = q.get("on") == "1"
                    elif u.path == "/api/config":
                        C.regler(int(q["green"]), int(q["yellow"]), int(q["allred"]))
            except (KeyError, ValueError):
                corps, type_ = "erreur", "text/plain"
        octets = corps.encode()
        self.send_response(code)
        self.send_header("Content-Type", type_)
        self.send_header("Content-Length", str(len(octets)))
        self.end_headers()
        self.wfile.write(octets)


def boucle():
    while True:
        with C.verrou:
            C.avancer()
        time.sleep(0.02)


def demarrer_mqtt(courtier):
    """Comme le firmware : publie carrefour/etat (à chaque changement et chaque seconde), écoute carrefour/cmd/#."""
    try:
        import paho.mqtt.client as mqtt
    except ImportError:
        sys.exit("Module manquant : paho-mqtt. Tapez :  pip install paho-mqtt")
    hote, _, port = courtier.partition(":")
    cl = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="esp32-simule")
    cl.will_set("carrefour/dispo", "hors ligne", retain=True)

    def connecte(c, u, f, rc, p=None):
        with C.verrou:
            C.mqtt, C.change = True, True
        c.publish("carrefour/dispo", "en ligne", retain=True)
        c.subscribe("carrefour/cmd/#")

    def perdu(c, u, f, rc, p=None):
        C.mqtt = False

    def recu(c, u, msg):
        with C.verrou:
            try:
                C.commande_mqtt(msg.topic, msg.payload.decode())
            except ValueError:
                pass

    cl.on_connect, cl.on_disconnect, cl.on_message = connecte, perdu, recu
    C.mqtt = False
    cl.connect_async(hote, int(port or 1883), keepalive=10)
    cl.loop_start()

    def publier():
        dernier = 0
        while True:
            with C.verrou:
                pret = C.mqtt and (C.change or ms() - dernier >= 1000)
                if pret:
                    C.change, corps = False, json.dumps(C.statut())
            if pret:
                cl.publish("carrefour/etat", corps, retain=True)
                dernier = ms()
            time.sleep(0.02)
    threading.Thread(target=publier, daemon=True).start()


def demarrer(port, mqtt=None, hote="127.0.0.1"):
    """Démarre l'ESP32 simulé en arrière-plan (utilisé aussi par  pont_sumo_esp32.py --web)."""
    threading.Thread(target=boucle, daemon=True).start()
    if mqtt:
        demarrer_mqtt(mqtt)
    try:
        serveur = ThreadingHTTPServer((hote, port), Api)
    except OSError:
        sys.exit("Le port %d est déjà utilisé. Essayez :  --port %d" % (port, port + 2))
    threading.Thread(target=serveur.serve_forever, daemon=True).start()
    return serveur


if __name__ == "__main__":
    a = argparse.ArgumentParser(description="ESP32 simulé (HTTP et MQTT)")
    a.add_argument("port", nargs="?", type=int, default=8080)
    a.add_argument("--mqtt", metavar="COURTIER", help="courtier MQTT, par exemple 127.0.0.1 ou 127.0.0.1:1883")
    args = a.parse_args()
    demarrer(args.port, args.mqtt)
    if args.mqtt:
        print("MQTT : courtier %s" % args.mqtt)
    print("ESP32 simulé sur http://127.0.0.1:%d  (Ctrl+C pour arrêter)" % args.port)
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        pass
