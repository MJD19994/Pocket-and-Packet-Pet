// Draws the colour build's real screens on a PC as .ppm pictures.  Build:  g++ -std=c++17 -I../src -I../../../shared screens_colour.cpp -o s && ./s <folder>
#include <cstdio>
#include <string>
#define protected public
#include "colour_app.h"
static Paint c; static ColourApp a; static uint32_t now = 1000; static std::string dir; static int number = 0;
static void shot(const char* n, int tick = 1) {
  char f0[80]; snprintf(f0, 80, "/%02d_%s.ppm", ++number, n);
  a.draw(c, tick); FILE* f = fopen((dir + f0).c_str(), "wb"); fprintf(f, "P6\n320 170\n255\n"); static uint8_t row[Paint::W * 3];
  for (int y = 0; y < Paint::H; y++) { for (int x = 0; x < Paint::W; x++) { Rgb p = c.b[y][x]; row[x * 3] = (p >> 11) * 255 / 31; row[x * 3 + 1] = (p >> 5 & 63) * 255 / 63; row[x * 3 + 2] = (p & 31) * 255 / 31; } fwrite(row, 1, sizeof row, f); }
  fclose(f);
}
static void key(char k, int n = 1) { while (n--) { Keys q; q.a = k == 'a'; q.b = k == 'b'; q.c = k == 'c'; now += 100; a.update(q, now); } }
static void wait(int ms) { for (int i = 0; i < ms; i += 30) { now += 30; a.update(Keys(), now); } }
static void home() { for (int i = 0; i < 9 && a.mode != App::MAIN; i++) { key('c'); wait(400); } a.home.news = 255; key('a'); key('c'); }
static void menu(int i) { home(); key('b'); key('a', i); key('b'); }
static void place(int i) { home(); key('c'); key('a', i); key('b'); }
int main(int, char** v) {
  dir = v[1]; a.begin(false, false, 77); auto& p = a.core.p; auto& w = a.home.w; p.clock = 9 * 60 + 41; w.year = 2027; w.month = 4; w.day = 18; shot("clock"); key('c'); shot("date"); key('c'); shot("egg", 2);
  { ColourApp was = a; a.begin(true, false, 1); a.home.w.room = 1; shot("after_power_off", 2); a = was; }
  p.g = {1, 2, 1, 0}; w.hats = 0x1ff; w.rooms = 63; w.coins = 184; w.birthM = 4; w.birthD = 2; a.hasSteps = true; w.steps = 4210; a.batteryPct = 82;
  auto be = [&](int s, int f, int room = 0, int hat = 0) { p.stage = s; p.form = f; p.hunger = 3; p.happy = 3; p.manners = 2; p.weight = 24; p.age = 5 * 1440 + 200; w.room = room; w.hat = hat; };
  be(pet::S_BABY, critter::BLIP); shot("baby"); be(pet::S_CHILD, critter::NUBBIN, 1); shot("child", 4); be(pet::S_TEEN, critter::SPROUT, 2); shot("teen", 6);
  be(pet::S_ADULT, critter::FERNLING, 1, critter::BOW); home(); key('b'); shot("adult_menu");
  for (int i = 0; i < 8; i++) w.pantry[i] = 3 - i % 3;
  w.pantry[7] = 0; menu(0); key('a', 3); shot("feed"); p.favourite = 1; key('b'); wait(700); shot("eating"); wait(3000);
  menu(2); shot("games"); key('b'); shot("ready"); key('b'); wait(800); shot("game_which_way_glance"); key('b'); wait(900); shot("game_which_way"); wait(20000);
  auto game = [&](int g) { p.happy = 3; a.mode = App::GAMES; key('c'); menu(2); key('a', g); key('b'); key('b'); };
  game(1); wait(1050); key('b'); wait(220); shot("game_hop"); game(2); wait(1500); shot("game_catch"); game(3); wait(700); shot("game_echo"); game(4); wait(560); key('a'); shot("game_stop"); game(5); key('b'); shot("game_hilo");
  w.stars = 0x3 | 1 << 2 | 2 << 4 | 1 << 12; w.fish = 0x2B; w.pancakeBest = 21; w.hopBest = 9; a.mode = App::MAIN; home(); menu(2); key('a', 6); shot("games_stars"); key('b'); shot("ready_fishing"); key('a'); key('b'); shot("fish_cast");
  { auto& f = a.solo_.fishing; key('b'); f.tugs = 1; f.tug[0] = now + 600; f.biteAt = now + 1500; wait(700); shot("fish_nibble"); wait(900); shot("fish_bite"); key('b'); f.fish = 4; a.newFish = true; wait(700); shot("fish_caught"); f.fish = solo::BOOT; a.newFish = false; shot("fish_boot"); }
  game(7); { auto& q = a.solo_.pancakes; auto drop = [&](float off) { for (int i = 0; i < 900 && !(q.x - q.left[0] > off - 2 && q.x - q.left[0] < off + 2); i++) { now += 10; a.update(Keys(), now); } Keys b; b.b = true; now += 10; a.update(b, now); }; drop(5); drop(0); drop(-6); wait(200); shot("pancakes_chip"); wait(400); drop(0); wait(150); shot("pancakes_perfect"); for (int i = 0; i < 6; i++) drop(i % 3 - 1); wait(700); shot("pancakes_won"); }
  game(8); { auto& q = a.solo_.pairs; shot("pairs_start"); for (int i = 0; i < 2; i++) { int j = 1; while (q.card[j] != q.card[0]) j++; if (!i) q.open = 1 | 1 << j, q.found = 1; } q.row = 0; q.col = 1; if (q.open & 2) q.col = 2; key('b'); shot("pairs_one"); a.level = 2; a.startGame(8); q.open = 0; key('b'); key('c'); key('a'); key('b'); wait(200); shot("pairs_16"); wait(1500); key('c', 3); shot("pairs_exit"); }
  a.mode = App::MAIN; a.game = 6; a.level = 0; w.stars = 0; a.finish(true); wait(2200); shot("new_star"); a.mode = App::MAIN; w.fish = 0x2B; place(6); shot("fish_book"); key('a', 2); shot("fish_book_unknown"); key('a', 5); shot("fish_book_last"); w.month = 4; w.day = 18; w.coins = 184;
  a.mode = App::MAIN; home(); key('c'); shot("places"); key('b'); w.got[0] = 1; shot("today");
  w.plot[0] = {1, 0, 200, 300}; w.plot[1] = {3, 0, 500, 100}; w.plot[2] = {4, 0, 900, 0}; place(1); shot("garden"); place(2); key('a', 5); shot("shop"); place(3); key('a', 7); shot("wardrobe"); place(4); key('a', 3); shot("rooms");
  w.seen = 0x35; place(5); shot("album"); key('a'); shot("album_unknown"); w.badges = 0x1057; place(7); shot("badges");
  w.tree[0] = {critter::FERNLING, 1, 2, 21}; w.tree[1] = {critter::KITTLE, 3, 0, 19}; w.tree[2] = {critter::TUSKER, 0, 1, 15}; w.tree[3] = {critter::LOPPER, 5, 3, 17}; p.hasMate = 1; p.mateForm = critter::SOOTLE; place(8); shot("family"); p.hasMate = 0;
  place(9); key('b'); shot("focus"); key('b'); place(10); shot("alarm"); place(11); shot("settings");
  a.hasNet = true; key('a', 5); shot("settings_wifi"); key('b'); shot("wifi_off"); a.net = App::N_LOOKING; shot("wifi_looking"); a.net = App::N_PAGE; strcpy(a.pageName, "PocketPet-3F7A"); strcpy(a.pagePass, "k7mwq2xhtz"); shot("wifi_phone");
  a.net = App::N_JOINING; a.netSaved = true; strcpy(a.netName, "Our home"); shot("wifi_joining"); a.net = App::N_SET; shot("wifi_set"); a.net = App::N_FAR; shot("wifi_far"); a.net = App::N_REFUSED; shot("wifi_refused"); a.net = App::N_SILENT; shot("wifi_silent"); a.net = App::N_IDLE; shot("wifi_on"); key('a'); shot("wifi_forget"); key('c'); key('c');
  a.net = App::N_JOINING; home(); shot("wifi_at_power_up"); a.net = App::N_IDLE; a.hasNet = a.netSaved = false;
  menu(5); shot("stats"); key('a'); shot("stats_about"); key('a'); p.skill[0] = 34; p.skill[1] = 12; p.skill[3] = 6; shot("stats_hobby"); key('a'); shot("stats_day");
  home(); p.sick = 1; p.doses = 1; p.poop = 2; shot("ill", 3); p.sick = 0; p.poop = 0; p.asleep = 1; p.dark = 1; p.clock = 23 * 60 + 5; w.room = 5; shot("night", 3); p.asleep = p.dark = 0; p.clock = 700;
  p.tVisit = 99; p.tCourt = 9999; p.age = 6 * 1440; menu(7); shot("visit_menu"); key('a'); key('b'); wait(600); shot("courting");
  visit::Hello h; a.portrait(h); critter::Grid g; critter::Look k; k.g = {4, 1, 2, 1}; critter::draw(g, critter::KITTLE, critter::HAPPY, 0, k); critter::toPortrait(g, h.pic); strcpy(h.name, "Kittle"); h.form = critter::KITTLE; h.court = 1; h.gift = 7; visit::seal(h); a.met(h); shot("meeting"); wait(4000); shot("egg_for_two"); wait(12000);
  { home(); shot("nest"); p.asleep = p.dark = 1; shot("nest_dark"); p.asleep = p.dark = 0; p.poop = 2; shot("nest_poop"); p.poop = 0; a.showFamily(); shot("family_egg"); key('b'); shot("wave_off"); key('c'); p.hasMate = 0; p.tCourt = 9999;
    menu(7); key('a', 2); key('b'); shot("egg_code"); key('b'); key('a'); key('b'); key('a', 3); shot("typing"); key('b'); for (int i = 0; i < 5; i++) key('b', 2); shot("typed_wrong"); home(); menu(7); key('b'); wait(600); a.metOld(); shot("needs_update"); key('c');
    p.hasMate = 0; menu(7); key('b'); wait(600); { visit::Hello mine; a.portrait(mine); } h.court = 1; visit::seal(h); a.met(h); if (p.hasMate) return 9; a.moment = App::M_NONE; shot("they_hoped"); wait(12000); home(); p.tCourt = 9999;
    for (int f = critter::SPROUT; f <= critter::SOOTLE; f++) { uint8_t was = p.form; critter::Genes g0 = p.g; p.form = f; p.g = {}; p.g.keep = critter::AERIALS; p.g.coat = f % 7; char n[20]; snprintf(n, 20, "aerial%02d", f); a.showStats(); shot(n); p.form = was; p.g = g0; }
    home(); }
  a.home.news = world::B_EGG2; a.mode = App::MAIN; wait(100); shot("badge"); home();
  be(pet::S_ADULT, critter::LOPPER, 3, critter::STRAW); w.month = 7; p.poop = 1; shot("lopper_beach", 8); p.poop = 0; be(pet::S_ADULT, critter::TUSKER, 4, critter::BEANIE); w.month = 10; w.day = 5; shot("tusker_autumn", 0); be(pet::S_ADULT, critter::GRUMBLE, 5); p.hunger = 0; shot("grumble_space", 1);
  be(pet::S_ADULT, critter::PIPWING, 1, critter::PARTY); w.month = 12; w.day = 24; shot("pipwing_holidays", 1); be(pet::S_ADULT, critter::MOSSBACK, 2, critter::SPECS); w.month = 4; w.day = 2; shot("mossback_birthday", 0); p.age = 16 * 1440; shot("elder", 0); be(pet::S_ADULT, critter::SOOTLE, 0, critter::WIZARD); w.day = 9; shot("sootle", 1);
  p.gone = pet::EXPLORER; p.form = critter::FERNLING; p.age = 21 * 1440; a.moment = App::M_NONE; a.mode = App::LEFT_HOME; shot("goodbye");
  // Pictures of the new things: every adult's act, the four new kinds with every trait, and the films.
  { be(pet::S_ADULT, critter::FERNLING, 0, 0); p.gone = 0; w.month = 4; w.day = 18; p.g = {}; p.poop = 0; a.home.news = 255; p.hasMate = 0; char n[40]; a.mode = App::MAIN; wait(200);
    for (int i = 0; i < critter::ADULTS; i++) for (int s = 0; s < 5; s++) { p.form = a.lastForm = critter::adult(i); a.now_ = now = 64000 * 500 + (10 + s) * 500; a.lastKey = now; snprintf(n, 40, "act%02d_%d", i, s); shot(n, 64 * 1000 + 10 + s); }
    for (int i = 0; i < critter::ADULTS; i++) for (int s = 0; s < 4; s++) { static const critter::Genes G[4] = {{}, {1, 2, 1, 0, 1, 1, 1, 1}, {2, 3, 0, 1, 2, 2, 2, 3}, {3, 1, 0, 2, 3, 3, 3, 5}}; p.form = a.lastForm = critter::adult(i); p.g = G[s]; w.hat = s == 3 ? 1 + i % 8 : 0; snprintf(n, 40, "trait%02d_%d", i, s); shot(n, 0); }
    p.g = {1, 2, 1, 0, 2, 0, 0, 0}; w.hat = 1; p.hasMate = 1; p.mateForm = critter::KITTLE; h.g = {}; h.g.coat = 4; h.g.tail = 1; h.g.wings = 2; h.g.hue = 5; h.hat = 0; a.guest = h; a.family = true;
    static const char* const M[5] = {"", "hatch", "grow", "leave", "meet"};
    for (int m = 1; m < 5; m++) { p.form = m == 1 ? critter::BLIP : m == 2 ? critter::RUMBLEHORN : critter::FERNLING; a.lastForm = p.form; a.grewFrom = critter::SPROUT; w.hat = m > 2; a.mode = m == 3 ? App::LEFT_HOME : m == 4 ? App::MET : App::MAIN; a.play((App::Moment)m); a.now_ = now += 1000; a.roll();
      for (int s = 0; s < 12; s++) { a.now_ = a.momentAt + a.momentMs() * s / 12 + 60; snprintf(n, 40, "film_%s%02d", M[m], s); shot(n, a.now_ / 500); } a.moment = App::M_NONE; now = a.now_; }
    w.seen = 0x135; a.mode = App::ALBUM; a.item = 8; shot("album_new"); a.item = 9; shot("album_new_unknown"); a.mode = App::BADGE_LIST; a.item = 4; w.badges |= 1u << 20; shot("badges_new"); }
}
