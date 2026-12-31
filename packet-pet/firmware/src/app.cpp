// app.cpp - all the drawing for Packet Pet
#include "version.h"
#include "app.h"

static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; }
// The palette. Themes swap the first five, warnings keep their colours.
static uint16_t BG, PANEL, LINE, TEXT, DIM;
static uint16_t GREEN = rgb(74, 222, 148), AMBER = rgb(255, 184, 76), RED = rgb(255, 92, 92), BLUE = rgb(96, 172, 255), VIOLET = rgb(182, 140, 255);
static void theme(uint8_t t) {
  static constexpr uint16_t P[kit::THEMES][5] = {
    {rgb(12, 16, 26), rgb(24, 31, 46), rgb(48, 60, 84), rgb(226, 234, 244), rgb(134, 150, 176)}, {rgb(0, 10, 4), rgb(4, 30, 14), rgb(16, 76, 38), rgb(140, 255, 170), rgb(64, 168, 96)},
    {rgb(16, 8, 0), rgb(40, 22, 4), rgb(92, 54, 12), rgb(255, 204, 120), rgb(196, 134, 56)}, {rgb(28, 10, 44), rgb(52, 22, 78), rgb(104, 52, 140), rgb(255, 224, 250), rgb(200, 144, 214)},
    {rgb(238, 232, 218), rgb(220, 211, 192), rgb(184, 172, 148), rgb(44, 40, 36), rgb(112, 102, 88)}};
  BG = P[t][0]; PANEL = P[t][1]; LINE = P[t][2]; TEXT = P[t][3]; DIM = P[t][4]; bool paper = t == 4;       // darker signal colours on the light one
  GREEN = paper ? rgb(20, 128, 76) : rgb(74, 222, 148); AMBER = paper ? rgb(172, 98, 0) : rgb(255, 184, 76); RED = paper ? rgb(200, 40, 40) : rgb(255, 92, 92); BLUE = paper ? rgb(30, 92, 180) : rgb(96, 172, 255); VIOLET = paper ? rgb(112, 62, 190) : rgb(182, 140, 255);
}
static const lgfx::IFont* const SMALL = &fonts::Font0; static const lgfx::IFont* const MID = &fonts::Font2; static const lgfx::IFont* const BIG = &fonts::FreeSansBold12pt7b;
static uint16_t secColour(uint8_t s) { return s == air::OPEN || s == air::WEP ? RED : s == air::WPA ? AMBER : s == air::WPA2 ? TEXT : GREEN; }

static void put(LGFX_Sprite& g, const char* s, int x, int y, uint16_t c, const lgfx::IFont* f = MID, lgfx::textdatum_t d = lgfx::top_left) { g.setFont(f); g.setTextDatum(d); g.setTextColor(c); g.drawString(s, x, y); }
// Shortens text so it fits: names from the air can be any length.
static void fit(LGFX_Sprite& g, const char* s, int x, int y, int w, uint16_t c, const lgfx::IFont* f = MID) {
  char t[72]; strncpy(t, s, 71); t[71] = 0; g.setFont(f); int n = strlen(t);
  if (g.textWidth(t) > w) { while (n > 1) { t[--n] = 0; strcpy(t + n, ".."); if (g.textWidth(t) <= w) break; t[n] = 0; } }
  put(g, t, x, y, c, f);
}

// The pet's fonts have no accents or other alphabets. The page shows those names in full.
static void named(char* out, const char* s) { while (*s) { *out++ = (uint8_t)*s < 0x80 ? *s : '?'; s++; while (((uint8_t)*s & 0xC0) == 0x80) s++; } *out = 0; }

void App::grid(LGFX_Sprite& g, int x, int y, int k, const critter::Grid& c, uint16_t body, uint16_t accent) {
  for (int j = 0; j < 40; j++) for (int i = 0; i < 40; i++) {
    uint8_t v = c.p[j][i]; if (!v) continue;
    g.fillRect(x + i * k, y + j * k, k, k, v == critter::INK ? rgb(6, 8, 14) : v == critter::BODY ? body : v == critter::ACCENT ? accent : 0xFFFF);
  }
}
App::Coat App::coat(uint8_t f) {
  switch (f) {
    case critter::SENTRY: case critter::WARDEN: return {0x78BEFF, 0x3268C4};
    case critter::SCOUT: case critter::RANGER: return {0xFFD078, 0xE26C3C};
    case critter::SCHOLAR: case critter::ORACLE: return {0xC8AAFF, 0x6C48BE};
    case critter::GLITCH: return {0xFF7896, 0x5AF0F0};
    case critter::PARCEL: return {0xD6AA78, 0xF0E2C4};
    default: return {0x6CE8B0, 0x249676};
  }
}
static uint16_t rgb(uint32_t c) { return rgb(c >> 16, c >> 8 & 255, c & 255); }
void App::petAs(LGFX_Sprite& g, int x, int y, int k, critter::Mood m, const critter::Look& look) {
  uint8_t f = core.p.form; int fr = now_ / 450 % 12; fr = fr == 11 ? 3 : fr & 1;
  uint16_t body = rgb(coat(f).body), acc = rgb(coat(f).accent);
  g.fillEllipse(x + 20 * k, y + 38 * k + k / 2, 13 * k, k + 2, PANEL);
  // a light rim so the dark outline shows on the dark background
  const critter::Grid& c = critter::cached(f, m, fr, look);
  for (int j = 0; j < 40; j++) for (int i = 0; i < 40; i++) if (c.p[j][i] == critter::INK) g.fillRect(x + i * k - 1, y + j * k - 1, k + 2, k + 2, LINE);
  grid(g, x, y, k, c, body, acc);
}
// The two that merged, side by side.
void App::pair(LGFX_Sprite& g, int x, int y) {
  const packet::Pet& p = core.p; critter::Look l; l.g = p.mate; Coat m = p.mateKind ? coat(p.mateForm) : Coat{0xE8E0D0, 0x9A8F7C};      // a Pocket Pet, in the colours of its screen
  grid(g, x, y, 1, critter::cached(p.form, critter::HAPPY, 0, look()), rgb(coat(p.form).body), rgb(coat(p.form).accent)); grid(g, x + 60, y, 1, critter::cached(p.mateForm, critter::HAPPY, 0, l), rgb(m.body), rgb(m.accent)); put(g, "+", x + 50, y + 14, TEXT, MID, lgfx::top_center);
}
App::Status App::status(critter::Mood m) const {
  switch (m) {
    case critter::ANGRY: return {"Alert!", RED};
    case critter::HAPPY: return {"Happy", GREEN};
    case critter::SICK: return {"Glitched", VIOLET};
    case critter::SAD: return core.p.fuel < 15 ? Status{"Hungry", AMBER} : Status{"Sad", VIOLET};
    case critter::SLEEP: return {"Asleep", DIM};
    case critter::WORRIED: return {"Worried", AMBER};
    case critter::YAWN: return {"Sleepy", DIM};
    default: return !guarding ? Status{"Relaxed", GREEN} : gear->link() == Gear::UP ? Status{"On Guard", BLUE} : Status{"Guard paused", AMBER};
  }
}
// Held up on guard. It burns red for a while after an alert.
void App::lantern(LGFX_Sprite& g, int x, int y) {
  int f = now_ / 180 % 3; bool lit = gear->link() == Gear::UP; uint16_t c = !lit ? DIM : jumpy() ? RED : AMBER;
  g.fillRect(x - 1, y, 3, 52, LINE); g.fillRect(x - 6, y, 13, 3, LINE);
  if (lit) g.drawCircle(x, y + 13, 11 + f, PANEL);
  g.fillRoundRect(x - 6, y + 5, 13, 16, 3, LINE); g.fillRoundRect(x - 4, y + 7, 9, 12, 2, c); if (lit) g.fillEllipse(x, y + 13 - f, 2, 3, TEXT);
}
// The checkup's magnifying glass, moving over three little machines.
void App::glass(LGFX_Sprite& g, int x, int y) {
  int t = now_ / 30 % 160, at = t < 80 ? t : 160 - t;
  for (int i = 0; i < 3; i++) { int bx = x + 6 + i * 32; bool hit = abs(x + at - bx - 8) < 16; g.fillRoundRect(bx, y + 4, 18, 13, 2, hit ? GREEN : LINE); g.fillRect(bx + 3, y + 7, 12, 7, BG); g.fillRect(bx + 5, y + 19, 8, 2, hit ? GREEN : LINE); }
  int cx = x + at, cy = y + 11; for (int r = 14; r < 17; r++) g.drawCircle(cx, cy, r, AMBER); for (int i = 0; i < 4; i++) g.drawLine(cx + 11 + i, cy + 12, cx + 21 + i, cy + 23, AMBER);
}
// Scouting: whiffs of WiFi drifting to its nose.
void App::scent(LGFX_Sprite& g, int x, int y) {
  for (int i = 0; i < 3; i++) { int t = (now_ / 25 + i * 16) % 48, px = x + 24 - t / 2, py = y + (int)(4 * sinf(t * 0.35f + i)); if (t < 40) g.fillCircle(px, py, t < 20 ? 2 : 1, i == 1 ? GREEN : AMBER); }
}
void App::bar(LGFX_Sprite& g, int x, int y, int w, int v, uint16_t c) { g.fillRoundRect(x, y, w, 8, 4, LINE); if (v > 3) g.fillRoundRect(x, y, w * v / 100, 8, 4, c); }
void App::head(LGFX_Sprite& g, const char* t, uint16_t c) { g.fillRect(0, 0, W, 22, PANEL); g.fillRect(0, 0, 5, 22, c); put(g, t, 13, 3, TEXT); }
void App::foot(LGFX_Sprite& g, const char* s) { put(g, s, W / 2, 158, DIM, SMALL, lgfx::top_center); }

