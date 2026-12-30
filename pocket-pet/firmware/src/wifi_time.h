// ============================================================================
//  wifi_time.h - "WiFi time": sets the clock over your own WiFi. Off until you
//  set it up in Settings, and never offered anywhere else.
//  What it sends, in full:
//    Setup page   its own password-protected network, only while that screen is open
//    Update       normal traffic to join your WiFi, and web requests to this project's website, when you press the button in
//                 Settings > Update. See shared/updater.h. Then WiFi goes off
//    Set clock    normal traffic to join your WiFi, and one kind of question to a public time server (NTP).
//                 At power-up, once a night, and when you press "set now". Then WiFi goes off
//  Colour build only: Pocket Pet Lite has hardly any room left for it.
// ============================================================================
#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_efuse.h>
#include <esp_efuse_table.h>
#include <esp_mac.h>
#include <esp_random.h>
#include <esp_sntp.h>
#include <nvs.h>
#include <time.h>
#include "setup_page.h"
#include "updater.h"
#include "vault.h"
#include "zone.h"

class WifiTime {
 public:
  Updater updater;
  int seconds = 0;                                             // past the minute, when loop() has just set the clock

  void begin() {
    app.hasNet = true; startUpdater(); store.begin(SPACE, false); String name = store.getString("ssid", ""); char p[vault::ROOM];
    if (!name.length()) return;
    if (zone::read(store.getString("zone", "").c_str(), rule) && unlock(name, p)) { app.netSaved = true; strlcpy(app.netName, name.c_str(), sizeof app.netName); }
    else Serial.println("WiFi time: the saved WiFi cannot be read, set it up again in Settings");
    vault::wipe(p, sizeof p);
  }
  bool on() const { return app.netPage() || app.netBusy() || savedAt; }
  // A visit wants the radio: stop now, and ask for the time again afterwards.
  void pause() { if (app.net == App::N_UPDATING || purpose != App::W_TIME) { updater.finish(); give(updater.s.state); stop(App::N_IDLE); } else if (app.netBusy()) { stop(App::N_IDLE); app.wish = App::W_TIME; } else if (on()) stop(App::N_IDLE); }

