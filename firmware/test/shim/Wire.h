#pragma once
#include <cstdint>
uint64_t simMicros();
struct WireShim {  // a DS3231 when `fitted`
  bool fitted = false;
  uint8_t reg[19] = {0};
  int ptr = 0, n = 0;
  int64_t offset = 0;  // seconds between the sim's clock and this one's
  static uint8_t bcd(int v) { return v / 10 << 4 | v % 10; }
  int time() { return (simMicros() / 1000000 + offset) % 86400; }
  void set(int sec) { offset = sec + 86400 - simMicros() / 1000000 % 86400; }
  void latch() { int t = time(); reg[0] = bcd(t % 60); reg[1] = bcd(t / 60 % 60); reg[2] = bcd(t / 3600); }
  void begin() {}
  void setWireTimeout(int, bool) {}
  void beginTransmission(uint8_t) { n = 0; latch(); }
  void write(uint8_t b) { if (n++ == 0) ptr = b; else {
      reg[ptr++ % 19] = b;
      auto d = [](int v) { return (v >> 4) * 10 + (v & 15); };
      set(d(reg[2]) * 3600 + d(reg[1]) * 60 + d(reg[0]));
    }
  }
  uint8_t endTransmission() { return fitted ? 0 : 2; }
  uint8_t requestFrom(uint8_t, uint8_t k) { return fitted ? k : 0; }
  int read() { return reg[ptr++ % 19]; }
};
extern WireShim Wire;
