// ============================================================================
//  air.h - understands WiFi management frames, and watches them for trouble
//  Listening only. No Arduino code: test/test_logic.cpp feeds it made-up and
//  broken frames on a PC. Everything here lives in RAM and is gone at power-off.
// ============================================================================
#pragma once
#include <stdint.h>
#include <string.h>

namespace air {

enum Sec : uint8_t { OPEN, WEP, WPA, WPA2, WPA2_3, WPA3, OWE, ENTERPRISE };
inline const char* secName(uint8_t s) { static const char* const n[] = {"Open", "WEP", "WPA", "WPA2", "WPA2/3", "WPA3", "Enh. open", "Enterprise"}; return s < 8 ? n[s] : "?"; }
inline int secStrength(uint8_t s) { static const int8_t v[] = {0, 1, 2, 4, 5, 6, 3, 6}; return s < 8 ? v[s] : 0; }

struct Net {
  uint8_t bssid[6]; char ssid[33]; uint8_t ch, sec; int8_t rssi;
  bool wps, pmfCan, pmfMust, hidden, home; uint32_t seen;
};

enum Kind : uint8_t { OTHER, BEACON, PROBE_REPLY, DEAUTH };
struct Frame { Kind kind = OTHER; Net net{}; uint8_t from[6], to[6], bssid[6]; };

inline uint16_t le16(const uint8_t* p) { return p[0] | p[1] << 8; }

// The security suite list. Every length is checked, because anyone can transmit anything.
inline void rsn(const uint8_t* p, int n, Net& o, bool& psk, bool& sae, bool& ent, bool& owe) {
  if (n < 8) { psk = true; return; }                                    // short form means the defaults
  int i = 6, pair = le16(p + i); i += 2 + pair * 4;
  if (i + 2 > n) return;
  int akm = le16(p + i); i += 2;
  for (int k = 0; k < akm && i + 4 <= n; k++, i += 4) {
    if (p[i] != 0x00 || p[i + 1] != 0x0F || p[i + 2] != 0xAC) continue;
    switch (p[i + 3]) {
      case 2: case 4: case 6: psk = true; break;
      case 8: case 9: case 24: case 25: sae = true; break;
      case 18: owe = true; break;
      case 1: case 3: case 5: case 11: case 12: case 13: ent = true; break;
    }
  }
  if (i + 2 <= n) { uint16_t cap = le16(p + i); o.pmfMust = cap >> 6 & 1; o.pmfCan = o.pmfMust || (cap >> 7 & 1); }
}

// len is the frame without its 4-byte checksum. Returns false if it is not something we use.
inline bool parse(const uint8_t* d, int len, int8_t rssi, uint8_t ch, Frame& f) {
  if (len < 26) return false;
  uint8_t t = d[0];
  f.kind = t == 0x80 ? BEACON : t == 0x50 ? PROBE_REPLY : (t == 0xC0 || t == 0xA0) ? DEAUTH : OTHER;
  if (f.kind == OTHER) return false;
  memcpy(f.to, d + 4, 6); memcpy(f.from, d + 10, 6); memcpy(f.bssid, d + 16, 6);
  if (f.kind == DEAUTH) return true;
  if (len < 36) return false;
  Net& o = f.net; memset(&o, 0, sizeof o);
  memcpy(o.bssid, d + 16, 6); o.rssi = rssi; o.ch = ch;
  bool privacy = d[34] >> 4 & 1, wpa = false, haveRsn = false, psk = false, sae = false, ent = false, owe = false, name = false;
  for (int i = 36; i + 2 <= len;) {
    int id = d[i], n = d[i + 1]; const uint8_t* p = d + i + 2;
    if (i + 2 + n > len) break;                                         // cut short: keep what we have
    if (id == 0 && !name) {
      name = true; bool blank = true; int m = n > 32 ? 32 : n;
      for (int k = 0; k < m; k++) { if (p[k]) blank = false; o.ssid[k] = p[k] >= 32 && p[k] < 127 ? p[k] : '?'; }
      o.ssid[m] = 0; if (blank) { o.hidden = true; o.ssid[0] = 0; }
    } else if (id == 3 && n == 1 && p[0] >= 1 && p[0] <= 14) o.ch = p[0];
    else if (id == 48) { haveRsn = true; rsn(p, n, o, psk, sae, ent, owe); }
    else if (id == 221 && n >= 4 && p[0] == 0x00 && p[1] == 0x50 && p[2] == 0xF2) { if (p[3] == 1) wpa = true; if (p[3] == 4) o.wps = true; }
    i += 2 + n;
  }
  o.sec = ent ? ENTERPRISE : sae && psk ? WPA2_3 : sae ? WPA3 : owe ? OWE : haveRsn ? WPA2 : wpa ? WPA : privacy ? WEP : OPEN;
  return true;
}

enum Alert : uint8_t { NO_ALERT, KICK_STORM, FAKE_TWIN, NEW_TWIN, CANARY, FLOOD, KARMA, PWNA, ARP_SWAP, NEW_DEVICE, FOLLOWED, FLIPPER, ALERTS };
inline const char* alertTitle(uint8_t a) { static const char* const n[] = {"", "Kick-off storm", "Likely fake network", "New access point", "Decoy port touched", "Fake network flood", "One box, many names", "Pwnagotchi nearby", "Router address changed", "New device on your WiFi", "Tracker moving with you", "Flipper Zero nearby"}; return a < ALERTS ? n[a] : ""; }

constexpr int MAX_NETS = 160, MAX_TRUST = 12;

class Watch {
 public:
  Net nets[MAX_NETS]; int count = 0;
  uint32_t frames = 0, kicks = 0;
  char home[33] = ""; uint8_t homeSec = WPA2;
  uint8_t trust[MAX_TRUST][6]; int trusted = 0;
  // the alert waiting to be shown
  Alert alert = NO_ALERT; Net alertNet{}; bool alertHome = false; int alertCount = 0;
  int kickLimit = 10;                                                    // this many kick-off frames in 10 s is not normal

