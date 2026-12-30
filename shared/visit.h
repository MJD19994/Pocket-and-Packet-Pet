// ============================================================================
//  visit.h - the message two pets swap when they meet (ESP-NOW broadcast)
//  It carries a picture of the pet, so Pocket Pet and Packet Pet can meet each
//  other without knowing each other's creatures. No names, addresses or location:
//  the id is a new random number for every visit.
//  Both pets use this one file. Changing the message means updating both pets,
//  so there is room to spare in it, and unknown traits are read as plain ones.
// ============================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include "critter.h"

namespace visit {
constexpr int VERSION = 3, CHANNEL = 1, PIC = 200, MIN_RSSI = -62;      // -62 dBm: roughly the same desk
struct __attribute__((packed)) Hello {
  char tag[4];                                             // "PPET"
  uint8_t version;
  uint8_t kind;                                            // 0 Pocket Pet, 1 Packet Pet
  uint8_t sure;                                            // 1 = and I know that you hear me
  uint16_t generation, id, heard;                          // heard = the id of the pet I am talking to, 0 = nobody yet
  char name[12];                                           // creature type, zero-ended
  uint8_t form; critter::Genes g;                          // what an egg would inherit
  uint8_t court;                                           // 1 = would like to have an egg together
  uint8_t gift;                                            // Pocket Pet food 0 to 7, or 255
  uint8_t hat, spare[5];                                        // sent as 0
  uint8_t pic[PIC];                                        // 40 x 40, one bit per pixel
  uint16_t sum;
};
static_assert(sizeof(Hello) == 248 && sizeof(critter::Genes) == 12, "ESP-NOW takes 250 bytes at most, and both pets must agree");

inline uint16_t sumOf(const Hello& h) {
  const uint8_t* b = (const uint8_t*)&h; uint32_t a = 1, c = 0;
  for (unsigned i = 0; i < sizeof(Hello) - 2; i++) { a = (a + b[i]) % 251; c = (c + a) % 251; }
  return (uint16_t)(c << 8 | a);
}
inline void seal(Hello& h) { memcpy(h.tag, "PPET", 4); h.version = VERSION; h.sum = sumOf(h); }

// A creature of the right kind, and a grown one when it would like an egg.
inline bool fits(const Hello& h) {
  using namespace critter;
  if (h.kind) return h.form >= PARCEL && h.form <= GLITCH && (!h.court || (h.form >= SENTRY && h.form <= ORACLE));
  return (h.form < PARCEL || adultIndex(h.form) >= 0) && (!h.court || adultIndex(h.form) >= 0);
}
// Anyone can send radio packets, so nothing is trusted until it passes here.
inline bool open(const uint8_t* data, int len, Hello& out) {
  if (len != (int)sizeof(Hello)) return false;
  memcpy(&out, data, sizeof(Hello));
  if (memcmp(out.tag, "PPET", 4) || out.version != VERSION || out.kind > 1 || out.sum != sumOf(out)) return false;
  if (out.sure > 1 || out.court > 1 || (out.gift > 7 && out.gift != 255) || !fits(out)) return false;
  critter::Genes g; memcpy(&g, &out.g, sizeof g); g = critter::tame(g); memset(g.spare, 0, sizeof g.spare); memcpy(&out.g, &g, sizeof g);
  if (out.hat >= critter::HAT_COUNT) out.hat = 0;
  out.name[11] = 0;
  for (char* c = out.name; *c; c++) if (*c < 32 || *c > 126) *c = '?';
  return true;
}
// A pet whose firmware speaks another version of this message: they cannot meet until both are updated.
inline bool stranger(const uint8_t* data, int len) { return len > 5 && !memcmp(data, "PPET", 4) && data[4] != VERSION; }
inline critter::Partner partner(const Hello& h) { critter::Partner p; p.kind = h.kind; p.form = h.form; memcpy(&p.g, &h.g, sizeof p.g); return p; }

// Two pets have met only once each knows that the other one hears it. Otherwise one could walk away with an egg and the other with nothing.
// Broadcasts reach everybody, so each pet settles on one other, and gives up on it after a while if that one is busy with a third.
class Meeting {
 public:
  static constexpr uint32_t GOODBYE_MS = 5000;             // keeps talking this long afterwards, so that the other one gets there too
  Hello guest{};
  void begin(const Hello& portrait, uint16_t id) { mine = portrait; mine.id = me = id ? id : 1; lock = 0; sure = done = false; }
  // Give it every Hello that passed open(). True once, when the two have met.
  bool hear(const Hello& h, uint32_t now) {
    if (done || !h.id || h.id == me) return false;
    if (lock && (now - lockAt > (sure ? GOODBYE_MS + 1000u : 1000u + me % 700) || (h.id == lock && h.heard && h.heard != me && sure))) { lock = 0; sure = false; }
    if (!lock || (!sure && h.heard == me && h.id != lock)) { lock = h.id; sure = false; lockAt = now; }
    if (h.id != lock || h.heard != me) return false;
    sure = true; lockAt = now;
    if (!h.sure) return false;
    guest = h; done = true; doneAt = now; return true;
  }
  const Hello& say() { mine.heard = lock; mine.sure = sure; seal(mine); return mine; }
  bool met() const { return done; }
  bool over(uint32_t now) const { return done && now - doneAt > GOODBYE_MS; }

 private:
  Hello mine{}; uint16_t me = 1, lock = 0; bool sure = false, done = false; uint32_t lockAt = 0, doneAt = 0;
};
}  // namespace visit
