// ============================================================================
//  app.h - Packet Pet's screens and menus, drawn on a 320 x 170 canvas.
//  Everything that touches a radio goes through Gear, so test/screens.cpp can
//  run this same file on a PC with a pretend one.
//  Buttons: A = next, B = choose, C = back.
// ============================================================================
#pragma once
#include <LovyanGFX.hpp>
#include "air.h"
#include "backup.h"
#include "dojo.h"
#include "hunt.h"
#include "egg_code.h"
#include "findings.h"
#include "kit.h"
#include "lab.h"
#include "packet_core.h"
#include "tags.h"
#include "update.h"
#include "version.h"
#include "visit.h"

struct Keys { bool a = false, b = false, c = false; uint16_t bHeld = 0; bool any() const { return a || b || c; } };

// What the hardware can be asked to do. One radio job at a time.
struct Gear {
  enum Job : uint8_t { IDLE, SCOUT, GUARD, LAB, PORTAL, VISIT, TAGS, METER, WEB, UPDATE };
  enum Link : uint8_t { DOWN, JOINING, UP, FAILED };
  virtual void job(Job j) = 0;
  virtual Link link() = 0;                                  // your own WiFi, for GUARD, LAB and WEB
  virtual bool hasWifi() = 0;                               // has one been set up?
  virtual int channel() = 0;
  virtual void stay(int channel) = 0;                       // SCOUT: listen on this one only, 0 = all of them
  virtual const uint32_t* load() = 0;                       // METER: packets a second on channels 1 to 13
  virtual int labProgress() = 0;                            // 0 to 100, 100 = finished, -1 = refused
  virtual const lab::Report& report() = 0;
  virtual const char* portalName() = 0;
  virtual const char* portalPass() = 0;
  virtual const findings::Gate& gate() = 0;                 // WEB: the PIN for the Fix-it page
  virtual const char* address() = 0;
  virtual uint32_t quiet() = 0;                             // milliseconds since someone with the PIN used the page
  virtual bool checking() = 0;                              // is it looking at one device again?
  virtual void forgetWifi() = 0;
  virtual void saveTrust() = 0;                             // trusted access points, router address, device list, names and marks
  virtual void push(const char* title, const char* text) = 0;   // to your phone, if you set that up
  virtual uint32_t clock() = 0;                             // seconds since 1970 in local time, 0 = not known
  virtual uint32_t entropy() = 0;                           // from the chip's hardware random generator
  virtual const update::Status& update() { static const update::Status none; return none; }   // updates over WiFi: job UPDATE, then one of these
  virtual void updateGo(bool /*install*/) {}
  virtual void updateStop() {}
  virtual bool daily() { return false; }                    // does Guard look for a new version once a day?
  virtual void daily(bool) {}
  virtual bool updateNews() { return false; }               // is there one worth telling about?
  virtual ~Gear() {}
};

class App {
 public:
  static constexpr int W = 320, H = 170;
  enum Mode : uint8_t { HOME, SCOUT, NETS, GUARD, CONSENT, LAB, REPORT, DOJO, STATS, SETTINGS, PORTAL, VISIT, MET, ALERT, MENU, TAGS, METER, FIND, DEVICES, LOG, PASS, DAILY_END, BITS, WALL, WALL_END, LOGS, LOCK, QUESTS, BADGES, LOCKER, THEMES, FORK, NEWS, WEB, CODE, TYPING, UPDATE, MODES };
  enum Tune : uint8_t { T_NONE, T_CLICK, T_OK, T_NO, T_ALARM, T_WIN, T_GROW, T_TICK };
  packet::Core core; air::Watch watch; tags::Tracker tracker; kit::Locker locker; kit::Register devices; findings::Book book; findings::Daily pick; kit::Untold untold{};
  Mode mode = HOME; Tune tune = T_NONE; bool dirty = false; int battery = -1; bool charging = false;

  void begin(Gear* g, bool restored, uint32_t seed, uint32_t now) { gear = g; if (!restored) { core.fresh(seed); locker.fresh(seed * 31 + 7); } if (devices.v.magic != kit::MAGIC) devices.clear(); if (book.v.magic != findings::MAGIC) book.clear(); if (pick.v.magic != findings::PICK_MAGIC) pick.clear(); lastForm = core.p.form; now_ = now; say(restored ? "back online" : "something is in the parcel..."); }
  // Guard stays on until you stop it. It steps aside while one of these screens needs the radio, and comes back afterwards.
  static bool ownsRadio(Mode m) { return m == SCOUT || m == NETS || m == TAGS || m == METER || m == FIND || m == WEB || m == UPDATE || m == LAB || m == PORTAL || m == VISIT || m == MET; }
  bool onDuty() const { return guarding && !ownsRadio(mode == ALERT ? from : mode); }
  bool radio() const { return onDuty() || mode == SCOUT || mode == NETS || mode == TAGS || mode == METER || mode == FIND || mode == WEB; }
  bool busy() const { return radio() || mode == LAB || mode == PORTAL || (mode == UPDATE && gear->update().busy()) || mode == VISIT || mode == ALERT || mode == WALL || mode == BITS || mode == LOGS || mode == LOCK; }

