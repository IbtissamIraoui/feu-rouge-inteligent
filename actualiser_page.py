#!/usr/bin/env python3
"""Recopie dans la page de l'ESP32 (carrefour_esp32/page.h) la courbe d'entraînement et les résultats mesurés.

À lancer après  python dqn_feux.py  et  python pont_sumo_esp32.py --comparer :
la page ne peut pas lire ces fichiers, elle est enregistrée dans la carte."""
import csv
import json
import os
import re

DOSSIER = os.path.dirname(os.path.abspath(__file__))
PAGE = os.path.join(DOSSIER, "carrefour_esp32", "page.h")
TITRE = "Carrefour réel d'El Jadida (OpenStreetMap), avec piétons et heure de pointe"
NOMS = {"Automatique": "Automatique", "Intelligent (règle)": "Intelligent (règle)", "Aléatoire": "Aléatoire",
        "DQN (apprentissage)": "DQN"}


def lire(nom):
    with open(os.path.join(DOSSIER, nom), encoding="utf-8") as f:
        return list(csv.DictReader(f))


def moyennes():
    """[(mode, attente moyenne en s)] et nombre d'essais, d'après resultats_comparaison.csv."""
    par_mode = {}
    for ligne in lire("resultats_comparaison.csv"):
        par_mode.setdefault(NOMS[ligne["methode"]], []).append(float(ligne["attente_moy"]))
    return [(m, sum(v) / len(v)) for m, v in par_mode.items()], len(par_mode["DQN"])


def ecart(v, base):
    pourcent = round((v - base) / base * 100)
    return "%+d %%" % pourcent if pourcent else "à égalité"


def constantes():
    entrainement = lire("entrainement.csv")
    valeurs, essais = moyennes()
    base = valeurs[0][1]
    lignes = [[m, round(v, 1), "référence" if i == 0 else ecart(v, base)]
              for i, (m, v) in enumerate(valeurs)]
    return {"TW": [float(e["attente_moy_s"]) for e in entrainement],
            "TR": [float(e["recompense"]) for e in entrainement],
            "N_ESSAIS": essais, "RES": [[TITRE, lignes]]}


def remplir(page):
    for nom, valeur in constantes().items():
        texte = "const %s=%s;" % (nom, json.dumps(valeur, ensure_ascii=False, separators=(",", ":")))
        page, n = re.subn(r"(?ms)^const %s=.*?;(?=\r?$)" % nom, lambda _: texte, page)
        assert n == 1, "constante %s introuvable dans page.h" % nom
    return page


if __name__ == "__main__":
    with open(PAGE, encoding="utf-8", newline="") as f:
        avant = f.read()
    with open(PAGE, "w", encoding="utf-8", newline="") as f:
        f.write(remplir(avant))
    print("Page mise à jour :", PAGE)
