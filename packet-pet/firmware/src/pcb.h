// pcb.h - what only the custom PCB has: clock chip, vibration motor, status lights, microSD log.
#pragma once
#ifdef BOARD_PCB
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <Wire.h>
#include <sys/time.h>
#include "config.h"

namespace pcb {
inline bool card = false, clockChip = false;
inline bool put(uint8_t r, uint8_t v) { Wire.beginTransmission(0x52); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0; }
inline bool get(uint8_t r, uint8_t* b, int n) { Wire.beginTransmission(0x52); Wire.write(r); if (Wire.endTransmission(false) != 0 || Wire.requestFrom(0x52, n) != n) return false; for (int i = 0; i < n; i++) b[i] = Wire.read(); return true; }
// Let the RV-3028 run on from VBACKUP when the power switch is off. Written to its own EEPROM, once.
inline void backupSwitch() {
  uint8_t v, st, c1; if (!get(0x37, &v, 1)) return;
  uint8_t want = (v & 0xC3) | 0x1C; if (v == want || !get(0x0F, &c1, 1)) return;          // level switching, trickle charger off
  auto idle = [&] { for (int i = 0; i < 50 && get(0x0E, &st, 1) && (st & 0x80); i++) delay(5); };
  put(0x0F, c1 | 0x08); idle(); put(0x37, v & ~0x0C);
  put(0x25, 0x37); put(0x26, want); put(0x27, 0x00); put(0x27, 0x21); delay(40); idle();
  put(0x37, want); put(0x0F, c1 & ~0x08);
}
inline void setClock(time_t t) { if (!clockChip) return; for (int i = 0; i < 4; i++) put(0x1B + i, (uint32_t)t >> (8 * i)); put(0x0E, 0); }   // the chip counts seconds since 1970 by itself
inline void begin() {
  pinMode(PIN_MOTOR, OUTPUT); digitalWrite(PIN_MOTOR, LOW); pinMode(PIN_USB_IN, INPUT);
  pinMode(PIN_RED, OUTPUT); pinMode(PIN_BLUE, OUTPUT); digitalWrite(PIN_RED, LOW); digitalWrite(PIN_BLUE, LOW);
  Wire.begin(PIN_SDA, PIN_SCL, 100000); Wire.setTimeOut(20); uint8_t id, st, b[4];
  if (get(0x28, &id, 1)) {
    clockChip = true; backupSwitch();
    if (get(0x0E, &st, 1) && !(st & 1) && get(0x1B, b, 4)) { timeval tv = {(time_t)((uint32_t)b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24), 0}; if (tv.tv_sec > 1767225600) settimeofday(&tv, nullptr); }
  }
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI); card = SD.begin(PIN_SD_CS, SPI, 10000000);
}
// Alerts go to /alerts.csv on the card in the display module, if there is one.
inline void journal(uint32_t when, const char* title, const char* text) {
  if (!card) return;
  File f = SD.open("/alerts.csv", FILE_APPEND); if (!f) return;
  String q = text; q.replace("\"", "'"); f.printf("%lu,\"%s\",\"%s\"\n", (unsigned long)when, title, q.c_str()); f.close();
}
inline void buzz(int ms) { digitalWrite(PIN_MOTOR, HIGH); delay(ms); digitalWrite(PIN_MOTOR, LOW); }
inline void light(uint8_t red, uint8_t blue) { static int was = -1; int c = red << 8 | blue; if (c != was) { was = c; analogWrite(PIN_RED, red); analogWrite(PIN_BLUE, blue); } }
}  // namespace pcb
#endif