  void minutes(uint32_t n) {
    core.minutes(n);
    uint32_t t = gear->clock(); locker.day(t ? t / 86400 : core.p.age / 1440);
    if (onDuty() && gear->link() == Gear::UP) {
      // Guard can run day and night, so after the first hour of the day it earns food and XP more slowly.
      if (guardDay != locker.k.today) { guardDay = locker.k.today; guardMin = 0; }
      if (guardMin < GUARD_FULL || guardMin % GUARD_SLOW == 0) core.guarded();
      guardMin++; locker.did(kit::Q_GUARD); if (++locker.k.guardMin >= 600) locker.badge(kit::B_GUARD10);
    }
    if (mode == TAGS) { core.watched(); locker.did(kit::Q_TAGS); }
    if (++sinceSave >= 10) { sinceSave = 0; dirty = true; }
  }
  void newNetwork(const air::Net& n) {                      // called for each network not met before
    bool ate = core.newNetwork(); locker.did(kit::Q_NETS); if (core.p.nets >= 100) locker.badge(kit::B_NETS100); if (core.p.nets >= 1000) locker.badge(kit::B_NETS1000);
    if (now_ - saidAt < 1500) return;
    char s[64]; const char* nm = n.hidden ? "a hidden one" : n.ssid;
    static const char* const TASTE[] = {"no lock at all", "WEP? how old is this", "WPA, stale", "WPA2, tasty", "WPA2/3, nice", "WPA3, gourmet", "open but encrypted", "enterprise, fancy"};
    snprintf(s, sizeof s, "%.20s: %s", nm, ate ? TASTE[n.sec & 7] : "I am full"); say(s);
  }
  // Trouble found outside the WiFi listener. If another alert is on screen this one still reaches the log.
  void raise(air::Alert a, const char* text, bool home) {
    if (watch.raise(a)) { watch.alertHome = home; strncpy(detail, text, sizeof detail - 1); detail[sizeof detail - 1] = 0; }
    else locker.write(a, text, gear->clock());
  }
  void decoy(uint16_t port, const char* from) { char s[48]; snprintf(s, sizeof s, "%s tried port %u", from, port); raise(air::CANARY, s, true); }
  // Every device never seen before comes through here, whoever found it. update() tells about it as soon as nothing is in the way.
  void newcomer(const uint8_t* mac, uint32_t ip) {
    if (untold.count == 8) { char s[20]; ipText(ip, s); locker.write(air::NEW_DEVICE, s, gear->clock()); return; }
    memcpy(untold.d[untold.count].mac, mac, 6); untold.d[untold.count++].ip = ip;
  }
  static void ipText(uint32_t ip, char* s) { snprintf(s, 20, "%u.%u.%u.%u", (unsigned)(ip >> 24), (unsigned)(ip >> 16 & 255), (unsigned)(ip >> 8 & 255), (unsigned)(ip & 255)); }
  bool calm() const { return mode == HOME || mode == MENU || mode == GUARD; }
  void tellNewcomers() {
    if (!untold.count || watch.alert != air::NO_ALERT || !calm()) return;
    char s[48];
    if (untold.count > 2) {                                 // one alert for a whole group, and each of them in the log
      for (int i = 0; i < untold.count; i++) { ipText(untold.d[i].ip, s); locker.write(air::NEW_DEVICE, s, gear->clock()); }
      memcpy(who, untold.d[0].mac, 6); snprintf(s, sizeof s, "%d at once, see My devices", untold.count); untold.count = 0; raise(air::NEW_DEVICE, s, true);
    } else { ipText(untold.d[0].ip, s); stranger(untold.d[0].mac, s); untold.d[0] = untold.d[1]; untold.count--; }
    gear->saveTrust();
  }
  void stranger(const uint8_t* mac, const char* ip) { memcpy(who, mac, 6); char s[48]; snprintf(s, sizeof s, "%s %s", ip, kit::Register::random(mac) ? "(private address)" : ""); raise(air::NEW_DEVICE, s, true); }
  void routerMoved(const uint8_t* mac) { memcpy(who, mac, 6); char s[48]; snprintf(s, sizeof s, "now %02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]); raise(air::ARP_SWAP, s, true); }
  void advert(const uint8_t* mac, const uint8_t* d, int len, int8_t rssi) {
    int i = 0; tags::Tracker::News n = tracker.feed(mac, d, len, rssi, now_, &i);
    if (n == tags::Tracker::NO_NEWS) return;
    const tags::Tag& t = tracker.t[i]; char s[48];
    if (n == tags::Tracker::NEW_TAG) { snprintf(s, sizeof s, "%s%s", tags::typeName(t.type), t.away ? ", far from its owner" : ", owner is near"); say(s); locker.badge(kit::B_TAGS); }
    if (n == tags::Tracker::FOLLOWING) { snprintf(s, sizeof s, "%s, %lu min, %u places", tags::typeName(t.type), (unsigned long)((now_ - t.first) / 60000), t.places); memcpy(who, mac, 6); raise(air::FOLLOWED, s, true); }
    if (n == tags::Tracker::NEW_FLIPPER) { snprintf(s, sizeof s, "Bluetooth is on, %d dBm", rssi); raise(air::FLIPPER, s, false); }
  }
  void met(const visit::Hello& h) {
    if (mode != VISIT) return;
    guest = h; cheered = core.visited(); if (cheered) { locker.badge(kit::B_FRIEND); locker.earn(5); if (h.gift != 255) core.gifted(); }
    family = byCode = false; lonely = courting && !h.court; hopeful = !courting && h.court;
    if (offered && h.court) { core.pair(visit::partner(h)); family = true; }
    mode = MET; t0 = now_; tune = T_WIN; dirty = true;
  }
  void metOld() { if (mode == VISIT) oldAt = now_ ? now_ : 1; }          // that pet's firmware speaks another version
  bool oldNear() const { return oldAt && now_ - oldAt < 4000; }
  critter::Look look() const { critter::Look k; k.g = core.p.g; k.hat = core.p.form == critter::PARCEL ? 0 : locker.k.hat; return k; }
  static void picture(visit::Hello& h, uint8_t kind, uint8_t form, const critter::Look& k) {
    memset(&h, 0, sizeof h); critter::Grid g; critter::draw(g, form, critter::HAPPY, 0, k); critter::toPortrait(g, h.pic);
    strncpy(h.name, critter::name(form), 11); h.kind = kind; h.form = form; memcpy(&h.g, &k.g, sizeof k.g); h.hat = k.hat;
  }
  void code(char* out) const { critter::Partner me; me.kind = 1; me.form = core.p.form; me.g = core.p.g; egg::write(me, out); }     // only for an adult
  void portrait(visit::Hello& h) {                          // made once, at the start of a visit
    picture(h, 1, core.p.form, look()); h.generation = core.p.generation; h.court = offered = courting && core.canPair(); h.gift = core.p.age / 97 % 8;   // brings a Pocket Pet something to eat
  }

  void update(const Keys& k, uint32_t now) {
    now_ = now; if (k.any()) lastKey = now;
    if (core.p.form != lastForm) {
      lastForm = core.p.form; tune = T_GROW; char s[40]; snprintf(s, 40, "I am a %s now!", critter::name(lastForm)); say(s); dirty = true;
      if (lastForm == critter::BIT) locker.badge(kit::B_BOOT);
      if (lastForm >= critter::SENTRY && lastForm <= critter::ORACLE) locker.badge(kit::B_ADULT);
      if (lastForm >= critter::WARDEN && lastForm <= critter::ORACLE) locker.badge(kit::B_MASTER);
    }
    if (now - dailyAt > 500) { dailyAt = now; bool was = pick.v.done; if (pick.refresh(gear->clock() / 86400, devices, book)) { gear->saveTrust(); if (pick.v.done && !was) cheer("today's fix is done!", false); } }
    if (guarding && !charging && battery >= 0 && battery < GUARD_LOW) { guarding = false; if (mode == GUARD) home(); else if (!ownsRadio(mode)) rest(); say("low battery, guard is off", false); }
    tellNewcomers();
    if (mode != ALERT && watch.alert != air::NO_ALERT && (radio() || calm())) {
      armed = false; from = mode; mode = ALERT; t0 = now; tune = T_ALARM; dirty = true; alertAt = now ? now : 1; char s[48]; summary(s, sizeof s);
      locker.write(watch.alert, s, gear->clock()); locker.badge(kit::B_CAUGHT); if (watch.alert != air::PWNA && watch.alert != air::FLIPPER) core.caught();
      gear->push(air::alertTitle(watch.alert), s); return;
    }
    if (locker.news != 255 && (mode == HOME || mode == MENU)) { newsBadge = locker.news; locker.news = 255; mode = NEWS; t0 = now; tune = T_WIN; dirty = true; }
    switch (mode) {
      case HOME:
        if (k.a) { item = (item + 1) % 7; tune = T_CLICK; }
        if (k.c) { item = (item + 6) % 7; tune = T_CLICK; }
        if (k.b) open(item);
        break;
      case MENU: { int n = menuSize(); if (k.a) { row = (row + 1) % n; tune = T_CLICK; } if (k.c) home(); if (k.b) choose(); break; }
      case SCOUT: if (k.a || k.b) { mode = NETS; row = 0; } if (k.c) home(); break;
      case NETS:
        if (k.a) row = watch.count ? (row + 1) % watch.count : 0;
        if (k.b && watch.count) { int o[air::MAX_NETS]; order(o); const air::Net& n = watch.nets[o[row % watch.count]]; seek(n.bssid, false, n.hidden ? "(hidden)" : n.ssid, n.rssi); gear->stay(n.ch); }
        if (k.c) mode = SCOUT;
        break;
      case TAGS:
        if (k.a) row = tracker.count ? (row + 1) % tracker.count : 0;
        if (k.b && tracker.count) { const tags::Tag& t = tracker.t[row % tracker.count]; seek(t.mac, true, tags::typeName(t.type), t.rssi); }
        if (k.c) menu(TOOLS_M);
        break;
      case FIND: {
        int i = seekTag ? tracker.find(target) : watch.find(target); uint32_t seen = i < 0 ? 0 : seekTag ? tracker.t[i].seen : watch.nets[i].seen; int r = i < 0 ? -100 : seekTag ? tracker.t[i].rssi : watch.nets[i].rssi;
        fresh = i >= 0 && now - seen < 4000; if (fresh) { level = r; if (r > best) best = r; }
        int gap = level > -45 ? 120 : level > -55 ? 250 : level > -65 ? 450 : level > -75 ? 800 : 1500;                 // like a metal detector
        if (fresh && now - t0 > (uint32_t)gap) { t0 = now; tune = T_TICK; }
        if (k.c) { if (seekTag) mode = TAGS; else { mode = NETS; gear->stay(0); } row = 0; }
        break;
      }
      case METER: if (k.c) menu(TOOLS_M); break;
      case GUARD: if (k.b) { guarding = false; home(); say("off duty"); tune = T_OK; } if (k.c) home(); break;
      case CONSENT:
        if (k.c) home();
        if (k.b) armed = true;                              // a new press: the one that opened this page does not count
        if (armed && k.bHeld > 1500) { mode = LAB; paid = false; redBefore = findings::left(devices, book).red; gear->job(Gear::LAB); }
        break;
      case LAB:
        if (k.c) { home(); break; }
        if (gear->labProgress() >= 100 && !paid) {
          paid = true; bool ate = core.labDone(); tune = T_WIN; dirty = true; mode = REPORT; row = 0; if (findings::left(devices, book).red < redBefore) cheer("you fixed something!", true); else say(ate ? "checkup done, good meal" : "checkup done");
          const lab::Report& r = gear->report(); was = locker.k.past[0]; locker.checkup(gear->clock(), r.grade(), r.hosts, r.count(2), r.count(1)); locker.did(kit::Q_CHECKUP); gear->saveTrust(); rest();
        }
        break;
      case REPORT: { int n = gear->report().findings(); if (k.a && n) row = (row + 1) % n; if (k.b) openPage(); if (k.c) home(); break; }
      case WEB: if (k.c) menu(TOOLS_M); else if (gear->quiet() > PAGE_MS) { home(); say("closed the Fix-it page"); } break;
      case DEVICES: { int n = devices.v.count; if (k.a && n) row = (row + 1) % n; if (k.b && n) row = (row + 5) % n; if (k.c) menu(TOOLS_M); break; }
      case LOG: { int n = locker.lines(); if (k.a && n) row = (row + 1) % n; if (k.c) menu(TOOLS_M); break; }
      case PASS: if (k.a || k.b) newPass(); if (k.c) { memset(pass, 0, sizeof pass); menu(TOOLS_M); } break;
      case DOJO: dojoKeys(k); break;
      case DAILY_END: if (k.any() && now - t0 > 700) menu(DOJO_M); break;
      case BITS: bitKeys(k); break;
      case WALL: wall(k); break;
      case LOGS: logKeys(k); break;
      case LOCK: lockKeys(k); break;
      case WALL_END: if (k.any() && now - t0 > 900) menu(DOJO_M); break;
      case STATS: case QUESTS: if (k.any()) menu(ME_M); break;
      case BADGES: if (k.a || k.b) row = (row + 1) % ((kit::BADGES + 5) / 6); if (k.c) menu(ME_M); break;
      case LOCKER: case THEMES: {
        bool hats = mode == LOCKER; int n = hats ? (int)critter::HAT_COUNT : kit::THEMES; if (k.a) row = (row + 1) % n;
        if (k.b) { const kit::Ware& w = hats ? kit::HATS[row] : kit::THEME[row]; if (locker.buy(hats ? locker.k.hats : locker.k.themes, row, w.price)) { (hats ? locker.k.hat : locker.k.theme) = row; tune = T_OK; dirty = true; } else tune = T_NO; }
        if (k.c) menu(ME_M);
        break;
      }
      case FORK:
        if (k.c) menu(ME_M);
        if (k.b) armed = true;
        if (armed && core.canFork() && k.bHeld > 1500) { bool two = core.p.hasMate; if (core.master()) { if (locker.k.forks < 255) locker.k.forks++; locker.badge(kit::B_FORK); locker.earn(200); } core.fork(core.p.rng ^ now); lastForm = core.p.form; tune = T_GROW; dirty = true; home(); say(two ? "a parcel from both of us" : "a new parcel, same family"); }
        break;
      case SETTINGS:
        if (k.a) row = (row + 1) % 6;
        if (k.c) { menu(ME_M); dirty = true; break; }
        if (k.b) {
          if (row == 0) { mode = PORTAL; gear->job(Gear::PORTAL); }
          if (row == 1) { if (sure) { guarding = false; gear->job(Gear::IDLE); gear->forgetWifi(); watch.setHome(""); devices.clear(); untold.count = 0; book.clear(); pick.clear(); sure = false; tune = T_OK; } else sure = true; }
          if (row == 2) core.p.sound ^= 1;
          if (row == 3) core.p.bright = core.p.bright >= 240 ? 40 : core.p.bright + 40;
          if (row == 4) { if (!gear->update().busy() && !gear->update().ready()) gear->updateStop(); showUpdate(); break; }
          if (row == 5) { if (sure) { core.fresh(core.p.rng ^ now); lastForm = core.p.form; sure = false; home(); } else sure = true; }
          dirty = true;
        }
        if (k.a) sure = false;
        break;
      case PORTAL: if (k.c) home(); break;
      case UPDATE: {
        const update::Status& u = gear->update(); if (u.busy()) { if (k.c && u.state != update::STARTING) { gear->updateStop(); stopping = true; } break; }
        if (k.c || stopping) { stopping = weak = false; mode = SETTINGS; row = 4; rest(); break; }
        if (k.a && u.can && gear->hasWifi()) { gear->daily(!gear->daily()); tune = T_CLICK; }
        if (!k.b || !update::words(u, PET_VERSION, gear->hasWifi(), true).button) break;
        tune = T_OK; if (!gear->hasWifi()) { mode = PORTAL; gear->job(Gear::PORTAL); break; }
        weak = u.ready() && !charging && battery >= 0 && battery < update::ENOUGH; if (weak) { tune = T_NO; break; }
        dirty = true; bool get = u.ready(); gear->job(Gear::UPDATE); gear->updateGo(get); break;
      }
      case VISIT: if (k.c || now - t0 > 20000) home(); break;
      case CODE: if (k.a || k.c) menu(VISIT_M); if (k.b) { if (core.canPair()) { typing = egg::Typing(); typed = ""; mode = TYPING; tune = T_CLICK; } else tune = T_NO; } break;
      case TYPING: {
        egg::Typing::Said t = typing.key(k.a, k.b, k.c); if (t == egg::Typing::MOVED) { tune = T_CLICK; typed = ""; } if (t == egg::Typing::LEAVE) mode = CODE; if (t != egg::Typing::FULL) break;
        critter::Partner m;                                 // a friend's pet may look just like this one, so its own code is fine too
        if (!egg::read(typing.s, m)) typed = "no pet has this code";
        else if (!core.canPair()) typed = "not now";
        else { critter::Look l; l.g = m.g; picture(guest, m.kind, m.form, l); core.pair(m); cheered = lonely = hopeful = false; family = byCode = true; mode = MET; t0 = now; tune = T_WIN; dirty = true; break; }
        tune = T_NO; break;
      }
      case MET: if (now - t0 > 6000 || (k.any() && now - t0 > 2500)) home(); break;      // long enough for the other pet to hear us
      case NEWS: if (now - t0 > 5000 || (k.any() && now - t0 > 700)) home(); break;
      case ALERT:
        if (now - t0 < 700) break;                          // so a press meant for something else does not dismiss it
        if (k.b && askable(watch.alert)) {
          if (watch.alert == air::ARP_SWAP) memcpy(devices.v.gateway, who, 6);
          else if (watch.alert == air::FOLLOWED) { int i = tracker.find(who); if (i >= 0) tracker.t[i].ignore = true; }
          else if (watch.alert != air::NEW_DEVICE) watch.addTrust(watch.alertNet.bssid);
          gear->saveTrust(); watch.clearAlert(); mode = from; tune = T_OK;
        } else if (k.any()) { watch.clearAlert(); mode = from; }
        if (mode == WALL || mode == LOGS) pktAt = now;                      // the game waited
        break;
      case MODES: break;
    }
  }

  void draw(LGFX_Sprite& g, uint32_t now);
  void showUpdate() { mode = UPDATE; stopping = weak = false; }
  uint32_t lastKey = 0;
  static constexpr uint32_t PAGE_MS = 15 * 60000;
  findings::Pet forPage() { return {core, locker.k, devices, book, watch, pick}; }
  std::string pageJson(const findings::Check& c) { char b[8], a[8]; Coat k = coat(core.p.form); snprintf(b, 8, "#%06lx", (unsigned long)k.body); snprintf(a, 8, "#%06lx", (unsigned long)k.accent); return findings::json(forPage(), c, gear->clock(), mood(), look(), b, a); }
  struct Coat { uint32_t body, accent; };
  std::string backupText() const { return backup::write(core.p, locker.k); }
  bool restore(const char* s) { if (!backup::read(s, core.p, locker.k)) return false; lastForm = core.p.form; dirty = true; cheer("it is me again!", false); return true; }
  bool glad = true, guarding = false;                                    // on until you stop it, also behind other screens
  static constexpr int GUARD_FULL = 60, GUARD_SLOW = 15, GUARD_LOW = 15;   // minutes a day at full pay, then one in so many; battery % where it stops
  // ---- the network's health shows on the pet's face. It is only a look: a finding never costs fuel, mood or bits. ----
  static constexpr uint32_t CHEER_MS = 3500, JUMPY_MS = 10 * 60000;
  void cheer(const char* s, bool fixed) { say(s); cheerAt = now_ ? now_ : 1; tune = fixed ? T_WIN : T_OK; if (fixed) locker.badge(kit::B_FIXED); }
  bool cheering() const { return cheerAt && now_ - cheerAt < CHEER_MS; }
  bool jumpy() const { return alertAt && now_ - alertAt < JUMPY_MS; }
  static Coat coat(uint8_t form);                           // the pet's colours, 0xRRGGBB
  const dojo::Question& question() const { return q; }
  const dojo::Packet& packet() const { return dojo::PACKETS[pkt]; }
  int bitTarget() const { return want; }
  int homeItem() const { return item; }

 private:
  enum MenuId : uint8_t { DOJO_M, TOOLS_M, ME_M, VISIT_M };
  struct Entry { const char* name; const char* note; Mode m; };
  static constexpr int MENU_N[4] = {6, 7, 7, 3};
  static constexpr Entry MENUS[4][7] = {
    {{"Practice", "endless questions", DOJO}, {"Daily ten", "once a day, for bits", DAILY_END}, {"Bit trainer", "build the number", BITS}, {"Firewall", "let it in or not?", WALL}, {"Log hunt", "which line is trouble?", LOGS}, {"Crack the lock", "a PIN that talks too much", LOCK}},
    {{"Tag watch", "is a tracker with me?", TAGS}, {"Channel meter", "which one is quiet?", METER}, {"My devices", "who is on my WiFi", DEVICES}, {"Alert log", "what I noticed", LOG}, {"Passphrase", "72 random bits", PASS}, {"Find a signal", "pick one, walk to it", NETS}, {"Fix-it page", "findings, on my phone", WEB}},
    {{"Stats", "how am I doing", STATS}, {"Quests", "three a day", QUESTS}, {"Badges", "what I achieved", BADGES}, {"Hats", "spend my bits", LOCKER}, {"Themes", "new colours", THEMES}, {"Fork", "a new parcel, same family", FORK}, {"Settings", "WiFi, sound, light", SETTINGS}},
    {{"Say hello", "hold two pets close", VISIT}, {"Merge", "two adults, one parcel", MET}, {"Egg code", "with a friend far away", CODE}}};
  static const char* menuTitle(int i) { static const char* const n[] = {"Dojo", "Toolbox", "Me", "Visit"}; return n[i]; }

  Gear* gear = nullptr; uint32_t now_ = 0, t0 = 0, saidAt = 0; int item = 0, row = 0, sinceSave = 0; uint8_t lastForm = 0, which = 0, newsBadge = 0; Mode from = HOME;
  uint32_t dailyAt = 0, guardAt = 0, guardDay = 0; int guardMin = 0;
  uint32_t cheerAt = 0, alertAt = 0; int redBefore = 0;
  bool armed = false, paid = false, sure = false, cheered = false, courting = false, offered = false, family = false, byCode = false, lonely = false, hopeful = false, stopping = false, weak = false; egg::Typing typing; const char* typed = ""; uint32_t oldAt = 0; char speech[64] = "", detail[48] = ""; uint8_t who[6] = {0}; visit::Hello guest{}; kit::Past was{};
  dojo::Question q{}; int picked = -1; uint32_t answeredAt = 0; int daily = -1, dailyRight = 0;                    // daily: -1 = practice, else question number
  uint8_t target[6] = {0}; bool seekTag = false, fresh = false; char seekName[34] = ""; int level = -100, best = -100;    // signal finder
  char pass[32] = ""; int want = 0, bits = 0, cursor = 0, solved = 0; uint32_t rightAt = 0; bool wrong = false;                         // passphrase, bit trainer
  int pkt = 0, score = 0, lives = 0, verdict = 0, wage = 0; uint32_t pktAt = 0; const char* lesson = "";              // Firewall
  bool hunting = false; hunt::Page page{{}, 0, "", -1}; hunt::Lock lock{};                                             // Log hunt, Crack the lock

  void say(const char* s, bool good = true) { glad = good; strncpy(speech, s, sizeof speech - 1); speech[sizeof speech - 1] = 0; saidAt = now_; }
  void home() { mode = HOME; row = 0; sure = armed = false; rest(); }
  void rest() { gear->job(guarding && gear->hasWifi() ? Gear::GUARD : Gear::IDLE); }
  void menu(uint8_t m) { home(); which = m; mode = MENU; }
  int menuSize() const { return MENU_N[which]; }
  void open(int i) {
    tune = T_OK;
    switch (i) {
      case 0: mode = SCOUT; gear->job(Gear::SCOUT); break;
      case 1: if (gear->hasWifi()) { mode = GUARD; if (!guarding) { guarding = true; guardAt = now_; } gear->job(Gear::GUARD); } else needWifi(); break;
      case 2: if (gear->hasWifi()) mode = CONSENT; else needWifi(); armed = false; break;
      case 3: menu(DOJO_M); break;
      case 4: menu(TOOLS_M); break;
      case 5: menu(VISIT_M); break;
      default: menu(ME_M); break;
    }
  }
  void choose() {
    Mode m = MENUS[which][row].m; tune = T_OK; row = 0; armed = false;
    switch (m) {
      case DOJO: daily = -1; mode = m; ask(); break;
      case DAILY_END: if (locker.k.dailyDone) { row = 1; tune = T_NO; say("done today, back tomorrow", false); } else { daily = 0; dailyRight = 0; mode = DOJO; ask(); } break;
      case BITS: mode = m; solved = 0; newNumber(); break;
      case WALL: mode = m; score = 0; lives = 3; verdict = 0; hunting = false; nextPacket(); break;
      case LOGS: mode = m; score = 0; lives = 3; hunting = true; nextPage(); break;
      case LOCK: mode = m; lock.make([this](uint32_t n) { return core.rnd(n); }); break;
      case TAGS: tracker.clear(); mode = m; gear->job(Gear::TAGS); break;
      case METER: mode = m; gear->job(Gear::METER); break;
      case NETS: mode = m; gear->job(Gear::SCOUT); break;
      case PASS: mode = m; newPass(); break;
      case WEB: openPage(); break;
      case MET: if (!core.canPair()) { row = 1; tune = T_NO; say(noPair(), false); break; } [[fallthrough]];
      case VISIT: courting = m == MET; oldAt = 0; mode = VISIT; t0 = now_; gear->job(Gear::VISIT); break;
      default: mode = m; break;
    }
  }
  void openPage() { if (!gear->hasWifi()) { home(); needWifi(); return; } mode = WEB; t0 = now_; gear->job(Gear::WEB); }
  const char* noPair() const { return core.p.hasMate ? "a parcel is waiting" : core.p.glitched ? "f1rst f33d m3" : "for adults only"; }
  // What came of a visit.
  const char* metLine() const { return family ? guest.kind ? "Merged! Fork makes the parcel." : "Merged! It will have a tail." : lonely ? "They only came to say hello." : hopeful ? "They hoped for an egg." : cheered ? "New friend!" : "Back so soon!"; }
  void needWifi() { tune = T_NO; say("set up your WiFi first", false); }
  static bool askable(uint8_t a) { return a == air::NEW_TWIN || a == air::FAKE_TWIN || a == air::ARP_SWAP || a == air::NEW_DEVICE || a == air::FOLLOWED; }
  void summary(char* s, int n) const {
    const air::Net& w = watch.alertNet;
    switch (watch.alert) {
      case air::KICK_STORM: snprintf(s, n, "%d kick-offs in 10 s%s", watch.alertCount, watch.alertHome ? ", yours" : ""); break;
      case air::FLOOD: snprintf(s, n, "%d new networks in 5 s", watch.alertCount); break;
      case air::KARMA: snprintf(s, n, "%d names from one box, ch %d", watch.alertCount, w.ch); break;
      case air::PWNA: snprintf(s, n, "%d dBm, channel %d", w.rssi, w.ch); break;
      case air::FAKE_TWIN: case air::NEW_TWIN: snprintf(s, n, "%.16s, %s, ch %d", w.ssid, air::secName(w.sec), w.ch); break;
      default: snprintf(s, n, "%s", detail); break;
    }
  }
  void order(int* o) const {                                // strongest first
    for (int i = 0; i < watch.count; i++) o[i] = i;
    for (int i = 1; i < watch.count; i++) for (int j = i; j && watch.nets[o[j]].rssi > watch.nets[o[j - 1]].rssi; j--) { int t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; }
  }
  void seek(const uint8_t* mac, bool tag, const char* name, int rssi) { memcpy(target, mac, 6); seekTag = tag; strncpy(seekName, name, 33); seekName[33] = 0; level = best = rssi; t0 = now_; mode = FIND; }
  // Four made-up words of five letters: 4 x 18 = 72 bits. 16 consonants and 4 vowels, so every draw is equally likely.
  void newPass() {
    static const char C[] = "bdfghjkmnprstvwz", V[] = "aeiu"; char* p = pass;
    for (int w = 0; w < 4; w++) { uint32_t r = gear->entropy(); if (w) *p++ = '-'; for (int i = 0; i < 5; i++) { if (i & 1) { *p++ = V[r & 3]; r >>= 2; } else { *p++ = C[r & 15]; r >>= 4; } } }
    *p = 0;
  }
  void ask() { dojo::make(q, [this](uint32_t n) { return core.rnd(n); }); picked = -1; }
  void dojoKeys(const Keys& k) {
    if (picked < 0) {
      if (!k.any()) return;
      picked = k.a ? 0 : k.b ? 1 : 2; answeredAt = now_; bool ok = picked == q.right; core.answer(ok); tune = ok ? T_OK : T_NO; dirty = true;
      if (ok) { locker.did(kit::Q_ANSWERS); if (daily >= 0) dailyRight++; } if (core.p.streak >= 10) locker.badge(kit::B_STREAK10);
    } else if (now_ - answeredAt > 400 && k.any()) {
      if (daily >= 0) { if (++daily < 10) ask(); else { locker.k.dailyDone = 1; locker.earn(dailyRight * 2); locker.did(kit::Q_DAILY); if (dailyRight == 10) locker.badge(kit::B_DAILY10); t0 = now_; mode = DAILY_END; tune = T_WIN; dirty = true; } }
      else if (k.c) menu(DOJO_M); else ask();
    }
  }
  // ---- bit trainer: A moves, B flips, C checks ----
  void newNumber() { want = 1 + core.rnd(255); bits = cursor = 0; rightAt = 0; wrong = false; }
  void bitKeys(const Keys& k) {
    if (rightAt) { if (now_ - rightAt > 900) newNumber(); return; }
    if (k.a) { cursor = (cursor + 1) % 8; wrong = false; tune = T_CLICK; }
    if (k.b) { bits ^= 128 >> cursor; wrong = false; tune = T_CLICK; }
    if (k.c) {
      if (!bits || wrong) { menu(DOJO_M); return; }
      if (bits == want) { solved++; rightAt = now_; tune = T_OK; core.trained(2); locker.did(kit::Q_BITS); if (solved % 5 == 0) locker.earn(3); if (solved >= 10) locker.badge(kit::B_BITS); dirty = true; } else { wrong = true; tune = T_NO; }
    }
  }
  // ---- Firewall: decide before the packet reaches the wall ----
  uint32_t patience() const { int t = 5200 - score * 90; return t < 1700 ? 1700 : t; }
  void nextPacket() { int n; do n = core.rnd(dojo::NPACKETS); while (n == pkt); pkt = n; pktAt = now_; verdict = 0; }
  void wall(const Keys& k) {
    if (verdict) { if (now_ - pktAt < (verdict > 0 ? 450u : 2300u)) return; if (lives <= 0) { wallOver(); return; } nextPacket(); return; }
    if (k.c) { if (score) wallOver(); else menu(DOJO_M); return; }
    bool late = now_ - pktAt > patience();
    if (!k.a && !k.b && !late) return;
    bool right = !late && k.b == dojo::PACKETS[pkt].ok; pktAt = now_; lesson = late ? "Too slow: undecided means dropped" : dojo::PACKETS[pkt].why;
    if (right) { score++; verdict = 1; tune = T_OK; } else { lives--; verdict = -1; tune = T_NO; }
  }
  void wallOver() {
    wage = score / 3; locker.earn(wage); core.trained(score > 20 ? 10 : score / 2); if (score > locker.k.wallBest) locker.k.wallBest = score;
    locker.did(kit::Q_WALL, score); if (score >= 20) locker.badge(kit::B_WALL20); if (score >= 50) locker.badge(kit::B_WALL50);
    mode = WALL_END; t0 = now_; tune = T_WIN; dirty = true;
  }

  // ---- Log hunt: A goes down, B points at a line. Three mistakes and it is over ----
  void nextPage() { hunt::make(page, [this](uint32_t n) { return core.rnd(n); }); row = 0; pktAt = now_; verdict = 0; }
  void logKeys(const Keys& k) {
    if (verdict) { if (now_ - pktAt < (verdict > 0 ? 700u : 900u) || (verdict < 0 && !k.any() && now_ - pktAt < 9000)) return; if (lives <= 0) { logsOver(); return; } nextPage(); return; }
    if (k.c) { if (score) logsOver(); else { menu(DOJO_M); row = 4; } return; }
    if (k.a) { row = (row + 1) % hunt::LINES; tune = T_CLICK; }
    bool late = now_ - pktAt > hunt::patience(score); if (!k.b && !late) return;
    pktAt = now_; if (!late && row == page.bad) { score++; verdict = 1; tune = T_OK; locker.did(kit::Q_ANSWERS); } else { lives--; verdict = -1; tune = T_NO; }
  }
  void logsOver() {
    wage = score / 2; locker.earn(wage); core.trained(score > 10 ? 10 : score); if (score > core.p.logBest) core.p.logBest = score > 255 ? 255 : score;
    if (score >= 20) locker.badge(kit::B_LOG20);
    mode = WALL_END; t0 = now_; tune = T_WIN; dirty = true;
  }
  // ---- Crack the lock: A turns the digit, B goes on to the next one, C goes back ----
  void lockKeys(const Keys& k) {
    if (lock.over()) { if (k.any() && now_ - t0 > 900) { menu(DOJO_M); row = 5; } return; }
    if (k.a) { lock.turn(); tune = T_CLICK; }
    if (k.c) { if (lock.at) lock.at--; else { menu(DOJO_M); row = 5; } return; }
    if (!k.b) return;
    tune = T_CLICK; if (!lock.next()) return;
    tune = T_TICK; if (!lock.over()) return;
    t0 = now_; dirty = true; core.trained(lock.open ? 6 : 2); tune = lock.open ? T_WIN : T_NO; wage = lock.open ? 10 - lock.tries : 1; locker.earn(wage); lesson = hunt::LESSON[core.rnd(4)];
    if (lock.open) { if (!core.p.lockBest || lock.tries < core.p.lockBest) core.p.lockBest = lock.tries; if (lock.tries <= 5) locker.badge(kit::B_LOCK5); }
  }

  critter::Mood mood() const {
    const packet::Pet& p = core.p;
    return watch.alert != air::NO_ALERT ? critter::ANGRY : glad && now_ - saidAt < 2500 && saidAt ? critter::HAPPY : p.glitched ? critter::SICK : (p.fuel < 15 || p.mood < 15) ? critter::SAD : now_ - lastKey > 60000 && !busy() ? critter::SLEEP : jumpy() || pick.risk() == 2 ? critter::WORRIED : critter::IDLE;
  }
  // ---- small things it does by itself. Any button stops them, and they end when the screen sleeps. ----
  critter::Mood watchful() const { int t = now_ / 1300 % 6; return t == 1 ? critter::GLANCE_L : t == 4 ? critter::GLANCE_R : critter::IDLE; }
  int act() const { uint32_t s = now_ / 6000; return now_ - lastKey < 3000 || now_ % 6000 > 1800 ? 0 : (s * 2654435761u >> 28) % 5; }   // 2: looks around. 3: hops. Anything else: nothing
  critter::Mood acting() const {
    critter::Mood m = mood(); if (m != critter::IDLE) return m;
    if (onDuty()) return watchful();
    uint32_t q = now_ - lastKey; if (!busy() && ((q > 44000 && q < 46500) || (q > 54000 && q < 56500))) return critter::YAWN;
    return act() == 2 ? (now_ % 6000 < 900 ? critter::GLANCE_L : critter::GLANCE_R) : m;
  }
  // The one word at the top of the home screen. It is read off the same mood that draws the face, so the two always agree.
  struct Status { const char* word; uint16_t colour; };
  Status status(critter::Mood m) const;
  int hop() const { return act() == 3 && mood() == critter::IDLE && now_ % 6000 < 1000 && now_ % 500 < 250 ? 5 : 0; }
  void pair(LGFX_Sprite& g, int x, int y);
  void lantern(LGFX_Sprite& g, int x, int y);
  void glass(LGFX_Sprite& g, int x, int y);
  void scent(LGFX_Sprite& g, int x, int y);
  void pet(LGFX_Sprite& g, int x, int y, int k, critter::Mood m) { petAs(g, x, y, k, m, look()); }
  void petAs(LGFX_Sprite& g, int x, int y, int k, critter::Mood m, const critter::Look& l);
  void grid(LGFX_Sprite& g, int x, int y, int k, const critter::Grid& c, uint16_t body, uint16_t accent);
  void bar(LGFX_Sprite& g, int x, int y, int w, int v, uint16_t c);
  void head(LGFX_Sprite& g, const char* title, uint16_t c);
  void foot(LGFX_Sprite& g, const char* s);
  void drawTools(LGFX_Sprite& g, uint32_t now);
  void drawFun(LGFX_Sprite& g, uint32_t now);
};
