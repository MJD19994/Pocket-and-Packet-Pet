// Part of test_core.cpp: two pets that meet, egg codes, the egg in the nest and saves from before all that.
  {
    // Two pets that say hello twice a second. Both take part, or neither does, however many messages get lost.
    int both = 0, none = 0, one = 0;
    for (int run = 0; run < 4000; run++) {
      static App a, b; a = App(); b = App(); a.begin(false, true, run + 1); b.begin(false, true, run + 9000);
      visit::Hello pa, pb; a.portrait(pa); b.portrait(pb); visit::Meeting m[2]; m[0].begin(pa, 100 + run); m[1].begin(pb, 90000 + run);
      int lose = run % 4 * 20; bool met[2] = {false, false}, away[2] = {false, false}; int start = rand() % 3000;                      // one starts later, and may give up at any moment
      for (int t = 0; t < 30000; t += 50) for (int i = 0; i < 2; i++) {
        if (i && t < start) continue; if (away[i]) continue; if (met[i] && m[i].over(t)) { away[i] = true; continue; }
        if ((t + i * 100) % 200) continue; visit::Hello out = m[i].say(), in; int j = 1 - i; if ((j && t < start) || rand() % 100 < lose || away[j]) continue;
        CHECK(visit::open((uint8_t*)&out, sizeof out, in)); if (m[j].hear(in, t)) { CHECK(!met[j]); met[j] = true; m[j].met(); }
      }
      (met[0] && met[1] ? both : met[0] || met[1] ? one : none)++;
    }
    CHECK(both > 3950 && one <= 8); printf("4000 meetings with up to 60%% of the messages lost: %d met, %d missed, %d one-sided\n", both, none, one);
    // Three in a room: nobody may think they met a pet that met somebody else.
    for (int run = 0; run < 2000; run++) {
      static App a; a = App(); a.begin(false, true, run + 1); visit::Hello p; a.portrait(p); visit::Meeting m[3]; for (int i = 0; i < 3; i++) m[i].begin(p, 1000 + run * 3 + i); int with[3] = {-1, -1, -1}; bool away[3] = {};
      for (int t = 0; t < 30000; t += 50) for (int i = 0; i < 3; i++) {
        if (with[i] >= 0 && m[i].over(t)) away[i] = true; if (away[i] || (t + i * 50) % 200) continue; visit::Hello out = m[i].say(), in; if (!visit::open((uint8_t*)&out, sizeof out, in)) { CHECK(false); continue; }
        for (int j = 0; j < 3; j++) if (j != i && !away[j] && rand() % 10 && m[j].hear(in, t)) { with[j] = i; m[j].met(); }
      }
      int n = 0; for (int i = 0; i < 3; i++) if (with[i] >= 0) { n++; CHECK(with[with[i]] == i || with[with[i]] < 0); } CHECK(n >= 1 && n <= 2);
    }
    // Egg codes: every pet can be written and read back, and a typing mistake is noticed.
    int slipped = 0, tried = 0; char s[8], w[8];
    for (int i = 0; i < 200000; i++) {
      critter::Partner p, q; p.kind = rand() & 1; p.form = p.kind ? critter::SENTRY + rand() % 6 : critter::adult(rand() % critter::ADULTS); if (!p.kind) { p.g.ears = rand() % critter::EARS; p.g.horns = rand() % critter::HORNS; p.g.wings = rand() % critter::WINGS; p.g.hue = rand() % critter::HUES; p.g.keep = rand() % critter::KEEPSAKES; } p.g.coat = rand() % critter::COATS; p.g.tail = rand() % critter::TAILS; p.g.cheek = rand() % critter::CHEEKS; p.g.brow = rand() % critter::BROWS;
      egg::write(p, s); CHECK(strlen(s) == 6 && egg::read(s, q) && q.kind == p.kind && q.form == p.form && !memcmp(&q.g, &p.g, sizeof p.g));
      strcpy(w, s); int at = rand() % 6; do w[at] = egg::ABC[rand() % 32]; while (w[at] == s[at]); tried++; if (egg::read(w, q)) { slipped++; CHECK(q.form < critter::FORM_COUNT); }
      strcpy(w, s); int k = rand() % 5; if (w[k] != w[k + 1]) { char c = w[k]; w[k] = w[k + 1]; w[k + 1] = c; tried++; slipped += egg::read(w, q); }
    }
    CHECK(slipped < tried / 25); printf("egg codes: %d of %d typing mistakes would give another pet\n", slipped, tried);
    // A code typed with three buttons, all the way from the home screen to the nest.
    Keys A, B, C; A.a = B.b = C.c = true; uint32_t t = 1000; static App a, f; f = App(); f.begin(false, true, 5); f.core.p.stage = S_ADULT; f.core.p.form = critter::KITTLE; f.core.p.g.coat = 4; f.code(s);
    auto type = [&](App& a, const char* code) { for (int i = 0; i < 6; i++) { int at = strchr(egg::ABC, code[i]) - egg::ABC; while (a.typing.row != at / 8) a.update(A, t += 100); a.update(B, t += 100); while (a.typing.col != at % 8) a.update(A, t += 100); a.update(B, t += 100); } };
    auto visitMenu = [&](App& a) { a.mode = App::MAIN; a.sel = 7; a.update(B, t += 100); CHECK(a.mode == App::VISIT_MENU); a.update(A, t += 100); a.update(A, t += 100); a.update(B, t += 100); CHECK(a.mode == App::CODE); a.update(B, t += 100); };
    a = App(); a.begin(false, true, 8); a.core.p.stage = S_CHILD; a.core.p.form = critter::NUBBIN; visitMenu(a); CHECK(a.mode == App::CODE && !a.hasCode());                                        // too young
    Pet& p = a.core.p; p.stage = S_ADULT; p.form = critter::LOPPER; p.age = 6 * 1440; p.asleep = p.sick = 0; p.hunger = p.happy = 4; p.g.tail = 2; a.core.p.tCourt = 9999;
    a.update(C, t += 100); visitMenu(a); CHECK(a.mode == App::TYPING); type(a, "AAAAAA"); CHECK(a.mode == App::TYPING && !p.hasMate);   // no pet has this code
    for (int i = 0; i < 6; i++) a.update(C, t += 100); CHECK(a.typing.n == 0); type(a, s); CHECK(a.mode == App::MET && a.family && p.hasMate && p.mateForm == critter::KITTLE && p.mate.coat == 4);
    CHECK(!a.core.canCourt());
    // Waved off by its owner: the egg hatches and knows both parents, and the family tree does too.
    a.mode = App::FAMILY; CHECK(a.core.canLeave()); a.update(B, t += 100); CHECK(a.mode == App::WAVE_OFF); a.update(C, t += 100); CHECK(a.mode == App::FAMILY && a.core.alive()); a.update(B, t += 100); a.update(B, t += 100);
    CHECK(a.mode == App::LEFT_HOME && !a.core.alive() && a.home.w.tree[0].hasMate && a.home.w.tree[0].mateForm == critter::KITTLE && a.home.w.tree[0].form == critter::LOPPER);
    a.update(B, t += 3000); a.update(B, t += 3000); CHECK(a.core.alive() && p.stage == S_EGG && p.generation == 2 && !p.hasMate);
    // One wants an egg, the other only says hello.
    f.courting = false; for (int side = 0; side < 2; side++) { a = App(); a.begin(false, true, 8); p.stage = S_ADULT; p.form = critter::TUSKER; p.age = 6 * 1440; p.tCourt = 9999; p.hunger = p.happy = 4; p.sick = p.asleep = 0; a.courting = side == 0; a.wantVisit = true; a.mode = App::VISIT; f.core.p.age = 6 * 1440; f.core.p.tCourt = 9999; f.core.p.hunger = f.core.p.happy = 4; f.core.p.asleep = f.core.p.sick = 0; f.courting = side == 1; visit::Hello h; f.portrait(h); CHECK(h.court == side); a.met(h); CHECK(!p.hasMate && a.lonely == (side == 0) && a.hopeful == (side == 1)); }
    // A friend's pet that looks just the same has the same code, and it works.
    { static App b; b = App(); b.begin(false, true, 8); Pet& q = b.core.p; q.stage = S_ADULT; q.form = critter::KITTLE; q.age = 6 * 1440; q.tCourt = 9999; q.hunger = q.happy = 4; q.sick = q.asleep = 0; char mine[8]; b.code(mine); visitMenu(b); type(b, mine); CHECK(b.mode == App::MET && q.hasMate && q.mateForm == critter::KITTLE); }
    // Bedtime in the middle of a visit: both were promised an egg, so both get one. An offer from an earlier visit does not count.
    { static App b[2]; visit::Hello h[2]; for (App& x : b) { x = App(); x.begin(false, true, 8); Pet& q = x.core.p; q.stage = S_ADULT; q.form = critter::KITTLE; q.age = 6 * 1440; q.tCourt = 9999; q.hunger = q.happy = 4; q.sick = q.asleep = 0; x.courting = x.wantVisit = true; x.mode = App::VISIT; }
      for (int i = 0; i < 2; i++) { b[i].portrait(h[i]); CHECK(h[i].court); } b[0].core.p.asleep = 1; b[0].met(h[1]); b[1].met(h[0]); CHECK(b[0].core.p.hasMate && b[1].core.p.hasMate);
      App& x = b[0]; x.core.p.hasMate = x.core.p.asleep = 0; x.core.p.tCourt = 9999; x.courting = false; x.wantVisit = true; x.mode = App::VISIT; x.portrait(h[0]); x.met(h[1]); CHECK(!x.core.p.hasMate && x.hopeful); }
    // The coat and tail of a Packet Pet are handed down like any other. It has no ears or horns, and takes none away.
    { int coat = 0, tail = 0, ears = 0; for (int i = 0; i < 2000; i++) { Core c; c.hatchNew(i + 1, 600); c.p.stage = S_ADULT; c.p.form = critter::LOPPER; c.p.g = {}; c.p.g.coat = 1; c.p.g.tail = 1; c.p.g.ears = 2; critter::Partner m; m.kind = 1; m.form = critter::SENTRY; m.g.coat = 4; m.g.tail = 3; c.court(m); c.leave(); c.hatchNew(i + 7, 600); coat += c.p.g.coat == 4; tail += c.p.g.tail == 3; ears += c.p.g.ears == 2; }
      printf("from a Packet Pet: its coat %d%%, its tail %d%%, and the other one's ears %d%%\n", coat / 20, tail / 20, ears / 20); CHECK(coat > 800 && coat < 1200 && tail > 800 && tail < 1200 && ears > 1700); }
    // A Packet Pet gives an egg too. The child stays a Pocket Pet, and all of them have the antennas.
    for (int i = 0; i < 300; i++) { Core c; c.hatchNew(i + 1, 600); c.p.stage = S_ADULT; c.p.form = critter::LOPPER; critter::Partner m; m.kind = 1; m.form = critter::SENTRY; m.g.coat = 3; c.court(m); c.leave(); c.hatchNew(i + 7, 600); CHECK(c.p.g.keep == critter::AERIALS && c.p.g.coat < critter::COATS && c.p.g.tail < critter::TAILS); c.p.stage = S_ADULT; c.p.form = critter::KITTLE; m.kind = 0; m.form = critter::TUSKER; c.court(m); c.leave(); c.hatchNew(i, 600); CHECK(c.p.generation == 3); }
    // A pet from v0.3.0, saved by that version: same pet, same home.
    static const char OLD[] = "3254455002040b030204000000000001010000000000050001000000d0020000c0210000130027005b0100000000000000003c0000000000030000010604030201070309000000006900000000000000c5063dc8bb809503314f575001004101eb0701030200000000000400020000000100010000000000a4010000000000000000000000000000000000000000050007000000000000000c1c4400000000000300000000000000000000000000000000000000000000000705020f00000000000000000000000000000000000000004f9e53fbd59b55da"; Pet q; world::World ow; CHECK(backup::read(OLD, q, ow));
    CHECK(valid(q) && world::valid(ow) && q.form == critter::KITTLE && q.generation == 1 && q.g.coat == 3 && q.g.brow == 1 && !q.g.keep && !q.g.ears && q.clock == 720 && q.skill[2] == 105 && q.favourite == 7 && q.hasMate && q.mateForm == critter::PIPWING && q.mateKind == 0 && q.mate.coat == 6 && q.mate.tail == 4 && q.mate.brow == 2);
    CHECK(ow.coins == 321 && ow.year == 2027 && ow.month == 1 && ow.day == 3 && ow.tree[0].form == critter::TUSKER && ow.tree[0].days == 15 && ow.tree[0].g.coat == 5 && ow.tree[0].g.tail == 2 && !ow.tree[0].hasMate && ow.seen & 4);
    static char again[backup::TEXT + 1]; backup::write(q, ow, again); Pet q2; world::World ow2; CHECK(backup::read(again, q2, ow2) && !memcmp(&q, &q2, sizeof q) && !memcmp(&ow, &ow2, sizeof ow));
    char broken[sizeof OLD]; for (unsigned i = 0; i + 1 < sizeof OLD; i++) { strcpy(broken, OLD); broken[i] = broken[i] == 'A' ? 'B' : 'A'; Pet r; world::World rw; if (backup::read(broken, r, rw)) CHECK(valid(r) && world::valid(rw)); }
    // The four kinds that only a pair can have: always when raised like a parent, one time in three when not, never from anyone else.
    using namespace critter; for (int i = 0; i < HYBRIDS; i++) { uint8_t x = PARENTS[i][0], y = PARENTS[i][1], z = FIRST_HYBRID + i; CHECK(hybridOf(x, y) == z && hybridOf(y, x) == z && hybridOf(z, z) == z && !hybridOf(x, x) && !hybridOf(x, z) && !hybridOf(0, 0) && adult(adultIndex(z)) == z); }
    CHECK(!hybridOf(FERNLING, PIPWING) && !hybridOf(SENTRY, SCOUT));
    // Raised for a hobby, in a home with those parents. less: how much practice it gets.
    auto raise = [&](uint32_t seed, uint8_t pa, uint8_t pb, Skill hobby, int each) {
      Core c; c.hatchNew(seed + 1, 540); c.p.stage = S_ADULT; c.p.form = pa; Partner m; m.form = pb; c.p.relaxed = 1; c.court(m); c.leave(); c.hatchNew(seed + 90000, 540); c.p.relaxed = 1;
      for (int m = 1; m < 6 * 1440 && c.p.stage != S_ADULT; m++) { c.minute(); if (m % 60 == 0) { while (c.p.sick && c.canAct()) c.medicine(); while (c.p.hunger < 4 && c.meal() == OK) {} if (c.p.happy < 3) c.played(true); c.clean(); if (c.p.asleep) c.light(false); if (m % 240 == 0) c.practise(hobby, each); } if (c.call() == FUSS) c.teach(); }
      return c.p.form; };
    int same = 0, other = 0, stray = 0; for (int i = 0; i < 300; i++) { same += raise(i, PIPWING, MOSSBACK, FIT, 3) == NESTBACK; other += raise(i, PIPWING, MOSSBACK, SOCIAL, 3) == NESTBACK; stray += raise(i, KITTLE, PIPWING, SOCIAL, 3) >= FIRST_HYBRID; }
    printf("a Nestback from Pipwing and Mossback: %d of 300 raised like a parent, %d of 300 raised otherwise\n", same, other); CHECK(same == 300 && other > 70 && other < 130 && stray == 0);
    int with = 0, without = 0; for (int i = 0; i < 100; i++) { with += raise(i, SOOTLE, SOOTLE, OWL, 1) == SOOTLE; without += raise(i, LOPPER, LOPPER, OWL, 1) == SOOTLE; }
    printf("with little practice, Sootle's young become Sootles %d of 100 times, a Lopper's %d\n", with, without); CHECK(with > without + 30);
    // New traits come from parents, now and then by surprise, and rarely from nowhere.
    int horned = 0, wild = 0, bat = 0; for (int i = 0; i < 4000; i++) { Core c; c.hatchNew(i + 1, 600); wild += c.p.g.horns > 0; CHECK(critter::known(c.p.g)); c.p.stage = S_ADULT; c.p.form = TUSKER; c.p.g.horns = 2; c.p.g.wings = 2; c.p.g.hue = 0; Partner m; m.form = KITTLE; m.g.horns = 2; c.court(m); c.leave(); c.hatchNew(i + 7, 600); horned += c.p.g.horns == 2; bat += c.p.g.wings == 2; CHECK(critter::known(c.p.g)); }
    printf("horns: %.0f%% of strays, %.0f%% when both parents have them; wings of one parent %.0f%%\n", wild / 40.0, horned / 40.0, bat / 40.0); CHECK(wild > 400 && wild < 1000 && horned > 3500 && bat > 1600 && bat < 2200);
    // The album counts twelve, and the badge for all eight does not count the new kinds.
    { static App a; a = App(); a.begin(false, true, 3); a.home.w.badges = 0; for (int i = 0; i < 7; i++) a.home.grew(adult(i)); for (int i = 0; i < HYBRIDS; i++) a.home.grew(FIRST_HYBRID + i); CHECK(!(a.home.w.badges >> world::B_ALBUM8 & 1) && a.home.w.badges >> world::B_HYBRID & 1 && a.home.count(a.home.w.seen) == 11); a.home.grew(SOOTLE); CHECK(a.home.w.badges >> world::B_ALBUM8 & 1); }
    // The films play once, wait until they can be seen, give way to a button, and change nothing about the pet.
    for (int kind = App::M_HATCH; kind <= App::M_MEET; kind++) for (int skip = 0; skip < 2; skip++) {
      static App a; a = App(); a.begin(false, true, 3); a.core.p.stage = S_ADULT; a.core.p.form = LOPPET; a.lastForm = LOPPET; a.grewFrom = SPROUT; a.core.p.asleep = a.core.p.dark = 0; static Canvas c; a.mode = kind == App::M_LEAVE ? App::LEFT_HOME : kind == App::M_MEET ? App::MET : App::MAIN; int mode = a.mode;
      a.portrait(a.guest); uint32_t t = 100000; a.now_ = a.t0 = t; a.play((App::Moment)kind); Pet was = a.core.p; for (int i = 0; i < 200; i++) a.update(Keys(), t += 30); if (mode == App::MAIN) CHECK(a.momentFits() && !a.showing()); a.mode = (App::Mode)mode; a.play((App::Moment)kind); a.t0 = t;
      a.draw(c, 1); CHECK(a.showing() && a.fast()); if (skip) { a.update(Keys(), t += 500); CHECK(a.showing()); a.update(B, t += 30); } else for (int i = 0; i < 160; i++) { a.update(Keys(), t += 30); a.draw(c, t / 500); }
      CHECK(!a.showing() && a.moment == App::M_NONE && a.mode == mode && a.core.p.form == was.form && a.core.p.hunger == was.hunger && a.sel == 8);
    }
    // Every grown Pocket Pet has an act of its own, and it stays inside its picture.
    for (int i = 0; i < ADULTS; i++) { Grid still, seen; Look l; draw(still, adult(i), IDLE, 0, l); int moved = 0; for (int s = 1; s <= MOVES; s++) { Grid g; l.move = s; draw(g, adult(i), moveMood(adult(i), (s - 1) / 15.0f), 0, l); float x, y; critter::stray(adult(i), (s - 1) / 15.0f, x, y); if (memcmp(g.p, still.p, sizeof g.p) || x || y) moved++; CHECK(fabsf(x) < 8 && fabsf(y) < 8); } CHECK(moved > 6); }
    // Every trait at once still leaves room for the pet itself.
    for (int i = 0; i < ADULTS; i++) for (int e = 0; e < 64; e++) for (int tl = 0; tl < TAILS; tl++) for (int s = 0; s <= MOVES; s += 4) { Look l; l.g.tail = tl; l.g.ears = e & 3; l.g.horns = e >> 2 & 3; l.g.wings = e >> 4; l.g.keep = AERIALS; l.move = s; Grid g; draw(g, adult(i), IDLE, 0, l); int body = 0; for (int y = 18; y < 34; y++) body += g.p[y][16] != 0; CHECK(body >= 11); }
    puts("families: meetings, egg codes, nest, old saves, new kinds, traits, films, acts");
  }