  void restart(uint32_t now) { count = 0; startedAt = now; memset(met, 0, sizeof met); newAt = 0; memset(news, 0, sizeof news); memset(liar, 0, sizeof liar); }
  void setHome(const char* ssid) { strncpy(home, ssid, 32); home[32] = 0; trusted = 0; count = 0; }
  bool isTrusted(const uint8_t* b) const { for (int i = 0; i < trusted; i++) if (!memcmp(trust[i], b, 6)) return true; return false; }
  bool addTrust(const uint8_t* b) { if (isTrusted(b)) return false; if (trusted == MAX_TRUST) return false; memcpy(trust[trusted++], b, 6); return true; }
  int find(const uint8_t* b) const { for (int i = 0; i < count; i++) if (!memcmp(nets[i].bssid, b, 6)) return i; return -1; }

  // Returns true when this is a network it had not met before.
  bool feed(const uint8_t* d, int len, int8_t rssi, uint8_t ch, uint32_t now) {
    Frame f; frames++;
    if (!parse(d, len, rssi, ch, f)) return false;
    if (f.kind == DEAUTH) { kick(f, now); return false; }
    static const uint8_t PWN[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0xDE, 0xAD};              // the address every Pwnagotchi announces itself with
    if (!memcmp(f.from, PWN, 6)) { if (!pwnAt || now - pwnAt > 3600000) { pwnAt = now ? now : 1; raise(PWNA); alertNet = f.net; } return false; }
    if (f.kind == PROBE_REPLY) manyNames(f.net, now);
    Net& n = f.net; n.seen = now; n.home = home[0] && !strcmp(n.ssid, home);
    int i = find(n.bssid);
    if (i >= 0) {
      Net& o = nets[i];
      if (n.hidden && !o.hidden) { strcpy(n.ssid, o.ssid); n.hidden = false; n.home = o.home; }
      n.rssi = (int8_t)((o.rssi * 3 + n.rssi) / 4); bool changed = n.home && (!o.home || o.sec != n.sec);
      o = n; if (changed) twin(o); return false;
    }
    if (count == MAX_NETS) { i = 0; for (int k = 1; k < count; k++) if (nets[k].seen < nets[i].seen) i = k; } else i = count++;
    nets[i] = n; if (n.home) twin(n);
    return firstTime(n, now);
  }
  int kicksNow(uint32_t now) const { int n = 0; for (uint32_t t : ring) if (t && now - t < 10000) n++; return n; }
  int tally(uint8_t sec) const { int n = 0; for (int i = 0; i < count; i++) n += nets[i].sec == sec; return n; }
  void clearAlert() { alert = NO_ALERT; }

  bool raise(Alert a) { if (alert != NO_ALERT) return false; alert = a; alertHome = false; memset(&alertNet, 0, sizeof alertNet); return true; }
  static constexpr int FLOOD_LIMIT = 40, NAME_LIMIT = 4;

