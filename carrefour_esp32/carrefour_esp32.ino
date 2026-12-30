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
//
// MQTT (facultatif : mettre l'adresse du courtier, par exemple Mosquitto, dans secrets.h) :
//   publie   carrefour/etat            même JSON que /api/status (à chaque changement et chaque seconde, retenu)
//            carrefour/dispo           "en ligne" / "hors ligne" (testament MQTT, retenu)
//   écoute   carrefour/cmd/mode        auto | smart | manual | night | stop | dqn
//            carrefour/cmd/manuel      0 ou 1 (axe au vert en mode Manuel ou DQN)
//            carrefour/cmd/trafic      "n1,n2" véhicules en attente sur l'axe 1 et l'axe 2
//            carrefour/cmd/sumo        "1" (signal de présence de SUMO) ou "1|http://ip:port" ; "0" à l'arrêt
//            carrefour/cmd/sim         1 ou 0 (trafic simulé par l'ESP32)
//            carrefour/cmd/config      "vert,orange,toutrouge" en secondes, par exemple "15,3,2"
// MQTT tourne dans une tâche séparée (cœur 0) : si le courtier ne répond pas, les feux ne se figent jamais.

#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>   // bibliothèque « PubSubClient » (Nick O'Leary), à installer dans l'IDE Arduino
#include "esp_system.h"
#include "feux.h"         // logique et sécurité des feux, testée sur le PC
#include "page.h"
#include "secrets.h"      // identifiants Wi-Fi (non publié) : copier secrets.example.h en secrets.h

#define MODE_TEST false   // true = test LED par LED (non simultané), false = feux normaux

// Anciens secrets.h sans MQTT : MQTT désactivé
#ifndef SECRET_MQTT_HOST
#define SECRET_MQTT_HOST ""
#endif
#ifndef SECRET_MQTT_PORT
#define SECRET_MQTT_PORT 1883
#endif
#ifndef SECRET_MQTT_USER
#define SECRET_MQTT_USER ""
#endif
#ifndef SECRET_MQTT_PASS
#define SECRET_MQTT_PASS ""
#endif

// ---------- Réseau ----------
const char* WIFI_SSID = SECRET_WIFI_SSID;
const char* WIFI_PASS = SECRET_WIFI_PASS;
// Si la connexion échoue, l'ESP32 crée son propre Wi-Fi :
const char* AP_SSID = "Carrefour-ESP32";
const char* AP_PASS = SECRET_AP_PASS;
// Courtier MQTT (chaîne vide = MQTT désactivé)
const char* MQTT_HOST = SECRET_MQTT_HOST;
const uint16_t MQTT_PORT = SECRET_MQTT_PORT;
const char* MQTT_USER = SECRET_MQTT_USER;
const char* MQTT_PASS = SECRET_MQTT_PASS;

// ---------- Broches : {vert, orange, rouge} de chaque feu : À ADAPTER À TES FILS ----------
// Ordre : {vert, orange, rouge}. Noms imprimés sur la carte (Dxx = GPIOxx). Mêmes broches que la maquette et Wokwi.
const int FEU_A[3] = {19, 18, 4};    // A haut-gauche
const int FEU_B[3] = {26, 14, 13};   // B haut-droite
const int FEU_C[3] = {32, 33, 25};   // C bas-droite
const int FEU_D[3] = {21, 22, 23};   // D bas-gauche

const char* NOMS_MODES[NB_MODES] = {"auto", "smart", "manual", "night", "stop", "dqn"};

// ---------- État ----------
WebServer server(80);
Carrefour feux;                 // la logique des feux (feux.h)
bool simTrafic = false;
unsigned long dernierSim = 0;
String urlSumo = "";            // page de SUMO à afficher dans l'interface (envoyée par le pont)

// La logique des feux (loop, cœur 1) et MQTT (tâche, cœur 0) partagent l'état : on le protège par un verrou
SemaphoreHandle_t verrou;
volatile bool mqttConnecte = false;
WiFiClient clientMqtt;
PubSubClient mqtt(clientMqtt);

// ---------- Sorties ----------
// Écrit les 3 broches d'un feu pour la couleur demandée
void ecrireFeu(const int p[3], Couleur c) {
  digitalWrite(p[0], c == VERT);
  digitalWrite(p[1], c == ORANGE);
  digitalWrite(p[2], c == ROUGE);
}

// Les deux feux d'un même axe reçoivent TOUJOURS la même couleur. On n'allume jamais avant d'avoir éteint l'autre axe.
void afficherFeux() {
  static int montre[2] = {-1, -1};
  int premier = feux.etat[0] == VERT ? 1 : 0;      // l'axe qui s'arrête d'abord
  for (int k = 0; k < 2; k++) {
    int a = k == 0 ? premier : 1 - premier;
    if (montre[a] == feux.etat[a]) continue;
    montre[a] = feux.etat[a];
    ecrireFeu(a == 0 ? FEU_A : FEU_B, (Couleur)feux.etat[a]);
    ecrireFeu(a == 0 ? FEU_C : FEU_D, (Couleur)feux.etat[a]);
  }
}

