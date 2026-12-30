#pragma once
#include "Arduino.h"
struct WebServer {
  explicit WebServer(int) {}
  void on(const char*, std::function<void()>); void begin(); void handleClient();
  void send(int, const char*, const String&); void send_P(int, const char*, const char*);
  String arg(const char*); bool hasArg(const char*);
};
