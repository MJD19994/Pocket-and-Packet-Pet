// ============================================================================
//  packet.cpp - Packet Pet for the browser.
//  The pet, its screens and its alarms are the real firmware files. Only the
//  radio is replaced: a browser cannot hear WiFi or Bluetooth, so this file makes
//  up networks, devices and trouble, and hands them over as the same raw frames
//  that a board would hear. What the pet makes of them is its own work.
// ============================================================================
#include <vector>
#include "app.h"
#include "web.h"

#if __has_include("findings.h")
#define FIX_IT_PAGE                              // firmware that has the Fix-it page asks the radio for a little more
#endif

#if __has_include("backup.h")
#define GUARD_STAYS                              // firmware that keeps Guard on behind the other screens
#endif

typedef std::vector<uint8_t> Bytes;
static App app; static LGFX_Sprite canvas;
static const char HOME[] = "MyLab"; static const uint8_t HOME_CHANNEL = 6;
static double epoch = 0;                         // local seconds since 1970 at now = 0

// ---- made-up networks -------------------------------------------------------
struct Ap { uint8_t mac[6]; const char* name; uint8_t ch, sec; int8_t rssi; bool wps; uint8_t pmf; };     // pmf: 0 none, 1 optional, 2 required
#define AP(place, id) {2, 0x1A, 0, 0, place, id}
static const std::vector<Ap> PLACES[] = {
  {{AP(0, 1), HOME, HOME_CHANNEL, air::WPA2_3, -41, false, 1}, {AP(0, 2), "NoodleNet", 1, air::WPA2, -58, false, 0}, {AP(0, 3), "Upstairs", 11, air::WPA2, -66, true, 0}, {AP(0, 4), "", 3, air::WPA2, -77, false, 0},
   {AP(0, 5), "OldPrinter", 9, air::WEP, -80, false, 0}, {AP(0, 6), "Nest of Wires", 6, air::WPA3, -63, false, 2}, {AP(0, 7), "Router McRouterface", 1, air::WPA2, -72, true, 0}, {AP(0, 8), "Baby monitor", 4, air::OPEN, -84, false, 0}, {AP(0, 9), "LAN Solo", 11, air::WPA2_3, -75, false, 1}},
  {{AP(1, 1), "Corner Cafe", 1, air::OPEN, -46, false, 0}, {AP(1, 2), "Corner Cafe staff", 1, air::WPA2, -47, false, 0}, {AP(1, 3), "Bakery till", 6, air::WPA, -68, false, 0}, {AP(1, 4), "Library guest", 11, air::OPEN, -71, false, 0},
   {AP(1, 5), "Sam's phone", 6, air::WPA2, -52, false, 0}, {AP(1, 6), "BookNook", 11, air::WPA2, -74, true, 0}, {AP(1, 7), "Bike shop", 3, air::WPA2_3, -79, false, 1}, {AP(1, 8), "", 8, air::WPA2, -82, false, 0}},
  {{AP(2, 1), "Station free WiFi", 1, air::OPEN, -50, false, 0}, {AP(2, 2), "Train 7", 6, air::OWE, -57, false, 2}, {AP(2, 3), "Railway staff", 11, air::ENTERPRISE, -60, false, 1}, {AP(2, 4), "Kiosk 03", 6, air::WPA, -65, false, 0}, {AP(2, 5), "Ticket machine", 11, air::WPA2, -62, false, 0},
   {AP(2, 6), "Alex's hotspot", 1, air::WPA2_3, -55, false, 1}, {AP(2, 7), "Taxi 114", 9, air::WPA2, -78, true, 0}, {AP(2, 8), "", 11, air::ENTERPRISE, -76, false, 2}, {AP(2, 9), "Hotel lobby", 5, air::OPEN, -83, false, 0}, {AP(2, 10), "Pretzel stand", 13, air::WPA2, -73, false, 0}},
  {{AP(3, 1), "Boathouse", 6, air::WPA2, -69, false, 0}, {AP(3, 2), "Ice cream van", 1, air::WPA2, -61, false, 0}, {AP(3, 3), "Duck cam", 11, air::WEP, -74, false, 0}, {AP(3, 4), "Park guest", 11, air::OPEN, -80, false, 0}, {AP(3, 5), "Drone", 4, air::WPA2, -67, false, 0}}};
