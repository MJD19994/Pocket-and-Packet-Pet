// ============================================================================
//  egg_code.h - a pet's looks as six letters, for friends who live far apart.
//  Typing a friend's code gives you an egg with their pet. A code holds the kind
//  of creature and its traits, and nothing about you.
// ============================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include "critter.h"

namespace egg {
constexpr int LETTERS = 6, ROWS = 4, COLS = 8;
static const char ABC[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";        // no I, O, 0 or 1. 32 letters are 5 bits each, 30 in all

// The first 5 bits: a grown Pocket Pet, the same one with antennas, or a grown Packet Pet.
constexpr int KINDS = 2 * critter::ADULTS + critter::ORACLE - critter::SENTRY + 1;
static_assert(KINDS <= 32, "a code has no room for more kinds of pets");

// Mixed up both ways, so that pets which look alike get codes that do not.
constexpr uint32_t MASK = (1u << 30) - 1, TIMES = 0x2545F491 & MASK;
constexpr uint32_t inverse(uint32_t a) { uint32_t x = a; for (int i = 0; i < 5; i++) x *= 2 - a * x; return x & MASK; }
inline uint32_t check(uint32_t v) { v = (v ^ 0x5EED) * 2654435761u; return v >> 26; }

inline void write(const critter::Partner& p, char* out) {             // out needs LETTERS + 1
  const critter::Genes& g = p.g; uint32_t v = 0; auto put = [&](uint8_t x, int bits) { v = v << bits | (x & ((1u << bits) - 1)); };
  put(p.kind ? 2 * critter::ADULTS + p.form - critter::SENTRY : critter::adultIndex(p.form) + (g.keep == critter::AERIALS ? critter::ADULTS : 0), 5); put(g.coat, 3); put(g.tail, 3); put(g.cheek, 2); put(g.brow, 2); put(g.ears, 2); put(g.horns, 2); put(g.wings, 2); put(g.hue, 3);
  v |= check(v) << 24; v ^= v >> 15; v = v * TIMES & MASK; v ^= v >> 15;
  for (int i = 0; i < LETTERS; i++) out[i] = ABC[v >> (25 - 5 * i) & 31];
  out[LETTERS] = 0;
}
inline bool read(const char* s, critter::Partner& p) {
  uint32_t v = 0; if (strlen(s) != LETTERS) return false;
  for (int i = 0; i < LETTERS; i++) { const char* at = strchr(ABC, s[i]); if (!at) return false; v = v << 5 | (uint32_t)(at - ABC); }
  v ^= v >> 15; v = v * inverse(TIMES) & MASK; v ^= v >> 15;
  if (v >> 24 != check(v & 0xFFFFFF)) return false;
  int at = 24; auto take = [&](int bits) { at -= bits; return (uint8_t)(v >> at & ((1u << bits) - 1)); };
  p = critter::Partner(); uint8_t f = take(5); critter::Genes& g = p.g; g.coat = take(3); g.tail = take(3); g.cheek = take(2); g.brow = take(2); g.ears = take(2); g.horns = take(2); g.wings = take(2); g.hue = take(3);
  if (f >= KINDS) return false;
  p.kind = f >= 2 * critter::ADULTS; if (!p.kind && f >= critter::ADULTS) g.keep = critter::AERIALS;
  p.form = p.kind ? critter::SENTRY + f - 2 * critter::ADULTS : critter::adult(f % critter::ADULTS); return critter::known(g);
}

// Typing with three buttons: first the row, then the letter in it.
struct Typing {
  enum Said : uint8_t { NOTHING, MOVED, FULL, LEAVE };
  char s[LETTERS + 1] = ""; uint8_t n = 0, row = 0, col = 0; bool inRow = false;
  Said key(bool next, bool pick, bool back) {
    if (next) { if (inRow) col = (col + 1) % COLS; else row = (row + 1) % ROWS; return MOVED; }
    if (back) { if (inRow) inRow = false; else if (n) s[--n] = 0; else return LEAVE; return MOVED; }
    if (!pick) return NOTHING;
    if (n == LETTERS) return FULL;
    if (!inRow) { inRow = true; col = 0; return MOVED; }
    s[n++] = ABC[row * COLS + col]; s[n] = 0; inRow = false; row = 0; return n == LETTERS ? FULL : MOVED;
  }
};
}  // namespace egg
