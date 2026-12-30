// Logique des feux, sans rien d'Arduino : l'ESP32 l'utilise et les tests l'exécutent sur le PC (tests/test_feux.py).
// feux.py est la même logique en Python (ESP32 virtuel et SUMO) : un test vérifie qu'elles donnent les mêmes feux.
//
// Règles de sécurité, vraies dans tous les modes, quoi que demandent la page, MQTT ou l'agent DQN :
//   - jamais les deux axes au vert ou à l'orange en même temps (sauf le clignotant de nuit) ;
//   - un vert est toujours suivi de l'orange puis du tout-rouge, même pour Stop et Nuit ;
//   - un vert dure au moins VERT_MIN (sauf Stop et Nuit) et au plus VERT_MAX ;
//   - l'orange et le tout-rouge ne descendent jamais sous ORANGE_MIN et ROUGE_MIN.
#pragma once
#include <stdint.h>

enum Couleur { ROUGE = 0, ORANGE = 1, VERT = 2, ETEINT = 3 };   // codes envoyés à la page web
enum Mode { M_AUTO = 0, M_SMART = 1, M_MANUEL = 2, M_NUIT = 3, M_STOP = 4, M_DQN = 5 };
const int NB_MODES = 6;

// Durées en ms
const uint32_t VERT_MIN = 5000, VERT_MAX = 60000;
const uint32_t ORANGE_MIN = 3000, ORANGE_MAX = 5000;
const uint32_t ROUGE_MIN = 2000, ROUGE_MAX = 4000;      // 2 s : le temps de traverser 27 m à 50 km/h
// Mode Intelligent : 10 s de vert + 0,5 s par véhicule en attente, 20 s au plus (réglé dans SUMO)
const uint32_t VERT_BASE_SMART = 10000, PAR_VOITURE = 500, VERT_MAX_SMART = 20000;
const uint32_t ECOULEMENT = 2000;                       // hors SUMO, 1 véhicule passe toutes les 2 s au vert
const uint32_t CLIGNOTEMENT = 500;
const uint32_t SUMO_DELAI = 3000;                       // sans signal pendant 3 s, SUMO est déconnecté

class Carrefour {
 public:
  int mode = M_AUTO;
  int phase = 0;   // 0: axe 1 vert, 1: axe 1 orange, 2: tout rouge, 3: axe 2 vert, 4: axe 2 orange, 5: tout rouge
  uint32_t vertMs = 10000, orangeMs = ORANGE_MIN, rougeMs = ROUGE_MIN, dureeVert = 10000;
  int etat[2] = {ROUGE, ROUGE};
  int axeVoulu = 0;                                     // modes Manuel et DQN
  int voitures[2] = {0, 0};
  uint32_t cycles = 0, passes[2] = {0, 0};
  bool change = true;                                   // un feu ou le mode a changé

  void demarrer(uint32_t t) { entrer(5, t); }           // la carte s'allume toujours par un tout-rouge

  void signalSumo(bool present, uint32_t t) { sumoVu = present; dernierSumo = t; }
  bool sumoActif(uint32_t t) const { return sumoVu && t - dernierSumo < SUMO_DELAI; }

  // false : le mode DQN est refusé tant que SUMO (donc l'agent) n'est pas connecté
  bool changerMode(int m, uint32_t t) {
    if (m == M_DQN && !sumoActif(t)) return false;
    bool arrete = clignote || (mode == M_STOP && (phase == 2 || phase == 5));
    mode = m;
    change = true;
    if (arrete && m != M_STOP && m != M_NUIT) {
      clignote = false;
      entrer(pilote() && axeVoulu == 1 ? 2 : 5, t);     // on repart par un tout-rouge
    } else if (clignote && m == M_STOP) {
      clignote = false;
      entrer(5, t);
    } else if (phase == 0 || phase == 3) {
      dureeVert = vertPour(phase == 0 ? 0 : 1);
    }
    return true;
  }

  void vouloir(int axe) { axeVoulu = axe == 1 ? 1 : 0; }
  void trafic(int axe, int n) { voitures[axe == 1 ? 1 : 0] = n < 0 ? 0 : (n > 30 ? 30 : n); }

