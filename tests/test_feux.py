"""Sécurité des feux : le vrai programme de l'ESP32 (feux.h), puis l'égalité avec sa version Python (feux.py)."""
import random

import pytest

import feux
from feux import MODES, ORANGE, ROUGE, VERT

PAS = 100
RIEN = ("x", 0, 0, 0)


def scenario(evenements, duree, pas=PAS, depart=0):
    """evenements : {heure en ms: (action, a, b, c)} -> liste d'actions, une par pas."""
    return [(depart, "d", 0, 0, 0)] + [(depart + t, *evenements.get(t, RIEN)) for t in range(pas, duree, pas)]


def au_hasard(graine, n=6000):
    """Une graine sur deux est calme : peu d'ordres, donc de longs verts qui atteignent la limite."""
    r = random.Random(graine)
    k = 1 if graine % 2 else 0.03
    actions, t = [(0, "d", 0, 0, 0)], 0
    for _ in range(n):
        t += r.choice([1, 20, 100, 100, 300, 900])
        x = r.random()
        if x < 0.01 * k:
            a = ("m", r.randrange(6), 0, 0)
        elif x < 0.10 * k:
            a = ("v", r.randrange(2), 0, 0)
        elif 0.10 < x < 0.16:
            a = ("t", r.randrange(2), r.randrange(-3, 40), 0)
        elif x < 0.40:
            a = ("s", 1 if r.random() < 0.97 else 0, 0, 0)
        elif x < 0.405:
            a = ("r", r.randrange(-2, 90), r.randrange(-2, 9), r.randrange(-2, 9))
        else:
            a = RIEN
        actions.append((t, *a))
    return actions


def jouer_python(actions):
    c, sortie = None, []
    for t, q, x, y, z in actions:
        if q == "d":
            c = feux.Carrefour(t)
        if q == "m":
            c.changer_mode(MODES[x], t)
        if q == "v":
            c.vouloir(x)
        if q == "t":
            c.trafic(x, y)
        if q == "s":
            c.signal_sumo(x == 1, t)
        if q == "r":
            c.regler(x, y, z)
        c.mettre_a_jour(t)
        sortie.append([MODES.index(c.mode), c.phase, *c.etat, c.temps_restant(t), c.cycles, *c.passes, *c.voitures])
    return sortie


def durees(actions, etats):
    """[(couleur axe 1, couleur axe 2, durée, mode au début, mode à la fin)] des états successifs, complets."""
    suites, debut = [], 0
    for i in range(1, len(etats)):
        if etats[i][2:4] != etats[i - 1][2:4]:
            suites.append((*etats[debut][2:4], actions[i][0] - actions[debut][0], etats[debut][0], etats[i][0]))
            debut = i
    return suites


@pytest.mark.parametrize("graine", range(20))
def test_regles_de_securite(feux_pc, graine):
    actions = au_hasard(graine)
    suites = durees(actions, feux_pc(actions))
    assert len(suites) > 20
    arret = (MODES.index("stop"), MODES.index("night"))
    for i, (a, b, duree, _, fin) in enumerate(suites):
        assert (a, b) in {(2, 0), (1, 0), (0, 0), (0, 2), (0, 1), (1, 1), (3, 3)}
        suivant = suites[i + 1][:2] if i + 1 < len(suites) else None
        if VERT in (a, b):
            assert duree <= feux.VERT_MAX + 900                     # 900 ms : le plus grand pas du scénario
            assert duree >= feux.VERT_MIN or fin in arret
            assert suivant in (None, (ORANGE, ROUGE) if a == VERT else (ROUGE, ORANGE))
        elif (a, b) in ((1, 0), (0, 1)):
            assert duree >= feux.ORANGE_MIN and suivant in (None, (ROUGE, ROUGE))
        elif (a, b) == (0, 0) and i > 0:
            assert duree >= feux.ROUGE_MIN


@pytest.mark.parametrize("graine", range(20))
def test_python_et_esp32_donnent_les_memes_feux(feux_pc, graine):
    actions = au_hasard(100 + graine)
    assert jouer_python(actions) == feux_pc(actions)


