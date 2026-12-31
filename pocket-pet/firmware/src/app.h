// ============================================================================
//  app.h - screens, menus and games. No Arduino code: test/screens.cpp runs
//  this same file on a PC to draw the pictures in the README.
//  Buttons: A = next, B = choose, C = back.  C on the main screen = places.
// ============================================================================
#pragma once
#include <stdio.h>
#include "canvas.h"
#include "egg_code.h"
#include "fish_art.h"
#include "icons.h"
#include "pet_core.h"
#include "version.h"
#include "update.h"
#include "visit.h"
#include "world.h"

struct Keys { bool a = false, b = false, c = false; bool any() const { return a || b || c; } };

class App {
 public:
  enum Mode : uint8_t { SET_CLOCK, SET_DATE, MAIN, FEED, LIGHTS, GAMES, READY, GUESS, HOP, CATCH, ECHO, STOP, HILO, FISHING, PANCAKES, PAIRS, STATS, PLACES, GARDEN, SHOP, WARDROBE, DECOR, ALBUM, FISH_BOOK, BADGE_LIST, TODAY, FOCUS, ALARM, FAMILY, SETTINGS, SCENE, VISIT_MENU, VISIT, MET, NEWS, RINGING, NET, CODE, TYPING, WAVE_OFF, UPDATE, LEFT_HOME };
  enum Tune : uint8_t { T_NONE, T_CLICK, T_OK, T_NO, T_CALL, T_WIN, T_LOSE, T_GROW, T_BYE, T_ALARM, T_DO, T_MI, T_SO };
  // "WiFi time", only in the colour build and only if you set it up in Settings: wifi_time.h does the work and keeps these up to date.
  enum NetState : uint8_t { N_IDLE, N_LOOKING, N_PAGE, N_JOINING, N_ASKING, N_SET, N_FAR, N_REFUSED, N_SILENT, N_UPDATING };
  enum NetWish : uint8_t { W_NONE, W_SETUP, W_TIME, W_FORGET, W_LOOK, W_INSTALL };
  static constexpr int NET_AT = 4 * 60 + 10, NET_GAP = 90;   // the nightly look, after any clock change. The gap: once is enough when the clock goes back an hour
  bool hasNet = false, netSaved = false; NetState net = N_IDLE; NetWish wish = W_NONE; update::Status up; bool upStop = false; char netName[33] = "", pageName[20] = "", pagePass[12] = "";
  bool netBusy() const { return net == N_JOINING || net == N_ASKING || net == N_UPDATING; }
  bool netPage() const { return net == N_LOOKING || net == N_PAGE; }
  static constexpr int SAVE_EVERY = 15; static constexpr uint32_t FIX_TIME_MS = 20000;
  pet::Core core; world::Keeper home;
  Mode mode = MAIN;
  Tune tune = T_NONE;                 // main.cpp plays it and sets it back to T_NONE
  bool dirty = false;                 // main.cpp saves to flash and clears it
  bool wantVisit = false;             // main.cpp switches the radio on while this is true
  bool lowBattery = false, hasSteps = false, hasClock = false, clockSet = false;   // clockSet: main.cpp copies the time into the clock chip
  int batteryPct = -1;

  // ---- moments: little films that play once, on the screen where they belong. Any button skips one. ----
  enum Moment : uint8_t { M_NONE, M_HATCH, M_GROW, M_LEAVE, M_MEET };
  Moment moment = M_NONE;
  bool momentFits() const { return moment == M_LEAVE ? mode == LEFT_HOME : moment == M_MEET ? mode == MET : moment && mode == MAIN && core.alive(); }
  bool showing() const { return momentAt && momentFits(); }
  void begin(bool restored, bool timeKnown, uint32_t seed) {
    home.core = &core; home.walks = hasSteps;
    if (!restored) { home.fresh(seed); core.hatchNew(seed, 12 * 60); home.w.birthM = home.w.birthD = 0; } else { home.sensor(hasSteps); home.oldWins(); }
    lastForm = core.p.form; after = MAIN; moment = M_NONE; momentAt = 0;
    if (timeKnown) home.w.setupLeft = 0;
    if (home.w.setupLeft) askTime(); else { mode = MAIN; fixTime = !timeKnown; }
  }
  // After a power-off the pet carries on from its last save. These are the minutes it lived between that save and the switch.
  void catchUp(int minutes) { for (int i = 0; i < minutes && i < SAVE_EVERY && !home.w.setupLeft; i++) minute(); tune = T_NONE; home.alarmRinging = false; }
  // For a while it stood still with an empty battery: only the clock moves on.
  void stoodStill(uint32_t minutes) { while (minutes--) { core.p.clock = (core.p.clock + 1) % 1440; if (!core.p.clock) home.midnight(); } }
  int unsaved() const { return sinceSave; }                             // minutes lived since the last full save
  void saved() { sinceSave = 0; }
  // A backup's clock stopped when it was made, so the running clock stays.
  void restore(pet::Pet p, world::World w) { const world::World& o = home.w; p.clock = core.p.clock; w.year = o.year; w.month = o.month; w.day = o.day; w.setupLeft = o.setupLeft; core.p = p; home.w = w; home.sensor(hasSteps); home.oldWins(); }
  // Nothing on the board keeps time while it is switched off, so for a moment after power-up B on the home screen sets the clock.
  bool canFixTime() const { return fixTime && !netBusy() && mode == MAIN && sel == 8 && core.alive(); }
  // Games and scenes need smooth frames; everything else redraws twice a second.
  bool fast() const { return (mode >= GUESS && mode <= PAIRS) || mode == SCENE || mode == VISIT || mode == MET || mode == NEWS || mode == RINGING || showing(); }

  void minute() {
    pet::Call before = core.call(); bool wasHome = core.alive();
    core.minute(); home.minute();
    if (sinceNet < NET_GAP) sinceNet++; else if (netSaved && core.p.clock == NET_AT && wish == W_NONE && !netPage()) askNet(true);
    if (++sinceSave >= SAVE_EVERY) { sinceSave = 0; dirty = true; }
    if (core.p.form != lastForm) { grewFrom = lastForm; lastForm = core.p.form; if (lastForm > critter::EGG) play(lastForm == critter::BLIP ? M_HATCH : M_GROW); tune = T_GROW; dirty = true; if (core.p.stage == pet::S_BABY) { home.w.birthM = home.w.month; home.w.birthD = home.w.day; } home.grew(lastForm); }
    if (wasHome && !core.alive()) moveOut();
    pet::Call now = core.call();
    if (now != pet::NONE && (now != before || core.p.tCall % 5 == 0) && core.p.tCall < 30 && !home.focusLeft) tune = T_CALL;
  }
  // The clock chip knows the time: used at power-up, and by the "time" command over USB.
  void setTime(int year, int month, int day, int minutes) {
    world::World& w = home.w; if (year < 2026 || year > 2099 || month < 1 || month > 12 || day < 1 || day > world::monthDays(year, month) || minutes < 0 || minutes >= 1440) return;
    if (w.year != year || w.month != month || w.day != day) home.midnight();
    w.year = year; w.month = month; w.day = day; core.p.clock = minutes; w.setupLeft = 0; fixTime = false; dirty = true;
  }
  void askNet(bool night = false) { wish = W_TIME; sinceNet = 0; nightly = night; }
  // The time from the internet. False: left alone, because the pet is only a little ahead and has already begun the new day.
  bool netTime(int year, int month, int day, int minutes) {
    world::World& w = home.w; pet::Pet& p = core.p; if (year < 2026 || year > 2099 || month < 1 || month > 12 || day < 1 || day > world::monthDays(year, month) || minutes < 0 || minutes >= 1440) return false;
    uint32_t was = home.date(), is = year * 512u + month * 32 + day; bool eve = day < world::monthDays(year, month) ? is + 1 == was : w.day == 1 && (month < 12 ? w.year == year && w.month == month + 1 : w.year == year + 1 && w.month == 1);
    if (eve && minutes >= 1410 && p.clock < 30) return false;
    // At night an alarm still rings if it was in the hour that a clock change skips, or in the few minutes the pet was behind.
    int skipped = minutes - p.clock, till = w.alarmAt - p.clock; if (nightly && is == was && skipped <= 70 && w.alarmOn && till > 0 && till <= skipped) home.alarmRinging = true;
    w.year = year; w.month = month; w.day = day; p.clock = minutes; w.setupLeft = 0; if (is > was) home.newDay();
    if (mode == SET_CLOCK || mode == SET_DATE) { go(after); note("Clock set by WiFi", true); }
    setup = fixTime = false; clockSet = dirty = true; return true;
  }
  void netMissed(uint32_t now) { if (fixTime) fixUntil = now + FIX_TIME_MS; }   // no time from the internet, so B may set the clock after all
  void steps(uint32_t n) { home.walked(n); }

  void met(const visit::Hello& h) {   // common.h: this pet and another one have both heard each other
    if (mode != VISIT || !wantVisit) return;
    guest = h; wantVisit = false; cheered = core.visited(); home.met(cheered); gift = -1; family = byCode = false; lonely = courting && !h.court; hopeful = !courting && h.court;
    if (cheered && h.gift < world::FOOD_COUNT) { gift = h.gift; if (home.w.pantry[gift] < 99) home.w.pantry[gift]++; }
    if (offered && h.court) pairUp(visit::partner(h));
    mode = MET; t0 = now_; tune = T_WIN; dirty = true; play(M_MEET);
  }
  void showFamily() { go(FAMILY); }                                      // for the PC tests
  void showStats() { go(STATS); }
  void showUpdate() { go(UPDATE); }
  void metOld() { if (mode == VISIT) oldAt = now_ ? now_ : 1; }          // that pet's firmware speaks another version
  bool oldNear() const { return oldAt && now_ - oldAt < 4000; }
  static void picture(visit::Hello& h, uint8_t kind, uint8_t form, const critter::Look& k) {
    memset(&h, 0, sizeof h); critter::Grid g; critter::draw(g, form, critter::HAPPY, 0, k); critter::toPortrait(g, h.pic);
    strncpy(h.name, critter::name(form), 11); h.kind = kind; h.form = form; memcpy(&h.g, &k.g, sizeof k.g); h.hat = k.hat; h.gift = 255;
  }
  // What it offers here still counts when the two have met, even if bedtime came in between. Otherwise only the other pet would get its egg.
  void portrait(visit::Hello& h) {                                        // made once, at the start of a visit
    picture(h, 0, core.p.form, home.look()); h.generation = core.p.generation; h.gift = giving; h.court = offered = courting && core.canCourt();
  }
  // Your pet's own egg code. Only a grown-up has one.
  bool hasCode() const { return core.alive() && core.p.stage == pet::S_ADULT; }
  void code(char* out) const { critter::Partner me; me.kind = 0; me.form = core.p.form; me.g = core.p.g; egg::write(me, out); }

