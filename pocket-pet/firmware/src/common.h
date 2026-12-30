// common.h - what the black and white and the colour build both need: buttons, sound, saving, USB commands,
// battery, and the radio for visits. Each main file makes `app` and `prefs` before it includes this.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "backup.h"
#include "config.h"

// ---- buttons: act on press ----------------------------------------------------
struct Button {
  uint8_t pin; bool down = false; uint32_t since = 0;
  bool poll(uint32_t now) {                                   // true once per press
    bool d = digitalRead(pin) == LOW;
    if (d == down || now - since < 25) return false;
    down = d; since = now;
    return d;
  }
};
static Button btnA{PIN_BTN_A}, btnB{PIN_BTN_B}, btnC{PIN_BTN_C};

// ---- sound -------------------------------------------------------------------
static void beep(int hz, int ms) { ledcWriteTone(PIN_BUZZER, hz); delay(ms); ledcWriteTone(PIN_BUZZER, 0); delay(12); }
static void play(App::Tune t) {
  if (t == App::T_NONE || (!app.core.p.sound && t != App::T_ALARM)) return;      // an alarm you set always sounds
  static const uint16_t CLICK[] = {2400, 15, 0}, OKAY[] = {2000, 60, 2700, 90, 0}, NO[] = {1200, 120, 900, 160, 0}, CALL[] = {2700, 90, 2700, 90, 2700, 90, 0},
    WIN[] = {2100, 80, 2400, 80, 2700, 80, 3200, 180, 0}, LOSE[] = {2000, 120, 1700, 120, 1400, 200, 0}, GROW[] = {1600, 90, 2000, 90, 2400, 90, 2000, 90, 3200, 220, 0}, BYE[] = {2400, 200, 2000, 200, 1600, 200, 2000, 350, 0},
    ALARM[] = {2700, 120, 3200, 120, 2700, 120, 3200, 120, 0}, DO[] = {2093, 260, 0}, MI[] = {2637, 260, 0}, SO[] = {3136, 260, 0};
  static const uint16_t* const T[] = {nullptr, CLICK, OKAY, NO, CALL, WIN, LOSE, GROW, BYE, ALARM, DO, MI, SO};
#ifdef PIN_LCD_LIGHT
  ledcAttachChannel(PIN_BUZZER, 2000, 10, 2);                 // away from the backlight's channel and timer
#else
  ledcAttach(PIN_BUZZER, 2000, 10);
#endif
  for (const uint16_t* n = T[t]; *n; n += 2) beep(n[0], n[1]);
  ledcDetach(PIN_BUZZER); pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
}

// ---- saving ------------------------------------------------------------------
static bool load() {
  static uint8_t a[sizeof(pet::Pet)], b[sizeof(world::World)]; static const char* const KEY[2][2] = {{"pet3", "world2"}, {"pet", "world"}};
  for (auto& k : KEY) {                                       // v0.3 and before used the second pair. It stays as it was, so going back to v0.3 finds that pet
    size_t n = prefs.getBytesLength(k[0]), m = prefs.getBytesLength(k[1]); if (!n || !m || n > sizeof a || m > sizeof b) continue;
    pet::Pet p; world::World w; if (prefs.getBytes(k[0], a, n) != n || prefs.getBytes(k[1], b, m) != m || !pet::read(a, n, p) || !world::read(b, m, w)) continue;
    app.core.p = p; app.home.w = w; return true;
  }
  return false;
}
// A full save is made every 15 minutes and after everything you do. In between only the number of minutes since then is stored,
// which wears the flash far less, so that switching off loses no more than a minute.
static void keepMinutes(int n) { static int last = -1; if (n != last) { prefs.putUChar("since", n); last = n; } }
static void save() {
  app.core.p.sum = pet::checksum(app.core.p); app.home.w.sum = world::checksum(app.home.w);
  prefs.putBytes("pet3", &app.core.p, sizeof(pet::Pet)); prefs.putBytes("world2", &app.home.w, sizeof(world::World)); app.saved(); keepMinutes(0);
}

