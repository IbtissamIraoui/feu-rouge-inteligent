// Juste assez d'Arduino pour vérifier sur le PC que carrefour_esp32.ino se compile. Rien n'est exécuté sur une carte.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#define OUTPUT 1
#define LOW 0
#define HIGH 1
#define HEX 16
#define PROGMEM
typedef unsigned char byte;
class String {
 public:
  std::string s;
  String() {}
  String(const char* c) : s(c) {}
  String(int v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned v, int = 10) : s(std::to_string(v)) {}
  String(unsigned long v, int = 10) : s(std::to_string(v)) {}
  void reserve(unsigned) {}
  void trim() {}
  unsigned length() const { return (unsigned)s.size(); }
  long toInt() const { return atol(s.c_str()); }
  const char* c_str() const { return s.c_str(); }
  int indexOf(char c, int d = 0) const { size_t p = s.find(c, (size_t)d); return p == std::string::npos ? -1 : (int)p; }
  bool startsWith(const char* c) const { return s.rfind(c, 0) == 0; }
  String substring(int a, int b = -1) const { return String(s.substr((size_t)a, b < 0 ? std::string::npos : (size_t)(b - a)).c_str()); }
  String& operator+=(const String& o) { s += o.s; return *this; }
  String& operator+=(char c) { s += c; return *this; }
  bool operator==(const char* c) const { return s == c; }
};
inline String operator+(String a, const String& b) { a += b; return a; }
inline String operator+(const char* a, const String& b) { return String(a) + b; }
struct Serie {
  void begin(int) {}
  template <class... A> void printf(const char*, A...) {}
  template <class T> void print(const T&) {}
  template <class T> void println(const T&) {}
};
extern Serie Serial;
unsigned long millis();
void delay(unsigned long);
void pinMode(int, int);
void digitalWrite(int, int);
long random(long);
long random(long, long);
void randomSeed(unsigned long);
uint32_t esp_random();
struct Esp { uint32_t getFreeHeap(); uint64_t getEfuseMac(); };
extern Esp ESP;
typedef void* SemaphoreHandle_t;
SemaphoreHandle_t xSemaphoreCreateMutex();
void xSemaphoreTake(SemaphoreHandle_t, int);
void xSemaphoreGive(SemaphoreHandle_t);
const int portMAX_DELAY = -1;
int pdMS_TO_TICKS(int);
void vTaskDelay(int);
void xTaskCreatePinnedToCore(void (*)(void*), const char*, int, void*, int, void*, int);
using std::min;
