// Packet Pet - main program: screen, buttons, sound, battery, saving, sleep.
#include <Arduino.h>
#include <Preferences.h>
#include <driver/rtc_io.h>
#include <esp_rtc_time.h>
#include <esp_sleep.h>
#include <time.h>
#include "config.h"
#include "gear.h"
#include "pcb.h"
#include "breadboard.h"

#ifdef SCREEN_KIND
// A screen on SPI. The PCB has Adafruit's 1.9" 320x170 ST7789 module, which shares the bus with its microSD slot.
class Screen_ : public lgfx::LGFX_Device {
#if SCREEN_KIND == 3
  lgfx::Panel_ILI9341 panel;
#else
  lgfx::Panel_ST7789 panel;
#endif
  lgfx::Bus_SPI bus; lgfx::Light_PWM light;
 public:
  Screen_() {
    auto b = bus.config(); b.spi_host = SPI2_HOST; b.spi_mode = 0; b.freq_write = SCREEN_HZ; b.freq_read = 16000000; b.spi_3wire = false; b.use_lock = true; b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = PIN_SCK; b.pin_mosi = PIN_MOSI; b.pin_miso = PIN_MISO; b.pin_dc = PIN_LCD_DC; bus.config(b); panel.setBus(&bus);
    auto p = panel.config(); p.pin_cs = PIN_LCD_CS; p.pin_rst = PIN_LCD_RST; p.pin_busy = -1; p.panel_width = SCREEN_KIND == 1 ? 170 : 240; p.panel_height = 320; p.offset_x = SCREEN_KIND == 1 ? 35 : 0; p.offset_y = 0;
    p.invert = SCREEN_KIND != 3; p.readable = false; p.rgb_order = false; p.bus_shared = true; panel.config(p);
    auto l = light.config(); l.pin_bl = PIN_LCD_LIGHT; l.invert = false; l.freq = 5000; l.pwm_channel = 7; light.config(l); panel.setLight(&light); setPanel(&panel);
  }
};
#else
// The T-Display-S3's own screen: ST7789 on an 8-bit parallel bus. Pins from LilyGO's pin table.
class Screen_ : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 panel; lgfx::Bus_Parallel8 bus; lgfx::Light_PWM light;
 public:
  Screen_() {
    auto b = bus.config(); b.freq_write = 16000000; b.pin_wr = 8; b.pin_rd = 9; b.pin_rs = 7;
    b.pin_d0 = 39; b.pin_d1 = 40; b.pin_d2 = 41; b.pin_d3 = 42; b.pin_d4 = 45; b.pin_d5 = 46; b.pin_d6 = 47; b.pin_d7 = 48; bus.config(b); panel.setBus(&bus);
    auto p = panel.config(); p.pin_cs = 6; p.pin_rst = 5; p.pin_busy = -1; p.panel_width = 170; p.panel_height = 320; p.offset_x = 35; p.offset_y = 0;
    p.invert = true; p.readable = false; p.rgb_order = false; p.bus_shared = false; panel.config(p);
    auto l = light.config(); l.pin_bl = 38; l.invert = false; l.freq = 5000; l.pwm_channel = 7; light.config(l); panel.setLight(&light); setPanel(&panel);
  }
};
#endif
static Screen_ lcd; static LGFX_Sprite canvas(&lcd); static App app; static Preferences prefs;
RTC_DATA_ATTR static uint32_t lastMinute = 0;                  // counted by a timer that runs on in deep sleep and ignores clock changes
static uint32_t uptime() { return esp_rtc_get_time_us() / 1000000; }

struct Button {
  uint8_t pin; bool down = false; uint32_t since = 0;
  bool poll(uint32_t now) { bool d = digitalRead(pin) == LOW; if (d == down || now - since < 25) return false; down = d; since = now; return d; }
};
static Button btnA{PIN_BTN_A}, btnB{PIN_BTN_B}, btnC{PIN_BTN_C};

