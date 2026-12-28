// config.h - pins and settings for Packet Pet
#pragma once
#ifdef BOARD_BREADBOARD     // any ESP32-S3 board with R8 memory, and a separate SPI screen
// Change any of these to suit your wiring, but keep off 0, 3, 45, 46 (start-up), 19, 20 (USB), 43, 44 (serial) and 26 to 37 (flash and R8 memory).
#define PIN_BTN_A     4
#define PIN_BTN_B     5
#define PIN_BTN_C     6
#define PIN_BUZZER    7     // piezo, through 220 ohm
#define PIN_LCD_RST   8
#define PIN_LCD_DC    9
#define PIN_LCD_CS    10
#define PIN_MOSI      11    // marked SDA, DIN or MOSI on the screen
#define PIN_SCK       12    // marked SCL, CLK or SCK
#define PIN_MISO      -1
#define PIN_LCD_LIGHT 13    // marked BLK, BL or LED
#define SCREEN_KIND   1     // 1 = ST7789 170x320 (1.9 inch)   2 = ST7789 240x320 (2.0, 2.4, 2.8 inch)   3 = ILI9341 240x320
#define SCREEN_HZ     27000000  // lower it to 10000000 if the picture has specks: long jumper wires do that
#define SCREEN_ROTATION 1   // 3 if the picture is upside down
#elif defined(BOARD_PCB)            // the custom PCB: ESP32-S3-WROOM-1-N16R8 and Adafruit's 1.9" display module
#define PIN_BUZZER    10    // piezo, through 220 ohm
#define PIN_BTN_A     16
#define PIN_BTN_B     17
#define PIN_BTN_C     18
#define PIN_BAT_ADC   2     // half the battery voltage
#define PIN_SCK       11
#define PIN_MISO      12
#define PIN_MOSI      13
#define PIN_LCD_CS    14
#define PIN_LCD_RST   21
#define PIN_LCD_DC    47
#define PIN_SD_CS     48
#define PIN_LCD_LIGHT 38
#define PIN_SDA       8
#define PIN_SCL       9
#define PIN_MOTOR     39
#define PIN_RED       40    // alert light
#define PIN_BLUE      41    // guard light
#define PIN_USB_IN    1     // high while USB is plugged in
#define SCREEN_KIND   1
#define SCREEN_HZ     40000000
#define SCREEN_ROTATION 1   // 3 if the picture is upside down
#else                       // LilyGO T-Display-S3
#define PIN_BUZZER    10    // piezo, through 220 ohm
#define PIN_BTN_A     1
#define PIN_BTN_B     2
#define PIN_BTN_C     3
#define PIN_BAT_ADC   4     // half the battery voltage
#define PIN_LCD_POWER 15    // must be high for the screen to work on battery
#define SCREEN_ROTATION 1   // upright in the printed case; 3 turns it upside down
#endif

#if defined(SCREEN_KIND) && SCREEN_KIND > 1
#define SCREEN_TOP    35    // the 170-line picture sits in the middle of a 240-line screen
#else
#define SCREEN_TOP    0
#endif

#define DIM_AFTER_S   45    // dims, then sleeps, when nobody is pressing anything
#define SLEEP_AFTER_S 150   // not while on guard, scouting or on USB
#define HOP_MS        220   // time on each WiFi channel while scouting
#define BAT_LOW_V     3.50f
#define BAT_STOP_V    3.30f // sleeps by itself below this, to protect the battery
#define DECOY_PORTS   {23, 445, 3389}
