// ============================================================================
//  pet_core.h - the pet's life: hunger, moods, sleep, growing up, leaving home
//  No Arduino code in here, so test/test_core.cpp can run whole lifetimes on a PC.
//  Call minute() once a minute. Every number you may want to change is at the top.
// ============================================================================
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "critter.h"

namespace pet {

// ---- tuning -----------------------------------------------------------------
constexpr int EGG_MIN = 3, BABY_MIN = 60;                 // minutes as an egg / as a baby
constexpr int TEEN_DAY = 2, ADULT_DAY = 4;                // age in days when it becomes one
constexpr int CALL_MIN = 20;                              // unanswered this long = one care mistake (x3 at the relaxed pace)
constexpr int POOP_MIN = 200;                             // average minutes between messes
constexpr int LEAVE_HUNGRY_MIN = 12 * 60;                 // awake and starving this long = leaves home
constexpr int LEAVE_SICK_MIN = 18 * 60;
constexpr int WAKE = 8 * 60;                              // gets up at 08:00
constexpr int VISIT_GAP_MIN = 60;                         // a visit cheers it up once an hour
constexpr int COURT_GAP_MIN = 24 * 60;                    // one egg together a day at most
constexpr int ELDER_DAYS = 4;                             // the last days, with a beard
constexpr int HEAD_START = 10;                            // of that much, from each parent that had the hobby
constexpr int SKILL_MIN = 30;                             // this much of a hobby can decide what it becomes

enum Stage : uint8_t { S_EGG, S_BABY, S_CHILD, S_TEEN, S_ADULT };
enum Skill : uint8_t { FIT, GREEN, SOCIAL, OWL, SKILLS };                // 2 per 1,000 steps, 2 per harvest, 8 per visit, 3 per evening game
enum Call : uint8_t { NONE, HUNGRY, BORED, ILL, LIGHT, FUSS };          // why it is calling you
enum Gone : uint8_t { HOME, EXPLORER, NEGLECTED };
enum Reply : uint8_t { OK, FULL, NOPE };

struct Pet {
  uint32_t magic;
  uint8_t version, stage, form, hunger, happy, manners, poop, sick, doses;
  uint8_t asleep, dark, relaxed, sound, paused, gone, fuss, latched, lightMissed;
  uint16_t weight, generation, mistakes, clock;           // clock = minute of the day
  uint32_t age;                                           // minutes lived
  uint16_t tHunger, tHappy, tPoop, tCall, tStarve, tSick, tDirty, tVisit, snacks, friends;
  uint8_t hasMate, favourite, hated, mateForm;            // hasMate: there is an egg in the nest. favourite and hated are food numbers in world.h
  uint16_t skill[SKILLS], tCourt, spare;
  uint32_t rng;
  critter::Genes g, mate;                                 // its own genes, and those of the partner it had an egg with
  uint8_t mateKind, parentA, parentB, spare2[9];          // what its parents were. 0 = not known
  uint32_t sum;                                           // checksum, always last
};
constexpr uint32_t MAGIC = 0x50455432;

template <class T> uint32_t checksum(const T& p) {
  const uint8_t* b = (const uint8_t*)&p; uint32_t h = 2166136261u;
  for (size_t i = 0; i < offsetof(T, sum); i++) h = (h ^ b[i]) * 16777619u;
  return h;
}
inline bool valid(const Pet& p) {
  return p.magic == MAGIC && p.version == 3 && p.sum == checksum(p) && p.stage <= S_ADULT && p.form < critter::FORM_COUNT && p.hunger <= 4 && p.happy <= 4 && p.clock < 1440 && critter::known(p.g) && critter::known(p.mate) && p.mateKind <= 1;
}
// The save of v0.3 and before. Such a pet carries on: only the layout changes.
struct PetV2 {
  uint32_t magic; uint8_t version, stage, form, hunger, happy, manners, poop, sick, doses, asleep, dark, relaxed, sound, paused, gone, fuss, latched, lightMissed;
  uint16_t weight, generation, mistakes, clock; uint32_t age; uint16_t tHunger, tHappy, tPoop, tCall, tStarve, tSick, tDirty, tVisit, snacks, friends;
  uint8_t g[4], mate[4], hasMate, favourite, hated, mateForm; uint16_t skill[SKILLS], tCourt, spare; uint32_t rng, sum;
};
static_assert(offsetof(PetV2, g) == offsetof(Pet, hasMate), "both begin the same");
// Reads a save of either version. False leaves out alone.
inline bool read(const void* data, size_t n, Pet& out) {
  Pet p; memset(&p, 0, sizeof p);
  if (n == sizeof p) { memcpy(&p, data, n); if (!valid(p)) return false; out = p; return true; }
  PetV2 o; if (n != sizeof o) return false;
  memcpy(&o, data, n); if (o.magic != MAGIC || o.version != 2 || o.sum != checksum(o)) return false;
  memcpy(&p, &o, offsetof(PetV2, g)); p.version = 3; p.hasMate = o.hasMate; p.favourite = o.favourite; p.hated = o.hated; p.mateForm = o.mateForm;
  memcpy(p.skill, o.skill, sizeof p.skill); p.tCourt = o.tCourt; p.rng = o.rng; memcpy(&p.g, o.g, 4); memcpy(&p.mate, o.mate, 4);
  p.sum = checksum(p); if (!valid(p)) return false;
  out = p; return true;
}

class Core {
 public:
  Pet p{};