static void play(App::Tune t) {
  if (t == App::T_NONE) return;
#ifdef BOARD_PCB
  if (t == App::T_ALARM) for (int i = 0; i < 2; i++) { pcb::buzz(180); delay(90); }              // you feel this one even with the sound off
#endif
  if (!app.core.p.sound) return;
  static const uint16_t CLICK[] = {2600, 12, 0}, OKAY[] = {2000, 50, 2800, 80, 0}, NO[] = {1200, 110, 900, 150, 0}, ALARM[] = {3000, 120, 2200, 120, 3000, 120, 2200, 160, 0}, WIN[] = {2100, 80, 2500, 80, 3100, 160, 0}, GROW[] = {1500, 80, 2000, 80, 2500, 80, 3000, 200, 0}, TICK[] = {3200, 8, 0};
  static const uint16_t* const T[] = {nullptr, CLICK, OKAY, NO, ALARM, WIN, GROW, TICK};
  ledcAttachChannel(PIN_BUZZER, 2000, 10, 2);                  // away from the backlight's channel and timer
  for (const uint16_t* n = T[t]; *n; n += 2) { ledcWriteTone(PIN_BUZZER, n[0]); delay(n[1]); ledcWriteTone(PIN_BUZZER, 0); delay(10); }
  ledcDetach(PIN_BUZZER); pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
}
static bool load() {
  packet::Pet p; kit::Kit k;
  // "pet" is the save of v0.3 and before. It stays as it was, so going back to that version finds the pet of that day.
  auto found = [&](const char* key) { uint8_t b[sizeof p]; size_t n = prefs.getBytesLength(key); return n && n <= sizeof b && prefs.getBytes(key, b, n) == n && packet::read(b, n, p); };
  if (!found("pet3") && !found("pet")) return false;
  if (prefs.getBytesLength("kit") != sizeof k || prefs.getBytes("kit", &k, sizeof k) != sizeof k || !kit::valid(k)) return false;
  app.core.p = p; app.locker.k = k; return true;
}
static void save() {
  app.core.p.sum = packet::checksum(app.core.p); app.locker.k.sum = kit::checksum(app.locker.k);
  prefs.putBytes("pet3", &app.core.p, sizeof(packet::Pet)); prefs.putBytes("kit", &app.locker.k, sizeof(kit::Kit));
}

// ---- over USB: log, report, save, load <text> ----
#ifdef BOARD_BREADBOARD
static bool testAsked = false;
#endif
// For telling an attack from an ordinary goodbye: who, to whom, why, and whether it is a repeat. It has device addresses in it.
static void printKicks(const air::Kick* k, uint32_t next, uint32_t since) {
  Serial.println("  ms  channel dBm  type      from -> to  (network)  number  reason");
  for (int i = 0; i < air::Watch::HEARD; i++) {
    const air::Kick& q = k[(next + i) % air::Watch::HEARD]; if (!q.when) continue;
    auto mac = [](const uint8_t* m) { Serial.printf("%02x:%02x:%02x:%02x:%02x:%02x", m[0], m[1], m[2], m[3], m[4], m[5]); };
    Serial.printf("  %ld  ch %u  %d  %s  ", (long)(int32_t)(q.when - since), q.ch, q.rssi, q.leave ? "disassoc" : "deauth"); mac(q.from); Serial.print(" -> "); mac(q.to); Serial.print("  ("); mac(q.bssid);
    if (q.sealed) Serial.printf(")  %u  signed by the router (PMF), not counted\n", q.seq); else Serial.printf(")  %u  %u %s%s\n", q.seq, q.reason, air::reasonName(q.reason), q.counted ? "" : "  [repeat, not counted]");
  }
}
static void printStorm() { if (app.watch.storms) { Serial.printf("Kick-off storm %lu, up to the moment of the alert:\n", (unsigned long)app.watch.storms); printKicks(app.watch.storm, app.watch.stormFrom, app.watch.stormAt); } }
static void command(const String& s) {
  const kit::Kit& k = app.locker.k;
  if (s == "log") { Serial.println("seconds_since_1970,alert,detail"); for (int i = 0; i < app.locker.lines(); i++) Serial.printf("%lu,\"%s\",\"%s\"\n", (unsigned long)k.log[i].when, air::alertTitle(kit::kind(k.log[i])), k.log[i].text); }
  else if (s == "report") {
    Serial.println("Checkups, newest first:"); for (const kit::Past& p : k.past) if (p.grade) Serial.printf("  %lu  grade %c, %d devices, %d to fix, %d to look at\n", (unsigned long)p.when, p.grade, p.hosts, p.red, p.yellow);
    Serial.println("Devices:"); for (int i = 0; i < app.devices.v.count; i++) { const kit::Device& d = app.devices.v.d[i]; Serial.printf("  %u.%u.%u.%u  %02x:%02x:%02x:%02x:%02x:%02x ", (unsigned)(d.ip >> 24), (unsigned)(d.ip >> 16 & 255), (unsigned)(d.ip >> 8 & 255), (unsigned)(d.ip & 255), d.mac[0], d.mac[1], d.mac[2], d.mac[3], d.mac[4], d.mac[5]); for (int j = 0; j < lab::NSERV; j++) if (d.open >> j & 1) Serial.printf(" %s", lab::SERVICES[j].name); Serial.println(); }
  } else if (s == "save") { save(); Serial.println(app.backupText().c_str()); }
  else if (s.startsWith("load ")) {
    if (app.restore(s.c_str())) { save(); Serial.println("Restored."); Serial.flush(); delay(200); ESP.restart(); }
    else Serial.println("That backup is damaged or from another version. Nothing changed.");
  }
#ifdef BOARD_BREADBOARD
  else if (s == "test") testAsked = true;
#endif
  else if (s == "kicks") { printStorm(); Serial.println("Kick-offs heard lately, repeats included:"); printKicks(app.watch.heard, app.watch.heardAt, millis()); }
  else if (s.length()) Serial.println("Commands: log | report | kicks | save | load <backup>");
}
static void serialLoop() {
  static String line; constexpr size_t MOST = backup::LONGEST;
  while (Serial.available()) { char c = Serial.read(); if (c == '\n' || c == '\r') { line.trim(); command(line); line = ""; } else if (line.length() < MOST) line += c; }
}

