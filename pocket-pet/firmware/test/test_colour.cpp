// Mashes the colour build's buttons on a PC.  Build:  g++ -std=c++17 -O2 -I../src -I../../../shared test_colour.cpp -o t && ./t
// test_core.cpp checks the rules, which both builds share. This checks that the colour screens only draw:
// nothing may change the pet, write outside the picture, or get stuck, whatever is on screen.
// ./t 40000 0 6  does the first six of the twelve runs only, so the runs can be shared out between processors.
#include <cstdio>
#include <cstdlib>
#define PET_VERSION "v0.4.0-beta.1"                          // the pet only updates a version that it can compare
#include "colour_app.h"
static long checks = 0, bad = 0;
#define CHECK(x) do { checks++; if (!(x)) { bad++; if (bad < 20) printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
static struct { uint32_t before[64]; Paint c; uint32_t after[64]; } safe;
static bool fenced() { for (int i = 0; i < 64; i++) if (safe.before[i] != 0xFEEDFACE || safe.after[i] != 0xFEEDFACE) return false; return true; }
static bool modesNet(const App& a) { return a.mode == App::NET || a.net != App::N_IDLE; }

int main(int argc, char** argv) {
  const long STEPS = argc > 1 ? atol(argv[1]) : 40000;
  const int FIRST = argc > 3 ? atoi(argv[2]) : 0, LAST = argc > 3 ? atoi(argv[3]) : 12;
  for (int i = 0; i < 64; i++) safe.before[i] = safe.after[i] = 0xFEEDFACE;
  const int MODES = App::LEFT_HOME + 1; long modes[MODES] = {0}, stuck = 0, pictures = 0, alone = 0;
  long looks = 0, installs = 0, stops = 0;
  for (int run = FIRST; run < LAST; run++) {
    srand(run + 1);
    static ColourApp a; a = ColourApp(); a.begin(false, run & 1, run * 977 + 1); a.hasSteps = run & 2; a.hasNet = run % 4 != 1; a.up.can = run % 3; bool joinFor = false, getting = false; long asked = 0; uint32_t now = run == 5 ? 0xFFFFFFFFu - 2000000u : 1000, nextMin = now + 60000; if (run > 5) { a.home.w.coins = 3000; a.home.w.alarmOn = 1; } if (run > 8) { a.home.w.hats = 0x1FF; a.home.w.rooms = 63; a.home.w.room = run - 7; }
    if (run % 6 == 5) { while (a.mode != App::LEFT_HOME && a.core.p.age < 60000) a.minute(); CHECK(a.mode == App::LEFT_HOME); }   // left alone until it packs its bags
    int last = -1; long since = 0;
    for (long i = 0; i < STEPS; i++) {
      now += a.fast() ? 30 : 500; Keys k; int r = rand() % 14; k.a = r == 0 || r > 9; k.b = r == 1 || r == 2; k.c = r == 3 && (run & 2 || rand() % 3 == 0);
      while ((int32_t)(now - nextMin) >= 0) { nextMin += 60000; for (int q = run % 3 ? 5 : 60; q--;) a.minute(); }
      a.update(k, now); int charge = a.batteryPct; modes[a.mode]++; if (a.mode != last) { last = a.mode; since = i; } if (i - since > 20000) { stuck++; since = i; }
      if (i % 300 == 0 && a.mode == App::MAIN && a.core.alive()) { pet::Pet& p = a.core.p; if (p.stage != pet::S_ADULT) { p.stage = pet::S_ADULT; p.form = critter::FIRST_ADULT + rand() % 8; p.age = 5 * 1440; } p.tCourt = 9999; if (rand() & 1) { critter::Partner m; m.kind = rand() & 1; m.form = m.kind ? critter::ORACLE : critter::KITTLE; a.core.court(m); a.mode = App::FAMILY; } else { a.mode = App::CODE; } }   // rare screens
      if (i % 12 == 0 || modes[a.mode] < 40) {
        a.batteryPct = i % 101; a.lowBattery = i & 64; pet::Pet p = a.core.p; world::World w = a.home.w; int m = a.mode, t = a.tune;
        a.draw(safe.c, i); pictures++; CHECK(fenced()); CHECK(!memcmp(&p, &a.core.p, sizeof p)); CHECK(!memcmp(&w, &a.home.w, sizeof w)); CHECK(a.mode == m && a.tune == t);
      }
      if (rand() % 900 == 0) { int m = a.mode; a.leftAlone(); alone++; CHECK(!a.wantVisit); CHECK(a.mode == App::MAIN || a.mode == m); CHECK(!a.fast() || a.mode == App::RINGING); }
      if (a.wantVisit && rand() % 200 == 0) { visit::Hello h; a.portrait(h); h.kind = rand() & 1; if (h.kind) h.form = critter::SENTRY + rand() % 6; if (rand() & 1) for (uint8_t& b : h.pic) b = rand(); if (rand() & 1) strcpy(h.name, "Oracle"); visit::seal(h); visit::Hello o; CHECK(visit::open((uint8_t*)&h, sizeof h, o)); a.met(o); }
      if (a.hasNet && a.mode == App::MAIN && a.core.alive() && rand() % 150 == 0) a.showUpdate();
      // WiFi time: stands in for wifi_time.h, with every ending it can have.
      if (a.wish == App::W_SETUP) { CHECK(a.hasNet && !a.netSaved); a.wish = App::W_NONE; a.net = App::N_LOOKING; strcpy(a.pageName, "PocketPet-AB12"); strcpy(a.pagePass, "abcdefghjk"); }
      else if (a.wish == App::W_FORGET) { CHECK(a.netSaved); a.wish = App::W_NONE; a.netSaved = false; a.net = App::N_IDLE; }
      else if (a.wish == App::W_TIME) { CHECK(a.hasNet && a.netSaved); a.wish = App::W_NONE; a.net = App::N_JOINING; asked++; }
      // Updates over WiFi: the same, with every ending. Only a press may install, and never on a low battery.
      else if (a.wish == App::W_LOOK || a.wish == App::W_INSTALL) { CHECK(a.up.can && a.netSaved && a.up.busy()); if (a.wish == App::W_INSTALL) { installs++; CHECK(a.up.offer.size == 7); CHECK(charge < 0 || charge >= update::ENOUGH); } getting = a.wish == App::W_INSTALL; a.wish = App::W_NONE; a.net = App::N_JOINING; joinFor = true; looks++; }
      else if (joinFor && a.upStop) { joinFor = false; a.net = App::N_IDLE; a.up.state = update::IDLE; stops++; }
      else if (joinFor && a.net == App::N_JOINING) { if (rand() % 4) { a.net = App::N_UPDATING; a.up.state = getting ? update::LOADING : update::ASKING; } else { a.net = App::N_IDLE; a.up.state = update::NO_JOIN; joinFor = false; } }
      else if (joinFor) { a.up.percent = rand() % 101; if (rand() % 6 == 0) { static const update::State E[2][4] = {{update::READY, update::READY, update::NEWEST, update::NO_ANSWER}, {update::DAMAGED, update::CUT_OFF, update::DAMAGED, update::CUT_OFF}}; a.up.state = E[getting][rand() % 4]; a.up.offer.size = 7; strcpy(a.up.offer.version, "v0.4.0-beta.12"); a.net = App::N_IDLE; joinFor = false; } }
      else if (a.netPage() && a.mode != App::NET) a.net = App::N_IDLE;
      else if (a.net == App::N_LOOKING) a.net = App::N_PAGE;
      else if (a.net == App::N_PAGE && rand() % 8 == 0) { a.netSaved = true; for (int q = 0; q < 32; q++) a.netName[q] = 1 + rand() % 255; a.askNet(); a.net = App::N_IDLE; }
      else if (a.net == App::N_JOINING && rand() % 8 == 0) { a.net = rand() % 3 ? App::N_ASKING : rand() & 1 ? App::N_FAR : App::N_REFUSED; if (!a.netBusy()) a.netMissed(now); }
      else if (a.net == App::N_ASKING && rand() % 8 == 0) { a.net = rand() % 4 ? App::N_SET : App::N_SILENT; if (a.net == App::N_SET) a.netTime(a.home.w.year, a.home.w.month, a.home.w.day, (a.core.p.clock + rand() % 90) % 1440); }
      a.tune = App::T_NONE;
    }
    CHECK(a.hasNet || (!asked && !a.netSaved && !modesNet(a)));
  }
  if (LAST - FIRST == 12) { CHECK(looks > 20); CHECK(installs > 5); CHECK(stops > 5); }
  CHECK(stuck == 0); for (int i = 0; i < MODES; i++) { if (!modes[i]) printf("mode %d never reached\n", i); if (LAST - FIRST == 12) CHECK(modes[i] > 0); }   // a share of the runs need not see every screen

  // Every creature, in every mood, coat and hat, fits its picture and leaves no missing colour.
  for (int f = 0; f < critter::FORM_COUNT; f++) for (int m = 0; m <= critter::ANGRY; m++) for (int h = 0; h < critter::HAT_COUNT; h++) for (int q = 0; q < 4; q++) {
    critter::Look k; k.hat = h; k.g = {(uint8_t)((f + h + m) % critter::COATS), (uint8_t)((h + q) % critter::TAILS), (uint8_t)(m % critter::CHEEKS), (uint8_t)(h % critter::BROWS)}; k.elder = h & 1;
    const colour::Suit& s = colour::suit(f, (critter::Mood)m, q, k); int body = 0; for (auto& row : s.p) for (uint8_t v : row) { CHECK(v < colour::PARTS); body += v != colour::NIL; } CHECK(body > 40);
  }
  printf("%ld pictures drawn, left alone %ld times, %ld looks for an update, %ld installs, %ld stopped, %ld checks, %ld failed\n", pictures, alone, looks, installs, stops, checks, bad);
  return bad != 0;
}
