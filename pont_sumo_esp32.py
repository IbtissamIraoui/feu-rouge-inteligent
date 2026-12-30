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
  python pont_sumo_esp32.py --web                            # sans carte : ESP32 virtuel + SUMO, interface dans le navigateur
  python pont_sumo_esp32.py --comparer                       # compare Automatique, Intelligent, Aléatoire, DQN
  python pont_sumo_esp32.py --mqtt 192.168.1.20 --gui        # même chose que --esp, mais par un courtier MQTT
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
from concurrent.futures import ProcessPoolExecutor
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import xml.etree.ElementTree as ET

try:
    from simulateur import ErreurSumo, traci
    from sumolib import checkBinary
except ImportError:
    sys.exit("SUMO n'est pas installé pour Python. Tapez :  pip install eclipse-sumo traci sumolib")

import feux
import reseau                                       # réseau actif : réel (OpenStreetMap) ou simple

DOSSIER = os.path.dirname(os.path.abspath(__file__))
CFG = reseau.CFG
TLS = reseau.TLS                                    # identifiant des feux dans SUMO
APPROCHES = reseau.APPROCHES                        # routes où l'on compte les voitures, par axe
PAS = 0.1                                           # durée d'un pas de simulation (s)
ESP_TOLERANCE = 6.0                                 # secondes sans réponse avant de déclarer l'ESP32 injoignable
LETTRE = {0: "r", 1: "y", 2: "G", 3: "r"}           # code ESP32 -> lettre SUMO (rouge, orange, vert)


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
        with urllib.request.urlopen(self.base + chemin, timeout=3) as r:
            return r.read().decode()

    def _boucle(self):
        derniere_reponse = 0.0
        while not self._arret:
            try:
                self.etat = json.loads(self._get("/api/status"))
                derniere_reponse = time.time()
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
                # Wi-Fi lent (partage de connexion) : on garde le dernier état connu quelques secondes
                # avant de déclarer l'ESP32 injoignable (feux de SUMO au rouge).
                if time.time() - derniere_reponse > ESP_TOLERANCE:
                    self.etat = None
            time.sleep(0.3)

    def fermer(self):
        self._arret = True
        try:
            self._get("/api/sumo?on=0")
        except Exception:
            pass


class Esp32Mqtt:
    """Même rôle que Esp32, mais par un courtier MQTT (Mosquitto...) au lieu de requêtes HTTP.
    L'ESP32 publie son état sur carrefour/etat ; le pont publie sur carrefour/cmd/... (voir le firmware)."""

    def __init__(self, courtier, mode, url_jumeau=None):
        try:
            import paho.mqtt.client as mqtt
        except ImportError:
            sys.exit("Module manquant : paho-mqtt. Tapez :  pip install paho-mqtt")
        hote, _, port = courtier.strip().split("://")[-1].partition(":")
        self.url_jumeau, self.mode_voulu = url_jumeau, mode
        self.etat, self.a_envoyer, self.axe_voulu = None, [0, 0], None
        self._t_etat = 0.0
        self._envoye, self._t_envoi = None, 0.0
        self._axe_envoye, self._t_axe = None, 0.0
        self._init_fait, self._arret = False, False
        self.stats = None                              # statistiques SUMO publiées sur carrefour/sumo/stats
        self.client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="pont-sumo-%d" % os.getpid())
        self.client.on_connect = lambda c, u, f, rc, p=None: c.subscribe("carrefour/etat")
        self.client.on_message = self._recu
        self.client.will_set("carrefour/sumo/dispo", "hors ligne", retain=True)
        try:
            self.client.connect(hote, int(port or 1883), keepalive=10)
        except OSError as e:
            sys.exit("Courtier MQTT injoignable (%s) : %s" % (courtier, e))
        self.client.loop_start()
        self.client.publish("carrefour/sumo/dispo", "en ligne", retain=True)
        threading.Thread(target=self._boucle, daemon=True).start()

    def _recu(self, client, userdata, msg):
        try:
            self.etat, self._t_etat = json.loads(msg.payload.decode()), time.time()
        except ValueError:
            pass

    def _pub(self, sujet, valeur, retenu=False):
        self.client.publish(sujet, valeur, qos=0, retain=retenu)

    def _boucle(self):
        while not self._arret:
            if self.etat is not None and time.time() - self._t_etat > 3:
                self.etat = None                               # plus de nouvelles de l'ESP32 : feux au rouge
            self._pub("carrefour/cmd/sumo", "1" + ("|" + self.url_jumeau if self.url_jumeau else ""))
            if not self._init_fait and self.etat is not None:
                self._pub("carrefour/cmd/sim", "0")
                if self.mode_voulu != "garder":
                    self._pub("carrefour/cmd/mode", self.mode_voulu)
                self._init_fait = True
            if self.axe_voulu is not None and (self.axe_voulu != self._axe_envoye or time.time() - self._t_axe > 2):
                self._pub("carrefour/cmd/manuel", str(self.axe_voulu))
                self._axe_envoye, self._t_axe = self.axe_voulu, time.time()
            n = "%d,%d" % (int(self.a_envoyer[0]), int(self.a_envoyer[1]))
            if n != self._envoye or time.time() - self._t_envoi > 2:
                self._pub("carrefour/cmd/trafic", n)
                self._envoye, self._t_envoi = n, time.time()
            if self.stats:
                self._pub("carrefour/sumo/stats", json.dumps(self.stats))
            time.sleep(0.3)

    def fermer(self):
        self._arret = True
        self._pub("carrefour/cmd/sumo", "0")
        self._pub("carrefour/sumo/dispo", "hors ligne", retenu=True)
        time.sleep(0.2)
        self.client.loop_stop()
        self.client.disconnect()


