#!/usr/bin/env python3
"""
Agent DQN (Deep Q-Network) pour le carrefour : il apprend à commander les feux dans SUMO.

Le DQN est écrit avec numpy seulement (pas besoin de TensorFlow) :
réseau de neurones 9 -> 64 -> 64 -> 2, mémoire d'expériences (experience replay),
réseau cible, Double DQN, politique epsilon-greedy.

  - Etat      : mesuré seulement PRÈS DE LA LIGNE D'ARRÊT (comme une boucle ou une caméra) :
                par axe, voitures arrêtées à moins de 100 m, voitures présentes à moins de 150 m,
                attente de la voiture qui attend depuis le plus longtemps ; plus l'axe au vert et
                la durée du vert (9 nombres entre 0 et 1)
  - Action    : 0 = axe 1 au vert (feux A et C), 1 = axe 2 au vert (feux B et D)
  - Décision  : toutes les 5 s (comme dans l'article de Mali et Bousmah, 2021)
  - Récompense: moins le temps passé à l'arrêt par toutes les voitures depuis la décision (÷ 100) :
                c'est exactement l'attente qu'on mesure à la fin

Entraînement :
  python dqn_feux.py --episodes 80
Le modèle est enregistré dans dqn_modele.npz, l'historique dans entrainement.csv.
Ensuite :
  python pont_sumo_esp32.py --local dqn --gui
  python pont_sumo_esp32.py --esp 192.168.1.113 --dqn --gui
  python pont_sumo_esp32.py --comparer
"""
import argparse
import csv
import os
import random
import sys
import tempfile
import time
import xml.etree.ElementTree as ET

import numpy as np

import feux
import reseau                         # réseau actif : réel (OpenStreetMap) ou simple

DOSSIER = os.path.dirname(os.path.abspath(__file__))
CFG = reseau.CFG
MODELE = os.path.join(DOSSIER, "dqn_modele.npz")
TLS = reseau.TLS
APPROCHES = reseau.APPROCHES
LETTRE = {0: "r", 1: "y", 2: "G"}
INTERVALLE = 5.0     # une décision toutes les 5 s (vert minimum)
VERT_MAX = feux.VERT_MAX / 1000.0   # sécurité : au-delà de 60 s de vert, l'autre axe passe au vert quoi que décide l'agent
NB_ENTREES, NB_ACTIONS = 9, 2
PORTEE_ARRET = 100.0  # m : voitures arrêtées comptées jusqu'à 100 m de la ligne d'arrêt
PORTEE = 150.0        # m : zone observée (voitures présentes, attente)


# ----------------------------------------------------------------------------------------
# Séquence des feux : la même que l'ESP32 en mode Manuel
#   vert -> orange -> tout rouge -> vert de l'autre axe
# ----------------------------------------------------------------------------------------
class Sequence:
    """La logique de l'ESP32 (feux.py) en mode Manuel, avec l'heure en secondes. Elle démarre au vert."""

    def __init__(self, axe=0):
        self.feux = feux.Carrefour(0, "manual")
        self.o, self.r = self.feux.orange / 1000.0, self.feux.rouge / 1000.0
        self.feux.vouloir(axe)
        self.feux.demarrer_au_vert(axe, 0)

    @property
    def axe(self):
        return self.feux.phase // 3

    @property
    def au_vert(self):
        return self.feux.phase in (0, 3)

    @property
    def debut_vert(self):
        return self.feux.debut / 1000.0

    def vouloir(self, axe):
        self.feux.vouloir(axe)

    def avancer(self, t):
        self.feux.mettre_a_jour(round(t * 1000))

    def codes(self):
        """Codes comme l'ESP32 : 0 rouge, 1 orange, 2 vert (axe 1, axe 2)."""
        return list(self.feux.etat)

    def delai_apres(self, axe_choisi):
        """Temps avant la prochaine décision."""
        return INTERVALLE if axe_choisi == self.axe else self.o + self.r + INTERVALLE

    def permise(self, axe_choisi, t):
        """Action réellement appliquée : on ne garde jamais un axe au vert plus de VERT_MAX secondes
        (sinon l'autre axe attendrait sans fin : c'est la règle d'un vrai contrôleur de feux)."""
        if axe_choisi == self.axe and self.au_vert and t - self.debut_vert >= VERT_MAX - 1e-6:
            return 1 - self.axe
        return axe_choisi


