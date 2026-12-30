#!/usr/bin/env python3
"""
Construit le scénario SUMO "real world" du carrefour Av. Ben Badis x Rue Brahim Roudani (El Jadida)
à partir de la carte OpenStreetMap  reel/carrefour_eljadida.osm  (méthode officielle de SUMO) :

  1. netconvert  : routes réelles (voies, sens uniques, terre-plein de Ben Badis, carrefour à feux)
  2. polyconvert : bâtiments, parkings, espaces verts de la carte
  3. repère les 4 arrivées du carrefour, les classe en axe 1 (Ben Badis : feux A, C) et axe 2 (Brahim Roudani : feux B, D)
  4. trafic : mêmes débits et même heure de pointe que gen_trafic.py, sur les vrais itinéraires
  5. écrit reel/eljadida.sumocfg, reel/eljadida.view.xml et reseau.json (lu par le pont, le DQN et le jumeau)

  python construire_reel.py
Pour revenir au carrefour simple : supprimer reseau.json (ou lancer avec la variable RESEAU=simple).
"""
import json
import math
import os
import subprocess
import sys

import sumolib

import gen_trafic

DOSSIER = os.path.dirname(os.path.abspath(__file__))
REEL = os.path.join(DOSSIER, "reel")
OSM = os.path.join(REEL, "carrefour_eljadida.osm")
NET = os.path.join(REEL, "eljadida.net.xml")
POLY = os.path.join(REEL, "eljadida.poly.xml")
ROU = os.path.join(REEL, "eljadida.rou.xml")
CFG = os.path.join(REEL, "eljadida.sumocfg")
VUE = os.path.join(REEL, "eljadida.view.xml")
CENTRE_LONLAT = (-8.5135907, 33.244306)      # point du carrefour (lien Google Maps)
TYPEMAP = os.path.join(os.path.dirname(sumolib.__file__), "..", "sumo", "data", "typemap")
COMPTAGE_M = 150                             # on compte les voitures en attente sur 150 m avant le feu
ORIGINE_M = 300                              # les voitures partent ~300 m avant le carrefour


