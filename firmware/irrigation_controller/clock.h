// Time of day. Uses a DS3231 if one is fitted, else counts from when you set it.
#pragma once
#include <Arduino.h>

class Clock {
 public:
  void begin();
  void tick();
  bool isSet() const { return set_; }
  bool hasRtc() const { return rtc_; }
  uint16_t minuteOfDay() const { return sec_ / 60; }
  void setMinute(uint16_t minuteOfDay);

 private:
  bool rtc_ = false, set_ = false;
  uint32_t sec_ = 0, last_ = 0;
  bool read();
};
