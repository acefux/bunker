// Wiring and fixed limits. Everything you change day to day is on the screen.
#pragma once
#include <Arduino.h>

// --- Screen (TJC3224T028, 4-pin plug) ---------------------------------------
// Screen TX -> D2, screen RX -> D3. D0/D1 stay free so USB uploads still work.
const uint8_t PIN_SCREEN_RX = 2;
const uint8_t PIN_SCREEN_TX = 3;

// --- 4-channel relay board --------------------------------------------------
// CHECK THESE against your ribbon cable (IN1..IN4) before connecting any loads.
const uint8_t PIN_PUMP = 4;     // IN1  main pump
const uint8_t PIN_RECIRC = 5;   // IN2  recirculation valve
const uint8_t PIN_ROOM_A = 6;   // IN3  Room A solenoid
const uint8_t PIN_ROOM_B = 7;   // IN4  Room B solenoid
const uint8_t RELAY_ON = LOW;   // blue opto-isolated boards switch on when LOW
const uint8_t RELAY_OFF = HIGH;

// --- Optional reservoir float switch: D8 to GND, CLOSED while water is OK ----
// A broken wire then reads as "low" and stops the pump. 0 = not fitted.
#define USE_FLOAT_SWITCH 0
const uint8_t PIN_FLOAT = 8;

// --- Clock: DS3231 module on A4 (SDA) / A5 (SCL), found automatically --------

const uint16_t VALVE_LEAD_MS = 1000;       // valve opens this long before the pump
const uint16_t VALVE_LAG_MS = 1000;        // and closes this long after it
const uint16_t MAX_RUN_S = 600;            // no single run is ever longer than this
const uint16_t MANUAL_RECIRC_S = 600;
const uint32_t DIM_AFTER_MS = 120000UL;    // screen dims after 2 min untouched
