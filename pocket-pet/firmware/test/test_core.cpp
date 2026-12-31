// Runs whole pet lifetimes on a PC.  Build:  g++ -std=c++17 -O2 -I../src -I../../../shared test_core.cpp -o t && ./t
#include <cstdio>
#include <cstdlib>
#define protected public   // the tests may look inside
#include "app.h"
#include "backup.h"
using namespace pet;
static long checks = 0, bad = 0;
#define CHECK(x) do { checks++; if (!(x)) { bad++; if (bad < 20) printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)

#include "test_games.h"
static void sane(const Pet& p) {
  CHECK(p.hunger <= 4 && p.happy <= 4 && p.manners <= 4 && p.poop <= 4);
  CHECK(p.clock < 1440); CHECK(p.weight >= 1 && p.weight < 20000); CHECK(p.form < critter::FORM_COUNT); CHECK(p.stage <= S_ADULT);
  CHECK(!p.sick || p.doses);
}
// care = how many minutes between looks at the pet
struct Life { int form = -1, days = 0, mistakes = 0, gone = 0; };
static Life live(uint32_t seed, int care, bool relaxed, bool sweets, bool teach, bool lights = true) {
  Core c; c.hatchNew(seed, 9 * 60); c.p.relaxed = relaxed; Life L;
  for (int m = 1; m < 40 * 1440 && c.alive(); m++) {
    c.minute(); sane(c.p);
    if (c.p.stage == S_ADULT && L.form < 0) { L.form = c.p.form; L.mistakes = c.p.mistakes; }
    if (care && m % care == 0) {
      if (c.p.asleep) { if (lights) c.light(false); continue; }
      while (c.p.sick && c.canAct()) c.medicine();
      while (c.p.hunger < 4 && c.meal() == OK) {}
      if (sweets && m % (care * 8) == 0) c.snack();
      while (c.p.happy < 4 && c.canPlay() == OK) { if (sweets) { c.snack(); break; } c.played(true); }
      if (c.p.fuss && teach) c.teach();
      c.clean();
    }
  }
  L.days = c.days(); L.gone = c.p.gone; return L;
}

