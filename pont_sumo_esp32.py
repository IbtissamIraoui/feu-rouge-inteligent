#!/usr/bin/env python3
"""
Pont SUMO <-> ESP32 : le carrefour simulé dans SUMO est commandé par l'ESP32.

  SUMO  --(véhicules en attente par axe)-->  ESP32  (mode Intelligent)
  SUMO  <--(couleur des feux de chaque axe)--  ESP32

Axe 1 = routes Nord-Sud (feux A et C)   |   Axe 2 = routes Est-Ouest (feux B et D)

Exemples :
  python pont_sumo_esp32.py --esp 192.168.1.124 --gui       # SUMO piloté par l'ESP32
  python pont_sumo_esp32.py --local smart --gui              # SUMO seul, logique "intelligente"
  python pont_sumo_esp32.py --esp 192.168.1.113 --dqn --gui  # l'agent DQN décide, l'ESP32 allume les feux
  python pont_sumo_esp32.py --esp 192.168.1.113 --web         # jumeau numérique en direct dans le navigateur
  python pont_sumo_esp32.py --comparer                       # compare Automatique, Intelligent, Aléatoire, DQN
"""
import argparse
import csv
import json
import math
import os
import socket
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import xml.etree.ElementTree as ET

try:
    import traci
    from sumolib import checkBinary
except ImportError:
    sys.exit("SUMO n'est pas installé pour Python. Tapez :  pip install eclipse-sumo traci sumolib")

import reseau                                       # réseau actif : réel (OpenStreetMap) ou simple

DOSSIER = os.path.dirname(os.path.abspath(__file__))
CFG = reseau.CFG
TLS = reseau.TLS                                    # identifiant des feux dans SUMO
APPROCHES = reseau.APPROCHES                        # routes où l'on compte les voitures, par axe
PAS = 0.1                                           # durée d'un pas de simulation (s)
LETTRE = {0: "r", 1: "y", 2: "G", 3: "r"}           # code ESP32 -> lettre SUMO (rouge, orange, vert)
CODES_PHASE = {0: [2, 0], 1: [1, 0], 2: [0, 0], 3: [0, 2], 4: [0, 1], 5: [0, 0]}


# ----------------------------------------------------------------------------------------
# Communication avec l'ESP32 (dans un fil séparé : ne ralentit jamais la simulation)
# ----------------------------------------------------------------------------------------
class Esp32:
    def __init__(self, adresse, mode, url_jumeau=None):
        self.url_jumeau = url_jumeau  # page SUMO à afficher dans l'interface de l'ESP32
        adresse = adresse.strip().split("://")[-1].rstrip("/")   # accepte aussi "http://192.168.4.1/"
        self.base = "http://" + adresse
        self.mode_voulu = mode
        self.etat = None              # dernier /api/status reçu
        self.a_envoyer = [0, 0]       # files d'attente mesurées dans SUMO
        self._envoye = [None, None]
        self._t_envoi = [0.0, 0.0]
        self._arret = False
        self._init_fait = False
        self.axe_voulu = None         # axe demandé par l'agent DQN (mode Manuel de l'ESP32)
        self._axe_envoye = None
        self._t_axe = 0.0
        threading.Thread(target=self._boucle, daemon=True).start()

    def _get(self, chemin):
        with urllib.request.urlopen(self.base + chemin, timeout=1.5) as r:
            return r.read().decode()

    def _boucle(self):
        while not self._arret:
            try:
                self.etat = json.loads(self._get("/api/status"))
                try:                                           # "SUMO connecté" (ancien firmware sans /api/sumo : on continue)
                    self._get("/api/sumo?on=1" + ("&url=" + urllib.parse.quote(self.url_jumeau, safe="") if self.url_jumeau else ""))
                except urllib.error.HTTPError:
                    pass
                if not self._init_fait:
                    self._get("/api/sim?on=0")                 # le trafic vient de SUMO, pas du simulateur interne
                    if self.mode_voulu != "garder":            # sinon : l'interface reste maître du mode
                        self._get("/api/mode?m=" + self.mode_voulu)
                    self._init_fait = True
                if self.axe_voulu is not None and (self.axe_voulu != self._axe_envoye
                                                   or time.time() - self._t_axe > 2):
                    self._get("/api/manual?g=%d" % self.axe_voulu)
                    self._axe_envoye, self._t_axe = self.axe_voulu, time.time()
                for a in (0, 1):
                    n = int(self.a_envoyer[a])
                    if n != self._envoye[a] or time.time() - self._t_envoi[a] > 2:
                        self._get("/api/traffic?g=%d&n=%d" % (a, n))
                        self._envoye[a] = n
                        self._t_envoi[a] = time.time()
            except Exception:
                self.etat = None                               # ESP32 injoignable
            time.sleep(0.3)

    def fermer(self):
        self._arret = True
        try:
            self._get("/api/sumo?on=0")
        except Exception:
            pass


