// ============================================================================
//  gear.cpp - WiFi jobs: scouting, guarding, the checkup, setup page, visits, tags
//  What it sends, in full:
//    Scout    nothing at all
//    Guard    (stays on behind other screens until you stop it) normal traffic to join your own WiFi, ARP questions inside it, a time
//             request (NTP), and phone alerts if you gave it an address for them. Once a day a web request to this project's
//             website, to see if there is a new version (you can turn that off in Settings > Update)
//    Update   the same request when you press the button, and the new version itself once you say install. See shared/updater.h
//    Tags     nothing over Bluetooth, and nothing over WiFi (both only listen)
//    Meter    nothing at all
//    Checkup  ARP questions and TCP connects inside your own private subnet
//    Page     answers on port 80 of your own WiFi and says its name there (mDNS), only while
//             that screen is open. A time request (NTP), as in Checkup. ARP and TCP connects to one device when you ask for a check
//    Setup    its own password-protected network, only while that screen is open
//    Visit    a small ESP-NOW hello, only while that screen is open
//  It has no code to send kick-off (deauth) frames or fake networks.
// ============================================================================
#include <Arduino.h>
#include <BLE.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <bootloader_random.h>
#include <errno.h>
#include <esp_efuse.h>
#include <esp_efuse_table.h>
#include <esp_mac.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <fcntl.h>
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <lwip/sockets.h>
#include <lwip/tcpip.h>
#include <nvs.h>
#include <sys/time.h>
#include "config.h"
#include "gear.h"
#include "breadboard.h"
#include "findings_page.h"
#include "setup_page.h"
#include "updater.h"
#include "vault.h"
#ifdef BOARD_PCB
#include "pcb.h"
#endif

// ---- frames from the WiFi task to the main loop ------------------------------
struct Raw { uint16_t len; int8_t rssi; uint8_t ch; uint8_t d[420]; };
static QueueHandle_t rawQ;
static volatile uint32_t packets = 0;                         // on the current channel, for the channel meter
static void onFrame(void* buf, wifi_promiscuous_pkt_type_t type) {
  packets = packets + 1;
  if (type != WIFI_PKT_MGMT) return;
  const wifi_promiscuous_pkt_t* p = (const wifi_promiscuous_pkt_t*)buf;
  uint8_t t = p->payload[0];
  if (t != 0x80 && t != 0x50 && t != 0xC0 && t != 0xA0) return;
  static Raw r;                                              // only the WiFi task comes here
  int n = (int)p->rx_ctrl.sig_len - 4;                       // without the checksum
  if (n < 26) return;
  r.len = n > (int)sizeof r.d ? sizeof r.d : n; r.rssi = p->rx_ctrl.rssi; r.ch = p->rx_ctrl.channel;
  memcpy(r.d, p->payload, r.len);
  xQueueSend(rawQ, &r, 0);                                   // full queue: drop it, more will come
}

static volatile bool helloWaiting = false, helloOld = false; static visit::Hello helloIn; static visit::Meeting meeting;
static void onHello(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (helloWaiting || !info || !info->rx_ctrl || info->rx_ctrl->rssi < visit::MIN_RSSI) return;
  static visit::Hello h; if (visit::open(data, len, h)) { helloIn = h; helloWaiting = true; } else if (visit::stranger(data, len)) helloOld = true;
}

// ---- Bluetooth adverts, from the Bluetooth task to the main loop ----
struct Adv { uint8_t mac[6]; int8_t rssi; uint8_t len, d[62]; };
static QueueHandle_t advQ;
static void onAdvert(const BLEAdvertisedDevice& dev) {
  size_t n = dev.getPayloadLength(); const uint8_t* p = dev.getPayload(); if (!p || !n) return;
  Adv a; a.len = n > sizeof a.d ? sizeof a.d : n; a.rssi = dev.getRSSI(); memcpy(a.d, p, a.len); dev.getAddress().toEspBdAddr(a.mac);
  if (tags::parse(a.d, a.len).type != tags::NOTHING) xQueueSend(advQ, &a, 0);
}

// ---- phone alerts: one at a time, in a task of its own because a server can be slow ----
struct Note { char url[160], title[40], text[56]; };
static volatile bool pushing = false;
static void pushTask(void* arg) {
  Note* n = (Note*)arg; HTTPClient http; http.setTimeout(8000); http.setConnectTimeout(8000); NetworkClientSecure tls; NetworkClient plain; bool ok;
  if (!strncmp(n->url, "https://", 8)) { tls.useBuiltinCACertBundle(); ok = http.begin(tls, n->url); } else ok = http.begin(plain, n->url);
  if (ok) { http.addHeader("Title", n->title); int code = http.POST((uint8_t*)n->text, strlen(n->text)); Serial.printf("phone alert: %d\n", code); http.end(); }
  delete n; pushing = false; vTaskDelete(nullptr);
}