void testBroches() {
  const int* leds[4] = {FEU_A, FEU_B, FEU_C, FEU_D};
  const char* noms[4] = {"A", "B", "C", "D"};
  for (int f = 0; f < 4; f++) {
    for (int c = 0; c < 3; c++) {
      for (int k = 0; k < 4; k++) ecrireFeu(leds[k], ETEINT);
      digitalWrite(leds[f][c], HIGH);
      Serial.printf("Feu %s couleur %d -> broche %d\n", noms[f], c, leds[f][c]);
      delay(1500);
    }
  }
}

// ---------- Logique ----------
void mettreAJour() {
  unsigned long now = millis();
  // Trafic simulé : arrivées aléatoires de véhicules (jamais pendant que SUMO fournit le vrai trafic)
  if (simTrafic && !feux.sumoActif(now) && now - dernierSim >= 1500) {
    dernierSim = now;
    int a = random(2);
    feux.trafic(a, feux.voitures[a] + (int)random(1, 3));
  }
  feux.mettreAJour(now);
  afficherFeux();
}

// ---------- Commandes (partagées par la page web et MQTT) ----------
// Retour : 200 = fait, 400 = demande invalide, 409 = impossible pour l'instant (DQN sans SUMO)
int commandeMode(const String& m) {
  for (int i = 0; i < NB_MODES; i++)
    if (m == NOMS_MODES[i]) {
      if (!feux.changerMode(i, millis())) return 409;
      Serial.printf("Mode : %s\n", NOMS_MODES[i]);
      return 200;
    }
  return 400;
}

// Signal de présence envoyé par le pont SUMO (on=1) ; on=0 à l'arrêt propre
void commandeSumo(bool on, const String& u) {
  feux.signalSumo(on, millis());
  // on n'accepte qu'une adresse http://adresse:port, sans guillemet ni espace
  if (u.length() > 0 && u.length() < 80 && u.startsWith("http://") && u.indexOf('"') < 0 && u.indexOf(' ') < 0 && u.indexOf('<') < 0)
    urlSumo = u;
}

// État complet en JSON (page web, pont SUMO et MQTT)
String etatJson() {
  uint32_t now = millis();
  String j;
  j.reserve(420);
  j = "{\"mode\":\"" + String(NOMS_MODES[feux.mode]) + "\",";
  j += "\"l\":[" + String(feux.etat[0]) + "," + String(feux.etat[1]) + "],";
  j += "\"c\":[" + String(feux.voitures[0]) + "," + String(feux.voitures[1]) + "],";
  j += "\"sim\":" + String(simTrafic ? "true" : "false") + ",";
  j += "\"sumo\":" + String(feux.sumoActif(now) ? "true" : "false") + ",";
  j += "\"url\":\"" + String(feux.sumoActif(now) ? urlSumo : String("")) + "\",";
  j += "\"green\":" + String(feux.dureeVert) + ",";
  j += "\"phase\":" + String(feux.phase) + ",\"rem\":" + String((long)feux.tempsRestant(now)) + ",\"cycles\":" + String(feux.cycles) + ",";
  j += "\"passed\":[" + String(feux.passes[0]) + "," + String(feux.passes[1]) + "],";
  j += "\"cfg\":{\"g\":" + String(feux.vertMs / 1000) + ",\"y\":" + String(feux.orangeMs / 1000) + ",\"r\":" + String(feux.rougeMs / 1000) + "},";
  // santé de la carte, pour le tableau de bord
  bool sta = WiFi.getMode() == WIFI_STA;
  j += "\"sys\":{\"up\":" + String(millis() / 1000) + ",\"rssi\":" + String(sta ? WiFi.RSSI() : 0) + ",\"heap\":" + String(ESP.getFreeHeap());
  j += ",\"mqtt\":" + String(MQTT_HOST[0] == 0 ? "null" : (mqttConnecte ? "true" : "false")) + "}}";
  return j;
}

// ---------- API web ----------
void handleStatus() { server.send(200, "application/json", etatJson()); }

void handleMode() {
  int r = commandeMode(server.arg("m"));
  server.send(r, "text/plain", r == 200 ? "ok" : (r == 409 ? "sumo" : "mode"));
}

void handleManual() { feux.vouloir(server.arg("g").toInt()); server.send(200, "text/plain", "ok"); }

void handleTraffic() { feux.trafic(server.arg("g").toInt(), server.arg("n").toInt()); server.send(200, "text/plain", "ok"); }

void handleSumo() {
  commandeSumo(server.arg("on").toInt() == 1, server.hasArg("url") ? server.arg("url") : String(""));
  server.send(200, "text/plain", "ok");
}

void handleSim() { simTrafic = server.arg("on").toInt() == 1; server.send(200, "text/plain", "ok"); }

void handleConfig() {
  feux.regler(server.arg("green").toInt(), server.arg("yellow").toInt(), server.arg("allred").toInt());
  server.send(200, "text/plain", "ok");
}

