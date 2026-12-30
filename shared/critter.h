// ============================================================================
//  critter.h - draws every creature from shapes, on a small 40 x 40 grid
//  Original art: no sprites or code from any commercial virtual pet or TamaFi.
//  Plain C++ so the same drawings run on the pet and on a PC.
// ============================================================================
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace critter {

constexpr int N = 40;                                   // grid size
enum Colour : uint8_t { CLEAR, INK, BODY, ACCENT, WHITE };
enum Mood : uint8_t { IDLE, HAPPY, SAD, EAT, SLEEP, SICK, REFUSE, ANGRY, WORRIED, GLANCE_L, GLANCE_R, YAWN };

enum Form : uint8_t {
  // Pocket Pet
  EGG, BLIP, NUBBIN, SPROUT, SCRUFF, FERNLING, LOPPER, TUSKER, GRUMBLE, PIPWING, MOSSBACK, KITTLE, SOOTLE,
  // Packet Pet
  PARCEL, BIT, NIBBLE, BYTE, SENTRY, SCOUT, SCHOLAR, WARDEN, RANGER, ORACLE, GLITCH, FORM_COUNT
};
constexpr int FIRST_ADULT = FERNLING, LAST_ADULT = SOOTLE;
inline const char* name(uint8_t f) {
  static const char* const n[] = {"Egg", "Blip", "Nubbin", "Sprout", "Scruff", "Fernling", "Lopper", "Tusker", "Grumble", "Pipwing", "Mossback", "Kittle", "Sootle",
                                  "Parcel", "Bit", "Nibble", "Byte", "Sentry", "Scout", "Scholar", "Warden", "Ranger", "Oracle", "Glitch"};
  return f < FORM_COUNT ? n[f] : "Visitor";
}

// What a pet inherits. Two pets that have an egg together mix these.
// ears to hue are not drawn yet: saves and visits already carry them, so that adding them will not need a new save or message.
struct Genes { uint8_t coat, tail, cheek, brow, ears, horns, wings, hue, keep, spare[3]; };
enum Keepsake : uint8_t { NO_KEEPSAKE, AERIALS, KEEPSAKES };              // what a Pocket Pet has from a Packet Pet parent. A Packet Pet gets a tail
constexpr int COATS = 7, TAILS = 5, CHEEKS = 4, BROWS = 3;              // coat 6, "starry", is the rare one
constexpr int EARS = 4, HORNS = 4, WINGS = 4, HUES = 8;                 // room for these many, 0 = none
inline bool known(const Genes& g) { return g.coat < COATS && g.tail < TAILS && g.cheek < CHEEKS && g.brow < BROWS && g.ears < EARS && g.horns < HORNS && g.wings < WINGS && g.hue < HUES && g.keep < KEEPSAKES; }
// Traits from a newer pet that this one cannot draw become plain ones.
inline Genes tame(Genes g) { if (g.coat >= COATS) g.coat = 0; if (g.tail >= TAILS) g.tail = 0; if (g.cheek >= CHEEKS) g.cheek = 0; if (g.brow >= BROWS) g.brow = 0; if (g.ears >= EARS) g.ears = 0; if (g.horns >= HORNS) g.horns = 0; if (g.wings >= WINGS) g.wings = 0; if (g.hue >= HUES) g.hue = 0; if (g.keep >= KEEPSAKES) g.keep = 0; return g; }
// The other parent of an egg: kind 0 is a Pocket Pet, 1 a Packet Pet.
struct Partner { uint8_t kind = 0, form = 0; Genes g{}; };
inline const char* coatName(uint8_t c) { static const char* const n[] = {"Plain", "Spotted", "Striped", "Patch-eyed", "Socks", "Speckled", "Starry"}; return c < COATS ? n[c] : "?"; }
inline const char* tailName(uint8_t t) { static const char* const n[] = {"No tail", "Round tail", "Long tail", "Curly tail", "Bushy tail"}; return t < TAILS ? n[t] : "?"; }
// Things to wear, bought in the shop or earned.
enum Hat : uint8_t { NO_HAT, BOW, PARTY, BEANIE, STRAW, CROWN, FLOWER, WIZARD, SPECS, HAT_COUNT };
struct Look { Genes g{}; uint8_t hat = 0; bool elder = false; };
// One number for everything that changes a drawing, to tell kept drawings apart.
inline uint64_t lookKey(uint8_t form, uint8_t m, int frame, const Look& k) {
  uint64_t v = form; auto put = [&](uint8_t x, int bits) { v = v << bits | (x & ((1 << bits) - 1)); };
  put(k.g.coat, 4); put(k.g.tail, 3); put(k.g.cheek, 3); put(k.g.brow, 3); put(k.g.ears, 3); put(k.g.horns, 3); put(k.g.wings, 3); put(k.g.hue, 4); put(k.g.keep, 2); put(k.elder, 1); put(k.hat, 5); put(m, 5); put(frame, 2); return v;
}

struct Grid {
  uint8_t p[N][N];
  Grid() { memset(p, 0, sizeof p); }
  void dot(int x, int y, uint8_t c) { if (x >= 0 && y >= 0 && x < N && y < N) p[y][x] = c; }
  // Superellipse: n = 2 is an ellipse, 5 is a rounded box.
  void blob(float cx, float cy, float rx, float ry, float n, uint8_t c) {
    if (rx <= 0 || ry <= 0) return;
    for (int y = (int)ceilf(cy - ry); y <= (int)floorf(cy + ry); y++) {       // one span per row: cheap without a float unit
      float d = fabsf(y - cy) / ry, w = n == 2 ? sqrtf(fmaxf(0, 1 - d * d)) : powf(fmaxf(0, 1 - powf(d, n)), 1 / n);
      for (int x = (int)ceilf(cx - rx * w - 0.001f); x <= (int)floorf(cx + rx * w + 0.001f); x++) dot(x, y, c);
    }
  }
  void line(float x0, float y0, float x1, float y1, uint8_t c) {
    int s = (int)ceilf(fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)));
    for (int i = 0; i <= s; i++) dot((int)lroundf(x0 + (x1 - x0) * i / (s ? s : 1)), (int)lroundf(y0 + (y1 - y0) * i / (s ? s : 1)), c);
  }
};

