// ============================================================================
//  solo_games.h - the rules of Fishing, Pancakes and Pairs, and what each level
//  of every game asks for. No drawing and no Arduino code: app.h and
//  colour_app.h show them, test/test_core.cpp plays them on a PC.
// ============================================================================
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace solo {

enum Game : uint8_t { GUESS, HOP, CATCH, ECHO, STOP, HILO, FISHING, PANCAKES, PAIRS, GAMES };
enum Beep : uint8_t { QUIET, TICK, GOOD, BAD };                           // what a game wants to be heard
constexpr int LEVELS = 3;

struct Card { const char* name; const char* how[2]; };
static const Card CARD[GAMES] = {
  {"Which way?", {"Watch its eyes, then", "guess its next look"}}, {"Hop!", {"Press B to jump", "over the cacti"}}, {"Fruit catch", {"Catch fruit, dodge", "stones: A left, B right"}},
  {"Echo", {"Listen, then play the", "same tune on A, B and C"}}, {"Stop the star", {"Press when the star", "is in the middle"}}, {"Higher, lower", {"Will the next card be", "higher or lower?"}},
  {"Fishing", {"Press B when the float", "goes right under"}}, {"Pancakes", {"Drop each pancake on", "top of the last one"}}, {"Pairs", {"Find the food that", "matches, from memory"}}};

// ---- what a win takes, by level ----
static const uint8_t HOP_WIN[LEVELS] = {6, 7, 8}, CATCH_WIN[LEVELS] = {9, 9, 10}, ECHO_WIN[LEVELS] = {6, 7, 8}, HILO_WIN[LEVELS] = {4, 5, 6}, FISH_WIN = 3, CASTS = 5, PANCAKE_WIN[LEVELS] = {8, 12, 16};
inline void goal(char* s, int n, int game, int level) {
  static const uint8_t PAIR[LEVELS] = {4, 6, 8}, TURNS[LEVELS] = {8, 13, 18};
  switch (game) {
    case HOP: snprintf(s, n, "To win: jump %d", HOP_WIN[level]); break;
    case CATCH: snprintf(s, n, "To win: catch %d", CATCH_WIN[level]); break;
    case ECHO: snprintf(s, n, "To win: %d notes", ECHO_WIN[level]); break;
    case HILO: snprintf(s, n, "To win: %d in a row", HILO_WIN[level]); break;
    case PANCAKES: snprintf(s, n, "To win: stack %d", PANCAKE_WIN[level]); break;
    case PAIRS: snprintf(s, n, "%d pairs in %d turns", PAIR[level], TURNS[level]); break;
    default: snprintf(s, n, "To win: 3 out of 5"); break;
  }
}

// ---- fishing: small tugs are only nibbles. Press when the float goes right under ----
constexpr int FISH = 8, BOOT = FISH;
static const char* const FISH_NAME[FISH + 1] = {"Minnow", "Goldfish", "Perch", "Puffer", "Sunfish", "Catfish", "Eel", "Moonfish", "Old boot"};
static const char* const FISH_HINT[FISH] = {"Bites all day", "Bites all day", "Bites all day", "Not often seen", "Before noon", "After 18:00", "From level 2", "Level 3, after 18:00"};
struct Fishing {
  enum Step : uint8_t { CAST, WAIT, BITE, SHOW };
  enum End : uint8_t { CAUGHT, EARLY, LATE };
  Step step; End end; uint8_t level, round, wins, fish, tugs; uint32_t at, biteAt, tug[3];
  static uint32_t window(int level) { static const uint16_t MS[LEVELS] = {900, 650, 480}; return MS[level]; }
  void start(int l, uint32_t now) { memset(this, 0, sizeof *this); level = l; at = now; }
  bool over() const { return round >= CASTS; }
  bool won() const { return wins >= FISH_WIN; }
  bool tugging(uint32_t now) const { for (int i = 0; i < tugs; i++) if (now - tug[i] < 260) return true; return false; }
  // Which one bites depends on the hour and the level, so there is always one more to look for.
  template <class R> static uint8_t pick(int level, int hour, R rnd) {
    bool late = hour >= 18; const int W[FISH + 1] = {28, 22, 20, 9, hour < 12 ? 14 : 0, late ? 14 : 0, level > 0 ? 11 : 0, late && level > 1 ? 7 : 0, 6};
    int all = 0; for (int w : W) all += w;
    int n = rnd(all), i = 0; while (n >= W[i]) n -= W[i++];
    return i;
  }
  template <class R> Beep play(bool press, uint32_t now, int hour, R rnd) {
    switch (step) {
      case CAST:
        if (!press) return QUIET;
        step = WAIT; at = now; tugs = rnd(2) + level; biteAt = now + 1800 + tugs * 700 + rnd(2200);
        for (int i = 0; i < tugs; i++) tug[i] = now + 900 + i * 700 + rnd(350);
        return TICK;
      case WAIT:
        if (press) { step = SHOW; end = EARLY; at = now; return BAD; }
        if ((int32_t)(now - biteAt) >= 0) { step = BITE; at = now; return GOOD; }
        return QUIET;
      case BITE:
        if (press) { fish = pick(level, hour, rnd); wins++; step = SHOW; end = CAUGHT; at = now; return GOOD; }
        if (now - at > window(level)) { step = SHOW; end = LATE; at = now; return BAD; }
        return QUIET;
      default:
        if (now - at > (end == CAUGHT ? 1900u : 1200u)) { round++; step = CAST; at = now; }
        return QUIET;
    }
  }
};

// ---- pancakes: what hangs over the edge falls off. It goes on until one misses ----
struct Pancakes {
  static constexpr float FIELD = 120, WIDE = 46; static constexpr int SEEN = 9;
  float left[SEEN], wide[SEEN], x, w, chipX, chipW; int score; uint8_t level; bool right, perfect, missed; uint32_t at;      // left[0] is the top one
  void start(int l, uint32_t now) { memset(this, 0, sizeof *this); level = l; for (float& v : wide) v = 0; left[0] = (FIELD - WIDE) / 2; wide[0] = w = WIDE; x = 0; right = true; at = now; }
  float speed() const { float v = 52 + level * 16 + score * 2.4f; return v > 150 ? 150 : v; }
  bool won() const { return score >= PANCAKE_WIN[level]; }
  bool over(uint32_t now) const { return missed && now - at > 900; }
  Beep play(bool press, float d, uint32_t now) {
    if (missed) return QUIET;
    x += (right ? 1 : -1) * speed() * d;
    if (x > FIELD - w) { x = FIELD - w; right = false; }
    if (x < 0) { x = 0; right = true; }
    if (!press) return QUIET;
    at = now; perfect = false; float off = x - left[0];
    if (off < 2.6f && off > -2.6f) { x = left[0]; perfect = true; chipW = 0; }
    else if (off >= w || off <= -w) { missed = true; chipX = x; chipW = w; return BAD; }
    else if (off > 0) { chipX = left[0] + w; chipW = off; w -= off; }
    else { chipX = x; chipW = -off; w += off; x = left[0]; }
    if (w < 1.5f) { missed = true; return BAD; }
    for (int i = SEEN - 1; i > 0; i--) { left[i] = left[i - 1]; wide[i] = wide[i - 1]; }
    left[0] = x; wide[0] = w; score++; right = score & 1; x = right ? 0 : FIELD - w;
    return perfect ? GOOD : TICK;
  }
};

// ---- pairs: A goes along, C goes down a line, B turns a card over ----
struct Pairs {
  static constexpr int COLS = 4, MOST = 16;
  uint8_t card[MOST], pairs, found, turns, col, row, first, second; uint16_t open; bool showing, leave; uint32_t at;      // open: one bit for each card found
  static int turnsFor(int pairs) { return pairs == 4 ? 8 : pairs == 6 ? 13 : 18; }
  int cards() const { return pairs * 2; }
  int rows() const { return cards() / COLS; }
  bool onExit() const { return row == rows(); }                            // the line under the cards stops the game
  bool up(int i) const { return open >> i & 1 || i == first || i == second; }
  bool won() const { return found == pairs; }
  bool over() const { return !showing && (won() || !turns); }
  template <class R> void start(int level, R rnd) {
    memset(this, 0, sizeof *this); pairs = 4 + level * 2; turns = turnsFor(pairs); first = second = 255;
    uint8_t kind[8]; for (int i = 0; i < 8; i++) kind[i] = i;
    for (int i = 7; i > 0; i--) { int j = rnd(i + 1); uint8_t t = kind[i]; kind[i] = kind[j]; kind[j] = t; }
    for (int i = 0; i < cards(); i++) card[i] = kind[i / 2];
    for (int i = cards() - 1; i > 0; i--) { int j = rnd(i + 1); uint8_t t = card[i]; card[i] = card[j]; card[j] = t; }
  }
  Beep play(bool a, bool b, bool c, uint32_t now) {
    if (showing) {
      if (now - at < 1100) return QUIET;
      if (card[first] == card[second]) { open |= 1 << first | 1 << second; found++; }
      first = second = 255; showing = false; return QUIET;
    }
    if (c) { row = (row + 1) % (rows() + 1); return TICK; }
    if (a && !onExit()) { col = (col + 1) % COLS; return TICK; }
    if (!b) return QUIET;
    if (onExit()) { leave = true; return QUIET; }
    int i = row * COLS + col; if (up(i)) return BAD;
    if (first == 255) { first = i; return TICK; }
    second = i; turns--; showing = true; at = now; return card[first] == card[second] ? GOOD : BAD;
  }
};
}  // namespace solo
