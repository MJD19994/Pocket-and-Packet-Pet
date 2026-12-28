// backup.h - the whole save as one line of text, so it can be kept in a file and moved to another gadget.
#pragma once
#include "world.h"

namespace backup {
constexpr int BYTES = sizeof(pet::Pet) + sizeof(world::World), TEXT = BYTES * 2;
inline void write(const pet::Pet& p, const world::World& w, char* out) {      // out needs TEXT + 1; both checksums must be fresh
  static const char H[] = "0123456789abcdef"; const uint8_t* s[2] = {(const uint8_t*)&p, (const uint8_t*)&w}; const size_t n[2] = {sizeof p, sizeof w};
  for (int k = 0; k < 2; k++) for (size_t i = 0; i < n[k]; i++) { *out++ = H[s[k][i] >> 4]; *out++ = H[s[k][i] & 15]; }
  *out = 0;
}
inline int digit(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
inline bool read(const char* in, pet::Pet& p, world::World& w) {
  if (strlen(in) != (size_t)TEXT) return false;
  uint8_t b[BYTES]; for (int i = 0; i < BYTES; i++) { int hi = digit(in[2 * i]), lo = digit(in[2 * i + 1]); if (hi < 0 || lo < 0) return false; b[i] = hi << 4 | lo; }
  memcpy(&p, b, sizeof p); memcpy(&w, b + sizeof p, sizeof w); return pet::valid(p) && world::valid(w);
}
}  // namespace backup