struct Shape { float x, y, rx, ry, n; uint8_t c; };

// Shapes first drawn one pixel too big in ink, then in colour: one clean outline around the lot.
struct Builder {
  Shape s[28]; int k = 0;
  void add(float x, float y, float rx, float ry, uint8_t c = BODY, float n = 2) { if (k < 28) s[k++] = {x, y, rx, ry, n, c}; }
  void pair(float dx, float y, float rx, float ry, uint8_t c = BODY, float n = 2) { add(20 - dx, y, rx, ry, c, n); add(20 + dx, y, rx, ry, c, n); }
  void paint(Grid& g, float dy) {
    for (int i = 0; i < k; i++) g.blob(s[i].x, s[i].y + dy, s[i].rx + 1.15f, s[i].ry + 1.15f, s[i].n, INK);
    for (int i = 0; i < k; i++) g.blob(s[i].x, s[i].y + dy, s[i].rx, s[i].ry, s[i].n, s[i].c);
  }
};

inline void face(Grid& g, float ey, float dx, Mood m, int frame, bool big, float dy) {
  int y = (int)lroundf(ey + dy);
  bool shut = m == SLEEP || (m == IDLE && frame == 3);
  int look = m == REFUSE ? (frame & 1 ? 2 : -2) : m == GLANCE_L ? -2 : m == GLANCE_R ? 2 : 0;
  for (int s = -1; s <= 1; s += 2) {
    int x = (int)lroundf(20 + s * dx) + look;
    if (m == HAPPY) { g.dot(x - 1, y + 1, INK); g.dot(x, y, INK); g.dot(x + 1, y + 1, INK); }
    else if (m == SICK) { g.dot(x - 1, y - 1, INK); g.dot(x + 1, y - 1, INK); g.dot(x, y, INK); g.dot(x - 1, y + 1, INK); g.dot(x + 1, y + 1, INK); }
    else if (shut || m == REFUSE || m == YAWN) { for (int i = -1; i <= 1; i++) g.dot(x + i, y, INK); }
    else {
      for (int i = 0; i < 2; i++) for (int j = -1; j <= (big ? 2 : 1); j++) g.dot(x - (s < 0) + i, y + j, INK);
      if (big) g.dot(x - (s < 0) + 1, y - 1, WHITE);
      if (m == SAD && frame & 1) { g.dot(x, y + 3, INK); g.dot(x, y + 4, INK); }
      if (m == ANGRY) { g.dot(x + s, y - 3, INK); g.dot(x, y - 2, INK); g.dot(x - s, y - 2, INK); }
      if (m == WORRIED) { g.dot(x + s * 2, y - 2, INK); g.dot(x + s, y - 3, INK); g.dot(x, y - 3, INK); g.dot(x - s, y - 4, INK); }
    }
  }
  int my = y + (big ? 5 : 4), mx = 20 + look;
  if (m == HAPPY || (m == EAT && frame & 1)) { g.blob(mx, my, 2.2f, 1.6f, 2, INK); }
  else if (m == SAD || m == SICK || m == ANGRY) { g.dot(mx - 2, my + 1, INK); for (int i = -1; i <= 1; i++) g.dot(mx + i, my, INK); g.dot(mx + 2, my + 1, INK); }
  else if (m == SLEEP) { g.dot(mx, my, INK); g.dot(mx + 1, my, INK); }
  else if (m == YAWN) g.blob(mx, my + 1, 2.2f, frame & 1 ? 2.8f : 1.8f, 2, INK);
  else if (m == WORRIED) { for (int i = -2; i <= 2; i++) g.dot(mx + i, my + (i & 1), INK); }
  else { g.dot(mx - 2, my - 1, INK); for (int i = -1; i <= 1; i++) g.dot(mx + i, my, INK); g.dot(mx + 2, my - 1, INK); }
}

