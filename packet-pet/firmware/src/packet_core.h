// ============================================================================
//  packet_core.h - Packet Pet's life. What you do with it decides what it becomes.
//  No Arduino code in here. Call minutes(n) with the time that has passed.
// ============================================================================
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "critter.h"

namespace packet {

enum Track : uint8_t { GUARD, SCOUT, SCHOLAR };
constexpr int XP_NIBBLE = 30, XP_BYTE = 120, XP_ADULT = 400, XP_MASTER = 1500;
constexpr int FUEL_EVERY = 14, MOOD_EVERY = 12;            // minutes per point: a full tank lasts about 23 hours
constexpr int GLITCH_AFTER = 24 * 60;                      // empty this long and it starts to glitch
constexpr int BUDGET_MAX = 30;                             // new networks that count, refilled one every 2 minutes

struct Pet {
  uint32_t magic; uint8_t version, form, fuel, mood, glitched, sound, bright, budget;
  uint16_t generation, friends, tEmpty, tFuel, tMood, tBudget, tVisit, tLab, streak, bestStreak;
  uint32_t age, xp[3], nets, answers, labs, alerts, rng;
  critter::Genes g, mate;                                    // what it looks like, and the pet it has merged with
  uint8_t hasMate, mateKind, mateForm, parentA, parentB, parentKind, logBest, lockBest, spare[12];     // best at Log hunt, and the fewest tries at the lock (0 = never opened)
  uint32_t sum;
};
// The save of v0.3 and before. Such a pet carries on: only the layout changes.
struct PetV2 {
  uint32_t magic; uint8_t version, form, fuel, mood, glitched, sound, bright, budget;
  uint16_t generation, friends, tEmpty, tFuel, tMood, tBudget, tVisit, tLab, streak, bestStreak;
  uint32_t age, xp[3], nets, answers, labs, alerts, rng, sum;
};
constexpr uint32_t MAGIC = 0x50415032;
template <class P> uint32_t checksum(const P& p) { const uint8_t* b = (const uint8_t*)&p; uint32_t h = 2166136261u; for (size_t i = 0; i < offsetof(P, sum); i++) h = (h ^ b[i]) * 16777619u; return h; }
inline bool valid(const Pet& p) { return p.magic == MAGIC && p.version == 3 && p.sum == checksum(p) && p.form >= critter::PARCEL && p.form <= critter::GLITCH && p.fuel <= 100 && p.mood <= 100 && critter::known(p.g) && critter::known(p.mate) && p.mateKind <= 1; }
// Reads a save of either version. False leaves out alone.
inline bool read(const void* data, size_t n, Pet& out) {
  if (n == sizeof(Pet)) { Pet p; memcpy(&p, data, n); if (!valid(p)) return false; out = p; return true; }
  PetV2 o; if (n != sizeof o) return false;
  memcpy(&o, data, n); if (o.magic != MAGIC || o.version != 2 || o.sum != checksum(o)) return false;
  Pet p; memset(&p, 0, sizeof p); memcpy(&p, &o, offsetof(PetV2, sum)); p.version = 3; p.sum = checksum(p); if (!valid(p)) return false;
  out = p; return true;
}

class Core {
 public:
  Pet p{};
  void fresh(uint32_t seed) {
    bool had = p.magic == MAGIC; uint16_t gen = had ? p.generation + 1 : 1; uint8_t logs = had ? p.logBest : 0, lock = had ? p.lockBest : 0;
    memset(&p, 0, sizeof p); p.magic = MAGIC; p.version = 3; p.form = critter::PARCEL; p.fuel = 60; p.mood = 70; p.sound = 1; p.bright = 160;
    p.budget = BUDGET_MAX; p.generation = gen; p.rng = seed ? seed : 1; p.tVisit = 60; p.tLab = 360; p.logBest = logs; p.lockBest = lock;
  }
  uint32_t rnd(uint32_t n) { p.rng ^= p.rng << 13; p.rng ^= p.rng >> 17; p.rng ^= p.rng << 5; return p.rng % n; }
  uint32_t total() const { return p.xp[0] + p.xp[1] + p.xp[2]; }
  int level() const { int l = 1; for (uint32_t need = 15, t = total(); t >= need && l < 99; l++) { t -= need; need += 10; } return l; }
  Track best() const { return p.xp[GUARD] >= p.xp[SCOUT] && p.xp[GUARD] >= p.xp[SCHOLAR] ? GUARD : p.xp[SCOUT] >= p.xp[SCHOLAR] ? SCOUT : SCHOLAR; }