static const char* const PLACE_NAMES[] = {"At home", "At the cafe", "At the station", "In the park"};
static const int PLACE_COUNT = 4;
static int place = 0, nearness = -1;             // nearness: 0 to 100 while you walk towards a signal, -1 = not walking
static std::vector<Ap> rogues;                   // fakes that you switched on

static void add(Bytes& v, std::initializer_list<int> l) { for (int x : l) v.push_back((uint8_t)x); }
static void addMac(Bytes& v, const uint8_t* m) { v.insert(v.end(), m, m + 6); }
static void madeUpMac(uint8_t* m) { uint32_t r = dice(), q = dice(); m[0] = 2; m[1] = 0x66; m[2] = r; m[3] = r >> 8; m[4] = q; m[5] = q >> 8; }
static Bytes beacon(const Ap& a, bool answer = false) {
  static const uint8_t ALL[6] = {255, 255, 255, 255, 255, 255}; Bytes v; add(v, {answer ? 0x50 : 0x80, 0, 0, 0}); addMac(v, ALL); addMac(v, a.mac); addMac(v, a.mac); add(v, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x64, 0, a.sec == air::OPEN ? 0x01 : 0x11, 0});
  int n = strlen(a.name); add(v, {0, n}); v.insert(v.end(), a.name, a.name + n); add(v, {3, 1, a.ch});
  std::vector<int> kinds; if (a.sec == air::WPA2) kinds = {2}; if (a.sec == air::WPA2_3) kinds = {2, 8}; if (a.sec == air::WPA3) kinds = {8}; if (a.sec == air::OWE) kinds = {18}; if (a.sec == air::ENTERPRISE) kinds = {1};
  if (kinds.size()) { add(v, {48, 16 + 4 * (int)kinds.size(), 1, 0, 0, 15, 0xAC, 4, 1, 0, 0, 15, 0xAC, 4, (int)kinds.size(), 0}); for (int k : kinds) add(v, {0, 15, 0xAC, k}); add(v, {a.pmf == 2 ? 0xC0 : a.pmf ? 0x80 : 0, 0}); }
  if (a.sec == air::WPA) add(v, {221, 6, 0, 0x50, 0xF2, 1, 1, 0});
  if (a.wps) add(v, {221, 5, 0, 0x50, 0xF2, 4, 1});
  return v;
}
static Bytes kickOff(const uint8_t* from) {
  static int number = 0; number = (number + 1) & 4095;       // each one is a new message, not a repeat of the last
  static const uint8_t ALL[6] = {255, 255, 255, 255, 255, 255}; Bytes v; add(v, {0xC0, 0, 0, 0}); addMac(v, ALL); addMac(v, from); addMac(v, from); add(v, {number << 4 & 255, number >> 4, 7, 0}); return v; }

// ---- made-up devices on the made-up home network ------------------------------
struct Thing { uint8_t mac[6]; uint8_t last; std::vector<int> ports; };
static std::vector<Thing> things;
static void furnish() {
  things = {{{0x3C, 0x84, 0x6A, 1, 2, 1}, 1, {80}}, {{0x3C, 0x84, 0x6A, 7, 1, 20}, 20, {21, 445}}, {{0x3C, 0x84, 0x6A, 9, 4, 30}, 30, {22, 1883}}, {{0x3C, 0x84, 0x6A, 2, 8, 41}, 41, {23, 554}},
            {{0x3C, 0x84, 0x6A, 5, 5, 52}, 52, {5555}}, {{0x3C, 0x84, 0x6A, 3, 3, 60}, 60, {}}, {{0x5E, 0x84, 0x6A, 6, 1, 61}, 61, {}}, {{0x3C, 0x84, 0x6A, 8, 2, 70}, 70, {80}}, {{0x5E, 0x84, 0x6A, 4, 7, 77}, 77, {}}};
}
static uint32_t ipOf(const Thing& t) { return 0xC0A80100u | t.last; }
static uint16_t openDoors(const Thing& t) { uint16_t o = 0; for (int p : t.ports) for (int s = 0; s < lab::NSERV; s++) if (lab::SERVICES[s].port == p) o |= 1 << s; return o; }
static Thing* worst(int* serv) { for (int risk = 2; risk > 0; risk--) for (Thing& t : things) for (int s = 0; s < lab::NSERV; s++) if (openDoors(t) >> s & 1 && lab::SERVICES[s].risk == risk) { *serv = s; return &t; } return nullptr; }