// Where a hat sits (top of the head) and where the eyes are, for each form. 0 = wears nothing.
inline int headTop(uint8_t f) { static const uint8_t t[] = {0, 25, 18, 16, 17, 11, 9, 15, 16, 10, 16, 11, 13, 0, 25, 18, 14, 8, 11, 7, 7, 9, 6, 14}; return f < sizeof t ? t[f] : 0; }
inline int eyeRow(uint8_t f) { static const uint8_t t[] = {0, 29, 25, 23, 24, 18, 17, 21, 24, 18, 24, 19, 22, 0, 29, 25, 21, 18, 17, 18, 18, 17, 18, 21}; return f < sizeof t ? t[f] : 0; }
inline int eyeGap(uint8_t f) { static const uint8_t t[] = {0, 3, 4, 4, 4, 5, 4, 6, 5, 4, 4, 5, 5, 0, 3, 4, 5, 5, 5, 5, 5, 5, 5, 5}; return f < sizeof t ? t[f] : 4; }
inline bool hasGenes(uint8_t f) { return f >= SPROUT && f <= SOOTLE; }
inline bool hasCase(uint8_t f) { return f >= BYTE && f < FORM_COUNT; }     // Packet Pets old enough to show a pattern or a tail

inline void tail(Builder& b, uint8_t t, int frame) {
  float w = frame & 1 ? 1.0f : 0.0f;
  if (t == 1) b.add(33, 33, 2.6f, 2.6f);
  if (t == 2) { b.add(33, 34, 3, 1.4f); b.add(36, 30 - w, 1.4f, 3.6f); }
  if (t == 3) { b.add(32.5f, 34, 2.6f, 1.2f); b.add(35.6f, 31.5f, 1.2f, 2.4f); b.add(34, 28.6f - w, 1.8f, 1.2f); }
  if (t == 4) { b.add(33.5f, 32, 2.8f, 2.8f); b.add(35.5f, 28.5f - w, 2.2f, 3.4f, ACCENT); }
}
// Antennas, from a Packet Pet parent. They go behind the body, beside whatever is on top of the head.
inline void aerials(Builder& b, uint8_t f, int frame) {
  static const uint8_t DX[] = {8, 10, 12, 5, 6, 9, 5, 5, 4, 7}; int i = f - SPROUT; float x = DX[i], y = headTop(f), w = frame & 1;
  b.pair(x, y, 0.7f, 5); b.pair(x + w * 0.5f, y - 5.5f, 1.9f, 1.9f, WHITE);
}
// Markings only ever land on plain body, never on a face line or outside the outline.
inline void coat(Grid& g, uint8_t c, uint8_t form) {
  int ey = eyeRow(form), gap = eyeGap(form);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
    if (g.p[y][x] != BODY) continue;
    bool face = abs(x - 20) < gap + 3 && y > ey - 4 && y < ey + 7, on = false;
    switch (c) {
      case 1: on = !face && ((x * 3 + y * 5) % 11 < 3) && ((x + y * 2) % 7 < 4); break;
      case 2: on = !face && (y / 2) % 3 == 0; break;
      case 3: { int dx = x - (20 + gap), dy = y - ey; on = dx * dx + dy * dy <= 12; break; }
      case 4: on = y >= 34 || (abs(x - 20) >= 11 && y >= 28); break;
      case 5: on = !face && (x * 7 + y * 13) % 17 == 0; break;
      case 6: { static const int8_t S[6][2] = {{12, 30}, {27, 33}, {20, 35}, {15, 34}, {29, 27}, {11, 24}}; for (auto& q : S) { int d = abs(x - q[0]) + abs(y - q[1]); if (d < 2) { g.p[y][x] = d ? ACCENT : INK; } } break; }
    }
    if (on) g.p[y][x] = ACCENT;
  }
}
inline void hat(Grid& g, uint8_t h, uint8_t form, int bob) {
  int y = headTop(form) + bob, e = eyeRow(form) + bob, d = eyeGap(form); if (!h || !headTop(form)) return;
  Builder b;
  switch (h) {
    case BOW: b.pair(3.4f, y, 2.8f, 2, ACCENT); b.add(20, y, 1, 1, WHITE); break;
    case PARTY: for (int i = 0; i < 5; i++) b.add(20, y - i * 1.7f, 4.4f - i * 0.95f, 0.8f, i & 1 ? WHITE : ACCENT, 5); b.add(20, y - 9, 1.2f, 1.2f, WHITE); break;
    case BEANIE: b.add(20, y - 1, 7.5f, 4, ACCENT, 2.6f); b.add(20, y + 2, 8.5f, 1.2f, WHITE, 5); b.add(20, y - 5.5f, 1.6f, 1.6f, WHITE); break;
    case STRAW: b.add(20, y - 2, 6, 3.4f, WHITE, 3); b.add(20, y + 1.4f, 12, 1.2f, WHITE, 3); break;
    case CROWN: b.add(20, y, 6.5f, 2, WHITE, 6); for (int i = -1; i <= 1; i++) b.add(20 + i * 5, y - 3 - (i == 0), 1.2f, 2, WHITE); break;
    case FLOWER: for (int i = 0; i < 5; i++) b.add(26 + 2.4f * cosf(i * 1.2566f), y + 1 + 2.4f * sinf(i * 1.2566f), 1.5f, 1.5f, WHITE); b.add(26, y + 1, 1, 1, ACCENT); break;
    case WIZARD: for (int i = 0; i < 6; i++) b.add(20 + i * 0.5f, y - 1 - i * 1.8f, 5.5f - i * 0.95f, 1, ACCENT, 5); b.add(20, y + 1, 10, 1.1f, ACCENT, 4); break;
    case SPECS:
      for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 24; i++) { float a = i * 6.2832f / 24; g.dot((int)lroundf(20 + s * d + 3.4f * cosf(a)), (int)lroundf(e + 0.4f + 3.4f * sinf(a)), INK); }
      for (int x = 20 - d + 4; x <= 20 + d - 4; x++) g.dot(x, e, INK);
      return;
  }
  b.paint(g, 0);
  if (h == STRAW) for (int x = 14; x <= 26; x++) g.dot(x, y, ACCENT);
  if (h == WIZARD) { g.dot(20, y - 3, WHITE); g.dot(22, y - 6, WHITE); }
}

