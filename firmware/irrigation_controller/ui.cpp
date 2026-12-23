#include "ui.h"
#include "config.h"

#define RGB(r, g, b) ((uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3))
static const uint16_t BG = RGB(10, 16, 20), CARD = RGB(26, 38, 46), KEY = RGB(44, 62, 74),
                      INK = RGB(240, 246, 248), MUTED = RGB(150, 172, 184),
                      GREEN = RGB(24, 128, 72), BLUE = RGB(16, 96, 176),
                      RED = RGB(184, 40, 40), AMBER = RGB(255, 190, 60);

enum Page : uint8_t { HOME, MANUAL, SETUP };
enum Tab : uint8_t { TAB_A, TAB_B, TAB_CLOCK };
static Page page = HOME;
static Tab tab = TAB_A;
static uint8_t sheet = 0;  // Setup shows 4 of a room's 8 values at a time
static bool redraw = true, dimmed = false;
static uint32_t lastTouch = 0, lastRefresh = 0, repeatAt = 0;
static int16_t clockEdit = -1;

// A field is sent only when its text or color changes, so nothing flickers.
static uint16_t shown[12];
static void field(Screen &s, uint8_t id, int16_t x, int16_t y, int16_t w, int16_t h,
                  Font f, uint16_t fg, uint16_t bg, Align a, const char *t) {
  uint16_t k = 5381 + fg * 7 + bg * 13;
  for (const char *p = t; *p; p++) k = k * 33 + (uint8_t)*p;
  if (k == 0) k = 1;
  if (shown[id] == k) return;
  shown[id] = k;
  s.text(x, y, w, h, f, fg, bg, a, t);
}

static void button(Screen &s, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t bg,
                   const char *t, Font f = SMALL) {
  s.text(x, y, w, h, f, INK, bg, CENTER, t);
}
static bool hit(int16_t px, int16_t py, int16_t x, int16_t y, int16_t w, int16_t h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}
static void go(Page p) {
  page = p;
  sheet = 0;
  clockEdit = -1;
  redraw = true;
}

// --- Home --------------------------------------------------------------------
static const char *const PHASE_NAME[] = {"P0", "P1", "P2", "P3", "NIGHT"};

static void homeRoom(Screen &s, uint8_t r) {
  const RoomCfg &c = settings.room[r];
  int16_t x = 8 + r * 156;
  char big[12], sub[20], cnt[20];
  uint16_t ink = INK;
  uint16_t rel = minutesSinceLightsOn(c, wallClock.minuteOfDay());
  if (water.busy() && water.path() == (Path)r) {
    snprintf_P(big, sizeof big, PSTR("%u s"), water.secondsLeft());
    strcpy_P(sub, PSTR("WATERING"));
    ink = AMBER;
  } else if (!c.shotSec) {
    strcpy_P(big, PSTR("OFF"));
    strcpy_P(sub, PSTR("Shot length is 0"));
    ink = MUTED;
  } else if (!wallClock.isSet()) {
    strcpy_P(big, PSTR("--"));
    strcpy_P(sub, PSTR("Set the clock"));
    ink = AMBER;
  } else {
    strcpy(big, PHASE_NAME[phaseAt(c, rel)]);
    int16_t n = minutesToNextShot(c, rel);
    if (!settings.autoOn) strcpy_P(sub, PSTR("Auto is off"));
    else if (n < 0) strcpy_P(sub, PSTR("No shots set"));
    else if (n < 60) snprintf_P(sub, sizeof sub, PSTR("Next in %d min"), n);
    else snprintf_P(sub, sizeof sub, PSTR("Next in %dh %02d"), n / 60, n % 60);
  }
  snprintf_P(cnt, sizeof cnt, PSTR("Shots today: %u"), shotsToday[r]);
  field(s, 2 + r * 3, x + 6, 74, 136, 36, BIG, ink, CARD, CENTER, big);
  field(s, 3 + r * 3, x + 6, 118, 136, 20, SMALL, INK, CARD, CENTER, sub);
  field(s, 4 + r * 3, x + 6, 142, 136, 20, SMALL, MUTED, CARD, CENTER, cnt);
}

static void header(Screen &s) {
  char t[8] = "--:--";
  uint16_t m = wallClock.minuteOfDay();
  if (wallClock.isSet()) snprintf_P(t, sizeof t, PSTR("%02u:%02u"), m / 60, m % 60);
  field(s, 0, 256, 6, 56, 24, SMALL, INK, BG, RIGHT, t);
  const char *msg = "IRRIGATION";
  uint16_t c = MUTED;
  if (water.tankLow()) {
    msg = "TANK LOW - PUMP OFF";
    c = AMBER;
  } else if (water.busy() && water.path() == RECIRC) {
    msg = "RECIRCULATING";
    c = AMBER;
  }
  field(s, 1, 8, 6, 200, 24, SMALL, c, BG, LEFT, msg);
}

