// Minimal HOST stub of Wire.h: decodes PCA9685 register writes issued by the firmware.
#pragma once
#include "Arduino.h"
struct PcaEvent { uint32_t ms; uint8_t addr; int ch; int count; bool fullOff; int reg; int val; };
struct TwoWire {
  uint8_t addr = 0; std::vector<uint8_t> buf; std::vector<PcaEvent> ev; uint8_t failAddr = 0;
  bool begin(int, int, uint32_t) { return true; }
  void setTimeOut(uint16_t) {}
  void beginTransmission(uint8_t a) { addr = a; buf.clear(); }
  size_t write(uint8_t b) { buf.push_back(b); return 1; }
  uint8_t endTransmission() {
    if (failAddr && addr == failAddr) return 4;
    if (buf.size() == 5 && buf[0] >= 0x06 && buf[0] <= 0x45 && ((buf[0] - 6) % 4) == 0) {
      int ch = (buf[0] - 6) / 4; int off = buf[3] | ((buf[4] & 0x0F) << 8);
      ev.push_back({g_ms, addr, ch, off, (buf[4] & 0x10) != 0, -1, 0});
    } else if (buf.size() == 2) ev.push_back({g_ms, addr, -1, 0, false, buf[0], buf[1]});
    return 0;
  }
};
static TwoWire Wire;
