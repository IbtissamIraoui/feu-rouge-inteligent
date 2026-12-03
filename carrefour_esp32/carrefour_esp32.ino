// Croisement : A haut-gauche (feu 2A du schéma), B haut-droite (1B), C bas-droite (2B), D bas-gauche (1A)
// Feux opposés : Axe 1 = A + C (toujours identiques) ; Axe 2 = B + D (toujours identiques)
// ATTENTION : GPIO 34, 35, 36, 39 sont en ENTRÉE SEULEMENT sur l'ESP32 : elles ne peuvent pas allumer une LED.
//             GPIO 12 est une broche de démarrage : à éviter pour une LED.
//
// Modes : AUTO (cycle fixe), INTELLIGENT (vert adapté au trafic),
//         MANUEL (choix de l'axe vert), NUIT (orange clignotant), STOP (tout rouge),
//         DQN (l'agent d'apprentissage tourne sur le PC avec SUMO et choisit l'axe vert)
// Page de contrôle : http://<IP de l'ESP32>/  (ou 192.168.4.1 en mode point d'accès)
//
// Lien avec SUMO : le script pont_sumo_esp32.py envoie toutes les 0,3 s :
//   /api/sumo?on=1        -> "SUMO connecté" (si le signal s'arrête 3 s, le mode DQN repasse en Intelligent)
//   /api/traffic?g=&n=    -> véhicules en attente réellement comptés dans SUMO
//   /api/manual?g=        -> axe voulu par l'agent DQN (mode DQN)
// et lit /api/status pour allumer les mêmes feux dans SUMO.

#include <WiFi.h>
#include <WebServer.h>
#include "esp_system.h"
#include "page.h"
#include "secrets.h"      // identifiants Wi-Fi (non publié) : copier secrets.example.h en secrets.h

#define MODE_TEST false   // true = test LED par LED (non simultané), false = feux normaux

// ---------- Réseau ----------
const char* WIFI_SSID = SECRET_WIFI_SSID;
const char* WIFI_PASS = SECRET_WIFI_PASS;
// Si la connexion échoue, l'ESP32 crée son propre Wi-Fi :
const char* AP_SSID = "Carrefour-ESP32";
const char* AP_PASS = SECRET_AP_PASS;

// ---------- Broches : {vert, orange, rouge} de chaque feu : À ADAPTER À TES FILS ----------
// Ordre : {vert, orange, rouge}. Noms imprimés sur la carte (Dxx = GPIOxx).
const int FEU_A[3] = {19, 18, 4};    // A haut-gauche : vert D19, orange D18, rouge D4
const int FEU_B[3] = {26, 14, 13};   // B haut-droite : vert D21, orange D22, rouge D23  (pas D12/D35/D34 !)
const int FEU_C[3] = {32, 33, 25};   // C bas-droite  : vert D13, orange D27, rouge D26
const int FEU_D[3] = {21, 22, 23};   // D bas-gauche  : vert D32, orange D25, rouge D33

enum Couleur { VERT, ORANGE, ROUGE, ETEINT };
enum Mode { M_AUTO = 0, M_SMART = 1, M_MANUEL = 2, M_NUIT = 3, M_STOP = 4, M_DQN = 5 };
const int NB_MODES = 6;
const char* NOMS_MODES[] = {"auto", "smart", "manual", "night", "stop", "dqn"};

// ---------- Durées (ms) ----------
unsigned long vertMs    = 5000;
unsigned long orangeMs  = 2000;
unsigned long toutRougeMs = 1000;

// Module intelligent
const unsigned long VERT_MIN   = 5000;
const unsigned long VERT_MAX   = 20000;
const unsigned long PAR_VOITURE = 1000;   // +1 s de vert par véhicule en attente
const unsigned long ECOULEMENT = 2000;    // 1 véhicule passe toutes les 2 s au vert (hors SUMO)
const unsigned long SUMO_DELAI = 3000;    // sans signal de SUMO pendant 3 s : SUMO est considéré déconnecté