  void regler(int vert, int orange, int rouge) {        // secondes
    vertMs = borner(vert, VERT_MIN, VERT_MAX);
    orangeMs = borner(orange, ORANGE_MIN, ORANGE_MAX);
    rougeMs = borner(rouge, ROUGE_MIN, ROUGE_MAX);
    if (phase == 0 || phase == 3) dureeVert = vertPour(phase == 0 ? 0 : 1);
    change = true;
  }

  void mettreAJour(uint32_t t) {
    if (mode == M_DQN && !sumoActif(t)) changerMode(M_SMART, t);
    if (clignote) {
      if (t - debut >= CLIGNOTEMENT) { debut = t; allumer(etat[0] == ORANGE ? ETEINT : ORANGE, etat[0] == ORANGE ? ETEINT : ORANGE); }
      return;
    }
    uint32_t el = t - debut;
    if (phase == 0 || phase == 3) {
      int a = phase == 0 ? 0 : 1;
      if (t - dernierEcoulement >= ECOULEMENT) {        // avec SUMO, les voitures partent vraiment dans la simulation
        dernierEcoulement = t;
        if (!sumoActif(t) && voitures[a] > 0) { voitures[a]--; passes[a]++; }
      }
      if (finDuVert(a, el)) entrer(phase + 1, t);
    } else if (phase == 1 || phase == 4) {
      if (el >= orangeMs) entrer(phase + 1, t);
    } else if (el >= rougeMs && mode != M_STOP) {
      if (mode == M_NUIT) { clignote = true; debut = t; allumer(ORANGE, ORANGE); return; }
      if (phase == 5) cycles++;
      entrer((phase + 1) % 6, t);
    }
  }

  // ms avant la fin de la phase, -1 si elle n'est pas connue
  int32_t tempsRestant(uint32_t t) const {
    uint32_t total;
    if (clignote) return -1;
    if (phase == 0 || phase == 3) {
      if (pilote() || mode == M_STOP || mode == M_NUIT) return -1;
      total = dureeVert;
    } else if (phase == 1 || phase == 4) total = orangeMs;
    else { if (mode == M_STOP) return -1; total = rougeMs; }
    uint32_t el = t - debut;
    return el >= total ? 0 : (int32_t)(total - el);
  }

 private:
  uint32_t debut = 0, dernierEcoulement = 0, dernierSumo = 0;
  bool sumoVu = false, clignote = false;

  bool pilote() const { return mode == M_MANUEL || mode == M_DQN; }   // l'axe est choisi de l'extérieur

  static uint32_t borner(int secondes, uint32_t bas, uint32_t haut) {
    if (secondes < 0) return bas;
    if (secondes > 1000) return haut;
    uint32_t v = (uint32_t)secondes * 1000;
    return v < bas ? bas : (v > haut ? haut : v);
  }

  uint32_t vertPour(int axe) const {
    if (mode != M_SMART) return vertMs;
    uint32_t d = VERT_BASE_SMART + PAR_VOITURE * (uint32_t)voitures[axe];
    return d > VERT_MAX_SMART ? VERT_MAX_SMART : d;
  }

  bool finDuVert(int a, uint32_t el) const {
    if (mode == M_STOP || mode == M_NUIT) return true;  // on arrête tout de suite, mais par l'orange
    if (el < VERT_MIN) return false;
    if (el >= VERT_MAX) return true;
    if (pilote()) return axeVoulu != a;
    if (mode == M_SMART && el >= VERT_BASE_SMART && voitures[a] == 0 && voitures[1 - a] > 0) return true;
    return el >= dureeVert;
  }

  void allumer(int c1, int c2) {
    if (etat[0] != c1 || etat[1] != c2) change = true;
    etat[0] = c1;
    etat[1] = c2;
  }

  void entrer(int p, uint32_t t) {
    phase = p;
    debut = dernierEcoulement = t;
    change = true;
    allumer(p == 0 ? VERT : (p == 1 ? ORANGE : ROUGE), p == 3 ? VERT : (p == 4 ? ORANGE : ROUGE));
    if (p == 0 || p == 3) dureeVert = vertPour(p == 0 ? 0 : 1);
  }
};
