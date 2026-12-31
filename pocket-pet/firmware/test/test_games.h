// The games by yourself: a careful player and a careless one play every game at every level, on the real buttons.
#pragma once
struct Player {
  App a; uint32_t now = 1000; int lag;                                   // lag: how late it presses, in ms
  uint32_t dueAt = 0; uint8_t seen[16]; int notes = 0; uint8_t heard[12];
  Player(uint32_t seed, int lag_) : lag(lag_) { a.begin(false, true, seed); pet::Pet& p = a.core.p; p.stage = pet::S_ADULT; p.form = critter::FERNLING; a.lastForm = p.form; p.hunger = p.happy = 4; p.clock = 12 * 60; memset(seen, 255, sizeof seen); }
  void step(char k = 0, int ms = 20) { Keys q; q.a = k == 'a'; q.b = k == 'b'; q.c = k == 'c'; now += ms; a.tune = App::T_NONE; a.update(q, now); }
  char play(int g) {                                                     // which button, or 0
    auto soon = [&](bool want, char k) -> char { if (!want) { dueAt = 0; return 0; } if (!dueAt) dueAt = now + lag; if (now < dueAt) return 0; dueAt = 0; return k; };
    switch (g) {
      case solo::GUESS: { if (a.step) return 0; int e = a.glancing(); if (e >= 0) heard[0] = e; return now - a.t0 > 600 + 3000 ? heard[0] ? 'b' : 'a' : 0; }
      case solo::HOP: { float in = (a.ox - 42) / a.speed; return a.hy == 0 && a.ox > 24 && in < 0.10f + lag / 4000.0f ? 'b' : 0; }
      case solo::CATCH: { int i = a.fy[0] > a.fy[1] ? 0 : 1, to = (int)a.fx[i]; if (a.kind[i]) to = a.lane != to ? a.lane : to ? to - 1 : 1; return soon(a.lane != to, a.lane > to ? 'a' : 'b'); }
      case solo::ECHO: return a.step && now - a.t0 > 200 ? "abc"[a.song[a.songAt]] : 0;
      case solo::STOP: if (a.step) { dueAt = 0; return 0; } if (!dueAt) dueAt = 53 + a.core.rnd(8 + lag / 20); return a.barX >= dueAt ? 'b' : 0;
      case solo::HILO: return a.step ? 0 : a.card >= 5 ? 'a' : 'b';
      case solo::FISHING: { auto& f = a.solo_.fishing; if (f.step == solo::Fishing::CAST) return 'b'; return soon(f.step == solo::Fishing::BITE, 'b'); }
      case solo::PANCAKES: { auto& p = a.solo_.pancakes; float to = p.left[0] + (int)(a.core.rnd(5)) - 2.0f; return !p.missed && (p.right ? p.x >= to : p.x <= to) && fabsf(p.x - to) < 4 ? 'b' : 0; }
      default: {
        auto& p = a.solo_.pairs; if (p.showing) { seen[p.first] = p.card[p.first]; seen[p.second] = p.card[p.second]; return 0; }
        int to = -1, n = p.cards(); if (p.first != 255) { seen[p.first] = p.card[p.first]; for (int i = 0; i < n; i++) if (!p.up(i) && seen[i] == seen[p.first]) to = i; }
        else for (int i = 0; i < n; i++) for (int j = 0; j < i; j++) if (!p.up(i) && !p.up(j) && seen[i] != 255 && seen[i] == seen[j]) to = j;
        for (int i = 0; i < n && to < 0; i++) if (!p.up(i) && seen[i] == 255) to = i;
        for (int i = 0; i < n && to < 0; i++) if (!p.up(i)) to = i;
        return p.row != to / 4 ? 'c' : p.col != to % 4 ? 'a' : 'b';
      }
    }
  }
  bool game(int g, int level) {
    a.core.p.hunger = 4; a.core.p.sick = 0; a.home.w.stars = 0xFFFFFFFF >> (32 - solo::GAMES * 2); a.mode = App::MAIN; a.ready(g); a.item = level; int wins = a.home.w.games; memset(seen, 255, sizeof seen); step('b'); CHECK(a.mode == App::GUESS + g && a.level == level);
    for (int i = 0; i < 20000 && a.mode != App::SCENE; i++) step(play(g));
    CHECK(a.mode == App::SCENE && a.home.w.games == wins + 1); bool ok = a.what == App::SC_HAPPY; CHECK(ok || a.what == App::SC_LOST); CHECK(a.won == (ok ? 6 + 2 * level : 2));
    for (int i = 0; i < 200 && a.mode == App::SCENE; i++) step(); CHECK(a.mode == App::READY && a.game == g); return ok;
  }
};
static void testGames() {
  for (int g = 0; g < solo::GAMES; g++) {
    printf("%-14s", solo::CARD[g].name); for (int l = 0; l < solo::LEVELS; l++) { int good = 0, poor = 0; for (int i = 1; i <= 40; i++) { static Player* p; p = new Player(i * 977 + l, 230); good += p->game(g, l); delete p; p = new Player(i * 977 + l, 700); poor += p->game(g, l); delete p; }
      printf("  level %d: %3d%% / %3d%%", l + 1, good * 100 / 40, poor * 100 / 40); CHECK(good >= (g == solo::HILO ? 3 : g == solo::STOP ? 16 : 24)); }
    puts("   (careful / slow player)");
  }
  { // Levels open one by one, a star is never lost, and wins from before there were levels count as level 1.
    App a; a.begin(false, true, 3); world::Keeper& k = a.home; for (int g = 0; g < solo::GAMES; g++) { CHECK(k.levels(g) == 1); k.played(g, false, 0); CHECK(k.stars(g) == 0); for (int l = 0; l < 3; l++) { k.played(g, true, l); CHECK(k.stars(g) == l + 1); } k.played(g, true, 0); CHECK(k.stars(g) == 3 && k.levels(g) == 3); }
    CHECK(k.w.badges >> world::B_STARS & 1); CHECK(k.w.badges >> world::B_ALLGAMES & 1);
    App b; b.core.p = a.core.p; b.home.w = a.home.w; b.home.w.stars = 0; b.home.w.wonMask = 0x15; b.begin(true, true, 1); for (int g = 0; g < solo::GAMES; g++) CHECK(b.home.stars(g) == (g < 5 && g % 2 == 0));
    a.restore(b.core.p, b.home.w); CHECK(a.home.w.stars == b.home.w.stars); }
  { // Every fish can be caught somewhere, the shy ones only when the book says so, and a full book earns its badge once.
    App a; a.begin(false, true, 9); auto rnd = [&](uint32_t n) { return a.core.rnd(n); }; int n[3][2][solo::FISH + 1] = {{{0}}};
    for (int l = 0; l < 3; l++) for (int e = 0; e < 2; e++) for (int i = 0; i < 20000; i++) n[l][e][solo::Fishing::pick(l, e ? 19 : 9, rnd)]++;
    for (int f = 0; f <= solo::FISH; f++) CHECK(n[2][0][f] + n[2][1][f] > 0);
    CHECK(!n[0][0][5] && n[0][1][5]); CHECK(!n[0][1][4] && n[0][0][4]); CHECK(!n[0][0][6] && n[1][0][6]); CHECK(!n[1][1][7] && !n[2][0][7] && n[2][1][7]);
    for (int f = 0; f < solo::FISH; f++) { CHECK(a.home.caught(f)); CHECK(!a.home.caught(f)); } CHECK(!a.home.caught(solo::BOOT)); CHECK(a.home.w.badges >> world::B_FISH & 1); }
  { // Pressing on a nibble, or too late, loses the fish.
    solo::Fishing f; uint32_t r = 5; auto rnd = [&](uint32_t n) { r = r * 1103515245 + 12345; return (r >> 8) % n; };
    for (int l = 0; l < 3; l++) for (int i = 0; i < 300; i++) { uint32_t t = 1000; f.start(l, t); f.play(true, t, 12, rnd); CHECK(f.tugs <= 3); for (int k = 0; k < f.tugs; k++) CHECK((int32_t)(f.biteAt - f.tug[k]) > 500); if (i & 1) { f.play(true, f.biteAt - 1, 12, rnd); CHECK(f.step == f.SHOW && f.end == f.EARLY && !f.wins); } else { f.play(false, f.biteAt, 12, rnd); f.play(false, f.biteAt + f.window(l) + 1, 12, rnd); CHECK(f.end == f.LATE && !f.wins); } } }
  { // Pairs: each picture is there exactly twice, and the way out works.
    solo::Pairs p; uint32_t r = 5; auto rnd = [&](uint32_t n) { r = r * 1103515245 + 12345; return (r >> 8) % n; };
    for (int i = 0; i < 300; i++) { p.start(i % 3, rnd); int n[8] = {0}; for (int k = 0; k < p.cards(); k++) n[p.card[k]]++; int two = 0; for (int v : n) { CHECK(v == 0 || v == 2); two += v == 2; } CHECK(two == p.pairs); for (int k = 0; k < p.rows(); k++) p.play(false, false, true, 0); CHECK(p.onExit()); p.play(true, false, false, 0); p.play(false, true, false, 0); CHECK(p.leave); } }
}
