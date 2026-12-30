// breadboard.h - what only the breadboard builds of both pets have: messages on both USB sockets, and a wiring test.
#pragma once
#ifdef BOARD_BREADBOARD
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <esp_flash.h>
#include "config.h"

// Many S3 boards have two USB sockets, one through a serial chip and one straight into the S3. This talks to both, so either works.
class BothPorts : public Stream {
 public:
  void setRxBufferSize(size_t n) { HWCDCSerial.setRxBufferSize(n); Serial0.setRxBufferSize(n); }
  void begin(uint32_t baud) { HWCDCSerial.begin(baud); Serial0.begin(baud); }
  int available() override { int n = HWCDCSerial.available(); return n > 0 ? n : Serial0.available(); }
  int read() override { return HWCDCSerial.available() > 0 ? HWCDCSerial.read() : Serial0.read(); }
  int peek() override { return HWCDCSerial.available() > 0 ? HWCDCSerial.peek() : Serial0.peek(); }
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* b, size_t n) override { if (HWCDCSerial.isPlugged()) HWCDCSerial.write(b, n); return Serial0.write(b, n); }
  explicit operator bool() { return !HWCDCSerial.isPlugged() || HWCDCSerial; }      // is someone listening? The serial chip always is
  void flush() override { if (HWCDCSerial.isPlugged()) HWCDCSerial.flush(); Serial0.flush(); }
  using Print::write;
};
inline BothPorts bothPorts;
#undef Serial
#define Serial bothPorts

inline bool testAsked = false;
// Hold A while the board starts, or type "test". Shows whether each wire works. Ends when B is held for two seconds.
inline void wiringTest(LGFX_Sprite& g, void (*show)()) {
  static const uint8_t PIN[3] = {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C}; static const uint16_t RGB[3] = {TFT_RED, TFT_GREEN, TFT_BLUE}; static const char* const NAME[3] = {"RED", "GREEN", "BLUE"};
  bool was[3] = {false, false, false}, seen[3] = {false, false, false}; uint32_t bSince = 0; char s[64];
  uint32_t flash = 0; esp_flash_get_physical_size(nullptr, &flash);
  Serial.println("Wiring test. Press A, B and C. Hold B for two seconds to leave.");
  for (;;) {
    g.fillScreen(TFT_BLACK); g.drawRect(0, 0, g.width(), g.height(), TFT_WHITE); g.setFont(&fonts::Font2); g.setTextColor(TFT_WHITE);
    g.setTextDatum(lgfx::top_center); g.drawString("WIRING TEST", 160, 5);
    for (int i = 0; i < 3; i++) {
      int x = 10 + i * 102; g.fillRect(x, 26, 96, 34, RGB[i]); g.setTextColor(i == 1 ? TFT_BLACK : TFT_WHITE); g.drawString(NAME[i], x + 48, 35);
      bool d = digitalRead(PIN[i]) == LOW; if (d && !was[i]) { seen[i] = true; Serial.printf("button %c works (pin %u)\n", 'A' + i, PIN[i]); tone(PIN_BUZZER, 2700, 60); delay(80); noTone(PIN_BUZZER); } was[i] = d;
      g.fillRoundRect(x, 70, 96, 40, 6, d ? TFT_YELLOW : seen[i] ? TFT_DARKGREEN : TFT_DARKGREY); g.setTextColor(d ? TFT_BLACK : TFT_WHITE);
      snprintf(s, sizeof s, d ? "%c pressed" : seen[i] ? "%c works" : "press %c", 'A' + i); g.drawString(s, x + 48, 82);
    }
    g.setTextColor(TFT_WHITE); snprintf(s, sizeof s, "extra memory %u MB, flash %u MB", (unsigned)((ESP.getPsramSize() + 524288) >> 20), (unsigned)(flash >> 20)); g.drawString(s, 160, 118);
    g.drawString("Each press should beep. Hold B to leave.", 160, 138);
    show();
    if (!was[1]) bSince = millis(); else if (millis() - bSince > 2000) { while (digitalRead(PIN_BTN_B) == LOW) delay(10); return; }   // let go first, so the pet does not see the press
    delay(5);
  }
}
#endif
