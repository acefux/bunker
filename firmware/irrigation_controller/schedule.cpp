#include "schedule.h"

const ParamInfo PARAM_INFO[PARAMS] = {
    {"Lights on", ":00", 0, 23, 1},   {"Day length", " h", 1, 24, 1},
    {"P0 wait", " min", 0, 240, 5},   {"P1 shots", "", 0, 30, 1},
    {"P1 every", " min", 5, 120, 5},  {"P2 every", " min", 0, 480, 5},
    {"P2 stop early", " min", 0, 480, 10}, {"Shot length", " s", 0, 600, 5},
};

uint16_t getParam(const RoomCfg &c, uint8_t i) {
  switch (i) {
    case 0: return c.lightsOnHour;
    case 1: return c.dayHours;
    case 2: return c.p0Min;
    case 3: return c.p1Shots;
    case 4: return c.p1Every;
    case 5: return c.p2Every;
    case 6: return c.p2Cutoff;
    default: return c.shotSec;
  }
}

void setParam(RoomCfg &c, uint8_t i, uint16_t v) {
  const ParamInfo &p = PARAM_INFO[i];
  if (v < p.lo) v = p.lo;
  if (v > p.hi) v = p.hi;
  switch (i) {
    case 0: c.lightsOnHour = v; break;
    case 1: c.dayHours = v; break;
    case 2: c.p0Min = v; break;
    case 3: c.p1Shots = v; break;
    case 4: c.p1Every = v; break;
    case 5: c.p2Every = v; break;
    case 6: c.p2Cutoff = v; break;
    default: c.shotSec = v; break;
  }
}

void defaults(Settings &s) {
  s.room[0] = {6, 12, 60, 9, 20, 60, 120, 30};
  s.room[1] = {18, 12, 60, 9, 20, 60, 120, 30};
  s.autoOn = 0;  // never water by itself until someone has turned it on
}

bool valid(const Settings &s) {
  if (s.autoOn > 1) return false;
  for (uint8_t r = 0; r < 2; r++)
    for (uint8_t i = 0; i < PARAMS; i++) {
      uint16_t v = getParam(s.room[r], i);
      if (v < PARAM_INFO[i].lo || v > PARAM_INFO[i].hi) return false;
    }
  return true;
}

uint16_t minutesSinceLightsOn(const RoomCfg &c, uint16_t m) {
  return (m + 1440 - c.lightsOnHour * 60) % 1440;
}

Phase phaseAt(const RoomCfg &c, uint16_t rel) {
  uint16_t day = c.dayHours * 60;
  if (rel >= day) return NIGHT;
  if (rel < c.p0Min) return P0;
  if (rel < c.p0Min + c.p1Shots * c.p1Every) return P1;
  if (rel + c.p2Cutoff < day) return P2;
  return P3;
}

// Worked out from the clock alone, so a power cut can't repeat or skew shots.
bool shotDue(const RoomCfg &c, uint16_t rel) {
  if (!c.shotSec) return false;
  switch (phaseAt(c, rel)) {
    case P1: return (rel - c.p0Min) % c.p1Every == 0;
    case P2:
      return c.p2Every && (rel - c.p0Min - c.p1Shots * c.p1Every) % c.p2Every == 0;
    default: return false;
  }
}

int16_t minutesToNextShot(const RoomCfg &c, uint16_t rel) {
  if (!c.shotSec) return -1;
  for (int16_t i = 1; i <= 1440; i++)
    if (shotDue(c, (rel + i) % 1440)) return i;
  return -1;
}
