// ============================================================================
//  world.h - everything around the pet that outlives one pet: coins, pantry,
//  shop, garden, clothes, rooms, album, badges, daily tasks, calendar, steps,
//  alarm and focus timer. No Arduino code: test/test_core.cpp runs years of it.
// ============================================================================
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "pet_core.h"
#include "solo_games.h"

namespace world {

// ---- tuning -----------------------------------------------------------------
constexpr int COINS_MAX = 9999, STEPS_PER_COIN = 250, WALK_COINS_MAX = 40;  // 10,000 steps a day fill the purse
constexpr int GOAL_STEPS = 5000;
constexpr int PLOTS = 3, WATER_MIN = 8 * 60;                               // a plot dries out after 8 hours
constexpr int FOCUS_COINS = 8;

struct Food { const char* name; uint8_t price, food, joy, grams; bool sweet; uint16_t growMin; };   // growMin 0 = not a crop
static const Food FOODS[] = {
  {"Berries", 6, 1, 1, 1, false, 180}, {"Carrot", 5, 2, 0, 1, false, 240}, {"Pumpkin", 14, 3, 1, 3, false, 720}, {"Noodles", 10, 3, 1, 3, false, 0},
  {"Cheese", 9, 2, 1, 4, false, 0}, {"Sushi", 16, 2, 2, 1, false, 0}, {"Cake", 12, 1, 3, 6, true, 0}, {"Star melon", 40, 4, 4, 2, false, 1440}};
constexpr int FOOD_COUNT = sizeof FOODS / sizeof FOODS[0];                 // food i is also seed i when growMin is set
static_assert(FOOD_COUNT == 8, "pet_core.h picks favourites out of 8");
static const uint8_t CROPS[] = {0, 1, 2, 7}; constexpr int CROP_COUNT = 4;

struct Wear { const char* name; uint16_t price; };
static const Wear HATS[critter::HAT_COUNT] = {{"Nothing", 0}, {"Bow", 40}, {"Party hat", 60}, {"Beanie", 80}, {"Straw hat", 80}, {"Crown", 400}, {"Flower", 40}, {"Wizard hat", 250}, {"Glasses", 120}};
enum Room : uint8_t { PLAIN, WINDOW, BOOKS, BEACH, FOREST, SPACE, ROOMS };
static const Wear ROOM[ROOMS] = {{"Plain", 0}, {"Window", 60}, {"Bookshelf", 90}, {"Beach", 150}, {"Forest", 150}, {"Space", 300}};

enum Badge : uint8_t { B_HATCH, B_ADULT, B_FAREWELL, B_FAMILY5, B_WALK5K, B_WALK100K, B_FRIEND, B_FRIENDS10, B_EGG2, B_HARVEST, B_MELON, B_FOCUS10, B_RICH, B_GAMES50, B_ALLGAMES, B_ALBUM4, B_ALBUM8, B_STARRY, B_HATS5, B_STREAK7, B_HYBRID, B_FISH = 23, B_STARS, BADGES };   // 21 and 22 are for friends
static const char* const BADGE[BADGES] = {"First egg", "All grown up", "Bon voyage", "Five generations", "5,000 step day", "100,000 steps", "First friend", "Ten visits", "Egg for two", "Green fingers", "Star farmer", "Ten focus hours", "500 coins", "Fifty games", "Won every game", "Four adults met", "All eight adults", "A starry one", "Five hats", "Seven day streak", "A whole new kind", "Friends", "Friends", "Every fish", "Every star"};

enum Task : uint8_t { T_WALK, T_GAMES, T_WIN, T_WATER, T_HARVEST, T_FAV, T_FOCUS, T_CLEAN, TASKS };
struct TaskInfo { const char* text; uint8_t goal, pay; };
static const TaskInfo TASK[TASKS] = {{"Walk 2,000 steps", 20, 12}, {"Play 3 games", 3, 8}, {"Win 2 games", 2, 10}, {"Water 3 plots", 3, 8}, {"Harvest a crop", 1, 10}, {"Find its favourite food", 1, 10}, {"One focus session", 1, 12}, {"Clean up twice", 2, 6}};
constexpr int GAME_COUNT = solo::GAMES;

struct Plot { uint8_t crop; uint8_t pad; uint16_t grown, water; };          // crop 0 = empty, else CROPS index + 1
struct Ancestor { uint8_t form, days, hasMate, mateKind, mateForm, spare[3]; critter::Genes g, mate; };      // days 0 = nobody

struct World {
  uint32_t magic; uint16_t version, coins;
  uint16_t year; uint8_t month, day;                                       // the calendar, set by you
  uint8_t pantry[FOOD_COUNT], seeds[CROP_COUNT];
  uint16_t hats, rooms; uint8_t hat, room, knowsFavourite, alarmOn; uint16_t alarmAt, streak;
  Plot plot[PLOTS];
  uint8_t task[3], got[3], paid[3], dayDone, birthM, birthD, spare; uint16_t hopBest;
  uint32_t badges, steps, stepsAll; uint16_t stepCoins, focusMin, games, wonMask, visits, setupLeft;    // setupLeft: 1 until the clock and date have been set for the first time
  uint32_t rng, seen; Ancestor tree[6]; uint32_t stars; uint16_t pancakeBest, fish; uint8_t spare2[24]; uint32_t sum;   // seen: one bit for each adult in the album. stars: two bits a game. fish: one bit a kind
};
static_assert(offsetof(World, sum) - offsetof(World, stars) == 32, "the size of a save stays the same: backups go by it");
constexpr uint32_t MAGIC = 0x50574F31;
using pet::checksum;
inline int monthDays(int y, int m) { static const uint8_t D[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; return m < 1 || m > 12 ? 30 : m == 2 && y % 4 == 0 && (y % 100 || y % 400 == 0) ? 29 : D[m - 1]; }
inline bool valid(const World& w) {
  if (w.magic != MAGIC || w.version != 2 || w.sum != checksum(w)) return false;
  if (w.coins > COINS_MAX || w.year < 2026 || w.year > 2099 || w.month < 1 || w.month > 12 || w.day < 1 || w.day > monthDays(w.year, w.month) || w.hat >= critter::HAT_COUNT || w.room >= ROOMS || w.alarmAt >= 1440) return false;
  for (const Plot& p : w.plot) if (p.crop > CROP_COUNT) return false;
  for (uint8_t t : w.task) if (t >= TASKS) return false;
  for (const Ancestor& a : w.tree) if (a.form >= critter::FORM_COUNT || a.mateKind > 1 || !critter::known(a.g) || !critter::known(a.mate)) return false;
  return true;
}
// The save of v0.3 and before.
struct WorldV1 {
  uint32_t magic; uint16_t version, coins, year; uint8_t month, day, pantry[FOOD_COUNT], seeds[CROP_COUNT]; uint16_t hats, rooms; uint8_t hat, room, knowsFavourite, alarmOn; uint16_t alarmAt, streak;
  Plot plot[PLOTS]; uint8_t task[3], got[3], paid[3], dayDone, birthM, birthD, seen8; uint16_t hopBest; uint32_t badges, steps, stepsAll; uint16_t stepCoins, focusMin, games, wonMask, visits, setupLeft;
  struct { uint8_t form, coat, tail, days; } tree[6]; uint32_t rng, sum;
};
static_assert(offsetof(WorldV1, tree) == offsetof(World, rng), "both begin the same");
inline bool read(const void* data, size_t n, World& out) {
  World w; memset(&w, 0, sizeof w);
  if (n == sizeof w) { memcpy(&w, data, n); if (!valid(w)) return false; out = w; return true; }
  WorldV1 o; if (n != sizeof o) return false;
  memcpy(&o, data, n); if (o.magic != MAGIC || o.version != 1 || o.sum != checksum(o)) return false;
  memcpy(&w, &o, offsetof(WorldV1, tree)); w.version = 2; w.spare = 0; w.seen = o.seen8; w.rng = o.rng;
  for (int i = 0; i < 6; i++) { w.tree[i].form = o.tree[i].form; w.tree[i].days = o.tree[i].days; w.tree[i].g.coat = o.tree[i].coat; w.tree[i].g.tail = o.tree[i].tail; }
  w.sum = checksum(w); if (!valid(w)) return false;
  out = w; return true;
}
enum Season : uint8_t { WINTER, SPRING, SUMMER, AUTUMN };
enum Special : uint8_t { ORDINARY, NEW_YEAR, VALENTINE, HALLOWEEN, HOLIDAYS, BIRTHDAY };

class Keeper {
 public:
  World w{}; pet::Core* core = nullptr;
  uint8_t news = 255;                                                      // a badge just earned, for the screen to show
  uint16_t focusLeft = 0;                                                  // minutes, not saved
  bool alarmRinging = false, focusDone = false, walks = false;               // walks: a motion sensor is fitted, so walking can be a task

  void fresh(uint32_t seed) {
    memset(&w, 0, sizeof w); w.magic = MAGIC; w.version = 2; w.setupLeft = 1; w.coins = 30; w.year = 2027; w.month = 1; w.day = 1; w.hats = 1; w.rooms = 1; w.alarmAt = 7 * 60;
    w.pantry[0] = 2; w.seeds[0] = 2; w.rng = seed ? seed : 1; deal();
  }
  uint32_t rnd(uint32_t n) { if (!w.rng) w.rng = 1; w.rng ^= w.rng << 13; w.rng ^= w.rng >> 17; w.rng ^= w.rng << 5; return w.rng % n; }
  void earn(int n) { w.coins = w.coins + n > COINS_MAX ? COINS_MAX : w.coins + n; if (w.coins >= 500) badge(B_RICH); }
  void badge(uint8_t b) { if (w.badges >> b & 1) return; w.badges |= 1u << b; news = b; earn(5); }
  int count(uint32_t bits) const { int n = 0; for (; bits; bits &= bits - 1) n++; return n; }
  Season season() const { return w.month == 12 || w.month <= 2 ? WINTER : w.month <= 5 ? SPRING : w.month <= 8 ? SUMMER : AUTUMN; }
  Special special() const {
    if (w.birthM == w.month && w.birthD == w.day) return BIRTHDAY;
    return w.month == 1 && w.day == 1 ? NEW_YEAR : w.month == 2 && w.day == 14 ? VALENTINE : w.month == 10 && w.day >= 25 ? HALLOWEEN : w.month == 12 && w.day >= 18 && w.day <= 31 ? HOLIDAYS : ORDINARY;
  }

  // ---- time ----
  void minute() {                                                          // after core->minute(); midnight comes from its clock
    if (core->p.clock == 0) midnight();
    for (Plot& p : w.plot) if (p.crop) { if (p.water) { p.water--; if (p.grown < 60000 && !ripe(p)) p.grown++; } }
    if (w.alarmOn && core->p.clock == w.alarmAt) alarmRinging = true;
    if (focusLeft && --focusLeft == 0) { focusDone = true; earn(FOCUS_COINS); w.focusMin = w.focusMin > 60000 ? w.focusMin : w.focusMin + 25; if (w.focusMin >= 600) badge(B_FOCUS10); did(T_FOCUS); }
  }
  void midnight() {
    if (++w.day > monthDays(w.year, w.month)) { w.day = 1; if (++w.month > 12) { w.month = 1; if (w.year < 2099) w.year++; } }
    newDay();
  }
  uint32_t date() const { return w.year * 512u + w.month * 32 + w.day; }     // only for telling which of two dates is later
  void newDay() {
    if (w.dayDone) { if (++w.streak >= 7) badge(B_STREAK7); } else w.streak = 0;
    w.dayDone = 0; w.steps = 0; w.stepCoins = 0; deal();
    if (special() != ORDINARY) { earn(20); if (w.pantry[6] < 99) w.pantry[6]++; }    // a present on special days
  }
  void pick(int i) { bool again; do { w.task[i] = rnd(TASKS); again = w.task[i] == T_WALK && !walks; for (int j = 0; j < 3; j++) again |= j != i && w.task[j] == w.task[i]; } while (again); w.got[i] = w.paid[i] = 0; }
  void deal() { for (uint8_t& t : w.task) t = TASKS; for (int i = 0; i < 3; i++) pick(i); }
  void sensor(bool fitted) { walks = fitted; if (!walks) for (int i = 0; i < 3; i++) if (w.task[i] == T_WALK && !w.paid[i]) pick(i); }   // without one, a walk from an older save makes way
  void did(Task t, int n = 1) {
    for (int i = 0; i < 3; i++) if (w.task[i] == t && !w.paid[i]) {
      int g = w.got[i] + n; w.got[i] = g > TASK[t].goal ? TASK[t].goal : g;
      if (w.got[i] == TASK[t].goal) { w.paid[i] = 1; earn(TASK[t].pay); if (w.paid[0] && w.paid[1] && w.paid[2]) { w.dayDone = 1; earn(15); } }
    }
  }
  // ---- steps ---- n = new steps since last time, from the motion sensor
  void walked(uint32_t n) {
    if (!n || n > 3000) return;                                            // more than that in a minute is a glitch, not a walk
    uint32_t before = w.steps; w.steps += n; w.stepsAll += n;
    int due = w.steps / STEPS_PER_COIN; if (due > WALK_COINS_MAX) due = WALK_COINS_MAX;
    if (due > w.stepCoins) { earn(due - w.stepCoins); w.stepCoins = due; }
    for (uint32_t h = before / 100; h < w.steps / 100; h++) did(T_WALK);
    if (w.steps / 1000 > before / 1000) { core->practise(pet::FIT, 2); if (core->canAct() && core->p.happy < 4) core->p.happy++; }
    if (w.steps >= 5000) badge(B_WALK5K);
    if (w.stepsAll >= 100000) badge(B_WALK100K);
  }
  // ---- shop and pantry ----
  bool buy(uint16_t price) { if (w.coins < price) return false; w.coins -= price; return true; }
  bool buyFood(int i) { return w.pantry[i] < 99 && buy(FOODS[i].price) && ++w.pantry[i]; }
  bool buySeed(int c) { return w.seeds[c] < 99 && buy(seedPrice(c)) && ++w.seeds[c]; }
  static int seedPrice(int c) { return (FOODS[CROPS[c]].price + 1) / 2; }
  bool buyHat(int i) { if (w.hats >> i & 1 || !buy(HATS[i].price)) return false; w.hats |= 1 << i; if (count(w.hats) >= 6) badge(B_HATS5); return true; }
  bool buyRoom(int i) { if (w.rooms >> i & 1 || !buy(ROOM[i].price)) return false; w.rooms |= 1 << i; return true; }
  pet::Reply feed(int i) {
    if (!w.pantry[i]) return pet::NOPE;
    const Food& f = FOODS[i]; pet::Reply r = core->eat(i, f.food, f.joy, f.grams, f.sweet);
    if (r == pet::OK) { w.pantry[i]--; if (i == core->p.favourite) { w.knowsFavourite = 1; did(T_FAV); } }
    return r;
  }
  // ---- garden ----
  static bool ripe(const Plot& p) { return p.crop && p.grown >= FOODS[CROPS[p.crop - 1]].growMin; }
  static int stage(const Plot& p) { return !p.crop ? 0 : ripe(p) ? 4 : 1 + 3 * p.grown / FOODS[CROPS[p.crop - 1]].growMin; }
  bool plant(int i, int c) { if (w.plot[i].crop || !w.seeds[c]) return false; w.seeds[c]--; w.plot[i] = {(uint8_t)(c + 1), 0, 0, WATER_MIN / 2}; return true; }
  bool water(int i) { Plot& p = w.plot[i]; if (!p.crop || ripe(p) || p.water > WATER_MIN / 2) return false; p.water = WATER_MIN; did(T_WATER); return true; }
  int harvest(int i) {                                                     // how many you got
    Plot& p = w.plot[i]; if (!ripe(p)) return 0;
    int c = p.crop - 1, f = CROPS[c], n = 2 + rnd(2); w.pantry[f] = w.pantry[f] + n > 99 ? 99 : w.pantry[f] + n; if (rnd(3) == 0 && w.seeds[c] < 99) w.seeds[c]++;
    p = Plot(); core->practise(pet::GREEN, 2); did(T_HARVEST); badge(B_HARVEST); if (c == 3) badge(B_MELON); return n;
  }
  // ---- games ----
  int stars(int game) const { return w.stars >> game * 2 & 3; }
  int levels(int game) const { int n = stars(game) + 1; return n > solo::LEVELS ? solo::LEVELS : n; }      // how many of them are open
  // Games won before there were levels: that was level 1.
  void oldWins() { for (int g = 0; g < GAME_COUNT; g++) if (w.wonMask >> g & 1 && !stars(g)) w.stars |= 1u << g * 2; }
  bool caught(int fish) {                                                  // true for a new one
    if (fish >= solo::FISH || w.fish >> fish & 1) return false;
    w.fish |= 1 << fish; if (w.fish == (1 << solo::FISH) - 1) badge(B_FISH); return true;
  }
  int played(int game, bool won, int level = 0) {                          // returns the coins won
    int c = won ? 6 + level * 2 : 2; earn(c); if (w.games < 60000) w.games++; if (won) w.wonMask |= 1 << game;
    if (won && stars(game) <= level) { w.stars = (w.stars & ~(3u << game * 2)) | (uint32_t)(level + 1) << game * 2; if (w.stars == (1u << GAME_COUNT * 2) - 1) badge(B_STARS); }
    core->played(won); core->upLate(); did(T_GAMES); if (won) did(T_WIN);
    if (w.games >= 50) badge(B_GAMES50);
    if (w.wonMask == (1 << GAME_COUNT) - 1) badge(B_ALLGAMES);
    return c;
  }
  // ---- the family album ----
  void grew(uint8_t form) {
    if (form == critter::BLIP) badge(B_HATCH);
    int at = critter::adultIndex(form); if (at < 0) return;
    w.seen |= 1u << at; if (at >= 8) badge(B_HYBRID); badge(B_ADULT); if (core->p.g.coat == critter::COATS - 1) badge(B_STARRY);
    int n = count(w.seen & 0xFF); if (n >= 4) badge(B_ALBUM4); if (n >= 8) badge(B_ALBUM8);
  }
  void left(bool happy) {                                                  // it has moved out: into the family tree
    const pet::Pet& p = core->p; for (int i = 5; i > 0; i--) w.tree[i] = w.tree[i - 1];
    Ancestor& a = w.tree[0]; memset(&a, 0, sizeof a); a.form = p.form; a.days = core->days() > 255 ? 255 : core->days(); a.g = p.g; a.hasMate = p.hasMate; a.mateKind = p.mateKind; a.mateForm = p.mateForm; a.mate = p.mate;
    if (happy) { badge(B_FAREWELL); earn(50); }
    if (p.generation >= 5) badge(B_FAMILY5);
    w.knowsFavourite = 0;
  }
  void met(bool cheered) { if (!cheered) return; if (w.visits < 60000) w.visits++; badge(B_FRIEND); if (w.visits >= 10) badge(B_FRIENDS10); earn(5); }
  // ---- wear ----
  critter::Look look() const { critter::Look k; k.g = core->p.g; k.hat = core->p.stage >= pet::S_CHILD ? w.hat : 0; k.elder = core->elder(); return k; }
};

}  // namespace world