void App::draw(LGFX_Sprite& g, uint32_t now) {
  now_ = now; const packet::Pet& p = core.p; char s[80];
  theme(locker.k.theme); g.fillScreen(BG);
  switch (mode) {
    case HOME: {
      static const char* const M[7] = {"Scout", "Guard", "Checkup", "Dojo", "Toolbox", "Visit", "Me"};
      static const char* const D[7] = {"sniff out networks", "watch my network", "test my own gear", "lessons and games", "tags, channels, log", "meet another pet", "stats, quests, hats"};
      const uint16_t C[7] = {AMBER, BLUE, GREEN, VIOLET, TEXT, RED, DIM};
      for (int y = 126; y < 150; y += 6) g.drawFastHLine(0, y, 176, PANEL);
      critter::Mood m = acting(); pet(g, 24, 14 - hop(), 3, m);
      if (m == critter::SLEEP) for (int i = 0; i < 3; i++) { int t = (now / 60 + i * 20) % 60; put(g, "z", 122 + t / 3 + i * 3, 52 - t / 2, t < 45 ? DIM : LINE, i ? SMALL : MID); }
      if (guarding) lantern(g, 158, 78);
      if (p.hasMate) {                                         // the parcel of two pets that merged. It opens after a fork
        int up = now / 300 % 14 == 3 ? 2 : 0; g.fillEllipse(17, 148, 14, 3, PANEL); const critter::Grid& c = critter::cached(critter::PARCEL, critter::IDLE, 0); grid(g, -3, 111 - up, 1, c, rgb(coat(critter::PARCEL).body), rgb(coat(critter::PARCEL).accent));
      }
      Status st = status(m); put(g, st.word, 172, 4, st.colour, MID, lgfx::top_right);
      if (guarding) { int sx = 172 - g.textWidth(st.word) - 14; uint16_t sc = gear->link() == Gear::UP ? BLUE : DIM; g.fillRect(sx, 5, 9, 6, sc); g.fillTriangle(sx, 11, sx + 8, 11, sx + 4, 15, sc); g.fillRect(sx + 4, 6, 1, 7, TEXT); g.fillRect(sx + 2, 8, 5, 1, TEXT); }
      put(g, critter::name(p.form), 8, 4, TEXT); snprintf(s, sizeof s, "Lv %d", core.level()); put(g, s, 172, 21, GREEN, SMALL, lgfx::top_right); snprintf(s, sizeof s, "%u bits", locker.k.bits); put(g, s, 8, 21, AMBER, SMALL); for (int i = 0; i < locker.k.forks && i < 5; i++) g.fillTriangle(9 + i * 9, 39, 16 + i * 9, 39, 12 + i * 9, 32, VIOLET);
      g.fillRect(180, 0, 140, H, PANEL);
      for (int i = 0; i < 7; i++) { int y = 28 + i * 15; if (i == item) g.fillRoundRect(184, y - 1, 132, 16, 4, C[i]); put(g, M[i], 192, y, i == item ? BG : TEXT); }
      put(g, D[item], 250, 138, DIM, SMALL, lgfx::top_center);
      put(g, "fuel", 188, 6, DIM, SMALL); bar(g, 214, 6, 40, p.fuel, p.fuel < 15 ? RED : AMBER); put(g, "mood", 188, 16, DIM, SMALL); bar(g, 214, 16, 40, p.mood, p.mood < 15 ? RED : VIOLET);
      if (battery >= 0) { g.drawRoundRect(284, 6, 26, 12, 2, DIM); g.fillRect(310, 10, 2, 4, DIM); g.fillRect(286, 8, 22 * battery / 100, 8, battery < 15 ? RED : charging ? AMBER : GREEN); }
      char worry[40]; bool one = pick.waiting(); if (one) snprintf(worry, sizeof worry, "today: %s", lab::SERVICES[pick.v.serv].name);
      const char* line = now - saidAt < 6000 && saidAt ? speech : p.glitched ? "f33d m3... pl34se" : p.fuel < 15 ? "a Scout walk feeds me" : p.mood < 15 ? "shall we do something?" : now - lastKey > 60000 ? "zzz" : jumpy() ? "after that alert" : guarding && gear->link() != Gear::UP ? "looking for our WiFi" : gear->updateNews() && now / 5000 % 3 == 1 ? "new version: Me > Settings" : p.hasMate && now / 5000 % 3 == 0 ? "Me > Fork: our parcel" : one ? (now / 4000 & 1 ? "see the Fix-it page" : worry) : "all quiet";
      put(g, ">", 8, 152, GREEN); fit(g, line, 20, 152, 154, TEXT);
      put(g, "A next  B ok  C prev", 250, 156, DIM, SMALL, lgfx::top_center); break;
    }
    case SCOUT: {
      head(g, "Scouting", AMBER); snprintf(s, sizeof s, "ch %d", gear->channel()); put(g, s, 312, 3, AMBER, MID, lgfx::top_right);
      { bool sniff = now / 1600 % 3 && mood() == critter::IDLE; pet(g, sniff ? now / 140 & 1 : 0, 30 - (sniff && now / 140 & 1 ? 2 : 0), 2, mood()); if (sniff) scent(g, 64, 70); }
      snprintf(s, sizeof s, "%d", watch.count); put(g, s, 92, 32, TEXT, BIG); int w = g.textWidth(s); put(g, watch.count == 1 ? "network" : "networks", 98 + w, 38, DIM);
      static const uint8_t SEC[5][2] = {{air::OPEN, air::OPEN}, {air::WEP, air::WPA}, {air::WPA2, air::WPA2}, {air::WPA2_3, air::WPA3}, {air::OWE, air::ENTERPRISE}};
      static const char* const L[5] = {"open", "WEP, WPA", "WPA2", "WPA3", "other"};
      for (int i = 0; i < 5; i++) {
        int n = watch.tally(SEC[i][0]) + (SEC[i][1] != SEC[i][0] ? watch.tally(SEC[i][1]) : 0), y = 62 + i * 14;
        put(g, L[i], 92, y + 1, DIM, SMALL); int bw = watch.count ? 120 * n / watch.count : 0;
        g.fillRect(150, y, 120, 9, PANEL); g.fillRect(150, y, bw, 9, i == 0 ? RED : i == 1 ? AMBER : i == 2 ? BLUE : GREEN); snprintf(s, sizeof s, "%d", n); put(g, s, 278, y + 1, TEXT, SMALL);
      }
      int kn = watch.kicksNow(now); snprintf(s, sizeof s, "kick-offs in 10 s: %d", kn); put(g, s, 312, 41, kn >= watch.kickLimit / 2 ? RED : DIM, SMALL, lgfx::top_right);
      put(g, ">", 8, 136, GREEN); fit(g, now - saidAt < 5000 && saidAt ? speech : "listening, not sending", 20, 136, 290, TEXT);
      foot(g, "A list   C home"); break;
    }
    case NETS: {
      head(g, "Networks nearby", AMBER); snprintf(s, sizeof s, "%d of %d", watch.count ? row + 1 : 0, watch.count); put(g, s, 312, 3, DIM, MID, lgfx::top_right);
      int o[air::MAX_NETS]; order(o);
      int top = row / 4 * 4;
      for (int i = 0; i < 4 && top + i < watch.count; i++) {
        const air::Net& n = watch.nets[o[top + i]]; int y = 26 + i * 20; if (top + i == row) g.fillRoundRect(4, y - 1, 312, 19, 4, PANEL);
        fit(g, n.hidden ? "(hidden)" : n.ssid, 12, y, 168, n.home ? GREEN : TEXT); put(g, air::secName(n.sec), 188, y, secColour(n.sec)); snprintf(s, sizeof s, "%d", n.rssi); put(g, s, 310, y, DIM, MID, lgfx::top_right);
      }
      if (row < watch.count) {
        const air::Net& n = watch.nets[o[row]]; g.drawFastHLine(8, 110, 304, LINE);
        snprintf(s, sizeof s, "%02X:%02X:%02X:%02X:%02X:%02X   channel %d", n.bssid[0], n.bssid[1], n.bssid[2], n.bssid[3], n.bssid[4], n.bssid[5], n.ch); put(g, s, 12, 116, DIM, SMALL);
        put(g, n.wps ? "WPS is on" : "WPS off", 12, 130, n.wps ? AMBER : GREEN, SMALL); put(g, n.pmfMust ? "kick-off proof (PMF required)" : n.pmfCan ? "PMF optional" : "no PMF: can be kicked off", 92, 130, n.pmfMust ? GREEN : n.pmfCan ? TEXT : AMBER, SMALL);
        put(g, n.sec == air::OPEN ? "Everything sent here can be read by anyone" : n.sec <= air::WPA ? "Broken security: upgrade it" : n.wps ? "If it is yours: turn WPS off" : "Looks reasonable", 12, 143, TEXT, SMALL);
      }
      foot(g, "A next   B walk to it   C back"); break;
    }
    case GUARD: {
      Gear::Link l = gear->link(); int kn = watch.kicksNow(now); uint16_t c = l == Gear::UP ? (kn >= watch.kickLimit / 2 ? AMBER : BLUE) : AMBER;
      head(g, "On guard", c); fit(g, watch.home, 180, 3, 134, DIM);
      pet(g, 6, 30, 3, l != Gear::UP ? critter::SAD : jumpy() ? critter::WORRIED : watchful()); lantern(g, 134, 80);
      put(g, l == Gear::UP ? "All calm" : l == Gear::JOINING ? "Joining..." : "No WiFi", 146, 34, l == Gear::UP ? GREEN : AMBER, BIG);
      uint32_t m = (now - guardAt) / 60000; snprintf(s, sizeof s, "watching for %lu h %02lu min", (unsigned long)(m / 60), (unsigned long)(m % 60)); put(g, s, 146, 62, DIM);
      put(g, "Kick-offs in 10 s", 146, 84, TEXT); snprintf(s, sizeof s, "%d", kn); put(g, s, 312, 84, TEXT, MID, lgfx::top_right); put(g, "Decoy ports", 146, 100, TEXT); put(g, l == Gear::UP ? "armed" : "off", 312, 100, TEXT, MID, lgfx::top_right);
      put(g, "Devices I know", 146, 116, TEXT); snprintf(s, sizeof s, "%d", devices.v.count); put(g, s, 312, 116, TEXT, MID, lgfx::top_right); put(g, "Also: fakes, floods, router", 146, 135, DIM, SMALL); put(g, "swaps, newcomers.", 146, 145, DIM, SMALL); foot(g, "B stop guarding   C home, and stay on guard"); break;
    }
    case CONSENT:
      head(g, "Checkup", GREEN); pet(g, 0, 34, 2, critter::IDLE);
      put(g, "Your network only", 96, 34, TEXT, BIG);
      fit(g, watch.home, 96, 62, 214, GREEN); put(g, "I knock on every device here.", 96, 82, DIM); put(g, "Only check a network you own", 96, 97, DIM); put(g, "or have permission to test.", 96, 112, DIM);
      put(g, "Hold B: it is mine, go", W / 2, 136, GREEN, MID, lgfx::top_center); foot(g, "C cancel"); break;
    case LAB: {
      head(g, "Checkup", GREEN); int pr = gear->labProgress(); Gear::Link l = gear->link();
      pet(g, 120, 34, 2, pr < 0 || l == Gear::FAILED ? critter::SAD : now / 1200 & 1 ? critter::GLANCE_R : critter::IDLE); if (pr >= 0 && l == Gear::UP) glass(g, 212, 70);
      if (pr < 0 || l == Gear::FAILED) put(g, pr < 0 ? "Not a private network: I will not scan it" : "Could not join your WiFi", W / 2, 136, AMBER, MID, lgfx::top_center);
      else { bar(g, 40, 146, 240, pr, GREEN); snprintf(s, sizeof s, l != Gear::UP ? "joining your WiFi" : pr < 40 ? "looking for devices" : "%d devices, knocking on doors", gear->report().hosts); put(g, s, W / 2, 134, DIM, SMALL, lgfx::top_center); }
      foot(g, "C stop"); break;
    }
    case REPORT: {
      const lab::Report& r = gear->report(); head(g, "Checkup report", GREEN); char gr = r.grade(); uint16_t c = gr <= 'B' ? GREEN : gr == 'C' ? AMBER : RED;
      g.fillRoundRect(10, 30, 62, 62, 10, c); char t[2] = {gr, 0}; g.setTextSize(2); put(g, t, 41, 62, BG, BIG, lgfx::middle_center); g.setTextSize(1);
      snprintf(s, sizeof s, "%d devices%s", r.hosts, r.full ? " (more not checked)" : ""); put(g, s, 86, 30, TEXT); snprintf(s, sizeof s, "%d to fix", r.count(2)); put(g, s, 86, 50, r.count(2) ? RED : DIM); snprintf(s, sizeof s, "%d to look at", r.count(1)); put(g, s, 86, 70, r.count(1) ? AMBER : DIM);
      if (was.grade) { snprintf(s, sizeof s, "last time: %c", was.grade); put(g, s, 306, 30, DIM, MID, lgfx::top_right); int d = was.red - r.count(2); if (d) { snprintf(s, sizeof s, d > 0 ? "%d fixed!" : "%d new", d > 0 ? d : -d); put(g, s, 306, 50, d > 0 ? GREEN : RED, MID, lgfx::top_right); } }
      uint32_t ip; int sv; g.fillRoundRect(8, 98, 304, 54, 6, PANEL);
      bool okay = false; if (r.finding(row, ip, sv, &okay)) {
        const lab::Service& v = lab::SERVICES[sv]; snprintf(s, sizeof s, "%u.%u.%u.%u", (unsigned)(ip >> 24), (unsigned)(ip >> 16 & 255), (unsigned)(ip >> 8 & 255), (unsigned)(ip & 255));
        for (int i = 0; i < devices.v.count; i++) if (devices.v.d[i].ip == ip && *book.name(devices.v.d[i].mac)) named(s, book.name(devices.v.d[i].mac));
        fit(g, s, 18, 104, 160, TEXT);
        snprintf(s, sizeof s, "%s (%u)", v.name, v.port); put(g, s, 302, 104, okay ? DIM : v.risk == 2 ? RED : v.risk ? AMBER : GREEN, MID, lgfx::top_right); put(g, okay ? "You marked this as fine" : v.advice, 18, 122, DIM); snprintf(s, sizeof s, "%d / %d", row + 1, r.findings()); put(g, s, 302, 138, DIM, SMALL, lgfx::top_right);
      } else put(g, "No open doors on my list. Nice.", W / 2, 116, GREEN, MID, lgfx::top_center);
      foot(g, "A next   B fix it on my phone   C home"); break;
    }
    case DOJO: {
      head(g, daily < 0 ? "Dojo" : "Daily ten", VIOLET); if (daily < 0) snprintf(s, sizeof s, "streak %d  best %d", p.streak, p.bestStreak); else snprintf(s, sizeof s, "%d of 10, %d right", daily + 1, dailyRight); put(g, s, 312, 3, VIOLET, MID, lgfx::top_right);
      put(g, q.ask, W / 2, 31, TEXT, MID, lgfx::top_center);
      for (int i = 0; i < 3; i++) {
        int y = 52 + i * 26; uint16_t c = picked < 0 ? PANEL : i == q.right ? GREEN : i == picked ? RED : PANEL;
        g.fillRoundRect(76, y, 236, 22, 6, c); g.fillRoundRect(76, y, 24, 22, 6, LINE); char k[2] = {(char)('A' + i), 0}; put(g, k, 88, y + 3, TEXT, MID, lgfx::top_center); put(g, q.opt[i], 108, y + 3, c == PANEL ? TEXT : BG);
      }
      pet(g, -4, 54, 2, picked < 0 ? critter::IDLE : picked == q.right ? critter::HAPPY : critter::REFUSE);
      if (picked >= 0) { fit(g, q.why, 76, 134, 240, AMBER); foot(g, daily < 0 ? "A or B next question   C back" : "any button: next"); } else foot(g, "press A, B or C"); break;
    }
    case STATS: {
      head(g, critter::name(p.form), TEXT); snprintf(s, sizeof s, "%lu days old", (unsigned long)(p.age / 1440)); put(g, s, 312, 3, DIM, MID, lgfx::top_right); pet(g, 4, 34, 2, critter::HAPPY);
      static const char* const T[3] = {"Guard", "Scout", "Scholar"}; const uint16_t C[3] = {BLUE, AMBER, VIOLET}; uint32_t mx = 1; for (uint32_t x : p.xp) if (x > mx) mx = x;
      for (int i = 0; i < 3; i++) { int y = 32 + i * 20; put(g, T[i], 96, y, TEXT); bar(g, 156, y + 4, 110, (int)(p.xp[i] * 100 / mx), C[i]); snprintf(s, sizeof s, "%lu", (unsigned long)p.xp[i]); put(g, s, 312, y, DIM, MID, lgfx::top_right); }
      snprintf(s, sizeof s, "%lu networks met   %lu questions", (unsigned long)p.nets, (unsigned long)p.answers); put(g, s, 96, 98, DIM); snprintf(s, sizeof s, "%lu checkups   %lu alerts   %u visits", (unsigned long)p.labs, (unsigned long)p.alerts, p.friends); put(g, s, 96, 114, DIM);
      uint32_t x = core.total(); if (x < packet::XP_MASTER) { snprintf(s, sizeof s, "grows in %lu XP", (unsigned long)((x < packet::XP_NIBBLE ? packet::XP_NIBBLE : x < packet::XP_BYTE ? packet::XP_BYTE : x < packet::XP_ADULT ? packet::XP_ADULT : packet::XP_MASTER) - x)); put(g, s, 96, 134, GREEN); }
      snprintf(s, sizeof s, "forks: %d", locker.k.forks); put(g, s, 312, 134, VIOLET, MID, lgfx::top_right); foot(g, "any button: back"); break;
    }
    case SETTINGS: {
      head(g, "Settings", DIM); put(g, PET_VERSION, 312, 6, DIM, MID, lgfx::top_right); snprintf(s, sizeof s, "Brightness: %d%%", p.bright * 100 / 240); char b[24]; strcpy(b, s);
      const char* L[6] = {gear->hasWifi() ? "Change my WiFi" : "Set up my WiFi", sure && row == 1 ? "Press B again to forget it" : "Forget my WiFi", p.sound ? "Sound: on" : "Sound: off", b, gear->update().ready() ? "Update: one is ready" : "Update", sure && row == 5 ? "Press B again: new parcel" : "Start over"};
      for (int i = 0; i < 6; i++) { int y = 28 + i * 21; if (i == row) g.fillRoundRect(10, y - 2, 300, 20, 5, PANEL); put(g, L[i], 22, y, i == row ? GREEN : TEXT); }
      foot(g, "A next   B change   C back"); break;
    }
    case PORTAL:
      head(g, "Set up your WiFi", GREEN); put(g, "On your phone, join this network:", 14, 32, DIM); put(g, gear->portalName(), 14, 50, TEXT, BIG); put(g, "Password", 14, 82, DIM); put(g, gear->portalPass(), 96, 78, AMBER, BIG);
      put(g, "Then open http://192.168.4.1", 14, 110, TEXT); put(g, "2.4 GHz only. Phone alerts and clock are set there too.", 14, 134, DIM, SMALL); foot(g, "C cancel"); break;
    case UPDATE: {
      update::Status u = gear->update(); if (weak && !u.busy()) u.state = update::LOW_BATTERY;
      update::Words t = update::words(u, PET_VERSION, gear->hasWifi(), gear->daily()); bool good = u.state == update::UPDATED || u.state == update::NEWEST || u.state == update::READY || u.state == update::STARTING;
      head(g, "Update", GREEN); put(g, PET_VERSION, 312, 3, DIM, MID, lgfx::top_right); pet(g, 8, 36, 2, u.state == update::WENT_BACK ? critter::SAD : good ? critter::HAPPY : critter::IDLE);
      if (stopping) { put(g, "Stopping...", 204, 72, TEXT, MID, lgfx::top_center); break; }
      for (int i = 0; i < 3; i++) put(g, t.line[i], 204, 38 + i * 22, i == 1 && u.ready() ? AMBER : !i && good ? GREEN : TEXT, MID, lgfx::top_center);
      if (u.state == update::LOADING) { bar(g, 104, 90, 200, u.percent, GREEN); snprintf(s, sizeof s, "%d%%", u.percent); put(g, s, 204, 104, AMBER, MID, lgfx::top_center); }
      if (u.can && gear->hasWifi() && !u.busy()) put(g, gear->daily() ? "A daily look on Guard: yes" : "A daily look on Guard: no", 204, 124, DIM, SMALL, lgfx::top_center);
      snprintf(s, sizeof s, t.button ? "B %s   C back" : u.state == update::STARTING ? "" : u.busy() ? "C stop" : "C back", t.button); foot(g, s); break;
    }
    case WEB: {
      Gear::Link l = gear->link(); const findings::Gate& w = gear->gate(); head(g, "Fix-it page", GREEN); fit(g, watch.home, 180, 3, 134, DIM);
      if (l != Gear::UP) { pet(g, 120, 34, 2, l == Gear::FAILED ? critter::SAD : critter::IDLE); put(g, l == Gear::FAILED ? "Could not join your WiFi. Trying again." : "Joining your WiFi...", W / 2, 132, l == Gear::FAILED ? AMBER : DIM, MID, lgfx::top_center); foot(g, "C back"); break; }
      if (cheering()) { int hop = now / 200 & 1 ? 6 : 0; pet(g, 100, 28 - hop, 3, critter::HAPPY); for (int i = 0; i < 18; i++) { int x = (i * 59 + 11) % 320, y = 26 + ((i * 43 + (now - cheerAt) / 20) % 118); if (x < 96 || x > 220) g.fillRect(x, y, 4, 4 + i % 3, i % 3 ? i % 3 == 1 ? GREEN : AMBER : VIOLET); } put(g, speech, W / 2, 148, GREEN, MID, lgfx::top_center); break; }
      put(g, "On a phone or computer on this WiFi, open", 14, 30, DIM); snprintf(s, sizeof s, "http://%s", gear->address()); put(g, s, 14, 47, TEXT, BIG); put(g, "or http://packet-pet.local", 14, 74, DIM);
      g.fillRoundRect(8, 96, 304, 38, 6, PANEL); put(g, "PIN", 20, 107, DIM); snprintf(s, sizeof s, "%.3s %.3s", w.pin, w.pin + 3); put(g, s, 62, 105, AMBER, BIG);
      if (gear->checking()) put(g, "checking one device", 302, 108, GREEN, MID, lgfx::top_right); else if (w.wrong) { snprintf(s, sizeof s, "%d wrong PIN%s", w.wrong, w.wrong == 1 ? "" : "s"); put(g, s, 302, 108, RED, MID, lgfx::top_right); } else if (w.used) put(g, "someone is in", 302, 108, GREEN, MID, lgfx::top_right);
      put(g, "The page closes when you leave this screen.", 14, 142, DIM, SMALL); foot(g, "C close it"); break;
    }
    case VISIT:
      head(g, courting ? "Merging" : "Visiting", RED); pet(g, 120, 40, 2, critter::IDLE);
      for (int i = 0; i < 3; i++) if ((int)(now / 300 % 4) > i) { g.drawArc(160, 82, 52 + i * 14, 50 + i * 14, 330, 30, GREEN); g.drawArc(160, 82, 52 + i * 14, 50 + i * 14, 150, 210, GREEN); }
      put(g, oldNear() ? "That pet needs an update first" : courting ? "Pick this on the other pet too" : "Open Visit on the other pet too", W / 2, 140, oldNear() ? AMBER : DIM, MID, lgfx::top_center); foot(g, "C stop"); break;
    case MET: {
      head(g, byCode ? "From a friend" : "A visitor!", family ? GREEN : RED); pet(g, 24, 26, 3, critter::HAPPY); int hop = now / 300 & 1 ? 4 : 0;
      g.fillRoundRect(172, 28, 126, 112, 10, rgb(204, 208, 200));
      for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) if (critter::portraitBit(guest.pic, 39 - x, y)) g.fillRect(185 + x * 5 / 2, 32 + hop + y * 5 / 2, 3, 3, rgb(38, 40, 44));
      if (family || lonely || hopeful) snprintf(s, sizeof s, "%s: %s", guest.name, metLine()); else snprintf(s, sizeof s, "%s came round%s", guest.name, !cheered ? " again" : guest.gift != 255 ? " with a gift" : ""); put(g, s, W / 2, 144, family ? GREEN : TEXT, MID, lgfx::top_center); break;
    }
    case ALERT: {
      air::Alert a = watch.alert; bool on = now / 400 & 1; const air::Net& n = watch.alertNet; g.fillRect(0, 0, W, 26, on ? RED : rgb(120, 30, 40)); put(g, air::alertTitle(a), W / 2, 5, 0xFFFF, MID, lgfx::top_center);
      pet(g, 0, 40, 2, critter::ANGRY);
      static const char* const L[air::ALERTS][3] = {{"", "", ""},
        {"", "Fix: WPA3, or require PMF.", "It does not show who sent them."}, {"Your name, weak lock. Keep off!", "New router or mesh point of yours?", "Press B to trust it."}, {"Uses your WiFi name. New to me.", "New router or mesh point of yours?", "Press B to trust it."},
        {"Nothing should ever knock there.", "Find out what that device is,", "and why it is looking around."}, {"Somebody is inventing networks.", "It clutters your WiFi list.", "Harmless to you, but a nuisance."}, {"It says yes to every name.", "Turn off auto-join, forget old", "open networks on your phone."},
        {"Someone's WiFi pet is out walking.", "It collects login handshakes.", "A long password or WPA3 beats it."}, {"Traffic may be going through", "another machine. New router?", "Then press B. If not: unplug."}, {"Never seen it here before.", "Yours or a guest's? Press B.", "If not: change the WiFi password."},
        {"Away from its owner, and still here", "after you moved. Check your bag.", "Yours or a friend's? Press B."}, {"A gadget for radio tinkering.", "Mostly curious people. Say no to", "pop-ups you did not ask for."}};
      summary(s, sizeof s); const char *l1 = a == air::KICK_STORM ? (watch.alertHome ? "Aimed at YOUR network." : "Aimed at a network nearby.") : L[a][0], *l2 = L[a][1], *l3 = L[a][2];
      fit(g, s, 88, 36, 224, AMBER); put(g, l1, 88, 60, TEXT); put(g, l2, 88, 82, DIM); put(g, l3, 88, 98, DIM);
      if (n.bssid[0] | n.bssid[1] | n.bssid[2] | n.bssid[5]) { snprintf(s, sizeof s, "%02X:%02X:%02X:%02X:%02X:%02X", n.bssid[0], n.bssid[1], n.bssid[2], n.bssid[3], n.bssid[4], n.bssid[5]); put(g, s, 88, 124, DIM, SMALL); }
      foot(g, askable(a) ? "A dismiss   B it is fine" : "A dismiss"); break;
    }
    case TAGS: case METER: case FIND: case DEVICES: case LOG: case PASS: drawTools(g, now); break;
    default: drawFun(g, now); break;
  }
}

