"""Réseau SUMO utilisé par le pont, le DQN et le jumeau numérique.

Deux réseaux possibles :
  - réseau RÉEL (OpenStreetMap, carrefour Av. Ben Badis x Rue Brahim Roudani, El Jadida),
    décrit par reseau.json, créé par :  python construire_reel.py
  - réseau SIMPLE (croix dessinée à la main, carrefour.*.xml), utilisé si reseau.json n'existe pas
    ou si on lance avec la variable d'environnement RESEAU=simple.

Axe 1 (indice 0) = Av. Ben Badis (feux A et C) ; axe 2 (indice 1) = Rue Brahim Roudani (feux B et D).
"""
import json
import os

DOSSIER = os.path.dirname(os.path.abspath(__file__))
_JSON = os.path.join(DOSSIER, "reseau.json")

if os.path.exists(_JSON) and os.environ.get("RESEAU", "").lower() != "simple":
    _d = json.load(open(_JSON, encoding="utf-8"))
    NOM = _d["nom"]
    CFG = os.path.join(DOSSIER, _d["cfg"])
    NET = os.path.join(DOSSIER, _d["net"])
    ROUTES_FICHIER = os.path.join(DOSSIER, _d["rou"])
    ADDITIONNELS = [os.path.join(DOSSIER, f) for f in _d.get("additionnels", [])]
    VUE = os.path.join(DOSSIER, _d["vue"]) if _d.get("vue") else None
    POLYS = os.path.join(DOSSIER, _d["polys"]) if _d.get("polys") else None   # bâtiments, verdure (OSM)
    TLS = _d["tls"]
    APPROCHES = {int(k): v for k, v in _d["approches"].items()}   # routes où l'on compte les voitures, par axe
    AXE_ENTREE = _d["axe_entree"]                                  # route qui entre dans le carrefour -> axe
    TETES = _d["tetes"]                                            # route qui entre dans le carrefour -> feu A/B/C/D
    TRAJETS = _d["trajets"]                                        # [nom, "route1 route2 ...", véh/h hors pointe, axe]
    CENTRE = _d["centre"]
    FOND = _d.get("fond")                                          # photo aérienne calée sur le réseau (facultatif)
    AXE_LIENS = _d.get("axe_liens")                                # axe de chaque lien du feu (voitures et piétons)
    VERT = _d.get("vert")                                          # G = prioritaire, g = doit céder (virages, piétons)
    LIENS_PIETONS = set(_d.get("liens_pietons", []))
    PIETONS = _d.get("pietons", [])                                # [nom, route de départ, route d'arrivée]
    PIETONS_H = _d.get("pietons_h", 0)
    REEL = True
else:
    NOM = "Carrefour simple (4 branches)"
    CFG = os.path.join(DOSSIER, "carrefour.sumocfg")
    NET = os.path.join(DOSSIER, "carrefour.net.xml")
    ROUTES_FICHIER = os.path.join(DOSSIER, "carrefour.rou.xml")
    ADDITIONNELS = [os.path.join(DOSSIER, "carrefour.add.xml")]
    VUE = os.path.join(DOSSIER, "carrefour.view.xml")
    POLYS = None
    TLS = "C"
    APPROCHES = {0: ["N2C", "S2C"], 1: ["E2C", "W2C"]}
    AXE_ENTREE = {"N2C": 0, "S2C": 0, "E2C": 1, "W2C": 1}
    TETES = {"N2C": "A", "S2C": "C", "E2C": "B", "W2C": "D"}
    TRAJETS = [["N_vers_S", "N2C C2S", 500, 0], ["S_vers_N", "S2C C2N", 450, 0],
               ["E_vers_W", "E2C C2W", 220, 1], ["W_vers_E", "W2C C2E", 200, 1],
               ["N_vers_W", "N2C C2W", 80, 0], ["S_vers_E", "S2C C2E", 70, 0],
               ["E_vers_N", "E2C C2N", 60, 1], ["W_vers_S", "W2C C2S", 55, 1]]
    CENTRE = [200.0, 200.0]
    FOND = {"fichier": "fond.png", "largeur": 56.5, "rotation": 0} if os.path.exists(os.path.join(DOSSIER, "fond.png")) else None
    AXE_LIENS, VERT, LIENS_PIETONS, PIETONS, PIETONS_H = None, None, set(), [], 0
    REEL = False


def axes_des_liens(liens_controles):
    """Pour chaque lien du feu SUMO (traci.trafficlight.getControlledLinks), l'axe qui le commande."""
    if AXE_LIENS and len(AXE_LIENS) == len(liens_controles):
        return list(AXE_LIENS)
    axes = []
    for groupe in liens_controles:
        voie = groupe[0][0] if groupe else ""
        route = voie.rsplit("_", 1)[0]
        axes.append(AXE_ENTREE.get(route, 0))
    return axes


def etat_feux(codes, axe_du_lien):
    """Chaîne d'état SUMO à partir des couleurs des 2 axes (0 rouge, 1 orange, 2 vert, 3 éteint).
    Au vert, un lien qui doit céder (virage à gauche, virage devant un passage piéton) reçoit « g »."""
    lettres = []
    for i, a in enumerate(axe_du_lien):
        c = codes[a]
        if c == 2:
            lettres.append(VERT[i] if VERT and i < len(VERT) else "G")
        elif c == 1:
            lettres.append("r" if i in LIENS_PIETONS else "y")    # piétons : on ne s'engage plus à l'orange
        else:
            lettres.append("r")
    return "".join(lettres)


def lien_vehicule(axe_du_lien, axe):
    """Indice d'un lien de voitures de cet axe (pour lire sa couleur)."""
    for i, a in enumerate(axe_du_lien):
        if a == axe and i not in LIENS_PIETONS:
            return i
    return axe_du_lien.index(axe)
