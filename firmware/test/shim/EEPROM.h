#pragma once
#include <cstring>
struct EEPROMShim {
  unsigned char d[1024];
  template <class T> void get(int a, T &t) { memcpy(&t, d + a, sizeof t); }
  template <class T> void put(int a, const T &t) { memcpy(d + a, &t, sizeof t); }
};
extern EEPROMShim EEPROM;