class RealGear : public Gear {
 public:
  Updater updater; bool getIt = false, wish = false, look = true; uint32_t lookAt = 0;
  App* app = nullptr; Preferences prefs; Job now_ = IDLE; String ssid, pass; bool joined = false, tried = false; uint32_t joinAt = 0, hopAt = 0; int ch = 1;
  char apName[20] = "", apPass[12] = ""; WebServer* web = nullptr; bool saved = false; uint32_t savedAt = 0; std::vector<setup_page::Found> nearby; bool looking = false;
  // checkup
  lab::Report rep; int prog = 0; uint32_t first = 0, last = 0, me = 0, cursor = 0, stepAt = 0; int phase = 0, tries = 0;
  static constexpr int BATCH = 8; int fds[BATCH]; uint32_t fdIp[BATCH]; int fdServ[BATCH]; int hostI = 0, servI = 0; bool open = false;
  WiFiUDP* shouts = nullptr; uint32_t shoutAt = 0, swept = 0; int answers = 0; bool again = false;
  WiFiServer* decoys[3] = {nullptr}; uint32_t helloAt = 0; bool parting = false; Job next = IDLE;
  // guard: router address, newcomers, clock.  tags and meter
  uint32_t gateAt = 0, sweepAt = 0, sweepIp = 0, placeAt = 0, scanAt = 0; int sweepTry = 0, fixed = 0; uint8_t gateOdd[6] = {0}, gateTold[6] = {0}; int gateSeen = 0; bool clockAsked = false, clockGood = false, ble = false, placing = false; uint32_t perSecond[14] = {0};
  String pushUrl; int zone = 0;
  // the Fix-it page
  findings::Gate gate_; findings::Check check; uint32_t usedAt = 0, askAt = 0; int asks = 0, rounds = 0; bool named = false; char addr[16] = "";

