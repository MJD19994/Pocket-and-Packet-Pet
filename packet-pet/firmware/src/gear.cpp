// ============================================================================
//  gear.cpp - WiFi jobs: scouting, guarding, the checkup, setup page, visits, tags
//  What it sends, in full:
//    Scout    nothing at all
//    Guard    normal traffic to join your own WiFi, ARP questions inside it, a time
//             request (NTP), and phone alerts if you gave it an address for them
//    Tags     nothing over Bluetooth, and nothing over WiFi (both only listen)
//    Meter    nothing at all
//    Checkup  ARP questions and TCP connects inside your own private subnet
//    Setup    its own password-protected network, only while that screen is open
//    Visit    a small ESP-NOW hello, only while that screen is open
//  It has no code to send kick-off (deauth) frames or fake networks.
// ============================================================================
#include <Arduino.h>
#include <BLE.h>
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
#include "setup_page.h"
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

static volatile bool helloWaiting = false; static visit::Hello helloIn;
static void onHello(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (helloWaiting || !info || !info->rx_ctrl || info->rx_ctrl->rssi < visit::MIN_RSSI) return;
  static visit::Hello h; if (visit::open(data, len, h)) { helloIn = h; helloWaiting = true; }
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
  App* app = nullptr; Preferences prefs; Job now_ = IDLE; String ssid, pass; bool joined = false, tried = false; uint32_t joinAt = 0, hopAt = 0; int ch = 1;
  char apName[20] = "", apPass[12] = ""; WebServer* web = nullptr; bool saved = false; uint32_t savedAt = 0; std::vector<setup_page::Found> nearby; bool looking = false;
  // checkup
  lab::Report rep; int prog = 0; uint32_t first = 0, last = 0, me = 0, cursor = 0, stepAt = 0; int phase = 0, tries = 0;
  static constexpr int BATCH = 8; int fds[BATCH]; uint32_t fdIp[BATCH]; int fdServ[BATCH]; int hostI = 0, servI = 0; bool open = false;
  WiFiServer* decoys[3] = {nullptr}; uint32_t visitUntil = 0, helloAt = 0;
  // guard: router address, newcomers, clock.  tags and meter
  uint32_t gateAt = 0, sweepAt = 0, sweepIp = 0, placeAt = 0, scanAt = 0; int sweepTry = 0, fixed = 0; uint8_t gateOdd[6] = {0}, gateTold[6] = {0}; int gateSeen = 0; bool clockAsked = false, clockGood = false, ble = false, placing = false; uint32_t perSecond[14] = {0};
  String pushUrl; int zone = 0;

  void begin(App* a) {
    app = a; rawQ = xQueueCreate(24, sizeof(Raw)); advQ = xQueueCreate(16, sizeof(Adv)); WiFi.persistent(false); WiFi.mode(WIFI_OFF);
    prefs.begin("packetnet", false); ssid = prefs.getString("ssid", ""); pushUrl = prefs.getString("push", ""); zone = prefs.getInt("zone", 0); loadPass();
    kit::Devices v; if (prefs.getBytesLength("devs") == sizeof v && prefs.getBytes("devs", &v, sizeof v) == sizeof v && kit::valid(v)) a->devices.v = v;
    a->watch.setHome(ssid.c_str()); a->watch.homeSec = prefs.getUChar("sec", air::WPA2);
    size_t n = prefs.getBytesLength("trust"); if (n && n % 6 == 0 && n <= sizeof a->watch.trust) { prefs.getBytes("trust", a->watch.trust, n); a->watch.trusted = n / 6; }
  }
  bool hasWifi() override { return ssid.length(); }
  int channel() override { return ch; }
  int labProgress() override { return prog; }
  const lab::Report& report() override { return rep; }
  const char* portalName() override { return apName; }
  const char* portalPass() override { return apPass; }
  void saveTrust() override { prefs.putBytes("trust", app->watch.trust, app->watch.trusted * 6); prefs.putUChar("sec", app->watch.homeSec); app->devices.v.sum = kit::checksum(app->devices.v); prefs.putBytes("devs", &app->devices.v, sizeof app->devices.v); }
  void forgetWifi() override { prefs.clear(); scrub(); ssid = pass = pushUrl = ""; }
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
  Link link() override { return joined ? UP : (now_ == GUARD || now_ == LAB) ? (tried ? FAILED : JOINING) : DOWN; }

  void job(Job j) override {
    if (j == now_) return;
    // Visit keeps talking for a moment so the other pet hears it too.
    if (now_ == VISIT && j == IDLE && helloWaiting) { visitUntil = millis() + 1500; now_ = IDLE; return; }
    stopAll(); now_ = j;
    if (j == IDLE) return;
    if (j == SCOUT || j == METER) { fixed = 0; memset(perSecond, 0, sizeof perSecond); packets = 0; app->watch.restart(millis()); WiFi.mode(WIFI_STA); WiFi.disconnect(); ch = 1; esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE); listen(true, j == METER); }
    if (j == TAGS) startTags();
    if (j == GUARD || j == LAB) { prog = 0; rep = lab::Report(); phase = 0; join(); }
    if (j == VISIT) startVisit();
    if (j == PORTAL) startPortal();
  }

  void loop(uint32_t now) {
    static Raw r;                                            // too big for the stack
    for (int i = 0; i < 24 && xQueueReceive(rawQ, &r, 0) == pdTRUE; i++) {
      if (app->watch.feed(r.d, r.len, r.rssi, r.ch, now) && now_ == SCOUT) { int k = -1; for (int j = 0; j < app->watch.count; j++) if (!memcmp(app->watch.nets[j].bssid, r.d + 16, 6)) k = j; if (k >= 0) app->newNetwork(app->watch.nets[k]); }
    }
    if (visitUntil) { hello(now); if ((int32_t)(now - visitUntil) > 0) { visitUntil = 0; if (now_ == IDLE) stopAll(); } }
    switch (now_) {
      case METER: if (now - hopAt > HOP_MS) { uint32_t n = packets * 1000 / (now - hopAt); perSecond[ch] = perSecond[ch] ? (perSecond[ch] * 2 + n) / 3 : n; } [[fallthrough]];
      case SCOUT: if (!fixed && now - hopAt > HOP_MS) { hopAt = now; ch = ch % 13 + 1; esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE); packets = 0; } break;
      case GUARD: keepLink(now); if (joined) { decoyLoop(); gateLoop(now); sweepLoop(now); clockLoop(); } break;
      case TAGS: tagLoop(now); break;
      case LAB: keepLink(now); if (joined && prog >= 0 && prog < 100) labStep(now); break;
      case VISIT: hello(now); if (helloWaiting) { app->met(helloIn); if (now_ == VISIT) { visitUntil = now + 1500; now_ = IDLE; } } break;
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
    closeAll(); for (auto& d : decoys) if (d) { d->end(); delete d; d = nullptr; }
    if (web) { web->stop(); delete web; web = nullptr; }
    if (ble) { BLE.getScan().stop(); BLE.getScan().resetCallbacks(); BLE.end(); ble = placing = false; xQueueReset(advQ); }
    if (WiFi.getMode() != WIFI_MODE_NULL) { listen(false); esp_now_deinit(); WiFi.disconnect(true); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); }
    joined = tried = false; helloWaiting = false; visitUntil = 0; if (rawQ) xQueueReset(rawQ);
  }

  // ---- your own WiFi ----
  void join() { WiFi.mode(WIFI_STA); WiFi.setHostname("packet-pet"); WiFi.setAutoReconnect(true); WiFi.begin(ssid.c_str(), pass.c_str()); joinAt = millis(); tried = false; }
  void keepLink(uint32_t now) {
    bool up = WiFi.status() == WL_CONNECTED;
    if (up && !joined) {
      joined = true; tried = false; ch = WiFi.channel(); app->watch.restart(now); gateAt = now; sweepAt = now + 20000; sweepIp = 0; gateSeen = 0; clockAsked = false;
      // The access point that accepted your password is the first one you can trust.
      if (app->watch.addTrust(WiFi.BSSID())) { wifi_ap_record_t ap; if (app->watch.trusted == 1 && esp_wifi_sta_get_ap_info(&ap) == ESP_OK) app->watch.homeSec = fromAuth(ap.authmode); saveTrust(); }
      if (now_ == GUARD) { listen(true); static const uint16_t P[3] = DECOY_PORTS; for (int i = 0; i < 3; i++) { decoys[i] = new WiFiServer(P[i], 2); decoys[i]->begin(); } }
    }
    if (!up && joined) { joined = false; joinAt = now; }
    if (!up && now - joinAt > 20000) { tried = true; if (now_ == GUARD) { joinAt = now; WiFi.reconnect(); } }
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
  // Asks for every address in your subnet once, slowly, then again ten minutes later.
  void sweepLoop(uint32_t now) {
    if ((int32_t)(now - sweepAt) < 0) return;
    uint32_t a0, b0; if (!lab::range(lwip_ntohl((uint32_t)WiFi.localIP()), lwip_ntohl((uint32_t)WiFi.subnetMask()), a0, b0)) { sweepAt = now + 600000; return; }
    if (sweepIp < a0 || sweepIp > b0) { sweepIp = a0; sweepTry = 0; }
    netif* nif = netif_default; if (!nif) return;
    struct { uint8_t m[6]; uint32_t ip; } hit[BATCH]; int hits = 0; uint32_t mine = lwip_ntohl((uint32_t)WiFi.localIP());
    LOCK_TCPIP_CORE();
    for (int i = 0; i < BATCH && sweepIp + i <= b0; i++) { ip4_addr_t a = lw(sweepIp + i); eth_addr* e; const ip4_addr_t* f; if (sweepIp + i == mine) continue; if (sweepTry && etharp_find_addr(nif, &a, &e, &f) >= 0) { memcpy(hit[hits].m, e->addr, 6); hit[hits++].ip = sweepIp + i; } else etharp_request(nif, &a); }
    UNLOCK_TCPIP_CORE();
    for (int i = 0; i < hits; i++) if (app->devices.see(hit[i].m, hit[i].ip)) { app->stranger(hit[i].m, IPAddress(lwip_htonl(hit[i].ip)).toString().c_str()); saveTrust(); }
    sweepAt = now + 300;
    if (++sweepTry > 2) { sweepTry = 0; sweepIp += BATCH; if (sweepIp > b0) { sweepIp = 0; sweepAt = now + 600000; if (!app->devices.v.learned) { app->devices.v.learned = 1; saveTrust(); } } }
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
      if (!open) {
        bool any = false;
        for (int i = 0; i < BATCH; i++) { fds[i] = -1; if (hostI < rep.hosts) { knock(i, hostI, servI); any = true; if (++servI == lab::NSERV) { servI = 0; hostI++; } } }
        if (!any) { prog = 100; for (int i = 0; i < rep.hosts; i++) { int d = app->devices.find(macs[i]); if (d >= 0) app->devices.v.d[d].open = rep.h[i].open; } app->devices.v.learned = 1; printReport(); return; }
        open = true; stepAt = now; prog = 40 + 59 * hostI / (rep.hosts ? rep.hosts : 1); return;
      }
      fd_set w; FD_ZERO(&w); int mx = -1; for (int f : fds) if (f >= 0) { FD_SET(f, &w); if (f > mx) mx = f; }
      timeval tv = {0, 0};
      if (mx >= 0 && select(mx + 1, nullptr, &w, nullptr, &tv) > 0)
        for (int i = 0; i < BATCH; i++) if (fds[i] >= 0 && FD_ISSET(fds[i], &w)) { int e = 0; socklen_t n = sizeof e; getsockopt(fds[i], SOL_SOCKET, SO_ERROR, &e, &n); if (!e) rep.h[fdIp[i]].open |= 1 << fdServ[i]; close(fds[i]); fds[i] = -1; }
      bool left = false; for (int f : fds) left |= f >= 0;
      if (!left || now - stepAt > 700) closeAll();
    }
  }
  uint8_t macs[lab::MAX_HOSTS][6];
  void addHost(uint32_t ip, const uint8_t* mac) { for (int i = 0; i < rep.hosts; i++) if (rep.h[i].ip == ip) return; if (rep.hosts == lab::MAX_HOSTS) { rep.full = true; return; } memcpy(macs[rep.hosts], mac, 6); rep.h[rep.hosts++] = {ip, 0}; if (app->devices.see(mac, ip)) app->locker.write(air::NEW_DEVICE, IPAddress(lwip_htonl(ip)).toString().c_str(), clock()); }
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

  // ---- visits ----
  void startVisit() {
    helloWaiting = false; WiFi.mode(WIFI_STA); WiFi.disconnect(); esp_wifi_set_channel(visit::CHANNEL, WIFI_SECOND_CHAN_NONE);
    if (esp_now_init() != ESP_OK) return;
    esp_now_register_recv_cb(onHello); esp_now_peer_info_t p = {}; memset(p.peer_addr, 0xFF, 6); p.channel = visit::CHANNEL; p.ifidx = WIFI_IF_STA; esp_now_add_peer(&p);
  }
  void hello(uint32_t now) {
    if (now - helloAt < 180) return;
    helloAt = now; visit::Hello h; app->portrait(h); h.sawYou = helloWaiting; visit::seal(h);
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
      prefs.putString("ssid", s); prefs.remove("trust"); prefs.remove("sec"); prefs.remove("devs"); String u = web->arg("push"); prefs.putString("push", u.length() <= 150 ? u : String()); prefs.putInt("zone", constrain(web->arg("zone").toInt(), -840, 840));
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