#ifdef FIX_IT_PAGE
static bool onPage() { return app.mode == App::WEB; }
#else
static bool onPage() { return false; }
#endif
#ifdef GUARD_STAYS
static bool onGuard() { return app.onDuty(); }
static bool setGuard(bool on) { bool was = app.guarding; app.guarding = on; return was; }
#else
static bool onGuard() { return app.mode == App::GUARD; }
static bool setGuard(bool) { return false; }
#endif

// ---- the pretend radio ---------------------------------------------------------
// Newer firmware remembers more when it joins again.
template <class W> static auto arrive(W& w, int) -> decltype(w.resume(now)) { return w.resume(now); }
template <class W> static void arrive(W& w, long) { w.restart(now); }

struct WebGear : Gear {
  Job doing = IDLE; bool wifi = true, joined = false; uint32_t since = 0, hopAt = 0, tagAt = 0, sweepAt = 0; int ch = 1, fixed = 0, prog = 0, swept = 0; uint32_t perSecond[14] = {0}; lab::Report rep;
  struct Later { uint32_t at; Bytes frame; int8_t rssi; }; std::vector<Later> later;
  uint8_t bag[6] = {0}; bool followed = false;

#ifdef FIX_IT_PAGE
  static constexpr Job PAGE_JOB = WEB; findings::Gate pin;
  const findings::Gate& gate() override { return pin; }
  const char* address() override { return "192.168.1.42"; }
  uint32_t quiet() override { return now - since; }
  bool checking() override { return false; }
#else
  static constexpr Job PAGE_JOB = IDLE;
#endif
  bool atHome() const { return doing == GUARD || doing == LAB || (doing == PAGE_JOB && doing != IDLE); }     // uses your own WiFi

  void job(Job j) override {
    if (j == doing) return;
#ifdef FIX_IT_PAGE
    if (j == WEB) pin.open(dice); else pin.close();
#endif
    doing = j; since = now; joined = false; later.clear(); fixed = 0; nearness = -1; swept = 0;
    if (atHome()) ch = HOME_CHANNEL;
    if (j == LAB) { prog = 0; rep = lab::Report(); }                              // Guard may come back on while the report is still on screen
    if (j == SCOUT || j == METER) { app.watch.restart(now); ch = 1; hopAt = now; memset(perSecond, 0, sizeof perSecond); }
    if (j == VISIT) { visit::Hello mine; app.portrait(mine); }                     // also notes whether a merge was offered
    if (j == TAGS) { tagAt = 0; followed = false; lookAround(); }
  }
  Link link() override { return joined ? UP : atHome() ? JOINING : DOWN; }
  bool hasWifi() override { return wifi; }
  int channel() override { return ch; }
  void stay(int c) override { fixed = c; if (c) ch = c; nearness = c ? 20 : -1; }
  const uint32_t* load() override { return perSecond; }
  int labProgress() override { return prog; }
  const lab::Report& report() override { return rep; }
  const char* portalName() override { return "PacketPet-DEMO"; }
  const char* portalPass() override { return "not-real"; }
  void forgetWifi() override { wifi = false; }
  void saveTrust() override {}
  void push(const char*, const char*) override {}
  uint32_t clock() override { return (uint32_t)(epoch + now / 1000); }
  uint32_t entropy() override { return dice(); }

