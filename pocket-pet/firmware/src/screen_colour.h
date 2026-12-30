// screen_colour.h - the colour screen. On the T-Display-S3 that is its own: ST7789 on an 8-bit parallel bus. Pins from LilyGO's pin table.
// The setup is the one Packet Pet uses. New here: off() cuts the screen's power and on() starts it again, without a restart.
#pragma once
#include <LovyanGFX.hpp>
#include "colour_canvas.h"
#include "config.h"

#ifdef BOARD_BREADBOARD
// A separate screen that keeps its power, so off() only puts it to sleep. If its BLK wire is on 3V3, the light stays on behind a black picture.
#include "spi_screen.h"
class ScreenColour : public SpiScreen {
  bool begun = false;
 public:
  bool on() {
    setBrightness(0); if (begun) { wakeup(); setBrightness(0); delay(5); return true; }
    begun = init(); setRotation(SCREEN_ROTATION); fillScreen(0); return begun;       // black above and below the picture, once
  }
  void off() { setBrightness(0); sleep(); delay(120); }                                // the screen needs that long before it can wake again
  void show(const Paint& c) { pushImage(0, SCREEN_TOP, Paint::W, Paint::H, (const lgfx::rgb565_t*)c.b); }
};
#else
class ScreenColour : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 panel; lgfx::Bus_Parallel8 bus; lgfx::Light_PWM light;
 public:
  ScreenColour() {
    auto b = bus.config(); b.freq_write = 16000000; b.pin_wr = 8; b.pin_rd = 9; b.pin_rs = 7;
    b.pin_d0 = 39; b.pin_d1 = 40; b.pin_d2 = 41; b.pin_d3 = 42; b.pin_d4 = 45; b.pin_d5 = 46; b.pin_d6 = 47; b.pin_d7 = 48; bus.config(b); panel.setBus(&bus);
    auto p = panel.config(); p.pin_cs = 6; p.pin_rst = 5; p.pin_busy = -1; p.panel_width = 170; p.panel_height = 320; p.offset_x = 35; p.offset_y = 0;
    p.invert = true; p.readable = false; p.rgb_order = false; p.bus_shared = false; panel.config(p);
    auto l = light.config(); l.pin_bl = PIN_LCD_LIGHT; l.invert = false; l.freq = 5000; l.pwm_channel = 7; light.config(l); panel.setLight(&light); setPanel(&panel);
  }
  // Leaves the backlight dark, so the first picture can be sent before anyone sees the screen.
  bool on() {
    pinMode(PIN_LCD_POWER, OUTPUT); digitalWrite(PIN_LCD_POWER, HIGH); delay(5);
    setBrightness(0); bool ok = init(); setRotation(SCREEN_ROTATION); return ok;
  }
  void off() {
    setBrightness(0); sleep(); waitDisplay(); bus.release();
    ledcDetach(PIN_LCD_LIGHT); pinMode(PIN_LCD_LIGHT, OUTPUT); digitalWrite(PIN_LCD_LIGHT, LOW);
    for (int pin : {5, 6, 7, 8, 9, 39, 40, 41, 42, 45, 46, 47, 48}) { gpio_set_direction((gpio_num_t)pin, GPIO_MODE_DISABLE); gpio_set_pull_mode((gpio_num_t)pin, GPIO_FLOATING); }   // no current into a screen without power
    digitalWrite(PIN_LCD_POWER, LOW);
  }
  void show(const Paint& c) { pushImage(0, 0, Paint::W, Paint::H, (const lgfx::rgb565_t*)c.b); }
};
#endif