  void begin(App* a) {
    app = a; rawQ = xQueueCreate(24, sizeof(Raw)); advQ = xQueueCreate(16, sizeof(Adv)); WiFi.persistent(false); WiFi.mode(WIFI_OFF);
    prefs.begin("packetnet", false); ssid = prefs.getString("ssid", ""); pushUrl = prefs.getString("push", ""); zone = prefs.getInt("zone", 0); loadPass();
    kit::Devices v; if (prefs.getBytesLength("devs") == sizeof v && prefs.getBytes("devs", &v, sizeof v) == sizeof v && kit::valid(v)) a->devices.v = v;
    findings::Notes w; if (prefs.getBytesLength("notes") == sizeof w && prefs.getBytes("notes", &w, sizeof w) == sizeof w && findings::valid(w)) a->book.v = w;
    findings::Pick d; if (prefs.getBytesLength("first") == sizeof d && prefs.getBytes("first", &d, sizeof d) == sizeof d && findings::valid(d)) a->pick.v = d;
    kit::Untold t; if (prefs.getBytesLength("untold") == sizeof t && prefs.getBytes("untold", &t, sizeof t) == sizeof t && kit::valid(t)) a->untold = t;
    look = prefs.getBool("look", true);
#if !defined(BOARD_BREADBOARD) && !defined(BOARD_PCB)
    updater.begin("packet-pet"); if (updater.s.state != update::IDLE) a->showUpdate();
#endif
    a->watch.setHome(ssid.c_str()); a->watch.homeSec = prefs.getUChar("sec", air::WPA2);
    size_t n = prefs.getBytesLength("trust"); if (n && n % 6 == 0 && n <= sizeof a->watch.trust) { prefs.getBytes("trust", a->watch.trust, n); a->watch.trusted = n / 6; }
  }
  bool hasWifi() override { return ssid.length(); }
  int channel() override { return ch; }
  int labProgress() override { return prog; }
  const lab::Report& report() override { return rep; }
  const char* portalName() override { return apName; }
  const char* portalPass() override { return apPass; }
  void saveTrust() override { prefs.putBytes("trust", app->watch.trust, app->watch.trusted * 6); prefs.putUChar("sec", app->watch.homeSec); app->devices.v.sum = kit::checksum(app->devices.v); prefs.putBytes("devs", &app->devices.v, sizeof app->devices.v); app->book.v.sum = kit::checksum(app->book.v); prefs.putBytes("notes", &app->book.v, sizeof app->book.v); app->pick.v.sum = kit::checksum(app->pick.v); prefs.putBytes("first", &app->pick.v, sizeof app->pick.v); app->untold.magic = kit::MAGIC; app->untold.sum = kit::checksum(app->untold); prefs.putBytes("untold", &app->untold, sizeof app->untold); }
  const findings::Gate& gate() override { return gate_; }
  const char* address() override { snprintf(addr, sizeof addr, "%s", WiFi.localIP().toString().c_str()); return addr; }
  uint32_t quiet() override { return millis() - usedAt; }
  bool checking() override { return check.state == findings::Check::BUSY; }
  void forgetWifi() override { prefs.clear(); prefs.putBool("look", look); scrub(); ssid = pass = pushUrl = ""; }
  void stay(int c) override { fixed = c; if (now_ == SCOUT && c) { ch = c; esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE); } }
  const uint32_t* load() override { return perSecond; }
  uint32_t clock() override { time_t t = time(nullptr); return t > 1767225600 ? (uint32_t)(t + zone * 60) : 0; }   // earlier than 2026 = never set
  uint32_t entropy() override { bool quiet = WiFi.getMode() == WIFI_MODE_NULL && !ble; if (quiet) bootloader_random_enable(); uint32_t r = esp_random(); if (quiet) bootloader_random_disable(); return r; }   // true noise needs the radio or this
  void push(const char* title, const char* text) override {
#ifdef BOARD_PCB
    pcb::journal(clock(), title, text);
#endif
    if (!joined || pushing || !pushUrl.startsWith("http")) return;
    Note* n = new Note(); strncpy(n->url, pushUrl.c_str(), sizeof n->url - 1); strncpy(n->title, title, sizeof n->title - 1); strncpy(n->text, text, sizeof n->text - 1);
    pushing = true; if (xTaskCreate(pushTask, "push", 10240, n, 1, nullptr) != pdPASS) { delete n; pushing = false; }
  }
  const update::Status& update() override { return updater.s; }
  void updateGo(bool install) override { getIt = install; wish = true; updater.s.state = update::JOINING; if (!joined) join(); }
  void updateStop() override { wish = false; updater.cancel(); if (!updater.running()) updater.s.state = update::IDLE; }
  bool daily() override { return look; }
  void daily(bool on) override { look = on; prefs.putBool("look", on); }
  bool updateNews() override { return updater.worthTelling(); }
  Link link() override { return joined ? UP : (parting && next == GUARD) ? JOINING : (now_ == GUARD || now_ == LAB || now_ == WEB || now_ == UPDATE) ? (tried ? FAILED : JOINING) : DOWN; }

  void job(Job j) override {
    // Visit keeps talking for a moment so the other pet hears it too. Guard waits for that.
    bool canWait = j == IDLE || j == GUARD;
    if (parting && canWait) { next = j; return; }
    if (j == now_) return;
    if (now_ == VISIT && canWait && meeting.met()) { parting = true; next = j; now_ = IDLE; return; }
    stopAll(); now_ = j;
    if (j == IDLE) return;
    if (j == SCOUT || j == METER) { fixed = 0; memset(perSecond, 0, sizeof perSecond); packets = 0; app->watch.restart(millis()); WiFi.mode(WIFI_STA); WiFi.disconnect(); ch = 1; esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE); listen(true, j == METER); }
    if (j == TAGS) startTags();
    if (j == LAB) { prog = 0; rep = lab::Report(); }          // Guard keeps it: the report may still be on screen when Guard resumes
    if (j == GUARD || j == LAB) { phase = 0; join(); }
    if (j == WEB) { gate_.open([] { return esp_random(); }); check = findings::Check(); usedAt = millis(); join(); }
    if (j == VISIT) startVisit();
    if (j == PORTAL) startPortal();
  }

  void loop(uint32_t now) {
    updater.loop(now);
    static Raw r;                                            // too big for the stack
    for (int i = 0; i < 24 && xQueueReceive(rawQ, &r, 0) == pdTRUE; i++) {
      if (app->watch.feed(r.d, r.len, r.rssi, r.ch, now) && now_ == SCOUT) { int k = -1; for (int j = 0; j < app->watch.count; j++) if (!memcmp(app->watch.nets[j].bssid, r.d + 16, 6)) k = j; if (k >= 0) app->newNetwork(app->watch.nets[k]); }
    }
    if (parting) { hello(now); if (meeting.over(now)) { Job j = next; stopAll(); job(j); } }
    switch (now_) {
      case METER: if (now - hopAt > HOP_MS) { uint32_t n = packets * 1000 / (now - hopAt); perSecond[ch] = perSecond[ch] ? (perSecond[ch] * 2 + n) / 3 : n; } [[fallthrough]];
      case SCOUT: if (!fixed && now - hopAt > HOP_MS) { hopAt = now; ch = ch % 13 + 1; esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE); packets = 0; } break;
      case GUARD: keepLink(now); if (joined) { decoyLoop(); gateLoop(now); joinLoop(now); sweepLoop(now); clockLoop(); dailyLook(now); } break;
      case UPDATE: updateLoop(now); break;
      case TAGS: tagLoop(now); break;
      case LAB: keepLink(now); if (joined) clockLoop(); if (joined && prog >= 0 && prog < 100) labStep(now); break;
      case WEB: keepLink(now); if (joined && web) { clockLoop(); web->handleClient(); if (check.state == findings::Check::BUSY) checkStep(now); } break;
      case VISIT:
        hello(now); if (helloWaiting) { bool both = meeting.hear(helloIn, now); helloWaiting = false; if (both) app->met(meeting.guest); }
        if (helloOld) { helloOld = false; app->metOld(); }
        break;
      case PORTAL: if (looking && WiFi.scanComplete() != WIFI_SCAN_RUNNING) { looking = false; collect(WiFi.scanComplete()); } if (web) web->handleClient(); if (saved && now - savedAt > 1200) { app->dirty = true; delay(50); ESP.restart(); } break;
      default: break;
    }
  }

 private:
  // ---- the WiFi password: locked with a key made from this chip's own numbers, see vault.h ----
  static void chip(uint8_t* id) { memset(id, 0, vault::CHIP); esp_efuse_mac_get_default(id); esp_efuse_read_field_blob(ESP_EFUSE_OPTIONAL_UNIQUE_ID, id + 6, 128); }
  // Deleting a saved value only marks it as deleted. This overwrites what is left of it in the flash.
  bool scrub() { nvs_handle_t h; if (nvs_open("packetnet", NVS_READWRITE, &h) != ESP_OK) return false; bool ok = nvs_purge_all(h) == ESP_OK && nvs_commit(h) == ESP_OK; nvs_close(h); if (ok) prefs.putBool("clean", true); return ok; }
  bool storePass(const String& name, const String& p) {
    uint8_t id[vault::CHIP], fresh[vault::NONCE]; vault::Box b, back; char check[vault::ROOM]; chip(id);
    for (size_t i = 0; i < sizeof fresh; i += 4) { uint32_t r = entropy(); memcpy(fresh + i, &r, 4); }
    bool ok = vault::lock(p.c_str(), name.c_str(), id, fresh, b) && prefs.putBytes("lock", &b, sizeof b) == sizeof b && prefs.getBytes("lock", &back, sizeof back) == sizeof back && vault::unlock(back, name.c_str(), id, check) && p == check;
    vault::wipe(check, sizeof check); return ok;
  }
  void loadPass() {
    if (prefs.isKey("pass")) {                                // from a version that saved it as plain text: lock it, and only then delete that
      pass = prefs.getString("pass", ""); prefs.remove("clean");
      if (storePass(ssid, pass)) prefs.remove("pass"); else Serial.println("WiFi password: could not encrypt it, so it is still saved as plain text");
    } else if (ssid.length()) {
      uint8_t id[vault::CHIP]; vault::Box b; char p[vault::ROOM]; chip(id);
      if (prefs.getBytesLength("lock") == sizeof b && prefs.getBytes("lock", &b, sizeof b) == sizeof b && vault::unlock(b, ssid.c_str(), id, p)) pass = p;
      else { ssid = ""; Serial.println("WiFi password: cannot be read on this board, set up the WiFi again"); }
      vault::wipe(p, sizeof p);
    }
    if (!prefs.isKey("pass") && !prefs.getBool("clean", false) && !scrub()) Serial.println("WiFi password: could not wipe the old copy");
  }

  void listen(bool on, bool all = false) {
    if (on) { wifi_promiscuous_filter_t f = {}; f.filter_mask = all ? WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA | WIFI_PROMIS_FILTER_MASK_CTRL : WIFI_PROMIS_FILTER_MASK_MGMT; esp_wifi_set_promiscuous_filter(&f); esp_wifi_set_promiscuous_rx_cb(onFrame); }
    esp_wifi_set_promiscuous(on);
  }
  void stopAll() {
    updater.finish(); if (now_ == GUARD && !updater.s.ready() && updater.s.state != update::STARTING) updater.s.state = update::IDLE;      // a daily look that was cut off is no news
    closeAll(); for (auto& d : decoys) if (d) { d->end(); delete d; d = nullptr; }
    if (shouts) { shouts->stop(); delete shouts; shouts = nullptr; }
    if (named) { MDNS.end(); named = false; }
    if (web) { web->stop(); delete web; web = nullptr; }
    gate_.close();
    if (ble) { BLE.getScan().stop(); BLE.getScan().resetCallbacks(); BLE.end(); ble = placing = false; xQueueReset(advQ); }
    if (WiFi.getMode() != WIFI_MODE_NULL) { listen(false); esp_now_deinit(); WiFi.disconnect(true); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); }
    joined = tried = false; helloWaiting = helloOld = parting = false; next = IDLE; if (rawQ) xQueueReset(rawQ);
  }

  // ---- your own WiFi ----
  void join() { WiFi.mode(WIFI_STA); WiFi.setSleep(now_ != WEB); WiFi.setHostname("packet-pet"); WiFi.setAutoReconnect(true); WiFi.begin(ssid.c_str(), pass.c_str()); joinAt = millis(); tried = false; }
  void keepLink(uint32_t now) {
    bool up = WiFi.status() == WL_CONNECTED;
    if (up && !joined) {
      joined = true; tried = false; ch = WiFi.channel(); app->watch.resume(now); gateAt = now; sweepAt = now + 8000; sweepIp = 0; swept = answers = 0; gateSeen = 0; clockAsked = false;
      // The access point that accepted your password is the first one you can trust.
      if (app->watch.addTrust(WiFi.BSSID())) { wifi_ap_record_t ap; if (app->watch.trusted == 1 && esp_wifi_sta_get_ap_info(&ap) == ESP_OK) app->watch.homeSec = fromAuth(ap.authmode); saveTrust(); }
      if (now_ == GUARD) { listen(true); static const uint16_t P[3] = DECOY_PORTS; for (int i = 0; i < 3; i++) if (!decoys[i]) { decoys[i] = new WiFiServer(P[i], 2); decoys[i]->begin(); } if (!shouts) { shouts = new WiFiUDP(); shouts->begin(67); } }
      if (now_ == WEB) { listen(true); if (!web) startPage(); }          // it hears your router's settings, for the Your WiFi part
    }
    if (!up && joined) { joined = false; joinAt = now; }
    if (!up && now - joinAt > 20000) { tried = true; if (now_ == GUARD || now_ == WEB) { joinAt = now; WiFi.reconnect(); } }
  }
  void updateLoop(uint32_t now) {
    keepLink(now);
    if (!wish) { updater.poll(); return; }
    if (joined && !updater.running()) { wish = false; if (getIt) updater.install(); else updater.look(); }
    else if (tried) { wish = false; updater.s.state = update::NO_JOIN; }
  }
  // Two minutes after Guard joins your WiFi, and then once a day. It only looks: installing is up to you.
  void dailyLook(uint32_t now) {
    if (updater.poll()) { lookAt = now + (updater.s.state == update::NO_ANSWER ? 3600000 : 86400000); if (!updater.s.ready()) updater.s.state = update::IDLE; }
    if (!updater.s.can || !look || updater.running() || updater.s.ready() || pushing || !update::known(PET_VERSION)) return;
    if (!lookAt) lookAt = now + 120000;
    if ((int32_t)(now - lookAt) >= 0) updater.look();
  }
  static uint8_t fromAuth(wifi_auth_mode_t a) {
    switch (a) { case WIFI_AUTH_OPEN: return air::OPEN; case WIFI_AUTH_WEP: return air::WEP; case WIFI_AUTH_WPA_PSK: return air::WPA; case WIFI_AUTH_WPA2_WPA3_PSK: return air::WPA2_3; case WIFI_AUTH_WPA3_PSK: return air::WPA3; case WIFI_AUTH_OWE: return air::OWE; case WIFI_AUTH_WPA2_ENTERPRISE: return air::ENTERPRISE; default: return air::WPA2; }
  }
  void decoyLoop() {
    static const uint16_t P[3] = DECOY_PORTS;
    for (int i = 0; i < 3; i++) { if (!decoys[i]) continue; WiFiClient c = decoys[i]->accept(); if (!c) continue; String who = c.remoteIP().toString(); c.stop(); Serial.printf("decoy port %u touched by %s\n", P[i], who.c_str()); app->decoy(P[i], who.c_str()); }
  }

  // ---- on guard: has the router's hardware address changed? any newcomers? what time is it? ----
  void gateLoop(uint32_t now) {
    if (now - gateAt < 5000) return;
    gateAt = now; uint32_t gw = lwip_ntohl((uint32_t)WiFi.gatewayIP()); if (!lab::isPrivate(gw)) return;
    uint8_t m[6]; bool got = false; ip4_addr_t a = lw(gw); netif* nif = netif_default; if (!nif) return;
    LOCK_TCPIP_CORE(); eth_addr* e; const ip4_addr_t* f; if (etharp_find_addr(nif, &a, &e, &f) >= 0) { memcpy(m, e->addr, 6); got = true; } etharp_request(nif, &a); UNLOCK_TCPIP_CORE();
    if (!got) return;
    uint8_t* known = app->devices.v.gateway; static const uint8_t NONE[6] = {0};
    if (!memcmp(known, NONE, 6)) { memcpy(known, m, 6); saveTrust(); return; }
    if (!memcmp(known, m, 6)) { gateSeen = 0; memset(gateTold, 0, 6); return; }
    if (memcmp(gateOdd, m, 6)) { memcpy(gateOdd, m, 6); gateSeen = 0; }
    if (++gateSeen == 2 && memcmp(gateTold, m, 6)) { memcpy(gateTold, m, 6); app->routerMoved(m); }            // twice in a row, told once
  }
  // A device that joins calls out for an address. If it is not a known one, look around in a few seconds instead of waiting for the next round.
  void joinLoop(uint32_t now) {
    if (!shouts || now - shoutAt < 250) return;
    shoutAt = now; static uint8_t b[600]; uint8_t m[6];
    for (int i = 0; i < 4 && shouts->parsePacket() > 0; i++) {
      int n = shouts->read(b, sizeof b); if (!lab::joining(b, n, m) || app->devices.find(m) >= 0) continue;
      Serial.println("an unknown device is joining, looking for it");
      if (!sweepIp && (!swept || now - swept > 30000)) sweepAt = now + 4000; else again = true;             // busy looking, or just did
    }
  }
  // Asks for every address in your subnet, slowly, then again five minutes later.
  void sweepLoop(uint32_t now) {
    if ((int32_t)(now - sweepAt) < 0) return;
    uint32_t a0, b0; if (!lab::range(lwip_ntohl((uint32_t)WiFi.localIP()), lwip_ntohl((uint32_t)WiFi.subnetMask()), a0, b0)) { sweepAt = now + 600000; return; }
    if (sweepIp < a0 || sweepIp > b0) { sweepIp = a0; sweepTry = 0; }
    netif* nif = netif_default; if (!nif) return;
    struct { uint8_t m[6]; uint32_t ip; } hit[BATCH]; int hits = 0; uint32_t mine = lwip_ntohl((uint32_t)WiFi.localIP());
    LOCK_TCPIP_CORE();
    for (int i = 0; i < BATCH && sweepIp + i <= b0; i++) { ip4_addr_t a = lw(sweepIp + i); eth_addr* e; const ip4_addr_t* f; if (sweepIp + i == mine) continue; if (sweepTry && etharp_find_addr(nif, &a, &e, &f) >= 0) { memcpy(hit[hits].m, e->addr, 6); hit[hits++].ip = sweepIp + i; } else etharp_request(nif, &a); }
    UNLOCK_TCPIP_CORE();
    for (int i = 0; i < hits; i++) if (app->devices.see(hit[i].m, hit[i].ip)) { app->newcomer(hit[i].m, hit[i].ip); Serial.printf("new device: %s\n", IPAddress(lwip_htonl(hit[i].ip)).toString().c_str()); saveTrust(); }
    if (sweepTry == 3) answers += hits;
    sweepAt = now + 300;
    // Four looks of 300 ms: a gadget that saves power can take its time to answer.
    if (++sweepTry > 3) { sweepTry = 0; sweepIp += BATCH; if (sweepIp > b0) { sweepIp = 0; swept = now ? now : 1; sweepAt = now + (again ? 30000 : 300000); again = false; app->devices.looked(); Serial.printf("looked around: %d devices answered, %d known\n", answers, app->devices.v.count); answers = 0; if (!app->devices.v.learned) { app->devices.v.learned = 1; saveTrust(); } } }
  }
  void clockLoop() {
    if (!clockAsked) { clockAsked = true; clockGood = false; configTime(0, 0, "pool.ntp.org", "time.nist.gov"); }
    if (!clockGood && time(nullptr) > 1767225600) {
      clockGood = true;
#ifdef BOARD_PCB
      pcb::setClock(time(nullptr));
#endif
    }
  }

  // ---- tags: Bluetooth listens all the time, and every two minutes WiFi has a look at where we are ----
  void startTags() {
    WiFi.mode(WIFI_STA); WiFi.disconnect(); ble = (bool)BLE.begin(""); if (!ble) { Serial.println("Bluetooth failed"); return; }
    BLEScan sc = BLE.getScan(); sc.setActiveScan(false); sc.setInterval(120); sc.setWindow(80); sc.setFilterDuplicates(false); sc.onResult(onAdvert); placeAt = millis() - 118000; scanAt = 0; placing = false;
  }
  void tagLoop(uint32_t now) {
    if (!ble) return;
    Adv a; while (xQueueReceive(advQ, &a, 0) == pdTRUE) app->advert(a.mac, a.d, a.len, a.rssi);
    BLEScan sc = BLE.getScan(); if (!sc.isScanning() && now - scanAt > 200) { scanAt = now; sc.clearResults(); sc.start(20000); }
    if (!placing && now - placeAt > 120000) { placeAt = now; WiFi.scanNetworks(true, true, true, 110); placing = true; }   // passive: it only listens
    if (placing) {
      int n = WiFi.scanComplete(); if (n == WIFI_SCAN_RUNNING) return;
      placing = false; if (n > 0) { uint32_t h[tags::MARKS]; int k = 0; for (int i = 0; i < n && k < tags::MARKS; i++) { const uint8_t* b = WiFi.BSSID(i); if (b) h[k++] = tags::hashMac(b); } app->tracker.surroundings(h, k); }
      WiFi.scanDelete();
    }
  }

  // ---- checkup: find devices with ARP, then see which ports answer ----
  static ip4_addr_t lw(uint32_t host) { ip4_addr_t a; a.addr = lwip_htonl(host); return a; }
  void labStep(uint32_t now) {
    if (phase == 0) {
      me = lwip_ntohl((uint32_t)WiFi.localIP()); uint32_t mask = lwip_ntohl((uint32_t)WiFi.subnetMask());
      if (!lab::range(me, mask, first, last)) { prog = -1; return; }
      cursor = first; tries = 0; phase = 1; stepAt = 0;
    }
    if (phase == 1) {                                          // eight at a time: the ARP table is small
      if (stepAt && now - stepAt < 90) return;
      netif* nif = netif_default;
      LOCK_TCPIP_CORE();
      if (stepAt) for (int i = 0; i < BATCH && cursor + i <= last; i++) { eth_addr* m; const ip4_addr_t* f; ip4_addr_t a = lw(cursor + i); if (cursor + i != me && nif && etharp_find_addr(nif, &a, &m, &f) >= 0) addHost(cursor + i, m->addr); }
      if (stepAt && ++tries >= 3) { tries = 0; cursor += BATCH; }
      if (cursor <= last && nif) for (int i = 0; i < BATCH && cursor + i <= last; i++) { ip4_addr_t a = lw(cursor + i); if (cursor + i != me) etharp_request(nif, &a); }
      UNLOCK_TCPIP_CORE();
      stepAt = now ? now : 1; prog = 40 * (cursor - first) / (last - first + 1);
      if (cursor > last) { phase = 2; hostI = servI = 0; open = false; }
      return;
    }
    if (phase == 2) {
      if (!knocks(now)) { prog = 40 + 59 * hostI / (rep.hosts ? rep.hosts : 1); return; }
      for (int i = 0; i < rep.hosts; i++) { app->book.result(macs[i], rep.h[i].open, clock(), app->devices); rep.h[i].fine = app->book.fine(macs[i]); }
      app->devices.v.learned = 1; prog = 100; printReport();
    }
  }
  // Tries every port on the list, on every device in the report, eight at a time. True when all of them are done.
  bool knocks(uint32_t now) {
    if (!open) {
      bool any = false;
      for (int i = 0; i < BATCH; i++) { fds[i] = -1; if (hostI < rep.hosts) { knock(i, hostI, servI); any = true; if (++servI == lab::NSERV) { servI = 0; hostI++; } } }
      if (!any) return true;
      open = true; stepAt = now; return false;
    }
    fd_set w; FD_ZERO(&w); int mx = -1; for (int f : fds) if (f >= 0) { FD_SET(f, &w); if (f > mx) mx = f; }
    timeval tv = {0, 0};
    if (mx >= 0 && select(mx + 1, nullptr, &w, nullptr, &tv) > 0)
      for (int i = 0; i < BATCH; i++) if (fds[i] >= 0 && FD_ISSET(fds[i], &w)) { int e = 0; socklen_t n = sizeof e; getsockopt(fds[i], SOL_SOCKET, SO_ERROR, &e, &n); if (!e) rep.h[fdIp[i]].open |= 1 << fdServ[i]; close(fds[i]); fds[i] = -1; }
    bool left = false; for (int f : fds) left |= f >= 0;
    if (!left || now - stepAt > 700) closeAll();
    return false;
  }
  uint8_t macs[lab::MAX_HOSTS][6];
  void addHost(uint32_t ip, const uint8_t* mac) { for (int i = 0; i < rep.hosts; i++) if (rep.h[i].ip == ip) return; if (rep.hosts == lab::MAX_HOSTS) { rep.full = true; return; } memcpy(macs[rep.hosts], mac, 6); rep.h[rep.hosts++] = {ip, 0}; if (app->devices.see(mac, ip)) app->newcomer(mac, ip); }
  void knock(int i, int host, int serv) {
    if (!lab::isPrivate(rep.h[host].ip)) return;
    int f = socket(AF_INET, SOCK_STREAM, 0); if (f < 0) return;
    fcntl(f, F_SETFL, fcntl(f, F_GETFL, 0) | O_NONBLOCK);
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(lab::SERVICES[serv].port); a.sin_addr.s_addr = htonl(rep.h[host].ip);
    fdIp[i] = host; fdServ[i] = serv;
    int r = connect(f, (sockaddr*)&a, sizeof a);
    if (r == 0) { rep.h[host].open |= 1 << serv; close(f); return; }
    if (errno != EINPROGRESS) { close(f); return; }
    fds[i] = f;
  }
  void closeAll() { if (open) for (int& f : fds) if (f >= 0) { close(f); f = -1; } open = false; }
  void printReport() {
    Serial.printf("Checkup: %d devices, grade %c\n", rep.hosts, rep.grade());
    for (int i = 0; i < rep.hosts; i++) { Serial.printf("  %s", IPAddress(lwip_htonl(rep.h[i].ip)).toString().c_str()); for (int s = 0; s < lab::NSERV; s++) if (rep.h[i].open >> s & 1) Serial.printf("  %s(%u)", lab::SERVICES[s].name, lab::SERVICES[s].port); Serial.println(); }
  }

  // ---- the Fix-it page: on your own WiFi, behind the PIN on the screen ----
  bool allowed(bool changes) {
    // Other websites cannot send this header to us, so they cannot press buttons in your name.
    if (changes && web->header("X-Pet") != "1") { web->send(403, "text/plain", "Use the pet's own page"); return false; }
    if (!gate_.knows(web->header("Cookie").c_str())) { web->send(401, "text/plain", "PIN needed"); return false; }
    usedAt = millis(); return true;
  }
  void sendState() { web->sendHeader("Cache-Control", "no-store"); web->send(200, "application/json", app->pageJson(check).c_str()); }
  void startPage() {
    named = MDNS.begin("packet-pet"); if (named) MDNS.addService("http", "tcp", 80);
    web = new WebServer(80); static const char* KEEP[] = {"Cookie", "X-Pet"}; web->collectHeaders(KEEP, 2);
    web->on("/", HTTP_GET, [this]() {
      web->sendHeader("Content-Security-Policy", "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'");
      web->sendHeader("Cache-Control", "no-store"); web->sendHeader("Referrer-Policy", "no-referrer"); web->send_P(200, "text/html", findings::PAGE);
    });
    web->on("/pin", HTTP_POST, [this]() {
      if (web->header("X-Pet") != "1") { web->send(403, "text/plain", "Use the pet's own page"); return; }
      uint32_t now = millis(); if (gate_.locked(now)) { web->send(429, "text/plain", "Too many wrong PINs. Wait half a minute."); return; }
      if (!gate_.enter(web->arg("pin").c_str(), now)) { web->send(403, "text/plain", "That is not the PIN on the screen."); return; }
      usedAt = now; web->sendHeader("Set-Cookie", String("pet=") + gate_.key + "; Path=/; HttpOnly; SameSite=Strict"); web->send(200, "text/plain", "ok");
    });
    web->on("/state", HTTP_GET, [this]() { if (allowed(false)) sendState(); });
    web->on("/do", HTTP_POST, [this]() {
      if (!allowed(true)) return;
      String what = web->arg("what"), id = web->arg("id"), name = web->arg("name"); int bit = web->hasArg("bit") ? web->arg("bit").toInt() : -1; bool on = web->arg("on") == "1";
      if (what == "check" ? !startCheck(id.c_str()) : !findings::act(app->forPage(), what.c_str(), id.c_str(), bit, on, name.c_str())) { web->send(400, "text/plain", "That did not work. Refresh the page and try again."); return; }
      if (what == "fine" && on) { int left = findings::left(app->devices, app->book).red; app->cheer(left || !(bit >= 0 && bit < lab::NSERV && lab::SERVICES[bit].risk == 2) || id == "wifi" ? "good, one less" : "phew, all checked!", false); }
      if (what == "done") app->dirty = true; else if (what != "check") saveTrust();
      sendState();
    });
    web->on("/backup", HTTP_GET, [this]() { if (allowed(false)) { web->sendHeader("Cache-Control", "no-store"); web->send(200, "text/plain", app->backupText().c_str()); } });
    web->on("/restore", HTTP_POST, [this]() {
      if (!allowed(true)) return;
      if (!app->restore(web->arg("save").c_str())) { web->send(400, "text/plain", "That file is damaged, or from another version. Nothing was changed."); return; }
      sendState();
    });
    web->onNotFound([this]() { web->send(404, "text/plain", "Not here"); });
    web->begin();
  }
  bool startCheck(const char* id) {
    uint8_t m[6]; if (check.state == findings::Check::BUSY || !findings::hexMac(id, m)) return false;
    int d = app->devices.find(m); uint32_t a, b, mine = lwip_ntohl((uint32_t)WiFi.localIP()); if (d < 0 || !lab::range(mine, lwip_ntohl((uint32_t)WiFi.subnetMask()), a, b)) return false;
    uint32_t ip = app->devices.v.d[d].ip; if (ip < a || ip > b || ip == mine) return false;
    check = findings::Check(); check.state = findings::Check::BUSY; memcpy(check.mac, m, 6); rep = lab::Report(); rep.hosts = 1; rep.h[0].ip = ip; phase = 1; asks = rounds = 0; hostI = servI = 0; open = false; return true;
  }
  // First: is it still there, and is it the same device? Then the ports, twice, because a sleepy device can miss the first knock.
  void checkStep(uint32_t now) {
    if (phase == 1) {
      if (asks && now - askAt < 250) return;
      netif* nif = netif_default; if (!nif) return;
      ip4_addr_t a = lw(rep.h[0].ip); eth_addr* e; const ip4_addr_t* f; uint8_t m[6]; bool got = false;
      LOCK_TCPIP_CORE(); if (!asks) etharp_cleanup_netif(nif); else if (etharp_find_addr(nif, &a, &e, &f) >= 0) { memcpy(m, e->addr, 6); got = true; } if (!got) etharp_request(nif, &a); UNLOCK_TCPIP_CORE();
      askAt = now; asks++; if (got) { if (memcmp(m, check.mac, 6)) check.state = findings::Check::MOVED; else phase = 2; } else if (asks > 12) check.state = findings::Check::SILENT;
      return;
    }
    if (!knocks(now)) return;
    if (++rounds < 2) { hostI = servI = 0; return; }
    int d = app->devices.find(check.mac); uint16_t was = d < 0 ? 0 : app->devices.v.d[d].open;
    app->book.result(check.mac, rep.h[0].open, clock(), app->devices); check.closed = kit::Locker::count(was & ~rep.h[0].open); check.state = findings::Check::DONE; saveTrust();
    if (check.closed) app->cheer("you fixed it!", true);
  }

  // ---- visits ----
  void startVisit() {
    helloWaiting = helloOld = false; { visit::Hello h; app->portrait(h); meeting.begin(h, esp_random()); } WiFi.mode(WIFI_STA); WiFi.disconnect(); esp_wifi_set_channel(visit::CHANNEL, WIFI_SECOND_CHAN_NONE);
    if (esp_now_init() != ESP_OK) return;
    esp_now_register_recv_cb(onHello); esp_now_peer_info_t p = {}; memset(p.peer_addr, 0xFF, 6); p.channel = visit::CHANNEL; p.ifidx = WIFI_IF_STA; esp_now_add_peer(&p);
  }
  void hello(uint32_t now) {
    if (now - helloAt < 180) return;
    helloAt = now; const visit::Hello& h = meeting.say();
    static const uint8_t ALL[6] = {255, 255, 255, 255, 255, 255}; esp_now_send(ALL, (const uint8_t*)&h, sizeof h);
  }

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
  // ---- setup page: a network with a fresh random password, shown only on the pet's screen ----
  void startPortal() {
    snprintf(apName, sizeof apName, "PacketPet-%04X", (unsigned)(esp_random() & 0xFFFF)); static const char AL[] = "abcdefghjkmnpqrstuvwxyz23456789"; for (int i = 0; i < 10; i++) apPass[i] = AL[esp_random() % (sizeof AL - 1)]; apPass[10] = 0;
    saved = looking = false; nearby.clear(); WiFi.scanDelete(); WiFi.mode(WIFI_AP_STA); collect(WiFi.scanNetworks(false, false, false, 120));
    WiFi.softAP(apName, apPass, 1, 0, 1);                      // one phone at a time
    web = new WebServer(80);
    web->on("/", HTTP_GET, [this]() { web->send_P(200, "text/html", setup_page::PAGE); });
    web->on("/scan", HTTP_GET, [this]() {
      if (web->hasArg("again") && !looking) looking = WiFi.scanNetworks(true, false, false, 120) == WIFI_SCAN_RUNNING;
      web->send(200, "application/json", setup_page::json(nearby, looking).c_str());
    });
    web->on("/save", HTTP_POST, [this]() {
      String s = web->arg("ssid"), p = web->arg("pass"); if (!s.length() || s.length() > 32 || p.length() > vault::MOST) { web->send(400, "text/plain", "Check the name and password"); return; }
      if (!storePass(s, p)) { web->send(500, "text/plain", "The password could not be encrypted, so it was not saved. Restart the pet and set up the WiFi again."); return; }
      if (s != ssid) { prefs.remove("notes"); prefs.remove("first"); } prefs.putString("ssid", s); prefs.remove("trust"); prefs.remove("sec"); prefs.remove("devs"); prefs.remove("untold"); String u = web->arg("push"); prefs.putString("push", u.length() <= 150 ? u : String()); prefs.putInt("zone", constrain(web->arg("zone").toInt(), -840, 840));
      web->send(200, "text/html", "<meta name=viewport content='width=device-width'><body style='font:18px system-ui;background:#0c101a;color:#e2eaf4;padding:30px'>Saved. The pet is restarting."); saved = true; savedAt = millis();
    });
    web->onNotFound([this]() { web->sendHeader("Location", "http://192.168.4.1/"); web->send(302, "text/plain", ""); });
    web->begin();
  }
};

static RealGear gear;
Gear& theGear() { return gear; }
void gearBegin(App* a) { gear.begin(a); }
void gearLoop(uint32_t now) { gear.loop(now); }
void gearKeep() { gear.updater.loop(millis()); }