  static int8_t wobble(int rssi) { rssi += (int)(dice() % 7) - 3; return rssi > -25 ? -25 : rssi < -92 ? -92 : rssi; }
  static int walkedTo() { return -86 + nearness * 50 / 100; }
  bool hear(const Bytes& b, int rssi) {
    if (!app.watch.feed(b.data(), b.size(), wobble(rssi), ch, now) || doing != SCOUT) return false;
    int i = app.watch.find(b.data() + 16); if (i >= 0) app.newNetwork(app.watch.nets[i]);
    return true;
  }
  void lookAround() { uint32_t h[tags::MARKS]; int n = 0; for (const Ap& a : PLACES[place]) if (n < tags::MARKS) h[n++] = tags::hashMac(a.mac); app.tracker.surroundings(h, n); }
  void hearTags() {
    static const uint8_t KEYS[] = {4, 0x16, 0xAA, 0xFE, 0x40}, PARCEL[] = {3, 3, 0x5A, 0xFD}, AIR[31] = {30, 0xFF, 0x4C, 0, 0x12, 0x19, 0x10}; uint8_t m[6] = {0x42, 0, 0, 0, (uint8_t)place, 1};
    int walk = app.mode == App::FIND ? walkedTo() : 0;
    app.advert(m, KEYS, sizeof KEYS, wobble(walk ? walk : -68)); m[5] = 2; if (place) app.advert(m, PARCEL, sizeof PARCEL, wobble(walk ? walk : -82));
    if (followed) app.advert(bag, AIR, sizeof AIR, wobble(walk ? walk : -56));
  }
  void meetThings(int upTo) { for (; swept < upTo && swept < (int)things.size(); swept++) app.devices.see(things[swept].mac, ipOf(things[swept])); if (swept == (int)things.size()) { if (!app.devices.v.learned) memcpy(app.devices.v.gateway, things[0].mac, 6); app.devices.v.learned = 1; } }

  void loop() {
    if (doing == SCOUT || doing == METER) {
      if (now - hopAt > 220) {
        hopAt = now; if (!fixed) ch = ch % 13 + 1;
        int busy = 4 + dice() % 6; for (int k = 0; k < 2; k++) for (const Ap& a : k ? rogues : PLACES[place]) { if (a.ch == ch) busy += 40 + (a.rssi + 95) * 3; if (a.ch == ch && dice() % 100 < (a.rssi < -78 ? 45u : 90u)) hear(beacon(a), nearness >= 0 && app.mode == App::FIND ? walkedTo() : a.rssi); }
        busy = busy * (75 + dice() % 50) / 100; perSecond[ch] = perSecond[ch] ? (perSecond[ch] * 2 + busy) / 3 : busy;
      }
    }
    if (atHome()) {
      if (place && (app.mode == App::GUARD || app.mode == App::LAB || onPage())) { place = 0; rogues.clear(); since = now; }     // opening one of these takes you home
      if (place) { joined = false; since = now; return; }     // out of reach of your own WiFi: Guard waits
      if (!joined && now - since > 1600) { joined = true; arrive(app.watch, 0); app.watch.addTrust(PLACES[0][0].mac); app.watch.homeSec = PLACES[0][0].sec; since = now; }
      if (joined && doing == GUARD) {
        if (now - hopAt > 1000) { hopAt = now; for (const Ap& a : PLACES[0]) if (a.ch == ch) hear(beacon(a), a.rssi); }
        meetThings((now - since) / 700);
      }
      if (joined && doing == LAB && prog < 100) {
        uint32_t t = now - since; int found = t * things.size() / 4000; if (found > (int)things.size()) found = things.size();
        for (; rep.hosts < found; rep.hosts++) rep.h[rep.hosts] = {ipOf(things[rep.hosts]), openDoors(things[rep.hosts])};
        prog = t < 4000 ? t / 100 : 40 + (t - 4000) / 80; if (prog >= 100) { prog = 100; meetThings(99); for (const Thing& x : things) { int d = app.devices.find(x.mac); if (d >= 0) app.devices.v.d[d].open = openDoors(x); } }
      }
    }
    if (doing == TAGS && now - tagAt > 900) { tagAt = now; hearTags(); }
    if (doing == VISIT && now - since > 3500) {
      visit::Hello h; memset(&h, 0, sizeof h); static const uint8_t WHO[] = {critter::FERNLING, critter::KITTLE, critter::TUSKER, critter::PIPWING}, WEARS[] = {critter::STRAW, critter::BOW, critter::PARTY, critter::FLOWER}; int i = dice() % 4;
      critter::Grid g; critter::Look k; k.hat = WEARS[i]; critter::draw(g, WHO[i], critter::HAPPY, 0, k); critter::toPortrait(g, h.pic); strcpy(h.name, critter::name(WHO[i])); h.form = WHO[i]; h.court = 1; h.gift = 2; visit::seal(h);
      visit::Hello heard; if (visit::open((const uint8_t*)&h, sizeof h, heard)) app.met(heard);
      doing = IDLE;
    }
    for (size_t i = 0; i < later.size();) { if ((int32_t)(now - later[i].at) < 0) { i++; continue; } Later l = later[i]; later.erase(later.begin() + i); hear(l.frame, l.rssi); }
  }
};
static WebGear gear;