static void drawHome(Screen &s) {
  for (uint8_t r = 0; r < 2; r++) {
    int16_t x = 8 + r * 156;
    s.fill(x, 38, 148, 132, CARD);
    s.text(x + 6, 46, 136, 20, SMALL, MUTED, CARD, CENTER, r ? "ROOM B" : "ROOM A");
  }
  button(s, 8, 180, 96, 52, settings.autoOn ? GREEN : RED,
         settings.autoOn ? "AUTO ON" : "AUTO OFF");
  button(s, 112, 180, 96, 52, KEY, "MANUAL");
  button(s, 216, 180, 96, 52, KEY, "SETUP");
}

static void touchHome(int16_t x, int16_t y) {
  if (y < 176) return;
  if (x < 108) {
    setAuto(!settings.autoOn);
    redraw = true;
  } else {
    tab = TAB_A;
    go(x < 212 ? MANUAL : SETUP);
  }
}

// --- Manual ------------------------------------------------------------------
static void refreshManual(Screen &s) {
  char t[24];
  uint8_t on = water.busy() ? water.path() : NO_PATH;
  static const char *const NAME[] = {"ROOM A", "ROOM B", "RECIRC"};
  for (uint8_t i = 0; i < 3; i++)
    field(s, 2 + i, 8 + i * 104, 40, 96, 64, SMALL, INK, on == i ? BLUE : KEY, CENTER,
          NAME[i]);
  if (on == NO_PATH) strcpy_P(t, PSTR("Everything is off"));
  else snprintf_P(t, sizeof t, PSTR("%s: %u s left"), NAME[on], water.secondsLeft());
  field(s, 5, 8, 116, 304, 32, SMALL, on == NO_PATH ? MUTED : AMBER, BG, CENTER, t);
}
static void drawManual(Screen &s) {
  button(s, 8, 164, 200, 68, RED, "STOP", BIG);
  button(s, 216, 164, 96, 68, KEY, "BACK");
}
static void touchManual(int16_t x, int16_t y) {
  if (y >= 156) {
    if (x < 212) stopAll();
    else go(HOME);
  } else if (y >= 34 && y < 110) {
    uint8_t p = x < 108 ? 0 : x < 212 ? 1 : 2;
    uint16_t sec = p == RECIRC ? MANUAL_RECIRC_S : settings.room[p].shotSec;
    if (p != RECIRC && !sec) sec = 10;  // short test shot for a room that's off
    water.start((Path)p, sec);
  }
}

// --- Setup -------------------------------------------------------------------
const int16_t ROW_Y = 40, ROW_H = 38;

static void refreshSetup(Screen &s) {
  char t[12];
  if (tab == TAB_CLOCK) {
    if (clockEdit < 0) clockEdit = wallClock.isSet() ? wallClock.minuteOfDay() : 720;
    snprintf_P(t, sizeof t, PSTR("%02d"), clockEdit / 60);
    field(s, 2, 112, 48, 96, 48, BIG, INK, CARD, CENTER, t);
    snprintf_P(t, sizeof t, PSTR("%02d"), clockEdit % 60);
    field(s, 3, 112, 104, 96, 48, BIG, INK, CARD, CENTER, t);
    return;
  }
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t p = sheet * 4 + i;
    uint16_t v = getParam(settings.room[tab], p);
    if (!v && (p == 3 || p == 5 || p == 7)) strcpy_P(t, PSTR("OFF"));
    else snprintf_P(t, sizeof t, PSTR("%u%s"), v, PARAM_INFO[p].unit);
    field(s, 2 + i, 176, ROW_Y + i * ROW_H, 80, ROW_H - 4, SMALL, INK, CARD, CENTER, t);
  }
}

