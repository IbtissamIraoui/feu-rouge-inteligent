#!/usr/bin/env python3
"""
Fond satellite pour la fenêtre SUMO (sumo-gui), comme sur Google Maps.

  python satellite_sumo.py               # 600 m x 600 m autour du carrefour
  python satellite_sumo.py --taille 900  # zone plus grande

Télécharge une seule fois les images aériennes Esri World Imagery (zoom 18, ~0,5 m par pixel), les assemble
dans reel/satellite.jpg et les place dans la vue SUMO (reel/eljadida.view.xml) à leur position exacte.
Ensuite :  python pont_sumo_esp32.py --local smart --gui

Les images ne sont pas publiées avec le projet (.gitignore) : chacun les télécharge avec ce script.
Imagerie © Esri, Maxar, Earthstar Geographics.
"""
import argparse
import io
import json
import math
import os
import re
import sys
import time
import urllib.request

import reseau

DOSSIER = os.path.dirname(os.path.abspath(__file__))
IMAGE = os.path.join(DOSSIER, "reel", "satellite.jpg")
INFO = os.path.join(DOSSIER, "reel", "satellite.json")
TUILES = "https://server.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer/tile/%d/%d/%d"


def tx(lon, z):
    return (lon + 180) / 360 * 2 ** z


def ty(lat, z):
    r = math.radians(lat)
    return (1 - math.log(math.tan(r) + 1 / math.cos(r)) / math.pi) / 2 * 2 ** z


def tlon(x, z):
    return x / 2 ** z * 360 - 180


def tlat(y, z):
    return math.degrees(math.atan(math.sinh(math.pi - 2 * math.pi * y / 2 ** z)))


def telecharger(url):
    req = urllib.request.Request(url, headers={"User-Agent": "carrefour-sumo-etudiant/1.0"})
    for essai in range(3):
        try:
            with urllib.request.urlopen(req, timeout=20) as r:
                return r.read()
        except OSError:
            time.sleep(1 + essai)
    raise SystemExit("Téléchargement impossible : %s (Internet ?)" % url)


def ecrire_vue(decal):
    """Remplace (ou ajoute) le fond satellite dans le fichier de vue de sumo-gui."""
    vue = open(reseau.VUE, encoding="utf-8").read()
    vue = re.sub(r'\s*<decal file="(satellite\.jpg|fond_reel\.png)"[^>]*/>', "", vue)
    vue = vue.replace("</viewsettings>", decal + "\n</viewsettings>")
    open(reseau.VUE, "w", encoding="utf-8").write(vue)


def main():
    p = argparse.ArgumentParser(description="Fond satellite pour sumo-gui")
    p.add_argument("--taille", type=float, default=600, help="côté de la zone en mètres (défaut : 600)")
    p.add_argument("--zoom", type=int, default=18, help="niveau de zoom des images (défaut : 18, le plus fin à El Jadida)")
    args = p.parse_args()
    try:
        from PIL import Image
    except ImportError:
        sys.exit("Module manquant : Pillow. Tapez :  pip install pillow")
    if not reseau.REEL:
        sys.exit("Le fond satellite ne sert que pour le carrefour réel (reseau.json).")
    from pont_sumo_esp32 import geo_reference

    cx, cy = reseau.CENTRE
    g = geo_reference(reseau.NET, cx, cy)
    m = g["m"]                                                  # degrés par mètre autour du carrefour
    det = m[0] * m[3] - m[1] * m[2]
    inv = [m[3] / det, -m[1] / det, -m[2] / det, m[0] / det]

    def vers_xy(lon, lat):
        a, b = lon - g["lon"], lat - g["lat"]
        return cx + inv[0] * a + inv[1] * b, cy + inv[2] * a + inv[3] * b

    # tuiles qui couvrent le carré demandé
    z, demi = args.zoom, args.taille / 2
    lons = [g["lon"] + m[0] * dx + m[1] * dy for dx in (-demi, demi) for dy in (-demi, demi)]
    lats = [g["lat"] + m[2] * dx + m[3] * dy for dx in (-demi, demi) for dy in (-demi, demi)]
    x0, x1 = int(tx(min(lons), z)), int(tx(max(lons), z))
    y0, y1 = int(ty(max(lats), z)), int(ty(min(lats), z))
    n = (x1 - x0 + 1) * (y1 - y0 + 1)
    print("Téléchargement de %d images (zoom %d)..." % (n, z))
    mosaique = Image.new("RGB", ((x1 - x0 + 1) * 256, (y1 - y0 + 1) * 256))
    for i, x in enumerate(range(x0, x1 + 1)):
        for j, y in enumerate(range(y0, y1 + 1)):
            mosaique.paste(Image.open(io.BytesIO(telecharger(TUILES % (z, y, x)))).convert("RGB"), (i * 256, j * 256))
    mosaique.save(IMAGE, quality=88)

    # où poser l'image dans SUMO : ses 4 bords, convertis en mètres SUMO (projection UTM du réseau)
    o, e = vers_xy(tlon(x0, z), tlat(y0, z)), vers_xy(tlon(x1 + 1, z), tlat(y0, z))     # coin nord-ouest, nord-est
    s = vers_xy(tlon(x0, z), tlat(y1 + 1, z))                                           # coin sud-ouest
    largeur = math.hypot(e[0] - o[0], e[1] - o[1])
    hauteur = math.hypot(s[0] - o[0], s[1] - o[1])
    angle = math.degrees(math.atan2(e[1] - o[1], e[0] - o[0]))   # écart entre le nord UTM et le nord géographique
    se = vers_xy(tlon(x1 + 1, z), tlat(y1 + 1, z))
    centre = ((o[0] + se[0]) / 2, (o[1] + se[1]) / 2)
    # sumo-gui tourne les images dans le sens des aiguilles d'une montre : angle opposé
    decal = ('    <decal file="satellite.jpg" centerX="%.2f" centerY="%.2f" centerZ="0" width="%.2f" height="%.2f" '
             'rotation="%.3f" layer="-1"/>' % (centre[0], centre[1], largeur, hauteur, -angle))
    ecrire_vue(decal)
    json.dump({"fichier": "reel/satellite.jpg", "centre": centre, "largeur": largeur, "hauteur": hauteur,
               "rotation": -angle, "source": "Esri World Imagery (zoom %d)" % z},
              open(INFO, "w", encoding="utf-8"), indent=1)
    print("Fond satellite prêt : %s (%.0f m x %.0f m, rotation %.2f°)" % (os.path.relpath(IMAGE, DOSSIER), largeur, hauteur, -angle))
    print("Essai :  python pont_sumo_esp32.py --local smart --gui")


if __name__ == "__main__":
    main()