#ifdef BOARD_BREADBOARD
static float batteryVolts() { return 0; }                      // USB powered, nothing to measure
#else
static float batteryVolts() { uint32_t mv = 0; for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_BAT_ADC); return mv * 2 / 16000.0f; }
#endif
static int percent(float v) {
  static const float V[] = {3.30f, 3.60f, 3.70f, 3.75f, 3.80f, 3.90f, 4.00f, 4.15f}; static const int P[] = {0, 10, 25, 40, 55, 75, 88, 100};
  if (v <= V[0]) return 0;
  for (int i = 1; i < 8; i++) if (v < V[i]) return P[i - 1] + (int)((P[i] - P[i - 1]) * (v - V[i - 1]) / (V[i] - V[i - 1]));
  return 100;
}

#ifndef BOARD_BREADBOARD
static void sleepNow() {
  save(); theGear().job(Gear::IDLE); lcd.setBrightness(0); lcd.sleep();
#ifdef BOARD_PCB
  pcb::light(0, 0);
#else
  digitalWrite(PIN_LCD_POWER, LOW);
#endif
  while (!digitalRead(PIN_BTN_A) || !digitalRead(PIN_BTN_B) || !digitalRead(PIN_BTN_C)) delay(10);
  uint64_t mask = 0;
  for (uint8_t pin : {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C}) { mask |= 1ULL << pin; rtc_gpio_pullup_en((gpio_num_t)pin); rtc_gpio_pulldown_dis((gpio_num_t)pin); }
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);       // keeps those pull-ups working
  esp_sleep_enable_ext1_wakeup_io(mask, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();                                      // wakes through setup()
}
#endif

static void show() { canvas.pushSprite(0, SCREEN_TOP); }
#ifdef BOARD_BREADBOARD
static void beep() { tone(PIN_BUZZER, 2700, 60); delay(80); noTone(PIN_BUZZER); }
#endif

