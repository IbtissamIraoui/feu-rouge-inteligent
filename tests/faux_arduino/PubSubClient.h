#pragma once
#include "WiFi.h"
struct PubSubClient {
  explicit PubSubClient(WiFiClient&) {}
  void setServer(const char*, int); void setCallback(void (*)(char*, byte*, unsigned)); void setBufferSize(int); void setSocketTimeout(int);
  bool connected(); void loop(); int state();
  bool connect(const char*, const char*, int, bool, const char*);
  bool connect(const char*, const char*, const char*, const char*, int, bool, const char*);
  bool publish(const char*, const char*, bool); bool subscribe(const char*);
};