  void minutes(uint32_t n) {
    if (n > 60 * 24 * 60) n = 60 * 24 * 60;
    while (n--) {
      p.age++;
      if (++p.tFuel >= FUEL_EVERY) { p.tFuel = 0; if (p.fuel) p.fuel--; }
      if (++p.tMood >= MOOD_EVERY) { p.tMood = 0; if (p.mood) p.mood--; }
      if (++p.tBudget >= 2) { p.tBudget = 0; if (p.budget < BUDGET_MAX) p.budget++; }
      if (p.tVisit < 60) p.tVisit++;
      if (p.tLab < 360) p.tLab++;
      if (p.fuel) p.tEmpty = 0; else if (p.tEmpty < 60000) p.tEmpty++;
      if (p.tEmpty >= GLITCH_AFTER) p.glitched = 1;
    }
    grow();
  }
  // ---- food and practice ----
  bool newNetwork() { p.nets++; if (!p.budget) return false; p.budget--; eat(3, 1); learn(SCOUT, 1); return true; }
  void guarded() { eat(1, 1); learn(GUARD, 1); }                         // each minute on guard
  void caught() { p.alerts++; eat(5, 10); learn(GUARD, 5); }
  bool labDone() { p.labs++; bool pay = p.tLab >= 360; if (pay) { p.tLab = 0; eat(25, 20); learn(GUARD, 20); } return pay; }
  void answer(bool right) {
    p.answers++;
    if (right) { if (++p.streak > p.bestStreak) p.bestStreak = p.streak; eat(4, 4); learn(SCHOLAR, 2 + (p.streak % 5 == 0 ? 3 : 0)); }
    else { p.streak = 0; learn(SCHOLAR, 1); if (p.mood > 2) p.mood -= 2; }
  }
  void watched() { eat(1, 1); learn(SCOUT, 1); }                         // each minute of watching for tags
  void trained(int n) { eat(n * 2, n * 2); learn(SCHOLAR, n); }          // the bit trainer and the Firewall game
  bool master() const { return total() >= XP_MASTER && !p.glitched; }
  void gifted() { eat(15, 10); }
  // ---- merging: two adults agree, and the next parcel takes after both ----
  bool grown() const { return total() >= XP_ADULT && !p.glitched; }
  bool canPair() const { return grown() && !p.hasMate; }
  void pair(const critter::Partner& m) { p.mate = m.g; p.hasMate = 1; p.mateKind = m.kind; p.mateForm = m.form; }
  bool canFork() const { return master() || (p.hasMate && grown()); }
  static int trackOf(uint8_t f) { return f >= critter::SENTRY && f <= critter::ORACLE ? (f - critter::SENTRY) % 3 : -1; }
  void fork(uint32_t seed) { const Pet was = p; uint16_t f = p.friends; uint8_t s = p.sound, b = p.bright; fresh(seed); p.friends = f; p.sound = s; p.bright = b; p.xp[SCOUT] = p.xp[GUARD] = p.xp[SCHOLAR] = 10;
    p.parentA = was.form; if (!was.hasMate) { p.g = was.g; return; }        // a plain fork looks like the one before
    p.parentB = was.mateForm; p.parentKind = was.mateKind; bool two = was.mateKind == 1; const critter::Genes &one = was.g, &other = was.mate;
    p.g.coat = !rnd(50) ? critter::COATS - 1 : !rnd(3) ? rnd(critter::COATS - 1) : rnd(2) ? one.coat : other.coat;
    p.g.tail = two ? (rnd(2) ? one.tail : other.tail) : other.tail ? other.tail : 1;     // from a Pocket Pet parent it always gets a tail
    for (int f : {(int)was.form, two ? (int)was.mateForm : 0}) { int t = trackOf(f); if (t >= 0) p.xp[t] += 40; }      // it has seen its parents work
  }
  bool visited() { if (p.tVisit < 60) return false; p.tVisit = 0; p.friends++; eat(5, 40); return true; }

 private:
  void eat(int f, int m) {
    p.fuel = p.fuel + f > 100 ? 100 : p.fuel + f; p.mood = p.mood + m > 100 ? 100 : p.mood + m;
    p.tEmpty = 0; if (p.glitched && p.fuel >= 40) p.glitched = 0;         // a good meal clears the glitches
    grow();
  }
  void learn(Track t, int n) { if (p.xp[t] < 9000000) p.xp[t] += n; grow(); }
  void grow() {
    uint32_t x = total();
    uint8_t adult = best() == GUARD ? critter::SENTRY : best() == SCOUT ? critter::SCOUT : critter::SCHOLAR;
    if (x >= XP_MASTER) adult += critter::WARDEN - critter::SENTRY;       // Warden, Ranger, Oracle
    uint8_t f = x < 1 && p.age < 3 ? critter::PARCEL : x < XP_NIBBLE ? critter::BIT : x < XP_BYTE ? critter::NIBBLE : x < XP_ADULT ? critter::BYTE : adult;
    p.form = p.glitched ? (uint8_t)critter::GLITCH : f;
  }
};

}  // namespace packet