  void hatchNew(uint32_t seed, uint16_t clock) {
    Pet old = p; bool had = p.magic == MAGIC;
    memset(&p, 0, sizeof p);
    p.magic = MAGIC; p.version = 3; p.form = critter::EGG; p.hunger = 1; p.happy = 1; p.weight = 5;
    p.generation = had ? old.generation + 1 : 1; p.friends = had ? old.friends : 0;
    p.relaxed = had ? old.relaxed : 1; p.sound = had ? old.sound : 1;
    p.clock = clock % 1440; p.rng = seed ? seed : 1; p.tVisit = VISIT_GAP_MIN; p.tCourt = COURT_GAP_MIN;
    bool pair = had && old.hasMate, mixed = pair && old.mateKind == 1;
    critter::Genes m = pair ? old.mate : old.g; if (mixed) { m = old.g; m.coat = old.mate.coat; m.tail = old.mate.tail; }      // a Packet Pet has a coat and a tail to hand down, and nothing else
    p.g = had ? child(old.g, m) : wild();
    if (mixed) p.g.keep = critter::AERIALS;                             // a Packet Pet's young ones are Packet Pets, and yours are Pocket Pets: each has something of the other
    if (had) { p.parentA = old.form; p.parentB = pair ? old.mateForm : 0; raised(p.parentA); raised(p.parentB); }
    p.favourite = rnd(8); p.hated = (p.favourite + 1 + rnd(7)) % 8;
  }
  // A young one starts with a little of what its parents were good at, so it is easier to raise to be like them.
  void raised(uint8_t f) {
    using namespace critter; auto good = [&](Skill s) { p.skill[s] += HEAD_START; };
    if (f == PIPWING || f == NESTBACK) good(FIT);
    if (f == MOSSBACK || f == NESTBACK) good(GREEN);
    if (f == KITTLE || f == LOPPET) good(SOCIAL);
    if (f == SOOTLE || f == DUSKBUD) good(OWL);
    if ((f == FERNLING || f == DUSKBUD) && p.manners < 2) p.manners++;
  }
  critter::Genes wild() { critter::Genes g{}; g.coat = rnd(critter::COATS - 1); g.tail = rnd(critter::TAILS); g.cheek = rnd(critter::CHEEKS); g.brow = rnd(critter::BROWS); if (!rnd(6)) g.ears = 1 + rnd(critter::EARS - 1); if (!rnd(6)) g.horns = 1 + rnd(critter::HORNS - 1); if (!rnd(6)) g.wings = 1 + rnd(critter::WINGS - 1); if (!rnd(4)) g.hue = 1 + rnd(critter::HUES - 1); return g; }
  // Each trait comes from one parent or the other; about one in twelve is a surprise, and one egg in fifty is starry.
  critter::Genes child(const critter::Genes& a, const critter::Genes& b) {
    critter::Genes w = wild(), g{}; auto pick = [&](uint8_t x, uint8_t y, uint8_t z) { return rnd(12) == 0 ? z : rnd(2) ? x : y; };
    g.coat = pick(a.coat, b.coat, w.coat); g.tail = pick(a.tail, b.tail, w.tail); g.cheek = pick(a.cheek, b.cheek, w.cheek); g.brow = pick(a.brow, b.brow, w.brow); g.ears = pick(a.ears, b.ears, w.ears); g.horns = pick(a.horns, b.horns, w.horns); g.wings = pick(a.wings, b.wings, w.wings); g.hue = pick(a.hue, b.hue, w.hue);
    if (a.keep || b.keep) g.keep = rnd(2) ? a.keep : b.keep;
    if (rnd(50) == 0) g.coat = critter::COATS - 1;
    return g;
  }
  void practise(Skill s, int n = 1) { if (p.stage >= S_CHILD && p.skill[s] < 60000) p.skill[s] += n; }
  bool elder() const { return p.stage == S_ADULT && days() >= life() - ELDER_DAYS; }
  int life() const { return p.form == critter::GRUMBLE ? 11 : p.form == critter::TUSKER ? 15 : p.form == critter::LOPPER ? 17 : p.form == critter::FERNLING ? 21 : 19; }
  bool canCourt() const { return canAct() && p.stage == S_ADULT && !elder() && !p.hasMate && p.tCourt >= COURT_GAP_MIN; }
  void court(const critter::Partner& m) { p.mate = m.g; p.hasMate = 1; p.mateKind = m.kind; p.mateForm = m.form; p.tCourt = 0; }
  bool canLeave() const { return canAct() && p.hasMate; }               // with an egg in the nest you may wave it off before its time
  bool leave() { if (!canLeave()) return false; p.gone = EXPLORER; return true; }
  uint32_t rnd(uint32_t n) { p.rng ^= p.rng << 13; p.rng ^= p.rng >> 17; p.rng ^= p.rng << 5; return p.rng % n; }

