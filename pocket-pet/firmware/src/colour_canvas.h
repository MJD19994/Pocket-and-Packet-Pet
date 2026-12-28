// ============================================================================
//  colour_canvas.h - 320 x 170 picture in 16-bit colour, for the T-Display-S3.
//  Plain C++, so test/screens_colour.cpp draws the same pictures on a PC.
//  Little pictures are enlarged with the Scale2x / Scale3x rules, which round
//  off the staircase edges instead of just making bigger squares.
// ============================================================================
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "font5x7.h"

typedef uint16_t Rgb;
constexpr Rgb rgb(uint32_t hex) { return (Rgb)((hex >> 19 & 31) << 11 | (hex >> 10 & 63) << 5 | (hex >> 3 & 31)); }
// a = 0 gives p, a = 32 gives q
inline Rgb mix(Rgb p, Rgb q, int a) {
  uint32_t x = (p | (uint32_t)p << 16) & 0x07E0F81F, y = (q | (uint32_t)q << 16) & 0x07E0F81F, r = (x * (32 - a) + y * a) >> 5 & 0x07E0F81F;
  return (Rgb)(r | r >> 16);
}

struct Paint {
  static constexpr int W = 320, H = 170;
  Rgb b[H][W];
  void clear(Rgb c) { for (int i = 0; i < W; i++) b[0][i] = c; for (int y = 1; y < H; y++) memcpy(b[y], b[0], sizeof b[0]); }
  void px(int x, int y, Rgb c) { if (x >= 0 && y >= 0 && x < W && y < H) b[y][x] = c; }
  void rect(int x, int y, int w, int h, Rgb c, int a = 32) {
    int x1 = x + w > W ? W : x + w, y1 = y + h > H ? H : y + h; if (x < 0) x = 0; if (y < 0) y = 0;
    for (int j = y; j < y1; j++) for (int i = x; i < x1; i++) b[j][i] = a == 32 ? c : mix(b[j][i], c, a);
  }
  void frame(int x, int y, int w, int h, Rgb c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y, 1, h, c); rect(x + w - 1, y, 1, h, c); }
  void fade(int x, int y, int w, int h, Rgb top, Rgb low) { for (int j = 0; j < h; j++) rect(x, y + j, w, 1, mix(top, low, h > 1 ? j * 32 / (h - 1) : 0)); }
  // A box with round corners; a < 32 lets the picture behind show through.
  void card(int x, int y, int w, int h, int r, Rgb c, int a = 32) {
    for (int j = 0; j < h; j++) {
      int d = j < r ? r - j : j >= h - r ? j - (h - r) + 1 : 0, in = 0;
      if (d) { float q = d - 0.5f; in = (int)(r - sqrtf((float)r * r - q * q) + 0.5f); }
      rect(x + in, y + j, w - 2 * in, 1, c, a);
    }
  }
  void oval(float cx, float cy, float rx, float ry, Rgb c, int a = 32) {
    if (rx <= 0 || ry <= 0) return;
    for (int y = (int)ceilf(cy - ry); y <= (int)floorf(cy + ry); y++) { float d = (y - cy) / ry, w = rx * sqrtf(1 - d * d > 0 ? 1 - d * d : 0); int x0 = (int)ceilf(cx - w); rect(x0, y, (int)floorf(cx + w) - x0 + 1, 1, c, a); }
  }
  void disc(float cx, float cy, float r, Rgb c, int a = 32) { oval(cx, cy, r, r, c, a); }
  void line(float x0, float y0, float x1, float y1, Rgb c, int thick = 1) {
    int s = (int)ceilf(fmaxf(fabsf(x1 - x0), fabsf(y1 - y0))); if (!s) s = 1;
    for (int i = 0; i <= s; i++) rect((int)lroundf(x0 + (x1 - x0) * i / s) - thick / 2, (int)lroundf(y0 + (y1 - y0) * i / s) - thick / 2, thick, thick, c);
  }
  // Point up when h > 0, down when h < 0. (x, y) is the tip.
  void triangle(int x, int y, int half, int h, Rgb c) { int n = h < 0 ? -h : h; for (int j = 0; j < n; j++) { int w = half * j / n; rect(x - w, h > 0 ? y + j : y - j, 2 * w + 1, 1, c); } }
  // Everything drawn so far gets darker and bluer: the lights are out.
  void night(int a) { for (auto& r : b) for (Rgb& p : r) p = mix(p, rgb(0x0B1030), a); }

  // Enlarge a w x h picture of colour numbers. at(x, y) gives a number, 0 = see-through; ink(number) gives its colour.
  template <class At, class Ink> void enlarge(int x, int y, int w, int h, int k, At at, Ink ink) {
    int n = k == 3 ? 3 : k % 2 == 0 ? 2 : 1, q = k / n;
    auto get = [&](int i, int j) -> int { return i < 0 || j < 0 || i >= w || j >= h ? 0 : at(i, j); };
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
      int e = get(i, j), o[9]; for (int& v : o) v = e;
      if (n > 1) {
        int u = get(i, j - 1), l = get(i - 1, j), r = get(i + 1, j), d = get(i, j + 1);
        if (u != d && l != r) {
          if (n == 2) { if (l == u) o[0] = l; if (u == r) o[1] = r; if (l == d) o[2] = l; if (d == r) o[3] = r; }
          else {
            int a = get(i - 1, j - 1), c = get(i + 1, j - 1), g = get(i - 1, j + 1), m = get(i + 1, j + 1);
            if (l == u) o[0] = l; if (u == r) o[2] = r; if (l == d) o[6] = l; if (d == r) o[8] = r;
            if ((l == u && e != c) || (u == r && e != a)) o[1] = u;
            if ((l == u && e != g) || (l == d && e != a)) o[3] = l;
            if ((u == r && e != m) || (d == r && e != c)) o[5] = r;
            if ((l == d && e != m) || (d == r && e != g)) o[7] = d;
          }
        }
      }
      for (int s = 0; s < n * n; s++) if (o[s]) rect(x + (i * n + s % n) * q, y + (j * n + s / n) * q, q, q, ink(o[s]));
    }
  }
  // Pictures written as text: ' ' or '.' is see-through, a letter is a colour from ink().
  template <class Ink> void art(int x, int y, const char* const* rows, int h, int k, Ink ink) {
    int w = strlen(rows[0]); enlarge(x, y, w, h, k, [&](int i, int j) -> int { char v = rows[j][i]; return v == ' ' || v == '.' ? 0 : v; }, ink);
  }
  void icon(int x, int y, const char* const* rows, int h, int k, Rgb c) { art(x, y, rows, h, k, [c](int) { return c; }); }

  static int width(const char* s, int k = 2) { int n = strlen(s); return n ? (n * 6 - 1) * k : 0; }
  void text(int x, int y, const char* s, Rgb c, int k = 2) {
    for (; *s; s++, x += 6 * k) { if (*s <= 32 || *s > 126) continue; const uint8_t* f = FONT5X7[*s - 32]; enlarge(x, y, 5, 8, k, [f](int i, int j) -> int { return f[i] >> j & 1; }, [c](int) { return c; }); }
  }
  void centre(int y, const char* s, Rgb c, int k = 2, int cx = W / 2) { text(cx - width(s, k) / 2, y, s, c, k); }
  void right(int x, int y, const char* s, Rgb c, int k = 2) { text(x - width(s, k), y, s, c, k); }
};