static void when(char* s, int n, uint32_t t) {                // day and time from local seconds since 1970
  if (!t) { snprintf(s, n, "no clock"); return; }
  int d = t / 86400, y = 1970, m = 0; static const uint8_t M[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; static const char* const N[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  auto leap = [](int y) { return y % 4 == 0 && (y % 100 || y % 400 == 0); };
  while (d >= 365 + leap(y)) d -= 365 + leap(y++);
  while (d >= M[m] + (m == 1 && leap(y))) { d -= M[m] + (m == 1 && leap(y)); m++; }
  snprintf(s, n, "%d %s %02d:%02d", d + 1, N[m], (int)(t % 86400 / 3600), (int)(t % 3600 / 60));
}
static void mac(char* s, int n, const uint8_t* m) { snprintf(s, n, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]); }

void App::drawTools(LGFX_Sprite& g, uint32_t now) {
  char s[80];
  if (mode == TAGS) {
    head(g, "Tag watch", AMBER); snprintf(s, sizeof s, "%d place%s", tracker.place + 1, tracker.place ? "s" : ""); put(g, s, 312, 3, DIM, MID, lgfx::top_right); int top = row / 4 * 4;
    if (!tracker.count) { pet(g, 120, 28, 2, critter::IDLE); put(g, "No tags near you. Keep me with you while you move.", W / 2, 120, DIM, MID, lgfx::top_center); }
    for (int i = 0; i < 4 && top + i < tracker.count; i++) {
      const tags::Tag& t = tracker.t[top + i]; int y = 28 + i * 24; if (top + i == row) g.fillRoundRect(4, y - 2, 312, 22, 4, PANEL);
      put(g, tags::typeName(t.type), 12, y, t.told && !t.ignore ? RED : TEXT); snprintf(s, sizeof s, "%lu min", (unsigned long)((t.seen - t.first) / 60000)); put(g, s, 190, y, DIM, MID, lgfx::top_right);
      put(g, t.type == tags::FLIPPER ? "gadget" : t.ignore ? "mine" : t.places > 1 && t.away ? "moves too" : t.away ? "alone" : "with owner", 200, y, t.places > 1 && t.away && !t.ignore ? RED : t.away ? AMBER : GREEN); snprintf(s, sizeof s, "%d", t.rssi); put(g, s, 310, y, DIM, MID, lgfx::top_right);
    }
    put(g, "Warns after 10 min and a change of place. Tags", 12, 128, DIM, SMALL); put(g, "get a new address now and then, so I can miss one.", 12, 140, DIM, SMALL); foot(g, "A next   B walk to it   C back");
  } else if (mode == METER) {
    const uint32_t* l = gear->load(); int sc[3], q = air::quietest(watch.nets, watch.count, l, sc); uint32_t mx = 50; for (int c = 1; c <= 13; c++) if (l[c] > mx) mx = l[c];
    head(g, "Channel meter", AMBER); snprintf(s, sizeof s, "quietest: %d", q); put(g, s, 312, 3, GREEN, MID, lgfx::top_right);
    for (int c = 1; c <= 13; c++) {
      int x = 16 + (c - 1) * 23, h = 78 * l[c] / mx, n = 0; for (int i = 0; i < watch.count; i++) n += watch.nets[i].ch == c;
      g.fillRect(x, 48, 16, 78, PANEL); g.fillRect(x, 126 - h, 16, h, c == q ? GREEN : c == 1 || c == 6 || c == 11 ? BLUE : DIM); snprintf(s, 8, "%d", c); put(g, s, x + 8, 130, c == gear->channel() ? AMBER : TEXT, SMALL, lgfx::top_center); if (n) { snprintf(s, 8, "%d", n); put(g, s, x + 8, 36, DIM, SMALL, lgfx::top_center); }
    }
    put(g, "Bars: packets a second. Numbers on top: networks.", W / 2, 144, DIM, SMALL, lgfx::top_center); foot(g, "C back");
  } else if (mode == FIND) {
    head(g, "Walk to it", AMBER); fit(g, seekName, 130, 3, 184, DIM); int v = (level + 95) * 100 / 65; v = v < 0 ? 0 : v > 100 ? 100 : v; uint16_t c = !fresh ? LINE : v > 75 ? RED : v > 45 ? AMBER : BLUE;
    pet(g, 6, 40, 2, v > 75 && fresh ? critter::HAPPY : critter::IDLE); put(g, !fresh ? "Lost it" : v > 85 ? "Right here!" : v > 60 ? "Hot" : v > 35 ? "Warm" : "Cold", 104, 34, fresh ? c : DIM, BIG);
    for (int i = 0; i < 20; i++) g.fillRoundRect(104 + i * 10, 108 - i * 2, 8, 12 + i * 2, 2, i * 5 < v ? c : PANEL);
    snprintf(s, sizeof s, "%d dBm   best %d", level, best); put(g, s, 104, 128, TEXT); put(g, "Turn slowly: your body blocks the signal behind you.", W / 2, 146, DIM, SMALL, lgfx::top_center); foot(g, "C back");
  } else if (mode == DEVICES) {
    const kit::Devices& v = devices.v; head(g, "My devices", GREEN); snprintf(s, sizeof s, "%d", v.count); put(g, s, 312, 3, DIM, MID, lgfx::top_right); int top = row / 5 * 5;
    if (!v.count) { put(g, "None yet. Run a checkup, and I will", W / 2, 60, DIM, MID, lgfx::top_center); put(g, "remember everyone and spot newcomers.", W / 2, 78, DIM, MID, lgfx::top_center); }
    for (int i = 0; i < 5 && top + i < v.count; i++) {
      const kit::Device& d = v.d[top + i]; int y = 28 + i * 20; if (top + i == row) g.fillRoundRect(4, y - 2, 312, 19, 4, PANEL);
      snprintf(s, sizeof s, "%u.%u.%u.%u", (unsigned)(d.ip >> 24), (unsigned)(d.ip >> 16 & 255), (unsigned)(d.ip >> 8 & 255), (unsigned)(d.ip & 255)); put(g, s, 12, y, TEXT); if (*book.name(d.mac)) { named(s, book.name(d.mac)); fit(g, s, 124, y, 126, DIM); } else { mac(s, sizeof s, d.mac); put(g, s, 124, y + 4, DIM, SMALL); }
      put(g, !memcmp(d.mac, v.gateway, 6) ? "router" : kit::Register::random(d.mac) ? "private" : "", 310, y, GREEN, MID, lgfx::top_right);
    }
    if (row < v.count) { char o[64] = ""; int n = 0; for (int i = 0; i < lab::NSERV; i++) if (v.d[row].open >> i & 1 && n < 44) n += snprintf(o + n, sizeof o - n, "%s%s", n ? ", " : "", lab::SERVICES[i].name); snprintf(s, sizeof s, "Open: %s", n ? o : "nothing on my list"); fit(g, s, 12, 134, 300, n ? AMBER : GREEN); }
    foot(g, "A next   B page   C back");
  } else if (mode == LOG) {
    head(g, "Alert log", RED); int n = locker.lines(), top = row / 4 * 4; snprintf(s, sizeof s, "%lu in all", (unsigned long)locker.k.logged); put(g, s, 312, 3, DIM, MID, lgfx::top_right);
    if (!n) put(g, "Nothing has happened. Good.", W / 2, 76, GREEN, MID, lgfx::top_center);
    for (int i = 0; i < 4 && top + i < n; i++) { const kit::Line& l = locker.k.log[top + i]; int y = 27 + i * 32; if (top + i == row) g.fillRoundRect(4, y - 2, 312, 31, 4, PANEL); put(g, air::alertTitle(kit::kind(l)), 12, y - 1, l.kind & kit::DONE ? DIM : TEXT); when(s, sizeof s, l.when); put(g, s, 308, y + 2, DIM, SMALL, lgfx::top_right); put(g, l.text, 12, y + 16, AMBER, SMALL); }
    foot(g, "A next   C back");
  } else {
    head(g, "Passphrase", GREEN); pet(g, 120, 24, 2, critter::HAPPY); g.fillRoundRect(8, 104, 304, 30, 6, PANEL); put(g, pass, W / 2, 109, TEXT, BIG, lgfx::top_center);
    put(g, "72 bits from the chip's hardware noise. Not stored.", W / 2, 142, DIM, SMALL, lgfx::top_center); foot(g, "A another   C back, and forget it");
  }
}

void App::drawFun(LGFX_Sprite& g, uint32_t now) {
  const kit::Kit& k = locker.k; char s[80];
  switch (mode) {
    case MENU: {
      const uint16_t C[4] = {VIOLET, AMBER, GREEN, RED}; head(g, menuTitle(which), C[which]); snprintf(s, sizeof s, "%u bits", k.bits); put(g, s, 312, 3, AMBER, MID, lgfx::top_right); pet(g, 12, 32, 3, now - saidAt < 2500 && saidAt ? critter::REFUSE : critter::IDLE); int n = menuSize(), st = n > 6 ? 18 : 20;
      for (int i = 0; i < n; i++) { int y = 26 + i * st; if (i == row) g.fillRoundRect(150, y - 1, 164, 18, 5, C[which]); put(g, MENUS[which][i].name, 160, y, i == row ? BG : TEXT); if (which == DOJO_M && i == 1 && k.dailyDone) put(g, "done", 306, y, i == row ? BG : GREEN, MID, lgfx::top_right); }
      foot(g, MENUS[which][row % n].note); break;
    }
    case DAILY_END: head(g, "Daily ten", VIOLET); pet(g, 24, 32, 3, dailyRight >= 7 ? critter::HAPPY : critter::IDLE); snprintf(s, sizeof s, "%d of 10", dailyRight); put(g, s, 170, 50, dailyRight >= 7 ? GREEN : AMBER, BIG); snprintf(s, sizeof s, "+%d bits", dailyRight * 2); put(g, s, 170, 82, TEXT); put(g, dailyRight == 10 ? "Flawless." : "New ones tomorrow.", 170, 102, DIM); foot(g, "any button"); break;
    case BITS: {
      head(g, "Bit trainer", VIOLET); snprintf(s, sizeof s, "solved %d", solved); put(g, s, 312, 3, DIM, MID, lgfx::top_right); snprintf(s, sizeof s, want & 1 ? "Make %d" : "Make 0x%02X", want); put(g, s, W / 2, 32, AMBER, BIG, lgfx::top_center);
      for (int i = 0; i < 8; i++) { int x = 18 + i * 36 + (i > 3) * 6; bool on = bits >> (7 - i) & 1; g.fillRoundRect(x, 66, 30, 38, 5, on ? GREEN : PANEL); if (i == cursor && !rightAt) g.drawRoundRect(x - 2, 64, 34, 42, 6, TEXT); put(g, on ? "1" : "0", x + 15, 76, on ? BG : DIM, BIG, lgfx::top_center); snprintf(s, 8, "%d", 128 >> i); put(g, s, x + 15, 110, DIM, SMALL, lgfx::top_center); }
      snprintf(s, sizeof s, rightAt ? "Yes! %d = 0x%02X" : wrong ? "No, that is %d = 0x%02X" : "now %d = 0x%02X", bits, bits); put(g, s, W / 2, 130, rightAt ? GREEN : TEXT, MID, lgfx::top_center); foot(g, !bits || wrong ? "A move   B flip   C leave" : "A move   B flip   C check"); break;
    }
    case WALL: {
      const dojo::Packet& p = dojo::PACKETS[pkt]; head(g, "Firewall", RED); snprintf(s, sizeof s, "score %d", score); put(g, s, 312, 3, TEXT, MID, lgfx::top_right); for (int i = 0; i < 3; i++) g.fillRoundRect(150 + i * 16, 6, 12, 10, 3, i < lives ? RED : LINE);
      for (int y = 0; y < 5; y++) for (int x = 0; x < 2; x++) g.fillRect(262 + x * 15 - (y & 1) * 6, 32 + y * 15, 13, 13, verdict < 0 ? RED : LINE);
      float f = verdict ? 1 : (now - pktAt) / (float)patience(); if (f > 1) f = 1; int x = verdict > 0 && p.ok ? 262 + (now - pktAt) / 6 : 6 + (int)(80 * f);
      if (!(verdict > 0 && !p.ok)) { g.fillRoundRect(x, 34, 168, 62, 8, verdict < 0 ? RED : PANEL); g.drawRoundRect(x, 34, 168, 62, 8, verdict ? TEXT : AMBER); fit(g, p.from, x + 10, 42, 150, verdict < 0 ? BG : DIM); fit(g, p.what, x + 10, 66, 150, verdict < 0 ? BG : TEXT); } else put(g, "blocked", 170, 58, GREEN, BIG, lgfx::top_center);
      g.fillRect(8, 108, 304, 4, PANEL); if (!verdict) g.fillRect(8, 108, (int)(304 * (1 - f)), 4, f > 0.7f ? RED : GREEN);
      if (verdict < 0) { put(g, p.ok ? "That one was fine." : "That one was trouble.", W / 2, 118, RED, MID, lgfx::top_center); fit(g, lesson, 14, 136, 300, TEXT); }
      else { g.fillRoundRect(20, 120, 130, 26, 6, RED); put(g, "A  block", 85, 125, BG, MID, lgfx::top_center); g.fillRoundRect(170, 120, 130, 26, 6, GREEN); put(g, "B  let it in", 235, 125, BG, MID, lgfx::top_center); }
      foot(g, "C stop"); break;
    }
    case LOGS: {
      head(g, "Log hunt", AMBER); snprintf(s, sizeof s, "score %d", score); put(g, s, 312, 3, TEXT, MID, lgfx::top_right); for (int i = 0; i < 3; i++) g.fillRoundRect(150 + i * 16, 6, 12, 10, 3, i < lives ? RED : LINE);
      for (int i = 0; i < hunt::LINES; i++) { int y = 28 + i * 23; bool on = i == row, bad = verdict && i == page.bad; g.fillRoundRect(4, y, 312, 21, 5, bad ? (verdict > 0 ? GREEN : RED) : on ? LINE : PANEL); if (on && !bad) g.drawRoundRect(4, y, 312, 21, 5, AMBER); fit(g, page.line[i], 10, y + 3, 300, bad ? BG : verdict ? DIM : TEXT); }
      if (verdict < 0) fit(g, page.why, 8, 126, 304, AMBER); else if (verdict > 0) put(g, "Found it!", W / 2, 126, GREEN, MID, lgfx::top_center);
      else { float f = 1 - (now - pktAt) / (float)hunt::patience(score); if (f < 0) f = 0; g.fillRect(8, 124, 304, 4, PANEL); g.fillRect(8, 124, (int)(304 * f), 4, f < 0.3f ? RED : GREEN); put(g, "Which line is trouble?", W / 2, 134, DIM, MID, lgfx::top_center); }
      foot(g, verdict < 0 ? "any button: go on" : "A down   B that one   C stop"); break;
    }
    case LOCK: {
      const hunt::Lock& l = lock; head(g, "Crack the lock", VIOLET); if (l.over()) snprintf(s, sizeof s, "+%d bits", wage); else snprintf(s, sizeof s, "%d tries left", hunt::TRIES - l.tries); put(g, s, 312, 3, AMBER, MID, lgfx::top_right);
      for (int t = 0; t < hunt::TRIES; t++) {
        int y = 27 + t * 14; if (t >= l.tries) { for (int i = 0; i < hunt::PINS; i++) g.fillRect(204 + i * 16, y + 7, 4, 2, LINE); continue; }
        for (int i = 0; i < hunt::PINS; i++) { snprintf(s, 4, "%d", l.tried[t][i]); put(g, s, 202 + i * 16, y - 1, TEXT); }
        for (int i = 0; i < hunt::PINS; i++) { int x = 276 + i * 11; if (i < l.placed[t]) g.fillCircle(x, y + 7, 4, GREEN); else if (i < l.placed[t] + l.loose[t]) g.drawCircle(x, y + 7, 4, AMBER); else g.fillRect(x - 1, y + 6, 3, 3, LINE); }
      }
      for (int i = 0; i < hunt::PINS; i++) { int x = 8 + i * 45; bool on = i == l.at && !l.over(); uint16_t c = l.over() ? l.open ? GREEN : RED : on ? AMBER : PANEL; g.fillRoundRect(x, 34, 40, 50, 7, c); g.setTextSize(2); snprintf(s, 4, "%d", l.over() ? l.pin[i] : l.now[i]); put(g, s, x + 20, 59, c == PANEL ? TEXT : BG, MID, lgfx::middle_center); g.setTextSize(1); }
      if (l.over()) { put(g, l.open ? "It is open!" : "It stays shut.", 98, 94, l.open ? GREEN : RED, MID, lgfx::top_center); fit(g, lesson, 8, 132, 304, TEXT); foot(g, "any button"); break; }
      g.fillCircle(14, 100, 4, GREEN); put(g, "right digit and place", 24, 92, DIM); g.drawCircle(14, 116, 4, AMBER); put(g, "right digit, wrong place", 24, 108, DIM);
      if (core.p.lockBest) { snprintf(s, sizeof s, "best: %d tries", core.p.lockBest); put(g, s, W / 2, 132, DIM, MID, lgfx::top_center); }
      foot(g, l.at == hunt::PINS - 1 ? "A turn   B try it   C back" : l.at ? "A turn   B next digit   C back" : "A turn   B next digit   C leave"); break;
    }
    case WALL_END: head(g, hunting ? "Log hunt" : "Firewall", hunting ? AMBER : RED); pet(g, 24, 32, 3, score >= 10 ? critter::HAPPY : critter::IDLE); snprintf(s, sizeof s, "Score %d", score); put(g, s, 170, 44, TEXT, BIG); { int best = hunting ? core.p.logBest : k.wallBest; snprintf(s, sizeof s, "best %d", best); put(g, s, 170, 74, score && score == best ? GREEN : DIM); } snprintf(s, sizeof s, "+%d bits", wage); put(g, s, 170, 94, AMBER); foot(g, "any button"); break;
    case QUESTS:
      head(g, "Quests today", GREEN); snprintf(s, sizeof s, "%u day%s in a row", k.streak, k.streak == 1 ? "" : "s"); put(g, s, 312, 3, DIM, MID, lgfx::top_right);
      for (int i = 0; i < 3; i++) { const kit::QuestInfo& q = kit::QUEST[k.quest[i]]; int y = 32 + i * 36; put(g, q.text, 14, y, k.paid[i] ? GREEN : TEXT); snprintf(s, sizeof s, k.paid[i] ? "done" : "+%d bits", q.pay); put(g, s, 306, y, k.paid[i] ? GREEN : AMBER, MID, lgfx::top_right); bar(g, 14, y + 19, 292, 100 * k.got[i] / q.goal, GREEN); }
      put(g, k.questsDone ? "All done. +15 bits bonus" : "All three: +15 bits", W / 2, 140, DIM, MID, lgfx::top_center); foot(g, "any button: back"); break;
    case BADGES:
      snprintf(s, sizeof s, "Badges %d of %d", kit::Locker::count(k.badges), kit::BADGES); head(g, s, AMBER);
      for (int i = 0; i < 6; i++) { int b = row * 6 + i, x = 10 + i % 2 * 154, y = 30 + i / 2 * 42; if (b >= kit::BADGES) break; bool got = k.badges >> b & 1; g.fillRoundRect(x, y, 146, 36, 6, PANEL); g.fillCircle(x + 18, y + 18, 11, got ? AMBER : LINE); if (got) { g.fillTriangle(x + 18, y + 10, x + 12, y + 24, x + 24, y + 24, BG); } fit(g, got ? kit::BADGE[b] : "not yet", x + 36, y + 10, 106, got ? TEXT : DIM); }
      foot(g, "A next   C back"); break;
    case LOCKER: case THEMES: {
      bool hats = mode == LOCKER; int n = hats ? (int)critter::HAT_COUNT : kit::THEMES; if (!hats) { theme(row); g.fillScreen(BG); } head(g, hats ? "Hats" : "Themes", VIOLET); snprintf(s, sizeof s, "%u bits", k.bits); put(g, s, 312, 3, AMBER, MID, lgfx::top_right);
      critter::Look l = look(); if (hats) l.hat = row; petAs(g, 16, 30, 3, critter::HAPPY, l); int top = row < 5 ? 0 : row - 4;
      for (int i = 0; i < 6 && top + i < n; i++) { int j = top + i, y = 28 + i * 20; const kit::Ware& w = hats ? kit::HATS[j] : kit::THEME[j]; bool own = (hats ? k.hats : k.themes) >> j & 1, on = j == (hats ? k.hat : k.theme); if (j == row) g.fillRoundRect(152, y - 1, 162, 18, 5, LINE); put(g, w.name, 160, y, TEXT); if (own) strcpy(s, on ? "on" : "yours"); else snprintf(s, 16, "%u", w.price); put(g, s, 308, y, own ? GREEN : k.bits >= w.price ? AMBER : DIM, MID, lgfx::top_right); }
      foot(g, "A next   B wear or buy   C back"); break;
    }
    case FORK:
      head(g, "Fork", VIOLET); pet(g, 10, 34, 2, critter::HAPPY);
      if (const packet::Pet& p = core.p; core.canFork() && p.hasMate) {
        pair(g, 100, 28); snprintf(s, sizeof s, "%s and %s", critter::name(p.form), critter::name(p.mateForm)); fit(g, s, 100, 72, 214, TEXT); put(g, "The parcel takes after both, and", 100, 89, DIM); put(g, core.master() ? "you keep everything. +200 bits" : "you keep everything you own.", 100, 104, DIM); put(g, "Hold B to open it", W / 2, 130, GREEN, MID, lgfx::top_center);
      } else if (core.master()) { put(g, "Start a new parcel.", 100, 36, TEXT); put(g, "You keep bits, hats, badges, log", 100, 56, DIM); put(g, "and devices. +200 bits, and a", 100, 72, DIM); put(g, "mark on your home screen.", 100, 88, DIM); put(g, "Hold B to fork", W / 2, 126, GREEN, MID, lgfx::top_center); }
      else { put(g, "For masters, or after a merge:", 100, 40, TEXT); put(g, "a new life, and you keep it all.", 100, 58, TEXT); snprintf(s, sizeof s, "You have %lu of %d XP.", (unsigned long)core.total(), packet::XP_MASTER); put(g, s, 100, 86, AMBER); }
      foot(g, "C back"); break;
    case CODE:
      head(g, "Egg code", RED); pet(g, 6, 34, 2, critter::IDLE);
      if (core.grown()) { char o[8]; code(o); g.fillRoundRect(100, 32, 206, 42, 8, PANEL); g.setTextSize(2); put(g, o, 203, 53, AMBER, MID, lgfx::middle_center); g.setTextSize(1); put(g, "A friend who types this gets", 100, 82, DIM); put(g, "an egg or parcel with me.", 100, 98, DIM); put(g, core.p.hasMate ? "Your own parcel is waiting: Me > Fork" : "Have a friend's code? Press B.", W / 2, 130, core.p.hasMate ? DIM : GREEN, MID, lgfx::top_center); }
      else { put(g, "I get a code as an adult,", 100, 48, TEXT); put(g, "at 400 XP and well fed.", 100, 66, TEXT); }
      foot(g, core.canPair() ? "B type a code   C back" : "C back"); break;
    case TYPING: {
      head(g, "A friend's code", RED); for (int i = 0; i < egg::LETTERS; i++) { int x = 226 + i % 3 * 30, y = 34 + i / 3 * 36; g.fillRoundRect(x, y, 26, 32, 5, PANEL); if (i == typing.n) g.drawRoundRect(x, y, 26, 32, 5, AMBER); if (i < typing.n) { char t[2] = {typing.s[i], 0}; put(g, t, x + 13, y + 17, AMBER, BIG, lgfx::middle_center); } }
      for (int r = 0; r < egg::ROWS; r++) { bool on = typing.n < egg::LETTERS && r == typing.row; if (on) g.fillRoundRect(6, 28 + r * 26, 210, 25, 5, typing.inRow ? PANEL : AMBER); for (int i = 0; i < egg::COLS; i++) { char t[2] = {egg::ABC[r * egg::COLS + i], 0}; int x = 20 + i * 26; bool me = on && typing.inRow && i == typing.col; if (me) g.fillRoundRect(x - 12, 28 + r * 26, 24, 25, 5, AMBER); put(g, t, x, 41 + r * 26, me || (on && !typing.inRow) ? BG : TEXT, BIG, lgfx::middle_center); } }
      put(g, typed, W / 2, 137, RED, MID, lgfx::top_center); foot(g, typing.n == egg::LETTERS ? "C delete" : typing.inRow ? "A next letter   B take it   C rows" : typing.n ? "A next row   B open it   C delete" : "A next row   B open it   C back"); break;
    }
    case NEWS: head(g, "New badge!", AMBER); pet(g, 24, 32, 3, critter::HAPPY); fit(g, kit::BADGE[newsBadge % kit::BADGES], 160, 60, 150, TEXT); put(g, "+5 bits", 160, 84, AMBER); break;
    default: break;
  }
}