 private:
  uint32_t startedAt = 0, met[128] = {0}, news[FLOOD_LIMIT] = {0}, pwnAt = 0, floodAt = 0, newAt = 0;
  struct Liar { uint8_t bssid[6]; uint8_t n; bool told; uint32_t name[NAME_LIMIT], seen; } liar[8] = {};
  static uint32_t hash(const void* p, int n) { const uint8_t* b = (const uint8_t*)p; uint32_t h = 2166136261u; while (n--) h = (h ^ *b++) * 16777619u; return h; }
  // Remembers 4096 addresses roughly, so a crowded place that overflows the list does not look new again and again.
  bool firstTime(const Net& n, uint32_t now) {
    uint32_t h = hash(n.bssid, 6); h ^= h >> 15; h &= 4095; if (met[h >> 5] >> (h & 31) & 1) return false;
    met[h >> 5] |= 1u << (h & 31);
    uint32_t oldest = news[newAt % FLOOD_LIMIT]; news[newAt++ % FLOOD_LIMIT] = now ? now : 1;       // when the 40th newest one appeared
    if (now - startedAt > 15000 && oldest && now - oldest < 5000 && (!floodAt || now - floodAt > 60000)) { floodAt = now; if (raise(FLOOD)) { alertCount = FLOOD_LIMIT; alertNet = n; } }
    return true;
  }
  // An honest access point answers with one name per address. A "karma" box says yes to any name that phones ask for.
  void manyNames(const Net& n, uint32_t now) {
    if (n.hidden) return;
    Liar* l = nullptr; for (Liar& x : liar) if (x.n && !memcmp(x.bssid, n.bssid, 6)) l = &x;
    if (!l) { l = &liar[0]; for (Liar& x : liar) if (x.seen < l->seen) l = &x; *l = Liar(); memcpy(l->bssid, n.bssid, 6); }
    l->seen = now; uint32_t h = hash(n.ssid, strlen(n.ssid)); for (int i = 0; i < l->n; i++) if (l->name[i] == h) return;
    if (l->n < NAME_LIMIT) l->name[l->n++] = h;
    if (l->n == NAME_LIMIT && !l->told && raise(KARMA)) { l->told = true; alertCount = NAME_LIMIT; alertNet = n; }
  }
  uint32_t ring[64] = {0}; int at = 0; uint32_t quietUntil = 0;
  void twin(const Net& n) {
    if (!trusted || isTrusted(n.bssid)) return;                          // nothing to compare with until you have joined once
    Alert a = secStrength(n.sec) < secStrength(homeSec) ? FAKE_TWIN : NEW_TWIN;
    if (alert != NO_ALERT && alert >= a && alert != KICK_STORM && a != FAKE_TWIN) return;
    alert = a; alertNet = n; alertHome = true;
  }
  void kick(const Frame& f, uint32_t now) {
    kicks++; ring[at++ & 63] = now ? now : 1;
    int n = kicksNow(now);
    if (n >= kickLimit && (int32_t)(now - quietUntil) >= 0) {
      quietUntil = now + 60000;                                          // one alert a minute is plenty
      if (alert == FAKE_TWIN) return;
      alert = KICK_STORM; alertCount = n; memset(&alertNet, 0, sizeof alertNet); memcpy(alertNet.bssid, f.bssid, 6);
      int i = find(f.bssid); if (i >= 0) alertNet = nets[i];
      alertHome = isTrusted(f.bssid) || (i >= 0 && nets[i].home);
    }
  }
};

// Which of the three channels that do not overlap is quietest? Neighbours count more when they are loud.
inline int quietest(const Net* n, int count, const uint32_t* packets, int* score) {
  static const int C[3] = {1, 6, 11}; int best = 0;
  for (int k = 0; k < 3; k++) {
    score[k] = 0;
    for (int i = 0; i < count; i++) { int d = n[i].ch - C[k]; if (d < 0) d = -d; if (d < 5) { int loud = n[i].rssi + 95; if (loud < 1) loud = 1; score[k] += loud * (5 - d) / 5; } }
    for (int c = 1; c <= 13; c++) { int d = c - C[k]; if (d < 0) d = -d; if (d < 3) score[k] += packets[c] / 10; }
    if (score[k] < score[best]) best = k;
  }
  return C[best];
}
}  // namespace air
