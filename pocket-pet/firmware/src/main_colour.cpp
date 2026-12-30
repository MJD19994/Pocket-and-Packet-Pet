// Pocket Pet - main program of the colour build, for the LilyGO T-Display-S3 and for a breadboard. The rest is in common.h.
// The screen dims, then goes off, when nobody presses anything. The pet lives on: the chip sleeps, wakes for a moment
// every minute, and puts the screen back on when the pet calls, grows up, or the alarm or focus timer goes off.
#include <Arduino.h>
#include <Preferences.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include "breadboard.h"
#include "colour_app.h"
#include "config.h"
#include "extras.h"
#include "screen_colour.h"

static ColourApp app;
static Paint canvas;
static ScreenColour lcd;
static Preferences prefs;

#include "common.h"
#include "wifi_time.h"
static WifiTime wifi;

#ifdef BOARD_BREADBOARD
static bool onUsb() { return true; }                          // its only power, whether from a computer or a charger, so it never naps
#else
static bool onUsb() { return Serial.isPlugged(); }            // only a computer counts: a wall charger looks like no USB at all
#endif

// ---- the board's own two buttons: tap BOOT = A, hold BOOT = C, the other one = B ----
#ifdef PIN_BOARD_A
struct BoardButtons {
  Button a{PIN_BOARD_A}, b{PIN_BOARD_B}; bool spent = true;
  void begin() { pinMode(a.pin, INPUT_PULLUP); pinMode(b.pin, INPUT_PULLUP); }
  void poll(uint32_t now, Keys& k) {
    bool was = a.down;
    if (a.poll(now)) spent = false;
    if (a.down && !spent && now - a.since > 600) { spent = true; k.c = true; }
    if (was && !a.down && !spent) { spent = true; k.a = true; }
    if (b.poll(now)) k.b = true;
  }
  bool held() const { return a.down || b.down; }
};
static BoardButtons board;
static const uint8_t BUTTONS[] = {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C, PIN_BOARD_A, PIN_BOARD_B};
#else
struct { void begin() {} void poll(uint32_t, Keys&) {} bool held() const { return false; } } static board;
static const uint8_t BUTTONS[] = {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C};
#endif

// ---- screen --------------------------------------------------------------------
enum Glow : uint8_t { OFF, DIM, FULL };
static Glow glow = OFF;
static uint32_t ticks(uint32_t now) { return now / 500; }
static void draw(uint32_t now) { app.draw(canvas, ticks(now)); lcd.show(canvas); }
static void setGlow(Glow g, uint32_t now) {
  if (g == glow) return;
  if (g == OFF) { app.leftAlone(); lcd.off(); }
  else { if (glow == OFF) { lcd.on(); draw(now); } lcd.setBrightness(g == FULL ? LIGHT_FULL : LIGHT_DIM); }
  glow = g;
}