// ---- moving the pet along -----------------------------------------------------
static uint32_t minuteAt = 60000;
static void step(const Keys& k) { while ((int32_t)(now - minuteAt) >= 0) { minuteAt += 60000; app.minutes(1); } gear.loop(); app.update(k, now); }
static void press(char c) { Keys k; k.a = c == 'a'; k.b = c == 'b'; k.c = c == 'c'; now += 760; app.update(k, now); }
static bool goHome() { for (int i = 0; i < 24 && app.mode != App::HOME; i++) press('c'); return app.mode == App::HOME; }
// Walks through the pet's menu with its own buttons, between two pictures, so nobody sees it.
static bool takeTo(App::Mode want) {
  if (app.mode == want) return true;
  int item = want == App::GUARD ? 1 : 4; if (!goHome()) return false;
  bool guarded = setGuard(false);
  for (int i = 0; i < 8; i++) { press('b'); if (app.mode == App::SCOUT) break; goHome(); press('a'); if (i == 7) return false; }     // Scout is the first item, so now we know where we are
  goHome(); while (item--) press('a');
  press('b'); if (want == App::TAGS) press('b');
  setGuard(guarded || want == App::GUARD); app.tune = App::T_NONE; return app.mode == want;
}

// Newer firmware keeps a new device waiting until the pet has time to tell; older firmware is told at once.
template <class A> static auto tell(A& a, const Thing& t, int) -> decltype(a.newcomer(t.mac, ipOf(t))) { a.newcomer(t.mac, ipOf(t)); }
template <class A> static void tell(A& a, const Thing& t, long) { char s[20]; snprintf(s, sizeof s, "192.168.1.%d", t.last); a.stranger(t.mac, s); }
template <class A> static auto hush(A& a, int) -> decltype((void)(a.untold.count = 0)) { a.untold.count = 0; }
template <class A> static void hush(A&, long) {}

static void forget() {
  hush(app, 0);
  app.devices.clear(); setGuard(false); gear.job(Gear::IDLE);
#ifdef FIX_IT_PAGE
  app.book.clear();
#endif
#ifdef GUARD_STAYS
  app.pick.clear();
#endif
}

