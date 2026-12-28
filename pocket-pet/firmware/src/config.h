// config.h - pins and hardware settings for Pocket Pet
#pragma once
#ifdef BOARD_TDISPLAY       // the colour build: LilyGO T-Display-S3, wired the same as Packet Pet
#define PIN_BTN_A     1
#define PIN_BTN_B     2
#define PIN_BTN_C     3
#define PIN_BUZZER    10    // piezo, through 220 ohm
#define PIN_BAT       4     // half the battery voltage, wired on the board
#define PIN_LCD_POWER 15    // must be high for the screen to work on battery
#define PIN_LCD_LIGHT 38
#define SCREEN_ROTATION 1   // upright in the printed case, USB on the right; 3 turns it upside down
// The board's own two buttons work too, so it can be tried before anything is soldered:
#define PIN_BOARD_A   0     // the one marked BOOT: tap = A, hold = C
#define PIN_BOARD_B   14    // the other one: B
// Optional motion sensor and clock chip, as below
#define PIN_SCL       17
#define PIN_SDA       18

#define LIGHT_FULL    200   // screen brightness, 1 to 255
#define LIGHT_DIM     25
#define DIM_AFTER_S   20    // nobody pressing anything
#define OFF_AFTER_S   45    // screen off and chip asleep. The pet lives on and beeps when it needs you
#define CALL_SHOW_S   10    // the screen comes on by itself this long when it calls
#else                       // the black and white build: Seeed XIAO ESP32C3

// Printed on the board as      GPIO
#define PIN_BAT      3     // D1: middle of the two 200k resistors
#define PIN_BTN_A    4     // D2
#define PIN_BTN_B    5     // D3
#define PIN_BUZZER   6     // D4: piezo, through 220 ohm
#define PIN_LCD_CLK  7     // D5: display CLK
#define PIN_LCD_CS   21    // D6: display CS (active high on this display)
#define PIN_BTN_C    20    // D7
#define PIN_LCD_DI   10    // D10: display DI
// Optional: motion sensor (step counter) and clock chip. Leave them off and the pet simply does without.
#define PIN_SCL      2     // D0  \ the chip reads these two at power-up and wants them HIGH, which is what
#define PIN_SDA      8     // D8  / the pull-up resistors on every I2C board give. Never add a pull-down.
// D9 (GPIO9) is left alone: held low at power-up it starts the bootloader. It is the BOOT button on the custom PCB.
// The custom PCB uses the same pins, so this one firmware runs on both builds.

#define LCD_HZ       1000000
#endif

#define BAT_LOW_V    3.45f // low-battery icon
#define BAT_STOP_V   3.25f // stop and show "charge me" to protect the battery
#define VISIT_MS     1500  // keep saying hello this long after meeting, so the other pet hears too
