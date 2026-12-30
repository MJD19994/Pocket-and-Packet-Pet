// Checks how the WiFi password is locked, on a PC.
// Needs Mbed TLS (Ubuntu: apt install libmbedtls-dev).
// Build:  g++ -std=c++17 -O2 -I../../../shared test_vault.cpp -lmbedcrypto -o v && ./v
#include <cstdio>
#include <cstdlib>
#include <string>
#include "vault.h"
static long checks = 0, bad = 0;
#define CHECK(x) do { checks++; if (!(x)) { bad++; if (bad < 20) printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
int main() {
  using namespace vault; srand(1); uint8_t chip[CHIP], nonce[NONCE]; char out[ROOM]; Box b, c;
  auto fresh = [&] { for (auto& x : nonce) x = rand(); }; for (auto& x : chip) x = rand();
  for (size_t len = 0; len <= MOST; len++) {                    // every length a password can have, including none
    std::string p; for (size_t i = 0; i < len; i++) p += (char)(33 + rand() % 94);
    fresh(); CHECK(lock(p.c_str(), "Home", chip, nonce, b)); CHECK(unlock(b, "Home", chip, out) && p == out);
    if (len >= 4) CHECK(std::string((char*)&b, sizeof b).find(p.substr(0, 4)) == std::string::npos);
  }
  CHECK(!lock(std::string(64, 'x').c_str(), "Home", chip, nonce, b));
  fresh(); CHECK(lock("correct horse", "Home", chip, nonce, b)); fresh(); CHECK(lock("correct horse", "Home", chip, nonce, c)); CHECK(memcmp(b.body, c.body, sizeof b.body));   // same password, different result
  CHECK(!unlock(b, "Cafe", chip, out) && !out[0]);              // another network
  for (size_t i = 0; i < CHIP; i++) { uint8_t other[CHIP]; memcpy(other, chip, CHIP); other[i] ^= 1; CHECK(!unlock(b, "Home", other, out) && !out[0]); }    // another chip
  for (size_t i = 0; i < sizeof b * 8; i++) { Box d = b; ((uint8_t*)&d)[i / 8] ^= 1 << i % 8; CHECK(!unlock(d, "Home", chip, out) && !out[0]); }              // damaged
  CHECK(unlock(b, "Home", chip, out) && !strcmp(out, "correct horse"));
  printf("%ld checks, %ld failed\n", checks, bad); return bad != 0;
}