  int days() const { return p.age / 1440; }
  bool alive() const { return p.gone == HOME; }
  bool canAct() const { return alive() && p.stage != S_EGG && !p.asleep && !p.paused; }
  int bedtime() const { return (p.stage == S_CHILD ? 20 : p.stage == S_TEEN ? 21 : 22) * 60; }
  Call call() const {
    if (!alive() || p.stage == S_EGG || p.paused) return NONE;
    if (p.asleep) return p.dark ? NONE : LIGHT;
    if (p.sick) return ILL;
    if (!p.hunger) return HUNGRY;
    if (!p.happy) return BORED;
    return p.fuss ? FUSS : NONE;
  }

  void minute() {
    p.clock = (p.clock + 1) % 1440;
    if (!alive() || p.paused) return;
    p.age++;
    if (p.tVisit < VISIT_GAP_MIN) p.tVisit++;
    if (p.tCourt < COURT_GAP_MIN) p.tCourt++;
    grow();
    if (!alive() || p.stage == S_EGG) return;
    sleepCheck();
    int slow = p.relaxed ? 2 : 1;
    if (!p.asleep) {
      static const uint16_t H[] = {0, 15, 70, 90, 110}, J[] = {0, 12, 60, 80, 95};
      if (++p.tHunger >= H[p.stage] * slow) { p.tHunger = 0; if (p.hunger) p.hunger--; if (p.weight > 5) p.weight--; }
      if (++p.tHappy >= J[p.stage] * slow) { p.tHappy = 0; if (p.happy) p.happy--; }
      if (p.stage != S_BABY || p.age > 20) if (++p.tPoop > 45 && rnd(POOP_MIN) == 0) { p.tPoop = 0; if (p.poop < 4) p.poop++; }
      if (p.poop) { if (++p.tDirty > 180 * slow && !p.sick) fallIll(); } else p.tDirty = 0;
      if (!p.sick && p.stage > S_BABY && rnd(6000u * slow) == 0) fallIll();
      if (p.sick) p.tSick++; else p.tSick = 0;
      if (p.hunger) p.tStarve = 0; else p.tStarve++;
      if (p.tStarve >= LEAVE_HUNGRY_MIN * slow || p.tSick >= LEAVE_SICK_MIN * slow) { p.gone = NEGLECTED; return; }
      if (!p.fuss && p.manners < 4 && p.stage > S_BABY && call() == NONE && rnd(240) == 0) p.fuss = 1;
    }
    // Unanswered calls
    Call c = call();
    if (c != p.latched) { p.latched = c; p.tCall = 0; }
    if (c != NONE && ++p.tCall == CALL_MIN * (p.relaxed ? 3 : 1)) {
      if (c == FUSS) p.fuss = 0;                                       // sulk over, a chance to teach was missed
      else if (c != LIGHT || !p.lightMissed) p.mistakes++;
      if (c == LIGHT) p.lightMissed = 1;
    }
    if (p.tCall > 60000) p.tCall = 60000;
  }

