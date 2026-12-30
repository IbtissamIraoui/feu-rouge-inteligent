"""Logique des feux : la même que carrefour_esp32/feux.h, pour l'ESP32 virtuel et pour SUMO.

Les règles de sécurité sont décrites dans feux.h. tests/test_feux.py vérifie que les deux donnent les mêmes feux.
Les durées sont en millisecondes et l'heure est toujours donnée par l'appelant."""

ROUGE, ORANGE, VERT, ETEINT = 0, 1, 2, 3
MODES = ["auto", "smart", "manual", "night", "stop", "dqn"]

VERT_MIN, VERT_MAX = 5000, 60000
ORANGE_MIN, ORANGE_MAX = 3000, 5000
ROUGE_MIN, ROUGE_MAX = 2000, 4000
VERT_BASE_SMART, PAR_VOITURE, VERT_MAX_SMART = 10000, 500, 20000
ECOULEMENT, CLIGNOTEMENT, SUMO_DELAI = 2000, 500, 3000


def _borner(secondes, bas, haut):
    return max(bas, min(haut, secondes * 1000))


class Carrefour:
    def __init__(self, t=0, mode="auto"):
        self.mode, self.phase = mode, 5
        self.vert, self.orange, self.rouge = 10000, ORANGE_MIN, ROUGE_MIN
        self.duree_vert = 10000
        self.etat = [ROUGE, ROUGE]
        self.axe_voulu = 0
        self.voitures, self.passes, self.cycles = [0, 0], [0, 0], 0
        self.change = True
        self._sumo = None                              # heure du dernier signal de SUMO
        self._clignote = False
        self._entrer(5, t)

    def demarrer_au_vert(self, axe, t):
        """Seulement pour les simulations, qui commencent par un vert."""
        self._entrer(3 * axe, t)

    def signal_sumo(self, present, t):
        self._sumo = t if present else None

    def sumo_actif(self, t):
        return self._sumo is not None and t - self._sumo < SUMO_DELAI

    def changer_mode(self, m, t):
        """False : le mode DQN est refusé tant que SUMO (donc l'agent) n'est pas connecté."""
        if m == "dqn" and not self.sumo_actif(t):
            return False
        arrete = self._clignote or (self.mode == "stop" and self.phase in (2, 5))
        self.mode, self.change = m, True
        if arrete and m not in ("stop", "night"):
            self._clignote = False
            self._entrer(2 if self._pilote() and self.axe_voulu == 1 else 5, t)
        elif self._clignote and m == "stop":
            self._clignote = False
            self._entrer(5, t)
        elif self.phase in (0, 3):
            self.duree_vert = self._vert_pour(self.phase // 3)
        return True

    def vouloir(self, axe):
        self.axe_voulu = 1 if axe == 1 else 0

    def trafic(self, axe, n):
        self.voitures[1 if axe == 1 else 0] = max(0, min(30, n))

    def regler(self, vert, orange, rouge):
        """Durées en secondes, ramenées dans les limites de sécurité."""
        self.vert = _borner(vert, VERT_MIN, VERT_MAX)
        self.orange = _borner(orange, ORANGE_MIN, ORANGE_MAX)
        self.rouge = _borner(rouge, ROUGE_MIN, ROUGE_MAX)
        if self.phase in (0, 3):
            self.duree_vert = self._vert_pour(self.phase // 3)
        self.change = True

    def mettre_a_jour(self, t):
        if self.mode == "dqn" and not self.sumo_actif(t):
            self.changer_mode("smart", t)
        if self._clignote:
            if t - self.debut >= CLIGNOTEMENT:
                self.debut = t
                self._allumer(*([ETEINT if self.etat[0] == ORANGE else ORANGE] * 2))
            return
        el = t - self.debut
        if self.phase in (0, 3):
            a = self.phase // 3
            if t - self._ecoulement >= ECOULEMENT:
                self._ecoulement = t
                if not self.sumo_actif(t) and self.voitures[a] > 0:
                    self.voitures[a] -= 1
                    self.passes[a] += 1
            if self._fin_du_vert(a, el):
                self._entrer(self.phase + 1, t)
        elif self.phase in (1, 4):
            if el >= self.orange:
                self._entrer(self.phase + 1, t)
        elif el >= self.rouge and self.mode != "stop":
            if self.mode == "night":
                self._clignote, self.debut = True, t
                self._allumer(ORANGE, ORANGE)
                return
            if self.phase == 5:
                self.cycles += 1
            self._entrer((self.phase + 1) % 6, t)

    def temps_restant(self, t):
        if self._clignote:
            return -1
        if self.phase in (0, 3):
            if self._pilote() or self.mode in ("stop", "night"):
                return -1
            total = self.duree_vert
        elif self.phase in (1, 4):
            total = self.orange
        elif self.mode == "stop":
            return -1
        else:
            total = self.rouge
        return max(0, total - (t - self.debut))

    def _pilote(self):
        return self.mode in ("manual", "dqn")

    def _vert_pour(self, axe):
        if self.mode != "smart":
            return self.vert
        return min(VERT_MAX_SMART, VERT_BASE_SMART + PAR_VOITURE * self.voitures[axe])

    def _fin_du_vert(self, a, el):
        if self.mode in ("stop", "night"):
            return True
        if el < VERT_MIN:
            return False
        if el >= VERT_MAX:
            return True
        if self._pilote():
            return self.axe_voulu != a
        if self.mode == "smart" and el >= VERT_BASE_SMART and self.voitures[a] == 0 and self.voitures[1 - a] > 0:
            return True
        return el >= self.duree_vert

    def _allumer(self, c1, c2):
        if self.etat != [c1, c2]:
            self.change = True
        self.etat = [c1, c2]

    def _entrer(self, p, t):
        self.phase, self.debut, self._ecoulement, self.change = p, t, t, True
        self._allumer({0: VERT, 1: ORANGE}.get(p, ROUGE), {3: VERT, 4: ORANGE}.get(p, ROUGE))
        if p in (0, 3):
            self.duree_vert = self._vert_pour(p // 3)
