// Just enough Arduino to run the real sketch on a PC. See ../run.sh
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <string>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define F(s) s
#define PSTR(s) s
#define snprintf_P snprintf
#define strcpy_P strcpy
uint32_t millis();
void delay(uint32_t ms);
void digitalWrite(uint8_t pin, uint8_t v);
int digitalRead(uint8_t pin);
void pinMode(uint8_t pin, uint8_t mode);
struct SerialShim {
  std::string log;
  void begin(long) {}
  void print(const char *s) { log += s; }
  void print(char c) { log += c; }
  void print(int v) { log += std::to_string(v); }
  void println(const char *s) { print(s); log += '\n'; }
  void println(char c) { print(c); log += '\n'; }
};
extern SerialShim Serial;
