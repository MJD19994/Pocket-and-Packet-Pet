// web.h - what both demos need: a clock that the page moves along, three buttons, and a picture for the page to show.
#pragma once
#include <emscripten.h>
#include <stdint.h>
#include <string.h>
#define PAGE extern "C" EMSCRIPTEN_KEEPALIVE

static uint32_t now = 1000;                      // the pet's own milliseconds, which "skip an hour" moves along too
static uint32_t picture[170][320];               // what the page shows, as RGBA
static bool pressed[3];                          // A, B, C: a new press since the last frame
static uint32_t heldSince[3];                    // 0 = not down

static uint32_t rgba(uint16_t p) { return 0xFF000000u | (uint32_t)((p & 31) * 255 / 31) << 16 | (uint32_t)((p >> 5 & 63) * 255 / 63) << 8 | (uint32_t)((p >> 11) * 255 / 31); }
static uint32_t dice() { static uint32_t s = 0; if (!s) s = (uint32_t)(emscripten_random() * 4294967295.0) | 1; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }

PAGE void button(int i, int down) { if (i < 0 || i > 2) return; if (down && !heldSince[i]) pressed[i] = true; heldSince[i] = down ? now : 0; }