PAGE void start(double localSeconds) {
  epoch = localSeconds; furnish(); canvas.setColorDepth(16); canvas.createSprite(App::W, App::H);
  app.begin(&gear, false, dice(), now); app.watch.setHome(HOME); app.lastKey = now;
}
PAGE uint32_t* frame(int ms) {
  now += ms < 0 ? 0 : ms > 250 ? 250 : ms; Keys k; k.a = pressed[0]; k.b = pressed[1]; k.c = pressed[2]; k.bHeld = heldSince[1] ? (now - heldSince[1] > 60000 ? 60000 : now - heldSince[1]) : 0; memset(pressed, 0, sizeof pressed);
  step(k); app.draw(canvas, now); const uint16_t* b = (const uint16_t*)canvas.getBuffer();
  for (int i = 0; i < 320 * 170; i++) picture[0][i] = rgba((uint16_t)(b[i] << 8 | b[i] >> 8));        // the sprite keeps its colours high byte first
  return picture[0];
}
PAGE const char* screen() {
  switch (app.mode) {
    case App::HOME: return "HOME"; case App::SCOUT: return "SCOUT"; case App::NETS: return "NETS"; case App::GUARD: return "GUARD"; case App::CONSENT: return "CONSENT"; case App::LAB: return "LAB"; case App::REPORT: return "REPORT";
    case App::PORTAL: return "PORTAL"; case App::VISIT: return "VISIT"; case App::ALERT: return "ALERT"; case App::MENU: return "MENU"; case App::TAGS: return "TAGS"; case App::METER: return "METER"; case App::FIND: return "FIND";
    case App::LOGS: return "LOGS"; case App::LOCK: return "LOCK"; case App::WALL_END: return "GAME_END";
#ifdef FIX_IT_PAGE
    case App::WEB: return "WEB";
#endif
    default: return "OTHER";
  }
}
PAGE const char* placeName() { return PLACE_NAMES[place]; }
PAGE const char* petName() { return critter::name(app.core.p.form); }
PAGE int hasMate() { return app.core.p.hasMate; }     // for test.mjs
PAGE int brightness() { return app.core.p.bright * 100 / 240; }
// The same notes that main.cpp plays: pitch, length, pitch, length, 0
PAGE const uint16_t* tune() {
  static const uint16_t CLICK[] = {2600, 12, 0}, OKAY[] = {2000, 50, 2800, 80, 0}, NO[] = {1200, 110, 900, 150, 0}, ALARM[] = {3000, 120, 2200, 120, 3000, 120, 2200, 160, 0}, WIN[] = {2100, 80, 2500, 80, 3100, 160, 0}, GROW[] = {1500, 80, 2000, 80, 2500, 80, 3000, 200, 0}, TICK[] = {3200, 8, 0};
  App::Tune t = app.tune; app.tune = App::T_NONE; if (!app.core.p.sound) return nullptr;
  switch (t) { case App::T_CLICK: return CLICK; case App::T_OK: return OKAY; case App::T_NO: return NO; case App::T_ALARM: return ALARM; case App::T_WIN: return WIN; case App::T_GROW: return GROW; case App::T_TICK: return TICK; default: return nullptr; }
}

// ---- what the page can do -------------------------------------------------------
PAGE int skip(int minutes) {                     // stops early when something happens
  if (app.mode == App::ALERT) return 0;
  if (app.busy() && !app.radio()) goHome();
  int n = 0; for (; n < minutes && app.mode != App::ALERT; n++) { now += 60000; app.lastKey = now; step(Keys()); }
  return n;
}
PAGE void walk() { place = (place + 1) % PLACE_COUNT; rogues.clear(); if (app.mode == App::GUARD) goHome(); if (gear.doing == Gear::TAGS) gear.lookAround(); app.lastKey = now; }
PAGE int guardStays() {                          // 0 = Guard ends with its screen, 1 = it can stay on, 2 = it is on, 3 = it is on but you are away from home
#ifdef GUARD_STAYS
  return !app.guarding ? 1 : place ? 3 : 2;
#else
  return 0;
#endif
}
PAGE void nearer(int percent) { nearness = percent < 0 ? 0 : percent > 100 ? 100 : percent; }
PAGE int walking() { return app.mode == App::FIND ? (nearness < 0 ? nearness = 20 : nearness) : -1; }