def caracteristiques(m, axe, age_vert):
    """Ce que l'agent voit (9 nombres entre 0 et 1). m = mesures de Observateur.mesurer()."""
    return np.array([min(m["arretes"][0], 25) / 25.0, min(m["arretes"][1], 25) / 25.0,
                     min(m["proches"][0], 35) / 35.0, min(m["proches"][1], 35) / 35.0,
                     min(m["attente_max"][0], 90.0) / 90.0, min(m["attente_max"][1], 90.0) / 90.0,
                     1.0 if axe == 0 else 0.0, 1.0 if axe == 1 else 0.0,
                     min(age_vert, 60.0) / 60.0])


class Observateur:
    """Mesures près du carrefour, lues dans SUMO (TraCI) : comme des capteurs posés avant la ligne d'arrêt.

    Les routes d'arrivée vont jusqu'à 1,3 km en amont ; on ne garde que les voitures à moins de PORTEE
    mètres de la ligne d'arrêt. Distance = longueur restante sur la voie + routes encore à parcourir."""

    def __init__(self, traci_):
        self.traci = traci_
        import sumolib
        net = sumolib.net.readNet(reseau.NET)
        self.voies = {0: [], 1: []}                    # axe -> [(voie, distance de la fin de voie à l'arrêt)]
        for axe, routes in APPROCHES.items():
            ensemble = set(routes)
            for r in routes:
                reste, e, vus = 0.0, net.getEdge(r), {r}
                while e.getID() not in reseau.TETES:   # on descend jusqu'à la route qui touche le carrefour
                    suiv = [o for o in e.getOutgoing() if o.getID() in ensemble and o.getID() not in vus]
                    if not suiv:
                        break
                    e = suiv[0]
                    vus.add(e.getID())
                    reste += e.getLength()
                if reste >= PORTEE:
                    continue
                for v in net.getEdge(r).getLanes():
                    if v.allows("passenger") or v.allows("motorcycle"):
                        self.voies[axe].append((v.getID(), v.getLength(), reste))

    def mesurer(self):
        tv, tl = self.traci.vehicle, self.traci.lane
        m = {"arretes": [0, 0], "proches": [0, 0], "attente_max": [0.0, 0.0]}
        for axe in (0, 1):
            for voie, longueur, reste in self.voies[axe]:
                for v in tl.getLastStepVehicleIDs(voie):
                    d = reste + longueur - tv.getLanePosition(v)
                    if d > PORTEE:
                        continue
                    m["proches"][axe] += 1
                    att = tv.getWaitingTime(v)                  # attente depuis le dernier arrêt
                    m["attente_max"][axe] = max(m["attente_max"][axe], att)
                    if d <= PORTEE_ARRET and tv.getSpeed(v) < 0.1:
                        m["arretes"][axe] += 1
        return m


# ----------------------------------------------------------------------------------------
# Réseau de neurones (numpy) : 9 -> 64 -> 64 -> 2
# ----------------------------------------------------------------------------------------
class Reseau:
    def __init__(self, cache=64, rng=None):
        rng = rng or np.random.default_rng(0)
        def init(a, b):
            return rng.normal(0.0, np.sqrt(2.0 / a), (a, b))
        self.p = {"W1": init(NB_ENTREES, cache), "b1": np.zeros(cache),
                  "W2": init(cache, cache), "b2": np.zeros(cache),
                  "W3": init(cache, NB_ACTIONS) * 0.1, "b3": np.zeros(NB_ACTIONS)}

    def avant(self, x):
        p = self.p
        z1 = x @ p["W1"] + p["b1"]
        h1 = np.maximum(z1, 0)
        z2 = h1 @ p["W2"] + p["b2"]
        h2 = np.maximum(z2, 0)
        return h2 @ p["W3"] + p["b3"], (x, z1, h1, z2, h2)

    def q(self, x):
        return self.avant(np.atleast_2d(x))[0]

    def gradients(self, cache, dq):
        x, z1, h1, z2, h2 = cache
        p = self.p
        g = {"W3": h2.T @ dq, "b3": dq.sum(0)}
        dz2 = (dq @ p["W3"].T) * (z2 > 0)
        g["W2"], g["b2"] = h1.T @ dz2, dz2.sum(0)
        dz1 = (dz2 @ p["W2"].T) * (z1 > 0)
        g["W1"], g["b1"] = x.T @ dz1, dz1.sum(0)
        return g

    def copier_de(self, autre):
        self.p = {k: v.copy() for k, v in autre.p.items()}

    def enregistrer(self, chemin):
        np.savez(chemin, **self.p)

    @staticmethod
    def charger(chemin):
        r = Reseau()
        with np.load(chemin) as f:
            r.p = {k: f[k] for k in ("W1", "b1", "W2", "b2", "W3", "b3")}
        if r.p["W1"].shape[0] != NB_ENTREES:
            sys.exit("Le modèle %s attend %d entrées, l'agent actuel en a %d : c'est un ancien modèle. "
                     "Réentraînez-le :  python dqn_feux.py" % (chemin, r.p["W1"].shape[0], NB_ENTREES))
        return r