# ----------------------------------------------------------------------------------------
# Même logique de feux que l'ESP32, pour tester SUMO sans carte (--local, --comparer)
# ----------------------------------------------------------------------------------------
class ControleurLocal:
    """La logique de l'ESP32 (feux.py) en mode Automatique ou Intelligent, avec l'heure en secondes."""

    def __init__(self, mode, vert=None):
        self.feux = feux.Carrefour(0, mode)
        if vert:
            self.feux.regler(vert, 0, 0)
        self.feux.demarrer_au_vert(0, 0)

    def codes(self, t, files):
        ms = round(t * 1000)
        self.feux.signal_sumo(True, ms)                # les voitures partent dans SUMO, pas dans le compteur
        for axe in (0, 1):
            self.feux.trafic(axe, files[axe])
        self.feux.mettre_a_jour(ms)
        return list(self.feux.etat)


class ControleurPilote:
    """Pour --local aleatoire / dqn : un pilote (dqn_feux.Pilote) qui choisit l'axe au vert."""

    def __init__(self, pilote):
        self.pilote = pilote

    def codes(self, t, files):
        return self.pilote.pas(t)[0]


def creer_controleur(nom, args):
    if nom in ("auto", "smart"):
        return ControleurLocal(nom, args.vert if nom == "auto" else None)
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


def utm_vers_lonlat(x, y, zone, nord=True):
    """UTM (WGS84) -> (lon, lat) en degrés, formules classiques (précision centimétrique). Évite de dépendre de pyproj."""
    a, f, k0 = 6378137.0, 1 / 298.257223563, 0.9996
    e2 = f * (2 - f)
    ep2 = e2 / (1 - e2)
    x -= 500000.0
    if not nord:
        y -= 10000000.0
    m = y / k0
    mu = m / (a * (1 - e2 / 4 - 3 * e2 ** 2 / 64 - 5 * e2 ** 3 / 256))
    e1 = (1 - math.sqrt(1 - e2)) / (1 + math.sqrt(1 - e2))
    p1 = (mu + (3 * e1 / 2 - 27 * e1 ** 3 / 32) * math.sin(2 * mu) + (21 * e1 ** 2 / 16 - 55 * e1 ** 4 / 32) * math.sin(4 * mu)
          + (151 * e1 ** 3 / 96) * math.sin(6 * mu) + (1097 * e1 ** 4 / 512) * math.sin(8 * mu))
    c1, t1 = ep2 * math.cos(p1) ** 2, math.tan(p1) ** 2
    n1 = a / math.sqrt(1 - e2 * math.sin(p1) ** 2)
    r1 = a * (1 - e2) / (1 - e2 * math.sin(p1) ** 2) ** 1.5
    d = x / (n1 * k0)
    lat = p1 - (n1 * math.tan(p1) / r1) * (d ** 2 / 2 - (5 + 3 * t1 + 10 * c1 - 4 * c1 ** 2 - 9 * ep2) * d ** 4 / 24
                                          + (61 + 90 * t1 + 298 * c1 + 45 * t1 ** 2 - 252 * ep2 - 3 * c1 ** 2) * d ** 6 / 720)
    lon = (d - (1 + 2 * t1 + c1) * d ** 3 / 6 + (5 - 2 * c1 + 28 * t1 - 3 * c1 ** 2 + 8 * ep2 + 24 * t1 ** 2) * d ** 5 / 120) / math.cos(p1)
    return math.degrees(lon) + (zone - 1) * 6 - 180 + 3, math.degrees(lat)