static void nap(uint32_t ms) {
  if (!ms) return;
  for (uint8_t pin : BUTTONS) gpio_wakeup_enable((gpio_num_t)pin, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
  esp_light_sleep_start();                                    // millis() keeps counting through this
}

static void chargeMe() {                                      // battery nearly empty: say so, then sleep until it is charged
  save(); wifi.updater.loop(millis()); uint32_t since = millis(); if (glow == OFF) lcd.on();
  canvas.clear(rgb(0x241838)); canvas.centre(52, "Charge me", rgb(0xFFD84A), 4); canvas.centre(104, "I am safely saved", rgb(0xFFF4DC)); lcd.show(canvas); lcd.setBrightness(LIGHT_DIM);
  delay(5000); lcd.off();
  do nap(60000); while (batteryVolts() < BAT_LOW_V && !onUsb());
  app.stoodStill((millis() - since) / 60000); save();
  ESP.restart();
}

void setup() {
  setCpuFrequencyMhz(160);
  Serial.setRxBufferSize(2048); Serial.begin(115200);          // room for a pasted backup
  for (uint8_t pin : {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C}) pinMode(pin, INPUT_PULLUP);
  board.begin();
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
#ifdef PIN_BAT
  analogReadMilliVolts(PIN_BAT);
#endif
  // Outputs keep their level, and buttons their pull-ups, while asleep.
  for (uint8_t pin : BUTTONS) gpio_sleep_sel_dis((gpio_num_t)pin);
  for (uint8_t pin : {PIN_BUZZER, PIN_LCD_LIGHT}) gpio_sleep_sel_dis((gpio_num_t)pin);
#ifdef PIN_LCD_POWER
  gpio_sleep_sel_dis((gpio_num_t)PIN_LCD_POWER);
#endif
  prefs.begin("pocketpet", false);
  bool old = load();
  extras::begin();
  extras::Time t; bool timeKnown = extras::readClock(t);
  app.hasClock = extras::clockChip != 0; app.hasSteps = extras::motion != 0;
  app.begin(old, timeKnown, esp_random());
  if (old) app.catchUp(prefs.getUChar("since", 0));           // carry on from where it was switched off
  if (timeKnown) app.setTime(t.year, t.month, t.day, t.minutes);
  wifi.begin(); if (app.netSaved && !app.home.w.setupLeft) app.askNet();       // only if it was set up in Settings
  if (app.up.state != update::IDLE && !app.home.w.setupLeft && app.core.alive()) app.showUpdate();                  // just updated, or back on the old version
  bool ok = lcd.on(); draw(millis()); lcd.setBrightness(LIGHT_FULL); glow = FULL;
  Serial.printf("Pocket Pet: %s, screen %s, battery %.2f V, step counter %s, clock chip %s\n", old ? "welcome back" : "a new egg", ok ? "ok" : "FAILED", batteryVolts(), app.hasSteps ? "yes" : "no", app.hasClock ? "yes" : "no");
#ifdef BOARD_BREADBOARD
  testAsked = digitalRead(PIN_BTN_A) == LOW;
#endif
}

#ifdef BOARD_BREADBOARD
// Borrows some of the extra memory for the drawing, only while the test runs.
static LGFX_Sprite sheet(&lcd);
static void testWires() {
  setGlow(FULL, millis()); sheet.setColorDepth(16); sheet.setPsram(true);
  if (sheet.createSprite(Paint::W, Paint::H)) wiringTest(sheet, [] { sheet.pushSprite(0, SCREEN_TOP); }); else Serial.println("No memory for the wiring test. Is this an R8 board?");
  sheet.deleteSprite();
}
#endif

void loop() {
  static uint32_t minuteAt = 60000, batteryAt = 0, touched = 0, showUntil = 0, drawnAt = 0; static int minutes = 0, sinceClock = 0; static bool swallow = false;
#ifdef BOARD_BREADBOARD
  if (testAsked) { testAsked = false; testWires(); }
#endif
  uint32_t now = millis(); bool usb = onUsb();

  if (batteryAt == 0 || now - batteryAt > 60000) {
    batteryAt = now ? now : 1;
    float v = batteryVolts(); bool charging = usb || v > 4.3f;  // on USB this pin does not show the battery's own voltage
    app.batteryPct = v > 2.5f && !charging ? percent(v) : -1;
    app.lowBattery = v > 2.5f && v < BAT_LOW_V && !charging;
    if (v > 2.5f && v < BAT_STOP_V && !charging && !radioOn && !wifi.on()) chargeMe();
  }
  while ((int32_t)(now - minuteAt) >= 0) { minuteAt += 60000; app.minute(); minutes++; }
  if (minutes) {                                              // once a minute: steps, and hourly a look at the clock chip
    minutes = 0;
    if (app.hasSteps) app.steps(extras::newSteps());
    extras::Time t;
    if (++sinceClock >= 60 && extras::readClock(t)) {
      sinceClock = 0; int off = t.minutes - app.core.p.clock;
      if (off > 0 && off <= 10) while (off--) app.minute();
      else if (off < 0 && off >= -10) minuteAt += -off * 60000;
    }
  }
  if (app.clockSet) { app.clockSet = false; const world::World& w = app.home.w; extras::setClock({w.year, w.month, w.day, app.core.p.clock}); }
  serialLoop();

  Keys k; k.a = btnA.poll(now); k.b = btnB.poll(now); k.c = btnC.poll(now); board.poll(now, k);
  bool held = btnA.down || btnB.down || btnC.down || board.held();
  if (held || k.any()) { if (glow != FULL) swallow = true; touched = now; }
  if (swallow) { k = Keys(); if (!held) swallow = false; }    // the press that wakes the screen does nothing else
  app.update(k, now);
  if (app.wantVisit) wifi.pause();                            // a visit needs the radio for itself
  visitLoop(now);
  if (app.up.state == update::STARTING) { save(); setGlow(FULL, now); draw(now); delay(1500); ESP.restart(); }
  wifi.updater.loop(now);
  if (!radioOn && wifi.loop(now)) minuteAt = now + 60000 - wifi.seconds * 1000;

  if ((int32_t)(showUntil - now) < 0) showUntil = now;        // so that neither goes stale after weeks untouched
  if (now - touched > OFF_AFTER_S * 1000) touched = now - OFF_AFTER_S * 1000;
  if (app.tune != App::T_NONE && glow != FULL) showUntil = now + CALL_SHOW_S * 1000;
  bool wanted = (int32_t)(showUntil - now) > 0 || radioOn || app.wantVisit || app.mode == App::RINGING || app.mode == App::SCENE || (app.mode == App::NET && wifi.on()) || app.up.busy();
  uint32_t idle = (now - touched) / 1000;
  setGlow(wanted || idle < DIM_AFTER_S ? FULL : idle < OFF_AFTER_S ? DIM : OFF, now);
  if (glow != OFF && now - drawnAt >= (app.fast() ? 33u : 66u)) { drawnAt = now; draw(now); }
  if (app.tune != App::T_NONE) { App::Tune t = app.tune; app.tune = App::T_NONE; play(t); }
  if (app.dirty) { app.dirty = false; save(); }
  keepMinutes(app.unsaved());

  if (glow == OFF && !usb && !held && !radioOn && !wifi.on()) { now = millis(); int32_t left = minuteAt - now; if (left > 0) nap(left + 2); }
  else delay(4);
}
