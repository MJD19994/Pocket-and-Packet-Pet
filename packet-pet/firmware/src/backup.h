// ============================================================================
//  backup.h - the whole pet as one line of text: form, XP, bits, hats, badges,
//  alert log. Used by the Fix-it page and by `save` and `load` over USB, so a
//  backup from one works in the other. The WiFi details, device list and names
//  are not in it.
//  No Arduino code: test/test_logic.cpp checks it on a PC.
// ============================================================================
#pragma once
#include <string>
#include "kit.h"
#include "packet_core.h"

namespace backup {
constexpr size_t HEX_LEN = 2 * (sizeof(packet::Pet) + sizeof(kit::Kit)), OLD_LEN = 2 * (sizeof(packet::PetV2) + sizeof(kit::Kit)), LONGEST = HEX_LEN + 16;
inline void hex(std::string& o, const void* p, size_t n) { static const char D[] = "0123456789abcdef"; const uint8_t* b = (const uint8_t*)p; for (size_t i = 0; i < n; i++) { o += D[b[i] >> 4]; o += D[b[i] & 15]; } }
inline std::string write(packet::Pet p, kit::Kit k) { p.sum = packet::checksum(p); k.sum = kit::checksum(k); std::string o = "load "; o.reserve(LONGEST); hex(o, &p, sizeof p); hex(o, &k, sizeof k); return o; }
inline bool unhex(const char* s, void* p, size_t n) {
  uint8_t* b = (uint8_t*)p;
  for (size_t i = 0; i < n * 2; i++) { char c = s[i]; int x = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; if (x < 0) return false; b[i / 2] = i & 1 ? b[i / 2] | x : x << 4; }
  return true;
}
// Takes the line with or without "load ", and spaces or line ends around it. False leaves p and k alone.
inline bool read(const char* s, packet::Pet& p, kit::Kit& k) {
  auto blank = [](char c) { return c == ' ' || c == '\r' || c == '\n' || c == '\t'; };
  while (blank(*s)) s++;
  if (!strncmp(s, "load ", 5)) s += 5;
  while (blank(*s)) s++;
  size_t n = strlen(s); while (n && blank(s[n - 1])) n--;
  if (n != HEX_LEN && n != OLD_LEN) return false;              // backups made by v0.3 still work
  size_t m = n == OLD_LEN ? sizeof(packet::PetV2) : sizeof(packet::Pet); uint8_t raw[sizeof(packet::Pet)];
  packet::Pet a; kit::Kit b; if (!unhex(s, raw, m) || !unhex(s + 2 * m, &b, sizeof b) || !packet::read(raw, m, a) || !kit::valid(b)) return false;
  if (!a.rng || !b.rng) return false;                          // the dice would stop rolling
  for (const kit::Past& q : b.past) if (q.grade && (q.grade < 'A' || q.grade > 'F')) return false;
  p = a; k = b; return true;
}
}  // namespace backup