  // True when it has just set the clock.
  bool loop(uint32_t now) {
    if (app.wish != App::W_NONE && !on()) {
      App::NetWish w = app.wish; app.wish = App::W_NONE; since = now;
      if (w == App::W_FORGET) forget();
      if (w == App::W_SETUP) look();
      if (w == App::W_TIME && app.netSaved) { if (app.lowBattery) finish(App::N_IDLE, now); else { purpose = w; join(); } }
      if (w == App::W_LOOK || w == App::W_INSTALL) { purpose = w; join(); }
    }
    if (app.upStop && purpose != App::W_TIME) { updater.cancel(); if (!updater.running()) { updater.poll(); purpose = App::W_TIME; app.up.state = updater.s.state == update::STARTING ? update::STARTING : update::IDLE; stop(App::N_IDLE); } return false; }
    switch (app.net) {
      case App::N_LOOKING:
        if (app.mode != App::NET) { stop(App::N_IDLE); break; }
        if (WiFi.scanComplete() == WIFI_SCAN_RUNNING && now - since < 8000) break;
        collect(WiFi.scanComplete()); openPage(now); break;
      case App::N_PAGE:
        if (looking && WiFi.scanComplete() != WIFI_SCAN_RUNNING) { looking = false; collect(WiFi.scanComplete()); }
        web->handleClient();
        if (savedAt) { if (now - savedAt > 1200) { stop(App::N_IDLE); app.askNet(); } }        // give the phone its answer first, then try the new WiFi
        else if (app.mode != App::NET || now - usedAt > 600000) stop(App::N_IDLE);             // the screen was left, or nobody came
        break;
      case App::N_JOINING:
        if (WiFi.status() == WL_CONNECTED && purpose != App::W_TIME) { app.net = App::N_UPDATING; if (purpose == App::W_INSTALL) updater.install(); else updater.look(); app.up.state = updater.s.state; }
        else if (WiFi.status() == WL_CONNECTED) { app.net = App::N_ASKING; since = now; sntp_set_sync_status(SNTP_SYNC_STATUS_RESET); configTime(0, 0, "pool.ntp.org", "time.nist.gov"); }
        else if (WiFi.status() == WL_NO_SSID_AVAIL ? now - since > 7000 : now - since > 15000) finish(WiFi.status() == WL_NO_SSID_AVAIL ? App::N_FAR : App::N_REFUSED, now);
        break;
      case App::N_UPDATING: { bool over = updater.poll(); app.up.percent = updater.s.percent; if (over) { app.up.offer = updater.s.offer; give(updater.s.state); stop(App::N_IDLE); } break; }
      case App::N_ASKING:
        if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
          zone::Local t = zone::local(rule, time(nullptr)); seconds = t.seconds; bool set = app.netTime(t.year, t.month, t.day, t.minutes);
          Serial.printf("WiFi time: %04d-%02d-%02d %02d:%02d\n", t.year, t.month, t.day, t.minutes / 60, t.minutes % 60); finish(App::N_SET, now); return set;
        }
        if (now - since > 10000) finish(App::N_SILENT, now);
        break;
      default: break;
    }
    return false;
  }

 private:
  static constexpr const char* SPACE = "pocketnet";            // beside the pet's own save, so a backup of the pet never holds the WiFi
  App::NetWish purpose = App::W_TIME; Preferences store; WebServer* web = nullptr; std::vector<setup_page::Found> nearby; zone::Rule rule; bool looking = false; uint32_t since = 0, usedAt = 0, savedAt = 0;

  // ---- the saved WiFi: the password is locked with a key made from this chip's own numbers, see shared/vault.h ----
  static void chip(uint8_t* id) { memset(id, 0, vault::CHIP); esp_efuse_mac_get_default(id); esp_efuse_read_field_blob(ESP_EFUSE_OPTIONAL_UNIQUE_ID, id + 6, 128); }
  bool unlock(const String& name, char* pass) {
    uint8_t id[vault::CHIP]; vault::Box b; chip(id); pass[0] = 0;
    return store.getBytesLength("lock") == sizeof b && store.getBytes("lock", &b, sizeof b) == sizeof b && vault::unlock(b, name.c_str(), id, pass);
  }
  bool keep(const String& name, const String& pass, const String& zoneText) {
    uint8_t id[vault::CHIP], fresh[vault::NONCE]; vault::Box b; char back[vault::ROOM]; chip(id); esp_fill_random(fresh, sizeof fresh);     // the radio is on, so this is true noise
    bool ok = vault::lock(pass.c_str(), name.c_str(), id, fresh, b) && store.putBytes("lock", &b, sizeof b) == sizeof b && store.putString("ssid", name) && store.putString("zone", zoneText) && unlock(name, back) && pass == back;
    vault::wipe(back, sizeof back); return ok;
  }
  // Deleting a saved value only marks it as deleted. The purge overwrites what is left of it in the flash.
  void forget() {
    store.clear(); nvs_handle_t h; if (nvs_open(SPACE, NVS_READWRITE, &h) == ESP_OK) { if (nvs_purge_all(h) != ESP_OK || nvs_commit(h) != ESP_OK) Serial.println("WiFi time: could not wipe the old copy"); nvs_close(h); }
    app.netSaved = false; app.netName[0] = 0; app.net = App::N_IDLE;
  }

  // ---- updates ----
  void startUpdater() {
#ifdef BOARD_TDISPLAY
    updater.begin("pocket-pet"); app.up = updater.s;
#endif
  }
  void give(update::State s) { purpose = App::W_TIME; app.up.state = s; if (s != update::IDLE && s != update::STARTING) app.tune = s == update::READY || s == update::NEWEST ? App::T_OK : App::T_NO; }

  // ---- setting the clock ----
  void join() {
    String name = store.getString("ssid", ""); char p[vault::ROOM]; unlock(name, p);
    WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setHostname("pocket-pet"); WiFi.setAutoReconnect(true); WiFi.begin(name.c_str(), p); vault::wipe(p, sizeof p); app.net = App::N_JOINING;
  }
  void finish(App::NetState s, uint32_t now) {
    if (purpose != App::W_TIME) { give(update::NO_JOIN); stop(App::N_IDLE); return; }
    Serial.printf("WiFi time: %s, %u bytes of memory free\n", s == App::N_SET ? "clock set" : s == App::N_FAR ? "WiFi not found" : s == App::N_REFUSED ? "could not join" : s == App::N_SILENT ? "no answer from the time server" : "skipped, battery low", (unsigned)ESP.getFreeHeap()); stop(s); if (s != App::N_SET) app.netMissed(now);
  }
  void stop(App::NetState s) {
    if (esp_sntp_enabled()) esp_sntp_stop();
    if (web) { web->stop(); delete web; web = nullptr; }
    WiFi.scanDelete(); nearby.clear(); looking = false; savedAt = 0; app.pagePass[0] = 0;
    if (WiFi.getMode() != WIFI_MODE_NULL) { WiFi.setAutoReconnect(false); WiFi.disconnect(true, true); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); }
    app.net = s;
  }

  // ---- the setup page: a network with a fresh random password, shown only on the pet's screen ----
  void look() { WiFi.persistent(false); WiFi.mode(WIFI_AP_STA); WiFi.scanDelete(); WiFi.scanNetworks(true, false, false, 120); app.net = App::N_LOOKING; }
  void collect(int n) {
    if (n < 0) return;                                         // a failed scan keeps the last list
    nearby.clear();
    for (int i = 0; i < n; i++) {
      wifi_auth_mode_t a = WiFi.encryptionType(i);
      uint8_t k = a == WIFI_AUTH_OPEN || a == WIFI_AUTH_OWE ? setup_page::OPEN : a == WIFI_AUTH_WEP || a == WIFI_AUTH_WPA_PSK ? setup_page::TOO_OLD : a == WIFI_AUTH_WPA2_PSK || a == WIFI_AUTH_WPA_WPA2_PSK || a == WIFI_AUTH_WPA3_PSK || a == WIFI_AUTH_WPA2_WPA3_PSK ? setup_page::LOCKED : setup_page::WORK;
      setup_page::add(nearby, WiFi.SSID(i).c_str(), WiFi.RSSI(i), k);
    }
    WiFi.scanDelete();
  }
  void openPage(uint32_t now) {
    static const char AL[] = "abcdefghjkmnpqrstuvwxyz23456789"; snprintf(app.pageName, sizeof app.pageName, "PocketPet-%04X", (unsigned)(esp_random() & 0xFFFF));
    for (int i = 0; i < 10; i++) app.pagePass[i] = AL[esp_random() % (sizeof AL - 1)];
    app.pagePass[10] = 0; WiFi.softAP(app.pageName, app.pagePass, 1, 0, 1); usedAt = now; app.net = App::N_PAGE;       // one phone at a time
    web = new WebServer(80);
    web->on("/", HTTP_GET, [this]() { usedAt = millis(); web->send_P(200, "text/html", setup_page::PAGE); });
    web->on("/scan", HTTP_GET, [this]() {
      usedAt = millis(); if (web->hasArg("again") && !looking) looking = WiFi.scanNetworks(true, false, false, 120) == WIFI_SCAN_RUNNING;
      web->send(200, "application/json", setup_page::json(nearby, looking).c_str());
    });
    web->on("/save", HTTP_POST, [this]() {
      String s = web->arg("ssid"), p = web->arg("pass"), z = web->arg("zone"); zone::Rule r;
      if (!s.length() || s.length() > 32 || p.length() > vault::MOST || !zone::read(z.c_str(), r)) { web->send(400, "text/plain", "Go back and check the name, password and time zone"); return; }
      if (!keep(s, p, z)) { forget(); app.net = App::N_PAGE; web->send(500, "text/plain", "It could not be saved. Go back and try again."); return; }
      rule = r; app.netSaved = true; strlcpy(app.netName, s.c_str(), sizeof app.netName); savedAt = millis() | 1;
      web->send(200, "text/html", "<meta name=viewport content='width=device-width'><body style='font:18px system-ui;background:#0c101a;color:#e2eaf4;padding:30px'>Saved. The pet is trying it now, so look at its screen. This network goes away.");
    });
    web->onNotFound([this]() { web->sendHeader("Location", "http://192.168.4.1/"); web->send(302, "text/plain", ""); });
    web->begin();
  }
};
