#pragma once
#include "Arduino.h"
enum { WL_CONNECTED = 3, WIFI_STA = 1, WIFI_AP = 2, WIFI_POWER_11dBm = 44 };
struct Adresse {};
struct Reseau {
  int getMode(); int status(); int RSSI(); void mode(int); void setTxPower(int); void begin(const char*, const char*);
  Adresse localIP(); Adresse softAPIP(); void softAP(const char*, const char*);
};
extern Reseau WiFi;
struct WiFiClient {};
