// Secrets pour la simulation Wokwi : le Wi-Fi virtuel de Wokwi s'appelle « Wokwi-GUEST », sans mot de passe.
// Ce fichier ne contient aucun vrai mot de passe : il peut être publié.
#pragma once

#define SECRET_WIFI_SSID "Wokwi-GUEST"
#define SECRET_WIFI_PASS ""
#define SECRET_AP_PASS   "carrefour123"

// MQTT désactivé par défaut. Pour l'essayer dans Wokwi, un courtier public de test :
// #define SECRET_MQTT_HOST "test.mosquitto.org"   (tout le monde peut lire les messages !)
#define SECRET_MQTT_HOST ""
#define SECRET_MQTT_PORT 1883
#define SECRET_MQTT_USER ""
#define SECRET_MQTT_PASS ""
