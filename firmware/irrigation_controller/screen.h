// Talks to the TJC / Nextion screen. The UNO draws everything, so the screen's
// own project is just a blank page and two fonts (see firmware/README.md).
#pragma once
#include <Arduino.h>

enum Font : uint8_t { SMALL = 0, BIG = 1 };  // 16 px and 32 px high
enum Align : uint8_t { LEFT = 0, CENTER = 1, RIGHT = 2 };

class Screen {
 public:
  void begin();
  void tick();                 // read touches, look for a missing screen
  bool online() const { return online_; }
  bool takeReconnect();        // true once after the screen (re)appears
  bool takePress(int16_t &x, int16_t &y);
  bool held() const { return held_; }
  void fill(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
  void text(int16_t x, int16_t y, int16_t w, int16_t h, Font f, uint16_t fg,
            uint16_t bg, Align a, const char *s);
  void dim(uint8_t percent);

 private:
  bool online_ = false, reconnected_ = false, pressed_ = false, held_ = false;
  int16_t x_ = 0, y_ = 0;
  uint8_t buf_[10], n_ = 0, ends_ = 0, missed_ = 0;
  int16_t reply_ = -1;
  uint32_t probed_ = 0;
  void send(const char *cmd);
  bool command(const char *cmd);
  void probe();
  void receive();
  void message();
};
