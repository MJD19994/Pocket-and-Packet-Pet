// Checks everything that is not hardware, on a PC.
// Build:  g++ -std=c++17 -O2 -I../src -I../../../shared test_logic.cpp -o t && ./t
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "air.h"
#include "dojo.h"
#include "kit.h"
#include "lab.h"
#include "packet_core.h"
#include "setup_page.h"
#include "tags.h"
#include "visit.h"
static long checks = 0, bad = 0;
#define CHECK(x) do { checks++; if (!(x)) { bad++; if (bad < 20) printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
typedef std::vector<uint8_t> V;
static void add(V& v, std::initializer_list<int> l) { for (int x : l) v.push_back(x); }
static V beacon(const char* ssid, uint8_t id, uint8_t ch, bool privacy, V ies = {}) {
  V v; add(v, {0x80, 0, 0, 0, 255, 255, 255, 255, 255, 255, 2, 0, 0, 0, 0, id, 2, 0, 0, 0, 0, id, 0, 0}); for (int i = 0; i < 8; i++) v.push_back(0);
  add(v, {0x64, 0, privacy ? 0x11 : 0x01, 0}); v.push_back(0); v.push_back(strlen(ssid)); for (const char* c = ssid; *c; c++) v.push_back(*c); add(v, {3, 1, ch}); v.insert(v.end(), ies.begin(), ies.end()); return v;
}
static V rsnIe(std::initializer_list<int> akms, int caps) { V v; add(v, {48, (int)(2 + 4 + 2 + 4 + 2 + 4 * akms.size() + 2), 1, 0, 0, 15, 0xAC, 4, 1, 0, 0, 15, 0xAC, 4, (int)akms.size(), 0}); for (int a : akms) add(v, {0, 15, 0xAC, a}); add(v, {caps & 255, caps >> 8}); return v; }
static V join(V a, const V& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
static V kick(uint8_t id) { V v; add(v, {0xC0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 2, 0, 0, 0, 0, id, 2, 0, 0, 0, 0, id, 0, 0, 7, 0}); return v; }

int main() {
  using namespace air; Frame f;
  auto sec = [&](const V& v) { CHECK(parse(v.data(), v.size(), -50, 6, f)); return f.net.sec; };
  V wpa = {221, 6, 0, 0x50, 0xF2, 1, 1, 0}, wps = {221, 5, 0, 0x50, 0xF2, 4, 1};
  CHECK(sec(beacon("a", 1, 6, false)) == OPEN); CHECK(sec(beacon("a", 1, 6, true)) == WEP); CHECK(sec(beacon("a", 1, 6, true, wpa)) == WPA);
  CHECK(sec(beacon("a", 1, 6, true, rsnIe({2}, 0))) == WPA2); CHECK(!f.net.pmfCan && !f.net.pmfMust);
  CHECK(sec(beacon("a", 1, 11, true, rsnIe({2, 8}, 0x80))) == WPA2_3); CHECK(f.net.pmfCan && !f.net.pmfMust && f.net.ch == 11);
  CHECK(sec(beacon("a", 1, 6, true, rsnIe({8}, 0xC0))) == WPA3); CHECK(f.net.pmfMust); CHECK(sec(beacon("a", 1, 6, true, rsnIe({18}, 0xC0))) == OWE); CHECK(sec(beacon("a", 1, 6, true, rsnIe({1}, 0))) == ENTERPRISE);
  CHECK(sec(beacon("Home Net", 1, 6, true, join(rsnIe({2}, 0), wps))) == WPA2); CHECK(f.net.wps && !strcmp(f.net.ssid, "Home Net")); CHECK(sec(beacon("", 1, 6, true)) == WEP); CHECK(f.net.hidden);
  { V v = beacon("x", 1, 6, true); v[39 - 1] = 1; v[38] = '\n'; parse(v.data(), v.size(), -50, 6, f); for (char* c = f.net.ssid; *c; c++) CHECK(*c >= 32 && *c < 127); }

  // Alerts
  { Watch w; w.setHome("Home"); uint8_t mine[6] = {2, 0, 0, 0, 0, 1}; w.addTrust(mine); w.homeSec = WPA2; auto feed = [&](const V& v, uint32_t t) { return w.feed(v.data(), v.size(), -40, 6, t); };
    CHECK(feed(beacon("Home", 1, 6, true, rsnIe({2}, 0)), 1000)); CHECK(!feed(beacon("Home", 1, 6, true, rsnIe({2}, 0)), 1100)); CHECK(w.alert == NO_ALERT);
    feed(beacon("Cafe", 2, 6, false), 1200); CHECK(w.alert == NO_ALERT);
    feed(beacon("Home", 3, 6, true, rsnIe({2}, 0)), 1300); CHECK(w.alert == NEW_TWIN); feed(beacon("Home", 4, 6, false), 1400); CHECK(w.alert == FAKE_TWIN); w.clearAlert();
    feed(beacon("Home", 4, 6, false), 1500); CHECK(w.alert == NO_ALERT);                      // says it once, does not nag
    for (int i = 0; i < 9; i++) feed(kick(1), 2000 + i * 100); CHECK(w.alert == NO_ALERT); feed(kick(1), 2950); CHECK(w.alert == KICK_STORM && w.alertHome); w.clearAlert();
    for (int i = 0; i < 40; i++) feed(kick(1), 3000 + i * 10); CHECK(w.alert == NO_ALERT);       // once a minute at most
    for (int i = 0; i < 100; i++) feed(kick(9), 100000 + i * 5000); CHECK(w.alert == NO_ALERT);  // a slow trickle is normal
    for (int i = 0; i < 12; i++) feed(kick(9), 900000 + i * 50); CHECK(w.alert == KICK_STORM && !w.alertHome); }
  { Watch w; for (int i = 0; i < 5000; i++) { V v = beacon("many", i & 255, 1 + i % 13, false); v[20] = i >> 8; w.feed(v.data(), v.size(), -60, 1, i * 10); CHECK(w.count <= MAX_NETS); } }
  // Garbage and cut-off frames: run with -fsanitize=address to catch any read past the end
  { srand(2); static Watch w; w.setHome("Home"); uint8_t t[6] = {2, 0, 0, 0, 0, 1}; w.addTrust(t); V good = beacon("Home", 7, 6, true, join(rsnIe({2, 8}, 0xC0), wps));
    for (size_t n = 0; n <= good.size(); n++) { V v(good.begin(), good.begin() + n); w.feed(v.data(), v.size(), -50, 6, 1000 + n); }
    for (int i = 0; i < 1500000; i++) { V v = i & 1 ? good : V(rand() % 120); if (i & 1) for (int k = 0; k < 4; k++) v[rand() % v.size()] = rand(); else for (auto& b : v) b = rand(); if (!v.empty() && !(i & 1)) v[0] = i & 2 ? 0x80 : 0xC0; w.feed(v.data(), v.size(), -50, 6, i); CHECK(w.count <= MAX_NETS); } }

  // The checkup may only ever touch the private /24 it is standing in.
  { srand(3); uint32_t a, b; auto ip = [](int w, int x, int y, int z) { return (uint32_t)w << 24 | x << 16 | y << 8 | z; };
    CHECK(lab::range(ip(192, 168, 1, 50), 0xFFFFFF00, a, b) && a == ip(192, 168, 1, 1) && b == ip(192, 168, 1, 254)); CHECK(lab::range(ip(10, 4, 5, 6), 0xFF000000, a, b) && a == ip(10, 4, 5, 1) && b == ip(10, 4, 5, 254));
    CHECK(lab::range(ip(172, 16, 9, 9), 0xFFFFFFF0, a, b) && b - a == 13); CHECK(!lab::range(ip(8, 8, 8, 8), 0xFFFFFF00, a, b)); CHECK(!lab::range(ip(172, 32, 0, 1), 0xFFFFFF00, a, b)); CHECK(!lab::range(ip(192, 168, 1, 1), 0xFF00FF00, a, b));
    for (int i = 0; i < 2000000; i++) { uint32_t me = (uint32_t)rand() << 16 ^ rand(), m = i & 1 ? (uint32_t)rand() << 16 ^ rand() : ~0u << (rand() % 32); if (i & 2) me = ip(192, 168, rand() & 255, rand() & 255); if (lab::range(me, m, a, b)) { CHECK(a <= b && b - a <= 253 && lab::isPrivate(a) && lab::isPrivate(b) && a >> 8 == me >> 8 && b >> 8 == me >> 8); } } }
  { lab::Report r; CHECK(r.grade() == 'A' && r.findings() == 0); r.h[0] = {1, 1 << 2 | 1 << 1}; r.hosts = 1; uint32_t ip; int s; CHECK(r.grade() == 'C' && r.findings() == 2); CHECK(r.finding(0, ip, s) && s == 2 && r.finding(1, ip, s) && s == 1 && !r.finding(2, ip, s)); }

  // Quiz: always three different answers, and the marked one is right
  { uint32_t x = 1; auto rnd = [&](uint32_t n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x % n; }; dojo::Question q; int place[3] = {0};
    for (int i = 0; i < 400000; i++) { dojo::make(q, rnd); CHECK(q.right < 3 && strlen(q.ask) && strcmp(q.opt[0], q.opt[1]) && strcmp(q.opt[1], q.opt[2]) && strcmp(q.opt[0], q.opt[2])); place[q.right]++; unsigned v; int c;
      if (strstr(q.ask, " in decimal") && sscanf(q.ask, "0x%x", &v) == 1) CHECK(atoi(q.opt[q.right]) == (int)v);
      if (sscanf(q.ask, "Usable hosts in a /%d", &c) == 1) CHECK(atol(q.opt[q.right]) == (1L << (32 - c)) - 2);
      if (sscanf(q.ask, "What usually runs on port %u?", &v) == 1) { bool hit = false; for (auto& p : dojo::PORTS) if (p.n == v) hit = !strcmp(p.s, q.opt[q.right]); CHECK(hit); }
      if (strstr(q.ask, " in hex?")) { int n = 0; for (char* p = q.ask; *p; p++) if (*p == '0' || *p == '1') n = n * 2 + (*p - '0'); unsigned h; sscanf(q.opt[q.right], "0x%x", &h); CHECK((int)h == n); }
      if (!strncmp(q.ask, "ROT13: ", 7)) { std::string s = q.ask + 7; for (char& ch : s) ch = (ch - 'a' + 13) % 26 + 'a'; CHECK(s == q.opt[q.right]); }
      { int n, b, h; unsigned y; if (sscanf(q.ask, "0x%x XOR 0x%x?", &v, &y) == 2) { unsigned z; sscanf(q.opt[q.right], "0x%x", &z); CHECK(z == (v ^ y)); }
        if (sscanf(q.ask, "Which is inside 10.0.0.%d/%d?", &n, &b) == 2) for (int j = 0; j < 3; j++) { sscanf(q.opt[j], "10.0.0.%d", &h); CHECK((h >> (32 - b) == n >> (32 - b)) == (j == q.right)); }
        char w[20]; if (sscanf(q.ask, "Caesar +%d: %19s", &n, w) == 2) { for (char* p = w; *p; p++) *p = (*p - 'a' + 26 - n) % 26 + 'a'; CHECK(!strcmp(w, q.opt[q.right])); } }
      if (!strncmp(q.ask, "Base64: ", 8)) { char e[20]; dojo::base64(q.opt[q.right], e); CHECK(!strcmp(e, q.ask + 8)); } }
    for (int p : place) CHECK(p > 120000); char e[12]; dojo::base64("cipher", e); CHECK(!strcmp(e, "Y2lwaGVy")); dojo::base64("root", e); CHECK(!strcmp(e, "cm9vdA==")); }

  // Growing up
  { packet::Core c; c.fresh(1); CHECK(c.p.form == critter::PARCEL); c.minutes(5); CHECK(c.p.form == critter::BIT); while (c.total() < 400) c.answer(true); CHECK(c.p.form == critter::SCHOLAR); for (int i = 0; i < 30; i++) { c.minutes(400); c.labDone(); } CHECK(c.p.form == critter::SENTRY);
    c.p.sum = checksum(c.p); CHECK(packet::valid(c.p)); }
  { packet::Core c; c.fresh(1); for (int i = 0; i < 500; i++) { c.minutes(2); c.newNetwork(); } CHECK(c.p.form == critter::SCOUT); c.minutes(5 * 1440); CHECK(c.p.fuel == 0 && c.p.form == critter::GLITCH); for (int i = 0; i < 12; i++) c.answer(true); CHECK(c.p.form == critter::SCOUT); }
  { packet::Core c; c.fresh(1); int fed = 0; for (int i = 0; i < 1000; i++) fed += c.newNetwork(); CHECK(fed == packet::BUDGET_MAX); }
  { packet::Core c; c.fresh(1); for (int i = 0; i < 1500; i++) { c.minutes(1); c.guarded(); } CHECK(c.p.form == critter::WARDEN && c.master()); c.p.friends = 7; c.fork(9); CHECK(c.p.generation == 2 && c.p.friends == 7 && c.total() == 30 && c.p.form == critter::PARCEL); c.minutes(1); CHECK(c.p.form == critter::NIBBLE); }

  // More alerts
  auto reply = [&](const char* name, uint8_t id) { V v = beacon(name, id, 6, false); v[0] = 0x50; return v; };
  { Watch w; w.restart(0); for (int i = 0; i < 150; i++) { V v = beacon("start", i, 6, false); w.feed(v.data(), v.size(), -60, 6, i * 20); } CHECK(w.alert == NO_ALERT);       // everything is new in the first seconds
    for (int i = 0; i < 60; i++) { V v = beacon("slow", i, 6, false); v[20] = 9; w.feed(v.data(), v.size(), -60, 6, 20000 + i * 1000); } CHECK(w.alert == NO_ALERT);
    for (int i = 0; i < 60; i++) { V v = beacon("spam", i, 6, false); v[20] = 77; w.feed(v.data(), v.size(), -60, 6, 100000 + i * 50); } CHECK(w.alert == FLOOD); }
  { Watch w; w.restart(0); int fresh = 0; for (int round = 0; round < 5; round++) for (int i = 0; i < 400; i++) { V v = beacon("city", i & 255, 6, false); v[19] = i >> 8; fresh += w.feed(v.data(), v.size(), -60, 6, 20000 + round * 60000 + i * 140); }
    printf("400 access points seen 5 times each: counted %d\n", fresh); CHECK(fresh > 370 && fresh <= 400 && w.alert == NO_ALERT); }                                         // more than the list holds, still not a flood
  { Watch w; w.restart(0); const char* N[] = {"CoffeeShop", "Airport", "Hotel", "Home"}; for (int r = 0; r < 9; r++) for (int i = 0; i < 3; i++) { V v = reply(N[i], 5); w.feed(v.data(), v.size(), -50, 6, 100 + i); } CHECK(w.alert == NO_ALERT); { V v = reply(N[3], 6); w.feed(v.data(), v.size(), -50, 6, 200); } CHECK(w.alert == NO_ALERT); { V v = reply(N[3], 5); w.feed(v.data(), v.size(), -50, 6, 300); } CHECK(w.alert == KARMA); w.clearAlert(); { V v = reply("Fifth", 5); w.feed(v.data(), v.size(), -50, 6, 400); } CHECK(w.alert == NO_ALERT); }
  { Watch w; V v = beacon("{}", 1, 6, false); const uint8_t P[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0xDE, 0xAD}; memcpy(&v[10], P, 6); CHECK(!w.feed(v.data(), v.size(), -50, 6, 1000)); CHECK(w.alert == PWNA && w.count == 0); w.clearAlert(); w.feed(v.data(), v.size(), -50, 6, 60000); CHECK(w.alert == NO_ALERT); }
  { Net n[3]{}; n[0].ch = 1; n[0].rssi = -40; n[1].ch = 6; n[1].rssi = -50; uint32_t l[14] = {0}; int sc[3]; CHECK(quietest(n, 2, l, sc) == 11); l[11] = 4000; n[2].ch = 11; n[2].rssi = -45; CHECK(quietest(n, 3, l, sc) == 6); }

  // Trackers
  { using namespace tags; uint8_t air[31] = {30, 0xFF, 0x4C, 0, 0x12, 0x19, 0x10}, near_[] = {6, 0xFF, 0x4C, 0, 0x12, 0x02, 0x10}, phone[31] = {30, 0xFF, 0x4C, 0, 0x12, 0x19, 0x00}, sam[] = {3, 3, 0x5A, 0xFD, 5, 0x16, 0x5A, 0xFD, 0x13, 1}, flip[] = {3, 2, 0x82, 0x30}, goog[] = {5, 0x16, 0xAA, 0xFE, 0x41, 9}, fast[] = {5, 0x16, 0xAA, 0xFE, 0x10, 9}, shared[] = {6, 0x16, 0xB2, 0xFC, 1, 1, 0};
    CHECK(parse(air, 31).type == AIRTAG && parse(air, 31).away); CHECK(parse(near_, 7).type == NOTHING); CHECK(parse(phone, 31).type == NOTHING); CHECK(parse(sam, 10).type == SMARTTAG); CHECK(parse(flip, 4).type == tags::FLIPPER); CHECK(parse(goog, 6).type == GOOGLE && parse(goog, 6).away); CHECK(parse(fast, 6).type == NOTHING); CHECK(parse(shared, 7).type == OTHER_TAG && !parse(shared, 7).away);
    uint8_t m[6] = {1, 2, 3, 4, 5, 6}; uint32_t home_[] = {1, 2, 3}, near2[] = {3, 4, 5}, away[] = {9, 10, 11}; const uint32_t MIN = 60000;
    { Tracker t; t.surroundings(home_, 3); CHECK(t.feed(m, air, 31, -60, 0) == Tracker::NEW_TAG); for (int i = 1; i < 300; i++) { t.surroundings(i & 1 ? near2 : home_, 3); CHECK(t.feed(m, air, 31, -60, i * MIN) == Tracker::NO_NEWS); } }          // a neighbour's lost tag stays put, and so do you
    { Tracker t; t.surroundings(home_, 3); t.feed(m, air, 31, -60, 0); t.surroundings(away, 3); CHECK(t.feed(m, air, 31, -60, 5 * MIN) == Tracker::NO_NEWS); CHECK(t.feed(m, air, 31, -60, 11 * MIN) == Tracker::FOLLOWING); CHECK(t.feed(m, air, 31, -60, 12 * MIN) == Tracker::NO_NEWS); }
    { Tracker t; t.surroundings(home_, 3); t.feed(m, shared, 7, -60, 0); t.surroundings(away, 3); CHECK(t.feed(m, shared, 7, -60, 30 * MIN) == Tracker::NO_NEWS); }                          // its owner is right there
    srand(5); Tracker t; uint8_t b[62]; for (int i = 0; i < 1500000; i++) { int n = rand() % 63; V v(n); for (auto& x : v) x = rand(); if (n > 8 && i & 1) { v[0] = n - 1; v[1] = i & 2 ? 0xFF : 0x16; v[2] = i & 2 ? 0x4C : 0xAA; v[3] = i & 2 ? 0 : 0xFE; v[4] = 0x12; } for (int k = 0; k < 6; k++) b[k] = rand(); t.feed(b, v.data(), n, -50, i); CHECK(t.count <= MAX_TAGS); } CHECK(t.count == MAX_TAGS); }

  // What it owns
  { using namespace kit; Locker l; l.fresh(3); long days = 0, all = 0; for (int d = 1; d < 2000; d++) { l.day(d); CHECK(l.k.quest[0] != l.k.quest[1] && l.k.quest[1] != l.k.quest[2] && l.k.quest[0] != l.k.quest[2]); for (int q = 0; q < QUESTS; q++) if (l.rnd(10) < 9) l.did((Quest)q, QUEST[q].goal); days++; all += l.k.questsDone; for (int h = 0; h < critter::HAT_COUNT; h++) l.buy(l.k.hats, h, HATS[h].price); CHECK(l.k.bits <= 9999); }
    CHECK(l.k.hats == (1 << critter::HAT_COUNT) - 1 && all > days / 2 && l.k.badges >> B_WEEK & 1); for (int i = 0; i < 100; i++) l.write(i % air::ALERTS, "a detail that is much longer than the space for it", i); CHECK(l.lines() == LINES && l.k.log[0].when == 99 && strlen(l.k.log[0].text) == 34);
    l.checkup(1, 'C', 9, 1, 2); l.checkup(2, 'A', 9, 0, 1); CHECK(l.k.badges >> B_FIXED & 1 && l.k.badges >> B_GRADEA & 1); l.k.sum = checksum(l.k); CHECK(valid(l.k)); for (size_t i = 0; i < offsetof(Kit, sum); i++) { Kit b = l.k; ((uint8_t*)&b)[i] ^= 1; CHECK(!valid(b)); } }
  { using namespace kit; Register r; r.clear(); uint8_t a[6] = {0x10, 1, 2, 3, 4, 5}, b[6] = {0x12, 1, 2, 3, 4, 6}; CHECK(!r.see(a, 1)); r.v.learned = 1; CHECK(!r.see(a, 2) && r.see(b, 3) && !r.see(b, 3)); CHECK(!Register::random(a) && Register::random(b)); for (int i = 0; i < 500; i++) { a[5] = i; a[4] = i >> 8; r.see(a, i); } CHECK(r.v.count == MAX_DEVICES); }

  // The list of networks on the setup page
  { using namespace setup_page; std::vector<Found> v; CHECK(json(v, true) == "{\"busy\":true,\"nets\":[]}");
    add(v, "Far", -85, LOCKED); add(v, "Home", -70, LOCKED); add(v, "", -10, setup_page::OPEN); add(v, "Home", -40, LOCKED); add(v, "Home", -60, LOCKED); add(v, "Cafe", -65, setup_page::OPEN); add(v, std::string(33, 'x'), -20, setup_page::OPEN);
    CHECK(v.size() == 3 && v[0].name == "Home" && v[0].rssi == -40 && v[1].name == "Cafe" && v[2].name == "Far"); CHECK(json(v, false) == "{\"busy\":false,\"nets\":[{\"name\":\"Home\",\"bars\":4,\"kind\":1},{\"name\":\"Cafe\",\"bars\":3,\"kind\":0},{\"name\":\"Far\",\"bars\":1,\"kind\":1}]}");
    std::vector<Found> w; add(w, "a\"b\\c\n\x7f</script>", -50, setup_page::OPEN); CHECK(json(w, false) == "{\"busy\":false,\"nets\":[{\"name\":\"a\\u0022b\\u005cc\\u000a\\u007f</script>\",\"bars\":4,\"kind\":0}]}");      // a name cannot break out of the list
    srand(6); for (int i = 0; i < 5000; i++) { add(v, std::string(1 + rand() % 2, 'a' + rand() % 26) + (char)('a' + rand() % 26), -30 - rand() % 65, rand() % 4); CHECK(v.size() <= MOST); for (size_t k = 1; k < v.size(); k++) CHECK(v[k - 1].rssi >= v[k].rssi); } CHECK(v.size() == MOST); }
  printf("%ld checks, %ld failed\n", checks, bad); return bad != 0;
}