// ---------- État ----------
WebServer server(80);
int mode = M_AUTO;
int phase = 0;   // 0: axe1 vert, 1: axe1 orange, 2: tout rouge, 3: axe2 vert, 4: axe2 orange, 5: tout rouge
unsigned long debutPhase = 0, dureeVert = 5000;
Couleur etatAxe[2] = {ROUGE, ROUGE};
int axeManuel = 0;
int voitures[2] = {0, 0};   // véhicules en attente (SUMO, simulés ou curseurs de la page)
bool simTrafic = false;
unsigned long dernierEcoulement = 0, dernierSim = 0, dernierClignote = 0;
unsigned long dernierSumo = 0;   // dernier signal reçu de SUMO (0 = jamais)
String urlSumo = "";            // page de SUMO à afficher dans l'interface (envoyée par le pont)
bool clignoteOn = false;
unsigned long cycles = 0, passes[2] = {0, 0};   // cycles terminés, véhicules passés par axe

// SUMO est-il connecté ? (signal reçu il y a moins de 3 s)
bool sumoActif() { return dernierSumo != 0 && millis() - dernierSumo < SUMO_DELAI; }
// Les modes où un axe est choisi de l'extérieur (page ou agent DQN)
bool modePilote() { return mode == M_MANUEL || mode == M_DQN; }

// ---------- Sorties ----------
// Écrit les 3 broches d'un feu pour la couleur demandée
void ecrireFeu(const int p[3], Couleur c) {
  digitalWrite(p[0], c == VERT);
  digitalWrite(p[1], c == ORANGE);
  digitalWrite(p[2], c == ROUGE);
}

// Les deux feux d'un même axe reçoivent TOUJOURS la même couleur
void axe1(Couleur c) { etatAxe[0] = c; ecrireFeu(FEU_A, c); ecrireFeu(FEU_C, c); }  // A + C
void axe2(Couleur c) { etatAxe[1] = c; ecrireFeu(FEU_B, c); ecrireFeu(FEU_D, c); }  // B + D

// Code envoyé à la page web : 0 rouge, 1 orange, 2 vert, 3 éteint
int codeWeb(Couleur c) {
  switch (c) {
    case ROUGE:  return 0;
    case ORANGE: return 1;
    case VERT:   return 2;
    default:     return 3;
  }
}

void testBroches() {
  const int* feux[4] = {FEU_A, FEU_B, FEU_C, FEU_D};
  const char* noms[4] = {"A", "B", "C", "D"};
  for (int f = 0; f < 4; f++) {
    for (int c = 0; c < 3; c++) {
      for (int k = 0; k < 4; k++) ecrireFeu(feux[k], ETEINT);
      digitalWrite(feux[f][c], HIGH);
      Serial.printf("Feu %s couleur %d -> broche %d\n", noms[f], c, feux[f][c]);
      delay(1500);
    }
  }
}

// ---------- Logique ----------
unsigned long calculVert(int axe) {
  unsigned long d = VERT_MIN + PAR_VOITURE * (unsigned long)voitures[axe];
  if (d > VERT_MAX) d = VERT_MAX;
  return d;
}

// On passe d'abord au rouge l'axe qui s'arrête, puis on active l'autre : jamais deux verts
void entrerPhase(int p) {
  phase = p;
  debutPhase = millis();
  dernierEcoulement = millis();
  switch (p) {
    case 0: axe2(ROUGE);  axe1(VERT);   dureeVert = (mode == M_SMART) ? calculVert(0) : vertMs; break;
    case 1: axe2(ROUGE);  axe1(ORANGE); break;
    case 3: axe1(ROUGE);  axe2(VERT);   dureeVert = (mode == M_SMART) ? calculVert(1) : vertMs; break;
    case 4: axe1(ROUGE);  axe2(ORANGE); break;
    default: axe1(ROUGE); axe2(ROUGE);  break;   // 2 et 5 : tout rouge
  }
}