def geo_reference(net_file, cx, cy):
    """Relie les mètres SUMO aux coordonnées GPS autour du carrefour, pour la vue satellite.
    Retourne lon/lat du centre et la matrice (degrés par mètre) ; None si le réseau n'est pas géoréférencé."""
    import re
    tete = open(net_file, encoding="utf-8").read(3000)
    loc = re.search(r'netOffset="([^"]+)".*?projParameter="([^"]+)"', tete, re.S)
    if not loc or "+proj=utm" not in loc.group(2):
        return None
    ox, oy = (float(v) for v in loc.group(1).split(","))
    zone = int(re.search(r"\+zone=(\d+)", loc.group(2)).group(1))
    nord = "+south" not in loc.group(2)
    ll = lambda x, y: utm_vers_lonlat(x - ox, y - oy, zone, nord)
    lon0, lat0 = ll(cx, cy)
    (lx1, ly1), (lx2, ly2) = ll(cx + 100, cy), ll(cx, cy + 100)
    return {"lon": lon0, "lat": lat0,
            "m": [(lx1 - lon0) / 100, (lx2 - lon0) / 100, (ly1 - lat0) / 100, (ly2 - lat0) / 100]}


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
        # routes où l'on affiche la circulation en direct (vert = fluide ... rouge foncé = bouché), et noms des rues
        self.aretes = []
        aretes, noms = [], {}
        for e in net.getEdges(withInternal=False):
            vv = [v for v in e.getLanes() if v.allows("passenger")]
            if not vv or not proche(vv[0].getShape()):
                continue
            milieu = vv[len(vv) // 2].getShape()
            aretes.append({"id": e.getID(), "w": round(sum(v.getWidth() for v in vv), 1),
                           "p": [[round(q[0], 1), round(q[1], 1)] for q in milieu]})
            self.aretes.append((e.getID(), max(v.getSpeed() for v in vv)))
            if e.getName():
                noms.setdefault(e.getName(), []).append([[round(q[0], 1), round(q[1], 1)] for q in milieu])
        self.trafic, self.t_trafic = {}, -99.0
        self.geo = json.dumps({
            "reel": reseau.REEL, "nom": reseau.NOM, "centre": [cx, cy],
            "fond": {"present": bool(fond), "largeur": fond_largeur,
                     "rotation": (reseau.FOND or {}).get("rotation", 0)},
            "noeuds": {n.getID(): list(n.getCoord()) for n in net.getNodes()} if not reseau.REEL else {},
            "jonction": [list(q[:2]) for q in tls_noeud[0].getShape()] if tls_noeud else [],
            "jonctions": jonctions,
            "largeur": 3.2,
            "routes": [v["p"] for v in voies], "voies": voies, "polys": polys,
            "approches": approches, "aretes": aretes,
            "rues": [{"nom": n, "t": formes} for n, formes in noms.items()],
            "geo": geo_reference(reseau.NET, cx, cy)}).encode()
        self.etat = self.resume = b"{}"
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
                elif self.path.split("?")[0] == "/api/resume":            # sans les véhicules : pour le tableau de bord
                    corps, type_ = jum.resume, "application/json"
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
                self.send_header("Access-Control-Allow-Origin", "*")   # la page de l'ESP32 lit /api/etat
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

    def publier(self, t, codes, mode, files, totaux, source, esp_etat, esp_ip, dqn=None):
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
        if t - self.t_trafic >= 1.0:                   # circulation : vitesse moyenne / vitesse permise, chaque seconde
            self.t_trafic, self.trafic = t, {}
            for e, vmax in self.aretes:
                if traci.edge.getLastStepVehicleNumber(e):
                    self.trafic[e] = round(min(1.0, traci.edge.getLastStepMeanSpeed(e) / max(vmax, 0.1)), 2)
        resume = {
            "t": round(t, 1), "mode": mode, "trafic": self.trafic, "codes": codes, "files": files, "totaux": totaux,
            "source": source, "esp": ({"ip": esp_ip, "connecte": esp_etat is not None,
                                        "mode": esp_etat["mode"] if esp_etat else None,
                                        "l": esp_etat["l"] if esp_etat else None} if esp_ip else None),
            "dqn": dqn, "stats": self.statistiques(t, len(veh))}
        self.resume = json.dumps(resume).encode()
        resume["veh"] = veh
        self.etat = json.dumps(resume).encode()

    def statistiques(self, t, dans_reseau):
        n = self.sortis
        return {"t": round(t, 1), "dans_reseau": dans_reseau, "sortis": n,
                "attente_moy": round(self.somme_att / n, 1) if n else 0.0,
                "trajet_moy": round(self.somme_traj / n, 1) if n else 0.0}


# ----------------------------------------------------------------------------------------
def file_attente(axe):
    """Nombre de véhicules arrêtés (vitesse < 0,1 m/s) sur les routes qui arrivent à l'axe."""
    return sum(traci.edge.getLastStepHaltingNumber(e) for e in APPROCHES[axe])


def nb_vehicules(axe):
    """Nombre de véhicules présents (arrêtés ou non) sur les routes qui arrivent à l'axe."""
    return sum(traci.edge.getLastStepVehicleNumber(e) for e in APPROCHES[axe])


def stats_trajets(fichier, non_entres):
    """Statistiques sur TOUTES les voitures parties, y compris celles qui sont encore bloquées à la fin.
    Ne compter que les voitures arrivées cacherait un carrefour bloqué : les voitures coincées n'y figureraient pas.
    L'attente comprend le retard à l'entrée du réseau, quand la file est trop longue pour laisser entrer la voiture."""
    trajets = [t for t in ET.parse(fichier).getroot().iter("tripinfo")]
    attentes = [float(t.get("waitingTime")) + float(t.get("departDelay")) for t in trajets]
    arrives = [t for t in trajets if float(t.get("arrival")) >= 0]
    n = max(1, len(trajets))
    return {"arrives": len(arrives), "en_route": len(trajets) - len(arrives), "non_entres": non_entres,
            "attente_moy": sum(attentes) / n, "attente_max": max(attentes, default=0.0),
            "perte_moy": sum(float(t.get("timeLoss")) + float(t.get("departDelay")) for t in trajets) / n}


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
           "--tripinfo-output", sortie, "--tripinfo-output.write-unfinished", "true",
           "--duration-log.disable", "true"]
    if args.gui:
        cmd += ["--start", "true", "--quit-on-end", "true"]
        satellite = reseau.REEL and os.path.exists(os.path.join(DOSSIER, "reel", "satellite.jpg"))
        if reseau.ADDITIONNELS or satellite:
            # avec le fond satellite (python satellite_sumo.py), on n'affiche plus les bâtiments dessinés d'OSM :
            # la photo les montre déjà
            fichiers = list(reseau.ADDITIONNELS) or [os.path.join(DOSSIER, "reel", "vide.add.xml")]
            cmd += ["--additional-files", ",".join(fichiers)]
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
    dernier_affichage, non_entres = -99.0, 0
    try:
        while traci.simulation.getTime() < args.duree:
            t = traci.simulation.getTime()
            files = [file_attente(0), file_attente(1)]

            if controleur:
                codes, mode = controleur.codes(t, files), "local-" + mode_local
            else:
                esp.a_envoyer = [min(30, f) for f in files]
                etat = esp.etat
                if pilote and etat and etat.get("mode") == "dqn":   # mode DQN choisi dans l'interface
                    axe = pilote.pas(t, etat["l"])[1]
                    if axe is not None:
                        esp.axe_voulu = axe
                codes, mode = (etat["l"], etat["mode"]) if etat else ([0, 0], "stop")

            if codes in ([1, 1], [3, 3]):
                etat_sumo = "o" * n_liens                      # clignotant de nuit : priorité à droite
            else:                                              # Stop et Nuit passent d'abord par l'orange et le rouge
                etat_sumo = reseau.etat_feux(codes, axe_du_lien)
            traci.trafficlight.setRedYellowGreenState(TLS, etat_sumo)
            if args.gui:
                maj_lampes(etat_sumo, axe_du_lien)

            traci.simulationStep()

            if jumeau:
                source = ("ESP32 réel" + (" (MQTT)" if args.mqtt else "") + (" + agent DQN" if pilote else "")) \
                    if esp else "Simulation seule (" + mode_local + ")"
                p = pilote or (controleur.pilote if isinstance(controleur, ControleurPilote) else None)
                dqn = p.derniere if (p and p.reseau_q and (mode in ("dqn", "local-dqn"))) else None
                jumeau.publier(traci.simulation.getTime(), codes, mode, files, [nb_vehicules(0), nb_vehicules(1)], source,
                               esp.etat if esp else None, (args.esp or args.mqtt) if esp else None, dqn)
                if isinstance(esp, Esp32Mqtt):
                    esp.stats = jumeau.statistiques(traci.simulation.getTime(), traci.vehicle.getIDCount())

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
        non_entres = len(traci.simulation.getPendingVehicles())
    except ErreurSumo:
        print("La fenêtre SUMO a été fermée.")
    finally:
        try:
            traci.close()
        except Exception:
            pass
    try:
        return stats_trajets(sortie, non_entres)
    finally:
        os.remove(sortie)


