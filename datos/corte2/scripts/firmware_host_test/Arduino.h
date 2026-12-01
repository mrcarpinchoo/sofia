// Minimal HOST stub of Arduino.h for compiling SOFIA_Tracking.ino on a PC.
// This is NOT the ESP32 toolchain.  It exists only to exercise the parser and motion logic.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdarg>
#include <deque>
#include <string>
#include <vector>
#include <utility>
#ifndef PI
#define PI 3.14159265358979323846
#endif
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define SERIAL_8N1 0x800001c
static uint32_t g_ms = 0;                       // virtual clock (ms)
static uint32_t g_dir485 = 0;                   // last DIR pin state
static inline uint32_t millis() { return g_ms; }
static inline void delay(uint32_t ms) { g_ms += ms; }
static inline void delayMicroseconds(unsigned) {}
static inline void pinMode(int, int) {}
static inline void digitalWrite(int pin, int v) { if (pin == 25) g_dir485 = v; }
struct Stream { virtual ~Stream() {} virtual int available() = 0; virtual int read() = 0; };
struct HardwareSerial : Stream {
  int id; std::deque<char> rx; std::vector<std::pair<uint32_t, std::string>> lines; std::string partial;
  HardwareSerial(int i = 0) : id(i) {}
  void begin(unsigned long, uint32_t = 0, int8_t = -1, int8_t = -1) {}
  int available() override { return (int)rx.size(); }
  int read() override { if (rx.empty()) return -1; char c = rx.front(); rx.pop_front(); return (unsigned char)c; }
  void emit(const std::string& s) { for (char c : s) { if (c == '\n') { lines.push_back({g_ms, partial}); partial.clear(); } else partial += c; } }
  void println(const char* s) { emit(std::string(s) + "\n"); }
  int printf(const char* fmt, ...) { char b[256]; va_list ap; va_start(ap, fmt); int n = vsnprintf(b, sizeof b, fmt, ap); va_end(ap); emit(b); return n; }
  void flush() {}
  void inject(const std::string& s) { for (char c : s) rx.push_back(c); }
};
static HardwareSerial Serial(0);