class Adam:
    def __init__(self, params, lr=1e-3, b1=0.9, b2=0.999):
        self.lr, self.b1, self.b2, self.t = lr, b1, b2, 0
        self.m = {k: np.zeros_like(v) for k, v in params.items()}
        self.v = {k: np.zeros_like(v) for k, v in params.items()}

    def pas(self, params, grads):
        self.t += 1
        for k in params:
            self.m[k] = self.b1 * self.m[k] + (1 - self.b1) * grads[k]
            self.v[k] = self.b2 * self.v[k] + (1 - self.b2) * grads[k] ** 2
            mh = self.m[k] / (1 - self.b1 ** self.t)
            vh = self.v[k] / (1 - self.b2 ** self.t)
            params[k] -= self.lr * mh / (np.sqrt(vh) + 1e-8)


class AgentDQN:
    def __init__(self, gamma=0.95, lr=1e-3, batch=64, capacite=20000, maj_cible=200, seed=0):
        self.rng = np.random.default_rng(seed)
        self.en_ligne = Reseau(rng=self.rng)
        self.cible = Reseau(rng=self.rng)
        self.cible.copier_de(self.en_ligne)
        self.opt = Adam(self.en_ligne.p, lr)
        self.gamma, self.batch, self.maj_cible = gamma, batch, maj_cible
        self.cap, self.n, self.i = capacite, 0, 0
        self.S = np.zeros((capacite, NB_ENTREES))
        self.S2 = np.zeros((capacite, NB_ENTREES))
        self.A = np.zeros(capacite, dtype=int)
        self.R = np.zeros(capacite)
        self.G = np.zeros(capacite)          # actualisation : une décision dure 5 s, ou 10 s si on change d'axe
        self.etapes = 0
        self.perte = 0.0

    def agir(self, s, epsilon):
        if self.rng.random() < epsilon:
            return int(self.rng.integers(NB_ACTIONS))
        return int(np.argmax(self.en_ligne.q(s)[0]))

    def memoriser(self, s, a, r, s2, duree):
        i = self.i
        self.S[i], self.A[i], self.R[i], self.S2[i] = s, a, r, s2
        self.G[i] = self.gamma ** (duree / INTERVALLE)
        self.i = (i + 1) % self.cap
        self.n = min(self.n + 1, self.cap)

    def apprendre(self):
        if self.n < 500:
            return
        idx = self.rng.integers(0, self.n, self.batch)
        s, a, r, s2 = self.S[idx], self.A[idx], self.R[idx], self.S2[idx]
        # Double DQN : le réseau en ligne choisit l'action suivante, le réseau cible l'évalue
        # (évite de surestimer les valeurs Q, van Hasselt et al., 2016)
        a2 = self.en_ligne.q(s2).argmax(axis=1)
        cible = r + self.G[idx] * self.cible.q(s2)[np.arange(self.batch), a2]
        q, cache = self.en_ligne.avant(s)
        err = q[np.arange(self.batch), a] - cible
        dq = np.zeros_like(q)
        dq[np.arange(self.batch), a] = np.clip(err, -1, 1) / self.batch      # perte de Huber
        self.opt.pas(self.en_ligne.p, self.en_ligne.gradients(cache, dq))
        self.perte = 0.99 * self.perte + 0.01 * float(np.mean(np.minimum(np.abs(err), 1) ** 2))
        self.etapes += 1
        if self.etapes % self.maj_cible == 0:
            self.cible.copier_de(self.en_ligne)


