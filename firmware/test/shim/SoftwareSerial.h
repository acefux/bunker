#pragma once
#include "Arduino.h"
struct SoftwareSerial {  // a TJC screen when `plugged`
  SoftwareSerial(int, int);
  bool plugged = true;
  long baud = 0, screenBaud = 9600;
  bool sendxy = false;
  std::string cmd;
  int ends = 0;
  std::deque<uint8_t> rx;
  void begin(long b) { baud = b; }
  void flush() {}
  void print(const char *s) { while (*s) write((uint8_t)*s++); }
  void write(uint8_t b);
  int available() { return rx.size(); }
  int read() { int b = rx.front(); rx.pop_front(); return b; }
  void reply(std::initializer_list<int> v) { for (int b : v) rx.push_back(b); }
};
extern SoftwareSerial *screenSim;