def lancer(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit("Échec : %s\n%s" % (" ".join(cmd[:2]), r.stderr[-2000:]))


def typemap(nom):
    for base in (TYPEMAP, os.path.join(os.environ.get("SUMO_HOME", ""), "data", "typemap")):
        f = os.path.normpath(os.path.join(base, nom))
        if os.path.exists(f):
            return f
    sys.exit("Fichier SUMO introuvable : %s" % nom)


def lonlat_vers_xy(net_file):
    """lon/lat -> x/y du réseau, par interpolation des bornes du fichier (pas besoin de pyproj)."""
    import re
    tete = open(net_file, encoding="utf-8").read(4000)
    o = [float(v) for v in re.search(r'origBoundary="([^"]+)"', tete).group(1).split(",")]
    c = [float(v) for v in re.search(r'convBoundary="([^"]+)"', tete).group(1).split(",")]
    return lambda lon, lat: (c[0] + (lon - o[0]) / (o[2] - o[0]) * (c[2] - c[0]),
                             c[1] + (lat - o[1]) / (o[3] - o[1]) * (c[3] - c[1]))


def cap(dx, dy):
    return math.degrees(math.atan2(dy, dx)) % 360


def ecart(a, b):
    return abs((a - b + 180) % 360 - 180)


def remonter(edge, tls_node, limite):
    """Remonte la route en amont (la branche la plus droite) jusqu'à `limite` mètres. Renvoie la liste en amont."""
    chaine, longueur, e = [edge], edge.getLength(), edge
    while longueur < limite:
        forme = e.getShape()
        sens = cap(forme[1][0] - forme[0][0], forme[1][1] - forme[0][1])
        candidats = [p for p in e.getIncoming() if p.getFromNode() != tls_node and p not in chaine
                     and p.getFromNode().getID() != e.getToNode().getID()]   # pas de demi-tour
        if not candidats:
            break
        def alignement(p):
            f = p.getShape()
            return ecart(cap(f[-1][0] - f[-2][0], f[-1][1] - f[-2][1]), sens)
        p = min(candidats, key=alignement)
        if alignement(p) > 60:
            break
        chaine.append(p)
        longueur += p.getLength()
        e = p
    return chaine


def descendre(edge, tls_node, limite):
    chaine, longueur, e = [edge], edge.getLength(), edge
    while longueur < limite:
        forme = e.getShape()
        sens = cap(forme[-1][0] - forme[-2][0], forme[-1][1] - forme[-2][1])
        candidats = [s for s in e.getOutgoing() if s.getToNode() != tls_node and s not in chaine
                     and s.getToNode().getID() != e.getFromNode().getID()]
        if not candidats:
            break
        def alignement(s):
            f = s.getShape()
            return ecart(cap(f[1][0] - f[0][0], f[1][1] - f[0][1]), sens)
        s = min(candidats, key=alignement)
        if alignement(s) > 60:
            break
        chaine.append(s)
        longueur += s.getLength()
        e = s
    return chaine


def main():
    if not os.path.exists(OSM):
        sys.exit("Carte introuvable : %s" % OSM)

    print("1. netconvert : réseau réel depuis OpenStreetMap")
    lancer([sumolib.checkBinary("netconvert"), "--osm-files", OSM, "--type-files", typemap("osmNetconvert.typ.xml"),
            "-o", NET, "--geometry.remove", "--ramps.guess", "--junctions.join", "--junctions.join-dist", "20",
            "--keep-edges.by-vclass", "passenger", "--remove-edges.isolated", "--output.street-names",
            "--output.original-names", "--no-turnarounds", "true", "--junctions.corner-detail", "5",
            "--proj.utm", "--tls.default-type", "static", "--no-warnings",
            "--sidewalks.guess", "--sidewalks.guess.max-speed", "25",
            "--crossings.guess", "--crossings.guess.speed-threshold", "25"])                # trottoirs et passages piétons

    print("2. polyconvert : bâtiments et espaces verts")
    lancer([sumolib.checkBinary("polyconvert"), "--osm-files", OSM, "--net-file", NET,
            "--type-file", typemap("osmPolyconvert.typ.xml"), "-o", POLY, "--no-warnings"])

    print("3. carrefour à feux et ses 4 arrivées")
    net = sumolib.net.readNet(NET)
    vers_xy = lonlat_vers_xy(NET)
    cx, cy = vers_xy(*CENTRE_LONLAT)
    feux = [n for n in net.getNodes() if n.getType() == "traffic_light"]
    if not feux:
        sys.exit("Aucun carrefour à feux trouvé dans la carte.")
    noeud = min(feux, key=lambda n: math.dist(n.getCoord(), (cx, cy)))
    centre = list(noeud.getCoord())
    tls = noeud.getID()
    tl = net.getTLS(tls)
    entrees = sorted({c[0].getEdge() for c in tl.getConnections() if not c[0].getEdge().getID().startswith(":")},
                     key=lambda e: e.getID())
    sorties = sorted({e for e in noeud.getOutgoing() if e.allows("passenger")}, key=lambda e: e.getID())

    def depart(e):          # cap du point d'arrivée vu depuis le centre
        x, y = e.getShape()[0]
        return cap(x - centre[0], y - centre[1])

    approches, axe_entree, tetes, lettre_de = {0: [], 1: []}, {}, {}, {}
    for e in entrees:
        axe = 0 if "badis" in (e.getName() or "").lower() else 1
        axe_entree[e.getID()] = axe
    if not any(a == 0 for a in axe_entree.values()):           # sécurité : sans nom, on prend la route à 2 voies la plus chargée
        sys.exit("Av. Ben Badis introuvable parmi les arrivées du carrefour.")
    for axe in (0, 1):
        es = [e for e in entrees if axe_entree[e.getID()] == axe]
        for e in es:
            x, y = e.getShape()[0]
            if axe == 0:
                lettre = "N" if y >= centre[1] else "S"            # Ben Badis : venant du nord -> feu A, du sud -> feu C
            else:
                lettre = "W" if x < centre[0] else "E"             # Roudani : venant de l'ouest -> feu D, de l'est -> feu B
            lettre_de[e.getID()] = lettre
            tetes[e.getID()] = {"N": "A", "S": "C", "E": "B", "W": "D"}[lettre]   # A+C = Ben Badis, B+D = Roudani
            amont = remonter(e, noeud, COMPTAGE_M)
            approches[axe] += [a.getID() for a in amont]
            print("   %-6s feu %s  axe %d  %-22s %d voie(s)  comptage sur %d m" % (
                lettre, tetes[e.getID()], axe + 1, e.getName(), e.getLaneNumber(), sum(a.getLength() for a in amont)))

    print("   liens du feu et passages piétons")
    import xml.etree.ElementTree as ET
    racine = ET.parse(NET).getroot()
    axe_route = {e.getID(): (0 if "badis" in (e.getName() or "").lower() else 1) for e in net.getEdges()}
    axe_passage = {}                                          # passage piéton -> axe qui le met au vert
    for el in racine.iter("edge"):
        if el.get("function") == "crossing" and el.get("id").startswith(":" + tls):
            traverse = [axe_route.get(x, 1) for x in el.get("crossingEdges", "").split()]
            axe_passage[el.get("id")] = 1 if 0 in traverse else 0   # on traverse Ben Badis quand Ben Badis est au rouge
    liens = {}
    for c in racine.iter("connection"):
        if c.get("tl") == tls:
            for cle in ("linkIndex", "linkIndex2"):
                if c.get(cle) is not None:
                    liens[int(c.get(cle))] = (c.get("from"), c.get("to"))
    logique = next(t for t in racine.iter("tlLogic") if t.get("id") == tls)
    phases = [ph.get("state") for ph in logique.iter("phase")]
    n_liens = len(phases[0])
    axe_liens = []
    for i in range(n_liens):
        de, vers = liens.get(i, ("", ""))
        if vers in axe_passage:
            axe_liens.append(axe_passage[vers])
        else:
            axe_liens.append(axe_entree.get(de, axe_route.get(de, 0)))
    vert = []
    for i in range(n_liens):
        a = axe_liens[i]
        # phases où l'axe a le plus de liens au vert : on y lit si le lien est prioritaire (G) ou doit céder (g)
        score = [sum(ph[k] in "Gg" for k in range(n_liens) if axe_liens[k] == a) for ph in phases]
        meilleures = [ph for ph, s in zip(phases, score) if s == max(score)]
        vert.append("G" if "G" in {ph[i] for ph in meilleures} else "g")
    print("   %d liens (%d passages piétons) ; vert = %s" % (
        n_liens, sum(1 for v in liens.values() if v[1] in axe_passage), "".join(vert)))

    print("4. itinéraires et trafic")
    # sortie -> lettre : la sortie part dans la même direction qu'une des arrivées
    cap_lettre = {lettre_de[e.getID()]: depart(e) for e in entrees}
    def lettre_sortie(s):
        x, y = s.getShape()[-1]
        c = cap(x - centre[0], y - centre[1])
        return min(cap_lettre, key=lambda l: ecart(cap_lettre[l], c))
    trajets = []
    for e in entrees:
        o = lettre_de[e.getID()]
        origine = remonter(e, noeud, ORIGINE_M)[-1]
        for s in sorties:
            d = lettre_sortie(s)
            if d == o:
                continue
            nom = "%s_vers_%s" % (o, d)
            debit = gen_trafic.DEBITS.get(nom, 0)
            if not debit or any(t[0] == nom for t in trajets):
                continue
            fin = descendre(s, noeud, ORIGINE_M)[-1]
            if s not in e.getOutgoing():                       # mouvement interdit au carrefour (carte OSM)
                print("   %s : mouvement interdit dans la carte" % nom)
                continue
            avant, _ = net.getShortestPath(origine, e, vClass="passenger")   # on impose le passage par le carrefour
            apres, _ = net.getShortestPath(s, fin, vClass="passenger")
            if not avant or not apres:
                print("   %s : pas d'itinéraire" % nom)
                continue
            chemin = list(avant) + list(apres)
            trajets.append([nom, " ".join(x.getID() for x in chemin), debit, axe_entree[e.getID()]])
    for t in trajets:
        print("   %-10s %4d véh/h  (%d tronçons)" % (t[0], t[2], len(t[1].split())))

    pietons = []
    branches = sorted(entrees, key=depart)                    # arrivées dans l'ordre du tour du carrefour
    sortie_de = {lettre_sortie(s): s for s in sorties}
    for i, e in enumerate(branches):
        voisine = branches[(i + 1) % len(branches)]
        s1, s2 = sortie_de.get(lettre_de[voisine.getID()]), sortie_de.get(lettre_de[e.getID()])
        if s1 is not None:
            pietons.append(["p_%s_%s" % (lettre_de[e.getID()], lettre_de[voisine.getID()]), e.getID(), s1.getID()])
        if s2 is not None:
            pietons.append(["p_%s_%s" % (lettre_de[voisine.getID()], lettre_de[e.getID()]), voisine.getID(), s2.getID()])
    PIETONS_H = 40                                            # piétons par heure et par traversée (estimation)

    L = ['<?xml version="1.0" encoding="UTF-8"?>',
         "<!-- Trafic estimé sur le réseau réel d'El Jadida (OpenStreetMap). Généré par construire_reel.py -->",
         "<routes>", gen_trafic.TYPES, ""]
    for nom, edges, _, _ in trajets:
        L.append('    <route id="%s" edges="%s"/>' % (nom, edges))
    for d, f, k in gen_trafic.PROFIL:
        for nom, _, q, _ in trajets:
            L.append('    <flow id="f_%s_%d" type="mix" route="%s" begin="%d" end="%d" departLane="best" departSpeed="max" period="exp(%.5f)"/>'
                     % (nom, d, nom, d, f, q * k / 3600.0))
        for nom, de, vers in pietons:                         # même tranche horaire : SUMO lit les départs dans l'ordre
            L.append('    <personFlow id="%s_%d" begin="%d" end="%d" period="exp(%.5f)"><walk from="%s" to="%s"/></personFlow>'
                     % (nom, d, d, f, PIETONS_H * k / 3600.0, de, vers))
    L.append("</routes>")
    open(ROU, "w", encoding="utf-8").write("\n".join(L) + "\n")

    print("5. configuration SUMO")
    photo = os.path.join(REEL, "fond_reel.png")
    decal = ('    <decal file="%s" centerX="%.2f" centerY="%.2f" centerZ="0" width="56.5" height="56.5" '
             'rotation="0" layer="-0.5"/>' % (os.path.basename(photo), centre[0], centre[1]) + chr(10)   # relatif au fichier de vue
             if os.path.exists(photo) else "")
    sat = os.path.join(REEL, "satellite.json")                # fond satellite (python satellite_sumo.py) : on le garde
    if os.path.exists(sat):
        d = json.load(open(sat, encoding="utf-8"))
        decal = ('    <decal file="satellite.jpg" centerX="%.2f" centerY="%.2f" centerZ="0" width="%.2f" height="%.2f" '
                 'rotation="%.3f" layer="-1"/>' % (d["centre"][0], d["centre"][1], d["largeur"], d["hauteur"], d["rotation"])
                 + chr(10))
    open(CFG, "w", encoding="utf-8").write("""<?xml version="1.0" encoding="UTF-8"?>
<configuration>
    <input>
        <net-file value="eljadida.net.xml"/>
        <route-files value="eljadida.rou.xml"/>
        <additional-files value="eljadida.poly.xml"/>
    </input>
    <time>
        <begin value="0"/>
        <end value="3600"/>
        <step-length value="0.1"/>
    </time>
    <processing>
        <time-to-teleport value="-1"/>
        <!-- deux voitures qui s'attendent mutuellement au milieu du carrefour : après 30 s, l'une avance -->
        <ignore-junction-blocker value="30"/>
        <ignore-route-errors value="true"/>
    </processing>
    <report>
        <no-warnings value="true"/>
        <no-step-log value="true"/>
    </report>
</configuration>
""")
    open(VUE, "w", encoding="utf-8").write("""<viewsettings>
    <scheme name="real world"/>
    <delay value="60"/>
    <viewport zoom="420" x="%.1f" y="%.1f"/>
%s</viewsettings>
""" % (centre[0], centre[1], decal))

    info = {
        "nom": "Av. Ben Badis x Rue Brahim Roudani, El Jadida (OpenStreetMap)",
        "cfg": "reel/eljadida.sumocfg", "net": "reel/eljadida.net.xml", "rou": "reel/eljadida.rou.xml",
        "additionnels": [], "vue": "reel/eljadida.view.xml", "polys": "reel/eljadida.poly.xml",
        "tls": tls, "approches": approches, "axe_entree": axe_entree, "tetes": tetes,
        "trajets": trajets, "centre": centre, "pietons": pietons, "pietons_h": PIETONS_H,
        "axe_liens": axe_liens, "vert": "".join(vert), "axe_passage": axe_passage,
        "liens_pietons": [i for i in range(n_liens) if liens.get(i, ("", ""))[1] in axe_passage],
        # photo Google de la question (nord en haut), calée sur le centre du carrefour ; échelle estimée
        "fond": {"fichier": "reel/fond_reel.png", "largeur": 56.5, "rotation": 0}
                if os.path.exists(os.path.join(REEL, "fond_reel.png")) else None,
    }
    json.dump(info, open(os.path.join(DOSSIER, "reseau.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    print("\nTerminé : reseau.json écrit. Feu SUMO : %s" % tls)
    print("Essai :  python pont_sumo_esp32.py --local smart --gui")


if __name__ == "__main__":
    main()
