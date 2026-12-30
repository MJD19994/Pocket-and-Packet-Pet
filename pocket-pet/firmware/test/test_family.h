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
      critter::Partner p, q; p.kind = rand() & 1; p.form = p.kind ? critter::SENTRY + rand() % 6 : critter::FIRST_ADULT + rand() % 8; p.g.coat = rand() % critter::COATS; p.g.tail = rand() % critter::TAILS; p.g.cheek = rand() % critter::CHEEKS; p.g.brow = rand() % critter::BROWS;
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
    a.update(C, t += 100); visitMenu(a); CHECK(a.mode == App::TYPING); char mine[8]; a.code(mine); type(a, mine); CHECK(a.mode == App::TYPING && !p.hasMate);   // its own code
    for (int i = 0; i < 6; i++) a.update(C, t += 100); CHECK(a.typing.n == 0); type(a, s); CHECK(a.mode == App::MET && a.family && p.hasMate && p.mateForm == critter::KITTLE && p.mate.coat == 4);
    CHECK(!a.core.canCourt());
    // Waved off by its owner: the egg hatches and knows both parents, and the family tree does too.
    a.mode = App::FAMILY; CHECK(a.core.canLeave()); a.update(B, t += 100); CHECK(a.mode == App::WAVE_OFF); a.update(C, t += 100); CHECK(a.mode == App::FAMILY && a.core.alive()); a.update(B, t += 100); a.update(B, t += 100);
    CHECK(a.mode == App::LEFT_HOME && !a.core.alive() && a.home.w.tree[0].hasMate && a.home.w.tree[0].mateForm == critter::KITTLE && a.home.w.tree[0].form == critter::LOPPER);
    a.update(B, t += 3000); a.update(B, t += 3000); CHECK(a.core.alive() && p.stage == S_EGG && p.generation == 2 && !p.hasMate);
    // One wants an egg, the other only says hello.
    f.courting = false; for (int side = 0; side < 2; side++) { a = App(); a.begin(false, true, 8); p.stage = S_ADULT; p.form = critter::TUSKER; p.age = 6 * 1440; p.tCourt = 9999; p.hunger = p.happy = 4; p.sick = p.asleep = 0; a.courting = side == 0; a.wantVisit = true; a.mode = App::VISIT; f.core.p.age = 6 * 1440; f.core.p.tCourt = 9999; f.core.p.hunger = f.core.p.happy = 4; f.core.p.asleep = f.core.p.sick = 0; f.courting = side == 1; visit::Hello h; f.portrait(h); CHECK(h.court == side); a.met(h); CHECK(!p.hasMate && a.lonely == (side == 0) && a.hopeful == (side == 1)); }
    // A Packet Pet gives an egg too. The child stays a Pocket Pet, and all of them have the antennas.
    for (int i = 0; i < 300; i++) { Core c; c.hatchNew(i + 1, 600); c.p.stage = S_ADULT; c.p.form = critter::LOPPER; critter::Partner m; m.kind = 1; m.form = critter::SENTRY; m.g.coat = 3; c.court(m); c.leave(); c.hatchNew(i + 7, 600); CHECK(c.p.g.keep == critter::AERIALS && c.p.g.coat < critter::COATS && c.p.g.tail < critter::TAILS); c.p.stage = S_ADULT; c.p.form = critter::KITTLE; m.kind = 0; m.form = critter::TUSKER; c.court(m); c.leave(); c.hatchNew(i, 600); CHECK(c.p.generation == 3); }
    // A pet from v0.3.0, saved by that version: same pet, same home.
    static const char OLD[] = "3254455002040b030204000000000001010000000000050001000000d0020000c0210000130027005b0100000000000000003c0000000000030000010604030201070309000000006900000000000000c5063dc8bb809503314f575001004101eb0701030200000000000400020000000100010000000000a4010000000000000000000000000000000000000000050007000000000000000c1c4400000000000300000000000000000000000000000000000000000000000705020f00000000000000000000000000000000000000004f9e53fbd59b55da"; Pet q; world::World ow; CHECK(backup::read(OLD, q, ow));
    CHECK(valid(q) && world::valid(ow) && q.form == critter::KITTLE && q.generation == 1 && q.g.coat == 3 && q.g.brow == 1 && !q.g.keep && !q.g.ears && q.clock == 720 && q.skill[2] == 105 && q.favourite == 7 && q.hasMate && q.mateForm == critter::PIPWING && q.mateKind == 0 && q.mate.coat == 6 && q.mate.tail == 4 && q.mate.brow == 2);
    CHECK(ow.coins == 321 && ow.year == 2027 && ow.month == 1 && ow.day == 3 && ow.tree[0].form == critter::TUSKER && ow.tree[0].days == 15 && ow.tree[0].g.coat == 5 && ow.tree[0].g.tail == 2 && !ow.tree[0].hasMate && ow.seen & 4);
    static char again[backup::TEXT + 1]; backup::write(q, ow, again); Pet q2; world::World ow2; CHECK(backup::read(again, q2, ow2) && !memcmp(&q, &q2, sizeof q) && !memcmp(&ow, &ow2, sizeof ow));
    char broken[sizeof OLD]; for (unsigned i = 0; i + 1 < sizeof OLD; i++) { strcpy(broken, OLD); broken[i] = broken[i] == 'A' ? 'B' : 'A'; Pet r; world::World rw; if (backup::read(broken, r, rw)) CHECK(valid(r) && world::valid(rw)); }
    puts("families: meetings, egg codes, nest, old saves");
  }