enum Trouble { KICKS, TWIN, KARMA, FLOOD, PWNA, NEWCOMER, DECOY, ROUTER, FOLLOWER, FLIPPER };
// 0 = it is on its way, 1 = answer the alert on screen first, 2 = the pet has no WiFi, 3 = it told you about this less than an hour ago, 4 = something went wrong,
// 5 = its list of devices is full
PAGE int trouble(int what) {
  static uint32_t kickedAt = 0, floodedAt = 0, pwnAt = 0;
  if (app.mode == App::ALERT) return 1;
  bool air_ = what <= PWNA, tag = what >= FOLLOWER, listening = app.mode == App::SCOUT || app.mode == App::NETS || (onGuard() && !place);
  if (what == TWIN && !app.watch.trusted) listening = onGuard() && !place;      // it can only spot a copy once it has joined the real one
  if (!tag && !(air_ && listening) && !gear.wifi) return 2;
  if (what == PWNA && pwnAt && now - pwnAt < 3600000) return 3;
  if (tag ? !takeTo(App::TAGS) : !listening || !air_) {
    if (tag) return 4;
    if (place) { place = 0; rogues.clear(); }
    bool calm = app.mode == App::HOME || app.mode == App::MENU || app.mode == App::GUARD;      // it tells about a new device from these
    if ((!onGuard() || (what == NEWCOMER && !calm)) && !takeTo(App::GUARD)) return 4;
  }
  for (int i = 0; !tag && gear.doing == Gear::GUARD && !gear.joined && i < 40; i++) { now += 100; step(Keys()); }
  app.lastKey = now;
  uint8_t m[6]; madeUpMac(m); char s[20];
  auto send = [&](const Bytes& b, uint32_t in, int rssi) { gear.later.push_back({now + in, b, (int8_t)rssi}); };
  switch (what) {
    case KICKS: if (kickedAt && now - kickedAt < 61000) now = kickedAt + 61000; kickedAt = now + 2000; for (int i = 0; i < 16; i++) send(kickOff(PLACES[0][0].mac), 150 + i * 130, -50); break;      // the pet repeats this alert once a minute at most
    case TWIN: { Ap a = {{0}, HOME, HOME_CHANNEL, air::OPEN, -52, false, 0}; memcpy(a.mac, m, 6); rogues.push_back(a); send(beacon(a), 600, a.rssi); break; }
    case KARMA: { static const char* const ASKED[] = {"Hotel lobby", "AirportFree", "Corner Cafe", "Grandma's WiFi", "Office guest"}; for (int i = 0; i < 5; i++) { Ap a = {{0}, ASKED[i], HOME_CHANNEL, air::OPEN, -48, false, 0}; memcpy(a.mac, m, 6); send(beacon(a, true), 300 + i * 200, a.rssi); } break; }
    case FLOOD: { uint32_t ready = app.watch.frames ? 16000 : 0; now += ready; if (floodedAt && now - floodedAt < 61000) now = floodedAt + 61000; floodedAt = now + 3000;
      static const char* const SILLY[] = {"Free WiFi", "Totally safe", "Win a phone", "Definitely not spam", "Click me"}; for (int i = 0; i < 48; i++) { Ap a = {{0}, SILLY[i % 5], 6, air::OPEN, -55, false, 0}; madeUpMac(a.mac); send(beacon(a), 200 + i * 60, a.rssi); } break; }
    case PWNA: { pwnAt = now; Ap a = {{0xDE, 0xAD, 0xBE, 0xEF, 0xDE, 0xAD}, "", HOME_CHANNEL, air::OPEN, -59, false, 0}; send(beacon(a), 600, a.rssi); break; }
    case NEWCOMER: {
      gear.meetThings(99); Thing t; memcpy(t.mac, m, 6); t.mac[0] = dice() & 1 ? 0x5E : 0x3C; t.last = 100 + dice() % 100;
      if (!app.devices.see(t.mac, ipOf(t))) return 5;
      things.push_back(t); tell(app, t, 0);
      gear.swept = things.size(); break; }
    case DECOY: snprintf(s, sizeof s, "192.168.1.%d", things[1 + dice() % (things.size() - 1)].last); { static const uint16_t P[] = {23, 445, 3389}; app.decoy(P[dice() % 3], s); } break;
    case ROUTER: gear.meetThings(99); app.routerMoved(m); break;
    case FOLLOWER:
      madeUpMac(gear.bag); gear.followed = true; gear.hearTags();
      for (int i = 0; i < 13 && app.mode != App::ALERT; i++) { now += 60000; app.lastKey = now; if (i == 4 || i == 8) walk(); gear.hearTags(); step(Keys()); }
      break;
    case FLIPPER: { static const uint8_t F[] = {3, 2, 0x82, 0x30}; app.advert(m, F, sizeof F, -66); break; }
  }
  return 0;
}
PAGE const char* worstFinding() { static char s[60]; int v; Thing* t = worst(&v); if (!t) return ""; snprintf(s, sizeof s, "%s on 192.168.1.%d", lab::SERVICES[v].name, t->last); return s; }
PAGE int devicesReported() { return gear.rep.hosts; }
PAGE void fixWorst() { int v; Thing* t = worst(&v); if (!t) return; for (size_t i = 0; i < t->ports.size(); i++) if (t->ports[i] == lab::SERVICES[v].port) { t->ports.erase(t->ports.begin() + i); return; } }
// On the board this restarts the pet, which then says "back online".
PAGE void finishSetup() { goHome(); gear.wifi = true; app.watch.setHome(HOME); forget(); app.begin(&gear, true, 0, now); app.lastKey = now; }
// 0 = a new parcel, else a pet that has already grown
PAGE void meetPet(int age) {
  static const uint16_t XP[][3] = {{0, 0, 0}, {15, 25, 10}, {380, 60, 70}, {60, 380, 70}, {60, 70, 380}, {1300, 200, 200}, {200, 1300, 200}, {200, 200, 1300}};
  if (age < 0 || age > 7) return;
  if (app.mode == App::ALERT) app.watch.clearAlert(), app.mode = App::HOME;
  goHome(); app.core.p = {}; place = 0; rogues.clear(); furnish(); forget(); app.begin(&gear, false, dice(), now); app.lastKey = now;
  if (!age) return;
  packet::Pet& p = app.core.p; for (int i = 0; i < 3; i++) p.xp[i] = XP[age][i];
  p.age = (age == 1 ? 1 : age < 5 ? 6 : 20) * 1440; p.fuel = 78; p.mood = 82; p.nets = p.xp[1]; p.answers = p.xp[2] / 2;
  app.locker.k.bits = age == 1 ? 40 : age < 5 ? 180 : 400; app.locker.k.badges = 1u << kit::B_BOOT | (age > 1 ? 1u << kit::B_ADULT : 0) | (age > 4 ? 1u << kit::B_MASTER : 0); app.minutes(1);
}

