#include "screen.h"
#include "config.h"
#include <SoftwareSerial.h>

static SoftwareSerial port(PIN_SCREEN_RX, PIN_SCREEN_TX);
static char line[96];

void Screen::begin() {
  delay(300);  // let the screen boot
  probe();
}

void Screen::send(const char *cmd) {
  port.print(cmd);
  for (uint8_t i = 0; i < 3; i++) port.write((uint8_t)0xFF);
}

// The screen powers up at 9600. Move it to 38400 so pages draw quickly.
void Screen::probe() {
  probed_ = millis();
  port.begin(9600);
  send("");
  send("baud=38400");
  port.flush();
  delay(30);
  port.begin(38400);
  n_ = ends_ = missed_ = 0;
  held_ = false;
  send("");
  delay(20);
  while (port.available()) port.read();
  online_ = true;
  command("bkcmd=3");  // reply to every command, so we never overrun its buffer
  if (command("sendxy=1")) {
    command("page 0");
    reconnected_ = true;
  } else {
    online_ = false;
  }
}

// Returns true once the screen confirms. Gives up after 150 ms.
bool Screen::command(const char *cmd) {
  if (!online_) return false;
  reply_ = -1;
  send(cmd);
  uint32_t t = millis();
  while (reply_ < 0 && millis() - t < 150) receive();
  if (reply_ < 0) {
    if (++missed_ >= 3) {
      online_ = held_ = false;
      Serial.println(F("screen: no reply"));
    }
    return false;
  }
  missed_ = 0;
  if (reply_ != 1) {  // 4 = that font is not in the screen's project
    Serial.print(F("screen: error "));
    Serial.print(reply_);
    Serial.print(' ');
    Serial.println(cmd);
  }
  return reply_ == 1;
}

void Screen::receive() {
  while (port.available()) {
    uint8_t b = port.read();
    if (n_ < sizeof buf_) buf_[n_++] = b;
    ends_ = b == 0xFF ? ends_ + 1 : 0;
    if (ends_ == 3) {
      if (n_ > 3) message();
      n_ = ends_ = 0;
    }
  }
}

void Screen::message() {
  if (n_ == 9 && buf_[0] == 0x67) {
    x_ = buf_[1] << 8 | buf_[2];
    y_ = buf_[3] << 8 | buf_[4];
    held_ = buf_[5];
    if (held_) pressed_ = true;
  } else if (n_ == 4 && buf_[0] <= 0x23) {
    reply_ = buf_[0];
  } else if (n_ == 4 && buf_[0] == 0x88) {
    online_ = held_ = false;  // it restarted by itself: set it up again
    probed_ = millis() - 5000;
  } else if (n_ == 6 && buf_[0] == 0) {
    online_ = held_ = false;  // start-up message 00 00 00 FF FF FF
    probed_ = millis() - 5000;
  }
}

void Screen::tick() {
  receive();
  uint32_t quiet = millis() - probed_;
  if (!online_ && quiet >= 5000) probe();
  if (online_ && quiet >= 5000 && !held_) {  // still there?
    probed_ = millis();
    command("sendxy=1");
  }
}

bool Screen::takeReconnect() {
  bool r = reconnected_;
  reconnected_ = false;
  return r;
}

bool Screen::takePress(int16_t &x, int16_t &y) {
  if (!pressed_) return false;
  pressed_ = false;
  x = x_;
  y = y_;
  return true;
}

void Screen::fill(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  snprintf_P(line, sizeof line, PSTR("fill %d,%d,%d,%d,%u"), x, y, w, h, c);
  command(line);
}

void Screen::text(int16_t x, int16_t y, int16_t w, int16_t h, Font f, uint16_t fg,
                  uint16_t bg, Align a, const char *s) {
  snprintf_P(line, sizeof line, PSTR("xstr %d,%d,%d,%d,%u,%u,%u,%u,1,1,\"%s\""), x, y,
             w, h, f, fg, bg, a, s);
  command(line);
}

void Screen::dim(uint8_t p) {
  snprintf_P(line, sizeof line, PSTR("dim=%u"), p);
  command(line);
}
