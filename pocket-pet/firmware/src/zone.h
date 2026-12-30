// ============================================================================
//  zone.h - turns the time from the internet (UTC) into the time on your wall,
//  daylight saving included. The rule comes from the phone, see setup_page.h.
//  Written as text it is "-300" (minutes from UTC, no clock changes) or
//  "-300 -240 3 2 0 120 11 1 0 120": winter, summer, then when summer starts and
//  when it ends, each as month, week (5 = the last), weekday (0 = Sunday) and
//  minutes after midnight on the clock before the change. More than 1440 minutes
//  is a day or more later, for rules like "the Friday before the last Sunday".
//  No Arduino code: test/test_zone.mjs checks it for every time zone on a PC.
// ============================================================================
#pragma once
#include <stdint.h>
#include <stdio.h>

namespace zone {
struct Edge { int month = 0, week = 0, day = 0, at = 0; };
struct Rule { int winter = 0, summer = 0; bool changes = false; Edge on, off; };
struct Local { int year, month, day, minutes, seconds; };

inline bool read(const char* s, Rule& r) {
  Rule n; char extra; Edge &a = n.on, &b = n.off;
  int got = sscanf(s, "%d %d %d %d %d %d %d %d %d %d %c", &n.winter, &n.summer, &a.month, &a.week, &a.day, &a.at, &b.month, &b.week, &b.day, &b.at, &extra);
  auto offset = [](int m) { return m >= -840 && m <= 840; }; auto edge = [](const Edge& e) { return e.month >= 1 && e.month <= 12 && e.week >= 1 && e.week <= 5 && e.day >= 0 && e.day <= 6 && e.at >= 0 && e.at < 5 * 1440; };
  if (got == 1 && offset(n.winter)) { r = n; return true; }
  if (got != 10 || !offset(n.winter) || !offset(n.summer) || n.summer <= n.winter || !edge(a) || !edge(b)) return false;
  n.changes = true; r = n; return true;
}

// Days since 1 January 1970, and back.
inline int64_t days(int y, int m, int d) { y -= m <= 2; int era = y / 400, e = y - era * 400, n = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return era * 146097LL + e * 365 + e / 4 - e / 100 + n - 719468; }
inline void date(int64_t z, int& y, int& m, int& d) { z += 719468; int era = z / 146097, e = z - era * 146097LL, n = (e - e / 1460 + e / 36524 - e / 146096) / 365, q = e - (365 * n + n / 4 - n / 100), k = (5 * q + 2) / 153; d = q - (153 * k + 2) / 5 + 1; m = k < 10 ? k + 3 : k - 9; y = n + era * 400 + (m <= 2); }

inline int64_t moment(const Edge& e, int year, int offset) {                 // in seconds UTC; offset = the one before the change
  int64_t first = days(year, e.month, 1), next = e.month == 12 ? days(year + 1, 1, 1) : days(year, e.month + 1, 1);
  int64_t d = first + (e.day - (int)((first + 4) % 7) + 7) % 7 + (e.week - 1) * 7; while (d >= next) d -= 7;
  return d * 86400 + (e.at - offset) * 60LL;
}
inline int offset(const Rule& r, int64_t utc) {
  if (!r.changes) return r.winter;
  int y, m, d; date((utc + r.winter * 60) / 86400, y, m, d); int64_t on = moment(r.on, y, r.winter), off = moment(r.off, y, r.summer);
  return (on < off ? utc >= on && utc < off : utc >= on || utc < off) ? r.summer : r.winter;      // the second case is south of the equator
}
inline Local local(const Rule& r, int64_t utc) {
  int64_t t = utc + offset(r, utc) * 60; Local l; date(t / 86400, l.year, l.month, l.day); l.minutes = t % 86400 / 60; l.seconds = t % 60; return l;
}
}  // namespace zone