  void update(Keys k, uint32_t now) {
    now_ = now;
    if (k.any()) lastKey = now;
    if (moment >= M_LEAVE && !momentFits()) moment = M_NONE;
    if (showing()) { if (k.any() || now - momentAt >= momentMs()) { moment = M_NONE; momentAt = 0; } t0 = now; k = Keys(); }      // the screen behind it waits
    if (fixTime && now > fixUntil && !netBusy()) fixTime = false;
    pet::Pet& p = core.p; world::World& w = home.w;
    bool playing = mode >= GUESS && mode <= PAIRS;
    if (home.alarmRinging && !playing) { home.alarmRinging = false; mode = RINGING; t0 = now; ringAt = 0; }
    if (home.focusDone && !playing) { home.focusDone = false; dirty = true; mode = SCENE; what = SC_FOCUS; t0 = now; tune = T_WIN; }
    if (home.news != 255 && !momentFits() && (mode == MAIN || mode == PLACES)) { newsBadge = home.news; home.news = 255; mode = NEWS; t0 = now; tune = T_WIN; dirty = true; }
    switch (mode) {
      case SET_CLOCK:
        if (k.a) p.clock = (p.clock + 60) % 1440;
        if (k.b) p.clock = p.clock / 60 * 60 + (p.clock % 60 + 1) % 60;
        if (k.c) { if (setup) askDate(); else { go(after); clockSet = true; } dirty = true; }
        break;
      case SET_DATE:
        if (k.a) item = (item + 1) % 3;
        if (k.b) {
          if (item == 0) w.year = w.year >= 2040 ? 2026 : w.year + 1;
          if (item == 1) w.month = w.month % 12 + 1;
          if (item == 2) w.day = w.day % world::monthDays(w.year, w.month) + 1;
          if (w.day > world::monthDays(w.year, w.month)) w.day = world::monthDays(w.year, w.month);
        }
        if (k.c) { if (!w.setupLeft && home.date() > dateWas) home.newDay(); w.setupLeft = 0; setup = fixTime = false; go(after); clockSet = dirty = true; }
        break;
      case MAIN:
        if (!core.alive()) { mode = LEFT_HOME; break; }
        if (k.a) { sel = (sel + 1) % 9; tune = T_CLICK; }               // 8 = nothing selected
        if (k.c) { if (sel != 8) sel = 8; else { go(PLACES); tune = T_CLICK; } }
        if (k.b) { if (canFixTime()) { askTime(); after = MAIN; tune = T_CLICK; break; } choose(); }
        if (sel != 8 && now - lastKey > 12000) sel = 8;
        break;
      case PLACES:
        if (k.a) item = (item + 1) % PLACE_COUNT;
        if (k.c) go(MAIN);
        if (k.b) { Mode m = PLACE[item].m; Mode was = m; if (m == SET_CLOCK) after = PLACES; go(was); }
        break;
      case FEED: {
        int n = pantryRows(); if (k.a) item = (item + 1) % n;
        if (k.c) go(MAIN);
        if (k.b) {
          eating = item < 2 ? -1 - item : rows[item - 2];
          pet::Reply r = item == 0 ? core.meal() : item == 1 ? core.snack() : home.feed(eating);
          loved = r == pet::OK && eating == p.favourite; scene(r == pet::OK ? (item == 1 ? SC_SNACK : SC_MEAL) : r == pet::FULL ? SC_FULL : SC_NO);
        }
        break;
      }
      case LIGHTS:
        if (k.a) item ^= 1;
        if (k.c) go(MAIN);
        if (k.b) { core.light(item == 0); dirty = true; go(MAIN); }
        break;
      case GAMES:
        if (k.a) item = (item + 1) % world::GAME_COUNT;
        if (k.c) go(MAIN);
        if (k.b) ready(item);
        break;
      case READY:                                                        // item = the level
        if (k.a) { item = (item + 1) % home.levels(game); tune = T_CLICK; }
        if (k.c) { uint8_t g = game; go(GAMES); item = g; }
        if (k.b) { if (core.canPlay() == pet::OK) { level = item; startGame(game); } else scene(SC_NO); }
        break;
      case GUESS: guess(k, now); break;
      case HOP: hop(k, now); break;
      case CATCH: fruit(k, now); break;
      case ECHO: echo(k, now); break;
      case STOP: stopBar(k, now); break;
      case HILO: hilo(k, now); break;
      case FISHING: fishing(k, now); break;
      case PANCAKES: pancakes(k, now); break;
      case PAIRS: pairs(k, now); break;
      case STATS:
        if (k.a) item = (item + 1) % 4;
        if (k.b || k.c) go(MAIN);
        break;
      case GARDEN:
        if (picking) {
          if (k.a) seed = (seed + 1) % world::CROP_COUNT;
          if (k.c) picking = false;
          if (k.b) { bool ok = home.plant(item, seed); if (ok) picking = false; note(ok ? "Planted" : "No seeds: see the shop", ok); }
          break;
        }
        if (k.a) item = (item + 1) % world::PLOTS;
        if (k.c) go(PLACES);
        if (k.b) {
          world::Plot& q = w.plot[item];
          if (!q.crop) picking = true;
          else if (home.ripe(q)) { char s[32]; int c = q.crop - 1, n = home.harvest(item); snprintf(s, 32, "%d x %s!", n, world::FOODS[world::CROPS[c]].name); note(s, true); }
          else { bool ok = home.water(item); note(ok ? "Watered" : "Not thirsty yet", ok); }
        }
        break;
      case SHOP: {
        int n = shopRows(); if (k.a) item = (item + 1) % n;
        if (k.c) go(PLACES);
        if (k.b) {
          int r = rows[item]; bool ok = r < 20 ? home.buyFood(r) : r < 40 ? home.buySeed(r - 20) : r < 60 ? home.buyHat(r - 40) : home.buyRoom(r - 60);
          note(ok ? "Sold!" : "Not enough coins", ok); n = shopRows(); if (item >= n) item = n - 1;
        }
        break;
      }
      case WARDROBE: { int n = owned(w.hats, critter::HAT_COUNT); if (k.a) item = (item + 1) % n; if (k.b) { w.hat = rows[item]; dirty = true; tune = T_OK; } if (k.c) go(PLACES); break; }
      case DECOR: { int n = owned(w.rooms, world::ROOMS); if (k.a) item = (item + 1) % n; if (k.b) { w.room = rows[item]; dirty = true; tune = T_OK; } if (k.c) go(PLACES); break; }
      case ALBUM: if (k.a || k.b) item = (item + 1) % critter::ADULTS; if (k.c) go(PLACES); break;
      case FISH_BOOK: if (k.a || k.b) item = (item + 1) % solo::FISH; if (k.c) go(PLACES); break;
      case BADGE_LIST: if (k.a || k.b) item = (item + 1) % ((world::BADGES + 4) / 5); if (k.c) go(PLACES); break;
      case FAMILY: if (k.b && core.canLeave()) { go(WAVE_OFF); tune = T_CLICK; break; } if (k.any()) go(PLACES); break;
      case WAVE_OFF: if (k.b && core.leave()) moveOut(); else if (k.a || k.c) go(FAMILY); break;
      case TODAY: if (k.any()) go(PLACES); break;
      case FOCUS:
        if (k.b) { home.focusLeft = home.focusLeft ? 0 : 25; tune = home.focusLeft ? T_OK : T_NO; }
        if (k.c) go(PLACES);
        break;
      case ALARM:
        if (k.a) w.alarmAt = (w.alarmAt + 60) % 1440;
        if (k.b) w.alarmAt = w.alarmAt / 60 * 60 + (w.alarmAt % 60 + 5) % 60;
        if (k.a || k.b) w.alarmOn = 1;
        if (k.c) { if (item == 0) { item = 1; w.alarmOn ^= 1; } else go(PLACES); dirty = true; }
        if (k.a || k.b) item = 0;
        break;
      case SETTINGS:
        if (k.a) item = (item + 1) % (hasNet ? 7 : 5);
        if (k.c) { go(PLACES); dirty = true; }
        if (k.b) {
          if (item == 5) { go(NET); break; }
          if (item == 6) { go(UPDATE); if (!up.busy() && !up.ready()) up.state = update::IDLE; break; }
          if (item == 0) { go(SET_CLOCK); after = SETTINGS; }
          else if (item == 1) { askDate(); after = SETTINGS; }
          else if (item == 2) p.relaxed ^= 1;
          else if (item == 3) p.sound ^= 1;
          else p.paused ^= 1;
          dirty = true;
        }
        break;
      case SCENE: if (now - t0 > (what == SC_CLEAN ? 1600u : 2400u) || (k.c && now - t0 > 300)) { if (what == SC_HAPPY || what == SC_LOST) ready(game); else go(MAIN); } break;
      case VISIT_MENU:
        if (k.a) item = (item + 1) % 3;
        if (k.c) go(MAIN);
        if (k.b) {
          if (item == 2) { go(CODE); tune = T_CLICK; break; }
          if (item == 1 && !core.canCourt()) { note(noEgg(), false); break; }
          courting = item == 1; family = false; oldAt = 0; giving = core.rnd(world::FOOD_COUNT); go(VISIT); t0 = now; wantVisit = true;
        }
        break;
      case VISIT: if (k.c || now - t0 > 25000) { wantVisit = false; go(MAIN); if (!k.c) tune = T_NO; } break;
      case MET: if (now - t0 > 9000 || (k.any() && now - t0 > 1000)) go(MAIN); break;
      case CODE:
        if (k.a || k.c) { go(VISIT_MENU); item = 2; }
        else if (k.b) { if (core.canCourt()) { typing = egg::Typing(); go(TYPING); tune = T_CLICK; } else note(noEgg(), false); }
        break;
      case TYPING: {
        egg::Typing::Said t = typing.key(k.a, k.b, k.c); if (t == egg::Typing::MOVED) { tune = T_CLICK; noteUntil = 0; } if (t == egg::Typing::LEAVE) go(CODE); if (t != egg::Typing::FULL) break;
        critter::Partner m;                                              // a friend's pet may look just like this one, so its own code is fine too
        if (!egg::read(typing.s, m)) note("No egg has this code", false);
        else if (!core.canCourt()) note(noEgg(), false);
        else { critter::Look l; l.g = m.g; picture(guest, m.kind, m.form, l); gift = -1; cheered = lonely = hopeful = false; byCode = true; pairUp(m); mode = MET; t0 = now; tune = T_WIN; dirty = true; }
        break;
      }
      case NEWS: if (now - t0 > 5000 || (k.any() && now - t0 > 700)) go(MAIN); break;
      case RINGING:
        if (k.any() || now - t0 > 60000) { go(MAIN); break; }
        if (now - ringAt > 1500) { ringAt = now; tune = T_ALARM; }
        break;
      case NET:                                                          // item 1 = "forget it?"
        if (netPage()) { if (k.c) backToSettings(); break; }             // main_colour.cpp closes the page when its screen is left
        if (item) { if (k.b) { wish = W_FORGET; tune = T_OK; } if (k.any()) item = 0; break; }
        if (k.c) backToSettings();
        else if (netBusy() || wish != W_NONE) break;
        else if (k.b) { if (netSaved) askNet(); else wish = W_SETUP; tune = T_CLICK; }
        else if (k.a && netSaved) item = 1;
        break;
      case UPDATE: {                                                     // wifi_time.h does the work. While it is busy C stops it, and the page waits for that
        if (upStop) { if (!up.busy() && wish == W_NONE) { go(SETTINGS); item = 6; } break; }
        if (up.busy() || wish == W_LOOK || wish == W_INSTALL) { if (k.c && up.state != update::STARTING) { upStop = true; tune = T_CLICK; } break; }
        if (k.c) { go(SETTINGS); item = 6; break; }
        if (!k.b || !update::words(up, PET_VERSION, netSaved, false).button) break;
        tune = T_CLICK; if (!netSaved) { go(NET); break; }
        bool get = up.ready(); if (get && batteryPct >= 0 && batteryPct < update::ENOUGH) { up.state = update::LOW_BATTERY; tune = T_NO; break; }
        if (net != N_UPDATING && netBusy()) break;                       // the clock is being set: press again in a moment
        up.state = update::JOINING; wish = get ? W_INSTALL : W_LOOK; break;
      }
      case LEFT_HOME:
        if (k.b) { core.hatchNew(p.rng ^ now, p.clock); lastForm = p.form; dirty = true; go(MAIN); tune = T_GROW; }
        break;
    }
  }

