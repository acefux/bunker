// Runs the real sketch against a simulated screen, clock and relay board.
#include <cstdlib>
#include <vector>
#include "Arduino.h"
#include "EEPROM.h"
#include "SoftwareSerial.h"
#include "Wire.h"
#include "../irrigation_controller/irrigation_controller.ino"

SerialShim Serial;
EEPROMShim EEPROM;
WireShim Wire;
SoftwareSerial *screenSim;
static uint64_t us = 0;
static int fails = 0, checks = 0;
static uint8_t pin[20];
static uint32_t pumpStarts = 0, pumpOnAt = 0, longest = 0;
static std::vector<std::string> frame;  // drawing since the last page clear

#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

uint64_t simMicros() { return us; }
uint32_t millis() { us += 20; return us / 1000; }
void delay(uint32_t ms) { us += ms * 1000ULL; }
int digitalRead(uint8_t p) { return pin[p]; }
void pinMode(uint8_t p, uint8_t) {
  if (p >= 4 && p <= 7 && pin[p] != RELAY_OFF) CHECK(!"relay clicks on at start-up");
}
void digitalWrite(uint8_t p, uint8_t v) {
  bool was = pin[PIN_PUMP] == RELAY_ON;
  pin[p] = v;
  int open = (pin[5] == RELAY_ON) + (pin[6] == RELAY_ON) + (pin[7] == RELAY_ON);
  bool on = pin[PIN_PUMP] == RELAY_ON;
  if (open > 1) CHECK(!"two valves open");
  if (on && open != 1) CHECK(!"pump running against a closed valve");
  uint32_t now = us / 1000;
  if (on && !was) { pumpStarts++; pumpOnAt = now; }
  if (!on && was && now - pumpOnAt > longest) longest = now - pumpOnAt;
}

SoftwareSerial::SoftwareSerial(int, int) { screenSim = this; }
void SoftwareSerial::write(uint8_t b) {
  us += 10000000ULL / (baud ? baud : 9600);
  if (!plugged || baud != screenBaud) return;
  if (b != 0xFF) { cmd += (char)b; ends = 0; return; }
  if (++ends < 3) return;
  std::string c = cmd;
  cmd.clear();
  ends = 0;
  int code = 1;
  if (c == "baud=38400") screenBaud = 38400;
  else if (c == "sendxy=1") sendxy = true;
  else if (c.rfind("fill ", 0) == 0 || c.rfind("xstr ", 0) == 0) {
    if (c.rfind("fill 0,0,320,240", 0) == 0) frame.clear();
    frame.push_back(c);
    int x, y, w, h, f;
    if (sscanf(c.c_str(), "xstr %d,%d,%d,%d,%d", &x, &y, &w, &h, &f) == 5) {
      size_t q = c.find('"');
      int px = (c.size() - q - 2) * (f ? 16 : 8);
      if (px > w || (f ? 32 : 16) > h || c.back() != '"') { CHECK(!"text does not fit"); puts(c.c_str()); }
    } else sscanf(c.c_str(), "fill %d,%d,%d,%d", &x, &y, &w, &h);
    if (x < 0 || y < 0 || x + w > 320 || y + h > 240) CHECK(!"drawn off screen");
  } else if (c != "bkcmd=3" && c != "page 0" && c.rfind("dim=", 0) != 0) code = 0;
  reply({code, 255, 255, 255});
}

static void run(double seconds, int stepMs = 20) {
  uint64_t end = us + (uint64_t)(seconds * 1e6);
  while (us < end) { loop(); us += stepMs * 1000; }
}
static void touchEvent(int x, int y, int down) {
  screenSim->reply({0x67, x >> 8, x & 255, y >> 8, y & 255, down, 255, 255, 255});
}
static void tap(int x, int y) { touchEvent(x, y, 1); run(.1); touchEvent(x, y, 0); run(.8); }
static void save(const char *name) {
  FILE *f = fopen((std::string("out/") + name + ".txt").c_str(), "w");
  for (auto &c : frame) fprintf(f, "%s\n", c.c_str());
  fclose(f);
}
static void boot() {  // power cut: RAM state back to how a reset leaves it
  water = Water(); wallClock = Clock(); lastMinute = 0xFFFF; unsaved = false;
  waiting[0] = waiting[1] = false;
  for (int p = 4; p < 8; p++) pin[p] = RELAY_OFF;
  setup();
}
static bool on(uint8_t p) { return pin[p] == RELAY_ON; }

