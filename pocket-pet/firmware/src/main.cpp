// Pocket Pet Lite - main program of the black and white build: display, sleep and sensors. The rest is in common.h.
#include <Arduino.h>
#include <Preferences.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "config.h"
#include "app.h"
#include "extras.h"
#include "memlcd.h"

static App app;
static Canvas canvas;
static MemLcd lcd;
static Preferences prefs;

#include "common.h"

// ---- sleep -------------------------------------------------------------------
static void nap(uint32_t ms) {
  if (!ms) return;
  for (uint8_t pin : {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C}) gpio_wakeup_enable((gpio_num_t)pin, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
  esp_light_sleep_start();                                    // millis() keeps counting through this
}

void setup() {
  setCpuFrequencyMhz(80);                                     // plenty for this, and easier on the battery
  Serial.setRxBufferSize(2048); Serial.begin(115200);          // room for a pasted backup
  for (uint8_t pin : {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C}) pinMode(pin, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
  analogReadMilliVolts(PIN_BAT);
  // Outputs keep their level, and buttons their pull-ups, while asleep.
  for (uint8_t pin : {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C, PIN_BUZZER, PIN_LCD_CLK, PIN_LCD_CS, PIN_LCD_DI}) gpio_sleep_sel_dis((gpio_num_t)pin);
  lcd.begin();
  prefs.begin("pocketpet", false);
  bool old = load();
  extras::begin();
  extras::Time t; bool timeKnown = extras::readClock(t);
  app.hasClock = extras::clockChip != 0; app.hasSteps = extras::motion != 0;
  app.begin(old, timeKnown, esp_random());
  if (old) app.catchUp(prefs.getUChar("since", 0));           // carry on from where it was switched off
  if (timeKnown) app.setTime(t.year, t.month, t.day, t.minutes);
  Serial.printf("Pocket Pet: %s, battery %.2f V, step counter %s, clock chip %s\n", old ? "welcome back" : "a new egg", batteryVolts(), app.hasSteps ? "yes" : "no", app.hasClock ? "yes" : "no");
}

void loop() {
  static uint32_t minuteAt = 60000, batteryAt = 0, busyUntil = 10000, tick = 0, tickAt = 0; static int minutes = 0, sinceClock = 0;
  uint32_t now = millis();

  if (batteryAt == 0 || now - batteryAt > 60000) {
    batteryAt = now ? now : 1;
    float v = batteryVolts();
    bool usb = Serial.isPlugged();
    app.batteryPct = v > 2.5f ? percent(v) : -1;              // below 2.5 V: no battery or no divider fitted
    app.lowBattery = v > 2.5f && v < BAT_LOW_V;
    if (v > 2.5f && v < BAT_STOP_V && !usb && !radioOn) {
      save(); uint32_t since = millis(); canvas.clear(); canvas.centre(60, "Charge me", 2); canvas.centre(90, "I am safely saved"); lcd.push(canvas);
      do { nap(900); lcd.push(canvas); if (millis() - batteryAt > 60000) { batteryAt = millis(); v = batteryVolts(); } } while (v < BAT_LOW_V);
      app.stoodStill((millis() - since) / 60000); save();
      ESP.restart();
    }
  }
  while ((int32_t)(now - minuteAt) >= 0) { minuteAt += 60000; app.minute(); minutes++; }
  if (minutes) {                                              // once a minute: steps, and hourly a look at the clock chip
    minutes = 0;
    if (app.hasSteps) app.steps(extras::newSteps());
    extras::Time t;
    if (++sinceClock >= 60 && extras::readClock(t)) {
      sinceClock = 0; int off = t.minutes - app.core.p.clock;                    // the chip on the XIAO drifts, the clock chip hardly does
      if (off > 0 && off <= 10) while (off--) app.minute();
      else if (off < 0 && off >= -10) minuteAt += -off * 60000;
    }
  }
  if (app.clockSet) { app.clockSet = false; const world::World& w = app.home.w; extras::setClock({w.year, w.month, w.day, app.core.p.clock}); }
  serialLoop();

  Keys k; k.a = btnA.poll(now); k.b = btnB.poll(now); k.c = btnC.poll(now);
  if (k.any()) busyUntil = now + 3000;
  app.update(k, now);
  visitLoop(now);
  if (now - tickAt >= 500) { tickAt = now - now % 500; tick++; }

  app.draw(canvas, tick);
  lcd.push(canvas);
  if (app.tune != App::T_NONE) { App::Tune t = app.tune; app.tune = App::T_NONE; play(t); }
  if (app.dirty) { app.dirty = false; save(); }
  keepMinutes(app.unsaved());

  bool pressed = btnA.down || btnB.down || btnC.down;
  bool awake = app.fast() || radioOn || pressed || (int32_t)(busyUntil - now) > 0 || Serial.isPlugged();   // on USB it stays awake so it can be reflashed
  uint32_t spent = millis() - now;
  if (awake) { if (spent < 30) delay(30 - spent); }
  else { uint32_t to = 500 - millis() % 500; nap(to); }
}