# ----------------------------------------------------------------------------------------
# Même logique de feux que l'ESP32, pour tester SUMO sans carte (--local, --comparer)
# ----------------------------------------------------------------------------------------
class ControleurLocal:
    def __init__(self, mode, vert=5.0, orange=2.0, rouge=1.0):
        self.mode, self.v, self.o, self.r = mode, vert, orange, rouge
        self.phase, self.debut, self.duree_vert = 0, 0.0, vert

    def _vert_pour(self, n):
        return min(20.0, 5.0 + n) if self.mode == "smart" else self.v

    def _entrer(self, p, t, files):
        self.phase, self.debut = p, t
        if p == 0:
            self.duree_vert = self._vert_pour(files[0])
        elif p == 3:
            self.duree_vert = self._vert_pour(files[1])

    def codes(self, t, files, totaux=None):
        el, p = t - self.debut, self.phase
        if p in (0, 3):
            a = 0 if p == 0 else 1
            fin = el >= self.duree_vert
            if self.mode == "smart":
                fin = fin or (el >= 5.0 and files[a] == 0 and files[1 - a] > 0)
            if fin:
                self._entrer(p + 1, t, files)
        elif p in (1, 4):
            if el >= self.o:
                self._entrer(p + 1, t, files)
        elif el >= self.r:
            self._entrer((p + 1) % 6, t, files)
        return CODES_PHASE[self.phase]


class ControleurPilote:
    """Pour --local aleatoire / dqn : un pilote (dqn_feux.Pilote) qui choisit l'axe au vert."""

    def __init__(self, pilote):
        self.pilote = pilote

    def codes(self, t, files, totaux=None):
        return self.pilote.pas(t, files, totaux or [0, 0])[0]


def creer_controleur(nom, args):
    if nom in ("auto", "smart"):
        return ControleurLocal(nom)
    try:
        import dqn_feux
    except ImportError as e:
        sys.exit("Module manquant : %s. Tapez :  pip install numpy" % e.name)
    if nom == "aleatoire":
        return ControleurPilote(dqn_feux.pilote_aleatoire(args.seed))
    if not os.path.exists(args.modele):
        sys.exit("Modèle DQN introuvable (%s). Entraînez-le d'abord :  python dqn_feux.py" % args.modele)
    return ControleurPilote(dqn_feux.pilote_dqn(args.modele))


# ----------------------------------------------------------------------------------------
# Jumeau numérique : page web en direct (voitures de SUMO + feux réels de l'ESP32)
# ----------------------------------------------------------------------------------------
RAYON_VUE = 260.0                                   # on envoie au jumeau ce qui est à moins de 260 m du carrefour


def _couleur_poly(type_):
    t = (type_ or "").lower()
    if "building" in t:
        return "bat"
    if any(k in t for k in ("grass", "park", "garden", "forest", "meadow", "wood", "green", "scrub", "farm", "orchard",
                                    "cemetery", "leisure", "natural")):
        return "vert"
    if "water" in t:
        return "eau"
    if "parking" in t or "amenity" in t:
        return "parking"
    return "sol"


