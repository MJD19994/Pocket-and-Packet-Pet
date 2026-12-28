// ============================================================================
//  findings.h - what stands behind the Fix-it page: your names for devices, what
//  you marked as fine, the PIN, and the JSON that the page shows.
//  The names and marks are saved apart from the device list, so an update keeps
//  the pet, the WiFi details and the devices that are already on the board.
//  No Arduino code: test/test_logic.cpp checks it on a PC.
// ============================================================================
#pragma once
#include <stdio.h>
#include <string>
#include "air.h"
#include "critter.h"
#include "kit.h"
#include "lab.h"
#include "packet_core.h"

namespace findings {
constexpr int NAME = 25;                                       // 24 bytes and the end
struct Note { uint8_t mac[6]; char name[NAME]; uint8_t spare; uint16_t fine, gone; uint32_t checked; };   // fine, gone: one bit per service in lab.h
struct Notes { uint32_t magic; uint8_t version, count, airFine, spare; Note n[kit::MAX_DEVICES]; uint32_t sum; };
constexpr uint32_t MAGIC = 0x504B4E31;
inline bool valid(const Notes& v) {
  if (v.magic != MAGIC || v.version != 1 || v.count > kit::MAX_DEVICES || v.sum != kit::checksum(v)) return false;
  for (const Note& n : v.n) if (n.name[NAME - 1]) return false;
  return true;
}
// Keeps whole UTF-8 letters only, no control characters, and cuts at the end of a letter.
inline void cleanName(const char* s, char* out) {
  int n = 0; const uint8_t* p = (const uint8_t*)s; while (*p == ' ') p++;
  while (*p) {
    int len = *p < 0x80 ? 1 : *p >= 0xC2 && *p < 0xE0 ? 2 : (*p & 0xF0) == 0xE0 ? 3 : *p >= 0xF0 && *p < 0xF5 ? 4 : 0; bool ok = len && *p >= 32 && *p != 127;
    for (int i = 1; ok && i < len; i++) ok = (p[i] & 0xC0) == 0x80;
    if (!ok) { p++; continue; }
    if (n + len > NAME - 1) break;
    memcpy(out + n, p, len); n += len; p += len;
  }
  while (n && out[n - 1] == ' ') n--;
  memset(out + n, 0, NAME - n);
}

class Book {
 public:
  Notes v{};
  void clear() { memset(&v, 0, sizeof v); v.magic = MAGIC; v.version = 1; }
  int find(const uint8_t* mac) const { for (int i = 0; i < v.count; i++) if (!memcmp(v.n[i].mac, mac, 6)) return i; return -1; }
  uint16_t fine(const uint8_t* mac) const { int i = find(mac); return i < 0 ? 0 : v.n[i].fine; }
  const char* name(const uint8_t* mac) const { int i = find(mac); return i < 0 ? "" : v.n[i].name; }
  void drop(const uint8_t* mac) { int i = find(mac); if (i < 0) return; v.n[i] = v.n[--v.count]; memset(&v.n[v.count], 0, sizeof(Note)); }
  // The note of a device on the list. There are as many notes as devices, so a full book holds one of a device that is gone.
  Note* of(const uint8_t* mac, const kit::Register& r) {
    int i = find(mac); if (i >= 0) return &v.n[i];
    if (r.find(mac) < 0) return nullptr;
    if (v.count == kit::MAX_DEVICES) for (int k = 0; k < v.count; k++) if (r.find(v.n[k].mac) < 0) { drop(v.n[k].mac); break; }
    if (v.count == kit::MAX_DEVICES) return nullptr;
    Note& n = v.n[v.count++]; memset(&n, 0, sizeof n); memcpy(n.mac, mac, 6); return &n;
  }
  // After a check: remembers the time, and which ports have stopped answering.
  void result(const uint8_t* mac, uint16_t open, uint32_t when, kit::Register& r) {
    int d = r.find(mac); if (d < 0) return;
    if (Note* n = of(mac, r)) { n->gone = (n->gone | r.v.d[d].open) & ~open; n->checked = when; }
    r.v.d[d].open = open;
  }
};

// ---- the PIN on the pet's screen, and the key that a browser gets for it ----
class Gate {
 public:
  static constexpr int TRIES = 5; static constexpr uint32_t LOCK_MS = 30000;
  char pin[7] = "", key[33] = ""; int wrong = 0; bool used = false;
  template <class Random> void open(Random random) { snprintf(pin, sizeof pin, "%06lu", (unsigned long)(random() % 1000000)); for (int i = 0; i < 4; i++) snprintf(key + i * 8, 9, "%08lx", (unsigned long)random()); wrong = 0; lockedAt = 0; isLocked = used = false; }
  void close() { memset(pin, 0, sizeof pin); memset(key, 0, sizeof key); }
  bool locked(uint32_t now) { if (isLocked && now - lockedAt >= LOCK_MS) isLocked = false; return isLocked; }
  bool enter(const char* s, uint32_t now) {
    if (!pin[0] || locked(now)) return false;
    if (same(s, pin, 6)) { used = true; return true; }
    if (++wrong % TRIES == 0) { isLocked = true; lockedAt = now; }
    return false;
  }
  // Is our key in this Cookie header?
  bool knows(const char* cookies) const { if (!key[0]) return false; for (const char* p = cookies; (p = strstr(p, "pet=")); p += 4) if ((p == cookies || p[-1] == ' ' || p[-1] == ';') && same(p + 4, key, 32)) return true; return false; }
 private:
  uint32_t lockedAt = 0; bool isLocked = false;
  static bool same(const char* a, const char* b, size_t n) { if (strcspn(a, "; ") != n) return false; uint8_t d = 0; for (size_t i = 0; i < n; i++) d |= a[i] ^ b[i]; return !d; }
};

// ---- one device checked again from the page ----
struct Check { enum State : uint8_t { NONE, BUSY, DONE, SILENT, MOVED }; uint8_t state = NONE, mac[6] = {0}, closed = 0; };

// What is left to do: open ports that you have not marked as fine. first: the riskiest one.
struct Left { int red = 0, yellow = 0; const char* first = ""; };
inline Left left(const kit::Register& r, const Book& b) {
  Left l; for (int i = 0; i < r.v.count; i++) { uint16_t o = r.v.d[i].open; if (o) o &= ~b.fine(r.v.d[i].mac); for (int s = 0; o && s < lab::NSERV; s++) if (o >> s & 1) { if (lab::SERVICES[s].risk == 2 && !l.red++) l.first = lab::SERVICES[s].name; l.yellow += lab::SERVICES[s].risk == 1; } }
  return l;
}

// ---- "Fix this first": one finding a day, so a long list feels manageable ----
struct Pick { uint32_t magic, day; uint8_t mac[6], serv, done; uint32_t sum; };          // serv = 255: nothing picked
constexpr uint32_t PICK_MAGIC = 0x504B4631; constexpr uint8_t NOTHING = 255;
inline bool valid(const Pick& v) { return v.magic == PICK_MAGIC && (v.serv < lab::NSERV || v.serv == NOTHING) && v.sum == kit::checksum(v); }
class Daily {
 public:
  Pick v{};
  void clear() { memset(&v, 0, sizeof v); v.magic = PICK_MAGIC; v.serv = NOTHING; }
  bool waiting() const { return v.serv != NOTHING && !v.done; }
  int risk() const { return waiting() ? lab::SERVICES[v.serv].risk : 0; }
  // day: days since 1970, or 0 while the clock is not set. Then today's pick simply stays. True: something changed, so save it.
  bool refresh(uint32_t day, const kit::Register& r, const Book& b) {
    bool next = day && day != v.day, was = v.done; int d = v.serv == NOTHING ? -1 : r.find(v.mac);
    if (!next && v.done) return false;
    if (!next && d >= 0) { v.done = !((r.v.d[d].open & ~b.fine(v.mac)) >> v.serv & 1); return v.done != was; }
    Pick old = v; if (day) v.day = day; v.done = 0; v.serv = NOTHING; memset(v.mac, 0, 6);
    uint32_t best = 0;                                         // the riskiest, then chance, and yesterday's only when there is no other as risky
    for (int i = 0; i < r.v.count; i++) for (int s = 0; s < lab::NSERV; s++) {
      if (!((r.v.d[i].open & ~b.fine(r.v.d[i].mac)) >> s & 1) || !lab::SERVICES[s].risk) continue;
      uint32_t h = v.day * 2654435761u + s * 40503u; for (uint8_t x : r.v.d[i].mac) h = (h ^ x) * 16777619u;
      bool again = old.serv == s && !memcmp(old.mac, r.v.d[i].mac, 6); uint32_t score = (uint32_t)lab::SERVICES[s].risk << 30 | (uint32_t)!again << 29 | (h >> 4 | 1);
      if (score > best) { best = score; v.serv = s; memcpy(v.mac, r.v.d[i].mac, 6); }
    }
    return memcmp(&old, &v, offsetof(Pick, sum)) != 0;
  }
};

struct Pet { packet::Core& core; kit::Kit& kit; kit::Register& devices; Book& book; air::Watch& watch; Daily& daily; };

inline bool hexMac(const char* s, uint8_t* mac) { if (strlen(s) != 12) return false; for (int i = 0; i < 12; i++) { char c = s[i]; int x = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (x < 0) return false; mac[i / 2] = i & 1 ? mac[i / 2] | x : x << 4; } return true; }
// What a button on the page does. False: it makes no sense, and nothing was changed.
inline bool act(Pet p, const char* what, const char* id, int bit, bool on, const char* name) {
  if (!strcmp(what, "done")) {                                 // id = the alert's number since the pet was new
    uint32_t n = 0; if (!*id || strlen(id) > 9) return false; for (const char* c = id; *c; c++) { if (*c < '0' || *c > '9') return false; n = n * 10 + *c - '0'; }
    if (!n || n > p.kit.logged || p.kit.logged - n >= (uint32_t)kit::LINES) return false;
    uint8_t& k = p.kit.log[p.kit.logged - n].kind; k = on ? k | kit::DONE : k & ~kit::DONE; return true;
  }
  if (!strcmp(what, "fine") && !strcmp(id, "wifi")) { if (bit < 0 || bit > 2) return false; p.book.v.airFine = on ? p.book.v.airFine | 1 << bit : p.book.v.airFine & ~(1 << bit); return true; }
  uint8_t mac[6]; if (!hexMac(id, mac) || p.devices.find(mac) < 0) return false;
  if (!strcmp(what, "forget")) { p.devices.drop(mac); p.book.drop(mac); return true; }
  Note* n = p.book.of(mac, p.devices); if (!n) return false;
  if (!strcmp(what, "name")) { cleanName(name, n->name); return true; }
  if (!strcmp(what, "fine")) { if (bit < 0 || bit >= lab::NSERV) return false; n->fine = on ? n->fine | 1 << bit : n->fine & ~(1 << bit); return true; }
  return false;
}

inline void quote(std::string& o, const char* s) { char t[8]; o += '"'; for (; *s; s++) { uint8_t c = *s; if (c < 32 || c == '"' || c == '\\' || c == 127) { snprintf(t, sizeof t, "\\u%04x", c); o += t; } else o += (char)c; } o += '"'; }

// Everything the page shows. colors: body and accent, as in "#rrggbb".
inline std::string json(const Pet& p, const Check& c, uint32_t now, uint8_t mood, const critter::Look& look, const char* body, const char* accent) {
  std::string o; o.reserve(12000); char t[160]; const kit::Devices& v = p.devices.v; const kit::Kit& k = p.kit;
  auto add = [&](const char* f, auto... a) { snprintf(t, sizeof t, f, a...); o += t; };
  auto hex = [&](const uint8_t* m) { add("\"%02x%02x%02x%02x%02x%02x\"", m[0], m[1], m[2], m[3], m[4], m[5]); };
  const Left todo = left(p.devices, p.book); int red = todo.red, yellow = todo.yellow;
  add("{\"now\":%lu,\"last\":%lu,\"grade\":\"%c\",\"red\":%d,\"yellow\":%d,\"home\":", (unsigned long)now, (unsigned long)(k.past[0].grade ? k.past[0].when ? k.past[0].when : 1 : 0), lab::grade(red, yellow), red, yellow); quote(o, p.watch.home);
  const critter::Grid& g = critter::cached(p.core.p.form, (critter::Mood)mood, 0, look); o += ",\"pet\":{\"art\":\""; for (auto& row : g.p) for (uint8_t x : row) o += (char)('0' + x); add("\",\"colors\":[\"#06080e\",\"%s\",\"%s\",\"#ffffff\"],\"name\":\"%s\",\"level\":%d}", body, accent, critter::name(p.core.p.form), p.core.level());
  if (p.daily.v.serv != NOTHING) { int d = p.devices.find(p.daily.v.mac); o += ",\"first\":{\"id\":"; hex(p.daily.v.mac); add(",\"bit\":%u,\"done\":%s}", p.daily.v.serv, p.daily.v.done || (d >= 0 && !((p.devices.v.d[d].open & ~p.book.fine(p.daily.v.mac)) >> p.daily.v.serv & 1)) ? "true" : "false"); } else o += ",\"first\":null";
  o += ",\"services\":["; for (int s = 0; s < lab::NSERV; s++) add("%s[%u,\"%s\",%u]", s ? "," : "", lab::SERVICES[s].port, lab::SERVICES[s].name, lab::SERVICES[s].risk);
  o += "],\"devices\":[";
  for (int i = 0; i < v.count; i++) {
    const kit::Device& d = v.d[i]; int j = p.book.find(d.mac); static const Note NONE{}; const Note& n = j < 0 ? NONE : p.book.v.n[j];
    o += i ? ",{\"id\":" : "{\"id\":"; hex(d.mac); add(",\"num\":%lu,\"ip\":\"%u.%u.%u.%u\",\"router\":%d,\"priv\":%d", (unsigned long)d.ip, (unsigned)(d.ip >> 24), (unsigned)(d.ip >> 16 & 255), (unsigned)(d.ip >> 8 & 255), (unsigned)(d.ip & 255), !memcmp(d.mac, v.gateway, 6), kit::Register::random(d.mac));
    add(",\"open\":%u,\"fine\":%u,\"gone\":%u,\"checked\":%lu,\"name\":", d.open, n.fine, n.gone, (unsigned long)n.checked); quote(o, n.name); o += '}';
  }
  // Your own network, put together from all its access points: the weakest one counts.
  bool seen = false, wps = false, pmf = true; int sec = 0; for (int i = 0; i < p.watch.count; i++) { const air::Net& n = p.watch.nets[i]; if (!n.home || !p.watch.isTrusted(n.bssid)) continue; if (!seen || air::secStrength(n.sec) < air::secStrength(sec)) sec = n.sec; seen = true; wps |= n.wps; pmf &= n.pmfCan; }
  add("],\"wifi\":{\"seen\":%s,\"sec\":%d,\"wps\":%s,\"pmf\":%s,\"fine\":%u},\"alerts\":[", seen ? "true" : "false", sec, wps ? "true" : "false", pmf ? "true" : "false", p.book.v.airFine);
  int lines = k.logged > (uint32_t)kit::LINES ? kit::LINES : k.logged;
  for (int i = 0; i < lines; i++) { const kit::Line& l = k.log[i]; add("%s{\"n\":%lu,\"kind\":%u,\"done\":%s,\"when\":%lu,\"title\":\"%s\",\"text\":", i ? "," : "", (unsigned long)(k.logged - i), kit::kind(l), l.kind & kit::DONE ? "true" : "false", (unsigned long)l.when, air::alertTitle(kit::kind(l))); quote(o, l.text); o += '}'; }
  o += "],\"past\":["; for (int i = 0; i < kit::PASTS && k.past[i].grade; i++) { const kit::Past& q = k.past[i]; add("%s{\"when\":%lu,\"grade\":\"%c\",\"hosts\":%u,\"red\":%u,\"yellow\":%u}", i ? "," : "", (unsigned long)q.when, q.grade, q.hosts, q.red, q.yellow); }
  o += "],\"nets\":["; bool shown[air::MAX_NETS] = {false};
  for (int n = 0; n < p.watch.count && n < 60; n++) {          // strongest first
    int b = -1; for (int i = 0; i < p.watch.count; i++) if (!shown[i] && (b < 0 || p.watch.nets[i].rssi > p.watch.nets[b].rssi)) b = i;
    shown[b] = true; const air::Net& w = p.watch.nets[b]; add("%s{\"ch\":%u,\"sec\":%u,\"rssi\":%d,\"wps\":%d,\"home\":%d,\"name\":", n ? "," : "", w.ch, w.sec, w.rssi, w.wps, w.home); quote(o, w.hidden ? "" : w.ssid); o += '}';
  }
  add("],\"check\":{\"state\":%u,\"closed\":%u,\"id\":", c.state, c.closed); hex(c.mac); return o + "}}";
}
}  // namespace findings
