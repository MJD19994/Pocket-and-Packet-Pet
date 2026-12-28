// canvas.h - 144 x 168 one-bit picture, stored exactly as the Sharp display wants it
// (18 bytes a line, leftmost pixel in bit 0, 1 = white).
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "font5x7.h"

struct Canvas {
  static constexpr int W = 144, H = 168, ROW = W / 8;
  uint8_t b[H][ROW];
  Canvas() { clear(); }
  void clear(bool white = true) { memset(b, white ? 0xFF : 0, sizeof b); }
  void px(int x, int y, bool black = true) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    if (black) b[y][x >> 3] &= ~(1 << (x & 7)); else b[y][x >> 3] |= 1 << (x & 7);
  }
  bool black(int x, int y) const { return !(b[y][x >> 3] >> (x & 7) & 1); }
  void rect(int x, int y, int w, int h, bool k = true) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px(i, j, k); }
  void frame(int x, int y, int w, int h, bool k = true) { rect(x, y, w, 1, k); rect(x, y + h - 1, w, 1, k); rect(x, y, 1, h, k); rect(x + w - 1, y, 1, h, k); }
  void invert(int x, int y, int w, int h) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if (i >= 0 && j >= 0 && i < W && j < H) b[j][i >> 3] ^= 1 << (i & 7); }
  static int width(const char* s, int k = 1) { int n = strlen(s); return n ? (n * 6 - 1) * k : 0; }
  void text(int x, int y, const char* s, int k = 1, bool ink = true) {
    for (; *s; s++, x += 6 * k) {
      if (*s < 32 || *s > 126) continue;
      for (int c = 0; c < 5; c++) for (int r = 0; r < 8; r++) if (FONT5X7[*s - 32][c] >> r & 1) rect(x + c * k, y + r * k, k, k, ink);
    }
  }
  void centre(int y, const char* s, int k = 1, bool ink = true) { text((W - width(s, k)) / 2, y, s, k, ink); }
  // Little pictures written as text, '#' = black.
  void icon(int x, int y, const char* const* rows, int n, int k = 1, bool ink = true) {
    for (int j = 0; j < n; j++) for (int i = 0; rows[j][i]; i++) if (rows[j][i] == '#') rect(x + i * k, y + j * k, k, k, ink);
  }
};