int main() {
  // --- timetable, against the dashboard's defaults (60/20x9/60/120) ---
  Settings d; defaults(d);
  const RoomCfg &a = d.room[0];
  int n = 0, first = -1, last = -1;
  for (int m = 0; m < 1440; m++) {
    int rel = minutesSinceLightsOn(a, m);
    if (shotDue(a, rel)) { n++; if (first < 0) first = m; last = m; }
  }
  CHECK(first == 7 * 60);            // 60 min after 06:00
  CHECK(last == 15 * 60);            // P2 10:00..15:00, cut off 16:00
  CHECK(n == 9 + 6);
  CHECK(phaseAt(a, 59) == P0 && phaseAt(a, 60) == P1 && phaseAt(a, 239) == P1);
  CHECK(phaseAt(a, 240) == P2 && phaseAt(a, 600) == P3 && phaseAt(a, 720) == NIGHT);
  CHECK(minutesSinceLightsOn(d.room[1], 60) == 420);  // Room B runs past midnight
  // Any legal settings: never a shot in P0, P3 or at night.
  srand(1);
  for (int k = 0; k < 3000; k++) {
    RoomCfg c;
    for (int i = 0; i < PARAMS; i++) setParam(c, i, rand() % (PARAM_INFO[i].hi + 1));
    for (int r = 0; r < 1440; r += 7)
      if (shotDue(c, r)) { Phase p = phaseAt(c, r); if (p != P1 && p != P2) CHECK(!"shot outside P1/P2"); }
  }

  // --- first power-up: blank EEPROM, no clock module ---
  memset(EEPROM.d, 0xFF, sizeof EEPROM.d);
  boot(); run(2);
  CHECK(screen.online()); CHECK(settings.autoOn == 0); CHECK(!wallClock.isSet());
  save("1_first_start");
  tap(50, 200); CHECK(settings.autoOn == 1);
  run(120, 100); CHECK(pumpStarts == 0);  // no clock, no shots

  // --- set the clock from the screen to 06:58 ---
  tap(5, 100);  // it has dimmed by now: wake it
  tap(260, 200); tap(260, 15);
  save("2_clock");
  for (int i = 0; i < 6; i++) tap(75, 70);
  for (int i = 0; i < 2; i++) tap(75, 130);
  tap(80, 215);
  CHECK(wallClock.minuteOfDay() == 6 * 60 + 58);
  run(60); CHECK(pumpStarts == 0); save("3_home");
  run(70); CHECK(on(PIN_PUMP) && on(PIN_ROOM_A) && !on(PIN_ROOM_B));
  save("4_watering");
  tap(5, 100);  // wake
  tap(50, 200); run(2);  // AUTO off stops the shot
  CHECK(!on(PIN_PUMP) && !on(PIN_ROOM_A) && !settings.autoOn);
  tap(50, 200); CHECK(settings.autoOn);

  // --- manual page, STOP, busy lock-out ---
  uint32_t before = pumpStarts;
  tap(160, 200); tap(260, 70); run(2);
  CHECK(on(PIN_PUMP) && on(PIN_RECIRC)); save("5_manual");
  tap(50, 70); run(2); CHECK(!on(PIN_ROOM_A));  // ignored while recirculating
  tap(100, 200); run(.1); CHECK(!on(PIN_PUMP)); run(2); CHECK(!on(PIN_RECIRC));
  CHECK(pumpStarts == before + 1);
  tap(260, 200);

  // --- change a value; holding + repeats; saved and restored ---
  tap(260, 200); save("6_setup_1"); tap(60, 215); save("7_setup_2");
  tap(285, 40 + 38 * 3 + 10); CHECK(settings.room[0].shotSec == 35);
  touchEvent(285, 40 + 38 * 3 + 10, 1); run(3); touchEvent(285, 160, 0); run(1);
  CHECK(settings.room[0].shotSec > 60 && settings.room[0].shotSec <= 600);
  for (int i = 0; i < 150; i++) tap(140, 40 + 38 * 3 + 10);
  CHECK(settings.room[0].shotSec == 0);  // OFF, and can't wrap below zero
  for (int i = 0; i < 6; i++) tap(285, 40 + 38 * 3 + 10);
  tap(260, 215); run(5);
  boot(); run(1); CHECK(settings.room[0].shotSec == 30 && settings.autoOn);

  // --- clock module: a full day, then a power cut in the middle of a shot ---
  Wire.fitted = true; Wire.reg[0x0F] = 0x80;
  boot(); CHECK(wallClock.hasRtc() && !wallClock.isSet());  // flat battery
  wallClock.setMinute(5 * 60 + 59); CHECK(!(Wire.reg[0x0F] & 0x80));
  pumpStarts = longest = 0;
  run(86400, 100);
  CHECK(pumpStarts == 30);               // 15 shots for each room
  CHECK(longest >= 30000 && longest < 31500);
  Wire.set(7 * 3600 + 10);  // 07:00:10
  before = pumpStarts;
  boot(); CHECK(wallClock.isSet()); run(20);
  CHECK(pumpStarts == before);           // a reboot doesn't repeat the shot

  // --- both rooms due in the same minute: one after the other ---
  settings.room[1] = settings.room[0];
  wallClock.setMinute(6 * 60 + 58); before = pumpStarts;
  run(240);
  CHECK(pumpStarts == before + 2);

  // --- screen unplugged mid-run: watering carries on; replugged: it redraws ---
  screenSim->plugged = false; wallClock.setMinute(7 * 60 + 19); before = pumpStarts;
  longest = 0; run(150); CHECK(!screen.online()); CHECK(pumpStarts == before + 2);
  CHECK(longest < 31500);
  frame.clear(); screenSim->plugged = true; screenSim->screenBaud = 9600; screenSim->cmd.clear();
  run(12); CHECK(screen.online()); CHECK(frame.size() > 8);

  // --- dims, and the first touch only wakes it ---
  run(125, 50); uint8_t was = settings.autoOn; tap(50, 200); CHECK(settings.autoOn == was);

  // --- damaged settings fall back to defaults with AUTO off ---
  EEPROM.d[5] ^= 0x10; boot(); CHECK(!settings.autoOn && settings.room[0].p1Shots == 9);

  printf("%d checks, %d failed\n", checks, fails);
  return fails != 0;
}
