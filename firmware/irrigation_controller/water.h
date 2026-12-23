// The only code that touches the relays. The pump can run only while a valve
// is open, only one path runs at a time, and every run has a time limit.
#pragma once
#include <Arduino.h>

enum Path : uint8_t { ROOM_A, ROOM_B, RECIRC, NO_PATH };

class Water {
 public:
  void begin();
  bool start(Path p, uint16_t seconds);  // false if busy or the tank is low
  void stop();                           // pump off now, valve follows
  void tick();
  bool busy() const { return state_ != IDLE; }
  Path path() const { return path_; }
  uint16_t secondsLeft() const;
  bool tankLow() const;

 private:
  enum State : uint8_t { IDLE, OPENING, PUMPING, CLOSING };
  State state_ = IDLE;
  Path path_ = NO_PATH;
  uint32_t since_ = 0;
  uint32_t runMs_ = 0;
  void enter(State s);
};