// ---- remembering the pet in this browser ------------------------------------------
struct Save { uint32_t size; packet::Pet pet; kit::Kit kit; kit::Devices devices; uint8_t wifi; };
struct OldSave { uint32_t size; packet::PetV2 pet; kit::Kit kit; kit::Devices devices; uint8_t wifi; };        // kept by a browser that saw v0.3
static Save box;
PAGE Save* saved() { return &box; }
PAGE int saveSize() { return sizeof box; }
PAGE int wantsSaving() { bool d = app.dirty; app.dirty = false; return d; }
PAGE void save() { memset(&box, 0, sizeof box); box.size = sizeof box; box.pet = app.core.p; box.pet.sum = packet::checksum(box.pet); box.kit = app.locker.k; box.kit.sum = kit::checksum(box.kit); box.devices = app.devices.v; box.devices.sum = kit::checksum(box.devices); box.wifi = gear.wifi; }
PAGE int restore() {
  if (box.size == sizeof(OldSave)) { OldSave o; memcpy(&o, &box, sizeof o); if (!packet::read(&o.pet, sizeof o.pet, box.pet)) return 0; box.kit = o.kit; box.devices = o.devices; box.wifi = o.wifi; box.size = sizeof box; }
  if (box.size != sizeof box || !packet::valid(box.pet) || !kit::valid(box.kit)) return 0;
  app.core.p = box.pet; app.locker.k = box.kit; if (kit::valid(box.devices)) app.devices.v = box.devices;
  gear.wifi = box.wifi; app.begin(&gear, true, 0, now); app.lastKey = now; return 1;
}
