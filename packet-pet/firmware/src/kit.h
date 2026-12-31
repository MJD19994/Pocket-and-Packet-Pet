// ============================================================================
//  kit.h - what Packet Pet owns and remembers: bits (its money), hats, themes,
//  badges, daily quests, the alert log, checkup history and your device list.
//  No Arduino code: test/test_logic.cpp checks it on a PC.
// ============================================================================
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "critter.h"

namespace kit {

enum Badge : uint8_t { B_BOOT, B_ADULT, B_MASTER, B_FORK, B_NETS100, B_NETS1000, B_GUARD10, B_GRADEA, B_FIXED, B_CAUGHT, B_STREAK10, B_DAILY10, B_BITS, B_WALL20, B_WALL50, B_TAGS, B_FRIEND, B_WEEK, B_LOG20 = 20, B_LOCK5, BADGES };   // 18 and 19 are for friends
static const char* const BADGE[BADGES] = {"First boot", "Specialist", "Master class", "Forked", "100 networks", "1,000 networks", "Ten hours on guard", "Checkup grade A", "Fixed a finding", "First alert", "Ten in a row", "Perfect daily ten", "Bit perfect", "Firewall: 20", "Firewall: 50", "Tag spotter", "Made a friend", "Seven day streak", "Friends", "Friends", "Log hunt: 20", "Cracked it in five"};
enum Quest : uint8_t { Q_NETS, Q_GUARD, Q_ANSWERS, Q_CHECKUP, Q_WALL, Q_BITS, Q_TAGS, Q_DAILY, QUESTS };
struct QuestInfo { const char* text; uint8_t goal, pay; };
static const QuestInfo QUEST[QUESTS] = {{"Meet 15 new networks", 15, 8}, {"Guard for 30 minutes", 30, 10}, {"10 right answers", 10, 8}, {"Run a checkup", 1, 12}, {"Score 10 in Firewall", 10, 8}, {"Flip 5 numbers", 5, 8}, {"Watch for tags 10 min", 10, 8}, {"Do the daily ten", 1, 8}};
struct Ware { const char* name; uint16_t price; };
static const Ware HATS[critter::HAT_COUNT] = {{"No hat", 0}, {"Bow", 30}, {"Party hat", 40}, {"Beanie", 40}, {"Straw hat", 60}, {"Crown", 300}, {"Flower", 30}, {"Wizard hat", 150}, {"Glasses", 80}};
constexpr int THEMES = 5; static const Ware THEME[THEMES] = {{"Midnight", 0}, {"Terminal", 60}, {"Amber CRT", 60}, {"Vapor", 90}, {"Paper", 90}};

struct Line { uint32_t when; uint8_t kind; char text[35]; };               // when = seconds since 1970, 0 = clock not set
struct Past { uint32_t when; uint8_t grade, hosts, red, yellow; };
constexpr int LINES = 24, PASTS = 8;
constexpr uint8_t DONE = 0x80;                                                // set in Line.kind once you mark an alert as done on the Fix-it page
inline uint8_t kind(const Line& l) { return l.kind & ~DONE; }

struct Kit {
  uint32_t magic; uint16_t version, bits; uint32_t badges, guardMin;
  uint16_t hats, themes; uint8_t hat, theme, forks, questsDone;
  uint8_t quest[3], got[3], paid[3], dailyDone; uint16_t streak, wallBest; uint32_t today;
  Line log[LINES]; uint32_t logged; Past past[PASTS]; uint32_t rng, sum;
};
constexpr uint32_t MAGIC = 0x504B4954;
template <class T> uint32_t checksum(const T& k) { const uint8_t* b = (const uint8_t*)&k; uint32_t h = 2166136261u; for (size_t i = 0; i < offsetof(T, sum); i++) h = (h ^ b[i]) * 16777619u; return h; }
inline bool valid(const Kit& k) {
  if (k.magic != MAGIC || k.version != 1 || k.sum != checksum(k) || k.hat >= critter::HAT_COUNT || k.theme >= THEMES) return false;
  for (uint8_t q : k.quest) if (q >= QUESTS) return false;
  for (const Line& l : k.log) if (l.text[34]) return false;
  return true;
}

class Locker {
 public:
  Kit k{}; uint8_t news = 255;
  void fresh(uint32_t seed) { memset(&k, 0, sizeof k); k.magic = MAGIC; k.version = 1; k.hats = k.themes = 1; k.bits = 10; k.rng = seed ? seed : 1; deal(); }
  uint32_t rnd(uint32_t n) { k.rng ^= k.rng << 13; k.rng ^= k.rng >> 17; k.rng ^= k.rng << 5; return k.rng % n; }
  void earn(int n) { k.bits = k.bits + n > 9999 ? 9999 : k.bits + n; }
  void badge(uint8_t b) { if (k.badges >> b & 1) return; k.badges |= 1u << b; news = b; earn(5); }
  static int count(uint32_t v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
  // day = any number that goes up once a day
  void day(uint32_t d) {
    if (d == k.today) return;
    if (d == k.today + 1 && k.questsDone) { if (++k.streak >= 7) badge(B_WEEK); } else k.streak = 0;
    k.today = d; deal();
  }
  void deal() { k.questsDone = k.dailyDone = 0; for (int i = 0; i < 3; i++) { bool again; do { k.quest[i] = rnd(QUESTS); again = false; for (int j = 0; j < i; j++) again |= k.quest[j] == k.quest[i]; } while (again); k.got[i] = k.paid[i] = 0; } }
  void did(Quest q, int n = 1) {
    for (int i = 0; i < 3; i++) if (k.quest[i] == q && !k.paid[i]) {
      int g = k.got[i] + n; k.got[i] = g > QUEST[q].goal ? QUEST[q].goal : g;
      if (k.got[i] == QUEST[q].goal) { k.paid[i] = 1; earn(QUEST[q].pay); if (k.paid[0] && k.paid[1] && k.paid[2]) { k.questsDone = 1; earn(15); } }
    }
  }
  bool buy(uint16_t& owned, int i, int price) { if (owned >> i & 1) return true; if (k.bits < price) return false; k.bits -= price; owned |= 1 << i; return true; }
  // ---- alert log, newest first ----
  void write(uint8_t kind, const char* text, uint32_t when) {
    for (int i = LINES - 1; i > 0; i--) k.log[i] = k.log[i - 1];
    Line& l = k.log[0]; memset(&l, 0, sizeof l); l.when = when; l.kind = kind; strncpy(l.text, text, 34); k.logged++;
  }
  int lines() const { return k.logged > LINES ? LINES : k.logged; }
  void checkup(uint32_t when, char grade, int hosts, int red, int yellow) {
    if (grade == 'A') badge(B_GRADEA);
    if (k.past[0].grade && red < k.past[0].red) badge(B_FIXED);
    for (int i = PASTS - 1; i > 0; i--) k.past[i] = k.past[i - 1];
    k.past[0] = {when, (uint8_t)grade, (uint8_t)hosts, (uint8_t)red, (uint8_t)yellow};
  }
};

// ---- your devices, told apart by hardware address ----
struct Device { uint8_t mac[6]; uint16_t open; uint32_t ip; };
constexpr int MAX_DEVICES = 48;
struct Devices { uint32_t magic; uint8_t count, learned, gateway[6]; Device d[MAX_DEVICES]; uint32_t sum; };
inline bool valid(const Devices& v) { return v.magic == MAGIC && v.count <= MAX_DEVICES && v.sum == checksum(v); }
// New devices that still have to get their alert: a Checkup may find them, or another alert may be on screen. Saved, so a restart loses none.
struct Untold { uint32_t magic; uint8_t count, spare[3]; struct { uint8_t mac[6]; uint16_t spare; uint32_t ip; } d[8]; uint32_t sum; };
inline bool valid(const Untold& v) { return v.magic == MAGIC && v.count <= 8 && v.sum == checksum(v); }
class Register {
 public:
  Devices v{}; uint8_t age[MAX_DEVICES] = {0};              // age: complete looks around since this one last answered. Not saved.
  void clear() { memset(&v, 0, sizeof v); v.magic = MAGIC; memset(age, 0, sizeof age); }
  void looked() { for (uint8_t& a : age) if (a < 255) a++; }
  int find(const uint8_t* mac) const { for (int i = 0; i < v.count; i++) if (!memcmp(v.d[i].mac, mac, 6)) return i; return -1; }
  // Returns true when this one is new and the list had already been learned.
  bool see(const uint8_t* mac, uint32_t ip) {
    int i = find(mac); if (i >= 0) { v.d[i].ip = ip; age[i] = 0; return false; }
    if (v.count == MAX_DEVICES) {                           // full: the one gone longest makes room, made-up addresses first
      int old = -1, best = 1; for (int k = 0; k < v.count; k++) { int s = age[k] < 2 || !memcmp(v.d[k].mac, v.gateway, 6) ? 0 : age[k] + (random(v.d[k].mac) ? 256 : 0); if (s > best) { best = s; old = k; } }
      if (old < 0) return false; drop(v.d[old].mac);
    }
    age[v.count] = 0;
    Device& d = v.d[v.count++]; memcpy(d.mac, mac, 6); d.ip = ip; d.open = 0; return v.learned;
  }
  void drop(const uint8_t* mac) { int i = find(mac); if (i < 0) return; for (v.count--; i < v.count; i++) { v.d[i] = v.d[i + 1]; age[i] = age[i + 1]; } memset(&v.d[v.count], 0, sizeof(Device)); }
  static bool random(const uint8_t* mac) { return mac[0] & 2; }           // phones make these up for privacy
};
}  // namespace kit
