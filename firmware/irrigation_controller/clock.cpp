#include "clock.h"
#include <Wire.h>

static const uint8_t RTC = 0x68;
static uint8_t fromBcd(uint8_t b) { return (b >> 4) * 10 + (b & 15); }
static uint8_t toBcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

static int16_t readReg(uint8_t reg) {
  Wire.beginTransmission(RTC);
  Wire.write(reg);
  if (Wire.endTransmission()) return -1;
  if (Wire.requestFrom(RTC, (uint8_t)1) != 1) return -1;
  return Wire.read();
}
static void writeReg(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(RTC);
  Wire.write(reg);
  Wire.write(v);
  Wire.endTransmission();
}

bool Clock::read() {
  Wire.beginTransmission(RTC);
  Wire.write((uint8_t)0);
  if (Wire.endTransmission()) return false;
  if (Wire.requestFrom(RTC, (uint8_t)3) != 3) return false;
  uint8_t s = fromBcd(Wire.read() & 0x7F);
  uint8_t m = fromBcd(Wire.read() & 0x7F);
  uint8_t h = fromBcd(Wire.read() & 0x3F);
  if (s > 59 || m > 59 || h > 23) return false;
  sec_ = h * 3600UL + m * 60UL + s;
  return true;
}

void Clock::begin() {
  Wire.begin();
  Wire.setWireTimeout(3000, true);  // a loose wire must not freeze the pump timer
  int16_t status = readReg(0x0F);
  rtc_ = status >= 0;
  // Bit 7 set means its battery ran out, so its time can't be trusted.
  set_ = rtc_ && !(status & 0x80) && read();
  last_ = millis();
}

void Clock::tick() {
  while (millis() - last_ >= 1000) {
    last_ += 1000;
    if (++sec_ >= 86400UL) sec_ = 0;
    // Re-sync once a minute, mid-minute so a small correction can't skip one.
    if (rtc_ && set_ && sec_ % 60 == 30) read();
  }
}

void Clock::setMinute(uint16_t m) {
  sec_ = m * 60UL;
  last_ = millis();
  set_ = true;
  if (rtc_) {
    writeReg(0, 0);
    writeReg(1, toBcd(m % 60));
    writeReg(2, toBcd(m / 60));  // 24 h mode
    int16_t status = readReg(0x0F);
    if (status >= 0) writeReg(0x0F, status & 0x7F);
  }
}
