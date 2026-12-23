#include "water.h"
#include "config.h"

static const uint8_t VALVE[3] = {PIN_ROOM_A, PIN_ROOM_B, PIN_RECIRC};

void Water::begin() {
  const uint8_t pins[] = {PIN_PUMP, PIN_ROOM_A, PIN_ROOM_B, PIN_RECIRC};
  for (uint8_t p : pins) {
    digitalWrite(p, RELAY_OFF);  // set the level first so relays don't click on
    pinMode(p, OUTPUT);
  }
#if USE_FLOAT_SWITCH
  pinMode(PIN_FLOAT, INPUT_PULLUP);
#endif
}

bool Water::tankLow() const {
#if USE_FLOAT_SWITCH
  return digitalRead(PIN_FLOAT) == HIGH;
#else
  return false;
#endif
}

void Water::enter(State s) {
  state_ = s;
  since_ = millis();
}

bool Water::start(Path p, uint16_t seconds) {
  if (busy() || p >= NO_PATH || !seconds || tankLow()) return false;
  if (seconds > MAX_RUN_S) seconds = MAX_RUN_S;
  path_ = p;
  runMs_ = seconds * 1000UL;
  digitalWrite(VALVE[p], RELAY_ON);
  enter(OPENING);
  return true;
}

void Water::stop() {
  digitalWrite(PIN_PUMP, RELAY_OFF);
  if (state_ == OPENING || state_ == PUMPING) enter(CLOSING);
}

void Water::tick() {
  uint32_t t = millis() - since_;
  if ((state_ == OPENING || state_ == PUMPING) && tankLow()) {
    stop();
    return;
  }
  if (state_ == OPENING && t >= VALVE_LEAD_MS) {
    digitalWrite(PIN_PUMP, RELAY_ON);
    enter(PUMPING);
  } else if (state_ == PUMPING && t >= runMs_) {
    stop();
  } else if (state_ == CLOSING && t >= VALVE_LAG_MS) {
    digitalWrite(VALVE[path_], RELAY_OFF);
    path_ = NO_PATH;
    enter(IDLE);
  }
}

uint16_t Water::secondsLeft() const {
  if (state_ == OPENING) return runMs_ / 1000;
  if (state_ != PUMPING) return 0;
  uint32_t t = millis() - since_;
  return t >= runMs_ ? 0 : (runMs_ - t + 999) / 1000;
}
