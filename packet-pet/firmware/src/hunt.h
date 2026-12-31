// ============================================================================
//  hunt.h - two more games for the Dojo: Log hunt (one of four log lines is
//  trouble) and Crack the lock (a PIN that talks back). Rules only, no drawing.
// ============================================================================
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace hunt {

// ---- Log hunt. %d is filled in with a number from lo to hi. An hour of -1 means any time ----
struct Line { const char* text; int16_t lo, hi; int8_t hour = -1; };
struct Trouble { Line line; const char* why; };
static const Line CALM[] = {
  {"sshd: key login for anna from 10.0.0.%d", 2, 60}, {"dhcp: lease 192.168.1.%d renewed", 20, 200}, {"cron: backup finished, %d files", 120, 900}, {"nginx: GET /index.html 200, %d ms", 3, 90},
  {"dns: %d names answered from cache", 40, 900}, {"ntp: clock is %d ms off, corrected", 1, 40}, {"apt: %d security updates installed", 1, 9}, {"disk: /home is %d%% full", 20, 70},
  {"mail: %d messages delivered", 3, 60}, {"printer: page %d of 12 printed", 1, 12}, {"vpn: ben connected, code accepted (%d s)", 2, 9}, {"sshd: 1 wrong password for anna, then ok", 0, 0},
  {"cert: website certificate has %d days left", 40, 80}, {"fw: blocked %d stray packets from outside", 2, 30}, {"camera: moved, %d s clip saved at home", 5, 30}, {"router: up for %d days", 3, 90}};
static const Trouble BAD[] = {
  {{"sshd: %d wrong passwords for root", 200, 950, 3}, "Somebody is guessing. Use keys, not passwords"}, {{"sshd: admin logged in from a new country", 0, 0, 3}, "Right password, wrong person? Ask, then reset"},
  {{"camera: sent %d MB to unknown server", 200, 900, 4}, "A camera has no reason to call strangers"}, {{"user: new admin 'support%d' created", 1, 99, 2}, "Nobody makes admins at night. A way back in"},
  {{"log: history deleted by root", 0, 0, 4}, "Burglars wipe their footprints"}, {{"dns: %d odd names asked, x7f3a9.bad.example", 400, 950, -1}, "Data can be smuggled out inside DNS names"},
  {{"files: %d renamed to .locked in a minute", 300, 950, -1}, "Ransomware. Pull the plug on the network"}, {{"antivirus: switched off by script", 0, 0, 1}, "The first thing an intruder does"},
  {{"nginx: GET /../../etc/passwd 200", 0, 0, -1}, "200 means it worked: that file got out"}, {{"nginx: GET /login?user=' OR 1=1 -- 200", 0, 0, -1}, "SQL injection, and the site said yes"},
  {{"ports: %d tried in a row from one address", 300, 999, -1}, "A port scan: someone is trying the doors"}, {{"arp: the router's address has moved", 0, 0, -1}, "Someone may be sitting between you and it"},
  {{"vpn: ben connected twice, %d km apart", 800, 9000, -1}, "Nobody travels that fast. A stolen login"}, {{"usb: unknown keyboard typed %d keys in 1 s", 200, 900, -1}, "No human types like that: a rogue USB stick"},
  {{"mail: printer sent %d messages", 400, 950, 3}, "A printer that mails is somebody's spam bot"}, {{"cpu: 'updater' at %d%% all night", 95, 99, 4}, "Often a coin miner with a friendly name"},
  {{"sudo: guest is now root", 0, 0, -1}, "A guest should never get the keys"}, {{"backup: all %d copies deleted", 3, 30, 3}, "What ransomware does before it strikes"}};
constexpr int NCALM = sizeof CALM / sizeof CALM[0], NBAD = sizeof BAD / sizeof BAD[0], LINES = 4;
struct Page { char line[LINES][56]; uint8_t bad; const char* why; int last; };                 // last: which trouble it was, so the next is another one

template <class Rnd> void write(char* out, const Line& l, int hour, int minute, Rnd rnd) {
  int n = snprintf(out, 56, "%02d:%02d ", hour, minute); snprintf(out + n, 56 - n, l.text, l.hi ? l.lo + (int)rnd(l.hi - l.lo + 1) : 0);
}
template <class Rnd> void make(Page& p, Rnd rnd) {
  int b; do b = rnd(NBAD); while (b == p.last);
  p.last = b; p.why = BAD[b].why; p.bad = rnd(LINES);
  int used[LINES], hour = BAD[b].line.hour >= 0 ? BAD[b].line.hour : (int)rnd(24), minute = rnd(20);      // all four from about the same hour, or the clock would give it away
  for (int i = 0; i < LINES; i++) {
    if (i == p.bad) write(p.line[i], BAD[b].line, hour, minute, rnd);
    else { int c; bool again; do { c = rnd(NCALM); again = false; for (int j = 0; j < i; j++) again |= j != p.bad && used[j] == c; } while (again); used[i] = c; write(p.line[i], CALM[c], hour, minute, rnd); }
    minute += 1 + rnd(12);
  }
}
inline uint32_t patience(int score) { int t = 22000 - score * 600; return t < 9000 ? 9000 : t; }

// ---- Crack the lock: four digits from 1 to 6. After each try the lock says how many are right ----
constexpr int PINS = 4, DIGITS = 6, TRIES = 7;
struct Lock {
  uint8_t pin[PINS], tried[TRIES][PINS], placed[TRIES], loose[TRIES], now[PINS], at, tries; bool open;
  bool over() const { return open || tries == TRIES; }
  template <class Rnd> void make(Rnd rnd) { memset(this, 0, sizeof *this); for (uint8_t& d : pin) d = 1 + rnd(DIGITS); for (uint8_t& d : now) d = 1; }
  // placed: right digit in the right place. loose: right digit, but elsewhere
  static void judge(const uint8_t* pin, const uint8_t* guess, uint8_t& placed, uint8_t& loose) {
    int a[DIGITS + 1] = {0}, b[DIGITS + 1] = {0}; placed = loose = 0;
    for (int i = 0; i < PINS; i++) if (pin[i] == guess[i]) placed++; else { a[pin[i]]++; b[guess[i]]++; }
    for (int d = 1; d <= DIGITS; d++) loose += a[d] < b[d] ? a[d] : b[d];
  }
  void turn() { now[at] = now[at] % DIGITS + 1; }
  bool next() {                                                            // true once a try has been made
    if (++at < PINS) return false;
    memcpy(tried[tries], now, PINS); judge(pin, now, placed[tries], loose[tries]); open = placed[tries] == PINS; tries++; at = 0; return true;
  }
};
static const char* const LESSON[] = {"A good lock only says no, never how close", "This lock talks too much: that is a side channel", "Locking up after 5 tries stops this game cold", "Six digits: 100 times the work of four"};
}  // namespace hunt