def test_demandes_rapides_ne_raccourcissent_pas_le_vert(feux_pc):
    ev = {t: ("v", (t // 100) % 2, 0, 0) for t in range(200, 60000, 100)}
    ev[100] = ("m", MODES.index("manual"), 0, 0)
    verts = [s[2] for s in durees(*(lambda a: (a, feux_pc(a)))(scenario(ev, 60000))) if VERT in s[:2]]
    assert len(verts) >= 4 and min(verts) >= feux.VERT_MIN


@pytest.mark.parametrize("mode", ["manual", "dqn"])
def test_vert_limite_a_60_s_meme_sans_nouvel_ordre(feux_pc, mode):
    ev = {t: ("s", 1, 0, 0) for t in range(100, 200000, 1000)}
    ev[200] = ("m", MODES.index(mode), 0, 0)
    a = scenario(ev, 200000)
    suites = durees(a, feux_pc(a))
    assert max(s[2] for s in suites if s[0] == VERT) == feux.VERT_MAX
    assert any(s[1] == VERT for s in suites)                        # l'autre axe finit par passer


@pytest.mark.parametrize("mode", ["stop", "night"])
def test_arret_passe_par_l_orange(feux_pc, mode):
    a = scenario({3000: ("m", MODES.index(mode), 0, 0)}, 20000)
    e = feux_pc(a)
    assert e[29][2:4] == [VERT, ROUGE] and e[30][2:4] == [ORANGE, ROUGE]
    assert e[60][2:4] == [ROUGE, ROUGE]
    assert e[-1][2:4] == [ROUGE, ROUGE] if mode == "stop" else e[80][2:4] == [ORANGE, ORANGE]


def test_dqn_refuse_sans_sumo_et_repli_si_sumo_disparait(feux_pc):
    assert feux_pc([(0, "d", 0, 0, 0), (100, "m", 5, 0, 0)])[-1][0] == MODES.index("auto")
    e = feux_pc(scenario({100: ("s", 1, 0, 0), 200: ("m", 5, 0, 0)}, 6000))
    assert e[20][0] == MODES.index("dqn") and e[40][0] == MODES.index("smart")


def test_le_compteur_de_l_esp32_peut_repasser_a_zero(feux_pc):
    """millis() revient à zéro après 49 jours : les feux ne doivent rien remarquer."""
    ev = {5000: ("t", 0, 12, 0), 100: ("m", 1, 0, 0)}
    normal = feux_pc(scenario(ev, 90000))
    proche = [(t % 2**32, *x) for t, *x in scenario(ev, 90000, depart=2**32 - 30000)]
    assert feux_pc(proche) == normal


def test_les_constantes_sont_les_memes():
    import os
    import re
    from conftest import RACINE
    with open(os.path.join(RACINE, "carrefour_esp32", "feux.h"), encoding="utf-8") as f:
        c = dict(re.findall(r"([A-Z_]+) = (\d+)[,;]", f.read()))
    for nom in ("VERT_MIN", "VERT_MAX", "ORANGE_MIN", "ORANGE_MAX", "ROUGE_MIN", "ROUGE_MAX", "PAR_VOITURE",
                "VERT_BASE_SMART", "VERT_MAX_SMART", "ECOULEMENT", "CLIGNOTEMENT", "SUMO_DELAI"):
        assert int(c[nom]) == getattr(feux, nom), nom


def test_le_programme_de_l_esp32_se_compile(tmp_path):
    """Compilation avec de fausses bibliothèques Arduino : attrape les fautes, sans remplacer l'IDE Arduino."""
    import os
    import shutil
    import subprocess
    from conftest import RACINE, compilateur
    source = os.path.join(RACINE, "carrefour_esp32")
    for f in ("page.h", "feux.h"):
        shutil.copy(os.path.join(source, f), tmp_path)
    shutil.copy(os.path.join(source, "secrets.example.h"), tmp_path / "secrets.h")
    shutil.copy(os.path.join(source, "carrefour_esp32.ino"), tmp_path / "croquis.cpp")
    r = subprocess.run([*compilateur(), "-std=c++17", "-c", "-o", str(tmp_path / "croquis.o"), "-include", "Arduino.h",
                        "-I", os.path.join(RACINE, "tests", "faux_arduino"), str(tmp_path / "croquis.cpp")],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr[-3000:]
