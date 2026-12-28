// ============================================================================
//  visit.h - the message two pets swap when they meet (ESP-NOW broadcast)
//  It carries a picture of the pet, so Pocket Pet and Packet Pet can meet each
//  other without knowing each other's creatures. No names, IDs or location.
//  Both pets use this one file. Changing the message means updating both pets.
// ============================================================================
#pragma once
#include <stdint.h>
#include <string.h>

namespace visit {
constexpr int CHANNEL = 1, PIC = 200, MIN_RSSI = -62;      // -62 dBm: roughly the same desk
struct __attribute__((packed)) Hello {
  char tag[4];                                             // "PPET"
  uint8_t version;                                         // 2
  uint8_t kind;                                            // 0 Pocket Pet, 1 Packet Pet
  uint8_t sawYou;                                          // 1 once the sender has heard someone
  uint16_t generation;
  char name[12];                                           // creature type, zero-ended
  uint8_t form, genes[4];                                  // Pocket Pet only: what an egg would inherit
  uint8_t court;                                           // 1 = would like to have an egg together
  uint8_t gift;                                            // Pocket Pet food 0 to 7, or 255
  uint8_t pic[PIC];                                        // 40 x 40, one bit per pixel
  uint16_t sum;
};
static_assert(sizeof(Hello) <= 250, "ESP-NOW limit");

inline uint16_t sumOf(const Hello& h) {
  const uint8_t* b = (const uint8_t*)&h; uint32_t a = 1, c = 0;
  for (unsigned i = 0; i < sizeof(Hello) - 2; i++) { a = (a + b[i]) % 251; c = (c + a) % 251; }
  return (uint16_t)(c << 8 | a);
}
inline void seal(Hello& h) { memcpy(h.tag, "PPET", 4); h.version = 2; h.sum = sumOf(h); }

// Anyone can send radio packets, so nothing is trusted until it passes here.
inline bool open(const uint8_t* data, int len, Hello& out) {
  if (len != (int)sizeof(Hello)) return false;
  memcpy(&out, data, sizeof(Hello));
  if (memcmp(out.tag, "PPET", 4) || out.version != 2 || out.kind > 1 || out.sum != sumOf(out)) return false;
  if (out.genes[0] > 6 || out.genes[1] > 4 || out.genes[2] > 3 || out.genes[3] > 2 || out.court > 1 || (out.gift > 7 && out.gift != 255)) return false;
  out.name[11] = 0;
  for (char* c = out.name; *c; c++) if (*c < 32 || *c > 126) *c = '?';
  return true;
}
}  // namespace visit
