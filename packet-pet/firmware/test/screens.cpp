// Draws the real screens on a PC with a pretend radio, as .ppm pictures.
// Build (from this folder; run "pio run" first so LovyanGFX is there):
//   L=../.pio/libdeps/tdisplay_s3/LovyanGFX/src; C="-DLGFX_LINUX_FB -I../src -I../../../shared -I$L"
//   gcc $C -c $L/lgfx/utility/*.c $L/lgfx/Fonts/*/*.c
//   g++ -std=c++17 $C screens.cpp ../src/app.cpp $L/lgfx/v1/*.cpp *.o -lpthread -o screens && ./screens <folder>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "app.h"
struct Pretend : Gear {
  Job j = IDLE; bool wifi = true; int prog = 0; lab::Report r;
  void job(Job x) override { j = x; } Link link() override { return j == GUARD || j == LAB ? UP : DOWN; } bool hasWifi() override { return wifi; } int channel() override { return 6; }
  int labProgress() override { return prog; } const lab::Report& report() override { return r; } const char* portalName() override { return "PacketPet-7F3A"; } const char* portalPass() override { return "k7mwq4xt9d"; } void forgetWifi() override { wifi = false; } void saveTrust() override {}
  uint32_t l[14] = {0, 640, 80, 40, 20, 150, 900, 120, 30, 10, 60, 210, 30, 5}, seed = 9; void stay(int) override {} const uint32_t* load() override { return l; } void push(const char*, const char*) override {} uint32_t clock() override { return 1798300000u + now / 1000; } uint32_t entropy() override { return seed = seed * 1664525 + 1013904223; }
  uint32_t now = 0;
};
static LGFX_Sprite g; static App a; static Pretend gear; static uint32_t now = 1000; static std::string dir;
static void shot(const char* n) { a.draw(g, now); FILE* f = fopen((dir + "/" + n + ".ppm").c_str(), "wb"); fprintf(f, "P6\n320 170\n255\n"); for (int y = 0; y < 170; y++) for (int x = 0; x < 320; x++) { auto c = g.readPixelRGB(x, y); uint8_t b[3] = {c.r, c.g, c.b}; fwrite(b, 1, 3, f); } fclose(f); }
static void key(char k, int held = 0) { gear.now = now; Keys q; q.a = k == 'a'; q.b = k == 'b'; q.c = k == 'c'; q.bHeld = held; now += 500; a.update(q, now); }
static int at = 0;
static void open(int i) { for (int n = 0; n < 20 && a.mode != App::HOME; n++) key('c'); while (at != i) { key('a'); at = (at + 1) % 7; } key('b'); }
static void sub(int m, int i) { open(m); if (a.mode == App::NEWS) { key('x'); now += 6000; key('x'); a.locker.news = 255; open(m); } while (i--) key('a'); key('b'); }
static air::Net net(const char* s, uint8_t id, uint8_t ch, uint8_t sec, int rssi, bool wps, bool can, bool must) { air::Net n{}; n.bssid[0] = 2; n.bssid[1] = 0x1A; n.bssid[5] = id; strcpy(n.ssid, s); n.hidden = !*s; n.ch = ch; n.sec = sec; n.rssi = rssi; n.wps = wps; n.pmfCan = can; n.pmfMust = must; n.home = !strcmp(s, "MyLab"); return n; }
int main(int, char** v) {
  dir = v[1]; g.setColorDepth(16); if (!g.createSprite(320, 170)) return 1;
  auto quiet = [] { a.locker.news = 255; }; auto calm = [&] { quiet(); now += 9000; };
  a.begin(&gear, false, 7, now); auto& p = a.core.p; auto& k = a.locker.k; shot("01_parcel"); now += 9000; p.xp[1] = 12; a.minutes(3); key('x'); calm(); a.mode = App::HOME; at = 0; shot("02_bit"); p.xp[1] = 60; a.minutes(1); key('x'); calm(); a.mode = App::HOME; shot("03_nibble"); p.xp[2] = 90; a.minutes(1); key('x'); a.mode = App::HOME; quiet(); shot("04_byte");
  p.xp[0] = 380; a.minutes(1); key('x'); calm(); a.mode = App::HOME; key('x'); k.hat = critter::BEANIE; k.hats = 0x15; k.bits = 164; shot("05_sentry"); a.watch.setHome("MyLab");
  air::Net N[] = {net("MyLab", 1, 6, air::WPA2_3, -41, false, true, false), net("Corner Cafe", 2, 1, air::OPEN, -63, false, false, false), net("NETGEAR-5512", 3, 11, air::WPA2, -70, true, false, false), net("", 4, 3, air::WPA2, -77, false, false, false), net("OldPrinter", 5, 9, air::WEP, -82, false, false, false), net("Nest of Wires", 6, 6, air::WPA3, -58, false, true, true), net("Campus", 7, 11, air::ENTERPRISE, -80, false, true, false), net("Pixel_4821", 8, 1, air::WPA2, -66, false, false, false)};
  auto fill = [&] { a.watch.count = 0; for (auto& n : N) { n.seen = now; a.watch.nets[a.watch.count++] = n; } };
  open(0); fill(); a.newNetwork(N[5]); shot("06_scout"); key('a'); key('a'); key('a'); key('a'); shot("07_list"); key('b'); fill(); key('x'); shot("08_walk_to_it");
  a.watch.trust[0][0] = 9; a.watch.trusted = 2; uint8_t mc[6] = {0x3C, 0x84, 0x6A, 1, 2, 3}; for (int i = 0; i < 9; i++) { mc[5] = i * 37; mc[0] = i % 3 == 2 ? 0x5E : 0x3C; a.devices.see(mc, 0xC0A80101 + i * 7); } memcpy(a.devices.v.gateway, a.devices.v.d[0].mac, 6); a.devices.v.d[0].open = 9; a.devices.v.learned = 1;
  open(1); now += 3 * 3600000 + 12 * 60000; a.lastKey = now; shot("09_guard");
  auto alert = [&](const char* n) { key('x'); shot(n); now += 1000; key('a'); quiet(); };
  a.watch.alert = air::KICK_STORM; a.watch.alertCount = 34; a.watch.alertNet = N[0]; a.watch.alertHome = true; alert("10_alert_kick"); a.watch.alert = air::FAKE_TWIN; a.watch.alertNet = net("MyLab", 0x66, 11, air::OPEN, -50, false, false, false); alert("11_alert_twin"); a.watch.alertNet = {}; a.decoy(445, "192.168.1.77"); alert("12_alert_decoy"); a.stranger(mc, "192.168.1.91"); alert("13_alert_newcomer"); a.routerMoved(mc); alert("14_alert_router");
  a.watch.alert = air::KARMA; a.watch.alertCount = 4; a.watch.alertNet = net("AirportFree", 0x13, 6, air::OPEN, -48, false, false, false); alert("15_alert_karma");
  open(2); shot("16_consent"); key('b'); key('x', 2000); gear.prog = 62; gear.r.hosts = 9; shot("17_checkup"); gear.r.h[0] = {0xC0A80101, 1 << 3 | 1 << 2}; gear.r.h[1] = {0xC0A80114, 1 << 5}; gear.r.h[2] = {0xC0A8011E, 1 << 7 | 1 << 1}; for (int i = 3; i < 9; i++) gear.r.h[i] = {0xC0A80128u + i, 0}; k.past[0] = {5, 'D', 9, 3, 1}; gear.prog = 100; key('x'); shot("18_report"); key('c'); quiet();
  sub(3, 0); while (strncmp(a.question().ask, "What usually runs", 17)) { key('a'); key('a'); } shot("19_dojo"); key("abc"[a.question().right]); shot("20_dojo_right"); quiet(); sub(3, 1); shot("21_daily_ten");
  for (int i = 0; i < 10; i++) { key("abc"[(a.question().right + (i == 4)) % 3]); key('a'); } shot("22_daily_done"); quiet(); now += 1000; key('a'); open(3); shot("23_dojo_menu");
  sub(3, 2); { int w = a.bitTarget(); for (int i = 0; i < 8; i++) { if (w >> (7 - i) & 1 && i < 6) key('b'); if (i < 7) key('a'); } } shot("24_bit_trainer"); a.mode = App::HOME; at = 3; sub(3, 3); now += 900; shot("25_firewall"); while (a.packet().ok) { key('b'); now += 500; key('x'); } key('b'); now += 200; shot("26_firewall_wrong"); now += 3000; key('x'); for (int i = 0; i < 12; i++) { key(a.packet().ok ? 'b' : 'a'); now += 500; key('x'); } key('c'); shot("27_firewall_end"); quiet(); now += 1000; key('a');
  uint8_t tag[31] = {30, 0xFF, 0x4C, 0, 0x12, 0x19, 0x10}, sam[] = {3, 3, 0x5A, 0xFD}, goo[] = {4, 0x16, 0xAA, 0xFE, 0x40}, fl[] = {3, 2, 0x82, 0x30}; uint32_t h1[] = {1, 2, 3}, h2[] = {7, 8, 9}; uint8_t m1[6] = {1}, m2[6] = {2}, m3[6] = {3}, m4[6] = {4};
  sub(4, 0); a.tracker.surroundings(h1, 3); a.advert(m1, tag, 31, -61); a.advert(m2, sam, 4, -83); a.advert(m3, goo, 5, -70); now += 12 * 60000; a.lastKey = now; key('x'); a.advert(m3, goo, 5, -71); a.advert(m2, sam, 4, -80); a.tracker.surroundings(h2, 3); a.advert(m1, tag, 31, -58); shot("28_tag_watch"); a.watch.alertNet = {}; alert("29_alert_follow"); a.advert(m4, fl, 4, -66); alert("30_alert_flipper"); key('b'); a.advert(m1, tag, 31, -40); a.advert(m1, tag, 31, -40); a.advert(m1, tag, 31, -40); key('x'); shot("31_find_tag");
  sub(4, 1); fill(); shot("32_channel_meter"); sub(4, 2); shot("33_devices"); sub(4, 3); shot("34_log"); sub(4, 4); shot("35_passphrase"); open(4); shot("36_toolbox");
  open(5); now += 700; shot("37_visit"); visit::Hello h; a.portrait(h); critter::Grid c; critter::Look lk; lk.hat = critter::STRAW; critter::draw(c, critter::FERNLING, critter::HAPPY, 0, lk); critter::toPortrait(c, h.pic); strcpy(h.name, "Fernling"); h.kind = 0; h.gift = 2; visit::seal(h); a.met(h); shot("38_met"); now += 7000; quiet(); key('x');
  sub(6, 0); shot("39_stats"); for (int i = 0; i < 3; i++) { k.paid[i] = i == 1; k.got[i] = kit::QUEST[k.quest[i]].goal / (i == 1 ? 1 : 3 - i); } k.streak = 4; sub(6, 1); shot("40_quests"); sub(6, 2); shot("41_badges"); sub(6, 3); for (int i = 0; i < 7; i++) key('a'); shot("42_hats"); k.themes = 31; sub(6, 4); for (int i = 0; i < 1; i++) key('a'); shot("43_theme_terminal"); key('a'); key('a'); shot("44_theme_vapor"); key('a'); shot("45_theme_paper"); sub(6, 6); shot("46_settings"); key('b'); shot("47_portal"); key('c');
  p.xp[1] = 900; a.minutes(1); calm(); a.mode = App::HOME; k.hat = critter::NO_HAT; key('x'); quiet(); a.mode = App::HOME; a.lastKey = now; now += 7000; shot("48_scout_form"); p.xp[2] = 2000; a.minutes(1); key('x'); now += 7000; quiet(); a.mode = App::HOME; shot("49_oracle"); sub(6, 5); shot("50_fork"); key('c'); p.xp[0] = 4000; a.minutes(1); key('x'); quiet(); a.mode = App::HOME; now += 7000; shot("51_warden"); p.xp[1] = 6000; a.minutes(1); key('x'); quiet(); a.mode = App::HOME; now += 7000; k.forks = 2; shot("52_ranger"); a.minutes(5 * 1440); key('x'); now += 7000; quiet(); a.mode = App::HOME; shot("53_glitch");
  // Mash buttons: must never crash or get stuck
  srand(4); long seen[App::MODES] = {0}, stuck = 0, since = 0; int last = -1; gear.wifi = true; k.themes = 1;
  for (int i = 0; i < 400000; i++) {
    int r = rand() % 8; gear.prog = rand() % 102; if (rand() % 80 == 0) a.watch.alert = (air::Alert)(1 + rand() % (air::ALERTS - 1)); if (rand() % 9 == 0) a.met(h); if (rand() % 400 == 0) gear.wifi = true; if (rand() % 3000 == 0) p.xp[rand() % 3] += 900;
    if (a.mode == App::SCOUT || a.mode == App::METER) fill();
    if (a.mode == App::TAGS) { m1[5] = rand(); a.advert(m1, rand() & 1 ? tag : fl, rand() & 1 ? 31 : 4, -50); }
    key(r < 3 ? 'a' : r < 5 ? 'b' : r == 5 ? 'c' : 'x', rand() % 3 ? 0 : 1600); if (i % 40 == 0) a.draw(g, now);
    if (a.mode >= App::MODES) return 1;
    seen[a.mode]++; if (a.mode != last) { last = a.mode; since = i; } if (i - since > 3000) { stuck++; printf("long in screen %d\n", last); since = i; } if (rand() % 40 == 0) a.minutes(rand() % 30);
  }
  int never = 0; for (int i = 0; i < App::MODES; i++) if (!seen[i]) { printf("screen %d never reached\n", i); never++; }
  printf("button mashing survived, stuck %ld times, %d screens never reached\n", stuck, never); return stuck || never;
}