void setup() {
#ifdef PIN_LCD_POWER
  pinMode(PIN_LCD_POWER, OUTPUT); digitalWrite(PIN_LCD_POWER, HIGH);
#endif
  Serial.setRxBufferSize(4096); Serial.begin(115200);
  for (uint8_t pin : {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C}) { rtc_gpio_deinit((gpio_num_t)pin); pinMode(pin, INPUT_PULLUP); }
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
  prefs.begin("packetpet", false); bool old = load();
#ifdef BOARD_PCB
  pcb::begin();
#endif
  bool ok = lcd.init(); lcd.setRotation(SCREEN_ROTATION); lcd.fillScreen(0);
  canvas.setColorDepth(16); canvas.setPsram(true); bool buf = canvas.createSprite(App::W, App::H) != nullptr;
  app.begin(&theGear(), old, esp_random(), millis()); gearBegin(&app); lcd.setBrightness(app.core.p.bright);
  uint32_t t = uptime(); if (!lastMinute || t < lastMinute) lastMinute = t;
  Serial.printf("Packet Pet: %s\nscreen: %s\nframe buffer: %s\nbattery: %.2f V\n", old ? "welcome back" : "a new parcel", ok ? "ok" : "FAILED", buf ? "ok" : "FAILED", batteryVolts());
#ifdef BOARD_BREADBOARD
  Serial.printf("extra memory: %u bytes%s\n", (unsigned)ESP.getPsramSize(), ESP.getPsramSize() ? "" : " - none found, is this an R8 board?"); testAsked = digitalRead(PIN_BTN_A) == LOW;
#endif
}

void loop() {
  static uint32_t lastDraw = 0, bSince = 0; static bool dim = false;
#ifdef BOARD_BREADBOARD
  if (testAsked) { testAsked = false; lcd.setBrightness(255); wiringTest(canvas, show, beep); lcd.setBrightness(app.core.p.bright); }
#endif
  uint32_t now = millis();
  uint32_t t = uptime(); if (t - lastMinute >= 60) { uint32_t n = (t - lastMinute) / 60; lastMinute += n * 60; app.minutes(n); }

#ifdef BOARD_BREADBOARD
  app.charging = true;                                         // on USB all the time, so it never needs to sleep
#else
  static uint32_t batteryAt = 0; bool usb = Serial.isPlugged();
  if (!batteryAt || now - batteryAt > 5000) {
    batteryAt = now ? now : 1; float v = batteryVolts(); app.charging = v > 4.3f || usb;
#ifdef BOARD_PCB
    app.charging |= digitalRead(PIN_USB_IN) == HIGH;
#endif
    app.battery = v > 2.5f ? percent(v) : -1;
    if (v > 2.5f && v < BAT_STOP_V && !app.charging && now > 3000) sleepNow();
  }
#endif
  Keys k; k.a = btnA.poll(now); k.b = btnB.poll(now); k.c = btnC.poll(now);
  if (k.b) bSince = now;
  k.bHeld = btnB.down ? min<uint32_t>(now - bSince, 60000) : 0;
  if (dim && k.any()) { k = Keys(); app.lastKey = now; }       // the first press only wakes the screen
  gearLoop(now);
  app.update(k, now);
  if (app.dirty) { app.dirty = false; save(); }
  serialLoop(); { static uint32_t told = 0; if (told != app.watch.storms) { told = app.watch.storms; printStorm(); } }
#ifdef BOARD_PCB
  if (app.mode == App::ALERT) pcb::light(now / 300 & 1 ? 160 : 0, 0); else if (app.onDuty()) pcb::light(0, now / 100 % 40 ? 0 : 120); else pcb::light(0, 0);
#endif

  uint32_t idle = (now - app.lastKey) / 1000; bool wantDim = idle >= DIM_AFTER_S && app.mode != App::ALERT && app.mode != App::FIND;
  if (wantDim != dim) { dim = wantDim; lcd.setBrightness(dim ? 14 : app.core.p.bright); }
  else if (!dim) { static uint8_t was = 0; if (was != app.core.p.bright) lcd.setBrightness(was = app.core.p.bright); }
#ifndef BOARD_BREADBOARD
  if (idle >= SLEEP_AFTER_S && !app.busy() && !app.charging) sleepNow();
#endif

  if (now - lastDraw >= 50) { lastDraw = now; app.draw(canvas, now); show(); }
  if (app.tune != App::T_NONE) { App::Tune u = app.tune; app.tune = App::T_NONE; play(u); }
  delay(2);
}