void changerMode(int m) {
  int ancien = mode;
  mode = m;
  Serial.printf("Mode : %s\n", NOMS_MODES[m]);
  if (m == M_NUIT) { clignoteOn = false; dernierClignote = 0; }
  else if (m == M_STOP) { axe1(ROUGE); axe2(ROUGE); }
  else if (ancien == M_NUIT || ancien == M_STOP) {
    // on repart par un "tout rouge" de sécurité
    entrerPhase((modePilote() && axeManuel == 1) ? 2 : 5);
  } else {
    // on garde la phase en cours : pas de changement brusque des feux
    if (phase == 0 || phase == 3) dureeVert = (m == M_SMART) ? calculVert(phase == 0 ? 0 : 1) : vertMs;
  }
}

void mettreAJour() {
  unsigned long now = millis();

  // Mode DQN sans SUMO : l'agent ne peut plus décider, on revient au mode Intelligent
  if (mode == M_DQN && !sumoActif()) changerMode(M_SMART);

  // Trafic simulé : arrivées aléatoires de véhicules (jamais pendant que SUMO fournit le vrai trafic)
  if (simTrafic && !sumoActif() && now - dernierSim >= 1500) {
    dernierSim = now;
    int a = random(2);
    if (voitures[a] < 30) voitures[a] += random(1, 3);
  }

  if (mode == M_NUIT) {
    if (now - dernierClignote >= 500) {
      dernierClignote = now;
      clignoteOn = !clignoteOn;
      axe1(clignoteOn ? ORANGE : ETEINT);
      axe2(clignoteOn ? ORANGE : ETEINT);
    }
    return;
  }
  if (mode == M_STOP) return;

  unsigned long el = now - debutPhase;

  switch (phase) {
    case 0:
    case 3: {
      int a = (phase == 0) ? 0 : 1;
      // Les véhicules s'écoulent pendant le vert (avec SUMO, ils partent vraiment dans la simulation)
      if (now - dernierEcoulement >= ECOULEMENT) {
        dernierEcoulement = now;
        if (!sumoActif() && voitures[a] > 0) { voitures[a]--; passes[a]++; }
      }
      bool fin = false;
      if (mode == M_AUTO) fin = el >= vertMs;
      else if (mode == M_SMART)
        fin = (el >= dureeVert) || (el >= VERT_MIN && voitures[a] == 0 && voitures[1 - a] > 0);
      else if (modePilote()) fin = (axeManuel != a);
      if (fin) entrerPhase(phase + 1);
      break;
    }
    case 1:
    case 4:
      if (el >= orangeMs) entrerPhase(phase + 1);
      break;
    case 2:
    case 5:
      if (el >= toutRougeMs) {
        int suivante = (phase + 1) % 6;
        if (suivante == 0) cycles++;
        entrerPhase(suivante);
      }
      break;
  }
}

// Temps restant dans la phase en cours (ms), -1 si la durée n'est pas définie
long tempsRestant() {
  if (mode == M_NUIT || mode == M_STOP) return -1;
  long ecoule = (long)(millis() - debutPhase);
  long total;
  switch (phase) {
    case 0:
    case 3:
      if (modePilote()) return -1;
      total = (mode == M_SMART) ? (long)dureeVert : (long)vertMs;
      break;
    case 1:
    case 4: total = (long)orangeMs; break;
    default: total = (long)toutRougeMs; break;
  }
  long reste = total - ecoule;
  return reste < 0 ? 0 : reste;
}

// ---------- API ----------
void handleStatus() {
  String j = "{\"mode\":\"" + String(NOMS_MODES[mode]) + "\",";
  j += "\"l\":[" + String(codeWeb(etatAxe[0])) + "," + String(codeWeb(etatAxe[1])) + "],";
  j += "\"c\":[" + String(voitures[0]) + "," + String(voitures[1]) + "],";
  j += "\"sim\":" + String(simTrafic ? "true" : "false") + ",";
  j += "\"sumo\":" + String(sumoActif() ? "true" : "false") + ",";
  j += "\"url\":\"" + String(sumoActif() ? urlSumo : String("")) + "\",";
  j += "\"green\":" + String(dureeVert) + ",";
  j += "\"phase\":" + String(phase) + ",\"rem\":" + String(tempsRestant()) + ",\"cycles\":" + String(cycles) + ",";
  j += "\"passed\":[" + String(passes[0]) + "," + String(passes[1]) + "],";
  j += "\"cfg\":{\"g\":" + String(vertMs / 1000) + ",\"y\":" + String(orangeMs / 1000) + ",\"r\":" + String(toutRougeMs / 1000) + "}}";
  server.send(200, "application/json", j);
}

