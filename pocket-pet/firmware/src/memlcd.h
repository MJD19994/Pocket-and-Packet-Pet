// ============================================================================
//  memlcd.h - driver for the 144 x 168 Sharp memory display (Adafruit 3502)
//  Sends only the lines that changed. The display keeps its picture by itself, but
//  needs its polarity bit flipped at least once a second: call push() that often.
//  Commands as in Adafruit's SHARP Memory Display library: bit 0 write, 1 polarity, 2 clear.
// ============================================================================
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include "canvas.h"
#include "config.h"

class MemLcd {
  uint8_t shown[Canvas::H][Canvas::ROW]; bool vcom = false, first = true;
 public:
  void begin() {
    pinMode(PIN_LCD_CS, OUTPUT); digitalWrite(PIN_LCD_CS, LOW);
    SPI.begin(PIN_LCD_CLK, -1, PIN_LCD_DI, -1);
    SPI.beginTransaction(SPISettings(LCD_HZ, LSBFIRST, SPI_MODE0));      // nothing else uses this bus
    command(0x04);
  }
  void push(const Canvas& c) {
    static uint8_t out[2 + Canvas::H * (Canvas::ROW + 2)];
    int n = 1;
    for (int y = 0; y < Canvas::H; y++) {
      if (!first && !memcmp(shown[y], c.b[y], Canvas::ROW)) continue;
      out[n++] = y + 1; memcpy(out + n, c.b[y], Canvas::ROW); n += Canvas::ROW; out[n++] = 0;
      memcpy(shown[y], c.b[y], Canvas::ROW);
    }
    first = false;
    if (n == 1) { command(0x00); return; }                               // nothing new: just flip the polarity
    out[0] = 0x01 | (vcom ? 0x02 : 0); out[n++] = 0;
    send(out, n);
  }
 private:
  void command(uint8_t m) { uint8_t d[2] = {(uint8_t)(m | (vcom ? 0x02 : 0)), 0}; send(d, 2); }
  void send(const uint8_t* d, int n) {
    vcom = !vcom;
    digitalWrite(PIN_LCD_CS, HIGH); delayMicroseconds(6);
    SPI.writeBytes(d, n);
    delayMicroseconds(3); digitalWrite(PIN_LCD_CS, LOW);
  }
};
