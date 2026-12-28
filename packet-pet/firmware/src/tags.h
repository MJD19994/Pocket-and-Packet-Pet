// ============================================================================
//  tags.h - reads Bluetooth LE adverts and spots trackers that travel with you
//  Listening only. No Arduino code: test/test_logic.cpp feeds it broken adverts.
//  A tag is "following" when it is away from its owner and keeps turning up
//  after the WiFi around you has changed completely, so you must have moved.
// ============================================================================
#pragma once
#include <stdint.h>
#include <string.h>

namespace tags {

enum Type : uint8_t { NOTHING, AIRTAG, FINDMY, SMARTTAG, TILE, GOOGLE, CHIPOLO, OTHER_TAG, FLIPPER };
inline const char* typeName(uint8_t t) { static const char* const n[] = {"", "AirTag", "Find My item", "Samsung SmartTag", "Tile", "Google Find Hub tag", "Chipolo", "Tracker", "Flipper Zero"}; return t < 9 ? n[t] : "?"; }
struct Advert { Type type = NOTHING; bool away = false; };       // away = it says that its owner is not near (or cannot say)

inline Advert parse(const uint8_t* d, int len) {
  Advert a;
  for (int i = 0; i + 1 < len;) {
    int n = d[i]; if (n < 1 || i + 1 + n > len) break;                    // every length is checked
    uint8_t t = d[i + 1]; const uint8_t* p = d + i + 2; int m = n - 1; i += 1 + n;
    if (t == 0xFF && m >= 4 && p[0] == 0x4C && p[1] == 0x00 && p[2] == 0x12) {   // Apple, "offline finding"
      if (p[3] == 0x19 && m >= 5) { int k = p[4] >> 4 & 3; if (k) { a.type = k == 1 ? AIRTAG : FINDMY; a.away = true; } }   // kind 0 is a phone or laptop
    } else if (t == 0x16 && m >= 2) {
      int id = p[0] | p[1] << 8;
      if (id == 0xFCB2) { a.type = OTHER_TAG; a.away = m < 4 || !(p[3] & 1); }            // the shared Apple and Google format
      if (id == 0xFD5A) { a.type = SMARTTAG; a.away = true; }
      if (id == 0xFEAA && m >= 3 && (p[2] == 0x40 || p[2] == 0x41)) { a.type = GOOGLE; a.away = p[2] == 0x41; }
      if (id == 0xFEED || id == 0xFEEC || id == 0xFD84) { a.type = TILE; a.away = true; }
      if (id == 0xFE33) { a.type = CHIPOLO; a.away = true; }
    } else if (t == 0x02 || t == 0x03) {
      for (int k = 0; k + 1 < m; k += 2) {
        int id = p[k] | p[k + 1] << 8;
        if (id >= 0x3081 && id <= 0x3083) a.type = FLIPPER;
        if (a.type == NOTHING && (id == 0xFEED || id == 0xFEEC || id == 0xFD84)) { a.type = TILE; a.away = true; }
        if (a.type == NOTHING && id == 0xFD5A) { a.type = SMARTTAG; a.away = true; }
        if (a.type == NOTHING && id == 0xFE33) { a.type = CHIPOLO; a.away = true; }
      }
    } else if ((t == 0x08 || t == 0x09) && m >= 8 && !memcmp(p, "Flipper ", 8)) a.type = FLIPPER;
  }
  return a;
}

struct Tag { uint8_t mac[6]; uint8_t type; bool away, ignore, told; int8_t rssi; uint16_t place, places; uint32_t first, seen; };
constexpr int MAX_TAGS = 32, MARKS = 12;
constexpr uint32_t FOLLOW_MS = 10 * 60000;

class Tracker {
 public:
  Tag t[MAX_TAGS]; int count = 0; uint16_t place = 0;
  void clear() { count = 0; place = 0; marks = 0; }
  int find(const uint8_t* mac) const { for (int i = 0; i < count; i++) if (!memcmp(t[i].mac, mac, 6)) return i; return -1; }

  enum News : uint8_t { NO_NEWS, NEW_TAG, FOLLOWING, NEW_FLIPPER };
  News feed(const uint8_t* mac, const uint8_t* d, int len, int8_t rssi, uint32_t now, int* which = nullptr) {
    Advert a = parse(d, len); if (a.type == NOTHING) return NO_NEWS;
    int i = find(mac); bool fresh = i < 0;
    if (fresh) {
      if (count < MAX_TAGS) i = count++; else { i = 0; for (int k = 1; k < count; k++) if (t[k].seen < t[i].seen) i = k; }
      t[i] = {}; memcpy(t[i].mac, mac, 6); t[i].first = now; t[i].rssi = rssi; t[i].place = place; t[i].places = 1;
    }
    Tag& g = t[i]; g.type = a.type; g.away = a.away; g.seen = now; g.rssi = (int8_t)((g.rssi * 2 + rssi) / 3);
    if (which) *which = i;
    if (g.place != place) { g.place = place; if (g.places < 60000) g.places++; }
    if (g.type == FLIPPER) return fresh ? NEW_FLIPPER : NO_NEWS;
    if (g.away && !g.ignore && !g.told && g.places >= 2 && now - g.first >= FOLLOW_MS) { g.told = true; return FOLLOWING; }
    return fresh ? NEW_TAG : NO_NEWS;
  }
  // The access points around you right now, as hashes. None in common with last time = you are somewhere else.
  void surroundings(const uint32_t* h, int n) {
    if (n < 2) return;                                                    // too few to tell
    bool same = marks == 0; for (int i = 0; i < n; i++) for (int k = 0; k < marks; k++) same |= h[i] == mark[k];
    if (!same) place++;
    marks = n > MARKS ? MARKS : n; memcpy(mark, h, marks * sizeof *h);
  }
 private:
  uint32_t mark[MARKS]; int marks = 0;
};
inline uint32_t hashMac(const uint8_t* m) { uint32_t h = 2166136261u; for (int i = 0; i < 6; i++) h = (h ^ m[i]) * 16777619u; return h; }
}  // namespace tags