def afficher(titre, s):
    print("  %-22s %4.0f arrivés | %3.0f pas encore | attente moy. %5.1f s | attente max %5.0f s" % (
        titre, s["arrives"], s["en_route"] + s["non_entres"], s["attente_moy"], s["attente_max"]))


# quantiles de Student à 95 %, pour 1 à 30 degrés de liberté
STUDENT = [12.71, 4.30, 3.18, 2.78, 2.57, 2.45, 2.36, 2.31, 2.26, 2.23, 2.20, 2.18, 2.16, 2.14, 2.13,
           2.12, 2.11, 2.10, 2.09, 2.09, 2.08, 2.07, 2.07, 2.06, 2.06, 2.06, 2.05, 2.05, 2.05, 2.04]


def ecart_moyen(a, b):
    """(moyenne de a - b, marge à 95 %) sur les mêmes graines. Marge None avec un seul essai."""
    d = [x - y for x, y in zip(a, b)]
    m = sum(d) / len(d)
    if len(d) < 2:
        return m, None
    ecart_type = math.sqrt(sum((x - m) ** 2 for x in d) / (len(d) - 1))
    return m, STUDENT[min(len(d) - 1, 30) - 1] * ecart_type / math.sqrt(len(d))


def essai(tache):
    """Un essai, dans son propre processus."""
    mode, graine, options = tache
    a = argparse.Namespace(**options)
    a.seed, a.silence = graine, True
    return simuler(a, mode_local=mode)


