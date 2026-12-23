// Bunker irrigation controller: UNO R3 + 4-channel relay + TJC3224T028 screen.
// Pins are in config.h. Set-up is in firmware/README.md.
#include <EEPROM.h>
#include <avr/wdt.h>
#include "clock.h"
#include "config.h"
#include "schedule.h"
#include "screen.h"
#include "ui.h"
#include "water.h"

Settings settings;
Water water;
Clock wallClock;
Screen screen;
uint8_t shotsToday[2] = {0, 0};

static bool waiting[2] = {false, false};  // due, but the pump is busy
static uint16_t lastMinute = 0xFFFF;
static bool unsaved = false;
static uint32_t changedAt = 0;

const uint16_t MAGIC = 0xB042;

static uint16_t checksum(const Settings &s) {
  uint16_t k = MAGIC;
  const uint8_t *p = (const uint8_t *)&s;
  for (uint8_t i = 0; i < sizeof s; i++) k = k * 33 + p[i];
  return k;
}
static void loadSettings() {
  uint16_t k;
  EEPROM.get(0, k);
  EEPROM.get(2, settings);
  if (k != checksum(settings) || !valid(settings)) defaults(settings);
}
static void saveSettings() {
  unsaved = false;
  EEPROM.put(0, checksum(settings));  // put() only writes bytes that changed
  EEPROM.put(2, settings);
}
void settingsChanged() {
  unsaved = true;
  changedAt = millis();
}

void stopAll() {
  waiting[0] = waiting[1] = false;
  water.stop();
}
void setAuto(bool on) {
  settings.autoOn = on;
  if (!on) stopAll();
  settingsChanged();
}

static void scheduleTick() {
  if (!wallClock.isSet()) return;
  uint16_t m = wallClock.minuteOfDay();
  if (m != lastMinute) {
    // Act only when the clock ticks over by one minute. Starting up or changing
    // the time just takes note of it, so neither can fire or repeat a shot.
    bool ticked = lastMinute != 0xFFFF && m == (lastMinute + 1) % 1440;
    lastMinute = m;
    for (uint8_t r = 0; ticked && r < 2; r++) {
      uint16_t rel = minutesSinceLightsOn(settings.room[r], m);
      if (rel == 0) shotsToday[r] = 0;
      if (settings.autoOn && shotDue(settings.room[r], rel)) waiting[r] = true;
    }
  }
  for (uint8_t r = 0; r < 2; r++)
    if (waiting[r] && !water.busy()) {
      waiting[r] = false;
      if (water.start((Path)r, settings.room[r].shotSec)) {
        shotsToday[r]++;
        Serial.print(F("shot room "));
        Serial.println(r ? 'B' : 'A');
      } else {
        Serial.println(F("shot skipped: tank low or room off"));
      }
    }
}

void setup() {
  water.begin();  // relays off before anything else
  wdt_enable(WDTO_4S);
  Serial.begin(115200);
  loadSettings();
  wallClock.begin();
  screen.begin();
}

void loop() {
  wdt_reset();  // if the sketch ever hangs, the board resets with relays off
  water.tick();
  wallClock.tick();
  scheduleTick();
  screen.tick();
  water.tick();
  uiTick(screen);
  if (unsaved && millis() - changedAt > 3000) saveSettings();
}