class Jumeau:
    def __init__(self, port, fond=None, fond_largeur=56.5):
        import sumolib
        net = sumolib.net.readNet(reseau.NET, withInternal=True)
        cx, cy = reseau.CENTRE
        proche = lambda forme: any(((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 < RAYON_VUE for x, y in (q[:2] for q in forme))
        approches = []
        for nom, tete in reseau.TETES.items():
            e = net.getEdge(nom)
            voies = [v for v in e.getLanes() if v.allows("passenger")] or e.getLanes()
            forme = voies[0].getShape()
            (x0, y0), (x1, y1) = forme[-2][:2], forme[-1][:2]
            d = max(1e-6, ((x1 - x0) ** 2 + (y1 - y0) ** 2) ** 0.5)
            fins = [v.getShape()[-1][:2] for v in voies]
            approches.append({"id": nom, "feu": tete, "axe": reseau.AXE_ENTREE[nom],
                              "fin": [sum(f[0] for f in fins) / len(fins), sum(f[1] for f in fins) / len(fins)],
                              "dir": [(x1 - x0) / d, (y1 - y0) / d],
                              "larg": sum(v.getWidth() for v in voies)})
        voies = [{"w": round(v.getWidth(), 2), "t": 0 if v.allows("passenger") else 1,
                  "p": [[round(q[0], 2), round(q[1], 2)] for q in v.getShape()]}
                 for e in net.getEdges(withInternal=False) if e.allows("passenger") for v in e.getLanes()
                 if proche(v.getShape())]
        jonctions = [[[round(q[0], 2), round(q[1], 2)] for q in n.getShape()] for n in net.getNodes()
                     if len(n.getShape()) > 2 and proche([n.getCoord()])]
        polys = []
        if reseau.POLYS and os.path.exists(reseau.POLYS):
            for el in ET.parse(reseau.POLYS).getroot().iter("poly"):
                forme = [tuple(map(float, q.split(",")[:2])) for q in el.get("shape", "").split()]
                if len(forme) > 2 and proche(forme):
                    polys.append({"k": _couleur_poly(el.get("type")), "p": [[round(x, 1), round(y, 1)] for x, y in forme]})
            ordre = {"sol": 0, "vert": 1, "eau": 1, "parking": 2, "bat": 3}
            polys.sort(key=lambda q: ordre[q["k"]])
        if not fond and reseau.FOND:                   # photo aérienne calée sur le réseau (reseau.json / fond.png)
            f = os.path.join(DOSSIER, reseau.FOND["fichier"])
            if os.path.exists(f):
                fond, fond_largeur = f, reseau.FOND.get("largeur", fond_largeur)
        if fond and not os.path.exists(fond):
            sys.exit("Image de fond introuvable : %s" % fond)
        self.fond = fond
        tls_noeud = [n for n in net.getNodes() if n.getID() == TLS]
        self.geo = json.dumps({
            "reel": reseau.REEL, "nom": reseau.NOM, "centre": [cx, cy],
            "fond": {"present": bool(fond), "largeur": fond_largeur,
                     "rotation": (reseau.FOND or {}).get("rotation", 0)},
            "noeuds": {n.getID(): list(n.getCoord()) for n in net.getNodes()} if not reseau.REEL else {},
            "jonction": [list(q[:2]) for q in tls_noeud[0].getShape()] if tls_noeud else [],
            "jonctions": jonctions,
            "largeur": 3.2,
            "routes": [v["p"] for v in voies], "voies": voies, "polys": polys,
            "approches": approches}).encode()
        self.etat = b"{}"
        self.vus, self.sortis, self.somme_att, self.somme_traj = {}, 0, 0.0, 0.0
        jum = self

        class Gestionnaire(BaseHTTPRequestHandler):
            def log_message(self, *a):
                pass

            def do_GET(self):
                if self.path.split("?")[0] == "/api/geo":
                    corps, type_ = jum.geo, "application/json"
                elif self.path.split("?")[0] == "/api/etat":
                    corps, type_ = jum.etat, "application/json"
                elif self.path.split("?")[0] == "/fond" and jum.fond:
                    with open(jum.fond, "rb") as f:
                        corps = f.read()
                    type_ = "image/png" if jum.fond.lower().endswith(".png") else "image/jpeg"
                else:
                    try:
                        with open(os.path.join(DOSSIER, "jumeau.html"), "rb") as f:
                            corps, type_ = f.read(), "text/html; charset=utf-8"
                    except OSError:
                        corps, type_ = b"jumeau.html introuvable", "text/plain"
                self.send_response(200)
                self.send_header("Content-Type", type_)
                self.send_header("Content-Length", str(len(corps)))
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                try:
                    self.wfile.write(corps)
                except OSError:
                    pass

        try:
            self.serveur = ThreadingHTTPServer(("0.0.0.0", port), Gestionnaire)
        except OSError:
            sys.exit("Le port %d est déjà utilisé. Essayez :  --port %d" % (port, port + 1))
        threading.Thread(target=self.serveur.serve_forever, daemon=True).start()
        self.port = port

    def adresses(self):
        try:
            s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            s.connect(("10.255.255.255", 1))
            lan = s.getsockname()[0]
            s.close()
        except OSError:
            lan = None
        return "http://localhost:%d" % self.port, ("http://%s:%d" % (lan, self.port)) if lan else None

    def publier(self, t, codes, mode, files, totaux, source, esp_etat, esp_ip):
        veh = []
        for v in traci.vehicle.getIDList():
            x, y = traci.vehicle.getPosition(v)
            veh.append([v, round(x, 2), round(y, 2), round(traci.vehicle.getAngle(v), 1),
                        round(traci.vehicle.getSpeed(v), 2)])
            dep = self.vus[v][1] if v in self.vus else t
            self.vus[v] = (traci.vehicle.getAccumulatedWaitingTime(v), dep)
        for v in traci.simulation.getArrivedIDList():
            att, dep = self.vus.pop(v, (0.0, t))
            self.sortis += 1
            self.somme_att += att
            self.somme_traj += t - dep
        n = self.sortis
        self.etat = json.dumps({
            "t": round(t, 1), "mode": mode, "codes": codes, "files": files, "totaux": totaux,
            "source": source, "esp": ({"ip": esp_ip, "connecte": esp_etat is not None,
                                        "mode": esp_etat["mode"] if esp_etat else None,
                                        "l": esp_etat["l"] if esp_etat else None} if esp_ip else None),
            "veh": veh,
            "stats": {"dans_reseau": len(veh), "sortis": n,
                      "attente_moy": round(self.somme_att / n, 1) if n else 0.0,
                      "trajet_moy": round(self.somme_traj / n, 1) if n else 0.0}}).encode()


# ----------------------------------------------------------------------------------------
def file_attente(axe):
    """Nombre de véhicules arrêtés (vitesse < 0,1 m/s) sur les routes qui arrivent à l'axe."""
    return sum(traci.edge.getLastStepHaltingNumber(e) for e in APPROCHES[axe])


def nb_vehicules(axe):
    """Nombre de véhicules présents (arrêtés ou non) sur les routes qui arrivent à l'axe."""
    return sum(traci.edge.getLastStepVehicleNumber(e) for e in APPROCHES[axe])


def stats_trajets(fichier):
    attentes, pertes, durees = [], [], []
    try:
        for t in ET.parse(fichier).getroot().iter("tripinfo"):
            attentes.append(float(t.get("waitingTime")))
            pertes.append(float(t.get("timeLoss")))
            durees.append(float(t.get("duration")))
    except (OSError, ET.ParseError):
        pass
    n = len(attentes)
    return {"arrives": n,
            "attente_moy": sum(attentes) / n if n else 0.0,
            "perte_moy": sum(pertes) / n if n else 0.0,
            "trajet_moy": sum(durees) / n if n else 0.0,
            "trajet_max": max(durees) if durees else 0.0}


LAMPES = {"r": 0, "y": 1, "g": 2, "o": 1}
COULEURS = [(255, 30, 30, 255), (255, 190, 0, 255), (0, 230, 80, 255)]
_dernier = {}


LAMPES_IDS = [("N", 0), ("S", 0), ("E", 1), ("W", 1)]   # feux dessinés du carrefour simple (carrefour.add.xml)


def creer_lampes():
    """Réseau réel : dessine un feu tricolore (boîtier + 3 lampes) à droite de chaque arrivée du carrefour."""
    global LAMPES_IDS
    if not reseau.REEL:
        return
    LAMPES_IDS = []
    for route, feu in reseau.TETES.items():
        voies = ["%s_%d" % (route, k) for k in range(traci.edge.getLaneNumber(route))]
        voie = next((v for v in voies if "passenger" in traci.lane.getAllowed(v) or not traci.lane.getAllowed(v)),
                    voies[0])                                  # voie de voitures la plus à droite (pas le trottoir)
        forme = traci.lane.getShape(voie)
        (x0, y0), (x1, y1) = forme[-2][:2], forme[-1][:2]
        d = max(1e-6, ((x1 - x0) ** 2 + (y1 - y0) ** 2) ** 0.5)
        dx, dy = (x1 - x0) / d, (y1 - y0) / d
        rx, ry = dy, -dx                                       # vers la droite du conducteur
        cx = x1 - dx * 2.5 + rx * (traci.lane.getWidth(voie) / 2 + 1.8)
        cy = y1 - dy * 2.5 + ry * (traci.lane.getWidth(voie) / 2 + 1.8)
        # boîtier orienté face au conducteur : axe long le long de la route
        coins = [(-0.7, -1.9), (0.7, -1.9), (0.7, 1.9), (-0.7, 1.9)]
        boite = [(cx + a * rx - b * dx, cy + a * ry - b * dy) for a, b in coins]
        traci.polygon.add("boitier_" + feu, boite, (26, 26, 26, 255), fill=True, layer=5)
        for j, decal in enumerate((1.2, 0.0, -1.2)):          # rouge le plus loin du carrefour, vert le plus près
            lx, ly = cx - dx * decal, cy - dy * decal
            disque = [(lx + 0.45 * math.cos(k * math.pi / 6), ly + 0.45 * math.sin(k * math.pi / 6)) for k in range(12)]
            traci.polygon.add("lampe_%s_%d" % (feu, j), disque, (58, 58, 58, 255), fill=True, layer=6)
        LAMPES_IDS.append((feu, reseau.AXE_ENTREE[route]))


def maj_lampes(etat, axe_du_lien):
    """Allume la bonne lampe des feux tricolores dessinés dans la vue SUMO."""
    for nom, axe in LAMPES_IDS:
        c = etat[reseau.lien_vehicule(axe_du_lien, axe)].lower()
        allumee = LAMPES.get(c, 0)
        if _dernier.get(nom) == (allumee, c):
            continue
        _dernier[nom] = (allumee, c)
        for j in range(3):
            traci.polygon.setColor("lampe_%s_%d" % (nom, j), COULEURS[j] if j == allumee else (58, 58, 58, 255))


def simuler(args, mode_local=None, esp=None, pilote=None, jumeau=None):
    """Lance SUMO. mode_local = 'auto', 'smart', 'aleatoire' ou 'dqn' (sans ESP32),
    sinon feux fournis par l'ESP32 (pilote = agent DQN qui choisit l'axe au vert)."""
    sortie = os.path.join(tempfile.gettempdir(), "tripinfo_%d.xml" % os.getpid())
    cmd = [checkBinary("sumo-gui" if args.gui else "sumo"), "-c", CFG,
           "--step-length", str(PAS), "--scale", str(args.scale), "--seed", str(args.seed),
           "--tripinfo-output", sortie, "--duration-log.disable", "true"]
    if args.gui:
        cmd += ["--start", "true", "--quit-on-end", "true"]
        if reseau.ADDITIONNELS:
            cmd += ["--additional-files", ",".join(reseau.ADDITIONNELS)]
        if reseau.VUE:
            cmd += ["--gui-settings-file", reseau.VUE]
    traci.start(cmd)
    if args.gui:
        creer_lampes()

    # Quel feu de SUMO appartient à quel axe ? On le lit dans le réseau.
    axe_du_lien = reseau.axes_des_liens(traci.trafficlight.getControlledLinks(TLS))
    n_liens = len(axe_du_lien)

    controleur = creer_controleur(mode_local, args) if mode_local else None
    t0 = time.time()
    dernier_affichage = -99.0
    try:
        while traci.simulation.getTime() < args.duree:
            t = traci.simulation.getTime()
            files = [file_attente(0), file_attente(1)]

            if controleur:
                codes, mode = controleur.codes(t, files, [nb_vehicules(0), nb_vehicules(1)]), "local-" + mode_local
            else:
                esp.a_envoyer = [min(30, f) for f in files]
                etat = esp.etat
                if pilote and etat and etat.get("mode") == "dqn":   # mode DQN choisi dans l'interface
                    axe = pilote.pas(t, files, [nb_vehicules(0), nb_vehicules(1)])[1]
                    if axe is not None:
                        esp.axe_voulu = axe
                codes, mode = (etat["l"], etat["mode"]) if etat else ([0, 0], "stop")

            if mode == "night":
                etat_sumo = "o" * n_liens                      # feux éteints clignotants : priorité à droite
            elif mode == "stop":
                etat_sumo = "r" * n_liens
            else:
                etat_sumo = reseau.etat_feux(codes, axe_du_lien)
            traci.trafficlight.setRedYellowGreenState(TLS, etat_sumo)
            if args.gui:
                maj_lampes(etat_sumo, axe_du_lien)

            traci.simulationStep()

            if jumeau:
                source = ("ESP32 réel" + (" + agent DQN" if pilote else "")) if esp else "Simulation seule (" + mode_local + ")"
                jumeau.publier(traci.simulation.getTime(), codes, mode, files, [nb_vehicules(0), nb_vehicules(1)], source,
                               esp.etat if esp else None, args.esp if esp else None)

            if t - dernier_affichage >= 5 and not getattr(args, 'silence', False):
                dernier_affichage = t
                lien = "" if controleur else (" | ESP32 connecté" if esp.etat else " | ESP32 INJOIGNABLE (feux au rouge)")
                print("t=%4.0fs  mode %-12s  axe1: %-6s  axe2: %-6s  en attente: axe1=%2d axe2=%2d%s" % (
                    t, mode, "RYG?"[codes[0]] if mode not in ("night", "stop") else mode[:5],
                    "RYG?"[codes[1]] if mode not in ("night", "stop") else mode[:5], files[0], files[1], lien))

            if args.vitesse > 0:                               # simulation en temps réel
                retard = t0 + (traci.simulation.getTime() / args.vitesse) - time.time()
                if retard > 0:
                    time.sleep(retard)
    except traci.exceptions.FatalTraCIError:
        print("La fenêtre SUMO a été fermée.")
    finally:
        try:
            traci.close()
        except Exception:
            pass
    return stats_trajets(sortie)


def afficher(titre, s):
    print("  %-22s %3d véhicules | attente moy. %5.1f s | trajet moy. %5.1f s | trajet max %5.1f s" % (
        titre, s["arrives"], s["attente_moy"], s["trajet_moy"], s["trajet_max"]))


def comparer(args):
    """Même trafic, mêmes graines, quatre façons de commander les feux. Résultats aussi en CSV."""
    methodes = [("auto", "Automatique"), ("smart", "Intelligent (règle)"), ("aleatoire", "Aléatoire")]
    if os.path.exists(args.modele):
        methodes.append(("dqn", "DQN (apprentissage)"))
    else:
        print("(Pas de modèle DQN : lancez d'abord  python dqn_feux.py)")
    graines = [args.seed + i for i in range(args.graines)]
    print("Comparaison : %.0f s de trafic simulé, trafic x%.1f, graines %s" % (args.duree, args.scale, graines))
    lignes, moyennes = [], {}
    for m, nom in methodes:
        res = []
        for g in graines:
            a = argparse.Namespace(**vars(args))
            a.seed, a.silence = g, True
            s = simuler(a, mode_local=m)
            res.append(s)
            lignes.append([nom, g, s["arrives"], round(s["attente_moy"], 2), round(s["perte_moy"], 2),
                           round(s["trajet_moy"], 2), round(s["trajet_max"], 2)])
        moyennes[m] = {k: sum(r[k] for r in res) / len(res) for k in res[0]}
        moyennes[m]["trajet_max"] = max(r["trajet_max"] for r in res)
    print("\nRésultats (moyenne sur %d essai(s)) :" % len(graines))
    for m, nom in methodes:
        afficher(nom, moyennes[m])
    base = moyennes["auto"]["attente_moy"]
    if base > 0:
        print("\nAttente moyenne par rapport au mode Automatique :")
        for m, nom in methodes[1:]:
            print("  %-22s %+.0f %%" % (nom, (moyennes[m]["attente_moy"] - base) / base * 100))
    fichier = os.path.join(DOSSIER, "resultats_comparaison.csv")
    with open(fichier, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["methode", "graine", "vehicules", "attente_moy_s", "temps_perdu_moy_s",
                    "trajet_moy_s", "trajet_max_s"])
        w.writerows(lignes)
    print("\nDétail enregistré dans", fichier)


def main():
    p = argparse.ArgumentParser(description="Carrefour SUMO piloté par l'ESP32",
                                formatter_class=argparse.RawDescriptionHelpFormatter, epilog=__doc__)
    g = p.add_mutually_exclusive_group(required=True)
    g.add_argument("--esp", metavar="IP", help="adresse de l'ESP32, par exemple 192.168.1.113")
    g.add_argument("--local", choices=["auto", "smart", "aleatoire", "dqn"], help="SUMO seul, sans carte")
    g.add_argument("--comparer", action="store_true", help="compare les modes (sans carte)")
    p.add_argument("--mode", default="garder", choices=["garder", "auto", "smart", "manual", "night", "stop", "dqn"],
                   help="mode imposé à l'ESP32 au départ (défaut : garder = l'interface décide)")
    p.add_argument("--dqn", action="store_true",
                   help="avec --esp : l'agent DQN choisit l'axe au vert, l'ESP32 allume les feux")
    p.add_argument("--modele", default=os.path.join(DOSSIER, "dqn_modele.npz"),
                   help="fichier du modèle DQN (défaut : dqn_modele.npz)")
    p.add_argument("--graines", type=int, default=1, help="avec --comparer : nombre d'essais (défaut : 1)")
    p.add_argument("--gui", action="store_true", help="ouvre la fenêtre graphique SUMO")
    p.add_argument("--web", action="store_true",
                   help="jumeau numérique : page web en direct (voitures de SUMO + feux de l'ESP32)")
    p.add_argument("--port", type=int, default=8000, help="port de la page --web (défaut : 8000)")
    p.add_argument("--fond", metavar="IMAGE", help="photo aérienne du vrai carrefour (jpg ou png) pour la page --web")
    p.add_argument("--fond-largeur", type=float, default=56.5,
                   help="largeur réelle de la photo en mètres (défaut : 56.5, photo d'El Jadida)")
    p.add_argument("--duree", type=float, default=None,
                   help="durée simulée en secondes (défaut : 900, ou 3600 avec --web)")
    p.add_argument("--scale", type=float, default=1.0, help="multiplie le trafic (défaut : 1.0)")
    p.add_argument("--seed", type=int, default=42, help="graine aléatoire (même trafic à chaque fois)")
    p.add_argument("--vitesse", type=float, default=None,
                   help="1 = temps réel, 2 = deux fois plus vite, 0 = le plus vite possible")
    args = p.parse_args()

    if args.duree is None:
        args.duree = 3600.0 if args.web else 900.0
    if args.vitesse is None:
        args.vitesse = 1.0 if (args.esp or args.gui or args.web) else 0.0
    if args.esp and args.vitesse != 1.0:
        print("L'ESP32 fonctionne en temps réel : vitesse forcée à 1.")
        args.vitesse = 1.0

    if args.comparer:
        comparer(args)
        return

    jumeau, url_jumeau = None, None
    if args.web or args.esp:                           # avec l'ESP32, SUMO s'affiche dans l'interface de la carte
        jumeau = Jumeau(args.port, args.fond, args.fond_largeur)
        local, lan = jumeau.adresses()
        url_jumeau = lan or local
        print("Jumeau numérique en direct : %s" % local + ("   (autre appareil du même Wi-Fi : %s)" % lan if lan else ""))
        if args.web:
            try:
                webbrowser.open(local)
            except Exception:
                pass

    if args.esp:
        pilote = None
        if args.dqn:
            args.mode = "dqn"
        if os.path.exists(args.modele):                # l'agent est prêt : on l'active depuis le bouton DQN de l'interface
            import dqn_feux
            pilote = dqn_feux.pilote_dqn(args.modele)
        elif args.mode == "dqn":
            sys.exit("Modèle DQN introuvable (%s). Entraînez-le d'abord :  python dqn_feux.py" % args.modele)
        esp = Esp32(args.esp, args.mode, url_jumeau)
        print("Connexion à l'ESP32 (%s)... Ctrl+C pour arrêter." % args.esp)
        try:
            s = simuler(args, esp=esp, pilote=pilote, jumeau=jumeau)
        except KeyboardInterrupt:
            s = {"arrives": 0, "attente_moy": 0, "perte_moy": 0, "trajet_moy": 0, "trajet_max": 0}
        esp.fermer()
    else:
        s = simuler(args, mode_local=args.local, jumeau=jumeau)
    print("\nRésultat :")
    afficher("Mode " + ("interface" if args.mode == "garder" else args.mode) if args.esp else "Mode " + args.local, s)


if __name__ == "__main__":
    main()
