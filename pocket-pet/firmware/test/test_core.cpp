// Runs whole pet lifetimes on a PC.  Build:  g++ -std=c++17 -O2 -I../src -I../../../shared test_core.cpp -o t && ./t
#include <cstdio>
#include <cstdlib>
#include "app.h"
#include "backup.h"
using namespace pet;
static long checks = 0, bad = 0;
#define CHECK(x) do { checks++; if (!(x)) { bad++; printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)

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
        if (c.canPlay() == OK && (c.p.happy < 3 || (hour >= 18 && taste == 3))) k.played(k.rnd(world::GAME_COUNT), k.rnd(3) > 0);
        if (c.canAct()) { k.walked(taste == 0 ? 600 : 200); for (int i = 0; i < world::PLOTS; i++) { k.harvest(i); if (!k.w.plot[i].crop && (taste == 1 || hour == 9)) { int s = k.rnd(world::CROP_COUNT); if (!k.w.seeds[s]) k.buySeed(s); k.plant(i, s); } k.water(i); } int f = k.rnd(world::FOOD_COUNT); if (k.w.pantry[f]) k.feed(f); }
        if (hour == 10 || hour == 14) k.focusLeft = 25;
        if (c.canCourt() && k.rnd(50) == 0) { c.court(c.wild(), critter::KITTLE); k.badge(world::B_EGG2); }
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

  // A child mashing buttons for weeks: nothing may crash, stick, or go out of range.
  srand(1); Canvas cv; const int MODES = App::LEFT_HOME + 1; long modes[MODES] = {0}, stuck = 0;
  for (int run = 0; run < 16; run++) {
    static App a; a = App(); a.begin(false, run & 1, run + 1); uint32_t now = 1000, nextMin = 61000; if (run > 8) { a.home.w.coins = 3000; a.home.w.alarmOn = 1; } int last = -1; long since = 0;
    for (long i = 0; i < 400000; i++) {
      now += a.fast() ? 30 : 500; Keys k; int r = rand() % 14; k.a = r == 0 || r > 9; k.b = r == 1 || r == 2; k.c = r == 3 && (run & 2 || rand() % 3 == 0);
      while ((int32_t)(now - nextMin) >= 0) { nextMin += 60000; for (int q = run % 3 ? 1 : 60; q--;) a.minute(); }
      a.update(k, now); modes[a.mode]++; if (a.mode != last) { last = a.mode; since = i; } if (i - since > 20000) { stuck++; since = i; }
      if (i % 25 == 0) { a.draw(cv, i); sane(a.core.p); a.home.w.sum = world::checksum(a.home.w); CHECK(world::valid(a.home.w)); a.core.p.sum = checksum(a.core.p); CHECK(valid(a.core.p)); }
      if (a.wantVisit && rand() % 200 == 0) { visit::Hello h; a.portrait(h); visit::seal(h); visit::Hello o; CHECK(visit::open((uint8_t*)&h, sizeof h, o)); a.met(o); }
      a.tune = App::T_NONE;
    }
  }
  CHECK(stuck == 0); for (int i = 0; i < MODES; i++) { if (!modes[i]) printf("mode %d never reached\n", i); CHECK(modes[i] > 0); }

  // Rubbish from the radio must be refused.
  App a; a.begin(false, true, 3); visit::Hello good; a.portrait(good); visit::seal(good); visit::Hello out; uint8_t buf[256];
  for (int i = 0; i < 200000; i++) { int n = rand() % 251; for (int j = 0; j < n; j++) buf[j] = rand(); CHECK(!visit::open(buf, n, out)); }
  for (unsigned i = 0; i < sizeof good * 8; i++) { memcpy(buf, &good, sizeof good); buf[i / 8] ^= 1 << (i % 8); CHECK(!visit::open(buf, sizeof good, out)); }
  CHECK(!visit::open((uint8_t*)&good, sizeof good - 1, out));
  printf("%ld checks, %ld failed\n", checks, bad);
  return bad != 0;
}