# ----------------------------------------------------------------------------------------
# Pilotes utilisés par le pont : DQN, ou aléatoire (référence de l'article)
# ----------------------------------------------------------------------------------------
class Pilote:
    """Décide tout les 5 s quel axe doit être au vert, puis déroule la séquence des feux."""

    def __init__(self, choisir, reseau_q=None):
        self.choisir = choisir
        self.reseau_q = reseau_q         # pour afficher les valeurs Q dans le tableau de bord
        self.seq = Sequence(0)
        self.prochain = INTERVALLE
        self.obs = None
        self.axe_reel, self.debut_reel = None, 0.0
        self.derniere = None             # dernière décision : {"t", "axe", "q", "mesures"}

    def pas(self, t, reels=None):
        """Retourne (codes des feux, axe choisi si une décision vient d'être prise sinon None).
        reels : couleurs montrées par la vraie carte ; l'agent raisonne alors sur elles, pas sur sa propre séquence."""
        if reels is None:
            decision = self._decider(t, self.seq.axe, self.seq.debut_vert) if self.seq.au_vert else None
            if decision is not None:
                self.seq.vouloir(decision)
            self.seq.avancer(t)
            return self.seq.codes(), decision
        axe = reels.index(2) if 2 in reels else None
        if axe != self.axe_reel:
            self.axe_reel, self.debut_reel = axe, t
            self.prochain = t + INTERVALLE
        return reels, (None if axe is None else self._decider(t, axe, self.debut_reel))

    def _decider(self, t, axe, debut_vert):
        if t < self.prochain - 1e-6:
            return None
        if self.obs is None:
            from simulateur import traci
            self.obs = Observateur(traci)
        m = self.obs.mesurer()
        s = caracteristiques(m, axe, t - debut_vert)
        decision = int(self.choisir(s))
        if decision == axe and t - debut_vert >= VERT_MAX - 1e-6:
            decision = 1 - axe
        q = [round(float(v), 3) for v in self.reseau_q.q(s)[0]] if self.reseau_q else None
        self.derniere = {"t": round(t, 1), "axe": decision, "q": q,
                         "arretes": m["arretes"], "attente_max": [round(x, 1) for x in m["attente_max"]]}
        self.prochain = t + INTERVALLE + (0 if decision == axe else self.seq.o + self.seq.r)
        return decision


def pilote_dqn(chemin=MODELE):
    r = Reseau.charger(chemin)
    return Pilote(lambda s: int(np.argmax(r.q(s)[0])), reseau_q=r)


def pilote_aleatoire(graine=0):
    rng = random.Random(graine)
    return Pilote(lambda s: rng.randrange(2))


# ----------------------------------------------------------------------------------------
# Environnement SUMO pour l'entraînement
# ----------------------------------------------------------------------------------------
def ecrire_routes(chemin, f1, f2):
    """Trafic d'un épisode : itinéraires du réseau actif, débits hors pointe d'El Jadida
    multipliés par f1 (axe 1, Ben Badis) et f2 (axe 2, Brahim Roudani)."""
    import gen_trafic
    lignes = ['<routes>', gen_trafic.TYPES]
    lignes += ['<route id="%s" edges="%s"/>' % (nom, edges) for nom, edges, _, _ in reseau.TRAJETS]
    for nom, _, debit, axe in reseau.TRAJETS:
        lignes.append('<flow id="f_%s" type="mix" route="%s" begin="0" end="7200" departLane="best" '
                      'period="exp(%.5f)"/>' % (nom, nom, debit / 3600.0 * (f1 if axe == 0 else f2)))
    for nom, de, vers in reseau.PIETONS:                       # piétons qui traversent au feu
        lignes.append('<personFlow id="%s" begin="0" end="7200" period="exp(%.5f)"><walk from="%s" to="%s"/></personFlow>'
                      % (nom, reseau.PIETONS_H / 3600.0, de, vers))
    lignes.append('</routes>')
    with open(chemin, "w", encoding="utf-8") as f:
        f.write(chr(10).join(lignes))