static void drawSetup(Screen &s) {
  static const char *const TABS[] = {"ROOM A", "ROOM B", "CLOCK"};
  for (uint8_t i = 0; i < 3; i++)
    button(s, 4 + i * 105, 2, 102, 32, i == tab ? BLUE : KEY, TABS[i]);
  if (tab == TAB_CLOCK) {
    for (uint8_t i = 0; i < 2; i++) {
      s.text(8, 48 + i * 56, 36, 48, SMALL, MUTED, BG, LEFT, i ? "Min" : "Hour");
      button(s, 48, 48 + i * 56, 60, 48, KEY, "-", BIG);
      button(s, 212, 48 + i * 56, 60, 48, KEY, "+", BIG);
    }
    s.text(8, 160, 304, 24, SMALL, wallClock.hasRtc() ? MUTED : AMBER, BG, CENTER,
           wallClock.hasRtc() ? "Kept by the clock module" : "Lost if the power goes out");
    button(s, 4, 196, 154, 40, GREEN, "SET CLOCK");
  } else {
    for (uint8_t i = 0; i < 4; i++) {
      int16_t y = ROW_Y + i * ROW_H;
      s.text(8, y, 110, ROW_H - 4, SMALL, INK, BG, LEFT, PARAM_INFO[sheet * 4 + i].name);
      button(s, 122, y, 50, ROW_H - 4, KEY, "-", BIG);
      button(s, 260, y, 52, ROW_H - 4, KEY, "+", BIG);
    }
    button(s, 4, 196, 154, 40, KEY, sheet ? "PAGE 1" : "PAGE 2");
  }
  button(s, 162, 196, 154, 40, KEY, "DONE");
}

static void touchSetup(int16_t x, int16_t y, bool repeat) {
  if (y >= 194) {
    if (repeat) return;
    if (x >= 160) {
      go(HOME);
    } else if (tab == TAB_CLOCK) {
      wallClock.setMinute(clockEdit);
      go(HOME);
    } else {
      sheet ^= 1;
      redraw = true;
    }
  } else if (y < 37) {
    if (repeat) return;
    Tab t = (Tab)(x < 108 ? 0 : x < 213 ? 1 : 2);
    go(SETUP);
    tab = t;
  } else if (tab == TAB_CLOCK) {
    int8_t d = hit(x, y, 48, 44, 62, 112) ? -1 : hit(x, y, 210, 44, 64, 112) ? 1 : 0;
    if (!d || clockEdit < 0) return;
    if (y < 100) clockEdit = (clockEdit + 1440 + d * 60) % 1440;
    else clockEdit = clockEdit / 60 * 60 + (clockEdit % 60 + 60 + d) % 60;
  } else {
    int8_t d = x >= 120 && x < 174 ? -1 : x >= 258 ? 1 : 0;
    uint8_t row = (y - ROW_Y) / ROW_H;
    if (!d || y < ROW_Y || row > 3) return;
    uint8_t p = sheet * 4 + row;
    RoomCfg &c = settings.room[tab];
    uint16_t v = getParam(c, p), step = PARAM_INFO[p].step;
    setParam(c, p, d > 0 ? v + step : v > step ? v - step : 0);
    settingsChanged();
  }
}

// -----------------------------------------------------------------------------
static void touch(int16_t x, int16_t y, bool repeat) {
  if (page == SETUP) touchSetup(x, y, repeat);
  else if (repeat) return;
  else if (page == HOME) touchHome(x, y);
  else touchManual(x, y);
}

void uiTick(Screen &s) {
  static int16_t x, y;
  if (s.takeReconnect()) {
    redraw = true;
    dimmed = false;
    lastTouch = millis();
    s.dim(100);
  }
  if (!s.online()) return;

  bool changed = false;
  if (s.takePress(x, y)) {
    lastTouch = millis();
    repeatAt = lastTouch + 500;
    if (dimmed) {  // the first touch only wakes the screen
      dimmed = false;
      repeatAt = lastTouch + 60000UL;
      s.dim(100);
    } else {
      touch(x, y, false);
      changed = true;
    }
  } else if (s.held() && (int32_t)(millis() - repeatAt) >= 0 &&
             millis() - lastTouch < 10000) {  // hold + or - to run through values
    repeatAt = millis() + 120;
    touch(x, y, true);
    changed = true;
  }
  if (!dimmed && millis() - lastTouch > DIM_AFTER_MS) {
    dimmed = true;
    if (page != HOME) go(HOME);
    s.dim(12);
  }

  if (redraw) {
    redraw = false;
    memset(shown, 0, sizeof shown);
    s.fill(0, 0, 320, 240, BG);
    if (page == HOME) drawHome(s);
    else if (page == MANUAL) drawManual(s);
    else drawSetup(s);
    changed = true;
  }
  if (changed || millis() - lastRefresh >= 500) {
    lastRefresh = millis();
    if (page == HOME) {
      header(s);
      homeRoom(s, 0);
      homeRoom(s, 1);
    } else if (page == MANUAL) {
      header(s);
      refreshManual(s);
    } else {
      refreshSetup(s);
    }
  }
}
