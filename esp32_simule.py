#!/usr/bin/env python3
"""
ESP32 simulé : même API et même logique de feux que lab1.ino, pour tester sans carte.

  python esp32_simule.py 8080
  python pont_sumo_esp32.py --esp 127.0.0.1:8080
"""
import json
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

VERT_MIN, VERT_MAX, PAR_VOITURE, ECOULEMENT = 5000, 20000, 1000, 2000
NOMS = ["auto", "smart", "manual", "night", "stop", "dqn"]
ROUGE, ORANGE, VERT, ETEINT = 0, 1, 2, 3          # codes envoyés à la page web


def ms():
    return int(time.monotonic() * 1000)


class Carrefour:
    def __init__(self):
        self.verrou = threading.RLock()
        self.mode, self.phase = "auto", 0
        self.vert, self.orange, self.tout_rouge = 5000, 2000, 1000
        self.duree_vert = 5000
        self.etat = [ROUGE, ROUGE]
        self.axe_manuel = 0
        self.voitures, self.passes, self.cycles = [0, 0], [0, 0], 0
        self.sim = False
        self.sumo_vu = 0
        self.sumo_url = ""
        self.debut = self.dernier_ecoulement = ms()
        self.dernier_clignote = self.dernier_sim = 0
        self.clignote = False
        self.entrer_phase(0)

    def calcul_vert(self, axe):
        return min(VERT_MAX, VERT_MIN + PAR_VOITURE * self.voitures[axe])

    def entrer_phase(self, p):
        self.phase, self.debut, self.dernier_ecoulement = p, ms(), ms()
        if p == 0:
            self.etat = [VERT, ROUGE]
            self.duree_vert = self.calcul_vert(0) if self.mode == "smart" else self.vert
        elif p == 1:
            self.etat = [ORANGE, ROUGE]
        elif p == 3:
            self.etat = [ROUGE, VERT]
            self.duree_vert = self.calcul_vert(1) if self.mode == "smart" else self.vert
        elif p == 4:
            self.etat = [ROUGE, ORANGE]
        else:
            self.etat = [ROUGE, ROUGE]

    def changer_mode(self, m):
        ancien, self.mode = self.mode, m
        if m == "night":
            self.clignote, self.dernier_clignote = False, 0
        elif m == "stop":
            self.etat = [ROUGE, ROUGE]
        elif ancien in ("night", "stop"):
            self.entrer_phase(2 if (m in ("manual", "dqn") and self.axe_manuel == 1) else 5)
        elif self.phase in (0, 3):
            self.duree_vert = self.calcul_vert(0 if self.phase == 0 else 1) if m == "smart" else self.vert

    def sumo_actif(self):
        return self.sumo_vu > 0 and ms() - self.sumo_vu < 3000

    def mettre_a_jour(self):
        now = ms()
        if self.mode == "dqn" and not self.sumo_actif():      # SUMO perdu : repli sur le mode Intelligent
            self.changer_mode("smart")
        if self.sim and now - self.dernier_sim >= 1500:
            self.dernier_sim = now
            import random
            a = random.randrange(2)
            if self.voitures[a] < 30:
                self.voitures[a] += random.randint(1, 2)
        if self.mode == "night":
            if now - self.dernier_clignote >= 500:
                self.dernier_clignote, self.clignote = now, not self.clignote
                self.etat = [ORANGE if self.clignote else ETEINT] * 2
            return
        if self.mode == "stop":
            return
        el, p = now - self.debut, self.phase
        if p in (0, 3):
            a = 0 if p == 0 else 1
            if now - self.dernier_ecoulement >= ECOULEMENT:
                self.dernier_ecoulement = now
                if self.voitures[a] > 0 and not self.sumo_actif():   # avec SUMO, les voitures partent vraiment
                    self.voitures[a] -= 1
                    self.passes[a] += 1
            fin = False
            if self.mode == "auto":
                fin = el >= self.vert
            elif self.mode == "smart":
                fin = el >= self.duree_vert or (el >= VERT_MIN and self.voitures[a] == 0 and self.voitures[1 - a] > 0)
            elif self.mode in ("manual", "dqn"):
                fin = self.axe_manuel != a
            if fin:
                self.entrer_phase(p + 1)
        elif p in (1, 4):
            if el >= self.orange:
                self.entrer_phase(p + 1)
        elif el >= self.tout_rouge:
            suivante = (p + 1) % 6
            if suivante == 0:
                self.cycles += 1
            self.entrer_phase(suivante)

    def temps_restant(self):
        if self.mode in ("night", "stop"):
            return -1
        p = self.phase
        if p in (0, 3):
            if self.mode in ("manual", "dqn"):
                return -1
            total = self.duree_vert if self.mode == "smart" else self.vert
        elif p in (1, 4):
            total = self.orange
        else:
            total = self.tout_rouge
        return max(0, total - (ms() - self.debut))

    def statut(self):
        return {"mode": self.mode, "l": self.etat, "c": self.voitures, "sim": self.sim,
                "green": self.duree_vert, "phase": self.phase, "rem": self.temps_restant(),
                "cycles": self.cycles, "passed": self.passes, "sumo": self.sumo_actif(), "url": self.sumo_url if self.sumo_actif() else "",
                "cfg": {"g": self.vert // 1000, "y": self.orange // 1000, "r": self.tout_rouge // 1000}}


C = Carrefour()


class Api(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def do_GET(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        with C.verrou:
            try:
                if u.path == "/api/status":
                    corps, type_ = json.dumps(C.statut()), "application/json"
                else:
                    corps, type_ = "ok", "text/plain"
                    if u.path == "/api/mode" and q.get("m") in NOMS:
                        C.changer_mode(q["m"])
                    elif u.path == "/api/manual":
                        C.axe_manuel = max(0, min(1, int(q.get("g", 0))))
                    elif u.path == "/api/traffic":
                        C.voitures[max(0, min(1, int(q["g"])))] = max(0, min(30, int(q["n"])))
                    elif u.path == "/api/sumo":
                        C.sumo_vu = ms() if q.get("on") == "1" else 0
                        C.sumo_url = q.get("url", "")[:80]
                    elif u.path == "/api/sim":
                        C.sim = q.get("on") == "1"
                    elif u.path == "/api/config":
                        C.vert = max(3, min(30, int(q["green"]))) * 1000
                        C.orange = max(1, min(5, int(q["yellow"]))) * 1000
                        C.tout_rouge = max(0, min(3, int(q["allred"]))) * 1000
            except (KeyError, ValueError):
                corps, type_ = "erreur", "text/plain"
        octets = corps.encode()
        self.send_response(200)
        self.send_header("Content-Type", type_)
        self.send_header("Content-Length", str(len(octets)))
        self.end_headers()
        self.wfile.write(octets)


def boucle():
    while True:
        with C.verrou:
            C.mettre_a_jour()
        time.sleep(0.02)


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
    threading.Thread(target=boucle, daemon=True).start()
    print("ESP32 simulé sur http://127.0.0.1:%d  (Ctrl+C pour arrêter)" % port)
    ThreadingHTTPServer(("127.0.0.1", port), Api).serve_forever()
