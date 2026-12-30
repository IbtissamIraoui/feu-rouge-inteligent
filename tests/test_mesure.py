"""La mesure de l'attente, les blocages, et l'accord entre les chiffres mesurés, la page, le README et le câblage."""
import argparse
import csv
import json
import os
import re

import pytest

import feux
import pont_sumo_esp32 as pont
from conftest import RACINE


def lire(*chemin):
    with open(os.path.join(RACINE, *chemin), encoding="utf-8", newline="") as f:
        return f.read()


def test_les_voitures_bloquees_comptent(tmp_path):
    """Neuf voitures arrivées après 10 s d'attente, une bloquée depuis 900 s : la moyenne doit le montrer."""
    ligne = '<tripinfo arrival="%s" waitingTime="%s" timeLoss="0" departDelay="0"/>'
    f = tmp_path / "trajets.xml"
    f.write_text("<t>" + ligne % (100, 10) * 9 + ligne % (-1, 900) + "</t>")
    s = pont.stats_trajets(str(f), 4)
    assert (s["arrives"], s["en_route"], s["non_entres"]) == (9, 1, 4)
    assert s["attente_moy"] == pytest.approx(99) and s["attente_max"] == 900


def test_attente_a_l_entree_du_reseau_comprise(tmp_path):
    f = tmp_path / "trajets.xml"
    f.write_text('<t><tripinfo arrival="9" waitingTime="5" timeLoss="6" departDelay="7"/></t>')
    s = pont.stats_trajets(str(f), 0)
    assert s["attente_moy"] == 12 and s["perte_moy"] == 13


def test_ecart_moyen_et_sa_marge():
    assert pont.ecart_moyen([3], [1]) == (2, None)
    m, marge = pont.ecart_moyen([1, 2, 3], [0, 0, 0])
    assert m == 2 and marge == pytest.approx(4.30 / 3 ** 0.5)


def options(**plus):
    return argparse.Namespace(**{**dict(gui=False, scale=1.0, seed=51, duree=1800.0, silence=True, vitesse=0, vert=None,
                                        esp=None, mqtt=None, modele=os.path.join(RACINE, "dqn_modele.npz")), **plus})


@pytest.mark.parametrize("mode", ["smart", "dqn"])
def test_le_carrefour_ne_se_bloque_plus(mode):
    """L'essai 51 bloquait le carrefour pour toujours : plus de 100 voitures attendaient 15 minutes."""
    s = pont.simuler(options(), mode_local=mode)
    assert s["arrives"] > 1000 and s["non_entres"] == 0
    assert s["attente_max"] < 300


@pytest.mark.parametrize("mode, dernier", [("stop", "r"), ("night", "o")])
def test_stop_et_nuit_passent_par_l_orange_dans_sumo(monkeypatch, mode, dernier):
    """Une carte en marche passe en Stop (ou Nuit) : SUMO doit montrer l'orange, le rouge, puis l'arrêt."""
    carte = feux.Carrefour(0)

    class FausseCarte:
        a_envoyer = None

        @property
        def etat(self):
            t = round(pont.traci.simulation.getTime() * 1000)
            if t == 10000:
                carte.changer_mode(mode, t)
            carte.mettre_a_jour(t)
            return {"l": list(carte.etat), "mode": carte.mode}

    vus = []
    vrai = pont.traci.trafficlight.setRedYellowGreenState

    def noter(tls, etat):
        lettres = "".join(sorted(set(etat.lower())))
        if not vus or vus[-1] != lettres:
            vus.append(lettres)
        vrai(tls, etat)
    monkeypatch.setattr(pont.traci.trafficlight, "setRedYellowGreenState", noter)
    pont.simuler(options(duree=20.0), esp=FausseCarte())
    apres = vus[vus.index("ry", vus.index("gr") + 1):] if vus.count("ry") else []
    assert "ry" in vus and vus[-1] == dernier
    for avant, suite in zip(vus, vus[1:]):
        assert not (avant == "gr" and suite in ("r", "o")), vus
    assert apres


def test_l_agent_raisonne_sur_les_feux_de_la_vraie_carte():
    """L'axe et l'âge du vert viennent de la carte, même si elle change toute seule."""
    import dqn_feux
    vus = []
    p = dqn_feux.Pilote(lambda s: vus.append(s) or 1)
    p.obs = type("Obs", (), {"mesurer": lambda self: {"arretes": [0, 0], "proches": [0, 0], "attente_max": [0, 0]}})()
    for t in range(0, 12):
        p.pas(500 + t, [0, 2])
    assert len(vus) == 2 and all(v[7] == 1 for v in vus)
    assert vus[0][8] == pytest.approx(5 / 60) and vus[1][8] == pytest.approx(10 / 60)
    assert p.pas(520, [1, 0])[1] is None


def test_page_a_jour():
    import actualiser_page
    page = lire("carrefour_esp32", "page.h")
    assert actualiser_page.remplir(page) == page, "lancez  python actualiser_page.py"


def test_resultats_du_readme():
    """Le tableau du README donne les moyennes du fichier de mesures."""
    lignes = list(csv.DictReader(lire("resultats_comparaison.csv").splitlines()))
    readme = lire("README.md").replace("\u202f", " ")
    for nom, motif in (("Automatique", "Automatique"), ("Intelligent (règle)", "Intelligent"),
                       ("Aléatoire", "Aléatoire"), ("DQN (apprentissage)", r"\*\*DQN\*\*")):
        res = [r for r in lignes if r["methode"] == nom]
        assert len(res) >= 10
        m = re.search(r"^\| %s[^|]*\| *([\d ]+) *\| *\**([\d,]+) s\** *\| *([\d ]+) s" % motif, readme, re.M)
        assert m, nom
        assert int(m[1].replace(" ", "")) == round(sum(float(r["arrives"]) for r in res) / len(res))
        assert float(m[2].replace(",", ".")) == round(sum(float(r["attente_moy"]) for r in res) / len(res), 1)
        assert int(m[3].replace(" ", "")) == round(max(float(r["attente_max"]) for r in res))


def test_memes_broches_partout():
    """Programme de l'ESP32, README, notice Wokwi et schéma Wokwi."""
    code = {f: [int(x) for x in b.split(",")]
            for f, b in re.findall(r"FEU_([ABCD])\[3\] = \{([\d, ]+)\}", lire("carrefour_esp32", "carrefour_esp32.ino"))}
    assert len(code) == 4
    for notice in (("README.md",), ("wokwi", "README.md")):
        tableau = {l[0]: [int(x) for x in l[1:4]]
                   for l in re.findall(r"^\| ([ABCD]) \| D(\d+) \| D(\d+) \| D(\d+) \|", lire(*notice), re.M)}
        assert tableau == code, notice
    fils = re.findall(r"esp:(\d+)", json.dumps(json.loads(lire("wokwi", "diagram.json"))["connections"]))
    assert {int(f) for f in fils} == {b for trois in code.values() for b in trois}
