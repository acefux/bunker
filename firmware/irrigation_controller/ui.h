#pragma once
#include "clock.h"
#include "schedule.h"
#include "screen.h"
#include "water.h"

// Shared with the main sketch.
extern Settings settings;
extern Water water;
extern Clock wallClock;
extern uint8_t shotsToday[2];
void settingsChanged();
void setAuto(bool on);
void stopAll();

void uiTick(Screen &s);