inline void shape(Grid& g, uint8_t form, Mood m, int frame, uint8_t tl, uint8_t keep = 0);
// frame counts 0,1,2,3 at the animation rate. Even and odd frames bob; frame 3 blinks.
inline void draw(Grid& g, uint8_t form, Mood m, int frame, const Look& k = Look()) {
  frame &= 3; bool genes = hasGenes(form); int bob = m == SLEEP ? 0 : frame & 1, e = eyeRow(form) + bob, d = eyeGap(form);
  shape(g, form, m, frame, genes || hasCase(form) ? k.g.tail : 0, genes ? k.g.keep : 0);
  if (hasCase(form) && k.g.coat) coat(g, k.g.coat, form);
  if (genes) {
    coat(g, k.g.coat, form);
    for (int s = -1; s <= 1; s += 2) {
      int x = 20 + s * (d + 4);
      if (k.g.cheek == 1) { g.dot(x, e + 3, ACCENT); g.dot(x + s, e + 3, ACCENT); g.dot(x, e + 4, ACCENT); g.dot(x + s, e + 4, ACCENT); }
      if (k.g.cheek == 2) { g.dot(x, e + 3, INK); g.dot(x - s, e + 4, INK); }
      if (k.g.cheek == 3) for (int i = 0; i < 3; i++) { g.dot(x + s * (i - 1), e + 3, INK); if (i < 2) g.dot(x + s * i, e + 5, INK); }
      if (k.g.brow == 1 && m != ANGRY) { g.dot(20 + s * d, e - 3, INK); g.dot(20 + s * (d + 1), e - 3, INK); }
      if (k.g.brow == 2 && m != ANGRY) { g.dot(20 + s * (d + 2), e - 2, INK); g.dot(20 + s * (d + 3), e - 3, INK); }
    }
  }
  if (k.elder) { Builder b; b.add(20, e + 9, 4.5f, 2.6f, WHITE); b.add(20, e + 11.5f, 2, 2, WHITE); b.paint(g, 0); }
  hat(g, k.hat, form, bob);
}