COLONNES = ["arrives", "en_route", "non_entres", "attente_moy", "attente_max", "perte_moy"]


def comparer(args):
    """Même trafic, mêmes graines, quatre façons de commander les feux. Résultats aussi en CSV."""
    methodes = [("auto", "Automatique"), ("smart", "Intelligent (règle)"), ("aleatoire", "Aléatoire")]
    if os.path.exists(args.modele):
        methodes.append(("dqn", "DQN (apprentissage)"))
    else:
        print("(Pas de modèle DQN : lancez d'abord  python dqn_feux.py)")
    graines = [args.seed + i for i in range(args.graines)]
    print("Comparaison : %.0f s de trafic simulé, trafic x%.1f, graines %s" % (args.duree, args.scale, graines))
    taches = [(m, g, vars(args)) for m, _ in methodes for g in graines]
    with ProcessPoolExecutor(min(len(taches), max(1, (os.cpu_count() or 2) - 2))) as p:
        resultats = list(p.map(essai, taches))
    par_mode = {m: [r for t, r in zip(taches, resultats) if t[0] == m] for m, _ in methodes}

    print("\nRésultats sur %d essai(s), toutes les voitures comptées :" % len(graines))
    for m, nom in methodes:
        res = par_mode[m]
        moyenne = {k: sum(r[k] for r in res) / len(res) for k in COLONNES}
        moyenne["attente_max"] = max(r["attente_max"] for r in res)
        afficher(nom, moyenne)
    print("\nÉcart d'attente moyenne, essai par essai (négatif = mieux) :")
    attentes = {m: [r["attente_moy"] for r in res] for m, res in par_mode.items()}
    for m, ref in [(m, "auto") for m, _ in methodes[1:]] + ([("dqn", "smart")] if "dqn" in attentes else []):
        ecart, marge = ecart_moyen(attentes[m], attentes[ref])
        noms = dict(methodes)
        print("  %-22s contre %-20s %+6.1f s %s" % (noms[m], noms[ref], ecart, "" if marge is None else
              "± %.1f  (%s)" % (marge, "écart net" if abs(ecart) > marge else "écart non prouvé")))
    with open(args.sortie, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["methode", "graine", *COLONNES])
        for (m, g, _), r in zip(taches, resultats):
            w.writerow([dict(methodes)[m], g, *(round(r[k], 2) for k in COLONNES)])
    print("\nDétail enregistré dans", args.sortie)


