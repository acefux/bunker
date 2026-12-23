// Crop-steering timetable. Same phases and defaults as facility.service.ts.
#pragma once
#include <Arduino.h>

enum Phase : uint8_t { P0, P1, P2, P3, NIGHT };

struct RoomCfg {
  uint8_t lightsOnHour;  // 0-23
  uint8_t dayHours;      // 1-24
  uint16_t p0Min;        // wait after lights-on
  uint8_t p1Shots;       // 0 = skip P1
  uint16_t p1Every;      // min
  uint16_t p2Every;      // min, 0 = no P2 shots
  uint16_t p2Cutoff;     // min before lights-off to stop
  uint16_t shotSec;      // 0 = room off
};

struct Settings {
  RoomCfg room[2];
  uint8_t autoOn;
};

const uint8_t PARAMS = 8;
struct ParamInfo {
  const char *name;
  const char *unit;
  uint16_t lo, hi, step;
};
extern const ParamInfo PARAM_INFO[PARAMS];

uint16_t getParam(const RoomCfg &c, uint8_t i);
void setParam(RoomCfg &c, uint8_t i, uint16_t v);  // clamps to the legal range

void defaults(Settings &s);
bool valid(const Settings &s);

uint16_t minutesSinceLightsOn(const RoomCfg &c, uint16_t minuteOfDay);
Phase phaseAt(const RoomCfg &c, uint16_t rel);
bool shotDue(const RoomCfg &c, uint16_t rel);
int16_t minutesToNextShot(const RoomCfg &c, uint16_t rel);  // -1 = none