// ---------- MQTT ----------
// Message reçu (appelé dans la tâche MQTT) : on prend le verrou avant de toucher à l'état des feux
void recuMqtt(char* topic, byte* charge, unsigned int n) {
  String t(topic), v;
  v.reserve(n);
  for (unsigned int i = 0; i < n; i++) v += (char)charge[i];
  v.trim();
  xSemaphoreTake(verrou, portMAX_DELAY);
  if (t == "carrefour/cmd/mode") commandeMode(v);
  else if (t == "carrefour/cmd/manuel") feux.vouloir(v.toInt());
  else if (t == "carrefour/cmd/trafic") {
    int k = v.indexOf(',');
    if (k > 0) { feux.trafic(0, v.substring(0, k).toInt()); feux.trafic(1, v.substring(k + 1).toInt()); }
  }
  else if (t == "carrefour/cmd/sumo") {
    int k = v.indexOf('|');
    commandeSumo(v.substring(0, k < 0 ? v.length() : k).toInt() == 1, k < 0 ? String("") : v.substring(k + 1));
  }
  else if (t == "carrefour/cmd/sim") simTrafic = v.toInt() == 1;
  else if (t == "carrefour/cmd/config") {
    int a = v.indexOf(','), b = v.indexOf(',', a + 1);
    if (a > 0 && b > a) feux.regler(v.substring(0, a).toInt(), v.substring(a + 1, b).toInt(), v.substring(b + 1).toInt());
  }
  xSemaphoreGive(verrou);
}

void tacheMqtt(void*) {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(recuMqtt);
  mqtt.setBufferSize(768);
  mqtt.setSocketTimeout(2);
  unsigned long dernierEssai = 0, dernierePub = 0, attente = 2000;
  String id = "carrefour-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  for (;;) {
    if (WiFi.status() != WL_CONNECTED && WiFi.getMode() == WIFI_STA) { mqttConnecte = false; vTaskDelay(pdMS_TO_TICKS(500)); continue; }
    if (!mqtt.connected()) {
      mqttConnecte = false;
      if (millis() - dernierEssai >= attente) {
        dernierEssai = millis();
        bool ok = MQTT_USER[0]
          ? mqtt.connect(id.c_str(), MQTT_USER, MQTT_PASS, "carrefour/dispo", 1, true, "hors ligne")
          : mqtt.connect(id.c_str(), "carrefour/dispo", 1, true, "hors ligne");
        if (ok) {
          mqtt.publish("carrefour/dispo", "en ligne", true);
          mqtt.subscribe("carrefour/cmd/#");
          Serial.printf("MQTT connecte a %s:%u\n", MQTT_HOST, MQTT_PORT);
          attente = 2000;
          feux.change = true;
        } else {
          Serial.printf("MQTT : echec (code %d), nouvel essai dans %lu s\n", mqtt.state(), attente / 1000);
          attente = min(attente * 2, 30000UL);   // 2 s, 4 s, 8 s ... 30 s
        }
      }
    } else {
      mqttConnecte = true;
      mqtt.loop();
      if (feux.change || millis() - dernierePub >= 1000) {
        xSemaphoreTake(verrou, portMAX_DELAY);
        feux.change = false;
        String j = etatJson();
        xSemaphoreGive(verrou);
        mqtt.publish("carrefour/etat", j.c_str(), true);
        dernierePub = millis();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// ---------- Setup / loop ----------
void setup() {
  Serial.begin(115200);
  delay(200);
  // Pourquoi la carte a-t-elle (re)démarré ? 1 = mise sous tension, 9 = BROWNOUT (alimentation trop faible),
  // 4/5/6/7 = plantage ou chien de garde. Si on voit 9 ou un plantage en boucle, voir l'alimentation USB.
  Serial.printf("\nDemarrage. Raison du redemarrage : %d\n", (int)esp_reset_reason());
  verrou = xSemaphoreCreateMutex();
  const int* leds[4] = {FEU_A, FEU_B, FEU_C, FEU_D};
  for (int f = 0; f < 4; f++)
    for (int c = 0; c < 3; c++) {
      pinMode(leds[f][c], OUTPUT);
      digitalWrite(leds[f][c], LOW);
    }
  if (MODE_TEST) return;   // en test : pas de Wi-Fi, loop() fait le test des broches

  afficherFeux();   // tout rouge pendant la connexion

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
  feux.demarrer(millis());

  if (MQTT_HOST[0]) xTaskCreatePinnedToCore(tacheMqtt, "mqtt", 6144, nullptr, 1, nullptr, 0);
  else Serial.println("MQTT desactive (SECRET_MQTT_HOST vide dans secrets.h)");
}

void loop() {
  if (MODE_TEST) { testBroches(); return; }
  xSemaphoreTake(verrou, portMAX_DELAY);
  server.handleClient();
  mettreAJour();
  xSemaphoreGive(verrou);
  delay(1);   // laisse respirer la tâche MQTT
}