def main():
    p = argparse.ArgumentParser(description="Carrefour SUMO piloté par l'ESP32",
                                formatter_class=argparse.RawDescriptionHelpFormatter, epilog=__doc__)
    g = p.add_mutually_exclusive_group()
    g.add_argument("--esp", metavar="IP", help="adresse de l'ESP32, par exemple 192.168.1.113")
    g.add_argument("--mqtt", metavar="COURTIER",
                   help="comme --esp, mais par un courtier MQTT, par exemple 192.168.1.20 ou 192.168.1.20:1883")
    g.add_argument("--local", choices=["auto", "smart", "aleatoire", "dqn"], help="SUMO seul, sans carte")
    g.add_argument("--comparer", action="store_true", help="compare les modes (sans carte)")
    p.add_argument("--mode", default="garder", choices=["garder", "auto", "smart", "manual", "night", "stop", "dqn"],
                   help="mode imposé à l'ESP32 au départ (défaut : garder = l'interface décide)")
    p.add_argument("--dqn", action="store_true",
                   help="avec --esp : l'agent DQN choisit l'axe au vert, l'ESP32 allume les feux")
    p.add_argument("--modele", default=os.path.join(DOSSIER, "dqn_modele.npz"),
                   help="fichier du modèle DQN (défaut : dqn_modele.npz)")
    p.add_argument("--graines", type=int, default=10, help="avec --comparer : nombre d'essais (défaut : 10)")
    p.add_argument("--sortie", default=os.path.join(DOSSIER, "resultats_comparaison.csv"),
                   help="avec --comparer : fichier CSV du détail")
    p.add_argument("--vert", type=int, default=None, help="durée du vert du mode Automatique, en secondes")
    p.add_argument("--gui", action="store_true", help="ouvre la fenêtre graphique SUMO")
    p.add_argument("--web", action="store_true",
                   help="ouvre l'interface dans le navigateur ; sans --esp ni --mqtt, un ESP32 virtuel remplace la carte")
    p.add_argument("--port", type=int, default=8000,
                   help="port de l'interface de l'ESP32 virtuel (défaut : 8000) ; la carte SUMO utilise le port suivant")
    p.add_argument("--fond", metavar="IMAGE", help="photo aérienne du vrai carrefour (jpg ou png) pour la page --web")
    p.add_argument("--fond-largeur", type=float, default=56.5,
                   help="largeur réelle de la photo en mètres (défaut : 56.5, photo d'El Jadida)")
    p.add_argument("--duree", type=float, default=None,
                   help="durée simulée en secondes (défaut : 900, 1800 avec --comparer, 3600 avec --web)")
    p.add_argument("--scale", type=float, default=1.0, help="multiplie le trafic (défaut : 1.0)")
    p.add_argument("--seed", type=int, default=42, help="graine aléatoire (même trafic à chaque fois)")
    p.add_argument("--vitesse", type=float, default=None,
                   help="1 = temps réel, 2 = deux fois plus vite, 0 = le plus vite possible")
    args = p.parse_args()
    if not (args.esp or args.mqtt or args.local or args.comparer or args.web):
        p.error("choisir --esp, --mqtt, --web, --local ou --comparer")

    # Interface unique : la page de l'ESP32. Sans carte, --web lance un ESP32 virtuel (esp32_simule.py) qui sert
    # exactement la même page, et SUMO s'y connecte comme à une vraie carte.
    interface = None
    if args.web and not (args.esp or args.mqtt):
        import esp32_simule
        esp32_simule.demarrer(args.port, hote="0.0.0.0")
        if args.local and args.mode == "garder":                 # --local smart --web : mode de départ
            args.mode = {"aleatoire": "smart"}.get(args.local, args.local)
        args.esp, args.local = "127.0.0.1:%d" % args.port, None
        interface = "http://localhost:%d" % args.port
        print("ESP32 virtuel : interface sur %s" % interface)
    elif args.web and args.esp:
        interface = "http://" + args.esp.split("://")[-1].rstrip("/")

    if args.duree is None:
        args.duree = 3600.0 if args.web else 1800.0 if args.comparer else 900.0
    if args.vitesse is None:
        args.vitesse = 1.0 if (args.esp or args.mqtt or args.gui or args.web) else 0.0
    if (args.esp or args.mqtt) and args.vitesse != 1.0:
        print("L'ESP32 fonctionne en temps réel : vitesse forcée à 1.")
        args.vitesse = 1.0

    if args.comparer:
        comparer(args)
        return

    jumeau, url_jumeau = None, None
    if args.esp or args.mqtt:                          # la carte SUMO s'affiche dans l'interface de l'ESP32
        jumeau = Jumeau(args.port + 1 if interface and "localhost" in interface else args.port,
                        args.fond, args.fond_largeur)
        local, lan = jumeau.adresses()
        url_jumeau = lan or local
        print("Carte SUMO en direct (affichée dans l'interface de l'ESP32) : %s" % local)
        if interface:
            print("Interface : %s" % interface + ("   (autre appareil du même Wi-Fi : http://%s:%d)" % (
                lan.split("//")[1].split(":")[0], args.port) if lan and "localhost" in interface else ""))
            try:
                webbrowser.open(interface)
            except Exception:
                pass

    if args.esp or args.mqtt:
        pilote = None
        if args.dqn:
            args.mode = "dqn"
        if os.path.exists(args.modele):                # l'agent est prêt : on l'active depuis le bouton DQN de l'interface
            import dqn_feux
            pilote = dqn_feux.pilote_dqn(args.modele)
        elif args.mode == "dqn":
            sys.exit("Modèle DQN introuvable (%s). Entraînez-le d'abord :  python dqn_feux.py" % args.modele)
        if args.mqtt:
            esp = Esp32Mqtt(args.mqtt, args.mode, url_jumeau)
            print("Connexion à l'ESP32 par le courtier MQTT %s... Ctrl+C pour arrêter." % args.mqtt)
        else:
            esp = Esp32(args.esp, args.mode, url_jumeau)
            print("Connexion à l'ESP32 (%s)... Ctrl+C pour arrêter." % args.esp)
        try:
            s = simuler(args, esp=esp, pilote=pilote, jumeau=jumeau)
        except KeyboardInterrupt:
            s = dict.fromkeys(COLONNES, 0)
        esp.fermer()
    else:
        s = simuler(args, mode_local=args.local, jumeau=jumeau)
    print("\nRésultat :")
    afficher("Mode " + ("interface" if args.mode == "garder" else args.mode) if (args.esp or args.mqtt) else "Mode " + args.local, s)


if __name__ == "__main__":
    main()