inline void shape(Grid& g, uint8_t form, Mood m, int frame, uint8_t tl, uint8_t keep) {
  Builder b;
  float bob = (m == SLEEP || form == EGG || form == PARCEL) ? 0 : (frame & 1 ? 1.0f : 0.0f);
  float arm = m == HAPPY ? (frame & 1 ? -5.0f : -2.0f) : bob;         // arms go up when happy
  if (tl) tail(b, tl, m == SLEEP ? 0 : frame);
  if (tl && hasCase(form)) for (int i = 0; i < b.k; i++) b.s[i].x = 40 - b.s[i].x;       // on the left: shields and staffs are on the right
  if (keep == AERIALS) aerials(b, form, m == SLEEP ? 0 : frame);
  switch (form) {
    case EGG: {
      float sway = frame == 1 ? -1.0f : frame == 3 ? 1.0f : 0.0f;
      b.add(20 + sway, 24, 10, 13);
      b.paint(g, 0);
      g.blob(16 + sway, 19, 2.6f, 2.6f, 2, ACCENT); g.blob(25 + sway, 25, 3.0f, 3.0f, 2, ACCENT); g.blob(17 + sway, 31, 2.2f, 2.2f, 2, ACCENT);
      return;
    }
    case BLIP:
      b.add(20, 31, 7, 6 - bob * 0.8f);
      b.paint(g, bob * 0.8f);
      face(g, 29, 3, m, frame, false, bob); return;
    case NUBBIN:
      b.pair(5, 36.5f, 2.6f, 1.6f); b.add(20, 14.5f, 1.6f, 3); b.add(20, 27, 10, 9);
      b.paint(g, bob - 0.5f);
      face(g, 25, 4, m, frame, false, bob); return;
    case SPROUT:
      b.pair(5, 36.5f, 2.8f, 1.8f); b.add(20, 13, 1, 4); b.add(15.5f, 8.5f, 4, 2.2f, ACCENT); b.add(24.5f, 7.5f, 4, 2.2f, ACCENT);
      b.pair(11.5f, 28 + arm - bob, 2.2f, 2.6f); b.add(20, 26, 10, 10);
      b.paint(g, bob - 0.5f);
      face(g, 23, 4, m, frame, true, bob); return;
    case SCRUFF:
      b.pair(5, 36.5f, 2.8f, 1.8f); b.add(13, 14, 2, 4.5f); b.add(20, 11.5f, 2, 5.5f); b.add(27, 14, 2, 4.5f);
      b.pair(11.5f, 28 + arm - bob, 2.2f, 2.6f); b.add(20, 26, 10.5f, 9.5f, BODY, 2.6f);
      b.paint(g, bob - 0.5f);
      face(g, 24, 4.5f, m, frame, true, bob);
      g.line(26, 30, 28, 31 + bob, INK); return;
    case FERNLING:
      b.pair(6, 37, 3.4f, 1.8f); b.add(20, 9, 1, 4); b.add(14, 5, 5, 2.6f, ACCENT); b.add(26, 4.5f, 5, 2.6f, ACCENT);
      b.pair(12.5f, 27 + arm - bob, 2.4f, 3.4f); b.add(20, 29, 10.5f, 8); b.add(20, 19, 11.5f, 8.5f);
      b.paint(g, bob - 0.5f);
      g.blob(20, 32 + bob, 5.5f, 3.6f, 2, ACCENT); g.blob(11.5f, 22 + bob, 1.4f, 1, 2, ACCENT); g.blob(28.5f, 22 + bob, 1.4f, 1, 2, ACCENT);
      face(g, 18, 4.5f, m, frame, true, bob); return;
    case LOPPER:
      b.pair(5, 37, 3.6f, 1.8f); b.pair(13.5f, 20 + (frame & 1), 3, 9, ACCENT); b.pair(8, 10.5f, 5, 2.4f);
      b.add(20, 30, 8.5f, 7); b.add(20, 18, 10, 9);
      b.paint(g, bob - 0.5f);
      face(g, 17, 4, m, frame, true, bob);
      g.dot(20, (int)(20 + bob), INK); return;
    case TUSKER:
      b.pair(8, 37, 3.6f, 1.8f); b.pair(14.5f, 27 + arm - bob, 2.6f, 4); b.pair(7, 13, 2.2f, 2.4f, ACCENT); b.add(20, 26, 13.5f, 11, BODY, 2.3f);
      b.paint(g, bob - 0.5f);
      g.blob(20, 27 + bob, 6.5f, 3.6f, 2, ACCENT);
      face(g, 21, 5.5f, m, frame, true, bob);
      for (int s = -1; s <= 1; s += 2) { int x = 20 + 4 * s; for (int i = 0; i < 5; i++) { g.dot(x - 1, (int)(28 + i + bob), INK); g.dot(x + 1, (int)(28 + i + bob), INK); g.dot(x, (int)(28 + i + bob), i < 4 ? WHITE : INK); } }
      return;
    case GRUMBLE:
      b.pair(6, 37, 3.4f, 1.8f);
      for (int i = -2; i <= 2; i++) b.add(20 + i * 5.2f, 14.5f + abs(i) * 2.6f - (i == 0), 1.8f, 5, ACCENT);
      b.pair(13, 28 + arm - bob, 2.6f, 3.4f); b.add(20, 26, 12, 10.5f, BODY, 2.6f);
      b.paint(g, bob - 0.5f);
      face(g, 24, 5, m == IDLE ? ANGRY : m, frame, true, bob); return;

    case PIPWING:                                                      // a round bird, for walkers
      b.pair(4, 37.5f, 3, 1.2f, ACCENT); b.pair(14, 24 + arm - bob, 3, 6, ACCENT); b.add(17.5f, 7, 1.2f, 3); b.add(21, 6, 1.2f, 3.6f); b.add(20, 28, 9.5f, 8.5f); b.add(20, 17.5f, 9, 8);
      b.paint(g, bob - 0.5f);
      g.blob(20, 31 + bob, 6, 5, 2, WHITE);
      face(g, 18, 4, m, frame, true, bob);
      g.blob(20, 22.5f + bob, 3, 1.8f, 2, INK); g.blob(20, 22 + bob, 2, 0.9f, 2, m == HAPPY || m == EAT ? WHITE : ACCENT); return;
    case MOSSBACK:                                                     // a tortoise with a garden on its back
      b.pair(9, 37, 3.6f, 1.8f); b.add(20, 25, 15.5f, 11, ACCENT, 2.4f); b.pair(13.5f, 33 + arm - bob, 2.4f, 2.8f); b.add(13, 11.5f, 1, 3); b.add(27, 11, 1, 3.4f); b.add(11, 8.5f, 2.6f, 1.8f); b.add(28, 7.5f, 2.6f, 1.8f); b.add(20, 27, 9.5f, 9);
      b.paint(g, bob - 0.5f);
      face(g, 24, 4, m, frame, true, bob); return;
    case KITTLE:                                                       // pointed ears: everyone's friend
      b.pair(5, 37, 3.2f, 1.8f); b.pair(9, 9.5f, 2, 4.5f); b.pair(7.6f, 11.5f, 3, 4); b.pair(10.5f, 29 + arm - bob, 2, 3.4f); b.add(20, 30, 8, 7); b.add(20, 19.5f, 11, 8);
      b.paint(g, bob - 0.5f);
      g.blob(11.5f, 11.5f + bob, 1, 2.2f, 2, ACCENT); g.blob(28.5f, 11.5f + bob, 1, 2.2f, 2, ACCENT);
      face(g, 19, 5, m, frame, true, bob);
      for (int s = -1; s <= 1; s += 2) { g.line(20 + s * 10, 21 + bob, 20 + s * 14, 20 + bob, INK); g.line(20 + s * 10, 23 + bob, 20 + s * 14, 24 + bob, INK); } return;
    case SOOTLE:                                                       // a dark puff with bright eyes: the night owl
      for (int i = 0; i < 9; i++) { float a = i * 0.6981f + (frame & 1) * 0.2f; b.add(20 + 11.5f * cosf(a), 25 + 10.5f * sinf(a), 3, 3, ACCENT); }
      b.add(20, 25, 12, 11, ACCENT); b.pair(5, 37, 3, 1.6f);
      b.paint(g, bob - 0.5f);
      g.blob(15, 22.5f + bob, 3.6f, 3.8f, 2, WHITE); g.blob(25, 22.5f + bob, 3.6f, 3.8f, 2, WHITE); g.blob(20, 28 + bob, 4.4f, 2.4f, 2, WHITE);
      face(g, 22, 5, m, frame, true, bob); return;

    // ---- Packet Pet: boxy, made of data -------------------------------------
    case PARCEL: {
      float sway = frame == 1 ? -1.0f : frame == 3 ? 1.0f : 0.0f;
      b.add(20 + sway, 26, 12, 10, BODY, 7);
      b.paint(g, 0);
      for (int y = 17; y <= 35; y++) for (int x = 18; x <= 22; x++) g.dot(x + (int)sway, y, ACCENT);
      for (int x = -10; x <= 10; x += 4) { g.dot(20 + x + (int)sway, 22, INK); g.dot(21 + x + (int)sway, 22, INK); }
      return;
    }
    case BIT:
      b.add(20, 31, 6, 6 - bob, BODY, 5);
      b.paint(g, bob);
      face(g, 29, 3, m, frame, false, bob); return;
    case NIBBLE:
      b.pair(5, 36.5f, 2.4f, 1.6f, ACCENT, 4); b.add(20, 13, 0.6f, 4); b.add(20, 9, 2, 2, ACCENT); b.add(20, 27, 10, 8.5f, BODY, 5);
      b.paint(g, bob - 0.5f);
      face(g, 25, 4, m, frame, false, bob); return;
    case BYTE:
      b.pair(6, 37, 3, 1.8f, ACCENT, 4); b.pair(6, 10.5f, 0.6f, 4); b.pair(6, 7, 1.8f, 1.8f, ACCENT);
      b.pair(13, 28 + arm - bob, 1.8f, 3.2f, ACCENT); b.add(20, 25, 11.5f, 10.5f, BODY, 5);
      b.paint(g, bob - 0.5f);
      face(g, 21, 5, m, frame, true, bob);
      for (int i = 0; i < 8; i++) if (((0xB5 >> i) ^ (frame >> 1)) & 1) g.dot(13 + i * 2, (int)(32 + bob), INK);
      return;
    case SENTRY:                                                       // helmet and shield
      b.pair(6, 37, 3.4f, 1.8f, ACCENT, 4); b.add(20, 28, 9.5f, 8, BODY, 4); b.add(20, 18, 11, 8, BODY, 4); b.add(20, 10.5f, 12, 4.5f, ACCENT, 3); b.add(20, 4.5f, 1.6f, 3, ACCENT);
      b.add(31, 28 + arm - bob, 5.5f, 6.5f, ACCENT, 3); b.add(8.5f, 28 + arm - bob, 2, 3.2f);
      b.paint(g, bob - 0.5f);
      g.blob(31, 28 + arm, 2.6f, 3.4f, 2, WHITE); g.line(31, 25 + arm, 31, 31 + arm, INK); g.line(29, 27 + arm, 33, 27 + arm, INK);
      face(g, 18, 4.5f, m, frame, true, bob); return;
    case SCOUT:                                                        // dish ears and a scarf
      b.pair(5, 37, 3.4f, 1.8f, ACCENT, 4); b.pair(11, 8 + (frame & 1), 5, 6.5f, ACCENT); b.add(20, 30, 8, 7, BODY, 3); b.add(20, 19, 10.5f, 8.5f, BODY, 3);
      b.pair(10.5f, 30 + arm - bob, 2, 3.2f);
      b.paint(g, bob - 0.5f);
      g.blob(9, 8 + bob, 2.4f, 3.6f, 2, WHITE); g.blob(31, 8 + bob, 2.4f, 3.6f, 2, WHITE);
      face(g, 17, 4.5f, m, frame, true, bob);
      g.blob(20, 28 + bob, 8, 1.6f, 4, ACCENT); g.blob(26, 31 + bob, 1.6f, 3, 3, ACCENT); return;
    case SCHOLAR:                                                      // mortarboard and glasses
      b.pair(5, 37, 3.4f, 1.8f, ACCENT, 4); b.add(20, 30, 9, 7, BODY, 3); b.add(20, 19, 10.5f, 8.5f, BODY, 3); b.add(20, 10, 8, 2.6f, ACCENT, 5); b.add(20, 6.5f, 14, 1.8f, ACCENT, 5);
      b.pair(11.5f, 30 + arm - bob, 2, 3.2f);
      b.paint(g, bob - 0.5f);
      face(g, 18, 5, m, frame, true, bob);
      for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 28; i++) { float a = i * 6.2832f / 28; g.dot((int)lroundf(20 + s * 5 + 3.6f * cosf(a)), (int)lroundf(18.4f + bob + 3.6f * sinf(a)), INK); }
      g.dot(20, (int)(18 + bob), INK);
      g.line(32, 7 + bob, 32, 13 + bob, INK); g.blob(32, 14 + bob, 1.2f, 2, 2, ACCENT); return;
    // The masters: what an adult becomes with a lot more practice
    case WARDEN:                                                       // full armour, plume and a tower shield
      b.pair(6, 37, 3.6f, 1.8f, ACCENT, 4); b.pair(11, 23, 4, 3, ACCENT, 3); b.add(20, 29, 9.5f, 8, BODY, 4); b.add(20, 18, 11, 8, BODY, 4); b.add(20, 10.5f, 12, 4.5f, ACCENT, 3); b.add(17, 4, 4, 2.4f, WHITE); b.add(23, 5, 3, 2, WHITE);
      b.add(31, 27 + arm - bob, 6, 8.5f, ACCENT, 5); b.add(8.5f, 28 + arm - bob, 2, 3.2f);
      b.paint(g, bob - 0.5f);
      g.blob(31, 27 + arm, 3.6f, 6, 4, WHITE); g.line(31, 21 + arm, 31, 33 + arm, INK); g.line(28, 25 + arm, 34, 25 + arm, INK);
      face(g, 18, 4.5f, m, frame, true, bob); return;
    case RANGER:                                                       // hood, big ears and an aerial staff
      b.pair(5, 37, 3.4f, 1.8f, ACCENT, 4); b.pair(12, 7 + (frame & 1), 5.5f, 6.5f, ACCENT); b.add(20, 30, 8.5f, 7, ACCENT, 3); b.add(20, 18, 11.5f, 9.5f, ACCENT, 2.6f); b.add(20, 19.5f, 9, 7, BODY, 3);
      b.add(34, 25, 0.8f, 11, WHITE, 4); b.pair(10.5f, 30 + arm - bob, 2, 3.2f);
      b.paint(g, bob - 0.5f);
      g.blob(8, 7 + bob, 2.6f, 3.6f, 2, WHITE); g.blob(32, 7 + bob, 2.6f, 3.6f, 2, WHITE);
      for (int r = 2; r <= 4; r += 2) for (int i = -3; i <= 3; i++) g.dot(34 + (int)lroundf(r * sinf(i * 0.35f)), (int)lroundf(14 - r * cosf(i * 0.35f)), INK);
      face(g, 17, 4.5f, m, frame, true, bob); return;
    case ORACLE:                                                       // floats, with a third eye and orbiting bits
      b.add(20, 34, 5, 3, ACCENT); b.add(20, 29, 9, 7, ACCENT, 2.4f); b.add(20, 19, 11, 9, BODY, 2.6f); b.add(20, 9.5f, 7, 2.4f, ACCENT, 4); b.pair(12, 29 + arm - bob, 2, 3.4f);
      b.paint(g, bob - 2);
      face(g, 18, 5, m, frame, true, bob);
      g.blob(20, 13 + bob, 2.2f, 1.4f, 2, WHITE); g.dot(20, (int)(13 + bob), INK);
      for (int i = 0; i < 4; i++) { float a = i * 1.5708f + frame * 0.39f; g.blob(20 + 17.5f * cosf(a), 22 + 7 * sinf(a), 1.2f, 1.2f, 5, i & 1 ? INK : ACCENT); } return;
    default:                                                           // GLITCH: a Byte with torn scan lines
      b.pair(6, 37, 3, 1.8f, ACCENT, 4); b.pair(13, 28 + arm - bob, 1.8f, 3.2f, ACCENT); b.add(14, 10.5f, 0.6f, 4); b.add(14, 7, 1.8f, 1.8f, ACCENT); b.add(26, 13, 0.6f, 3); b.add(20, 25, 11.5f, 10.5f, BODY, 5);
      b.paint(g, bob - 0.5f);
      face(g, 21, 5, m == IDLE ? ANGRY : m, frame, true, bob);
      for (int k = 0; k < 3; k++) {
        int y0 = 15 + k * 8 + (frame & 1) * 2, sh = k & 1 ? 3 : -3;
        for (int y = y0; y < y0 + 2; y++) { uint8_t t[N]; memcpy(t, g.p[y], N); for (int x = 0; x < N; x++) g.p[y][x] = (x - sh >= 0 && x - sh < N) ? t[x - sh] : 0; }
      }
      return;
  }
}

// The last few drawings are kept, because the ESP32-C3 has no float unit and redraws twice a second.
inline const Grid& cached(uint8_t form, Mood m, int frame, const Look& k = Look()) {
  struct Slot { Grid g; uint64_t key = ~0ull; }; static Slot slot[8]; static uint8_t next = 0;
  uint64_t key = lookKey(form, m, frame, k);
  for (Slot& s : slot) if (s.key == key) return s.g;
  Slot& s = slot[next++ & 7]; s.g = Grid(); draw(s.g, form, m, frame, k); s.key = key; return s.g;
}

// 1-bit portrait for sending to another pet: 40 x 40 = 200 bytes, 1 = black.
constexpr int PORTRAIT = N * N / 8;
inline void toPortrait(const Grid& g, uint8_t* out) {
  memset(out, 0, PORTRAIT);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
    uint8_t c = g.p[y][x];
    if (c == INK || (c == ACCENT && ((x + y) & 1))) out[(y * N + x) >> 3] |= 1 << (x & 7);
  }
}
inline bool portraitBit(const uint8_t* p, int x, int y) { int i = y * N + x; return p[i >> 3] >> (i & 7) & 1; }

}  // namespace critter