int main() {
  int forms[critter::FORM_COUNT] = {0};
  auto batch = [&](const char* what, int care, bool relaxed, bool sweets, bool teach, bool lights, int wantGone) {
    int f[critter::FORM_COUNT] = {0}, days = 0, ok = 0;
    for (int i = 1; i <= 200; i++) { Life L = live(i * 7919, care, relaxed, sweets, teach, lights); if (L.form >= 0) { f[L.form]++; forms[L.form]++; } days += L.days; ok += L.gone == wantGone; }
    printf("%-42s", what); for (int i = critter::FERNLING; i <= critter::GRUMBLE; i++) printf(" %s %3d", critter::name(i), f[i]); printf("  avg life %.1f days, %d/200 ended as expected\n", days / 200.0, ok);
    CHECK(ok >= 190); return 0;
  };
  batch("checked every 15 min, classic", 15, false, false, true, true, EXPLORER);
  batch("checked every 40 min, relaxed", 40, true, false, true, true, EXPLORER);
  batch("every 2 hours, relaxed", 120, true, false, true, true, EXPLORER);
  batch("every 4 hours, relaxed", 240, true, false, true, true, EXPLORER);
  batch("every 100 min, sweets as the only fun", 100, true, true, true, true, EXPLORER);
  batch("sweets, never taught, lights left on", 40, true, true, false, false, EXPLORER);
  batch("every 4 hours, classic", 240, false, false, false, false, EXPLORER);
  batch("ignored completely", 0, true, false, false, false, NEGLECTED);
  for (int i = critter::FERNLING; i <= critter::GRUMBLE; i++) CHECK(forms[i] > 0);            // every adult can be reached

  { Core c; c.hatchNew(5, 700); for (int i = 0; i < 5000; i++) c.minute(); Pet a = c.p; if (c.alive()) { c.p.paused = 1; a = c.p; for (int i = 0; i < 20000; i++) c.minute(); CHECK(c.p.age == a.age && c.p.hunger == a.hunger && c.alive()); } }
  { Core c; c.hatchNew(9, 700); c.p.sum = checksum(c.p); CHECK(valid(c.p)); for (size_t i = 0; i < offsetof(Pet, sum); i++) { Pet q = c.p; ((uint8_t*)&q)[i] ^= 4; CHECK(!valid(q)); } }

  // Hobbies decide the other four adults.
  for (int s = 0; s < SKILLS; s++) {
    Core c; c.hatchNew(s + 40, 9 * 60); c.p.relaxed = 1; int form = -1;
    for (int m = 1; m < 6 * 1440 && form < 0; m++) { c.minute(); if (m % 60 == 0) { while (c.p.sick && c.canAct()) c.medicine(); while (c.p.hunger < 4 && c.meal() == OK) {} if (c.p.happy < 3) c.played(true); c.clean(); if (c.p.asleep) c.light(false); if (m % 240 == 0) c.practise((Skill)s, 3); } if (c.p.stage == S_ADULT) form = c.p.form; }
    printf("hobby %d grows into %s\n", s, critter::name(form)); CHECK(form == critter::PIPWING + s); }

  { // Genes: children take after their parents, every trait stays in range, and starry ones are rare but do turn up.
    Core c; c.hatchNew(77, 600); int same = 0, starry = 0, N = 60000;
    for (int i = 0; i < N; i++) { critter::Genes a = c.wild(), b = c.wild(), k = c.child(a, b); CHECK(k.coat < critter::COATS && k.tail < critter::TAILS && k.cheek < critter::CHEEKS && k.brow < critter::BROWS); same += k.coat == a.coat || k.coat == b.coat; starry += k.coat == critter::COATS - 1; CHECK(a.coat != critter::COATS - 1); }
    printf("coat from a parent %.1f%%, starry %.1f%%\n", 100.0 * same / N, 100.0 * starry / N); CHECK(same > N * 0.88 && starry > N / 80 && starry < N / 30); }

  { // Three years with a keen owner: does the money make sense, and do the badges come?
    App a; a.begin(false, true, 12); a.home.w.year = 2027; a.core.p.relaxed = 1; world::Keeper& k = a.home; long earned30 = 0; int bought = 0, met[critter::FORM_COUNT] = {0};
    for (int d = 0; d < 3 * 365; d++) {
      for (int m = 0; m < 1440; m++) {
        a.minute(); sane(a.core.p); Core& c = a.core;
        if (!c.alive()) { c.hatchNew(d * 31 + 7, c.p.clock); a.mode = App::MAIN; }
        if (m % 60) continue;
        int taste = c.p.generation % 5, hour = c.p.clock / 60;                 // this one's owner is into walks, garden, friends, evenings, or nothing much
        if (c.p.asleep) c.light(false);
        while (c.p.sick && c.canAct()) c.medicine();
        while (c.p.hunger < 4 && c.meal() == OK) {}
        c.clean(); if (c.p.fuss) c.teach();
        if (c.canPlay() == OK && (c.p.happy < 3 || (hour >= 18 && taste == 3))) { int g = k.rnd(world::GAME_COUNT); k.played(g, k.rnd(3) > 0, k.rnd(k.levels(g))); if (g == solo::FISHING) k.caught(solo::Fishing::pick(k.levels(g) - 1, hour, [&](uint32_t n) { return k.rnd(n); })); }
        if (c.canAct()) { k.walked(taste == 0 ? 600 : 200); for (int i = 0; i < world::PLOTS; i++) { k.harvest(i); if (!k.w.plot[i].crop && (taste == 1 || hour == 9)) { int s = k.rnd(world::CROP_COUNT); if (!k.w.seeds[s]) k.buySeed(s); k.plant(i, s); } k.water(i); } int f = k.rnd(world::FOOD_COUNT); if (k.w.pantry[f]) k.feed(f); }
        if (hour == 10 || hour == 14) k.focusLeft = 25;
        if (c.canCourt() && k.rnd(50) == 0) { { critter::Partner m; m.kind = k.rnd(4) == 0; m.form = m.kind ? critter::SENTRY : critter::KITTLE; m.g = c.wild(); c.court(m); }; k.badge(world::B_EGG2); }
        if ((hour == 12 || (hour == 17 && taste == 2)) && (taste == 2 || k.rnd(9) == 0) && c.visited()) k.met(true);
        for (int h = 1; h < critter::HAT_COUNT; h++) if (k.w.coins > world::HATS[h].price + 40 && k.buyHat(h)) bought++;
        for (int r = 1; r < world::ROOMS; r++) if (k.w.coins > world::ROOM[r].price + 40 && k.buyRoom(r)) bought++;
      }
      met[a.core.p.form] = 1; CHECK(k.w.coins <= world::COINS_MAX); if (d == 29) earned30 = k.w.coins;
      if (bought == critter::HAT_COUNT + world::ROOMS - 2) { printf("keen owner owned the whole shop on day %d\n", d + 1); bought = 99; CHECK(d >= 14 && d < 120); }
    }
    k.w.sum = world::checksum(k.w); CHECK(world::valid(k.w)); CHECK(k.w.year == 2029 || k.w.year == 2030);
    printf("coins on day 30: %ld, badges after 3 years: %d of %d (missing", earned30, k.count(k.w.badges), world::BADGES); for (int b = 0; b < world::BADGES; b++) if (!(k.w.badges >> b & 1)) printf(" '%s'", world::BADGE[b]); printf(")\n"); CHECK(k.count(k.w.badges) >= 17); for (int i = critter::FIRST_ADULT; i <= critter::LAST_ADULT; i++) printf("%s%s", critter::name(i), met[i] ? " " : "(never) "); puts(""); }

  { // Backups: a round trip works, and any damaged letter is refused.
    App a; a.begin(false, true, 5); for (int i = 0; i < 9000; i++) a.minute(); a.core.p.sum = checksum(a.core.p); a.home.w.sum = world::checksum(a.home.w);
    static char s[backup::TEXT + 1]; backup::write(a.core.p, a.home.w, s); Pet p; world::World w; CHECK(backup::read(s, p, w)); CHECK(!memcmp(&w, &a.home.w, sizeof w) && !memcmp(&p, &a.core.p, sizeof p));
    for (int i = 0; i < backup::TEXT; i++) { char was = s[i]; s[i] = was == '7' ? '8' : '7'; CHECK(!backup::read(s, p, w)); s[i] = was; } s[backup::TEXT - 1] = 0; CHECK(!backup::read(s, p, w)); }

  { // Walking is only a task with a motion sensor, also for a pet that was saved with one. What is done stays done.
    auto walk = [](const world::World& w) { int n = 0; for (int i = 0; i < 3; i++) { n += w.task[i] == world::T_WALK; for (int j = 0; j < i; j++) CHECK(w.task[i] != w.task[j]); } return n; };
    int with = 0; for (int fitted = 0; fitted < 2; fitted++) { App a; a.hasSteps = fitted; a.begin(false, true, 31); for (int i = 0; i < 400; i++) { int n = walk(a.home.w); if (fitted) with += n; else CHECK(!n); a.home.newDay(); } }
    CHECK(with > 100 && with < 200);
    for (int seed = 0; seed < 200; seed++) for (int paid = 0; paid < 2; paid++) { App a; a.begin(false, true, seed); world::World old = a.home.w; int at = seed % 3; old.task[0] = world::T_WIN; old.task[1] = world::T_CLEAN; old.task[2] = world::T_FAV; old.task[at] = world::T_WALK; for (int i = 0; i < 3; i++) old.got[i] = 1; old.paid[at] = paid;
      App b; b.core.p = a.core.p; b.home.w = old; b.begin(true, true, 1); CHECK(walk(b.home.w) == paid); for (int i = 0; i < 3; i++) if (i != at || paid) CHECK(b.home.w.task[i] == old.task[i] && b.home.w.got[i] == 1); else CHECK(b.home.w.got[i] == 0);
      a.restore(a.core.p, old); CHECK(walk(a.home.w) == paid);
      App c; c.hasSteps = true; c.core.p = a.core.p; c.home.w = old; c.begin(true, true, 1); CHECK(walk(c.home.w) == 1); } }

  testGames();

  // A child mashing buttons for weeks: nothing may crash, stick, or go out of range.
  srand(1); Canvas cv; const int MODES = App::LEFT_HOME + 1; long modes[MODES] = {0}, stuck = 0;
  for (int run = 0; run < 16; run++) {
    static App a; a = App(); a.begin(false, run & 1, run + 1); uint32_t now = 1000, nextMin = 61000; if (run > 8) { a.home.w.coins = 3000; a.home.w.alarmOn = 1; } int last = -1; long since = 0;
    for (long i = 0; i < 400000; i++) {
      now += a.fast() ? 30 : 500; Keys k; int r = rand() % 14; k.a = r == 0 || r > 9; k.b = r == 1 || r == 2; k.c = r == 3 && (run & 2 || rand() % 3 == 0);
      while ((int32_t)(now - nextMin) >= 0) { nextMin += 60000; for (int q = run % 3 ? 1 : 60; q--;) a.minute(); }
      a.update(k, now); modes[a.mode]++; if (a.mode != last) { last = a.mode; since = i; } if (a.mode == App::TYPING && i - since > 3000) a.mode = App::MAIN; if (i - since > 20000) { stuck++; since = i; }
      if (i % 300 == 0 && a.mode == App::MAIN && a.core.alive()) { pet::Pet& p = a.core.p; if (p.stage != pet::S_ADULT) { p.stage = pet::S_ADULT; p.form = critter::FIRST_ADULT + rand() % 8; p.age = 5 * 1440; } p.tCourt = 9999; if (rand() & 1) { critter::Partner m; m.kind = rand() & 1; m.form = m.kind ? critter::ORACLE : critter::KITTLE; a.core.court(m); a.mode = App::FAMILY; } else { a.mode = App::CODE; } }   // rare screens
      if (i % 25 == 0) { a.draw(cv, i); sane(a.core.p); a.home.w.sum = world::checksum(a.home.w); CHECK(world::valid(a.home.w)); a.core.p.sum = checksum(a.core.p); CHECK(valid(a.core.p)); }
      if (a.wantVisit && rand() % 200 == 0) { visit::Hello h; a.portrait(h); visit::seal(h); visit::Hello o; CHECK(visit::open((uint8_t*)&h, sizeof h, o)); a.met(o); }
      a.tune = App::T_NONE;
    }
  }
  CHECK(stuck == 0); for (int i = 0; i < MODES; i++) { if (i == App::NET || i == App::UPDATE) { CHECK(!modes[i]); continue; } if (!modes[i]) printf("mode %d never reached\n", i); CHECK(modes[i] > 0); }   // these two are only in the colour build

  { // Switched off and on again. The clock is asked for once, at the first setup, and never again.
    Keys A, B, C, none; A.a = B.b = C.c = true; uint32_t t = 1000;
    struct Flash { Pet p; world::World w; int since; } f;
    auto keep = [&](App& a) { if (a.dirty) { a.dirty = false; a.saved(); a.core.p.sum = checksum(a.core.p); a.home.w.sum = world::checksum(a.home.w); f.p = a.core.p; f.w = a.home.w; } f.since = a.unsaved(); };   // as in main.cpp
    auto boot = [&](App& a) { a = App(); CHECK(valid(f.p) && world::valid(f.w)); a.core.p = f.p; a.home.w = f.w; a.begin(true, false, 1); a.catchUp(f.since); t = 1000; };
    static App a, b; a = App(); a.begin(false, false, 21); CHECK(a.mode == App::SET_CLOCK); a.dirty = true; keep(a);
    for (int i = 0; i < 40; i++) { a.minute(); keep(a); }
    boot(b); CHECK(b.mode == App::SET_CLOCK);                                  // setup was not finished: ask again
    b.update(C, t += 100); CHECK(b.mode == App::SET_DATE); keep(b); boot(a); CHECK(a.mode == App::SET_CLOCK);
    a.core.p.clock = 9 * 60; a.update(C, t += 100); a.update(C, t += 100); CHECK(a.mode == App::MAIN && !a.home.w.setupLeft); keep(a);
    for (int off = 0; off < 3000; off++) {                                     // the switch at every kind of moment, over many days
      int n = 1 + rand() % 47; for (int i = 0; i < n; i++) { a.minute(); a.tune = App::T_NONE; if (rand() % 20 == 0) { a.core.clean(); a.core.meal(); a.dirty = true; } keep(a); }
      if (!a.core.alive()) { a.core.hatchNew(off + 1, a.core.p.clock); a.mode = App::MAIN; a.dirty = true; keep(a); }
      boot(b); CHECK(b.mode == App::MAIN || b.mode == App::LEFT_HOME); CHECK(b.tune == App::T_NONE && !b.home.alarmRinging);
      CHECK(b.core.p.clock == a.core.p.clock && b.core.p.age == a.core.p.age && b.home.date() == a.home.date());
      CHECK(b.core.p.hunger == a.core.p.hunger && b.core.p.asleep == a.core.p.asleep && b.core.p.stage == a.core.p.stage && b.core.p.poop == a.core.p.poop && b.home.w.coins == a.home.w.coins);
      a = b; a.home.core = &a.core; keep(a);
    }
    // Just after power-up B sets the clock, then the date. Neither ages or feeds the pet, and it wakes up when it is day.
    Core& c = a.core; c.p.gone = HOME; c.p.stage = S_ADULT; c.p.form = critter::LOPPER; c.p.age = 5 * 1440; c.p.hunger = c.p.happy = 4; c.p.sick = c.p.paused = 0; c.p.clock = 21 * 60 + 59; a.mode = App::MAIN; a.minute(); CHECK(c.p.asleep);
    a.home.w.year = 2027; a.home.w.month = 4; a.home.w.day = 30; a.home.w.dayDone = 1; a.home.w.streak = 2; a.home.w.steps = 99; a.home.news = 255; a.dirty = true; keep(a); boot(b);
    CHECK(b.canFixTime()); uint32_t age = b.core.p.age; int food = b.core.p.hunger; b.update(B, t += 100); CHECK(b.mode == App::SET_CLOCK);
    for (int i = 0; i < 10; i++) b.update(A, t += 100);
    b.update(C, t += 100); CHECK(b.mode == App::SET_DATE); b.home.w.month = 5; b.home.w.day = 1; b.update(C, t += 100);
    CHECK(b.mode == App::MAIN && !b.canFixTime() && b.clockSet && b.core.p.clock == 8 * 60 && b.core.p.age == age && b.core.p.hunger == food);
    CHECK(b.home.w.streak == 3 && !b.home.w.dayDone && !b.home.w.steps && b.home.w.day == 1 && b.home.w.month == 5);   // a new day, once
    b.minute(); CHECK(!b.core.p.asleep && b.core.p.age == age + 1);
    b.update(B, t += 100); CHECK(b.mode == App::MAIN); b.update(C, t += 100);                         // B is back to its normal job
    boot(b); b.update(A, t += 100); CHECK(!b.canFixTime()); b.update(C, t += 100); CHECK(b.canFixTime()); b.update(none, App::FIX_TIME_MS + 1); CHECK(!b.canFixTime());
    // Settings still changes one of them, and an unchanged date is not a new day.
    b.home.w.streak = 5; b.mode = App::PLACES; for (int i = 0; i < 11; i++) b.update(A, t += 100); b.update(B, t += 100); CHECK(b.mode == App::SETTINGS); b.update(A, t += 100); b.update(B, t += 100); CHECK(b.mode == App::SET_DATE); b.update(C, t += 100); CHECK(b.home.w.streak == 5);
    // Empty battery for two days, then charged: the clock moved on, the pet did not.
    Pet q = b.core.p; uint32_t d = b.home.date(); b.stoodStill(2 * 1440 + 30); CHECK(b.core.p.clock == (q.clock + 30) % 1440 && b.core.p.age == q.age && b.core.p.hunger == q.hunger && b.home.date() > d);
    // A backup brings the pet back but not its old clock.
    Pet op = b.core.p; op.clock = 5; op.age = 77; world::World ow = b.home.w; ow.year = 2026; ow.coins = 1234; int was = b.core.p.clock; b.restore(op, ow); CHECK(b.core.p.clock == was && b.core.p.age == 77 && b.home.w.year == 2027 && b.home.w.coins == 1234);
    { // WiFi time. Nothing happens unless it was set up, and what it does to the pet is no more than setting the clock by hand.
      static App a; a = App(); a.begin(true, false, 5); a.home.fresh(5); a.core.hatchNew(5, 0); a.home.w.setupLeft = 0; a.hasNet = true; world::World& w = a.home.w; Pet& p = a.core.p; auto at = [&](int y, int m, int d, int c) { w.year = y; w.month = m; w.day = d; p.clock = c; };
      for (int i = 0; i < 3 * 1440; i++) { a.minute(); CHECK(a.wish == App::W_NONE); }
      a.netSaved = true; int asked = 0; for (int i = 0; i < 5 * 1440; i++) { a.minute(); if (a.wish == App::W_TIME) { CHECK(p.clock == App::NET_AT); asked++; a.wish = App::W_NONE; } } CHECK(asked == 5);
      p.clock = App::NET_AT - 1; a.minute(); CHECK(a.wish == App::W_TIME); a.wish = App::W_NONE; CHECK(a.netTime(w.year, w.month, w.day, App::NET_AT - 60)); for (int i = 0; i < 120; i++) { a.minute(); CHECK(a.wish == App::W_NONE); }      // the clock went back: not twice
      // Months later: one new day, with the right date's present, and the pet is as old and as hungry as before.
      at(2026, 12, 20, 600); w.dayDone = 1; w.streak = 3; w.steps = 50; int cake = w.pantry[6]; Pet q = p; CHECK(a.netTime(2027, 2, 14, 700)); CHECK(w.year == 2027 && w.month == 2 && w.day == 14 && p.clock == 700 && w.streak == 4 && !w.steps && w.pantry[6] == cake + 1 && a.clockSet); q.clock = 700; CHECK(!memcmp(&p, &q, sizeof p));
      w.dayDone = 1; CHECK(a.netTime(2027, 2, 14, 800) && w.dayDone && w.streak == 4);                                     // the same day goes on
      CHECK(a.netTime(2027, 2, 10, 800) && w.day == 10 && w.dayDone && w.streak == 4);                                     // the date was wrong: no day is lost or won
      // A few minutes ahead at midnight: the new day has begun, so it is left alone. Checked at the end of a day, a month and a year.
      int night[3][6] = {{2027, 5, 6, 2027, 5, 7}, {2028, 2, 29, 2028, 3, 1}, {2027, 12, 31, 2028, 1, 1}}; for (auto& n : night) { at(n[3], n[4], n[5], 3); CHECK(!a.netTime(n[0], n[1], n[2], 1438) && w.day == n[5] && p.clock == 3); at(n[3], n[4], n[5], 300); CHECK(a.netTime(n[0], n[1], n[2], 1438) && w.day == n[2] && p.clock == 1438); }
      CHECK(!a.netTime(2025, 1, 1, 0) && !a.netTime(2027, 2, 29, 0) && !a.netTime(2027, 1, 1, 1440) && !a.netTime(2027, 13, 1, 0));
      // An alarm inside the hour that summer time skips.
      at(2027, 3, 14, 250); w.alarmOn = 1; w.alarmAt = 300; a.home.alarmRinging = false; a.askNet(true); a.netTime(2027, 3, 14, 310); CHECK(a.home.alarmRinging);
      at(2027, 3, 14, 250); a.home.alarmRinging = false; a.askNet(); a.netTime(2027, 3, 14, 310); CHECK(!a.home.alarmRinging); w.alarmOn = 0; a.wish = App::W_NONE;
      // At power-up: while it asks, B does its normal job. If no time comes, B may set the clock for another 20 seconds.
      p.gone = HOME; p.sick = p.poop = 0; p.hunger = p.happy = 4; a.dirty = true; keep(a); static App b; boot(b); b.hasNet = b.netSaved = true; CHECK(b.canFixTime()); b.askNet(); b.wish = App::W_NONE; b.net = App::N_JOINING; CHECK(!b.canFixTime()); b.update(none, 25000); b.net = App::N_FAR; b.netMissed(25000); CHECK(b.canFixTime()); b.update(none, 44000); CHECK(b.canFixTime()); b.update(none, 45001); CHECK(!b.canFixTime());
      // The time arrives while the clock is being set by hand.
      boot(b); b.update(B, t += 100); CHECK(b.mode == App::SET_CLOCK); b.netTime(2027, 6, 1, 500); CHECK(b.mode == App::MAIN && b.core.p.clock == 500 && !b.canFixTime()); }
    puts("3000 power cuts: same pet, same clock"); }

#include "test_family.h"
  // Rubbish from the radio must be refused.
  App a; a.begin(false, true, 3); visit::Hello good; a.portrait(good); visit::seal(good); visit::Hello out; uint8_t buf[256];
  for (int i = 0; i < 200000; i++) { int n = rand() % 251; for (int j = 0; j < n; j++) buf[j] = rand(); CHECK(!visit::open(buf, n, out)); }
  for (unsigned i = 0; i < sizeof good * 8; i++) { memcpy(buf, &good, sizeof good); buf[i / 8] ^= 1 << (i % 8); CHECK(!visit::open(buf, sizeof good, out)); }
  CHECK(!visit::open((uint8_t*)&good, sizeof good - 1, out));
  // A creature that does not exist, one of the wrong kind, or a young one that wants an egg.
  int let = 0; for (int i = 0; i < 1024; i++) { visit::Hello h = good; h.form = i; h.kind = i >> 8 & 1; h.court = i >> 9; visit::seal(h); bool in = visit::open((uint8_t*)&h, sizeof h, out), packet = h.form >= critter::PARCEL && h.form <= critter::GLITCH; let += in;
    CHECK(!in || (h.form < critter::FORM_COUNT && packet == (h.kind == 1) && (!h.court || (h.kind ? h.form >= critter::SENTRY && h.form < critter::GLITCH : critter::adultIndex(h.form) >= 0)))); }
  CHECK(let == critter::FORM_COUNT + critter::ADULTS + 6);
  printf("%ld checks, %ld failed\n", checks, bad);
  return bad != 0;
}
