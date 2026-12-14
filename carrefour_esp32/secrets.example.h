// Modèle : copie ce fichier en "secrets.h" (même dossier) et mets tes identifiants.
// secrets.h est dans .gitignore : ton mot de passe ne sera jamais publié.
#pragma once

#define SECRET_WIFI_SSID "TON_WIFI"
#define SECRET_WIFI_PASS "TON_MOT_DE_PASSE"
// Wi-Fi créé par l'ESP32 si la connexion échoue (au moins 8 caractères)
#define SECRET_AP_PASS   "CHANGE_MOI"

// MQTT (facultatif) : adresse du courtier, par exemple le PC où tourne Mosquitto.
// Laisser "" pour désactiver MQTT (la page web et le pont HTTP marchent sans).
#define SECRET_MQTT_HOST ""          // par exemple "192.168.1.20"
#define SECRET_MQTT_PORT 1883
#define SECRET_MQTT_USER ""          // vide si le courtier n'a pas de mot de passe
#define SECRET_MQTT_PASS ""
