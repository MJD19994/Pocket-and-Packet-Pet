// extras.h - the optional chips: LSM6DS3TR-C step counter, RV-3028 or DS3231 clock. Each is looked for at power-up.
#pragma once
#include <Wire.h>
#include "config.h"

namespace extras {
struct Time { int year, month, day, minutes; };
static uint8_t motion = 0, clockChip = 0;                     // I2C address, 0 = not fitted
static uint16_t lastSteps = 0;

static bool put(uint8_t a, uint8_t r, uint8_t v) { Wire.beginTransmission(a); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0; }
static bool get(uint8_t a, uint8_t r, uint8_t* b, int n) {
  Wire.beginTransmission(a); Wire.write(r); if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)a, n) != n) return false;
  for (int i = 0; i < n; i++) b[i] = Wire.read();
  return true;
}
static int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t toBcd(int v) { return v / 10 << 4 | v % 10; }

// RV-3028: keep time from the VBACKUP pin when the power switch is off. That is stored in the chip's own EEPROM, once.
static void backupSwitch() {
  uint8_t v, st, c1; if (!get(0x52, 0x37, &v, 1)) return;
  uint8_t want = (v & 0xC3) | 0x1C;                           // level switching, trickle charger off, edge detection on
  if (v == want || !get(0x52, 0x0F, &c1, 1)) return;
  auto idle = [&] { for (int i = 0; i < 50 && get(0x52, 0x0E, &st, 1) && (st & 0x80); i++) delay(5); };
  put(0x52, 0x0F, c1 | 0x08); idle();                         // no automatic refresh while we write
  put(0x52, 0x37, v & ~0x0C);                                 // the manual asks for backup switching off during an EEPROM write
  put(0x52, 0x25, 0x37); put(0x52, 0x26, want); put(0x52, 0x27, 0x00); put(0x52, 0x27, 0x21); delay(40); idle();
  put(0x52, 0x37, want); put(0x52, 0x0F, c1 & ~0x08);
}

static void begin() {
  Wire.begin(PIN_SDA, PIN_SCL, 100000); Wire.setTimeOut(20);
  uint8_t id;
  for (uint8_t a : {0x6A, 0x6B}) if (!motion && get(a, 0x0F, &id, 1) && id == 0x6A) motion = a;
  if (motion) {
    put(motion, 0x12, 0x44);                                  // CTRL3_C: whole samples, register auto-increment
    put(motion, 0x15, 0x10);                                  // CTRL6_C: low-power mode for the accelerometer
    put(motion, 0x10, 0x20);                                  // CTRL1_XL: 26 Hz, +/-2 g. The gyro stays off
    put(motion, 0x19, 0x16); put(motion, 0x19, 0x14);         // CTRL10_C: step counter on, count reset to 0
  }
  if (get(0x52, 0x28, &id, 1)) { clockChip = 0x52; backupSwitch(); }
  else if (get(0x68, 0x0F, &id, 1)) clockChip = 0x68;
}
// The sensor counts by itself while the pet sleeps, so once a minute is often enough to ask.
static uint32_t newSteps() {
  uint8_t b[2]; if (!motion || !get(motion, 0x4B, b, 2)) return 0;
  uint16_t now = b[0] | b[1] << 8, n = now - lastSteps; lastSteps = now; return n;
}
static bool readClock(Time& t) {
  uint8_t b[7], st; if (!clockChip) return false;
  bool rv = clockChip == 0x52;
  if (!get(clockChip, rv ? 0x0E : 0x0F, &st, 1) || (st & (rv ? 0x01 : 0x80))) return false;     // it lost power, so its time means nothing
  if (!get(clockChip, 0, b, 7)) return false;
  t = {2000 + bcd(b[6]), bcd(b[5] & 0x1F), bcd(b[4] & 0x3F), bcd(b[2] & 0x3F) * 60 + bcd(b[1] & 0x7F)};
  return t.year >= 2026 && t.month >= 1 && t.month <= 12 && t.day >= 1 && t.day <= 31 && t.minutes < 1440;
}
static void setClock(const Time& t) {
  if (!clockChip) return;
  uint8_t v[7] = {0, toBcd(t.minutes % 60), toBcd(t.minutes / 60), 1, toBcd(t.day), toBcd(t.month), toBcd(t.year % 100)};
  Wire.beginTransmission(clockChip); Wire.write((uint8_t)0); Wire.write(v, 7); Wire.endTransmission();
  put(clockChip, clockChip == 0x52 ? 0x0E : 0x0F, 0);         // clear the "lost power" flag
}
}  // namespace extras