// ---- commands over USB: save, load <text>, time 2027-01-31 18:05 -----------------
static void command(const String& s) {
  for (int i = 0; i < 30 && !Serial; i++) delay(10);          // the chip needs 0.1 s to notice the listener, and cuts a long line short until then
  if (s == "save") { char out[backup::TEXT + 1]; save(); backup::write(app.core.p, app.home.w, out); Serial.printf("load %s\n", out); }
  else if (s.startsWith("load ")) {
    pet::Pet p; world::World w;
    if (backup::read(s.c_str() + 5, p, w)) { app.restore(p, w); save(); Serial.println("Restored."); Serial.flush(); delay(200); ESP.restart(); }
    else Serial.println("That backup is damaged or from another version. Nothing changed.");
  } else if (s.startsWith("time ")) {
    int y, mo, d, h, mi;
    if (sscanf(s.c_str() + 5, "%d-%d-%d %d:%d", &y, &mo, &d, &h, &mi) == 5 && h >= 0 && h < 24 && mi >= 0 && mi < 60) { app.setTime(y, mo, d, h * 60 + mi); app.clockSet = true; Serial.println("Clock set."); }
    else Serial.println("Use: time 2027-01-31 18:05");
  }
#ifdef BOARD_BREADBOARD
  else if (s == "test") testAsked = true;
#endif
  else if (s.length()) Serial.println("Commands: save | load <backup> | time YYYY-MM-DD HH:MM");
}
static void serialLoop() {
  static String line;
  while (Serial.available()) { char c = Serial.read(); if (c == '\n' || c == '\r') { line.trim(); command(line); line = ""; } else if (line.length() < backup::TEXT + 16) line += c; }
}

// ---- battery -----------------------------------------------------------------
#ifdef PIN_BAT
static float batteryVolts() { uint32_t mv = 0; for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_BAT); return mv * 2 / 16000.0f; }
#else
static float batteryVolts() { return 0; }                     // the breadboard build: USB powered, nothing to measure
#endif
static int percent(float v) {
  static const float V[] = {3.30f, 3.60f, 3.70f, 3.75f, 3.80f, 3.90f, 4.00f, 4.15f}; static const int P[] = {0, 10, 25, 40, 55, 75, 88, 100};
  if (v <= V[0]) return 0;
  for (int i = 1; i < 8; i++) if (v < V[i]) return P[i - 1] + (int)((P[i] - P[i - 1]) * (v - V[i - 1]) / (V[i] - V[i - 1]));
  return 100;
}

// ---- visits: the radio is on only while the Visit screen is open --------------
static volatile bool heard = false, heardOld = false; static visit::Hello inbox; static bool radioOn = false; static visit::Meeting meeting;
static void onRadio(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (heard || !info || !info->rx_ctrl || info->rx_ctrl->rssi < visit::MIN_RSSI) return;
  static visit::Hello h;
  if (visit::open(data, len, h)) { inbox = h; heard = true; } else if (visit::stranger(data, len)) heardOld = true;
}
static void radio(bool on) {
  if (on == radioOn) return;
  radioOn = on;
  if (on) {
    heard = heardOld = false;
    WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.disconnect();
    esp_wifi_set_channel(visit::CHANNEL, WIFI_SECOND_CHAN_NONE);
    if (esp_now_init() != ESP_OK) { Serial.println("radio failed"); return; }
    esp_now_register_recv_cb(onRadio);
    esp_now_peer_info_t peer = {}; memset(peer.peer_addr, 0xFF, 6); peer.channel = visit::CHANNEL; peer.ifidx = WIFI_IF_STA;
    esp_now_add_peer(&peer);
  } else { esp_now_deinit(); WiFi.mode(WIFI_OFF); }
}
static void visitLoop(uint32_t now) {
  static uint32_t lastSend = 0; static bool begun = false;
  if (!app.wantVisit && !radioOn) { begun = false; return; }
  if (app.wantVisit && (!begun || meeting.met())) { visit::Hello h; app.portrait(h); meeting.begin(h, esp_random()); begun = true; radio(true); heard = heardOld = false; }
  if (heard) { if (app.wantVisit && meeting.hear(inbox, now)) app.met(meeting.guest); heard = false; }
  if (heardOld) { heardOld = false; app.metOld(); }
  if (now - lastSend > 180) {
    lastSend = now; static const uint8_t ALL[6] = {255, 255, 255, 255, 255, 255};
    const visit::Hello& h = meeting.say(); esp_now_send(ALL, (const uint8_t*)&h, sizeof h);
  }
  if (!app.wantVisit && (!meeting.met() || meeting.over(now))) { radio(false); begun = false; }
}