void handleMode() {
  String m = server.arg("m");
  bool trouve = false;
  for (int i = 0; i < NB_MODES; i++)
    if (m == NOMS_MODES[i]) {
      // Le mode DQN n'a de sens que si SUMO (donc l'agent) est connecté
      if (i == M_DQN && !sumoActif()) { server.send(409, "text/plain", "sumo"); return; }
      changerMode(i); trouve = true; break;
    }
  server.send(trouve ? 200 : 400, "text/plain", trouve ? "ok" : "mode");
}

void handleManual() {
  axeManuel = constrain(server.arg("g").toInt(), 0, 1);
  server.send(200, "text/plain", "ok");
}

void handleTraffic() {
  int a = constrain(server.arg("g").toInt(), 0, 1);
  voitures[a] = constrain(server.arg("n").toInt(), 0, 30);
  server.send(200, "text/plain", "ok");
}

// Signal de présence envoyé par le pont SUMO (on=1) ; on=0 à l'arrêt propre
void handleSumo() {
  dernierSumo = (server.arg("on").toInt() == 1) ? millis() : 0;
  if (server.hasArg("url")) {
    String u = server.arg("url");
    // on n'accepte qu'une adresse http://adresse:port, sans guillemet ni espace
    if (u.length() < 80 && u.startsWith("http://") && u.indexOf('"') < 0 && u.indexOf(' ') < 0 && u.indexOf('<') < 0) urlSumo = u;
  }
  server.send(200, "text/plain", "ok");
}

void handleSim() {
  simTrafic = server.arg("on").toInt() == 1;
  server.send(200, "text/plain", "ok");
}

void handleConfig() {
  vertMs      = constrain(server.arg("green").toInt(), 3, 30) * 1000UL;
  orangeMs    = constrain(server.arg("yellow").toInt(), 1, 5) * 1000UL;
  toutRougeMs = constrain(server.arg("allred").toInt(), 0, 3) * 1000UL;
  server.send(200, "text/plain", "ok");
}

// ---------- Setup / loop ----------
void setup() {
  Serial.begin(115200);
  delay(200);
  // Pourquoi la carte a-t-elle (re)démarré ? 1 = mise sous tension, 9 = BROWNOUT (alimentation trop faible),
  // 4/5/6/7 = plantage ou chien de garde. Si on voit 9 ou un plantage en boucle, voir l'alimentation USB.
  Serial.printf("\nDemarrage. Raison du redemarrage : %d\n", (int)esp_reset_reason());
  const int* feux[4] = {FEU_A, FEU_B, FEU_C, FEU_D};
  for (int f = 0; f < 4; f++)
    for (int c = 0; c < 3; c++) {
      pinMode(feux[f][c], OUTPUT);
      digitalWrite(feux[f][c], LOW);
    }
  if (MODE_TEST) return;   // en test : pas de Wi-Fi, loop() fait le test des broches

  axe1(ROUGE);
  axe2(ROUGE);

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);   // moins de pic de courant au démarrage du Wi-Fi (évite les redémarrages)
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connexion Wi-Fi");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) { delay(300); Serial.print("."); }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("\nConnecte. Ouvrir : http://"); Serial.println(WiFi.localIP());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.print("\nMode point d'acces. Wi-Fi: "); Serial.print(AP_SSID);
    Serial.print(" -> http://"); Serial.println(WiFi.softAPIP());
  }

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/status", handleStatus);
  server.on("/api/mode", handleMode);
  server.on("/api/manual", handleManual);
  server.on("/api/traffic", handleTraffic);
  server.on("/api/sumo", handleSumo);
  server.on("/api/sim", handleSim);
  server.on("/api/config", handleConfig);
  server.begin();

  randomSeed(esp_random());
  entrerPhase(0);
}

void loop() {
  if (MODE_TEST) { testBroches(); return; }
  server.handleClient();
  mettreAJour();
}
