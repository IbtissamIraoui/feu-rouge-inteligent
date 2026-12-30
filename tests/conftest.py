import os
import shutil
import subprocess
import sys

import pytest

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, RACINE)


def compilateur():
    """g++ ou clang++ s'il existe, sinon celui du paquet Python ziglang."""
    for nom in ("g++", "clang++"):
        if shutil.which(nom):
            return [nom]
    try:
        import ziglang  # noqa: F401
    except ImportError:
        pytest.fail("Aucun compilateur C++ : installez g++, ou  pip install ziglang")
    return [sys.executable, "-m", "ziglang", "c++"]


@pytest.fixture(scope="session")
def feux_pc(tmp_path_factory):
    """Le programme des feux de l'ESP32, compilé pour le PC. Renvoie une fonction : actions -> états."""
    sortie = str(tmp_path_factory.mktemp("feux") / "feux_pc.exe")
    subprocess.run([*compilateur(), "-std=c++11", "-Wall", "-Wextra", "-Werror", "-o", sortie,
                    os.path.join(RACINE, "tests", "feux_pc.cpp")], check=True)

    def jouer(actions):
        texte = "".join("%d %s %d %d %d\n" % a for a in actions)
        r = subprocess.run([sortie], input=texte, capture_output=True, text=True, check=True)
        return [[int(x) for x in ligne.split()] for ligne in r.stdout.splitlines()]
    return jouer