  // ---- things you do ----
  Reply meal() {
    if (!canAct() || p.sick) return NOPE;
    if (p.hunger >= 4) return FULL;
    p.hunger++; p.weight++; p.tHunger = 0; return OK;
  }
  // Shop food: food hearts, mood hearts, grams, and whether it counts as a sweet.
  Reply eat(int kind, int food, int joy, int grams, bool sweet) {
    if (!canAct() || p.sick) return NOPE;
    if (kind == p.hated && p.hunger) return NOPE;                       // eats it only when it is starving
    if (food && p.hunger >= 4 && !sweet) return FULL;
    p.hunger = p.hunger + food > 4 ? 4 : p.hunger + food; if (food) p.tHunger = 0;
    if (kind == p.favourite) joy += 2;
    p.happy = p.happy + joy > 4 ? 4 : p.happy + joy; if (joy) p.tHappy = 0;
    p.weight += grams; if (p.weight > 9000) p.weight = 9000;
    if (sweet && ++p.snacks >= 6) { p.snacks = 0; fallIll(); }
    return OK;
  }
  Reply snack() {
    if (!canAct() || p.sick) return NOPE;
    if (p.happy < 4) p.happy++;
    p.weight += 2; p.tHappy = 0;
    if (++p.snacks >= 6) { p.snacks = 0; fallIll(); }                  // too many sweets
    return OK;
  }
  Reply medicine() {
    if (!canAct() || !p.sick) return NOPE;
    if (p.doses && --p.doses == 0) { p.sick = 0; p.tSick = 0; p.tDirty = 0; }
    return OK;
  }
  Reply clean() { if (!alive() || !p.poop) return NOPE; p.poop = 0; p.tDirty = 0; return OK; }
  Reply teach() {
    if (!canAct()) return NOPE;
    if (p.fuss) { p.fuss = 0; if (p.manners < 4) p.manners++; return OK; }
    if (p.happy) p.happy--;                                             // told off for nothing
    return NOPE;
  }
  void light(bool on) { p.dark = !on; }
  void upLate() { if (p.clock >= 18 * 60 || p.clock < 60) practise(OWL, 3); }   // playing in the evening
  void played(bool won) {
    if (!canAct()) return;
    if (p.happy < 4) p.happy++;
    if (won && p.happy < 4) p.happy++;
    p.tHappy = 0; if (p.weight > 6) p.weight -= 2; if (p.snacks) p.snacks--;
  }
  bool visited() {
    if (!canAct() || p.tVisit < VISIT_GAP_MIN) return false;
    p.tVisit = 0; if (p.friends < 9999) p.friends++;
    practise(SOCIAL, 8);
    p.happy = p.happy >= 2 ? 4 : p.happy + 2; p.tHappy = 0; return true;
  }
  Reply canPlay() const { return !canAct() || p.sick || !p.hunger ? NOPE : OK; }

 private:
  void fallIll() { p.sick = 1; p.doses = 1 + rnd(2); p.tSick = 0; }
  void become(Stage s, uint8_t form) { p.stage = s; p.form = form; p.fuss = 0; p.tHunger = p.tHappy = 0; }
  void grow() {
    using namespace critter;
    if (p.stage == S_EGG && p.age >= EGG_MIN) become(S_BABY, BLIP);
    else if (p.stage == S_BABY && p.age >= EGG_MIN + BABY_MIN) { become(S_CHILD, NUBBIN); p.mistakes = 0; }
    else if (p.asleep) return;                                          // no surprises at night
    else if (p.stage == S_CHILD && days() >= TEEN_DAY) become(S_TEEN, p.mistakes <= 2 ? SPROUT : SCRUFF);
    else if (p.stage == S_TEEN && days() >= ADULT_DAY) {
      uint8_t f = p.mistakes <= 2 && p.manners >= 3 ? FERNLING : p.mistakes <= 7 ? (p.weight >= 30 ? TUSKER : LOPPER) : GRUMBLE;
      int top = 0; for (int i = 1; i < SKILLS; i++) if (p.skill[i] > p.skill[top]) top = i;
      static const uint8_t H[SKILLS] = {PIPWING, MOSSBACK, KITTLE, SOOTLE};
      if (p.mistakes <= 7 && p.skill[top] >= SKILL_MIN) f = H[top];     // a hobby beats good behaviour
      // Some pairs can have a kind of their own. It is sure if you raise it the way one of its parents was raised, and a one in three chance if not.
      uint8_t h = hybridOf(p.parentA, p.parentB); if (h && (p.parentA == p.parentB || f == p.parentA || f == p.parentB || rnd(3) == 0)) f = h;
      become(S_ADULT, f);
    } else if (p.stage == S_ADULT) {
      if (days() >= life() && p.clock >= 10 * 60 && p.clock < 20 * 60) p.gone = EXPLORER;   // grown up, off to see the world
    }
  }
  void sleepCheck() {
    if (p.stage == S_BABY) { p.asleep = 0; return; }
    bool night = p.clock >= bedtime() || p.clock < WAKE;
    if (night && !p.asleep) { p.asleep = 1; p.fuss = 0; p.lightMissed = 0; }
    if (!night && p.asleep) { p.asleep = 0; p.dark = 0; }
  }
};

}  // namespace pet
