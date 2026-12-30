// The other half of test_zone.mjs, which says how to run both. Reads lines of "rule|UTC seconds|the right offset in minutes".
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "zone.h"
static long checks = 0, bad = 0;
#define CHECK(x) do { checks++; if (!(x)) { bad++; if (bad < 20) printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
int main() {
  zone::Rule r; char line[160];
  while (fgets(line, sizeof line, stdin)) {
    char* a = strchr(line, '|'); long long t; int want; if (!a) continue;
    *a = 0; CHECK(sscanf(a + 1, "%lld|%d", &t, &want) == 2 && zone::read(line, r)); int got = zone::offset(r, t); checks++; if (got != want && ++bad < 20) printf("FAILED %s at %lld: %d, not %d\n", line, t, got, want);
  }
  CHECK(checks > 100000);
  // The date and time that come out, against known moments.
  CHECK(zone::read("-300 -240 3 2 0 120 11 1 0 120", r));
  auto is = [&](long long t, int y, int m, int d, int hour, int minute, int s) { zone::Local l = zone::local(r, t); return l.year == y && l.month == m && l.day == d && l.minutes == hour * 60 + minute && l.seconds == s; };
  CHECK(is(1798602948, 2026, 12, 29, 22, 55, 48)); CHECK(is(1805007599, 2027, 3, 14, 1, 59, 59)); CHECK(is(1805007600, 2027, 3, 14, 3, 0, 0)); CHECK(is(1798779599, 2026, 12, 31, 23, 59, 59)); CHECK(is(1798779600, 2027, 1, 1, 0, 0, 0)); CHECK(is(1835413200 + 43200, 2028, 2, 29, 12, 0, 0));
  // Every day of a century, there and back.
  for (int64_t d = zone::days(2000, 1, 1), n = 0; n < 36525; n++) { int y, m, q; zone::date(d + n, y, m, q); CHECK(zone::days(y, m, q) == d + n && m >= 1 && m <= 12 && q >= 1 && q <= 31); }
  for (const char* s : {"", "x", "900", "-841", "60 0 3 5 0 60 10 5 0 120", "0 60 13 5 0 60 10 5 0 120", "0 60 3 6 0 60 10 5 0 120", "0 60 3 5 7 60 10 5 0 120", "0 60 3 5 0 7200 10 5 0 120", "0 60 3 5 0 60", "0 60 3 5 0 60 10 5 0 120 1"}) { zone::Rule k; k.winter = 77; CHECK(!zone::read(s, k) && k.winter == 77); }
  printf("%ld checks, %ld failed\n", checks, bad); return bad != 0;
}
