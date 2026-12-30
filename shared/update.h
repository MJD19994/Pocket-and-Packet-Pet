// ============================================================================
//  update.h - updating a pet over WiFi: versions, the note on the website that
//  says what is new, and the words on the screen. Both pets use this one file.
//  updater.h does the download. USB with the web flasher always works too.
//  No Arduino code: packet-pet/firmware/test/test_update.cpp checks it on a PC.
// ============================================================================
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace update {
enum State : uint8_t { IDLE, JOINING, ASKING, LOADING, STARTING, NEWEST, READY, UPDATED, WENT_BACK, NO_JOIN, NO_ANSWER, DAMAGED, CUT_OFF, LOW_BATTERY };
constexpr int VERSION_ROOM = 24, ENOUGH = 30;                  // battery % needed when it is not on USB

// ---- versions: v1.2.3 or v1.2.3-beta.4. A version with a dash comes before the same one without. ----
inline bool number(const char*& s, uint32_t& n) { if (*s < '0' || *s > '9') return false; n = 0; while (*s >= '0' && *s <= '9') { if (n > 99999) return false; n = n * 10 + (*s++ - '0'); } return true; }
struct Version { uint32_t n[3]; char tail[VERSION_ROOM]; };
inline bool read(const char* s, Version& v) {
  if (!s || *s++ != 'v') return false;
  for (int i = 0; i < 3; i++) { if (i && *s++ != '.') return false; if (!number(s, v.n[i])) return false; }
  v.tail[0] = 0; if (!*s) return true;
  if (*s++ != '-' || !*s || strlen(s) >= sizeof v.tail) return false;
  for (const char* q = s; *q; q++) if (!((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '.')) return false;
  strcpy(v.tail, s); return true;
}
inline int compareTails(const char* a, const char* b) {
  if (!*a || !*b) return *a ? -1 : *b ? 1 : 0;
  while (*a && *b) {
    const char *p = a, *q = b; uint32_t x, y; bool m = number(p, x) && (!*p || *p == '.'), n = number(q, y) && (!*q || *q == '.');
    if (m && n) { if (x != y) return x < y ? -1 : 1; a = p; b = q; }
    else if (m != n) return m ? -1 : 1;
    else { while (*a && *a == *b && *a != '.') a++, b++; char c = *a == '.' ? 0 : *a, d = *b == '.' ? 0 : *b; if (c != d) return c < d ? -1 : 1; }
    if (*a == '.' && *b == '.') a++, b++;
  }
  return *a ? 1 : *b ? -1 : 0;
}
inline bool known(const char* s) { Version v; return read(s, v); }   // false for "own build"
inline bool newer(const char* there, const char* here) {
  Version a, b; if (!read(there, a) || !read(here, b)) return false;
  for (int i = 0; i < 3; i++) if (a.n[i] != b.n[i]) return a.n[i] > b.n[i];
  return compareTails(a.tail, b.tail) > 0;
}

// ---- the note on the website, one for each pet. flasher/pack.py writes it. Later versions may add lines, never change these. ----
//   pet-update 1
//   version v0.4.0-beta.1
//   size 1257280
//   sha256 <64 letters and digits>
struct Offer { char version[VERSION_ROOM]; uint32_t size; uint8_t sha[32]; };
inline bool parse(const char* s, Offer& o) {
  memset(&o, 0, sizeof o); bool ver = false, sha = false, first = true;
  while (*s) {
    char line[100]; int n = 0; while (*s && *s != '\n') { if (n < 99) line[n++] = *s; s++; } if (*s) s++;
    if (n && line[n - 1] == '\r') n--;
    line[n] = 0;
    if (first) { if (strcmp(line, "pet-update 1")) return false; first = false; continue; }
    if (!strncmp(line, "version ", 8)) { if (!known(line + 8) || strlen(line + 8) >= sizeof o.version) return false; strcpy(o.version, line + 8); ver = true; }
    if (!strncmp(line, "size ", 5)) { const char* q = line + 5; char* end; if (*q < '0' || *q > '9') return false; unsigned long z = strtoul(q, &end, 10); if (*end || z > 0x1000000) return false; o.size = z; }
    if (!strncmp(line, "sha256 ", 7)) {
      if (n != 7 + 64) return false;
      for (int i = 0; i < 64; i++) { char c = line[7 + i]; int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (d < 0) return false; o.sha[i / 2] = o.sha[i / 2] << 4 | d; }
      sha = true;
    }
  }
  return ver && sha && o.size > 100000;
}

// ---- what the Update page shows ----
struct Status {
  bool can = false;                                            // only a board with room for two copies of the firmware
  State state = IDLE; Offer offer = {}; uint8_t percent = 0;
  bool busy() const { return state >= JOINING && state <= STARTING; }
  bool ready() const { return state == READY; }
};
struct Words { char line[3][40]; const char* button; };        // button: what B does, or nullptr
// wifi: is one saved?  daily: does it also look by itself?
inline Words words(const Status& s, const char* here, bool wifi, bool daily) {
  Words w = {{"", "", ""}, nullptr};
  auto say = [&](const char* a, const char* b = "", const char* c = "") { const char* t[3] = {a, b, c}; for (int i = 0; i < 3; i++) snprintf(w.line[i], sizeof w.line[i], "%s", t[i]); };
  if (!s.can) { say("This one updates by USB,", "with the web flasher on", "a computer."); return w; }
  if (!known(here)) { say("You built this version", "yourself, so update it", "the way you installed it."); return w; }
  if (!wifi) { say("This needs your WiFi.", "Or update by USB, with", "the web flasher."); w.button = "set up"; return w; }
  w.button = "look";
  switch (s.state) {
    case IDLE: if (daily) say("Look for a new version?", "On Guard I also look", "by myself, once a day."); else say("Look for a new version?", "WiFi is only on while", "it looks."); break;
    case JOINING: say("Joining your WiFi..."); w.button = nullptr; break;
    case ASKING: say("Looking..."); w.button = nullptr; break;
    case LOADING: say("Getting it...", "Keep it switched on."); w.button = nullptr; break;
    case STARTING: say("Got it!", "Starting again..."); w.button = nullptr; break;
    case NEWEST: say("This is the newest one."); break;
    case READY: say("A new version is ready!", s.offer.version, "Your pet stays as it is."); w.button = "install"; break;
    case UPDATED: say("The update worked!", "Now on", here); break;
    case WENT_BACK: say("The update didn't start,", "so I went back to", here); break;
    case NO_JOIN: say("Could not join your WiFi.", "Too far away, or a new", "password?"); break;
    case NO_ANSWER: say("No answer from the", "website. Is the internet", "working? Try again later."); break;
    case DAMAGED: say("The download was damaged.", "Nothing has changed.", "Look again?"); break;
    case CUT_OFF: say("The download stopped.", "Nothing has changed.", "Look again?"); break;
    case LOW_BATTERY: say("The battery is too low.", "Plug in USB or charge it", "first."); break;
  }
  return w;
}
}  // namespace update