  // tick goes up by one twice a second; it drives the two-step animation.
  void draw(Canvas& c, uint32_t tick) {
    const pet::Pet& p = core.p; world::World& w = home.w;
    char s[40];
    bool night = mode == MAIN && p.dark;
    roll(); if (showing()) { c.clear(); drawMoment(c); return; }
    c.clear(!night);
    switch (mode) {
      case SET_CLOCK:
        c.centre(18, "What time is it?"); snprintf(s, 32, "%02d:%02d", p.clock / 60, p.clock % 60); c.centre(56, s, 4);
        c.centre(112, "A  hour + 1"); c.centre(126, "B  minute + 1"); c.centre(140, "C  done"); break;
      case SET_DATE: {
        c.centre(18, "What day is it?"); static const char* const MON[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        for (int i = 0; i < 3; i++) { if (i == 0) snprintf(s, 16, "%d", w.year); if (i == 1) strcpy(s, MON[w.month - 1]); if (i == 2) snprintf(s, 16, "%d", w.day); c.centre(38 + i * 22, s, 2); if (i == item) c.invert(36, 35 + i * 22, 72, 20); }
        c.centre(116, "A  next line"); c.centre(130, "B  + 1"); c.centre(144, "C  done"); break;
      }
      case MAIN: drawMain(c, tick, night); break;
      case PLACES: { title(c, "Places"); for (int i = 0; i < PLACE_COUNT; i++) row(c, i, PLACE_COUNT, PLACE[i].name, ""); foot(c, "A next  B go  C back"); break; }
      case FEED: {
        title(c, "Feed"); int n = pantryRows(); row(c, 0, n, "Meal", "free"); row(c, 1, n, "Sweet", "free");
        for (int i = 2; i < n; i++) { int f = rows[i - 2]; snprintf(s, 8, "x%d", w.pantry[f]); row(c, i, n, world::FOODS[f].name, s, f); }
        foot(c, "A next  B ok  C back"); break;
      }
      case LIGHTS: title(c, "Lights"); row(c, 0, 2, "On", ""); row(c, 1, 2, "Off", ""); foot(c, "A next  B ok  C back"); break;
      case GAMES: { title(c, "Play"); for (int i = 0; i < world::GAME_COUNT; i++) row(c, i, world::GAME_COUNT, solo::CARD[i].name, &"***"[3 - home.stars(i)]); foot(c, "A next  B ok  C back"); break; }
      case READY: drawReady(c, tick); break;
      case GUESS: drawGuess(c, tick); break;
      case HOP: drawHop(c); break;
      case CATCH: drawCatch(c); break;
      case ECHO: drawEcho(c, tick); break;
      case STOP: drawStop(c, tick); break;
      case HILO: drawHilo(c, tick); break;
      case FISHING: drawFishing(c, tick); break;
      case PANCAKES: drawPancakes(c, tick); break;
      case PAIRS: drawPairs(c, tick); break;
      case STATS: drawStats(c); break;
      case GARDEN: drawGarden(c); break;
      case SHOP: {
        title(c, "Shop"); int n = shopRows(); snprintf(s, 16, "%d", w.coins); purse(c, s);
        for (int i = 0; i < n; i++) { int r = rows[i]; char pr[8], nm[24]; int price = r < 20 ? world::FOODS[r].price : r < 40 ? home.seedPrice(r - 20) : r < 60 ? world::HATS[r - 40].price : world::ROOM[r - 60].price;
          if (r >= 20 && r < 40) snprintf(nm, 24, "%s seed", world::FOODS[world::CROPS[r - 20]].name); else if (r >= 60) snprintf(nm, 24, "%s room", world::ROOM[r - 60].name); else strcpy(nm, r < 20 ? world::FOODS[r].name : world::HATS[r - 40].name);
          snprintf(pr, 8, "%d", price); row(c, i, n, nm, pr, r < 20 ? r : -1); }
        foot(c, "A next  B buy  C back"); break;
      }
      case WARDROBE: { int n = owned(w.hats, critter::HAT_COUNT); critter::Look k = home.look(); k.hat = rows[item % n]; bool can = p.stage >= pet::S_CHILD; c.centre(6, "Wardrobe", 2); creatureAs(c, 32, 34, p.form, critter::IDLE, tick, k); c.centre(122, world::HATS[k.hat].name, 1); c.centre(136, !can ? "Too small for hats" : k.hat == w.hat ? "wearing it" : ""); foot(c, "A next  B wear  C back"); break; }
      case DECOR: { int n = owned(w.rooms, world::ROOMS); room(c, rows[item % n], true, tick); c.rect(0, 0, 144, 22, false); c.centre(4, "Rooms", 2); creature(c, 32, 64, critter::IDLE, tick); c.rect(0, 147, 144, 21, false); snprintf(s, 40, "%s%s", world::ROOM[rows[item % n]].name, rows[item % n] == w.room ? " (now)" : ""); c.centre(149, s); foot(c, "A next  B use  C back"); break; }
      case ALBUM: {
        int f = critter::adult(item); bool seen = w.seen >> item & 1; snprintf(s, 32, "Album %d/%d", home.count(w.seen), critter::ADULTS); c.centre(6, s, 2);
        static const char* const HOW[critter::ADULTS] = {"Kind and prompt care", "Everyday care", "Fed up on treats", "Left waiting a lot", "Loves long walks", "Loves the garden", "Loves its friends", "Plays in the evening", "Fernling and Sootle", "Pipwing and Mossback", "Kittle and Lopper", "Tusker and Grumble"};
        critter::Look k; const critter::Grid& g = critter::cached(f, critter::IDLE, tick & 1, k);
        for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) if (g.p[y][x]) for (int q = 0; q < 4; q++) { int X = 32 + x * 2 + (q & 1), Y = 30 + y * 2 + (q >> 1); uint8_t v = g.p[y][x]; c.px(X, Y, seen ? v == critter::INK || (v == critter::ACCENT && (X + Y) & 1) : (X + Y) & 1); }
        c.centre(116, seen ? critter::name(f) : "? ? ?", 2); c.centre(136, HOW[item]); foot(c, "A next   C back"); break;
      }
      case FISH_BOOK: {
        bool got = w.fish >> item & 1; snprintf(s, 32, "Fish %d/%d", home.count(w.fish), solo::FISH); c.centre(6, s, 2); c.frame(16, 34, 112, 72); for (int i = 0; i < 14; i++) c.rect(18 + i * 8, 40 + ((i + tick) & 1), 5, 1);
        fishAt(c, 32, 46, item, 5, got); c.centre(116, got ? solo::FISH_NAME[item] : "? ? ?", 2); c.centre(138, solo::FISH_HINT[item]); foot(c, "A next   C back"); break;
      }
      case BADGE_LIST: {
        snprintf(s, 32, "Badges %d/%d", home.count(w.badges), world::BADGES); c.centre(4, s); c.rect(0, 15, 144, 1);
        for (int i = 0; i < 5; i++) { int b = item * 5 + i; if (b >= world::BADGES) break; int y = 24 + i * 25; bool got = w.badges >> b & 1; c.frame(6, y - 4, 19, 19); if (got) c.icon(9, y - 2, STAR, 7, 2, true); c.text(32, y + 1, got ? world::BADGE[b] : "not yet"); if (!got) for (int x = 32; x < 74; x += 2) c.px(x, y + 12); }
        foot(c, "A next   C back"); break;
      }
      case TODAY: {
        title(c, "Today"); for (int i = 0; i < 3; i++) { const world::TaskInfo& t = world::TASK[w.task[i]]; int y = 32 + i * 32; c.text(6, y, t.text); c.frame(6, y + 11, 92, 9); c.rect(8, y + 13, 88 * w.got[i] / t.goal, 5); if (w.paid[i]) c.text(104, y + 12, "done"); else { snprintf(s, 8, "+%d", t.pay); c.text(104, y + 12, s); c.icon(128, y + 12, COIN, 6); } }
        c.centre(130, w.dayDone ? "All done! +15 bonus" : "All three: +15 bonus"); snprintf(s, 32, "Days in a row: %d", w.streak); c.centre(143, s); foot(c, "C  back"); break;
      }
      case FOCUS:
        c.centre(6, "Focus", 2); creature(c, 32, 26, home.focusLeft ? critter::SLEEP : critter::IDLE, tick);
        if (home.focusLeft) { snprintf(s, 16, "%d min", home.focusLeft); c.centre(112, s, 2); c.centre(134, "Quiet as a mouse"); } else { c.centre(114, "25 minutes of work."); c.centre(126, "It keeps you company"); c.centre(138, "and pays 8 coins."); }
        foot(c, home.focusLeft ? "B stop   C back" : "B start  C back"); break;
      case ALARM: c.centre(10, "Alarm", 2); snprintf(s, 16, "%02d:%02d", w.alarmAt / 60, w.alarmAt % 60); c.centre(48, s, 4); c.centre(92, w.alarmOn ? "ON" : "off", 2); c.centre(124, "A  hour    B  + 5 min"); foot(c, item ? "C  back" : "C  on / off"); break;
      case FAMILY: {
        title(c, "Family"); bool any = false;
        for (int i = 0; i < 6; i++) if (w.tree[i].days) { any = true; const world::Ancestor& a = w.tree[i]; int x = 4 + (i % 3) * 47, y = 28 + (i / 3) * 58; critter::Look k; k.g = a.g; creatureAs(c, x, y, a.form, critter::IDLE, 0, k, 1); if (a.hasMate) c.icon(x + 1, y + 43, HEART_FULL, 6); snprintf(s, 16, "%d d", a.days); c.text(x + 10, y + 43, s); }
        if (!any) { c.centre(60, "The first of its line."); c.centre(76, "Those who leave home"); c.centre(88, "are remembered here."); }
        if (p.hasMate) { snprintf(s, 40, "Egg with %s", critter::name(p.mateForm)); c.centre(145, s); }
        foot(c, core.canLeave() ? "B wave off   C back" : "C  back"); break;
      }
      case WAVE_OFF: c.centre(8, "Wave it off?", 2); creature(c, 32, 26, critter::HAPPY, tick); snprintf(s, 40, "%s leaves home now", critter::name(p.form)); c.centre(112, s); c.centre(126, "and its egg hatches."); c.centre(140, "This can't be undone"); foot(c, "B goodbye   C stay"); break;
      case CODE:
        c.centre(6, "Egg code", 2); if (hasCode()) { code(s); c.frame(8, 34, 128, 34); c.centre(41, s, 3); c.centre(78, "A friend who types this"); c.centre(90, "gets an egg with"); snprintf(s, 40, "your %s.", critter::name(p.form)); c.centre(102, s); c.centre(126, "Have a friend's code?"); } else { c.centre(50, "Your pet gets a code"); c.centre(64, "when it is grown up."); }
        foot(c, hasCode() ? "B type it   C back" : "C  back"); break;
      case TYPING:
        c.centre(4, "Friend's code"); for (int i = 0; i < egg::LETTERS; i++) { int x = 12 + i * 21; c.rect(x, 38, 15, 2); if (typing.s[i] && i < typing.n) { char t[2] = {typing.s[i], 0}; c.text(x + 2, 20, t, 2); } }
        for (int r = 0; r < egg::ROWS; r++) for (int i = 0; i < egg::COLS; i++) { char t[2] = {egg::ABC[r * egg::COLS + i], 0}; int x = 8 + i * 16, y = 50 + r * 24; c.text(x + 3, y + 3, t, 2); if (typing.n < egg::LETTERS && r == typing.row && (!typing.inRow || i == typing.col)) c.invert(x, y, 16, 20); }
        foot(c, typing.inRow ? "A next  B ok  C row" : "A row  B ok  C delete"); break;
      case SETTINGS: {
        title(c, "Settings");
        const char* v[5] = {"Set clock", "Set date", p.relaxed ? "Pace: relaxed" : "Pace: classic", p.sound ? "Sound: on" : "Sound: off", p.paused ? "Babysitter: ON" : "Babysitter: off"};
        for (int i = 0; i < 5; i++) row(c, i, 5, v[i], "");
        if (item == 4) { c.centre(132, "Babysitter freezes"); c.centre(142, "time for a holiday"); } else { c.centre(132, "Version"); c.centre(142, PET_VERSION); } foot(c, "A next  B ok  C back"); break;
      }
      case SCENE: drawScene(c); break;
      case VISIT_MENU: title(c, "Visit"); row(c, 0, 3, "Say hello", ""); row(c, 1, 3, "Egg for two", ""); row(c, 2, 3, "Egg code", ""); creature(c, 32, 78, critter::IDLE, tick); foot(c, "A next  B ok  C back"); break;
      case VISIT:
        c.centre(10, courting ? "Courting" : "Visiting", 2); creature(c, 32, 44, critter::IDLE, tick);
        for (int i = 0; i < 3; i++) if ((int)(now_ / 300 % 4) > i) { c.frame(118 + i * 8, 66 - i * 6, 2, 12 + i * 12); c.frame(24 - i * 8, 66 - i * 6, 2, 12 + i * 12); }
        c.centre(134, oldNear() ? "That pet needs an" : "Looking for a friend"); c.centre(148, oldNear() ? "update to say hello" : courting ? "Pick this on both" : "Press Visit on both"); break;
      case MET: {
        c.centre(6, family ? "In love!" : "Hello!", 2); creature(c, -6, 40, critter::HAPPY, tick);
        int up = (tick & 1) ? 4 : 0;
        for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) if (critter::portraitBit(guest.pic, 39 - x, y)) c.rect(70 + x * 2, 40 + up + y * 2, 2, 2);
        if (family) c.icon(65, 34 - up, HEART_FULL, 6, 2);
        c.rect(0, 126, 144, 1); snprintf(s, 40, byCode ? "An egg with %s" : "%s came round", guest.name); c.centre(131, s);
        if (gift >= 0) { snprintf(s, 40, "Gift: %s", world::FOODS[gift].name); c.centre(143, s); }
        c.centre(155, metLine()); break;
      }
      case NEWS: c.centre(16, "New badge!", 2); c.frame(47, 46, 50, 50); c.frame(49, 48, 46, 46); c.icon(54, 54, STAR, 7, 5); c.centre(110, world::BADGE[newsBadge % world::BADGES]); c.centre(130, "+5 coins"); break;
      case RINGING: snprintf(s, 16, "%02d:%02d", p.clock / 60, p.clock % 60); c.centre(16, s, 4); creature(c, 32, 56 - (tick & 1) * 4, critter::HAPPY, tick); c.centre(150, "Any button to stop"); break;
      case LEFT_HOME: {
        bool good = p.gone == pet::EXPLORER;
        c.frame(10, 14, 124, 100); c.frame(12, 16, 120, 96);
        c.centre(24, good ? "Off to see" : "I went to find"); c.centre(36, good ? "the world!" : "someone with time"); c.centre(48, good ? "Thank you" : "for me. No hard"); c.centre(60, good ? "for everything." : "feelings.");
        snprintf(s, 32, "- %s", critter::name(p.form)); c.centre(78, s); snprintf(s, 32, "%d days old", core.days()); c.centre(94, s);
        c.centre(128, p.hasMate ? "Their egg is hatching" : "It left an egg."); c.centre(144, "B  look after it"); break;
      }
    }
    if (noteUntil && (int32_t)(noteUntil - now_) > 0) { int n = Canvas::width(noteText); c.rect(72 - n / 2 - 6, 70, n + 12, 20, false); c.frame(72 - n / 2 - 5, 71, n + 10, 18); c.centre(76, noteText); }
    if (lowBattery && (tick & 1)) { c.rect(54, 0, 36, 10, false); c.frame(58, 1, 24, 8); c.rect(82, 3, 2, 4); c.rect(60, 3, 4, 4); }
  }

 protected:                          // the colour build (colour_app.h) draws the same screens its own way
  enum What : uint8_t { SC_MEAL, SC_SNACK, SC_NO, SC_FULL, SC_CURE, SC_CLEAN, SC_HAPPY, SC_TAUGHT, SC_LOST, SC_FOCUS };
  struct Place { const char* name; Mode m; };
  static constexpr int PLACE_COUNT = 12;
  static constexpr Place PLACE[PLACE_COUNT] = {{"Today's tasks", TODAY}, {"Garden", GARDEN}, {"Shop", SHOP}, {"Wardrobe", WARDROBE}, {"Rooms", DECOR}, {"Album", ALBUM}, {"Fish book", FISH_BOOK}, {"Badges", BADGE_LIST}, {"Family tree", FAMILY}, {"Focus timer", FOCUS}, {"Alarm clock", ALARM}, {"Settings", SETTINGS}};
  Mode after = MAIN; What what = SC_NO; bool setup = false, fixTime = false, nightly = false, picking = false, courting = false, family = false, loved = false, offered = false, byCode = false, lonely = false, hopeful = false; egg::Typing typing; uint32_t oldAt = 0, momentAt = 0; uint8_t grewFrom = 0;
  uint8_t sel = 8, item = 0, round = 0, wins = 0, step = 0, dirSaid = 0, dirPet = 0, lastForm = 0, seed = 0, newsBadge = 0, giving = 255;
  int8_t gift = -1, eating = -1; uint8_t rows[32]; int won = 0;
  uint32_t t0 = 0, now_ = 0, lastKey = 0, ringAt = 0, noteUntil = 0; uint32_t dateWas = 0; int sinceSave = 0, sinceNet = 0; uint32_t fixUntil = FIX_TIME_MS; char noteText[28] = "";
  visit::Hello guest{}; bool cheered = false;
  float hy = 0, hv = 0, ox = 0, speed = 0; uint32_t gameT = 0; int score = 0;                           // hop
  float fx[2] = {0}, fy[2] = {0}; uint8_t lane = 1, kind[2] = {0}, missed = 0;                            // catch
  uint8_t song[12] = {0}, songLen = 0, songAt = 0; uint32_t noteAt = 0;                                   // echo
  float barX = 0; uint8_t card = 0, nextCard = 0;                                                         // stop, higher or lower
  union { solo::Fishing fishing; solo::Pancakes pancakes; solo::Pairs pairs; } solo_{}; bool newFish = false, newStar = false;

  void askTime() { go(SET_CLOCK); setup = true; }                         // the clock, then the date
  void askDate() { go(SET_DATE); dateWas = home.date(); if (!home.w.setupLeft) item = 2; }   // later on it is mostly the day that is wrong
  void go(Mode m) { mode = m; item = 0; picking = upStop = false; noteUntil = 0; if (m == MAIN) sel = 8; }
  static constexpr uint32_t ACT_EVERY = 64, ACT_AT = 10;                 // in half seconds
  // Every half a minute a grown-up does its own little act. frac: how far into this half second, 0 to 1. Returns the step, 0 = none.
  int act(uint32_t tick, float frac = 0, float length = 5) const {
    uint32_t at = tick % ACT_EVERY; if (at < ACT_AT || core.p.stage != pet::S_ADULT || core.p.paused || mood() != critter::IDLE) return 0;
    float t = (at - ACT_AT + frac) / length; return t >= 1 ? 0 : 1 + (int)(t * critter::MOVES);
  }
  void play(Moment m) { moment = m; momentAt = 0; }
  void roll() { if (momentFits() && !momentAt) momentAt = now_ ? now_ : 1; }      // from draw(): it starts when there is a screen to see it on
  uint32_t momentMs() const { static const uint16_t MS[] = {0, 4200, 3400, 4600, 3600}; return MS[moment]; }
  float momentT() const { float t = (now_ - momentAt) / (float)momentMs(); return t > 1 ? 1 : t; }
  void moveOut() { if (core.p.gone == pet::EXPLORER) play(M_LEAVE); tune = T_BYE; dirty = true; home.left(core.p.gone == pet::EXPLORER); go(LEFT_HOME); wantVisit = false; home.focusLeft = 0; }
  void pairUp(const critter::Partner& m) { core.court(m); family = true; home.badge(world::B_EGG2); }
  const char* noEgg() const { return core.p.stage != pet::S_ADULT ? "Only for grown-ups" : core.p.hasMate ? "It has an egg already" : core.elder() ? "Too old for an egg" : "Not now"; }
  // What came of a visit, for the last line.
  const char* metLine() const { return family ? guest.kind ? "The egg has antennas!" : "The egg is in the nest" : lonely ? "They only said hello" : hopeful ? "They hoped for an egg" : cheered ? "What a treat!" : "They just played"; }
  void backToSettings() { go(SETTINGS); item = 5; }
  void note(const char* s, bool ok) { strncpy(noteText, s, 23); noteText[23] = 0; noteUntil = now_ + 1500; if (!noteUntil) noteUntil = 1; tune = ok ? T_OK : T_NO; dirty = dirty || ok; }
  void scene(What w) {
    mode = SCENE; what = w; t0 = now_; dirty = true; noteUntil = 0;
    tune = w == SC_NO || w == SC_FULL ? T_NO : w == SC_LOST ? T_LOSE : w == SC_HAPPY ? T_WIN : T_OK;
  }
  int pantryRows() { int n = 0; for (int i = 0; i < world::FOOD_COUNT; i++) if (home.w.pantry[i]) rows[n++] = i; return n + 2; }
  int shopRows() {
    int n = 0; for (int i = 0; i < world::FOOD_COUNT; i++) rows[n++] = i;
    for (int i = 0; i < world::CROP_COUNT; i++) rows[n++] = 20 + i;
    for (int i = 1; i < critter::HAT_COUNT; i++) if (!(home.w.hats >> i & 1)) rows[n++] = 40 + i;
    for (int i = 1; i < world::ROOMS; i++) if (!(home.w.rooms >> i & 1)) rows[n++] = 60 + i;
    return n;
  }
  int owned(uint16_t bits, int max) { int n = 0; for (int i = 0; i < max; i++) if (bits >> i & 1) rows[n++] = i; if (!n) rows[n++] = 0; return n; }
  void choose() {
    switch (sel) {
      case 0: if (core.canAct()) go(FEED); else scene(SC_NO); break;
      case 1: go(LIGHTS); break;
      case 2: if (core.canPlay() == pet::OK) go(GAMES); else scene(SC_NO); break;
      case 3: scene(core.medicine() == pet::OK ? SC_CURE : SC_NO); break;
      case 4: { bool ok = core.clean() == pet::OK; if (ok) home.did(world::T_CLEAN); scene(ok ? SC_CLEAN : SC_NO); break; }
      case 5: go(STATS); break;
      case 6: scene(core.teach() == pet::OK ? SC_TAUGHT : SC_NO); break;
      case 7: if (core.canAct()) go(VISIT_MENU); else scene(SC_NO); break;
      default: sel = 0; tune = T_CLICK; break;
    }
  }

  // ---- games ----
  void startGame(int g) {
    game = g; round = wins = step = missed = 0; score = 0; t0 = gameT = now_; go((Mode)(GUESS + g));
    if (g == 0) look();
    if (g == 1) { hy = hv = 0; ox = 150; speed = 62 + level * 18; }
    if (g == 2) { lane = 1; for (int i = 0; i < 2; i++) { fy[i] = -10 - i * 62; newFruit(i); } speed = 46 + level * 12; }
    if (g == 3) { songLen = 3 + level; compose(); }
    if (g == 4) { speed = 90 + level * 25; barX = 0; }
    if (g == 5) { card = 1 + core.rnd(9); nextCard = draw1(); }
    if (g == solo::FISHING) { solo_.fishing.start(level, now_); newFish = false; }
    if (g == solo::PANCAKES) solo_.pancakes.start(level, now_);
    if (g == solo::PAIRS) solo_.pairs.start(level, [this](uint32_t n) { return core.rnd(n); });
  }
  uint8_t game = 0, level = 0;
  void finish(bool ok) { int had = home.stars(game); won = home.played(game, ok, level); newStar = home.stars(game) > had; scene(ok ? SC_HAPPY : SC_LOST); }
  // The card before each game: how it goes, and which level. It starts on the hardest one that is open.
  void ready(int g) { game = g; go(READY); item = home.levels(g) - 1; }
  void beep(solo::Beep b) { if (b) tune = b == solo::TICK ? T_CLICK : b == solo::GOOD ? T_OK : T_NO; }
  float dt(uint32_t now) { float d = (now - gameT) / 1000.0f; gameT = now; return d > 0.1f ? 0.1f : d; }
  // 1: guess which way it will look, best of five. Its eyes give it away: only the last glance counts, and at a higher level they are quicker and more.
  void look() { for (int i = 0; i <= level; i++) song[i] = core.rnd(2); dirPet = song[level]; }
  uint32_t glance() const { static const uint16_t MS[solo::LEVELS] = {650, 380, 230}; return MS[level]; }
  int glancing() const { if (step || now_ - t0 < 600) return -1; uint32_t t = now_ - t0 - 600, one = glance() + 260; int i = t / one; return i <= level && t % one < glance() ? song[i] : -1; }      // 0 left, 1 right, -1 neither
  void guess(const Keys& k, uint32_t now) {
    if (step == 0) {                                                    // waiting for you
      if (k.c && round == 0) { go(MAIN); return; }
      if (k.a || k.b) { dirSaid = k.b; step = 1; t0 = now; }
    } else if (now - t0 > 1500) {
      if (dirSaid == dirPet) wins++;
      step = 0; t0 = now; look();
      if (++round == 5) finish(wins >= 3);
    } else if (step == 1 && now - t0 > 700) { step = 2; tune = dirSaid == dirPet ? T_OK : T_NO; }
  }
  // 2: hop over things
  void hop(const Keys& k, uint32_t now) {
    float d = dt(now);
    if (k.c) { go(MAIN); return; }
    if ((k.a || k.b) && hy == 0) { hv = 175; tune = T_CLICK; }
    hv -= 480 * d; hy += hv * d; if (hy <= 0) { hy = 0; hv = 0; }
    ox -= speed * d;
    if (ox < -10) { ox = 150 + core.rnd(50); speed += 7; score++; if (score > home.w.hopBest) home.w.hopBest = score; if (score == 10) { finish(true); return; } }
    if (ox > 24 && ox < 42 && hy < 11) finish(score >= solo::HOP_WIN[level]);
  }
  // 3: catch the fruit, dodge the stones
  void newFruit(int i) { fx[i] = core.rnd(3); kind[i] = core.rnd(4) == 0; }
  void fruit(const Keys& k, uint32_t now) {
    float d = dt(now); if (k.c) { go(MAIN); return; }
    if (k.a && lane > 0) lane--;
    if (k.b && lane < 2) lane++;
    for (int i = 0; i < 2; i++) {
      fy[i] += speed * d; if (fy[i] < 92) continue;
      bool here = (int)fx[i] == lane;
      if (kind[i]) { if (here) { missed++; tune = T_NO; } } else if (here) { score++; tune = T_CLICK; speed += 3; } else missed++;
      fy[i] -= 124; newFruit(i);
      if (score == 12) { finish(true); return; }
      if (missed >= 3) { finish(score >= solo::CATCH_WIN[level]); return; }
    }
  }
  // 4: repeat the tune
  void compose() { for (int i = 0; i < 12; i++) song[i] = core.rnd(3); songAt = 0; step = 0; noteAt = now_ + 600; }
  void echo(const Keys& k, uint32_t now) {
    if (step == 0) {                                                    // the pet sings
      if (k.c) { go(MAIN); return; }
      if ((int32_t)(now - noteAt) < 0) return;
      if (songAt == songLen) { step = 1; songAt = 0; return; }
      tune = (Tune)(T_DO + song[songAt]); lane = song[songAt++]; noteAt = now + 520 - level * 90; t0 = now;
    } else if (k.any()) {
      uint8_t n = k.a ? 0 : k.b ? 1 : 2; lane = n; t0 = now; tune = (Tune)(T_DO + n);
      if (n != song[songAt]) { finish(songLen >= solo::ECHO_WIN[level]); return; }
      if (++songAt == songLen) { if (++songLen == 8 + level) { finish(true); return; } songAt = 0; step = 0; noteAt = now + 900; }
    }
  }
  // 5: stop the star in the middle, best of five
  void stopBar(const Keys& k, uint32_t now) {
    float d = dt(now); if (k.c && !round) { go(MAIN); return; }
    if (step) { if (now - t0 > 900) { step = 0; if (++round == 5) { finish(wins >= 3); return; } speed = 90 + level * 25 + round * 26; barX = 0; } return; }
    barX += speed * d; if (barX > 240) barX -= 240;                       // 0..120 right, 120..240 back again
    if (k.a || k.b) { step = 1; t0 = now; bool hit = onStar(); wins += hit; tune = hit ? T_OK : T_NO; }
  }
  int zone() const { return 13 - level * 2; }                             // half as wide as the green part
  bool onStar() const { return star() > 60 - zone() && star() < 60 + zone(); }
  float star() const { return barX < 120 ? barX : 240 - barX; }
  // 6: is the next card higher or lower? four in a row
  uint8_t draw1() { uint8_t n; do n = 1 + core.rnd(9); while (n == card); return n; }
  void hilo(const Keys& k, uint32_t now) {
    if (step) { if (now - t0 > 1000) { step = 0; card = nextCard; if (!dirPet) { finish(false); return; } if (++round == solo::HILO_WIN[level]) { finish(true); return; } nextCard = draw1(); } return; }
    if (k.c && !round) { go(MAIN); return; }
    if (k.a || k.b) { step = 1; t0 = now; dirPet = k.b == (nextCard > card); tune = dirPet ? T_OK : T_NO; }
  }

  // 7, 8 and 9: their rules are in solo_games.h
  void fishing(const Keys& k, uint32_t now) {
    solo::Fishing& f = solo_.fishing; if (k.c && f.step == solo::Fishing::CAST) { if (f.round) finish(f.won()); else ready(game); return; }
    bool was = f.step == solo::Fishing::BITE; beep(f.play(k.a || k.b, now, core.p.clock / 60, [this](uint32_t n) { return core.rnd(n); }));
    if (was && f.step == solo::Fishing::SHOW && f.end == solo::Fishing::CAUGHT) { newFish = home.caught(f.fish); if (newFish) { tune = T_WIN; dirty = true; } }
    if (f.over()) finish(f.won());
  }
  void pancakes(const Keys& k, uint32_t now) {
    solo::Pancakes& p = solo_.pancakes; float d = dt(now); if (k.c && !p.score) { ready(game); return; }
    beep(p.play(k.a || k.b, d, now)); if (p.score > home.w.pancakeBest) home.w.pancakeBest = p.score;
    if (p.over(now) || k.c) finish(p.won());
  }
  void pairs(const Keys& k, uint32_t now) {
    solo::Pairs& p = solo_.pairs; beep(p.play(k.a, k.b, k.c, now)); if (p.leave) ready(game); else if (p.over()) finish(p.won());
  }

  // ---- drawing ----
  void title(Canvas& c, const char* s) { c.rect(0, 0, 144, 20); c.text(6, 3, s, 2, false); }
  void purse(Canvas& c, const char* s) { int n = Canvas::width(s); c.text(138 - n, 7, s, 1, false); c.icon(128 - n, 7, COIN, 6, 1, false); }
  void foot(Canvas& c, const char* s) { c.centre(159, s); }
  // One line of a scrolling list, seven on screen.
  void row(Canvas& c, int i, int n, const char* s, const char* right, int art = -1) {
    int top = item < 4 || n <= 7 ? 0 : item - 3; if (n > 7 && top > n - 7) top = n - 7;
    if (i < top || i >= top + 7) return;
    int y = 25 + (i - top) * 18; if (art >= 0) c.icon(6, y + 2, FOOD_ART[art], 10); c.text(art >= 0 ? 21 : 8, y + 3, s); c.text(130 - Canvas::width(right), y + 3, right);
    if (i == item) c.invert(2, y - 1, 132, 16);
    if (n > 7) { c.rect(139, 25, 1, 124); c.rect(138, 25 + 108 * top / (n - 7), 3, 16); }
  }
  critter::Mood mood() const {
    const pet::Pet& p = core.p;
    return p.asleep ? critter::SLEEP : p.sick ? critter::SICK : p.fuss ? critter::ANGRY : (!p.hunger || !p.happy) ? critter::SAD : critter::IDLE;
  }
  void creatureAs(Canvas& c, int x, int y, uint8_t form, critter::Mood m, int frame, const critter::Look& l, int k = 2, bool ink = true) {
    const critter::Grid& g = critter::cached(form, m, frame, l);
    for (int j = 0; j < 40; j++) for (int i = 0; i < 40; i++) {
      uint8_t v = g.p[j][i]; if (!v) continue;
      for (int b = 0; b < k; b++) for (int a = 0; a < k; a++) {
        bool black = v == critter::INK || (v == critter::ACCENT && ((x + i * k + a + y + j * k + b) & 1));
        c.px(x + i * k + a, y + j * k + b, black == ink);
      }
    }
  }
  void creature(Canvas& c, int x, int y, critter::Mood m, int frame, int k = 2, bool ink = true) { creatureAs(c, x, y, core.p.form, m, frame, home.look(), k, ink); }

  // Backgrounds stay light, so the pet stands out. Floor at y 146.
  void room(Canvas& c, uint8_t r, bool ink, uint32_t tick) {
    using namespace world; auto grey = [&](int x, int y, int w, int h, int k) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if ((i + j * 2) % k == 0) c.px(i, j, ink); };
    auto dot = [&](int x, int y) { if (y > 22 && y < 146) c.px(x, y, ink); };
    if (r == WINDOW) { c.frame(94, 40, 38, 40, ink); c.rect(112, 40, 2, 40, ink); c.rect(94, 59, 38, 2, ink); c.rect(90, 80, 46, 2, ink); grey(0, 136, 144, 10, 5); c.frame(12, 100, 14, 12, ink); c.rect(18, 88, 1, 12, ink); c.rect(14, 86, 4, 4, ink); c.rect(20, 82, 5, 4, ink); }
    if (r == BOOKS) { for (int s = 0; s < 2; s++) { int y = 58 + s * 26; c.rect(4, y, 136, 2, ink); for (int i = 0; i < 22; i++) { int h = 10 + (i * 7 + s * 5) % 9; if ((i * 5 + s) % 7) c.frame(6 + i * 6, y - h, 5, h, ink); } } grey(0, 136, 144, 10, 5); }
    if (r == BEACH) { for (int i = 0; i < 18; i++) { c.rect(i * 8, 100 + ((i + tick) & 1) * 2, 5, 1, ink); c.rect(i * 8 + 3, 108 + ((i + tick) & 1) * 2, 4, 1, ink); } grey(0, 122, 144, 24, 6); for (int a = 0; a < 8; a++) { static const int8_t D[8][2] = {{0, -12}, {9, -9}, {12, 0}, {9, 9}, {0, 12}, {-9, 9}, {-12, 0}, {-9, -9}}; c.rect(118 + D[a][0], 48 + D[a][1], 2, 2, ink); } c.frame(113, 43, 12, 12, ink); }
    if (r == FOREST) { for (int i = 0; i < 5; i++) { int x = 6 + i * 30, h = 50 + (i * 17) % 24; for (int j = 0; j < h; j += 1) { int w = (j % 18) / 2 + j / 9; dot(x + 8 - w, 140 - h + j); dot(x + 8 + w, 140 - h + j); } } grey(0, 134, 144, 12, 4); }
    if (r == SPACE) { for (int i = 0; i < 40; i++) dot((i * 53) % 144, 24 + (i * 37 + (i % 5 == 0 ? tick % 2 : 0)) % 110); c.frame(104, 44, 20, 20, ink); c.rect(96, 54, 36, 1, ink); c.rect(105, 45, 18, 5, !ink); grey(0, 138, 144, 8, 3); }
    Season s = home.season(); Special sp = home.special();
    if (r != SPACE) {
      if (s == WINTER) for (int i = 0; i < 14; i++) dot((i * 41 + tick) % 144, 24 + (i * 29 + tick * 5) % 120);
      if (s == AUTUMN) for (int i = 0; i < 6; i++) { int x = (i * 47 + tick * 3) % 144, y = 24 + (i * 43 + tick * 6) % 120; dot(x, y); dot(x + 1, y); dot(x + 1, y + 1); dot(x + 2, y + 1); }
      if (s == SPRING) for (int i = 0; i < 6; i++) { int x = 8 + i * 25, y = 140; dot(x, y); dot(x - 1, y - 1); dot(x + 1, y - 1); dot(x, y - 2); dot(x, y + 2); dot(x, y + 3); }
    }
    if (sp != ORDINARY) for (int i = 0; i < 9; i++) { int x = i * 16 + 8; c.rect(x - 8, 38 - (i & 1), 16, 1, ink); if (sp == HOLIDAYS) c.rect(x - 1, 39, 3, ((tick + i) & 1) ? 4 : 3, ink); else if (sp == VALENTINE) c.icon(x - 3, 40, HEART_FULL, 6, 1, ink); else for (int k = 0; k < 6; k++) c.rect(x - 5 + k, 39 + k, 11 - 2 * k, 1, ink == ((i & 1) || k == 0)); }
  }
  static void line(Canvas& c, int x0, int y0, int x1, int y1, int k = 2) { int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0); for (int i = 0; i <= n; i++) c.rect(x0 + (x1 - x0) * i / (n ? n : 1), y0 + (y1 - y0) * i / (n ? n : 1), k, k); }
  void shadowOf(Canvas& c, int x, int y, uint8_t form) { const critter::Grid& g = critter::cached(form, critter::IDLE, 0, home.look()); for (int j = 0; j < 40; j++) for (int i = 0; i < 40; i++) if (g.p[j][i]) c.rect(x + i * 2, y + j * 2, 2, 2); }
  // The black and white films: the same stories as in colour, with fewer pictures.
  void drawMoment(Canvas& c) {
    const pet::Pet& p = core.p; float t = momentT(); int f = (now_ - momentAt) / 250; char s[24];
    if (moment != M_GROW) c.rect(0, 131, 144, 1);
    if (moment == M_HATCH) {
      int crack = t < .35f ? 0 : t < .5f ? 1 : t < .65f ? 2 : 3; static const int8_t Z[7][2] = {{-15, -26}, {-9, -31}, {-4, -24}, {1, -31}, {6, -24}, {10, -30}, {15, -26}};
      if (crack < 3) { creatureAs(c, 32, 56, critter::EGG, critter::IDLE, (f / 4 & 1) || crack ? (f & 1 ? 1 : 3) : 0, critter::Look()); for (int i = 0; i < crack * 3; i++) line(c, 72 + Z[i][0], 132 + Z[i][1] - 6, 72 + Z[i + 1][0], 132 + Z[i + 1][1] - 6); }
      else { int up = f & 1 ? 6 : 0; creature(c, 32, 52 - up, critter::HAPPY, f); for (int i = -3; i <= 3; i++) line(c, 72 + i * 14, 84 - (3 - abs(i)) * 6, 72 + i * 19, 70 - (3 - abs(i)) * 8); c.centre(8, "Hello!", 2); }
      c.centre(146, crack < 3 ? "Something moves..." : "It has hatched!");
    } else if (moment == M_GROW) {
      if (t < .25f) creatureAs(c, 32, 44, grewFrom, critter::IDLE, f & 1, home.look()); else if (t < .62f) shadowOf(c, 32, 44, f & 1 ? p.form : grewFrom);
      else { creature(c, 32, 44 - (f & 1) * 4, critter::HAPPY, f); for (int i = 0; i < 14; i++) c.rect((i * 59 + 11) % 140, 28 + (i * 37 + f * 9) % 108, 3, 3); snprintf(s, 24, "%s!", critter::name(p.form)); c.centre(8, s, 2); }
      c.centre(146, t < .62f ? "It is growing..." : p.stage == pet::S_ADULT ? "It is all grown up!" : "It has grown a bit");
    } else if (moment == M_LEAVE) {
      bool far = t > .62f; int k = far ? 1 : 2, x = t < .3f ? 20 : 20 + (int)((t - .3f) * 180), hop = t > .3f && (f & 1) ? 3 : 0; critter::Look l = home.look();
      if (p.hasMate) { creatureAs(c, -4, 90, critter::EGG, critter::IDLE, t > .8f ? (f & 1 ? 1 : 3) : 0, critter::Look(), 1); for (int i = 0; i < 3; i++) c.rect(1 + i, 125 + i * 2, 30 - i * 2, 1); }
      creatureAs(c, x, 131 - 40 * k + (far ? -4 : 2) - hop, p.form, t < .3f || far ? critter::HAPPY : critter::IDLE, f, l, k); c.centre(12, "Goodbye!", 2); c.centre(146, "Off to see the world");
    } else {
      int x = t < .45f ? -80 + (int)(74 * t / .45f) : -6, up = t > .6f ? (f & 1) * 5 : 0; creature(c, x, 50 - up, t > .6f ? critter::HAPPY : critter::IDLE, f);
      for (int j = 0; j < 40; j++) for (int i = 0; i < 40; i++) if (critter::portraitBit(guest.pic, 39 - i, j)) c.rect(64 - x + i * 2, 45 + up + j * 2, 2, 2);
      if (t > .55f) for (int i = 0; i < (family ? 3 : 1); i++) c.icon(65 + (i == 1 ? -22 : i == 2 ? 22 : 0), 34 - (f + i) % 4 * 5, HEART_FULL, 6, 2);
      c.centre(146, t < .55f ? "Who is that?" : guest.name);
    }
  }
  void drawMain(Canvas& c, uint32_t tick, bool night) {
    const pet::Pet& p = core.p; bool ink = !night;
    static const char* const* const I[8] = {IC_FOOD, IC_LIGHT, IC_PLAY, IC_CURE, IC_CLEAN, IC_STATS, IC_TEACH, IC_VISIT};
    static const char* const N[8] = {"Feed", "Lights", "Play", "Medicine", "Clean up", "How is it?", "Teach", "Visit"};
    room(c, home.w.room, ink, p.asleep ? 0 : tick);
    c.rect(0, 0, 144, 21, !ink); c.rect(0, 147, 144, 21, !ink);
    for (int i = 0; i < 8; i++) {
      int x = 10 + (i % 4) * 36, y = i < 4 ? 3 : 151;
      c.icon(x, y, I[i], 14, 1, ink);
      if (i == sel) c.invert(x - 4, y - 2, 24, 18);
    }
    c.rect(0, 21, 144, 1, ink); c.rect(0, 146, 144, 1, ink); c.rect(0, 22, 144, 15, !ink);
    // wander about while awake
    static const int8_t WALK[16] = {0, 4, 8, 14, 20, 24, 24, 18, 10, 2, -6, -14, -20, -22, -16, -8};
    int dx = p.asleep || p.stage == pet::S_EGG || p.sick ? 0 : WALK[(tick / 2) & 15];
    if (int step = act(tick)) { critter::Look l = home.look(); l.move = step + 2; float t = (l.move - 1) / 15.0f, x, y; critter::stray(p.form, t, x, y); creatureAs(c, 32 + 24 + (int)(x * 2), 64 + (int)(y * 2), p.form, critter::moveMood(p.form, t), 0, l, 2, ink); }
    else creature(c, 32 + dx, 64, p.paused ? critter::SLEEP : mood(), (tick % 14 == 13) ? 3 : tick % 3 == 2 ? 0 : tick & 1, 2, ink);
    if (p.asleep || p.paused) for (int i = 0; i < 3; i++) if ((int)(tick % 4) > i) c.icon(98 + i * 9, 62 - i * 9, ZED, 5, 1 + (i > 0), ink);
    if (p.sick && !p.asleep) c.icon(108, 40, SKULL, 7, 2, ink);
    if (p.hasMate) { c.rect(0, 118, 32, 28, !ink); creatureAs(c, -4, 100, critter::EGG, critter::IDLE, tick % 12 == 5 ? 1 : tick % 12 == 7 ? 3 : 0, critter::Look(), 1, ink); for (int i = 0; i < 4; i++) c.rect(1 + i, 136 + i * 3, 30 - i * 2, 1 + (i == 3), ink); for (int i = 0; i < 7; i++) c.rect(2 + i * 4, 134 + (i & 1) * 3, 2, 5, ink); }
    for (int i = 0; i < p.poop; i++) c.icon(i & 1 && !p.hasMate ? 2 : 122, 129 - (p.hasMate ? i : i / 2) * 18, POOP, 8, 2, ink);
    char s[24];
    if (p.paused) c.centre(26, "Babysitter is here", 1, ink);
    else if (sel < 8) c.centre(26, N[sel], 1, ink);
    else {
      snprintf(s, 8, "%02d:%02d", p.clock / 60, p.clock % 60); c.centre(26, s, 1, ink);
      snprintf(s, 8, "%d", home.w.coins); int n = Canvas::width(s); c.text(141 - n, 26, s, 1, ink); c.icon(132 - n, 27, COIN, 6, 1, ink);
      if (home.focusLeft) { snprintf(s, 16, "focus %d", home.focusLeft); c.centre(38, s, 1, ink); }
      else if (canFixTime()) c.centre(38, "B = fix the clock", 1, ink);
    }
    if (core.call() != pet::NONE) { if (tick & 1) c.icon(4, 24, BELL, 7, 2, ink); }
    else { bool ripe = false, dry = false; for (const world::Plot& q : home.w.plot) { ripe |= home.ripe(q); dry |= q.crop && !home.ripe(q) && !q.water; } if (ripe) c.icon(4, 26, FOOD_ART[0], 10, 1, ink); else if (dry) c.icon(6, 28, DROP, 5, 1, ink); }
  }
  void hearts(Canvas& c, int y, const char* label, int n) {
    c.text(12, y + 3, label);
    for (int i = 0; i < 4; i++) c.icon(72 + i * 17, y, i < n ? HEART_FULL : HEART_EMPTY, 6, 2);
  }
  void drawStats(Canvas& c) {
    const pet::Pet& p = core.p; const world::World& w = home.w; char s[40];
    c.rect(0, 0, 144, 22); c.centre(4, critter::name(p.form), 2, false);
    if (item == 0) { hearts(c, 38, "Food", p.hunger); hearts(c, 64, "Mood", p.happy); hearts(c, 90, "Manners", p.manners);
      c.centre(120, p.asleep ? "Fast asleep" : p.sick ? "Feeling poorly" : p.fuss ? "Just being fussy" : !p.hunger ? "Hungry!" : !p.happy ? "Bored!" : core.elder() ? "Wise and content" : "Doing fine");
    } else if (item == 1) {
      static const char* const ST[] = {"Egg", "Baby", "Child", "Teen", "Adult"};
      const char* f[6]; char b[6][32]; for (int i = 0; i < 6; i++) f[i] = b[i];
      snprintf(b[0], 32, "Age      %d days", core.days()); snprintf(b[1], 32, "Weight   %d g", p.weight); snprintf(b[2], 32, "Stage    %s", core.elder() ? "Elder" : ST[p.stage]); snprintf(b[3], 32, "Family   no. %d", p.generation);
      snprintf(b[4], 32, "Loves    %s", w.knowsFavourite ? world::FOODS[p.favourite].name : "?"); snprintf(b[5], 32, "Visits   %d", p.friends); for (int i = 0; i < 6; i++) c.text(18, 34 + i * 16, f[i]);
    } else if (item == 2) {
      c.centre(30, critter::hasGenes(p.form) ? critter::coatName(p.g.coat) : "Coat: wait and see"); c.centre(42, critter::hasGenes(p.form) ? critter::tailName(p.g.tail) : "Too young to tell");
      static const char* const SK[4] = {"Walking", "Garden", "Friends", "Evenings"}; for (int i = 0; i < 4; i++) { c.text(12, 62 + i * 16, SK[i]); c.frame(68, 61 + i * 16, 64, 9); int v = p.skill[i] * 60 / (pet::SKILL_MIN * 2); c.rect(70, 63 + i * 16, v > 60 ? 60 : v, 5); }
      c.centre(127, p.stage < pet::S_ADULT ? "Its hobby shapes it" : "Its hobbies");
    } else {
      snprintf(s, 32, "%02d:%02d", p.clock / 60, p.clock % 60); c.centre(34, s, 4); snprintf(s, 32, "%d-%02d-%02d", w.year, w.month, w.day); c.centre(72, s);
      if (hasSteps) { snprintf(s, 32, "%lu", (unsigned long)w.steps); c.centre(88, s, 2); c.centre(106, "steps today"); } else c.centre(94, "no step counter fitted");
      if (batteryPct >= 0) { snprintf(s, 32, "Battery about %d%%", batteryPct); c.centre(122, s); }
    }
    for (int i = 0; i < 4; i++) { c.frame(55 + i * 10, 142, 5, 5); if (i == item) c.rect(55 + i * 10, 142, 5, 5); }
    foot(c, "A next   C back");
  }
  void drawGarden(Canvas& c) {
    title(c, "Garden"); char s[32];
    for (int i = 0; i < world::PLOTS; i++) {
      const world::Plot& q = home.w.plot[i]; int x = 6 + i * 46, g = home.stage(q); c.frame(x, 90, 40, 14); for (int k = 0; k < 40; k += 3) c.px(x + k, 96 + (k & 1) * 3);
      if (g == 1) c.rect(x + 19, 86, 2, 4);
      if (g >= 2) { int h = g == 2 ? 12 : 22; c.rect(x + 19, 90 - h, 2, h); c.rect(x + 13, 90 - h + 4, 6, 3); c.rect(x + 21, 90 - h + 2, 6, 3); if (g >= 3) { c.rect(x + 11, 78, 8, 3); c.rect(x + 21, 80, 8, 3); } }
      if (g == 4) c.icon(x + 10, 46, FOOD_ART[world::CROPS[q.crop - 1]], 10, 2);
      if (q.crop && !q.water && g < 4) c.icon(x + 15, 50, DROP, 5, 2);
      if (i == item) { c.frame(x - 3, 40, 46, 68); c.frame(x - 2, 41, 44, 66); }
    }
    const world::Plot& q = home.w.plot[item % world::PLOTS];
    if (picking) { int f = world::CROPS[seed]; c.rect(8, 112, 128, 40, false); c.frame(8, 112, 128, 40); c.icon(16, 118, FOOD_ART[f], 10, 1); snprintf(s, 32, "%s x%d", world::FOODS[f].name, home.w.seeds[seed]); c.text(32, 119, s); snprintf(s, 32, "ripe after %d h", world::FOODS[f].growMin / 60); c.text(32, 134, s); foot(c, "A next B plant C back"); return; }
    if (!q.crop) { c.centre(118, "Empty plot"); c.centre(132, "B to plant"); }
    else { const world::Food& f = world::FOODS[world::CROPS[q.crop - 1]]; c.centre(116, f.name); if (home.ripe(q)) c.centre(130, "Ripe! B to pick"); else { int left = f.growMin - q.grown; snprintf(s, 32, "%d h %02d min to go", left / 60, left % 60); c.centre(130, s); c.centre(142, q.water ? q.water > world::WATER_MIN / 2 ? "Well watered" : "B to water" : "Dry! B to water"); } }
    foot(c, "A next  B do  C back");
  }
  void drawScene(Canvas& c) {
    int t = now_ - t0, f = t / 300; using namespace critter; char s[24];
    int bx = 32;
    if (what == SC_MEAL || what == SC_SNACK) {
      creature(c, 48, 50, t > 1900 ? HAPPY : EAT, f); int by = t < 900 ? 0 : 6;
      if (t < 1900) { if (eating >= 0) c.icon(12, 96 + by, FOOD_ART[eating], 10 - by, 3); else if (what == SC_MEAL) c.icon(18, 104, t < 900 ? MEAL1 : MEAL2, 8, 3); else c.icon(22, 90 + by, SWEET, t < 900 ? 10 : 7, 3); }
      c.centre(16, loved ? "Its favourite!" : what == SC_MEAL ? "Yum!" : "A treat!", loved ? 1 : 2); if (loved && t > 1200) c.icon(102, 38, HEART_FULL, 6, 3);
    } else if (what == SC_NO) { creature(c, bx, 50, core.p.asleep ? SLEEP : core.p.stage == pet::S_EGG ? IDLE : REFUSE, f); c.centre(16, core.p.asleep ? "Shhh..." : "No thanks", 2); }
    else if (what == SC_FULL) { creature(c, bx, 50, REFUSE, f); c.centre(16, "I am full", 2); }
    else if (what == SC_CURE) { creature(c, bx, 50, core.p.sick ? SICK : HAPPY, f); c.centre(16, core.p.sick ? "One more dose" : "All better!", core.p.sick ? 1 : 2); }
    else if (what == SC_CLEAN) { creature(c, bx, 50, HAPPY, f); int x = 144 - t * 170 / 1600; for (int i = 0; i < 4; i++) c.rect(x + i * 6, 24, 3, 122); c.centre(6, "Swish!", 2); }
    else if (what == SC_HAPPY || what == SC_FOCUS) { creature(c, bx, 50 - (f & 1) * 6, HAPPY, f); c.centre(10, what == SC_FOCUS ? "Well done!" : "You win!", 2); snprintf(s, 24, "+%d coins", what == SC_FOCUS ? world::FOCUS_COINS : won); c.centre(30, s); if (what == SC_HAPPY && newStar) { starRow(c, 72, 134, home.stars(game)); c.rect(0, 146, 144, 1, false); c.centre(148, level < solo::LEVELS - 1 ? "Next level is open!" : "All its stars!"); } for (int i = 0; i < 4; i++) c.icon(i < 2 ? 8 : 122, 50 + (i & 1) * 34 - (f + i) % 3 * 4, i & 1 ? NOTE : HEART_FULL, 6, 2); }
    else if (what == SC_TAUGHT) { creature(c, bx, 50, IDLE, f); c.centre(16, "It listened", 2); }
    else { creature(c, bx, 50, IDLE, f); c.centre(12, "Next time!", 2); snprintf(s, 24, "+%d coins", won); c.centre(32, s); }
    c.rect(0, 146, 144, 1);
  }
  void pips(Canvas& c, int y, int n, int got) { int x = 72 - n * 5; for (int i = 0; i < n; i++) { c.frame(x + i * 10, y, 7, 7); if (i < got) c.rect(x + i * 10, y, 7, 7); } }
  void drawGuess(Canvas& c, uint32_t tick) {
    char s[24]; snprintf(s, 24, "Round %d of 5", round + 1 > 5 ? 5 : round + 1); c.centre(6, s);
    c.centre(20, step ? (step == 1 ? "..." : dirSaid == dirPet ? "Yes!" : "Nope!") : "Which way?", 2);
    int x = 32, turn = step == 2 ? (dirPet ? 1 : -1) : step == 1 ? ((now_ / 120) & 1 ? 1 : -1) : 0, eyes = glancing();
    creature(c, x + turn * (step == 2 ? 14 : 5), 50, step == 2 ? (dirSaid == dirPet ? critter::HAPPY : critter::REFUSE) : eyes < 0 ? critter::IDLE : eyes ? critter::GLANCE_R : critter::GLANCE_L, eyes < 0 ? tick : 0);
    if (step == 2) c.text(dirPet ? 124 : 2, 76, dirPet ? ">" : "<", 3);
    c.text(8, 152, "A < left"); c.text(82, 152, "right > B"); pips(c, 138, 5, wins);
  }
  void drawHop(Canvas& c) {
    char s[24]; snprintf(s, 24, "%d / 10", score); c.centre(6, s, 2); snprintf(s, 24, "B  hop   (%d to win)", solo::HOP_WIN[level]); c.centre(28, s);
    c.rect(0, 130, 144, 2);
    creature(c, 10, 91 - (int)hy, hy > 0 ? critter::HAPPY : critter::IDLE, now_ / 200, 1);
    int x = (int)ox; c.rect(x - 4, 118, 8, 12); c.rect(x - 8, 121, 4, 3); c.rect(x + 4, 119, 4, 3); c.rect(x - 8, 118, 2, 5); c.rect(x + 6, 115, 2, 6);
    for (int i = 0; i < 5; i++) { int gx = (int)(i * 36 - (int)(now_ / 14) % 36); c.rect(gx, 138, 10, 1); }
  }
  void drawCatch(Canvas& c) {
    char s[24]; snprintf(s, 24, "%d / 12", score); c.centre(4, s, 2); for (int i = 0; i < 3; i++) c.icon(120, 2 + i * 7, i < 3 - missed ? HEART_FULL : HEART_EMPTY, 6);
    for (int i = 0; i < 2; i++) { int x = 14 + (int)fx[i] * 48, y = (int)fy[i] + 24; if (y < 22) continue; if (kind[i]) { c.rect(x + 2, y, 14, 14); c.rect(x, y + 3, 18, 8); } else c.icon(x, y, FOOD_ART[(int)(fx[i] * 2 + score) % 3], 10, 2); }
    creature(c, 4 + lane * 48, 106, critter::HAPPY, now_ / 250, 1); c.rect(0, 146, 144, 1); foot(c, "A < left   right > B");
  }
  void drawEcho(Canvas& c, uint32_t tick) {
    char s[24]; c.centre(6, step ? "Your turn" : "Listen...", 2); snprintf(s, 24, "%d notes (%d to win)", songLen, solo::ECHO_WIN[level]); c.centre(26, s); bool lit = now_ - t0 < 320 && songLen;
    creature(c, 32, 34, step ? critter::IDLE : lit ? critter::EAT : critter::IDLE, lit ? 1 : 0);
    for (int i = 0; i < 3; i++) { int x = 10 + i * 44; bool on = lit && lane == i; if (on) c.rect(x, 122, 36, 24); else c.frame(x, 122, 36, 24); char l[2] = {(char)('A' + i), 0}; c.text(x + 13, 127, l, 2, !on); }
    (void)tick;
  }
  void drawStop(Canvas& c, uint32_t tick) {
    char s[24]; snprintf(s, 24, "Round %d of 5", round + 1 > 5 ? 5 : round + 1); c.centre(6, s); c.centre(20, step ? (onStar() ? "Got it!" : "Missed") : "Stop it here", step ? 2 : 1);
    creature(c, 32, 36, step ? (onStar() ? critter::HAPPY : critter::SAD) : critter::IDLE, tick);
    c.frame(8, 122, 128, 14); for (int x = 73 - zone(); x < 73 + zone(); x++) for (int y = 123; y < 135; y++) if ((x + y) & 1) c.px(x, y); c.icon(9 + (int)star(), 125, STAR, 7); c.rect(12 + (int)star(), 117, 1, 5); pips(c, 142, 5, wins); foot(c, "A or B to stop");
  }
  void drawHilo(Canvas& c, uint32_t tick) {
    char s[24]; snprintf(s, 24, "%d of %d", round, solo::HILO_WIN[level]); c.centre(6, s); c.centre(18, step ? (dirPet ? "Yes!" : "Oh no!") : "Next card is..", step ? 2 : 1);
    for (int i = 0; i < 2; i++) { int x = 22 + i * 56; c.frame(x, 40, 44, 58); c.frame(x + 1, 41, 42, 56); char n[4]; snprintf(n, 4, "%d", i ? nextCard : card); if (i == 0 || step) c.text(x + 13, 54, n, 4); else for (int k = 0; k < 300; k++) c.px(x + 4 + (k * 7) % 36, 44 + (k * 11) % 50); }
    creature(c, 52, 102, step ? (dirPet ? critter::HAPPY : critter::SAD) : critter::IDLE, tick, 1); foot(c, "A lower    higher B");
  }
  // Seven pixels a star, three in a row. x: the middle.
  void starRow(Canvas& c, int x, int y, int got, int k = 1) { for (int i = 0; i < solo::LEVELS; i++) { int q = x + (i - 1) * 10 * k - 3 * k; if (i < got) c.icon(q, y, STAR, 7, k); else c.rect(q + 2 * k, y + 3 * k, 3 * k, k); } }
  void drawReady(Canvas& c, uint32_t tick) {
    char s[32]; const solo::Card& g = solo::CARD[game]; title(c, ""); c.centre(6, g.name, 1, false); starRow(c, 72, 26, home.stars(game), 2); creature(c, 52, 42, critter::IDLE, tick, 1);
    c.centre(88, g.how[0]); c.centre(99, g.how[1]); snprintf(s, 32, "Level %d", item + 1); c.centre(114, s, 2); solo::goal(s, 32, game, item); c.centre(133, s); best(s); if (*s) c.centre(145, s); foot(c, home.levels(game) > 1 ? "A level B play C back" : "B play   C back");
  }
  void best(char* s) const { *s = 0; if (game == solo::HOP) snprintf(s, 32, "Best: %d", home.w.hopBest); if (game == solo::PANCAKES) snprintf(s, 32, "Best: %d", home.w.pancakeBest); if (game == solo::FISHING) snprintf(s, 32, "Fish book: %d of %d", home.count(home.w.fish), solo::FISH); }
  // known: false shows only its shadow
  void fishAt(Canvas& c, int x, int y, int f, int k, bool known = true) {
    for (int j = 0; j < 10; j++) for (int i = 0; i < 16; i++) { char v = FISH_ART[f][j][i]; if (v == '.') continue; for (int n = 0; n < k * k; n++) { int X = x + i * k + n % k, Y = y + j * k + n / k; c.px(X, Y, !known || v == 'k' || v == 'w' || (v == 'a' && (X + Y) & 1)); } }
  }
  void drawFishing(Canvas& c, uint32_t tick) {
    using F = solo::Fishing; const F& f = solo_.fishing; char s[32]; bool caught = f.step == F::SHOW && f.end == F::CAUGHT, out = f.step == F::WAIT || f.step == F::BITE; uint32_t t = now_ - f.at;
    c.centre(4, f.step == F::CAST ? "Cast your line" : f.step == F::WAIT ? "Wait for it..." : f.step == F::BITE ? "Now!" : caught ? solo::FISH_NAME[f.fish] : f.end == F::EARLY ? "Too soon" : "It got away", f.step == F::BITE || caught ? 2 : 1); if (caught) c.centre(22, newFish ? "New in the fish book!" : f.fish == solo::BOOT ? "Well, it counts" : "");
    c.rect(0, 96, 52, 3); for (int i = 0; i < 3; i++) c.rect(6 + i * 18, 99, 3, 47); creature(c, 6, 57, caught ? critter::HAPPY : f.step == F::SHOW ? critter::SAD : critter::IDLE, tick, 1); line(c, 40, 82, 72, 52);
    for (int y = 0; y < 3; y++) for (int i = 0; i < 12; i++) c.rect(56 + i * 8 - y * 3 + (int)((now_ / 500 + y) & 1) * 2, 108 + y * 12, 4, 1);
    int by = f.step == F::BITE ? 116 : f.tugging(now_) && out ? 107 : 102 + (int)(now_ / 500 & 1); if (out) { line(c, 72, 52, 108, by, 1); c.frame(104, by, 9, 8); c.rect(104, by, 9, 4); if (f.step == F::BITE) { c.rect(96, 108, 24, 1); c.rect(100, 104, 2, 3); c.rect(114, 104, 2, 3); } }
    if (caught) { int up = t < 300 ? (300 - (int)t) / 6 : 0; line(c, 72, 52, 104, 56 + up, 1); fishAt(c, 86, 56 + up, f.fish, 3); }
    pips(c, 148, solo::CASTS, f.wins); snprintf(s, 32, "%d/%d", f.round + 1 > 5 ? 5 : f.round + 1, solo::CASTS); c.text(122, 148, s); foot(c, f.step == F::CAST ? "B cast   C stop" : "B pull");
  }
  void drawPancakes(Canvas& c, uint32_t tick) {
    using P = solo::Pancakes; const P& p = solo_.pancakes; char s[24]; snprintf(s, 24, "%d", p.score); c.centre(4, s, 3); snprintf(s, 24, p.won() ? "Best: %d" : "%d to win", p.won() ? home.w.pancakeBest : solo::PANCAKE_WIN[level]); c.text(6, 6, s);
    int floor = 146, n = p.score < P::SEEN - 1 ? p.score : P::SEEN - 1; auto cake = [&](float x, float w, int y) { int X = 12 + (int)x, W = (int)w; if (W < 1) return; c.frame(X, y, W, 9); for (int i = X + 2; i < X + W - 1; i += 2) c.px(i, y + 6 + (i / 2 & 1)); c.rect(X, y + 2, W, 1); };
    c.rect(26, floor, 92, 2); for (int i = 0; i <= n; i++) cake(p.left[i], p.wide[i], floor - 9 - (n - i) * 10); int top = floor - 9 - (n + 1) * 10;
    uint32_t t = now_ - p.at; if (!p.missed) cake(p.x, p.w, top - 6); if (p.chipW > 0 && t < 700) cake(p.chipX, p.chipW, top + 6 + (int)(t * t / 3000)); if (p.perfect && t < 500) c.centre(30, "Perfect!");
    if (p.score < 5) creature(c, 0, 106, p.perfect && t < 700 ? critter::HAPPY : critter::IDLE, tick, 1); foot(c, "B drop   C stop");
  }
  void drawPairs(Canvas& c, uint32_t tick) {
    const solo::Pairs& p = solo_.pairs; char s[24]; snprintf(s, 24, "%d turns", p.turns); c.text(6, 5, s); snprintf(s, 24, "%d/%d", p.found, p.pairs); c.text(138 - Canvas::width(s), 5, s); int h = 32, y0 = 18 + (4 - p.rows()) * 14;
    for (int i = 0; i < p.cards(); i++) { int x = 8 + i % 4 * 33, y = y0 + i / 4 * h; c.frame(x, y, 29, 29); if (p.up(i)) c.icon(x + 5, y + 5, FOOD_ART[p.card[i]], 10, 2); else for (int k = 0; k < 40; k++) c.px(x + 5 + (k * 5) % 20, y + 5 + k / 4 * 2); if (!p.onExit() && i == p.row * 4 + p.col) { c.frame(x - 2, y - 2, 33, 33); c.frame(x - 1, y - 1, 31, 31); } }
    if (p.rows() < 3) creature(c, 52, 106, p.showing && p.card[p.first] == p.card[p.second] ? critter::HAPPY : critter::IDLE, tick, 1); foot(c, p.onExit() ? "B stop    C cards" : "A next  B turn  C down"); if (p.onExit()) c.invert(0, 157, 144, 11);
  }
};
