// Checks everything that is not hardware, on a PC.
// Build:  g++ -std=c++17 -O2 -I../src -I../../../shared test_logic.cpp -o t && ./t
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "hunt.h"
#include "air.h"
#include "backup.h"
#include "dojo.h"
#include "findings.h"
#include "findings_page.h"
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
  { // goodbyes: to = client, number and retry bit as given
    auto bye = [](uint8_t net, uint8_t client, uint16_t seq, bool retry, bool sealed = false) { V v = kick(net); v[1] = retry << 3 | sealed << 6; for (int i = 4; i < 10; i++) v[i] = client; v[22] = seq << 4; v[23] = seq >> 4; return v; };
    uint8_t mine[6] = {2, 0, 0, 0, 0, 1}; auto fresh = [&](Watch& w) { w.setHome("Home"); w.addTrust(mine); }; auto feed = [](Watch& w, const V& v, uint32_t t) { w.feed(v.data(), v.size(), -40, 6, t); };
    { static Watch w; fresh(w); uint32_t t = 5000; for (int e = 0; e < 5; e++, t += 1500) for (int r = 0; r < 8; r++) feed(w, bye(1, 9, 100 + e, r > 0), t + r * 4); CHECK(w.alert == NO_ALERT && w.kicksNow(t) == 5 && w.heardAt == 40); }      // five goodbyes, eight copies each
    { static Watch w; fresh(w); for (int e = 0; e < 10; e++) for (int r = 0; r < 8; r++) feed(w, bye(1, 9, 100 + e, r > 0), 5000 + e * 100 + r * 4); CHECK(w.alert == KICK_STORM && w.alertHome && w.storms == 1); }                              // ten different ones are a storm
    { static Watch w; fresh(w); for (int i = 0; i < 30; i++) feed(w, bye(1, 255, 0, false), 5000 + i * 50); CHECK(w.alert == KICK_STORM && w.alertCount == 30 && w.storm[0].when && w.storm[9].when && !w.storm[10].when); }                       // a tool that never changes the number, counted on while shown
    { static Watch w; fresh(w); for (int i = 0; i < 200; i++) feed(w, bye(1, 255, 0, true), 5000 + i * 40); CHECK(w.alert == KICK_STORM); }                                                                                                       // or that marks everything as a repeat
    { static Watch w; fresh(w); for (int i = 0; i < 40; i++) feed(w, bye(1, 9, i, false, true), 5000 + i * 50); CHECK(w.alert == NO_ALERT && w.kicks == 0 && w.heardAt == 40); }                                                                  // signed by the router
    { static Watch w; fresh(w); for (int i = 0; i < 19; i++) feed(w, bye(1 + i % 4, 9, i, false), 5000 + i * 50); CHECK(w.alert == NO_ALERT); feed(w, bye(4, 9, 50, false), 6100); CHECK(w.alert == KICK_STORM && w.alertCount == 20 && w.alertHome); }     // spread over four networks, yours included
    { static Watch w; fresh(w); feed(w, bye(1, 9, 1, false), 5000); for (int i = 0; i < 9; i++) feed(w, bye(7, 9, i, false), 5010 + i); CHECK(w.alert == NO_ALERT); feed(w, bye(7, 9, 10, false), 5100); CHECK(w.alert == KICK_STORM && !w.alertHome); } // the neighbor's, not yours
  }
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
  { // Merging: two adults agree, and the next parcel takes after both. The owner keeps everything a fork keeps.
    int tails = 0, starry = 0, like = 0; for (int i = 0; i < 4000; i++) {
      packet::Core c; c.fresh(i + 1); CHECK(!c.canPair() && !c.canFork()); c.p.xp[packet::GUARD] = 400; c.minutes(1); CHECK(c.p.form == critter::SENTRY && c.canPair() && !c.canFork()); c.p.g.coat = 2; c.p.g.tail = 3; c.p.friends = 5;
      critter::Partner m; m.kind = i & 1; m.form = m.kind ? critter::RANGER : critter::KITTLE; m.g.coat = 4; m.g.tail = i % 5; c.pair(m); CHECK(!c.canPair() && c.canFork() && c.p.hasMate); c.p.sum = checksum(c.p); CHECK(packet::valid(c.p));
      c.fork(i + 5); CHECK(c.p.generation == 2 && c.p.friends == 5 && !c.p.hasMate && !c.canFork() && c.p.parentA == critter::SENTRY && c.p.parentB == m.form && c.p.parentKind == m.kind && critter::known(c.p.g)); if (!m.kind) CHECK(c.p.g.tail);
      CHECK(c.p.xp[packet::GUARD] == 50 && c.p.xp[packet::SCOUT] == (m.kind ? 50u : 10u) && c.p.xp[packet::SCHOLAR] == 10); like += c.p.g.coat == 2 || c.p.g.coat == 4; starry += c.p.g.coat == 6; tails += c.p.g.tail == 3;
      c.minutes(5); CHECK(c.p.form == critter::NIBBLE); }
    CHECK(like > 2700 && like < 3300 && starry > 40 && starry < 130 && tails > 900);
    packet::Core c; c.fresh(3); c.p.xp[0] = 2000; c.p.g.coat = 5; c.p.g.tail = 1; c.minutes(1); c.fork(8); CHECK(c.p.g.coat == 5 && c.p.g.tail == 1);     // a plain fork looks the same
    // A pet from v0.3.0, saved by that version.
    static const char OLD[] = "load 32504150021164640001a01e0100070000000000040000003c00680100000000bc020000bc020000000000000000000021000000000000000000000000000000040000008ee2a7be54494b500100de00000000000000000001000100000000000501030000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000043eb64d59a21e173"; packet::Pet p; kit::Kit k; CHECK(backup::read(OLD, p, k) && p.form == critter::SENTRY && p.generation == 1 && p.age == 700 && p.friends == 7 && p.nets == 33 && k.bits == 222 && !p.hasMate && !p.g.coat && !p.g.tail);
    std::string b = OLD; for (size_t i = 5; i < b.size(); i++) { std::string x = b; x[i] = x[i] == '0' ? '1' : '0'; packet::Pet q; kit::Kit w; CHECK(!backup::read(x.c_str(), q, w)); } }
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
  { using namespace kit; Register r; r.clear(); r.v.learned = 1; auto id = [](int i, bool made) { static uint8_t m[6]; m[0] = made ? 0x12 : 0x10; m[5] = i; return m; };        // a full list still notices newcomers
    for (int i = 0; i < MAX_DEVICES; i++) CHECK(r.see(id(i, i == 7), i)); memcpy(r.v.gateway, id(0, false), 6); CHECK(!r.see(id(90, false), 1)); r.looked(); CHECK(!r.see(id(90, false), 1)); r.looked();
    for (int i = 20; i < MAX_DEVICES; i++) r.see(id(i, false), i); CHECK(r.see(id(90, false), 1) && r.v.count == MAX_DEVICES && r.find(id(7, true)) < 0 && r.find(id(90, false)) >= 0 && !r.see(id(90, false), 1));
    for (int i = 0; i < 40; i++) r.see(id(100 + i, false), i); CHECK(r.find(id(0, false)) == 0 && r.find(id(30, false)) >= 0 && r.find(id(1, false)) < 0); }
  { std::vector<uint8_t> d(300, 0); d[0] = d[1] = 1; d[2] = 6; d[28] = 0x10; d[33] = 9; d[236] = 99; d[237] = 130; d[238] = 83; d[239] = 99; d[240] = 0; d[241] = 12; d[242] = 2; d[245] = 53; d[246] = 1; d[247] = 3; d[248] = 255; uint8_t m[6] = {0};
    CHECK(lab::joining(d.data(), 300, m) && m[0] == 0x10 && m[5] == 9); d[247] = 5; CHECK(!lab::joining(d.data(), 300, m)); d[247] = 1; CHECK(lab::joining(d.data(), 300, m)); for (int n = 0; n < 248; n++) CHECK(!lab::joining(std::vector<uint8_t>(d.begin(), d.begin() + n).data(), n, m)); d[0] = 2; CHECK(!lab::joining(d.data(), 300, m));
    srand(8); for (int i = 0; i < 200000; i++) { d[0] = 1; for (int k = 240; k < 300; k++) d[k] = rand(); std::vector<uint8_t> x(d.begin(), d.begin() + 240 + rand() % 61); lab::joining(x.data(), x.size(), m); } }
  { using namespace kit; Register r; r.clear(); uint8_t a[6] = {0x10, 1, 2, 3, 4, 5}, b[6] = {0x12, 1, 2, 3, 4, 6}; CHECK(!r.see(a, 1)); r.v.learned = 1; CHECK(!r.see(a, 2) && r.see(b, 3) && !r.see(b, 3)); CHECK(!Register::random(a) && Register::random(b)); for (int i = 0; i < 500; i++) { a[5] = i; a[4] = i >> 8; r.see(a, i); } CHECK(r.v.count == MAX_DEVICES); }

  // The list of networks on the setup page
  { using namespace setup_page; std::vector<Found> v; CHECK(json(v, true) == "{\"busy\":true,\"nets\":[]}");
    add(v, "Far", -85, LOCKED); add(v, "Home", -70, LOCKED); add(v, "", -10, setup_page::OPEN); add(v, "Home", -40, LOCKED); add(v, "Home", -60, LOCKED); add(v, "Cafe", -65, setup_page::OPEN); add(v, std::string(33, 'x'), -20, setup_page::OPEN);
    CHECK(v.size() == 3 && v[0].name == "Home" && v[0].rssi == -40 && v[1].name == "Cafe" && v[2].name == "Far"); CHECK(json(v, false) == "{\"busy\":false,\"nets\":[{\"name\":\"Home\",\"bars\":4,\"kind\":1},{\"name\":\"Cafe\",\"bars\":3,\"kind\":0},{\"name\":\"Far\",\"bars\":1,\"kind\":1}]}");
    std::vector<Found> w; add(w, "a\"b\\c\n\x7f</script>", -50, setup_page::OPEN); CHECK(json(w, false) == "{\"busy\":false,\"nets\":[{\"name\":\"a\\u0022b\\u005cc\\u000a\\u007f</script>\",\"bars\":4,\"kind\":0}]}");      // a name cannot break out of the list
    srand(6); for (int i = 0; i < 5000; i++) { add(v, std::string(1 + rand() % 2, 'a' + rand() % 26) + (char)('a' + rand() % 26), -30 - rand() % 65, rand() % 4); CHECK(v.size() <= MOST); for (size_t k = 1; k < v.size(); k++) CHECK(v[k - 1].rssi >= v[k].rssi); } CHECK(v.size() == MOST); }
  // The Fix-it page: names, marks, the PIN, and what the page is sent
  { using namespace findings; packet::Core core; core.fresh(1); kit::Locker l; l.fresh(1); kit::Register r; r.clear(); Book k; k.clear(); static Watch w; w.setHome("Home \"5\""); Daily td; td.clear(); Pet p{core, l.k, r, k, w, td};
    uint8_t a[6] = {0x10, 0xAB, 2, 3, 4, 5}, b[6] = {0x12, 1, 2, 3, 4, 6}; r.see(a, 0xC0A80102); r.see(b, 0xC0A80103); const char *A = "10ab02030405", *B = "120102030406";
    k.result(a, 1 << 7 | 1 << 3, 100, r); CHECK(r.v.d[0].open == (1 << 7 | 1 << 3) && k.v.n[0].checked == 100 && !k.v.n[0].gone); Check c; critter::Look look; auto js = [&] { return json(p, c, 200, critter::IDLE, look, "#112233", "#445566"); }; auto has = [&](const char* s) { return js().find(s) != std::string::npos; };
    CHECK(has("\"grade\":\"C\",\"red\":1,\"yellow\":1")); CHECK(has("Home \\u00225\\u0022")); CHECK(act(p, "fine", A, 7, true, "") && has("\"grade\":\"A\",\"red\":0,\"yellow\":1")); CHECK(act(p, "fine", A, 7, false, "") && has("\"grade\":\"C\""));
    { Left t = left(r, k); CHECK(t.red == 1 && t.yellow == 1 && !strcmp(t.first, "MQTT")); act(p, "fine", A, 7, true, ""); CHECK(left(r, k).red == 0 && !*left(r, k).first); act(p, "fine", A, 7, false, ""); }
    { Daily q; q.clear(); CHECK(q.refresh(500, r, k) && q.waiting() && q.risk() == 2 && lab::SERVICES[q.v.serv].port == 1883 && !q.refresh(500, r, k) && !q.refresh(0, r, k)); act(p, "fine", A, 7, true, ""); CHECK(q.refresh(500, r, k) && q.v.done && !q.waiting() && !q.risk()); CHECK(!q.refresh(500, r, k) && !q.refresh(0, r, k));      // done for today, although one is left
      CHECK(q.refresh(501, r, k) && q.waiting() && q.risk() == 1); act(p, "fine", A, 3, true, ""); CHECK(q.refresh(501, r, k) && q.v.done && q.refresh(502, r, k) && !q.waiting() && q.v.serv == NOTHING && !q.refresh(502, r, k)); act(p, "fine", A, 3, false, ""); CHECK(q.refresh(502, r, k) && q.waiting()); act(p, "fine", A, 7, false, "");
      q.v.sum = kit::checksum(q.v); CHECK(findings::valid(q.v)); td = q; CHECK(has("\"first\":{\"id\":\"10ab02030405\",\"bit\":3,\"done\":false}")); td.clear(); CHECK(has("\"first\":null")); }
    { kit::Register r2; r2.clear(); Book k2; k2.clear(); Daily q; q.clear(); uint8_t m[6] = {4}; for (int i = 0; i < 6; i++) { m[5] = i; r2.see(m, i); r2.v.d[i].open = 1 << 7 | 1 << 3; } int same = 0; uint8_t was[6] = {0}; for (int d = 1; d < 400; d++) { q.refresh(d, r2, k2); CHECK(q.waiting() && q.risk() == 2); same += !memcmp(was, q.v.mac, 6); memcpy(was, q.v.mac, 6); } CHECK(same == 0); r2.drop(q.v.mac); CHECK(q.refresh(399, r2, k2) && q.waiting()); }   // not the same one two days running
    CHECK(act(p, "name", A, -1, false, "  Hub \"</script>\\ ") && !strcmp(k.name(a), "Hub \"</script>\\") && has("Hub \\u0022</script>\\u005c")); k.result(a, 1 << 3, 300, r); CHECK(k.v.n[0].gone == 1 << 7 && has("\"grade\":\"A\"")); k.result(a, 1 << 7, 400, r); CHECK(k.v.n[0].gone == 1 << 3);
    for (const char* bad_ : {"", "10ab0203040", "10AB02030405", "10ab0203040g", "10ab020304050", "ffffffffffff", "wifi"}) { CHECK(!act(p, "name", bad_, 0, true, "x")); CHECK(!act(p, "forget", bad_, 0, true, "")); } CHECK(!act(p, "fine", A, -1, true, "") && !act(p, "fine", A, lab::NSERV, true, "") && !act(p, "fine", "wifi", 3, true, "") && !act(p, "nonsense", A, 1, true, "")); CHECK(act(p, "fine", "wifi", 1, true, "") && k.v.airFine == 2);
    for (int i = 0; i < 30; i++) l.write(1 + i % (ALERTS - 1), "a \"detail\"", 1000 + i); CHECK(act(p, "done", "30", 0, true, "") && l.k.log[0].kind & kit::DONE && kit::kind(l.k.log[0]) == 1 + 29 % (ALERTS - 1)); CHECK(act(p, "done", "7", 0, true, "") && l.k.log[23].kind & kit::DONE); CHECK(act(p, "done", "7", 0, false, "") && !(l.k.log[23].kind & kit::DONE)); for (const char* n : {"6", "0", "31", "", "-1", "9999999999", "3x"}) CHECK(!act(p, "done", n, 0, true, "")); l.write(2, "new", 1); CHECK(l.k.log[1].kind & kit::DONE && !(l.k.log[0].kind & kit::DONE));
    l.k.sum = kit::checksum(l.k); CHECK(kit::valid(l.k)); CHECK(act(p, "forget", A, 0, false, "") && r.v.count == 1 && k.find(a) < 0 && !memcmp(r.v.d[0].mac, b, 6) && !act(p, "forget", A, 0, false, "")); CHECK(act(p, "name", B, 0, false, "x"));
    char n[NAME]; cleanName("Caf\xC3\xA9\n\x01 TV", n); CHECK(!strcmp(n, "Caf\xC3\xA9 TV")); cleanName("abcdefghijklmnopqrstuvw\xC3\xA9", n); CHECK(strlen(n) == 23); cleanName("\xFF\xC3", n); CHECK(!*n); srand(7); for (int i = 0; i < 200000; i++) { char t[40]; int m = rand() % 39; for (int j = 0; j < m; j++) t[j] = 1 + rand() % 255; t[m] = 0; cleanName(t, n); CHECK(strlen(n) < NAME); for (char* q = n; *q; q++) CHECK((uint8_t)*q >= 32); }
    k.v.sum = kit::checksum(k.v); CHECK(findings::valid(k.v)); { Notes v = k.v; v.n[3].name[NAME - 1] = 'x'; v.sum = kit::checksum(v); CHECK(!findings::valid(v)); v = k.v; v.count++; CHECK(!findings::valid(v)); }
    // A book as full as it gets, with devices coming and going
    for (int i = 0; i < 20000; i++) { uint8_t m[6] = {2, 0, 0, 0, 0, (uint8_t)(rand() % 200)}; r.see(m, rand()); if (rand() % 3 == 0) k.result(m, rand() & 0x7FFF, i, r); if (r.v.count == kit::MAX_DEVICES && rand() % 4 == 0) { uint8_t g[6]; memcpy(g, r.v.d[rand() % r.v.count].mac, 6); r.drop(g); if (rand() % 2) k.drop(g); } CHECK(k.v.count <= kit::MAX_DEVICES && r.v.count <= kit::MAX_DEVICES); if (r.find(m) >= 0) CHECK(k.of(m, r) && k.find(m) >= 0); }
    // Your own network: only access points you have joined, and the weakest of them
    CHECK(has("\"wifi\":{\"seen\":false")); uint8_t t1[6] = {2, 0, 0, 0, 0, 1}, t2[6] = {2, 0, 0, 0, 0, 2}; w.setHome("Home"); w.addTrust(t1); w.addTrust(t2); V f1 = beacon("Home", 1, 6, true, rsnIe({2, 8}, 0x80)), f2 = beacon("Home", 2, 6, true, join(rsnIe({2}, 0), wps)), f3 = beacon("Home", 3, 6, false);
    w.feed(f1.data(), f1.size(), -40, 6, 1); w.feed(f3.data(), f3.size(), -40, 6, 2); CHECK(has("\"seen\":true,\"sec\":4,\"wps\":false,\"pmf\":true")); w.feed(f2.data(), f2.size(), -40, 6, 3); CHECK(has("\"seen\":true,\"sec\":3,\"wps\":true,\"pmf\":false")); w.resume(9); CHECK(w.count == 3); }
  { packet::Core c; c.fresh(4); c.minutes(500); kit::Locker l; l.fresh(5); l.checkup(9, 'C', 1, 1, 1); packet::Pet p{}; kit::Kit k{}; std::string s = backup::write(c.p, l.k); CHECK(s.size() == backup::HEX_LEN + 5 && backup::read(s.c_str(), p, k) && p.age == 500 && k.past[0].grade == 'C'); CHECK(backup::read((" \r\n" + s + "\r\n").c_str(), p, k) && backup::read(s.c_str() + 5, p, k));
    p.age = 7; for (size_t i = 5; i < s.size(); i += 7) { std::string b = s; b[i] = b[i] == '0' ? '1' : '0'; CHECK(!backup::read(b.c_str(), p, k)); } CHECK(!backup::read("", p, k) && !backup::read("load ", p, k) && !backup::read((s + "0").c_str(), p, k) && !backup::read(s.substr(0, 99).c_str(), p, k) && p.age == 7); l.k.past[0].grade = '"'; CHECK(!backup::read(backup::write(c.p, l.k).c_str(), p, k)); }
  { findings::Gate g; uint32_t x = 5; auto rnd = [&] { return x = x * 1664525 + 1013904223; }; CHECK(!g.enter("", 0) && !g.knows("pet=")); g.open(rnd); CHECK(strlen(g.pin) == 6 && strlen(g.key) == 32); std::string pin = g.pin, ck = std::string("pet=") + g.key; std::string no = pin; no[0] = no[0] == '9' ? '0' : no[0] + 1;
    CHECK(g.knows(ck.c_str()) && g.knows(("a=b; " + ck + "; c=d").c_str()) && !g.knows(("x" + ck).c_str()) && !g.knows((ck + "0").c_str()) && !g.knows(ck.substr(0, 30).c_str()) && !g.knows("")); CHECK(!g.enter((pin + "0").c_str(), 0) && !g.enter(pin.substr(0, 5).c_str(), 0)); for (int i = 0; i < 3; i++) CHECK(!g.enter(no.c_str(), 1000));
    CHECK(g.locked(1000) && !g.enter(pin.c_str(), 1000) && !g.enter(pin.c_str(), 30999) && g.wrong == 5 && !g.used && g.enter(pin.c_str(), 31000) && g.used); g.close(); CHECK(!g.knows(ck.c_str()) && !g.enter("", 99999)); }
  // The page has advice for every port and every alert, and loads nothing from elsewhere
  { std::string page = findings::PAGE; char t[16]; size_t fix = page.find("const FIX"), al = page.find("const ALERT"); for (auto& s : lab::SERVICES) { snprintf(t, sizeof t, "\n%u: {", s.port); CHECK(page.find(t, fix) < al); } for (int i = 1; i < ALERTS; i++) { snprintf(t, sizeof t, "\n%d: [", i); CHECK(page.find(t, al) != std::string::npos); } CHECK(page.find("https://") == std::string::npos && page.find("innerHTML") == std::string::npos); }
  { lab::Report r; r.hosts = 2; r.h[0] = {1, 1 << 7 | 1 << 1}; r.h[1] = {2, 1 << 3}; r.h[0].fine = 1 << 7; uint32_t ip; int s; bool ok = false; CHECK(r.grade() == 'A' && r.findings() == 3 && r.finding(0, ip, s, &ok) && s == 3 && !ok && r.finding(2, ip, s, &ok) && s == 7 && ok && !r.finding(3, ip, s)); }
  { // Log hunt: four different lines that fit the screen, in order of time, and never the same trouble twice running.
    uint32_t r = 9; auto rnd = [&](uint32_t n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r % n; }; static hunt::Page p{{}, 0, "", -1}; long hit[hunt::NBAD] = {0}, at[4] = {0};
    for (int i = 0; i < 100000; i++) { int was = p.last; hunt::make(p, rnd); CHECK(p.last != was); hit[p.last]++; at[p.bad]++; for (int a = 0; a < 4; a++) { CHECK(strlen(p.line[a]) < 55 && p.line[a][2] == ':'); for (int b = 0; b < a; b++) { CHECK(strcmp(p.line[a] + 6, p.line[b] + 6)); CHECK(strncmp(p.line[a], p.line[b], 5) > 0); } } }
    for (long h : hit) CHECK(h > 3000); for (long h : at) CHECK(h > 23000); for (auto& t : hunt::BAD) CHECK(strlen(t.why) < 48); CHECK(hunt::patience(0) == 22000 && hunt::patience(99) == 9000); }
  { // The lock: its lights are right, and a player who only tries what still fits opens it nearly always.
    uint8_t a, b; auto judge = [&](const char* pin, const char* g) { uint8_t p[4], q[4]; for (int i = 0; i < 4; i++) { p[i] = pin[i] - '0'; q[i] = g[i] - '0'; } hunt::Lock::judge(p, q, a, b); return a * 10 + b; };
    CHECK(judge("1234", "1234") == 40 && judge("1234", "4321") == 4 && judge("1122", "2211") == 4 && judge("1123", "1111") == 20 && judge("1234", "5566") == 0 && judge("1213", "1121") == 12 && judge("6165", "6656") == 12);
    uint32_t r = 77; auto rnd = [&](uint32_t n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r % n; }; int opened = 0, tries = 0;
    for (int run = 0; run < 2000; run++) { hunt::Lock l; l.make(rnd); while (!l.over()) { uint8_t g[4]; int from = rnd(1296); for (int n = 0; n < 1296; n++) { int v = (from + n) % 1296; for (uint8_t& d : g) { d = 1 + v % 6; v /= 6; } bool fits = true; for (int t = 0; t < l.tries; t++) { hunt::Lock::judge(g, l.tried[t], a, b); fits &= a == l.placed[t] && b == l.loose[t]; } if (fits) break; } int done = l.tries; for (int i = 0; i < 4; i++) { while (l.now[i] != g[i]) l.turn(); CHECK(l.next() == (i == 3)); } CHECK(l.tries == done + 1); } opened += l.open; tries += l.tries; }
    printf("crack the lock: opened %.1f%%, %.1f tries\n", opened / 20.0, tries / 2000.0); CHECK(opened > 1900); }
  { packet::Core c; c.fresh(3); c.p.logBest = 12; c.p.lockBest = 4; c.fork(9); CHECK(c.p.logBest == 12 && c.p.lockBest == 4); c.fresh(5); CHECK(c.p.logBest == 12); packet::Core n; n.fresh(1); CHECK(!n.p.logBest && !n.p.lockBest); }
  printf("%ld checks, %ld failed\n", checks, bad); return bad != 0;
}
