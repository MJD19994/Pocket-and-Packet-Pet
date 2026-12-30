// spi_screen.h - a separate screen on SPI wires, for the breadboard builds and the custom PCB. The pins and SCREEN_KIND are in each pet's config.h.
#pragma once
#include <LovyanGFX.hpp>
#include "config.h"

#if SCREEN_KIND > 1
#define SCREEN_TOP    35    // the 170-line picture sits in the middle of a 240-line screen
#else
#define SCREEN_TOP    0
#endif

class SpiScreen : public lgfx::LGFX_Device {
#if SCREEN_KIND == 3
  lgfx::Panel_ILI9341 panel;
#else
  lgfx::Panel_ST7789 panel;
#endif
  lgfx::Bus_SPI bus; lgfx::Light_PWM light;
 public:
  SpiScreen() {
    auto b = bus.config(); b.spi_host = SPI2_HOST; b.spi_mode = 0; b.freq_write = SCREEN_HZ; b.freq_read = 16000000; b.spi_3wire = false; b.use_lock = true; b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = PIN_SCK; b.pin_mosi = PIN_MOSI; b.pin_miso = PIN_MISO; b.pin_dc = PIN_LCD_DC; bus.config(b); panel.setBus(&bus);
    auto p = panel.config(); p.pin_cs = PIN_LCD_CS; p.pin_rst = PIN_LCD_RST; p.pin_busy = -1; p.panel_width = SCREEN_KIND == 1 ? 170 : 240; p.panel_height = 320; p.offset_x = SCREEN_KIND == 1 ? 35 : 0; p.offset_y = 0;
    p.invert = SCREEN_KIND != 3; p.readable = false; p.rgb_order = false; p.bus_shared = true; panel.config(p);
    auto l = light.config(); l.pin_bl = PIN_LCD_LIGHT; l.invert = false; l.freq = 5000; l.pwm_channel = 7; light.config(l); panel.setLight(&light); setPanel(&panel);
  }
};
