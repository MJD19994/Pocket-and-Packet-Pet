// Checks the rules for updating over WiFi on a PC.  Build:  g++ -std=c++17 -O2 -I../../../shared test_update.cpp -o u && ./u
// ./u <latest.txt> <version> also reads a real note, as flasher/pack.py writes it.
#include <fstream>
#include <sstream>
#include <string>
#include "update.h"
static int checks = 0, bad = 0;
#define CHECK(x) do { checks++; if (!(x)) { bad++; printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
int main(int argc, char** argv) {
  using namespace update; Offer o;
  // each one is newer than all of those before it
  static const char* const V[] = {"v0.2.0-beta.1", "v0.3.0-beta.1", "v0.3.0-beta.2", "v0.3.0-beta.10", "v0.3.0-beta.10.1", "v0.3.0-rc.1", "v0.3.0", "v0.3.1", "v0.4.0-beta.1", "v0.4.0", "v0.10.0", "v1.0.0-1", "v1.0.0-2", "v1.0.0-10", "v1.0.0-a", "v1.0.0-ab", "v1.0.0", "v10.0.0"};
  const int N = sizeof V / sizeof *V;
  for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) CHECK(newer(V[i], V[j]) == (i > j));
  for (const char* s : {"own build", "", "v", "v1", "v1.2", "v1.2.", "1.2.3", "v1.2.3-", "v1.2.3 ", "v1.2.3.4", "v1.2.x", "v1.2.3-be ta", "v1.2.3-\"x", "v99999999999.0.0", "v1.2.3-aaaaaaaaaaaaaaaaaaaaaaaaaaaa"}) { CHECK(!known(s)); CHECK(!newer(s, "v0.1.0")); CHECK(!newer("v9.0.0", s)); }
  const std::string sha(64, 'a'), good = "pet-update 1\nversion v0.4.0-beta.2\nsize 1257280\nsha256 " + sha + "\n";
  CHECK(parse(good.c_str(), o)); CHECK(!strcmp(o.version, "v0.4.0-beta.2")); CHECK(o.size == 1257280); CHECK(o.sha[0] == 0xAA && o.sha[31] == 0xAA);
  CHECK(parse((good + "notes something a later version may add\n").c_str(), o));
  std::string crlf; for (char c : good) { if (c == '\n') crlf += '\r'; crlf += c; } CHECK(parse(crlf.c_str(), o));
  for (std::string s : {std::string(), std::string("<!DOCTYPE html><html>404</html>"), "pet-update 2" + good.substr(12), good.substr(13), std::string("pet-update 1\nversion v0.4.0\nsize 1257280\n"), "pet-update 1\nsize 1257280\nsha256 " + sha, "pet-update 1\nversion v0.4.0\nsha256 " + sha, "pet-update 1\nversion v0.4.0\nsize 12\nsha256 " + sha,
       "pet-update 1\nversion v0.4.0\nsize -5\nsha256 " + sha, "pet-update 1\nversion v0.4.0\nsize 99999999\nsha256 " + sha, "pet-update 1\nversion v0.4.0\nsize 1257280x\nsha256 " + sha, "pet-update 1\nversion v0.4.0\nsize 1257280\nsha256 " + sha + "a", "pet-update 1\nversion v0.4.0\nsize 1257280\nsha256 " + sha.substr(1) + "g"}) CHECK(!parse(s.c_str(), o));
  for (size_t i = 0; i < good.size(); i++) { CHECK(!parse(good.substr(0, i).c_str(), o) || i == good.size() - 1); }                                    // cut off anywhere
  srand(1); for (int i = 0; i < 200000; i++) { std::string s = good; for (int k = rand() % 6; k >= 0; k--) s[rand() % s.size()] = rand(); if (parse(s.c_str(), o)) CHECK(known(o.version) && o.size > 100000 && o.size <= 0x1000000); else checks++; }
  // the words fit on the screen, and B only does something where it can
  for (int st = IDLE; st <= LOW_BATTERY; st++) for (int b = 0; b < 16; b++) {
    Status s; s.can = b & 1; s.state = (State)st; parse(good.c_str(), s.offer); Words w = words(s, b & 2 ? "v0.4.0-beta.1" : "own build", b & 4, b & 8); CHECK(w.line[0][0]);
    for (auto& l : w.line) CHECK(strlen(l) <= 25);
    if (!(b & 1) || !(b & 2) || ((b & 4) && s.busy())) CHECK(!w.button); else CHECK(w.button);
  }
  if (argc > 2) { std::ifstream f(argv[1]); std::stringstream t; t << f.rdbuf(); CHECK(parse(t.str().c_str(), o)); CHECK(!strcmp(o.version, argv[2])); CHECK(newer(o.version, "v0.3.0-beta.3")); CHECK(!newer(o.version, argv[2])); }
  printf("%d checks, %d failed\n", checks, bad); return bad != 0;
}