class EnvSumo:
    def __init__(self, duree=900, pas=0.1):
        from simulateur import traci
        from sumolib import checkBinary
        self.traci, self.binaire = traci, checkBinary("sumo")
        self.duree, self.dt = duree, pas
        self.dossier = tempfile.mkdtemp(prefix="dqn_")
        self.sortie = os.path.join(self.dossier, "tripinfo.xml")
        self.routes = os.path.join(self.dossier, "routes.rou.xml")

    def reset(self, graine, f1, f2, axe_depart=0):
        ecrire_routes(self.routes, f1, f2)
        self.traci.start([self.binaire, "-c", CFG, "--route-files", self.routes, "--seed", str(graine),
                          "--step-length", str(self.dt), "--tripinfo-output", self.sortie,
                          "--duration-log.disable", "true",
])
        self.axe_du_lien = reseau.axes_des_liens(self.traci.trafficlight.getControlledLinks(TLS))
        if not hasattr(self, "obs"):
            self.obs = Observateur(self.traci)
        self.seq, self.t, self.dernier = Sequence(axe_depart), 0.0, None
        self.appliquer()
        self.prochain = INTERVALLE
        self.avancer_jusqu(INTERVALLE)
        return self.observer()

    def appliquer(self):
        codes = self.seq.codes()
        if codes != self.dernier:
            self.dernier = codes
            self.traci.trafficlight.setRedYellowGreenState(TLS, reseau.etat_feux(codes, self.axe_du_lien))

    def observer(self):
        self.mesures = self.obs.mesurer()
        return caracteristiques(self.mesures, self.seq.axe, self.t - self.seq.debut_vert)

    def avancer_jusqu(self, t_fin):
        while self.t < t_fin - 1e-6:
            self.seq.avancer(self.t)
            self.appliquer()
            self.traci.simulationStep()
            self.t = round(self.t + self.dt, 6)

    def pas(self, action):
        """Retourne (état suivant, récompense, fini, action réellement appliquée, durée en s)."""
        action = self.seq.permise(action, self.t)
        depart = self.t
        self.prochain = self.t + self.seq.delai_apres(action)
        self.seq.vouloir(action)
        arret = 0.0                                    # voitures à l'arrêt x secondes, sur toutes les arrivées
        while self.t < self.prochain - 1e-6:
            self.avancer_jusqu(min(self.t + 1.0, self.prochain))
            arret += sum(self.traci.edge.getLastStepHaltingNumber(e) for axe in (0, 1) for e in APPROCHES[axe])
        return self.observer(), -arret / 100.0, self.t >= self.duree, action, self.t - depart

    def fermer(self):
        try:
            self.traci.close()
        except Exception:
            pass
        att, duree = [], []
        try:
            for x in ET.parse(self.sortie).getroot().iter("tripinfo"):
                att.append(float(x.get("waitingTime")))
                duree.append(float(x.get("duration")))
        except (OSError, ET.ParseError):
            pass
        return (sum(att) / len(att) if att else 0.0), (sum(duree) / len(duree) if duree else 0.0), len(att)


# ----------------------------------------------------------------------------------------
def entrainer(args):
    agent = AgentDQN(seed=args.seed)
    alea = random.Random(args.seed)
    env = EnvSumo(duree=args.duree)
    historique = []
    debut = time.time()
    print("Entraînement du DQN : %d épisodes de %.0f s de trafic simulé" % (args.episodes, args.duree))
    print("%4s %7s %8s %8s %10s %9s %7s" % ("ep.", "epsilon", "trafic1", "trafic2", "récompense",
                                           "attente", "perte"))
    for ep in range(1, args.episodes + 1):
        epsilon = max(0.05, 1.0 - (ep - 1) / (0.6 * args.episodes))
        f1, f2 = alea.uniform(0.4, 2.0), alea.uniform(0.4, 2.0)         # trafic différent à chaque épisode
        s = env.reset(1000 + args.seed * 100000 + ep, f1, f2, axe_depart=alea.randrange(2))
        total, fini = 0.0, False
        while not fini:
            a = agent.agir(s, epsilon)
            s2, r, fini, a, duree = env.pas(a)
            agent.memoriser(s, a, r, s2, duree)
            agent.apprendre()
            s, total = s2, total + r
        attente, trajet, n = env.fermer()
        historique.append([ep, round(epsilon, 3), round(f1, 2), round(f2, 2), round(total, 2),
                           round(attente, 2), round(trajet, 2), n, round(agent.perte, 5)])
        print("%4d %7.2f %8.2f %8.2f %10.1f %8.1fs %7.4f" % (ep, epsilon, f1, f2, total, attente, agent.perte),
              flush=True)
        if ep % 10 == 0 or ep == args.episodes:
            agent.en_ligne.enregistrer(args.sortie)
    with open(args.historique, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["episode", "epsilon", "trafic_axe1", "trafic_axe2", "recompense",
                    "attente_moy_s", "trajet_moy_s", "vehicules", "perte"])
        w.writerows(historique)
    print("\nModèle enregistré : %s  (%.0f s d'entraînement)" % (args.sortie, time.time() - debut))


def main():
    p = argparse.ArgumentParser(description="Entraîne l'agent DQN du carrefour",
                                formatter_class=argparse.RawDescriptionHelpFormatter, epilog=__doc__)
    p.add_argument("--episodes", type=int, default=100, help="nombre d'épisodes d'entraînement (défaut : 100)")
    p.add_argument("--duree", type=float, default=1800, help="durée d'un épisode en secondes simulées (défaut : 1800)")
    p.add_argument("--sortie", default=MODELE, help="fichier du modèle (défaut : dqn_modele.npz)")
    p.add_argument("--historique", default=os.path.join(DOSSIER, "entrainement.csv"),
                   help="fichier CSV de l'historique (défaut : entrainement.csv)")
    p.add_argument("--seed", type=int, default=0)
    entrainer(p.parse_args())


if __name__ == "__main__":
    try:
        main()
    except ImportError as e:
        sys.exit("Module manquant : %s. Tapez :  pip install eclipse-sumo traci sumolib numpy" % e.name)
