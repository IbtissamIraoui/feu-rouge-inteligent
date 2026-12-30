"""Choisit la façon de parler à SUMO : libsumo (même simulateur, sans réseau, environ 4 fois plus rapide)
quand il est installé, sinon TraCI. La fenêtre SUMO (--gui) demande TraCI."""
import sys

try:
    if "--gui" in sys.argv:
        raise ImportError
    import libsumo as traci
    ErreurSumo = traci.TraCIException
except ImportError:
    import traci
    ErreurSumo = traci.exceptions.FatalTraCIError
