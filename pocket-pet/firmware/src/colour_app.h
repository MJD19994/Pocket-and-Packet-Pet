// ============================================================================
//  colour_app.h - every screen of the colour Pocket Pet, 320 x 170.
//  Rules, menus and games all come from app.h, shared with Pocket Pet Lite.
//  Nothing in here may change how the pet lives: it only draws.
// ============================================================================
#pragma once
#include "app.h"
#include "colour_art.h"

class ColourApp : public App {
 public:
  // The screen has gone off: stop waiting for someone who has walked away, so alarms are not held up by a half-played game.
  void leftAlone() {
    if (mode == SET_CLOCK || mode == SET_DATE || mode == LEFT_HOME || mode == RINGING || mode == MAIN) return;
    wantVisit = false; dirty = true; go(MAIN);
  }

  // tick goes up twice a second and drives the pet's two-step dance. Clouds, waves and snow move with the clock in ms.
  void draw(Paint& c, uint32_t tick) {
    const pet::Pet& p = core.p; world::World& w = home.w; char s[48];
    roll(); if (showing()) { drawMoment(c); return; }
    switch (mode) {
      case SET_CLOCK:
        back(c); c.centre(12, "What time is it?", CREAM); snprintf(s, 16, "%02d:%02d", p.clock / 60, p.clock % 60); c.card(62, 42, 196, 74, 14, PANEL); c.centre(56, s, SUN, 6);
        foot(c, "hour", "minute", "done"); break;
      case SET_DATE: {
        back(c); c.centre(12, "What day is it?", CREAM); static const int X[3] = {28, 142, 226}, WI[3] = {106, 76, 66};
        for (int i = 0; i < 3; i++) { if (i == 0) snprintf(s, 16, "%d", w.year); if (i == 1) strcpy(s, month(w.month)); if (i == 2) snprintf(s, 16, "%d", w.day); c.card(X[i], 50, WI[i], 54, 12, i == item ? SUN : PANEL); c.centre(62, s, i == item ? DARK : CREAM, 4, X[i] + WI[i] / 2 + 1); }
        foot(c, "next", "+ 1", "done"); break;
      }
      case MAIN: drawMain(c, tick); break;
      case PLACES: {
        static const uint8_t ART[PLACE_COUNT] = {0, 1, 2, 3, 4, 5, 11, 6, 7, 8, 9, 10}; title(c, "Places", 0x4FA3E8);
        for (int i = 0; i < PLACE_COUNT; i++) line(c, i, PLACE_COUNT, PLACE[i].name, "", 214);
        side(c); placeArt(c, 238, 58, ART[item % PLACE_COUNT], tick); foot(c, "next", "go", "back"); break;
      }
      case FEED: {
        title(c, "Feed", 0xF2505A); int n = pantryRows(); line(c, 0, n, "Meal", "free", 214); line(c, 1, n, "Sweet", "free", 214);
        for (int i = 2; i < n; i++) { snprintf(s, 8, "x%d", w.pantry[rows[i - 2]]); line(c, i, n, world::FOODS[rows[i - 2]].name, s, 214); }
        side(c); food(c, 238, 52, item == 0 ? colour::MEAL : item == 1 ? colour::SWEET : rows[(item - 2) & 31], 6);
        if (item >= 2 && w.knowsFavourite && rows[item - 2] == p.favourite) art(c, 262, 124, colour::HEART, 7, 3);
        foot(c, "next", "ok", "back"); break;
      }
      case LIGHTS:
        title(c, "Lights", 0xE0A62A); line(c, 0, 2, "On", "", 214); line(c, 1, 2, "Off", "", 214); side(c);
        if (item == 0) { c.disc(275, 84, 38, SUN, 8); c.disc(275, 84, 28, SUN, 10); } art(c, 243, 58, colour::TODO[1], 14, 4, item ? 20 : 0); foot(c, "next", "ok", "back"); break;
      case GAMES:
        title(c, "Play", 0x9A6AF0); for (int i = 0; i < world::GAME_COUNT; i++) { int top = item < 3 ? 0 : item - 2; if (top > world::GAME_COUNT - 6) top = world::GAME_COUNT - 6; line(c, i, world::GAME_COUNT, solo::CARD[i].name, "", 214); if (i >= top && i < top + 6) starRow(c, 190, 34 + (i - top) * 20, home.stars(i), 1, i == item); }
        side(c); gameArt(c, 271, 86, item % world::GAME_COUNT, tick); foot(c, "next", "ok", "back"); break;
      case GUESS: drawGuess(c, tick); break;
      case HOP: drawHop(c); break;
      case CATCH: drawCatch(c); break;
      case ECHO: drawEcho(c); break;
      case STOP: drawStop(c, tick); break;
      case HILO: drawHilo(c, tick); break;
      case READY: drawReady(c, tick); break;
      case FISHING: drawFishing(c, tick); break;
      case PANCAKES: drawPancakes(c, tick); break;
      case PAIRS: drawPairs(c, tick); break;
      case FISH_BOOK: {
        bool got = w.fish >> item & 1; snprintf(s, 32, "Fish book %d/%d", home.count(w.fish), solo::FISH); title(c, s, 0x2F8FD0); water(c, 8, 30, 140, 114, tick); fish(c, 14 + (int)(3 * sinf(now_ * 0.002f)), 46, item, 8, got);
        c.centre(46, got ? solo::FISH_NAME[item] : "? ? ?", SUN, 2, 232); const char* h = solo::FISH_HINT[item]; const char* cut = strlen(h) > 13 ? strchr(h, ' ') : nullptr; while (cut && strchr(cut + 1, ' ') && strchr(cut + 1, ' ') - h <= 13) cut = strchr(cut + 1, ' ');
        if (cut) { snprintf(s, cut - h + 1, "%s", h); c.centre(84, s, CREAM, 2, 232); c.centre(102, cut + 1, CREAM, 2, 232); } else c.centre(92, h, CREAM, 2, 232); foot(c, "next", nullptr, "back"); break;
      }
      case STATS: drawStats(c, tick); break;
      case GARDEN: drawGarden(c); break;
      case SHOP: {
        title(c, "Shop", 0x2FA8A0); purse(c, 312, 6, CREAM); int n = shopRows();
        for (int i = 0; i < n; i++) { int r = rows[i], price = r < 20 ? world::FOODS[r].price : r < 40 ? home.seedPrice(r - 20) : r < 60 ? world::HATS[r - 40].price : world::ROOM[r - 60].price; char pr[8];
          if (r >= 20 && r < 40) snprintf(s, 24, "%s seed", world::FOODS[world::CROPS[r - 20]].name); else if (r >= 60) snprintf(s, 24, "%s room", world::ROOM[r - 60].name); else strcpy(s, r < 20 ? world::FOODS[r].name : world::HATS[r - 40].name);
          snprintf(pr, 8, "%d", price); line(c, i, n, s, pr, 226, price > w.coins); }
        side(c, 236); int r = rows[item % n];
        if (r < 20) food(c, 242, 52, r, 6); else if (r < 40) { food(c, 254, 44, world::CROPS[r - 20], 4); seedBag(c, 278, 112); } else if (r < 60) { critter::Look k = home.look(); k.hat = r - 40; wearer(c, 238, 48, tick, k, 2); } else swatch(c, 240, 56, 76, 62, r - 60);
        foot(c, "next", "buy", "back"); break;
      }
      case WARDROBE: {
        int n = owned(w.hats, critter::HAT_COUNT); critter::Look k = home.look(); k.hat = rows[item % n]; bool can = p.stage >= pet::S_CHILD; title(c, "Wardrobe", 0xE96A92);
        c.card(8, 30, 134, 114, 14, PANEL); wearer(c, 15, 26, tick, k, 3); c.centre(56, world::HATS[k.hat].name, SUN, 2, 232); c.centre(86, !can ? "Too small" : k.hat == w.hat ? "Wearing it" : "", CREAM, 2, 232); if (!can) c.centre(104, "for hats yet", CREAM, 2, 232);
        foot(c, "next", "wear", "back"); break;
      }
      case DECOR: { int n = owned(w.rooms, world::ROOMS), r = rows[item % n]; room(c, r, tick); floorPet(c, 100, critter::IDLE, tick); pill(c, 6, "Rooms", CREAM); c.rect(0, 146, 320, 24, DARK, 22); snprintf(s, 40, "%s%s", world::ROOM[r].name, r == w.room ? " (now)" : ""); chip(c, 8, 150, 'A'); chip(c, 28, 150, 'B'); c.centre(151, s, CREAM); chip(c, 296, 150, 'C'); break; }
      case ALBUM: {
        int f = critter::adult(item); bool seen = w.seen >> item & 1; snprintf(s, 32, "Album %d/%d", home.count(w.seen), critter::ADULTS); title(c, s, 0xA0683C);
        static const char* const HOW[critter::ADULTS][2] = {{"Kind and", "prompt care"}, {"Everyday", "care"}, {"Fed up on", "treats"}, {"Left waiting", "a lot"}, {"Loves long", "walks"}, {"Loves the", "garden"}, {"Loves its", "friends"}, {"Plays in the", "evening"}, {"Fernling", "and Sootle"}, {"Pipwing and", "Mossback"}, {"Kittle", "and Lopper"}, {"Tusker", "and Grumble"}};
        frameFor(c, f, seen); critter::Look k; if (seen) colour::creature(c, 17, 27, f, critter::IDLE, tick & 1, k, 3); else { const colour::Suit& u = colour::suit(f, critter::IDLE, 0, k); c.enlarge(17, 27, 40, 40, 3, [&](int i, int j) -> int { return u.p[j][i] != 0; }, [](int) { return rgb(0x1B1433); }); c.centre(76, "?", DIM, 4, 78); }
        c.centre(46, seen ? critter::name(f) : "Not met yet", SUN, 2, 230); c.centre(80, HOW[item][0], CREAM, 2, 230); c.centre(98, HOW[item][1], CREAM, 2, 230); foot(c, "next", nullptr, "back"); break;
      }
      case BADGE_LIST:
        snprintf(s, 32, "Badges %d/%d", home.count(w.badges), world::BADGES); title(c, s, 0xD96A1E);
        for (int i = 0; i < 5; i++) { int b = item * 5 + i; if (b >= world::BADGES) break; bool got = w.badges >> b & 1; int y = 29 + i * 23; c.card(8, y, 304, 21, 7, got ? PANEL : NIGHT); art(c, 14, y + 1, colour::STAR, 9, 2, got ? 0 : 24); c.text(42, y + 4, got ? world::BADGE[b] : "not yet", got ? CREAM : DIM); }
        foot(c, "next", nullptr, "back"); break;
      case TODAY:
        title(c, "Today", 0x4FA3E8); snprintf(s, 24, "streak %d", w.streak); c.right(312, 6, s, CREAM);
        for (int i = 0; i < 3; i++) { const world::TaskInfo& t = world::TASK[w.task[i]]; int y = 29 + i * 33; c.card(6, y, 308, 31, 8, PANEL); c.text(12, y + 3, t.text, CREAM, 2); bar(c, 12, y + 20, 296, 7, w.got[i], t.goal, w.paid[i] ? 0x6CCB5F : 0xFFD84A); }
        c.centre(130, w.dayDone ? "All done! +15 bonus" : "All three: +15 bonus", w.dayDone ? GREEN : DIM); foot(c, nullptr, nullptr, "back"); break;
      case FOCUS:
        title(c, "Focus", 0x2FA8A0); c.card(8, 30, 134, 114, 14, PANEL); pet(c, 15, 28, home.focusLeft ? critter::SLEEP : critter::IDLE, tick, 3);
        if (home.focusLeft) { snprintf(s, 16, "%d", home.focusLeft); c.centre(44, s, SUN, 6, 232); c.centre(96, "minutes", CREAM, 2, 232); c.centre(122, "Quiet as a mouse", DIM, 1, 232); }
        else { c.centre(40, "25 minutes", SUN, 2, 232); c.centre(60, "of work", SUN, 2, 232); c.centre(92, "It sits with", CREAM, 2, 232); c.centre(110, "you and pays", CREAM, 2, 232); c.centre(128, "8 coins", CREAM, 2, 232); }
        foot(c, nullptr, home.focusLeft ? "stop" : "start", "back"); break;
      case ALARM:
        title(c, "Alarm", 0xE0A62A); c.card(16, 40, 196, 70, 14, PANEL); snprintf(s, 16, "%02d:%02d", w.alarmAt / 60, w.alarmAt % 60); c.centre(54, s, w.alarmOn ? SUN : DIM, 6, 115); art(c, 234, 40, colour::BELL, 9, 6, w.alarmOn ? 0 : 22); c.centre(106, w.alarmOn ? "ON" : "off", w.alarmOn ? GREEN : DIM, 2, 262);
        foot(c, "hour", "+ 5 min", item ? "back" : "on/off"); break;
      case FAMILY: drawFamily(c); break;
      case SETTINGS: {
        int n = hasNet ? 7 : 5; title(c, "Settings", 0x7F879C); const char* v[7] = {"Set clock", "Set date", "Pace", "Sound", "Babysitter", "WiFi time", "Update"}; const char* r[7] = {"", "", p.relaxed ? "relaxed" : "classic", p.sound ? "on" : "off", p.paused ? "ON" : "off", netSaved ? "on" : "off", up.ready() ? "ready" : ""};
        for (int i = 0; i < n; i++) line(c, i, n, v[i], r[i], n > 6 ? 298 : 304);
        c.right(312, 6, item == 2 ? p.relaxed ? "answer in 1 hour" : "answer in 20 min" : item == 4 ? "for a holiday" : item == 5 ? "optional" : PET_VERSION, CREAM); foot(c, "next", "ok", "back"); break;
      }
      case SCENE: drawScene(c, tick); break;
      case VISIT_MENU: { static const char* const H[3][2] = {{"Hold two pets", "close together"}, {"Two grown-ups,", "close together"}, {"From a friend", "far away"}}; title(c, "Visit", 0xE96A92); line(c, 0, 3, "Say hello", "", 180); line(c, 1, 3, "Egg for two", "", 180); line(c, 2, 3, "Egg code", "", 180); for (int i = 0; i < 2; i++) c.centre(104 + i * 18, H[item % 3][i], DIM, 2, 96); } pet(c, 194, 24, critter::IDLE, tick, 3); foot(c, "next", "ok", "back"); break;
      case VISIT:
        back(c, 0x5A3A7E, 0x2A1C4C); for (int i = 0; i < 3; i++) { int a = (now_ / 12 + i * 40) % 120; ring(c, 160, 84, 50 + a, mix(rgb(0xFF9EB8), rgb(0x3E2A62), a * 32 / 120)); }
        pet(c, 100, 24, critter::IDLE, tick, 3); pill(c, 4, oldNear() ? "That pet needs an update" : courting ? "Courting..." : "Looking for a friend", oldNear() ? SUN : CREAM); c.centre(151, courting ? "Pick this on both pets" : "Press Visit on both pets", CREAM); break;
      case MET: drawMet(c, tick); break;
      case NEWS: {
        back(c, 0x5A3A9E, 0x2A1C5C); for (int i = 0; i < 12; i++) { float a = i * 0.5236f + now_ * 0.0004f; for (int r = 40; r < 200; r += 3) c.rect((int)(160 + r * cosf(a)), (int)(78 + r * sinf(a)), 4, 4, rgb(0xFFD84A), 6); }
        c.centre(8, "New badge!", CREAM, 3); int pop = now_ - t0 < 300 ? 4 : 8; art(c, 160 - 9 * pop / 2, 78 - 9 * pop / 2, colour::STAR, 9, pop); c.centre(124, world::BADGE[newsBadge % world::BADGES], SUN); c.centre(148, "+5 coins", CREAM); break;
      }
      case RINGING: { room(c, w.room, tick); int hop = (now_ / 200 & 1) * 6; floorPet(c, 100, critter::HAPPY, now_ / 200, hop); snprintf(s, 16, "%02d:%02d", p.clock / 60, p.clock % 60); c.card(4, 4, 92, 32, 10, DARK, 24); c.text(7, 9, s, SUN, 3); art(c, 262, 20 + hop, colour::BELL, 9, 5); pill(c, 150, "Any button to stop", CREAM); break; }
      case NET: drawNet(c); break;
      case UPDATE: drawUpdate(c, tick); break;
      case WAVE_OFF: back(c, 0xFF9E7A, 0xFFE0A0); hills(c, 118, 0x6CA86A, 0x4C8C5C); nest(c, 44, 112, tick); pet(c, 200, 22, critter::HAPPY, tick, 3); c.card(8, 8, 196, 92, 12, DARK, 26); c.text(18, 14, "Wave it off?", SUN); c.text(18, 36, "It leaves now,", CREAM); c.text(18, 54, "its egg hatches", CREAM); c.text(18, 76, "No way back", rgb(0xFFB0A0)); c.rect(0, 146, 320, 24, DARK, 26); foot(c, nullptr, "goodbye", "stay"); break;
      case CODE:
        title(c, "Egg code", 0xE96A92); if (hasCode()) { code(s); c.card(12, 32, 176, 42, 12, SUN); c.centre(39, s, DARK, 4, 101); c.text(12, 82, "A friend types", CREAM); c.text(12, 100, "this for an egg", CREAM); snprintf(s, 40, "with %s", critter::name(p.form)); c.text(12, 118, s, CREAM); } else { c.text(12, 48, "It gets a code", CREAM); c.text(12, 68, "once it is", CREAM); c.text(12, 88, "grown up.", CREAM); }
        pet(c, 194, 24, critter::IDLE, tick, 3); foot(c, nullptr, hasCode() ? "type a friend's" : nullptr, "back"); break;
      case TYPING:
        title(c, "Friend's code", 0xE96A92); for (int i = 0; i < egg::LETTERS; i++) { int x = 238 + i % 3 * 26, y = 40 + i / 3 * 34; c.card(x, y, 22, 28, 6, i == typing.n ? SUN : PANEL, i == typing.n ? 12 : 32); if (i < typing.n) { char t[2] = {typing.s[i], 0}; c.centre(y + 4, t, SUN, 3, x + 12); } }
        nest(c, 256, 108, tick);
        for (int r = 0; r < egg::ROWS; r++) { bool on = typing.n < egg::LETTERS && r == typing.row; if (on) c.card(6, 31 + r * 29, 222, 27, 9, typing.inRow ? PANEL : SUN); for (int i = 0; i < egg::COLS; i++) { char t[2] = {egg::ABC[r * egg::COLS + i], 0}; int x = 22 + i * 27; bool me = on && typing.inRow && i == typing.col; if (me) c.card(x - 13, 31 + r * 29, 26, 27, 9, SUN); c.centre(34 + r * 29, t, me || (on && !typing.inRow) ? DARK : CREAM, 3, x + 1); } }
        foot(c, typing.inRow ? "letter" : "row", typing.n == egg::LETTERS ? "try again" : "pick", typing.inRow ? "rows" : typing.n ? "delete" : "back"); break;
      case LEFT_HOME: {
        bool good = p.gone == pet::EXPLORER; c.fade(0, 0, 320, 170, rgb(0xFF9E7A), rgb(0xFFE0A0)); c.disc(270, 118, 26, rgb(0xFFF4C0)); hills(c, 118, 0x6CA86A, 0x4C8C5C); c.card(12, 8, 214, 124, 10, rgb(0xFFF8E6)); c.frame(18, 14, 202, 112, rgb(0xE8C890));
        static const char* const A[5] = {"Off to see", "the world!", "Thank you", "for all of it.", ""}, *const B[5] = {"I have gone to", "find someone", "with more time.", "No hard", "feelings."};
        for (int i = 0; i < 5; i++) c.text(26, 20 + i * 17, good ? A[i] : B[i], rgb(0x5A3E50)); snprintf(s, 40, "%s, %d days", critter::name(p.form), core.days()); c.text(26, 108, s, rgb(0xC0506A), strlen(s) > 15 ? 1 : 2);
        critter::Look k = home.look(); colour::creature(c, 236, 66, p.form, good ? critter::HAPPY : critter::SAD, tick, k, 2); c.rect(0, 146, 320, 24, DARK, 24); chip(c, 34, 150, 'B'); c.text(56, 151, p.hasMate ? "Their egg is hatching" : "Look after its egg", CREAM); break;
      }
    }
    if (noteUntil && (int32_t)(noteUntil - now_) > 0) { int n = Paint::width(noteText); c.card(160 - n / 2 - 14, 68, n + 28, 34, 10, CREAM); c.card(160 - n / 2 - 12, 70, n + 24, 30, 9, DARK); c.centre(78, noteText, SUN); }
    if (lowBattery && (tick & 1)) { c.card(140, 2, 40, 20, 5, DARK, 28); c.frame(146, 6, 26, 12, CREAM); c.rect(172, 9, 3, 6, CREAM); c.rect(148, 8, 6, 8, rgb(0xF2505A)); }
  }

 private:
  static constexpr Rgb CREAM = rgb(0xFFF4DC), SUN = rgb(0xFFD84A), DARK = rgb(0x241838), PANEL = rgb(0x4A3872), NIGHT = rgb(0x2C2148), DIM = rgb(0xB4A4D8), GREEN = rgb(0x7ADE72);

  // ---- pieces shared by the screens ----
  static const char* month(int m) { static const char* const M[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"}; return M[(m + 11) % 12]; }
  void back(Paint& c, uint32_t top = 0x3C2D62, uint32_t low = 0x241A42) { c.fade(0, 0, 320, 170, rgb(top), rgb(low)); }
  void title(Paint& c, const char* s, uint32_t hue) { back(c); c.rect(0, 0, 320, 25, rgb(hue)); c.rect(0, 25, 320, 2, DARK, 14); c.text(9, 7, s, DARK); c.text(8, 6, s, 0xFFFF); }
  static uint32_t buttonHue(char l) { return l == 'A' ? 0xFFD84A : l == 'B' ? 0x6CCB5F : 0xFF7A7A; }     // the colours of the printed buttons
  void chip(Paint& c, int x, int y, char l) { char t[2] = {l, 0}; c.card(x, y, 17, 17, 5, rgb(buttonHue(l))); c.text(x + 4, y + 2, t, DARK); }
  void foot(Paint& c, const char* a, const char* b, const char* d) {
    const char* t[3] = {a, b, d}; int n = 0, total = 0; for (const char* s : t) if (s) { n++; total += 21 + Paint::width(s); }
    int gap = n > 1 ? (300 - total) / (n - 1) : 0, x = n > 1 ? 10 : 160 - total / 2; if (gap > 40) { gap = 40; x = 160 - (total + gap * (n - 1)) / 2; }
    for (int i = 0; i < 3; i++) if (t[i]) { chip(c, x, 150, 'A' + i); c.text(x + 21, 152, t[i], CREAM); x += 21 + Paint::width(t[i]) + gap; }
  }
  void pill(Paint& c, int y, const char* s, Rgb ink, int cx = 160) { int n = Paint::width(s); c.card(cx - n / 2 - 9, y, n + 18, 19, 9, DARK, 24); c.centre(y + 3, s, ink, 2, cx); }
  // One line of a scrolling list, six on screen.
  void line(Paint& c, int i, int n, const char* s, const char* r, int w, bool faint = false) {
    int top = item < 3 || n <= 6 ? 0 : item - 2; if (n > 6 && top > n - 6) top = n - 6;
    if (i < top || i >= top + 6) return;
    int y = 29 + (i - top) * 20; bool on = i == item; if (on) c.card(5, y, w - 5, 19, 7, SUN);
    Rgb ink = on ? DARK : faint ? DIM : CREAM; c.text(12, y + 3, s, ink); c.right(w - 7, y + 3, r, on ? DARK : DIM);
    if (n > 6) { c.rect(w + 2, 31, 3, 114, NIGHT); c.rect(w + 2, 31 + 96 * top / (n - 6), 3, 18, SUN); }
  }
  void side(Paint& c, int x = 226) { c.card(x, 34, 316 - x, 108, 12, PANEL); }
  void art(Paint& c, int x, int y, const char* const* rows, int h, int k, int dark = 0) { c.art(x, y, rows, h, k, [dark](int v) { Rgb q = colour::letter(v); return dark ? mix(q, rgb(0x2C2148), dark) : q; }); }
  // bites: 0 whole, 1 and 2 partly eaten
  void food(Paint& c, int x, int y, int f, int k, int bites = 0) {
    const char* const* r = colour::FOOD[f >= 0 && f < colour::FOODS ? f : 0];
    c.enlarge(x, y, 12, 12, k, [&](int i, int j) -> int { if (bites) { int a = i - 11, b = j - 2, d = i - 3, e = j; if (a * a + b * b < 26 || (bites > 1 && d * d + e * e < 42)) return 0; } char v = r[j][i]; return v == '.' ? 0 : v; }, [](int v) { return colour::letter(v); });
  }
  void bar(Paint& c, int x, int y, int w, int h, int v, int most, uint32_t hue) { c.card(x, y, w, h, h / 2, rgb(0x150E2A)); int n = v >= most ? w : w * v / most; if (n > 0) c.card(x, y, n < h ? h : n, h, h / 2, rgb(hue)); }
  void ring(Paint& c, int cx, int cy, int r, Rgb col) { for (int i = 0; i < 120; i++) { float a = i * 0.05236f; c.rect((int)(cx + r * cosf(a)), (int)(cy + r * sinf(a)), 2, 2, col); } }
  // The egg waits here until its parent leaves home. x and y: the top left of a 40 x 40 egg.
  void nest(Paint& c, int x, int y, uint32_t tick, int dark = 0) {
    auto q = [&](uint32_t h) { return dark ? mix(rgb(h), rgb(0x101848), dark) : rgb(h); }; int f = tick % 12 == 5 ? 1 : tick % 12 == 7 ? 3 : 0; c.oval(x + 20, y + 39, 26, 5, DARK, 9);
    c.oval(x + 20, y + 31, 23, 6, q(0x7C4C30)); colour::creature(c, x, y - 5, critter::EGG, critter::IDLE, f, critter::Look(), 1, dark); for (int i = 0; i < 4; i++) c.rect(x - 2 + i * 2, y + 30 + i * 2, 44 - i * 4, 2, q(i & 1 ? 0xA0683C : 0xC08850)); for (int i = 0; i < 8; i++) c.line(x - 1 + i * 5, y + 31 + i % 3 * 2, x + 4 + i * 5, y + 34 - i % 2 * 5, q(i & 1 ? 0xE8B878 : 0xD09A60), 2);
  }
  void purse(Paint& c, int x, int y, Rgb ink) { char s[8]; snprintf(s, 8, "%d", home.w.coins); c.right(x, y, s, ink); art(c, x - Paint::width(s) - 19, y, colour::COIN, 7, 2); }
  void seedBag(Paint& c, int x, int y) { c.card(x - 16, y, 32, 26, 5, rgb(0xE8B878)); c.rect(x - 12, y + 3, 24, 3, rgb(0xA0683C)); c.disc(x, y + 15, 5, rgb(0x6CCB5F)); }
  void pet(Paint& c, int x, int y, critter::Mood m, int frame, int k, int dark = 0) { colour::creature(c, x, y, core.p.form, m, frame, home.look(), k, dark); }
  void wearer(Paint& c, int x, int y, int frame, const critter::Look& l, int k) { colour::creature(c, x, y, core.p.form, critter::IDLE, frame & 1, l, k); }
  // The pet standing on a room's floor, with a shadow. hop lifts it.
  void floorPet(Paint& c, int x, critter::Mood m, int frame, int hop = 0, int dark = 0) { c.oval(x + 60, 149, 38 - hop, 5, DARK, 10); pet(c, x, 34 - hop, m, frame, 3, dark); }
  void frameFor(Paint& c, int form, bool seen) { c.card(8, 30, 140, 114, 14, seen ? mix(rgb(colour::dyeOf(form).accent), rgb(0xFFFFFF), 14) : NIGHT); }

  // ---- the world outside ----
  struct Sky { uint32_t top, low; bool dark; };
  Sky sky() const {
    int m = core.p.clock;
    if (m < 330 || m >= 1260) return {0x101A48, 0x2C3C7C, true};
    if (m < 450) return {0x7C8CD8, 0xFFC8A8, false};
    if (m < 1080) return {0x5CB8F4, 0xC4ECFF, false};
    return {0x6A5CB8, 0xFFA070, m >= 1200};
  }
  void outside(Paint& c, int x, int y, int w, int h) {
    Sky s = sky(); c.fade(x, y, w, h, rgb(s.top), rgb(s.low)); int m = core.p.clock;
    auto in = [&](int px, int py) { return px >= x && py >= y && px < x + w && py < y + h; };
    if (s.dark) for (int i = 0; i < 26; i++) { int px = x + (i * 67 + 13) % w, py = y + (i * 41 + 7) % (h * 3 / 4); if ((now_ / 400 + i) % 7) c.rect(px, py, 1 + (i % 5 == 0), 1 + (i % 5 == 0), rgb(0xFFF8D8)); }
    // sun from 05:30 to 20:00, then the moon
    float at = s.dark ? ((m + 1440 - 1200) % 1440) / 570.0f : (m - 330) / 870.0f; int r = h > 90 ? 13 : 8, sx = x + (int)(w * (0.12f + 0.76f * at)), sy = y + h * 3 / 5 - (int)(h * 0.42f * sinf(at * 3.1416f));
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r && in(sx + i, sy + j) && !(s.dark && (i - r / 2) * (i - r / 2) + (j + 2) * (j + 2) < r * r * 3 / 4)) c.px(sx + i, sy + j, rgb(s.dark ? 0xFFF4C8 : 0xFFE868));
    for (int k = 0; k < 2; k++) { int cx = x - 30 + (int)((now_ / 160 + k * (w / 2 + 40)) % (w + 60)), cy = y + h / 5 + k * h / 6; for (int j = -5; j <= 4; j++) for (int i = -17; i <= 17; i++) if (in(cx + i, cy + j) && (i * i / 9 + j * j * 2 < 26 || (i - 5) * (i - 5) + (j + 2) * (j + 2) < 26)) c.px(cx + i, cy + j, mix(c.b[cy + j][cx + i], 0xFFFF, s.dark ? 5 : 24)); }
  }
  void hills(Paint& c, int y, uint32_t far, uint32_t near) { for (int x = 0; x < 320; x++) { int a = (int)(9 * sinf(x * 0.021f) + 5 * sinf(x * 0.047f + 1)), b = (int)(6 * sinf(x * 0.03f + 2)); c.rect(x, y - 14 + a, 1, 170, rgb(far)); c.rect(x, y + 6 + b, 1, 170, rgb(near)); } }
  void boards(Paint& c, int y, uint32_t hue) { Rgb a = rgb(hue), b = mix(a, DARK, 7); c.rect(0, y, 320, 170 - y, a); for (int j = 0, q = y; q < 170; j++) { int h = 8 + j * 3; c.rect(0, q, 320, 1, b); for (int x = (j * 47) % 80; x < 320; x += 80) c.rect(x, q, 1, h, b); q += h; } c.rect(0, y - 5, 320, 5, rgb(0xFFF8EC)); c.rect(0, y - 1, 320, 1, b); }

  // Rooms. The floor starts about y 122 and the pet stands on y 150.
  void room(Paint& c, uint8_t r, uint32_t tick) {
    using namespace world; uint32_t ms = now_;
    if (r == PLAIN || r >= ROOMS) { c.clear(rgb(0xFFE2C0)); for (int x = 0; x < 320; x += 32) c.rect(x, 0, 16, 122, rgb(0xFFD8AE)); boards(c, 122, 0xD09A68); c.oval(160, 150, 84, 14, rgb(0xF08A8A)); c.oval(160, 150, 74, 11, rgb(0xF8B4A8)); }
    if (r == WINDOW) {
      c.clear(rgb(0xBCE4D6)); for (int y = 6; y < 122; y += 18) for (int x = (y / 18 & 1) * 14; x < 320; x += 28) c.disc(x, y, 2, rgb(0xA8D8C8)); boards(c, 122, 0xC08A5C);
      c.rect(182, 24, 84, 78, 0xFFFF); outside(c, 187, 29, 74, 68); c.rect(222, 29, 4, 68, 0xFFFF); c.rect(187, 60, 74, 4, 0xFFFF); c.rect(176, 100, 96, 6, rgb(0xF4F0E0));
      for (int i = 0; i < 2; i++) for (int k = 0; k < 14; k++) c.rect(i ? 272 - k : 176 + k, 20, 1, 74 - k * k / 4, rgb(k & 3 ? 0xFF9C9C : 0xE87A84));
      c.rect(172, 17, 104, 4, rgb(0xA0683C)); c.card(52, 96, 30, 30, 4, rgb(0xE07850)); c.rect(50, 94, 34, 7, rgb(0xF09068)); int sw = (tick & 1);
      for (int i = -2; i <= 2; i++) { c.line(67, 94, 67 + i * 9 + sw, 62 + abs(i) * 7, rgb(0x2F8F4E), 2); c.oval(67 + i * 9 + sw, 62 + abs(i) * 7, 5, 8, rgb(i & 1 ? 0x4CB05C : 0x6CCB5F)); }
      c.oval(160, 150, 80, 13, rgb(0x5C9CC8)); c.oval(160, 150, 70, 10, rgb(0x80BCE0));
    }
    if (r == BOOKS) {
      c.clear(rgb(0x7A4C34)); static const uint32_t COVER[7] = {0xE05A5A, 0xF0B040, 0x5AA870, 0x4C88C8, 0x9A6AC8, 0xE8D8B0, 0xD07AA0};
      for (int s = 0; s < 3; s++) { int y = 40 + s * 37; c.rect(0, y - 33, 320, 33, rgb(0x5A3626)); for (int x = 4, i = 0; x < 312; i++) { int w = 7 + (i * 5 + s * 3) % 5, h = 20 + (i * 7 + s * 5) % 11; if ((i * 5 + s) % 9) { Rgb q = rgb(COVER[(i * 3 + s * 2) % 7]); c.rect(x, y - h, w, h, q); c.rect(x, y - h, 1, h, mix(q, 0xFFFF, 10)); c.rect(x + 2, y - h + 4, w - 3, 2, mix(q, DARK, 10)); } x += w + 1; } c.rect(0, y, 320, 5, rgb(0xA87048)); c.rect(0, y + 4, 320, 1, rgb(0x4A2C1E)); }
      boards(c, 124, 0xA06C48); c.oval(160, 150, 84, 14, rgb(0x3C6C5C)); c.oval(160, 150, 74, 11, rgb(0x5C9478));
    }
    if (r == BEACH) {
      outside(c, 0, 0, 320, 92); bool dk = sky().dark; Rgb sea = rgb(dk ? 0x1C3C78 : 0x2C9CD0); c.fade(0, 88, 320, 36, sea, mix(sea, rgb(0xA0F0F0), 12));
      for (int i = 0; i < 16; i++) { int x = (i * 53 + (int)(ms / 90) * (i & 1 ? 1 : 2)) % 340 - 20; c.rect(x, 92 + (i * 7) % 26, 12, 1, 0xFFFF, 18); }
      for (int x = 0; x < 320; x++) { int y = 120 + (int)(3 * sinf(x * 0.05f + ms * 0.0012f)); c.rect(x, y, 1, 3, 0xFFFF, 26); c.rect(x, y + 3, 1, 170, rgb(0xF6DC9C)); }
      for (int i = 0; i < 40; i++) c.rect((i * 71) % 320, 130 + (i * 23) % 40, 2, 1, rgb(0xDDBC74));
      c.line(84, 134, 66, 74, rgb(0xF4F0E0), 3); for (int j = 0; j < 22; j++) { int w = (int)(38 * sqrtf(1 - (21 - j) * (21 - j) / 484.0f)); for (int x = -w; x <= w; x++) c.rect(66 + x + j / 3, 58 + j - x / 5, 1, 2, rgb((x + 60) / 13 & 1 ? 0xF2505A : 0xFFF8EC)); }
    }
    if (r == FOREST) {
      outside(c, 0, 0, 320, 110); hills(c, 96, 0x7CB890, 0x5CA070);
      for (int i = 0; i < 9; i++) { int x = 14 + i * 37 + (i * 13) % 11, h = 60 + (i * 17) % 24, y = 128 - (i & 1) * 6; c.rect(x - 3, y - 12, 6, 14, rgb(0x7C5438)); for (int t = 0; t < 3; t++) { Rgb q = rgb(home.season() == world::AUTUMN ? (i % 3 == 0 ? 0xD8743C : i % 3 == 1 ? 0xE0A040 : 0x4C8C4C) : i & 1 ? 0x2F7C4C : 0x3F9458); c.triangle(x, y - h + t * h / 4, 13 + t * 4, h * 2 / 5, q); } }
      c.rect(0, 126, 320, 44, rgb(0x6CB85C)); for (int i = 0; i < 46; i++) { int x = (i * 71) % 320, y = 127 + (i * 29) % 42; c.rect(x, y, 1, 4, rgb(0x4C9848)); c.rect(x + 2, y + 1, 1, 3, rgb(0x90D878)); }
    }
    if (r == SPACE) {
      c.fade(0, 0, 320, 170, rgb(0x0C0824), rgb(0x3C1C5C)); for (int i = 0; i < 70; i++) { int x = (i * 53 + i * i * 7) % 320, y = (i * 37) % 128; bool big = i % 9 == 0; if ((ms / 300 + i * 3) % 11) c.rect(x, y, 1 + big, 1 + big, rgb(i % 4 ? 0xFFFFFF : i % 8 ? 0x9CD8FF : 0xFFD8A0)); }
      c.disc(222, 58, 20, rgb(0xF0A060)); c.disc(217, 53, 13, rgb(0xFFC080)); c.rect(203, 62, 38, 3, rgb(0xD07C48)); for (int i = 0; i < 220; i++) { float a = i * 0.02856f; int x = (int)(222 + 34 * cosf(a)), y = (int)(58 + 7 * sinf(a) - 6 * cosf(a)); if (sinf(a) > -0.1f || abs(x - 222) > 20) c.rect(x, y, 2, 2, rgb(0xFFE8B8)); }
      int sx = (ms / 6) % 2400; if (sx < 200) for (int i = 0; i < 24; i++) c.rect(60 + sx - i, 20 + (sx - i) / 3, 1, 1, 0xFFFF, 32 - i);
      for (int x = 0; x < 320; x++) c.rect(x, 126 + (int)(3 * sinf(x * 0.03f)), 1, 60, rgb(0xB4A8C8)); static const int16_t K[5][3] = {{70, 140, 13}, {120, 162, 10}, {216, 158, 16}, {256, 138, 9}, {30, 160, 12}}; for (auto& k : K) { c.oval(k[0], k[1], k[2], k[2] / 3, rgb(0x8C80A8)); c.oval(k[0], k[1] + 1, k[2] - 2, k[2] / 3 - 1, rgb(0x9C90B8)); }
    }
    Season s = home.season(); Special sp = home.special();
    if (r != SPACE) {
      if (s == WINTER) for (int i = 0; i < 30; i++) { int x = (i * 41 + (int)(6 * sinf(ms * 0.001f + i))) % 320, y = (i * 29 + (int)(ms / (30 + i % 3 * 12))) % 170; c.rect(x, y, 2 + (i % 4 == 0), 2 + (i % 4 == 0), 0xFFFF, 26); }
      if (s == AUTUMN) for (int i = 0; i < 9; i++) { int x = (i * 47 + (int)(ms / 40)) % 330 - 5, y = (i * 43 + (int)(ms / 34)) % 170; Rgb q = rgb(i % 3 == 0 ? 0xE0602C : i % 3 == 1 ? 0xF0A030 : 0xB8442C); c.rect(x, y, 4, 2, q); c.rect(x + 1, y - 1, 3, 4, q); }
      if (s == SPRING && (r == FOREST || r == BEACH)) for (int i = 0; i < 8; i++) { int x = 54 + i * 31, y = 160 - (i * 5) % 9; c.rect(x, y, 1, 6, rgb(0x3F9458)); Rgb q = rgb(i % 3 == 0 ? 0xFF9EC4 : i % 3 == 1 ? 0xFFFFFF : 0xFFE868); c.rect(x - 2, y - 2, 5, 1, q); c.rect(x, y - 4, 1, 5, q); c.rect(x - 1, y - 3, 3, 3, q); c.px(x, y - 2, rgb(0xE0A62A)); }
    }
    if (sp != ORDINARY) for (int i = 0; i < 12; i++) { int x = i * 28 + 6, y = 25 + (i & 1) * 2; c.line(x - 14, y - (i & 1) * 2, x + 14, y - (i & 1) * 2, rgb(0xFFF4DC)); static const uint32_t F[5] = {0xF2505A, 0xFFD84A, 0x5FB8FF, 0x6CCB5F, 0xB48CFF};
      if (sp == HOLIDAYS) { bool lit = (tick + i) & 1; if (lit) c.disc(x, y + 5, 7, rgb(F[i % 5]), 10); c.disc(x, y + 5, 3.4f, lit ? rgb(F[i % 5]) : mix(rgb(F[i % 5]), DARK, 14)); }
      else if (sp == VALENTINE) art(c, x - 7, y + 1, colour::HEART, 7, 2);
      else c.triangle(x, y + 14, 9, -14, rgb(sp == HALLOWEEN ? (i & 1 ? 0x2E1F3D : 0xFF8A2C) : F[i % 5])); }
  }

  void drawMain(Paint& c, uint32_t tick) {
    const pet::Pet& p = core.p; world::World& w = home.w; char s[24]; int dark = p.dark ? 13 : 0;
    static const char* const N[8] = {"Feed", "Lights", "Play", "Medicine", "Clean up", "How is it?", "Teach", "Visit"};
    room(c, w.room, tick); if (dark) c.night(20);
    // wander about while awake
    static const int8_t WALK[16] = {0, 4, 8, 14, 20, 24, 24, 18, 10, 2, -6, -14, -20, -22, -16, -8};
    int dx = p.asleep || p.stage == pet::S_EGG || p.sick ? 0 : WALK[(tick / 2) & 15] * 3 / 2;
    for (int i = 2; i < p.poop; i++) art(c, i & 1 ? 78 : 206, 112, colour::POOP, 9, 3, dark);
    if (int step = act(tick, now_ % 500 / 500.0f)) {
      critter::Look l = home.look(); l.move = step; float t = (step - 1) / 15.0f, x, y; critter::stray(p.form, t, x, y); int px = 100 + dx + (int)(x * 3), up = (int)(-y * 3);
      c.oval(px + 60, 149, 38 - (up > 0 ? up : 0), 5, DARK, 10); colour::creature(c, px, 34 - up, p.form, critter::moveMood(p.form, t), step >> 2 & 1, l, 3);
    } else floorPet(c, 100 + dx, p.paused ? critter::SLEEP : mood(), (tick % 14 == 13) ? 3 : tick % 3 == 2 ? 0 : tick & 1, 0, dark);
    if (p.hasMate) nest(c, 48, 118, tick, dark);
    for (int i = 0; i < p.poop && i < 2; i++) art(c, i & 1 ? (p.hasMate ? 82 : 46) : 238, 126, colour::POOP, 9, 3, dark);
    if (p.asleep || p.paused) for (int i = 0; i < 3; i++) if ((int)(tick % 4) > i) c.text(204 + i * 15, 58 - i * 15, "Z", rgb(0xC8D8FF), 2 + (i > 0) * 2);
    if (p.sick && !p.asleep) { int b = (tick & 1) * 3; art(c, 212, 36 + b, colour::GERM, 9, 3); art(c, 66, 58 - b, colour::GERM, 9, 2); }
    if (w.birthM == w.month && w.birthD == w.day && !p.asleep) food(c, p.hasMate ? 228 : 52, 106, 6, 3);
    for (int i = 0; i < 8; i++) {
      int x = i < 4 ? 3 : 279, y = 4 + (i & 3) * 41; bool on = i == sel; c.card(x, y, 38, 38, 9, on ? SUN : DARK, on ? 32 : 17); if (!on) c.card(x + 2, y + 2, 34, 34, 8, rgb(0xFFF4DC), dark ? 5 : 19);
      art(c, x + 3, y + 5, colour::TODO[i], 14, 2, on ? 0 : dark);
    }
    if (p.paused) pill(c, 3, "Babysitter is here", CREAM);
    else {
      snprintf(s, 8, "%02d:%02d", p.clock / 60, p.clock % 60); pill(c, 3, s, CREAM); int n = 0; { char q[8]; n = snprintf(q, 8, "%d", w.coins) * 12 + 28; } c.card(274 - n, 3, n, 19, 9, DARK, 24); purse(c, 267, 6, SUN);
    }
    if (sel < 8) pill(c, 149, N[sel], SUN); else if (home.focusLeft) { snprintf(s, 24, "focus %d min", home.focusLeft); pill(c, 149, s, CREAM); } else if (netBusy()) pill(c, 149, "Getting the time", CREAM); else if (canFixTime()) pill(c, 149, "B = fix the clock", CREAM);
    if (core.call() != pet::NONE) { if (tick & 1) art(c, 48, 3, colour::BELL, 9, 3); }
    else { bool ripe = false, dry = false; for (const world::Plot& q : w.plot) { ripe |= home.ripe(q); dry |= q.crop && !home.ripe(q) && !q.water; } if (ripe) food(c, 48, 2, 0, 2); else if (dry) art(c, 50, 4, colour::DROP, 8, 2); }
  }

  void drawNet(Paint& c) {
    title(c, "WiFi time", 0x4FA3E8); char s[40];
    if (net == N_LOOKING) { c.centre(76, "Looking for networks...", CREAM); foot(c, nullptr, nullptr, "cancel"); return; }
    if (net == N_PAGE) {
      c.centre(33, "On your phone, join", CREAM); c.card(20, 51, 280, 70, 12, PANEL); c.centre(58, pageName, SUN, 3); c.text(34, 97, "Password", DIM); c.right(290, 94, pagePass, SUN, strlen(pagePass) > 10 ? 1 : 2);
      c.centre(128, "Then open 192.168.4.1", CREAM); foot(c, nullptr, nullptr, "cancel"); return;
    }
    const char* t[3] = {"It sets its own clock", "when you switch it on,", "and once a night."};
    if (!netSaved) { c.centre(34, "Optional. With your WiFi:", SUN); for (int i = 0; i < 3; i++) c.centre(62 + i * 20, t[i], CREAM); c.centre(126, "Then WiFi goes off again", DIM); foot(c, nullptr, "set up", "back"); return; }
    int n = 0; for (const char* q = netName; *q && n < 22; q++) if ((*q & 0xC0) != 0x80) s[n++] = *q >= 32 && *q < 127 ? *q : '?';      // one ? for each letter the little font lacks
    s[n] = 0; c.card(10, 32, 300, 26, 9, PANEL); c.centre(38, s, SUN);
    if (item) { c.centre(78, "Forget this network?", CREAM); c.centre(100, "Then you set the clock", DIM); foot(c, nullptr, "forget", "keep"); return; }
    char at[24]; snprintf(at, sizeof at, "It is %02d:%02d", core.p.clock / 60, core.p.clock % 60);
    if (net == N_JOINING) { t[0] = "Joining your WiFi..."; t[1] = t[2] = ""; } if (net == N_ASKING) { t[0] = "Asking for the time..."; t[1] = t[2] = ""; }
    if (net == N_SET) { t[0] = "The clock is set."; t[1] = at; t[2] = "WiFi is off again."; } if (net == N_FAR) { t[0] = "Can't find this WiFi."; t[1] = "Too far away, or it has"; t[2] = "no 2.4 GHz."; }
    if (net == N_REFUSED) { t[0] = "Could not join."; t[1] = "Wrong password? Forget it"; t[2] = "and set it up again."; } if (net == N_SILENT) { t[0] = "It joined, but no time"; t[1] = "came. Does this WiFi"; t[2] = "have internet?"; }
    for (int i = 0; i < 3; i++) c.centre(72 + i * 22, t[i], net == N_SET && !i ? GREEN : CREAM);
    if (netBusy()) foot(c, nullptr, nullptr, "back"); else foot(c, "forget", "set now", "back");
  }

  void drawUpdate(Paint& c, uint32_t tick) {
    title(c, "Update", 0x6CCB5F); c.right(312, 6, PET_VERSION, CREAM); update::Words t = update::words(up, PET_VERSION, netSaved, false); bool good = up.state == update::UPDATED || up.state == update::NEWEST || up.state == update::READY || up.state == update::STARTING;
    int at = up.state == update::LOADING ? 16 + up.percent * 248 / 100 : 140; c.oval(at + 20, 141, 13, 3, DARK, 10);       // it carries the update along
    pet(c, at, 102, up.state == update::WENT_BACK ? critter::SAD : good ? critter::HAPPY : critter::IDLE, tick, 1);
    if (upStop) { c.centre(58, "Stopping...", CREAM); return; }
    for (int i = 0; i < 3; i++) c.centre(36 + i * 22, t.line[i], i == 1 && up.state == update::READY ? SUN : !i && good ? GREEN : CREAM);
    if (up.state == update::LOADING) { char s[8]; bar(c, 16, 84, 240, 12, up.percent, 100, 0x6CCB5F); snprintf(s, 8, "%d%%", up.percent); c.right(312, 82, s, SUN); }
    foot(c, nullptr, t.button, up.state == update::STARTING ? nullptr : up.busy() ? "stop" : "back");
  }

  void drawStats(Paint& c, uint32_t tick) {
    const pet::Pet& p = core.p; const world::World& w = home.w; char s[40]; title(c, critter::name(p.form), 0xF2505A);
    for (int i = 0; i < 4; i++) c.card(258 + i * 14, 9, 9, 9, 4, i == item ? 0xFFFF : DARK, i == item ? 32 : 14);
    auto pair = [&](int i, const char* a, const char* b) { int y = 30 + i * 19; c.text(12, y + 2, a, DIM); c.right(308, y + 2, b, CREAM); if (i) c.rect(12, y - 2, 296, 1, PANEL); };
    if (item == 0) {
      c.card(8, 30, 128, 114, 14, PANEL); pet(c, 12, 28, mood(), tick, 3); static const char* const L[3] = {"Food", "Mood", "Manners"}; int v[3] = {p.hunger, p.happy, p.manners};
      for (int i = 0; i < 3; i++) { int y = 31 + i * 32; c.text(150, y, L[i], CREAM); for (int k = 0; k < 4; k++) art(c, 236 + k * 19, y, colour::HEART, 7, 2, k < v[i] ? 0 : 25); }
      c.centre(127, p.asleep ? "Fast asleep" : p.sick ? "Feeling poorly" : p.fuss ? "Just fussy" : !p.hunger ? "Hungry!" : !p.happy ? "Bored!" : core.elder() ? "Wise, content" : "Doing fine", SUN, 2, 228);
    } else if (item == 1) {
      static const char* const ST[] = {"Egg", "Baby", "Child", "Teen", "Adult"}; snprintf(s, 32, "%d days", core.days()); pair(0, "Age", s); snprintf(s, 32, "%d g", p.weight); pair(1, "Weight", s); pair(2, "Stage", core.elder() ? "Elder" : ST[p.stage]);
      snprintf(s, 32, "no. %d", p.generation); pair(3, "Family", s); pair(4, "Loves", w.knowsFavourite ? world::FOODS[p.favourite % world::FOOD_COUNT].name : "?"); snprintf(s, 32, "%d", p.friends); pair(5, "Visits", s);
    } else if (item == 2) {
      static const char* const SK[4] = {"Walking", "Garden", "Friends", "Evenings"}; static const uint32_t H[4] = {0xFF9A3C, 0x6CCB5F, 0xFF9EB8, 0xB48CFF}; for (int i = 0; i < 4; i++) { int y = 32 + i * 20; c.text(12, y, SK[i], CREAM); bar(c, 120, y + 1, 188, 12, p.skill[i], pet::SKILL_MIN * 2, H[i]); }
      if (critter::hasGenes(p.form)) snprintf(s, 40, "%s, %s", critter::coatName(p.g.coat), critter::tailName(p.g.tail)); else strcpy(s, "Too young to tell"); if (strlen(s) > 11) for (char* q = s + 1; *q; q++) if (q[-1] == ' ' && *q >= 'A' && *q <= 'Z') *q += 32;
      c.centre(127, s, SUN, 2);
    } else {
      snprintf(s, 32, "%02d:%02d", p.clock / 60, p.clock % 60); c.centre(34, s, SUN, 6); snprintf(s, 32, "%d %s %d", w.day, month(w.month), w.year); c.centre(84, s, CREAM);
      if (hasSteps) snprintf(s, 32, "%lu steps today", (unsigned long)w.steps); else strcpy(s, "No step counter"); c.centre(106, s, hasSteps ? CREAM : DIM);
      if (batteryPct >= 0) { snprintf(s, 32, "Battery about %d%%", batteryPct); c.centre(127, s, DIM); }
    }
    foot(c, "next", nullptr, "back");
  }

  void drawGarden(Paint& c) {
    char s[32]; outside(c, 0, 0, 320, 80); hills(c, 66, 0x8CCB8C, 0x6CB85C); c.rect(0, 76, 320, 94, rgb(0x6CB85C)); for (int i = 0; i < 40; i++) c.rect((i * 71) % 320, 78 + (i * 29) % 50, 1, 4, rgb(0x4C9848));
    pill(c, 3, "Garden", CREAM, 48);
    for (int i = 0; i < world::PLOTS; i++) {
      const world::Plot& q = home.w.plot[i]; int x = 14 + i * 100, g = home.stage(q), m = x + 46; bool wet = q.crop && q.water; if (i == item) { c.card(x - 5, 26, 102, 98, 12, SUN); c.card(x - 2, 29, 96, 92, 10, rgb(0x8CD47C)); }
      c.oval(m, 107, 42, 12, rgb(0x5A3826)); c.oval(m, 104, 42, 11, rgb(wet ? 0x74482E : 0xA87850)); for (int k = -3; k <= 3; k++) c.rect(m + k * 10, 103 + (k & 1) * 4, 5, 2, rgb(wet ? 0x5A3826 : 0x8C6040));
      Rgb a = rgb(0x4CB05C), b = rgb(0x2F8F4E);
      if (g >= 1) { int h = g == 1 ? 9 : g == 2 ? 22 : 38; c.rect(m - 1, 103 - h, 3, h, b); for (int k = 0; k < g && k < 3; k++) { int y = 103 - h + k * 11 + 2; c.oval(m - 9 - k * 2, y + 3, 9 + k, 4, a); c.oval(m + 10 + k * 2, y, 9 + k, 4, k & 1 ? a : rgb(0x6CCB5F)); } }
      if (g == 3) c.disc(m, 64, 5, rgb(0xFFF4DC));
      if (g == 4) food(c, m - 24, 34, world::CROPS[q.crop - 1], 4);
      if (q.crop && !q.water && g < 4 && (now_ / 500 & 1)) art(c, m - 10, 34, colour::DROP, 8, 3);
    }
    c.rect(0, 126, 320, 44, DARK, 26); const world::Plot& q = home.w.plot[item % world::PLOTS];
    if (picking) { int f = world::CROPS[seed]; c.card(50, 36, 220, 80, 12, DARK); c.card(53, 39, 214, 74, 10, PANEL); food(c, 62, 52, f, 4); c.text(118, 50, world::FOODS[f].name, SUN); snprintf(s, 32, "x%d seeds", home.w.seeds[seed]); c.text(118, 70, s, CREAM); snprintf(s, 32, "ripe in %dh", world::FOODS[f].growMin / 60); c.text(118, 90, s, CREAM); c.centre(130, "Which seed?", CREAM); foot(c, "next", "plant", "back"); return; }
    if (!q.crop) c.centre(130, "Empty plot", CREAM);
    else { const world::Food& f = world::FOODS[world::CROPS[q.crop - 1]]; if (home.ripe(q)) snprintf(s, 32, "%s: ripe!", f.name); else if (!q.water) snprintf(s, 32, "%s is dry", f.name); else { int left = f.growMin - q.grown; snprintf(s, 32, "%s: %dh %02dm", f.name, left / 60, left % 60); } c.centre(130, s, home.ripe(q) ? SUN : CREAM); }
    foot(c, "next", !q.crop ? "plant" : home.ripe(q) ? "pick" : "water", "back");
  }

  // A small view of a room, for the shop.
  void swatch(Paint& c, int x, int y, int w, int h, int r) { static const uint32_t A[world::ROOMS] = {0xFFE2C0, 0xBCE4D6, 0x7A4C34, 0x5CB8F4, 0x5CA070, 0x1C1040}, B[world::ROOMS] = {0xD09A68, 0xC08A5C, 0xA06C48, 0xF6DC9C, 0x6CB85C, 0xB4A8C8}; r %= world::ROOMS; c.rect(x - 2, y - 2, w + 4, h + 4, CREAM); c.rect(x, y, w, h * 2 / 3, rgb(A[r])); c.rect(x, y + h * 2 / 3, w, h - h * 2 / 3, rgb(B[r]));
    if (r == world::WINDOW) { c.rect(x + 40, y + 8, 26, 24, 0xFFFF); c.rect(x + 42, y + 10, 10, 20, rgb(0x8CD4FF)); c.rect(x + 54, y + 10, 10, 20, rgb(0x8CD4FF)); }
    if (r == world::BOOKS) for (int i = 0; i < 9; i++) { static const uint32_t K[4] = {0xE05A5A, 0xF0B040, 0x5AA870, 0x4C88C8}; c.rect(x + 5 + i * 8, y + 12 + i % 3 * 2, 6, 20 - i % 3 * 2, rgb(K[i % 4])); }
    if (r == world::BEACH) { c.disc(x + 58, y + 13, 7, rgb(0xFFE868)); c.rect(x, y + 28, w, 14, rgb(0x2C9CD0)); }
    if (r == world::FOREST) for (int i = 0; i < 4; i++) c.triangle(x + 11 + i * 18, y + 6 + i % 2 * 6, 9, 34 - i % 2 * 6, rgb(0x2F7C4C));
    if (r == world::SPACE) { for (int i = 0; i < 14; i++) c.px(x + (i * 23) % w, y + (i * 11) % 38, 0xFFFF); c.disc(x + 52, y + 18, 8, rgb(0xF0A060)); } }
  void placeArt(Paint& c, int x, int y, int i, uint32_t tick) {
    switch (i) {
      case 0: c.card(x + 4, y - 4, 64, 66, 6, CREAM); for (int k = 0; k < 3; k++) { c.card(x + 11, y + 6 + k * 18, 12, 12, 3, rgb(k < 2 ? 0x6CCB5F : 0xC3C9D6)); c.rect(x + 29, y + 11 + k * 18, 30, 3, DIM); } break;
      case 1: food(c, x + 6, y - 2, 2, 5); break;
      case 2: art(c, x + 11, y + 4, colour::COIN, 7, 7); break;
      case 3: { critter::Look k = home.look(); k.hat = critter::WIZARD; wearer(c, x - 2, y - 8, tick, k, 2); break; }
      case 4: swatch(c, x, y - 2, 72, 60, home.w.room); break;
      case 5: art(c, x + 4, y + 2, colour::TODO[6], 14, 4); break;
      case 6: art(c, x + 9, y + 2, colour::STAR, 9, 6); break;
      case 7: art(c, x + 11, y + 6, colour::HEART, 7, 7); break;
      case 8: case 9: if (i == 9) { art(c, x + 9, y + 2, colour::BELL, 9, 6); break; } c.disc(x + 36, y + 28, 32, CREAM); c.disc(x + 36, y + 28, 28, 0xFFFF); for (int k = 0; k < 12; k++) c.rect(x + 35 + (int)(24 * cosf(k * 0.5236f)), y + 27 + (int)(24 * sinf(k * 0.5236f)), 3, 3, DARK); c.line(x + 36, y + 28, x + 36, y + 10, DARK, 3); c.line(x + 36, y + 28, x + 49, y + 35, rgb(0xF2505A), 3); break;
      case 11: { int f = tick / 4 % solo::FISH; fish(c, x + 4, y + 8, f, 4, home.w.fish >> f & 1); break; }
      default: { Rgb g = rgb(0xC3C9D6); for (int k = 0; k < 8; k++) c.disc(x + 36 + 25 * cosf(k * 0.7854f), y + 28 + 25 * sinf(k * 0.7854f), 7, g); c.disc(x + 36, y + 28, 24, g); c.disc(x + 36, y + 28, 10, PANEL); }
    }
  }
  void drawFamily(Paint& c) {
    title(c, "Family", 0xE96A92); char s[40]; const pet::Pet& p = core.p; int n = 0; for (const world::Ancestor& a : home.w.tree) if (a.days) n++;
    if (!n) { c.centre(52, "The first of its line.", SUN); c.centre(82, "Those who leave home", CREAM); c.centre(100, "are remembered here.", CREAM); }
    for (int i = 0, k = 0; i < 6; i++) if (home.w.tree[i].days) {
      const world::Ancestor& a = home.w.tree[i]; critter::Look l, m; l.g = a.g; m.g = a.mate; bool two = a.hasMate && a.mateForm < critter::FORM_COUNT; snprintf(s, 16, "%dd", a.days); bool first = k == 0; int x = first ? 8 : 114 + (k - 1) % 3 * 67, y = first ? 30 : 30 + (k - 1) / 3 * 49;
      c.card(x, y, first ? 100 : 63, first ? 95 : 46, 8, mix(rgb(colour::dyeOf(a.form).accent), rgb(0x3C2D62), 14)); int mx = first ? 58 : 26; if (two) colour::creature(c, x + mx, first ? y + 38 : y - 1, a.mateForm, critter::IDLE, 0, m, 1);
      colour::creature(c, two ? x - (first ? 7 : 3) : first ? x + 10 : x + 11, first ? y : y - 1, a.form, critter::IDLE, 0, l, first ? 2 : 1); if (two) art(c, x + (first ? 70 : 28), first ? y + 18 : y + 1, colour::HEART, 7, first ? 2 : 1); if (first) c.centre(y + 78, s, CREAM, 2, x + 50); else c.centre(y + 37, s, CREAM, 1, x + 32); k++;
    }
    if (p.hasMate) { snprintf(s, 40, "An egg with %s", critter::name(p.mateForm)); c.centre(130, s, rgb(0xFF9EB8)); }
    foot(c, nullptr, core.canLeave() ? "wave it off" : nullptr, "back");
  }

  // The visitor as it really looks, facing your pet. One of a kind this firmware does not know is drawn from the picture it sent.
  const colour::Suit& guestSuit(critter::Mood m, int frame) {
    static colour::Suit f, g; const colour::Suit* q = &g; critter::Look l; memcpy(&l.g, &guest.g, sizeof l.g); l.hat = guest.hat;
    if (guest.form > critter::EGG && guest.form < critter::FORM_COUNT && critter::known(l.g)) q = &colour::suit(guest.form, m, frame, l); else colour::visitor(g, guest.pic, guest.name);
    for (int y = 0; y < critter::N; y++) for (int x = 0; x < critter::N; x++) f.p[y][x] = q->p[y][critter::N - 1 - x];
    memcpy(f.c, q->c, sizeof f.c); return f;
  }
  // ---- moments (app.h says when) ----
  // An egg standing on y, k times 36 x 46. crack: 0 whole, 1 and 2 cracks, 3 only the lower half is left.
  void egg(Paint& c, int x, int y, float k, float tilt, int crack) {
    Rgb a = rgb(0xFFF1D2), b = rgb(0xB070DE), ink = rgb(0x5A3A5A);
    for (int j = (int)(-46 * k); j <= 0; j++) {
      float v = (j / k + 22) / 24, q = 1 - v * v; int w = (int)(18 * k * (q > 0 ? sqrtf(q) : 0) * (j < -22 * k ? .94f : 1)), sx = (int)(x - tilt * j * .3f), e = 1 + (int)k; if (crack > 2 && j < -24 * k) continue;
      c.rect(sx - w - e, y + j, 2 * (w + e) + 1, 1, ink); c.rect(sx - w, y + j, 2 * w + 1, 1, a); int s = (int)(6 * k); if (w > s) c.rect(sx + w - s, y + j, s + 1, 1, mix(a, b, 8));
    }
    auto spot = [&](float i, float j, float r) { c.disc(x + (int)(i * k - tilt * j * k * .3f), y + (int)(j * k), r * k, b); };
    if (crack < 3) spot(-7, -31, 4.5f); spot(7, -17, 5); spot(-8, -10, 3.5f);
    static const int8_t Z[7][2] = {{-17, -24}, {-10, -28}, {-5, -21}, {1, -28}, {6, -21}, {11, -27}, {17, -23}};
    for (int i = 0; crack && i < (crack == 1 ? 3 : 6); i++) c.line(x + (int)(Z[i][0] * k), y + (int)(Z[i][1] * k), x + (int)(Z[i + 1][0] * k), y + (int)(Z[i + 1][1] * k), rgb(0x4A2C4A), 2);
  }
  void twigs(Paint& c, int x, int y, int r) {                          // the nest around it
    int h = r / 5; for (int i = 0; i < 4; i++) c.oval(x, y + i * h / 3, r - i * 3, h, rgb(i & 1 ? 0xA0683C : 0xC08850));
    for (int i = 0; i * 8 < 2 * r - 10; i++) c.line(x - r + 4 + i * 8, y + i % 3 * h / 3, x - r + 12 + i * 8, y + h / 2 - i % 2 * h * 3 / 4, rgb(0xE8B878), 2);
  }
  void drawMoment(Paint& c) {
    using namespace critter; const pet::Pet& p = core.p; const float t = momentT(); const int f = (now_ - momentAt) / 120; char s[24]; const Look l = home.look();
    if (moment == M_HATCH) {
      room(c, home.w.room, f / 4); int crack = t < .35f ? 0 : t < .5f ? 1 : t < .65f ? 2 : 3;
      if (crack < 3) { float w = t < .35f ? (f / 5 & 1 ? .12f : 0) : .25f; egg(c, 160, 152, 1.7f, w * sinf(now_ * .016f), crack); twigs(c, 160, 146, 56); return; }
      float u = (t - .65f) / .35f, rise = u < .5f ? sinf(u * 3.1416f) : 1; for (int k = 0; k < 14; k++) { float an = k * .4488f, x = cosf(an), y = sinf(an); c.line(160 + (int)(46 * x), 96 + (int)(46 * y), 160 + (int)((60 + 40 * u) * x), 96 + (int)((60 + 40 * u) * y), rgb(k & 1 ? 0xFFD84A : 0xFFF8E0), 3); }
      pet(c, 100, 14 - (int)(12 * rise) + (f & 1) * 3, u > .3f ? HAPPY : IDLE, f / 2, 3); egg(c, 160, 152, 1.7f, 0, 3); twigs(c, 160, 146, 56);
      int sx = (int)(u * 60), fall = (int)(-20 * u + 50 * u * u); c.line(136 - sx, 100 + fall, 152 - sx, 92 + fall, rgb(0xFFF1D2), 9); c.line(170 + sx, 92 + fall, 184 + sx, 100 + fall, rgb(0xFFF1D2), 9);
    } else if (moment == M_GROW) {
      back(c, 0x5A3A9E, 0x2A1C5C); bool late = t > .62f, flicker = t > .25f && !late;
      if (t > .2f) for (int k = 0; k < 16; k++) { float an = k * .3927f + t * 2, x = cosf(an), y = sinf(an); c.line(160 + (int)(54 * x), 84 + (int)(54 * y), 160 + (int)(190 * x), 84 + (int)(190 * y), rgb(k & 1 ? 0x7A55C8 : 0x6A48B4), 9); }
      c.oval(160, 152, 50, 6, rgb(0x1C1044)); uint8_t form = late || (flicker && (f >> (t > .45f ? 0 : 1) & 1)) ? p.form : grewFrom;
      if (flicker) { const colour::Suit& u = colour::suit(form, IDLE, 0, l); c.enlarge(100, 30, N, N, 3, [&](int i, int j) -> int { return u.p[j][i] != 0; }, [](int) { return (Rgb)0xFFFF; }); }
      else colour::creature(c, 100, 30 - (late ? (f / 2 & 1) * 6 : 0), form, late ? HAPPY : IDLE, f / 2, l, 3);
      if (late) { for (int k = 0; k < 24; k++) { static const uint32_t K[5] = {0xF2505A, 0xFFD84A, 0x5FB8FF, 0x6CCB5F, 0xB48CFF}; c.rect((k * 59 + 11) % 320, (k * 43 + f * 9) % 170, 4, 5, rgb(K[k % 5])); } snprintf(s, 24, "%s!", name(p.form)); c.centre(8, s, SUN, 3); }
    } else if (moment == M_LEAVE) {
      back(c, 0xFF9E7A, 0xFFE0A0); c.disc(262, 60, 22, rgb(0xFFF4C0)); hills(c, 118, 0x6CA86A, 0x4C8C5C); if (p.hasMate) { egg(c, 52, 156, 1, t > .8f ? .2f * sinf(now_ * .016f) : 0, 0); twigs(c, 52, 154, 34); }
      int k = t < .3f ? 3 : t < .62f ? 2 : 1; float u = t < .3f ? 0 : (t - .3f) / .7f; int x = (int)(60 + u * 160), y = (int)(36 + u * 30 + (k == 1 ? 14 : 0)), hop = t < .3f ? 0 : (f / 2 & 1) * 3 * k / 2;
      c.oval(x + 20 * k, y + 38 * k + 2, 11 * k, k + 1, rgb(0x3C7C4C)); colour::creature(c, x, y - hop, p.form, t < .3f || (t > .62f && t < .8f) ? HAPPY : IDLE, f / 2, l, k);
      c.line(x + 31 * k, y + 30 * k - hop, x + 38 * k, y + 12 * k - hop, rgb(0x7C5438), k); c.disc(x + 38 * k, y + 12 * k - hop, 4.2f * k, rgb(0xF2505A)); c.rect(x + 37 * k, y + 11 * k - hop, k, k, 0xFFFF); c.rect(x + 39 * k, y + 14 * k - hop, k, k, 0xFFFF);
      if (t > .62f) pill(c, 6, "Goodbye!", CREAM);
    } else {
      back(c, 0x8CD4FF, 0xFFE8C8); hills(c, 128, 0x8CCB8C, 0x6CB85C); bool in = t >= .45f, glad = t > .6f; int x = in ? 28 : -90 + (int)(118 * t / .45f), hop = !in ? (f & 1) * 6 : glad && t < .9f ? (f / 2 & 1) * 7 : 0, lean = in && t < .6f ? (int)(14 * sinf((t - .45f) * 20.9f)) : 0;
      c.oval(x + 60 + lean, 140, 34, 5, rgb(0x4C9848)); c.oval(260 - x - lean, 140, 34, 5, rgb(0x4C9848));
      pet(c, x + lean, 24 - hop, glad ? HAPPY : IDLE, in && !glad ? 0 : f / 2, 3); colour::paint(c, 200 - x - lean, 24 - (glad && t < .9f ? 7 - hop : hop), guestSuit(glad ? HAPPY : IDLE, in && !glad ? 0 : f / 2 + 1), 3);
      if (t > .56f) for (int k = 0; k < (family ? 4 : 2); k++) { float u = (t - .56f) * 2 + k * .21f; u -= (int)u; art(c, 146 + (int)(26 * sinf(k * 2 + u * 4)), 70 - (int)(64 * u), colour::HEART, 7, k & 1 ? 3 : 4); }
      if (family && t > .8f) { egg(c, 160, 156 - (t < .86f ? 6 : 0), 1, 0, 0); twigs(c, 160, 154, 34); }
    }
  }
  void drawMet(Paint& c, uint32_t tick) {
    char s[40]; back(c, 0xFF9EB8, 0xFFD8B0); hills(c, 128, 0x8CCB8C, 0x6CB85C); int up = (tick & 1) ? 6 : 0; c.oval(84, 126, 34, 5, DARK, 9); c.oval(236, 126, 34, 5, DARK, 9); pet(c, 24, 11, critter::HAPPY, tick, 3); colour::paint(c, 176, 5 + up, guestSuit(critter::HAPPY, 0), 3);
    if (family) art(c, 146, 40 - up, colour::HEART, 7, 4); pill(c, 3, family ? "In love!" : "Hello!", SUN); c.rect(0, 130, 320, 40, DARK, 25); snprintf(s, 40, byCode ? "An egg with %s" : "%s came round", guest.name); c.centre(133, s, CREAM);
    if (gift >= 0 && !((family || lonely || hopeful) && now_ / 2000 & 1)) { snprintf(s, 40, "Gift: %s", world::FOODS[gift].name); int n = Paint::width(s); food(c, 160 - n / 2 - 28, 146, gift, 2); c.centre(151, s, SUN); } else c.centre(151, metLine(), SUN);
  }

  void drawScene(Paint& c, uint32_t tick) {
    int t = now_ - t0, f = t / 300; using namespace critter; char s[24]; room(c, home.w.room, tick); if (core.p.dark) c.night(20); int dark = core.p.dark ? 13 : 0; const char* say = "";
    if (what == SC_MEAL || what == SC_SNACK) {
      floorPet(c, 134, t > 1900 ? HAPPY : EAT, f); if (t < 1900) food(c, 66, 88 + (t < 300 ? -(300 - t) / 4 : 0), eating >= 0 ? eating : what == SC_MEAL ? colour::MEAL : colour::SWEET, 5, t < 800 ? 0 : t < 1400 ? 1 : 2);
      say = loved ? "Its favourite!" : what == SC_MEAL ? "Yum!" : "A treat!"; if (loved && t > 900) for (int i = 0; i < 3; i++) art(c, 100 + i * 62, 62 - (t / 30 + i * 13) % 40, colour::HEART, 7, 3);
    } else if (what == SC_NO) { floorPet(c, 100, core.p.asleep ? SLEEP : core.p.stage == pet::S_EGG ? IDLE : REFUSE, f, 0, dark); say = core.p.asleep ? "Shhh..." : "No thanks"; }
    else if (what == SC_FULL) { floorPet(c, 100, REFUSE, f); say = "I am full"; }
    else if (what == SC_CURE) { floorPet(c, 100, core.p.sick ? SICK : HAPPY, f); art(c, 46, 76, colour::TODO[3], 14, 3); say = core.p.sick ? "One more dose" : "All better!"; }
    else if (what == SC_CLEAN) { floorPet(c, 100, core.p.asleep ? SLEEP : HAPPY, f, 0, dark); int x = 330 - t * 440 / 1600; for (int i = 0; i < 26; i++) { int bx = x + (i * 37) % 110, by = 26 + (i * 53) % 130, r = 4 + i % 5; c.disc(bx, by, r, rgb(0xC8F0FF), 18); c.disc(bx - 1, by - 1, r / 3.0f, 0xFFFF); } art(c, x - 40, 78, colour::TODO[4], 14, 5); say = "Swish!"; }
    else if (what == SC_HAPPY || what == SC_FOCUS) { floorPet(c, 100, HAPPY, f, (f & 1) * 8); for (int i = 0; i < 22; i++) { static const uint32_t K[5] = {0xF2505A, 0xFFD84A, 0x5FB8FF, 0x6CCB5F, 0xB48CFF}; c.rect((i * 59 + 11) % 320, (i * 43 + t / 12) % 170, 4, 4 + (i + f) % 3, rgb(K[i % 5])); } say = what == SC_FOCUS ? "Well done!" : "You win!"; }
    else if (what == SC_TAUGHT) { floorPet(c, 100, IDLE, f); art(c, 50, 78, colour::TODO[6], 14, 3); say = "It listened"; }
    else { floorPet(c, 100, IDLE, f); say = "Next time!"; }
    int n = Paint::width(say, 3); c.card(160 - n / 2 - 12, 4, n + 24, 30, 12, DARK, 26); c.centre(9, say, SUN, 3);
    if (what == SC_HAPPY || what == SC_FOCUS || what == SC_LOST) { snprintf(s, 24, "+%d coins", what == SC_FOCUS ? world::FOCUS_COINS : won); pill(c, 149, s, CREAM); }
    if (what == SC_HAPPY && newStar) { for (int i = 0; i < solo::LEVELS; i++) c.art(40, 104 - i * 32, colour::STAR, 9, 3, [&](int v) { Rgb q = colour::letter(v); return i < home.stars(game) ? q : mix(q, rgb(0xFFF4DC), 20); }); pill(c, 126, level < solo::LEVELS - 1 ? "Next level is open!" : "All its stars!", SUN); }
  }

  // ---- games ----
  void pips(Paint& c, int y, int n, int got) { for (int i = 0; i < n; i++) { int x = 160 - n * 9 + i * 18 + 9; c.disc(x, y, 6.4f, DARK); c.disc(x, y, 4.6f, i < got ? SUN : PANEL); } }
  void drawGuess(Paint& c, uint32_t tick) {
    char s[24]; back(c, 0x8C6AF0, 0x5C3CB0); c.oval(160, 150, 110, 20, rgb(0x4A2C98)); snprintf(s, 24, "%d/5", round + 1 > 5 ? 5 : round + 1); c.text(8, 6, s, CREAM); bool right = dirSaid == dirPet;
    int turn = step == 2 ? (dirPet ? 1 : -1) : step == 1 ? ((now_ / 120) & 1 ? 1 : -1) : 0, eyes = glancing(); pet(c, 100 + turn * (step == 2 ? 34 : 8), 26, step == 2 ? (right ? critter::HAPPY : critter::REFUSE) : eyes < 0 ? critter::IDLE : eyes ? critter::GLANCE_R : critter::GLANCE_L, eyes < 0 ? tick : 0, 3);
    c.centre(5, step ? (step == 1 ? "..." : right ? "Yes!" : "Nope!") : "Which way?", step == 2 ? (right ? GREEN : rgb(0xFF9E9E)) : CREAM, 3); if (step == 2) c.text(dirPet ? 276 : 18, 66, dirPet ? ">" : "<", SUN, 6);
    pips(c, 159, 5, wins); chip(c, 8, 150, 'A'); c.text(30, 152, "< left", CREAM); chip(c, 295, 150, 'B'); c.right(290, 152, "right >", CREAM);
  }
  // The rules in app.h think in a 144-wide world, so everything is twice the size here.
  void drawHop(Paint& c) {
    char s[24]; uint32_t ms = now_; c.fade(0, 0, 320, 142, rgb(0xFFB070), rgb(0xFFE8B8)); c.disc(248, 52, 20, rgb(0xFFF4C8)); for (int i = 0; i < 5; i++) { int x = 400 - (int)((ms / 26 + i * 97) % 480); c.triangle(x, 84 + i % 2 * 12, 52, 58 - i % 2 * 12, rgb(i & 1 ? 0xE08860 : 0xE89C70)); }
    c.rect(0, 140, 320, 30, rgb(0xD8985C)); c.rect(0, 140, 320, 3, rgb(0xB87440)); for (int i = 0; i < 7; i++) c.rect((int)(i * 54 - (int)(ms / 7) % 54), 153 + i % 2 * 7, 20, 2, rgb(0xB87440));
    int up = (int)(hy * 2); c.oval(60, 142, 24 - up / 6, 3, DARK, 10); pet(c, 20, 64 - up, hy > 0 ? critter::HAPPY : critter::IDLE, ms / 200, 2); art(c, (int)(ox * 2) - 10, 121, colour::CACTUS, 10, 2);
    snprintf(s, 24, "%d / 10", score); c.centre(6, s, DARK, 3); chip(c, 206, 149, 'B'); c.text(228, 151, "hop", DARK); snprintf(s, 24, "%d to win", solo::HOP_WIN[level]); c.text(8, 151, s, DARK);
  }
  void drawCatch(Paint& c) {
    char s[24]; c.fade(0, 0, 320, 170, rgb(0x5CB8F4), rgb(0xD0F0FF)); hills(c, 146, 0x8CCB8C, 0x6CB85C); for (int i = 0; i < 3; i++) c.card(16 + i * 100, 26, 88, 140, 12, 0xFFFF, i == lane ? 11 : 4);
    for (int i = 0; i < 2; i++) { int x = 60 + (int)fx[i] * 100, y = (int)(fy[i] * 0.85f) + 14; if (kind[i]) art(c, x - 13, y, colour::ROCK, 9, 3); else food(c, x - 18, y, (int)(fx[i] * 2 + score) % 3, 3); }
    pet(c, 20 + lane * 100, 84, critter::HAPPY, now_ / 250, 2); c.rect(0, 0, 320, 24, DARK, 22); snprintf(s, 24, "%d / 12", score); c.centre(5, s, SUN); for (int i = 0; i < 3; i++) art(c, 262 + i * 18, 5, colour::HEART, 7, 2, i < 3 - missed ? 0 : 24); chip(c, 6, 4, 'A'); c.text(26, 6, "<", CREAM); chip(c, 48, 4, 'B'); c.text(68, 6, ">", CREAM);
  }
  void drawEcho(Paint& c) {
    char s[24]; back(c, 0x2C3C8C, 0x1A2050); bool lit = now_ - t0 < 320 && songLen; c.text(8, 6, step ? "Your turn" : "Listen", SUN); snprintf(s, 24, "%d notes", songLen); c.right(312, 6, s, CREAM); snprintf(s, 24, "%d to win", solo::ECHO_WIN[level]); c.text(8, 28, s, DIM);
    pet(c, 100, 4, step ? critter::IDLE : lit ? critter::EAT : critter::IDLE, lit ? 1 : 0, 3); if (lit && !step) art(c, 224, 40 - (int)(now_ - t0) / 20, colour::NOTE, 8, 3);
    for (int i = 0; i < 3; i++) { int x = 10 + i * 102; bool on = lit && lane == i; Rgb q = rgb(buttonHue('A' + i)); c.card(x, 124, 96, 42, 12, on ? 0xFFFF : mix(q, DARK, 10)); c.card(x + 3, 127, 90, 36, 10, on ? q : mix(q, DARK, 18)); char l[2] = {(char)('A' + i), 0}; c.centre(131, l, on ? DARK : q, 4, x + 50); }
  }
  void drawStop(Paint& c, uint32_t tick) {
    char s[24]; back(c, 0x24407C, 0x141C44); for (int i = 0; i < 40; i++) c.px((i * 67) % 320, (i * 31) % 120, 0xFFFF); bool hit = onStar(); snprintf(s, 24, "%d/5", round + 1 > 5 ? 5 : round + 1); c.text(8, 6, s, CREAM);
    pet(c, 120, 24, step ? (hit ? critter::HAPPY : critter::SAD) : critter::IDLE, tick, 2); c.centre(5, step ? (hit ? "Got it!" : "Missed") : "Stop the star", step ? (hit ? GREEN : rgb(0xFF9E9E)) : SUN, 2);
    c.card(12, 108, 296, 26, 13, DARK); { int z = zone() * 22 / 10; c.rect(160 - z, 109, z * 2, 24, rgb(0x6CCB5F)); } c.rect(157, 109, 6, 24, rgb(0xC8F4B8)); int x = 160 + (int)((star() - 60) * 2.2f); art(c, x - 13, 107, colour::STAR, 9, 3);
    pips(c, 144, 5, wins); chip(c, 8, 150, 'A'); chip(c, 295, 150, 'B'); c.text(30, 152, "stop", CREAM); c.right(290, 152, "stop", CREAM);
  }
  void drawHilo(Paint& c, uint32_t tick) {
    char s[24]; back(c, 0x2F8F5E, 0x1C5C40); snprintf(s, 24, "%d/%d", round, solo::HILO_WIN[level]); c.text(8, 6, s, CREAM); c.centre(6, step ? (dirPet ? "Yes!" : "Oh no!") : "The next card is...", step ? (dirPet ? SUN : rgb(0xFFB0A0)) : CREAM);
    for (int i = 0; i < 2; i++) { int x = 24 + i * 88; c.card(x + 3, 35, 74, 104, 10, DARK, 12); c.card(x, 32, 74, 104, 10, rgb(0xFFFDF5)); char n[4]; snprintf(n, 4, "%d", i ? nextCard : card); if (i == 0 || step) { c.centre(58, n, rgb(((i ? nextCard : card) & 1) ? 0xF2505A : 0x2E1F3D), 8, x + 40); } else { c.card(x + 5, 37, 64, 94, 7, rgb(0x5C6CD8)); for (int k = 0; k < 24; k++) c.disc(x + 14 + k % 4 * 15, 47 + k / 4 * 15, 3, rgb(0x8C9CF0)); } }
    pet(c, 216, 44, step ? (dirPet ? critter::HAPPY : critter::SAD) : critter::IDLE, tick, 2); chip(c, 8, 150, 'A'); c.text(30, 152, "lower", CREAM); chip(c, 295, 150, 'B'); c.right(290, 152, "higher", CREAM);
  }
  // Three stars around x, nine pixels each times k.
  void starRow(Paint& c, int x, int y, int got, int k, bool onSun = false) { for (int i = 0; i < solo::LEVELS; i++) c.art(x + (i - 1) * 10 * k - 9 * k / 2, y, colour::STAR, 9, k, [&](int v) { Rgb q = colour::letter(v); return i < got ? q : onSun ? mix(q, rgb(0xFFD84A), 18) : mix(q, NIGHT, 25); }); }
  void water(Paint& c, int x, int y, int w, int h, uint32_t tick) { (void)tick; c.fade(x, y, w, h, rgb(0x4CB4E8), rgb(0x1C4C94)); for (int i = 0; i < w * h / 1200; i++) { int px = x + (i * 53 + (int)(now_ / 60)) % (w - 10), py = y + 6 + (i * 31) % (h - 10); c.rect(px, py, 9, 1, 0xFFFF, 12); } for (int i = 0; i < 4; i++) c.disc(x + 14 + i * (w - 24) / 4, y + h - 6 - (int)((now_ / 25 + i * 37) % (h - 12)), 2, 0xFFFF, 14); }
  void fish(Paint& c, int x, int y, int f, int k, bool known = true) {
    static const uint32_t HUE[solo::FISH + 1][3] = {{0x9CC8E8, 0xE8F4FF, 0x5C8CC0}, {0xFF9A3C, 0xFFD890, 0xF2603A}, {0x8CC860, 0xF0F0B8, 0x3F8048}, {0xF8E07C, 0xFFFFFF, 0xC09040}, {0xFFD040, 0xFFF0A0, 0xFF8A3C}, {0x9C8C80, 0xE0D0B8, 0x64584C}, {0x5CA090, 0xC0E8C8, 0x2C6860}, {0xB4B8FF, 0xFFFFFF, 0x8060D8}, {0xA0683C, 0x5A3626, 0xE0A62A}};
    c.art(x, y, FISH_ART[f], 10, k, [&](int v) { if (!known) return rgb(0x143460); return rgb(v == 'k' ? 0x24183C : v == 'w' ? 0xFFFFFF : HUE[f][v == 'b' ? 0 : v == 'l' ? 1 : 2]); });
  }
  void cake(Paint& c, int x, int y, int w) { if (w < 2) return; int r = w < 10 ? w / 2 : 5; c.card(x, y, w, 11, r, rgb(0x8C5428)); c.card(x + 1, y + 1, w - 2, 9, r > 1 ? r - 1 : 0, rgb(0xE8A858)); c.rect(x + r, y + 2, w - 2 * r, 2, rgb(0xFFD090)); c.rect(x + r, y + 7, w - 2 * r, 1, rgb(0xC07C3C)); }
  // A little picture of each game for the menu. x and y: the middle.
  void gameArt(Paint& c, int x, int y, int g, uint32_t tick) {
    switch (g) {
      case solo::GUESS: { bool r = tick & 2; pet(c, x - 40, y - 42, r ? critter::GLANCE_R : critter::GLANCE_L, 0, 2); c.text(r ? x + 26 : x - 38, y - 44, r ? ">" : "<", SUN, 3); break; }
      case solo::HOP: art(c, x - 25, y - 22, colour::CACTUS, 10, 5); break;
      case solo::CATCH: food(c, x - 34, y - 38, 0, 4); art(c, x + 2, y + 8, colour::ROCK, 9, 3); break;
      case solo::ECHO: art(c, x - 24, y - 32, colour::NOTE, 8, 8); break;
      case solo::STOP: art(c, x - 31, y - 32, colour::STAR, 9, 7); break;
      case solo::HILO: for (int i = 0; i < 2; i++) { c.card(x - 36 + i * 26, y - 32 + i * 14, 44, 56, 7, DARK); c.card(x - 34 + i * 26, y - 30 + i * 14, 40, 52, 6, rgb(0xFFFDF5)); c.centre(y - 18 + i * 14, i ? "8" : "3", rgb(i ? 0x2E1F3D : 0xF2505A), 4, x - 13 + i * 26); } break;
      case solo::FISHING: fish(c, x - 40, y - 24, solo::FISH - 7, 5); break;
      case solo::PANCAKES: for (int i = 0; i < 5; i++) cake(c, x - 32 + (i * 5) % 7, y + 22 - i * 12, 58); break;
      default: for (int i = 0; i < 2; i++) { c.card(x - 40 + i * 41, y - 24, 38, 48, 6, rgb(0xFFFDF5)); food(c, x - 39 + i * 41, y - 18, 1, 3); } break;
    }
  }
  void drawReady(Paint& c, uint32_t tick) {
    static const uint32_t HUE[solo::GAMES] = {0x8C6AF0, 0xD98848, 0x4FA3E8, 0x3C50A8, 0x34589C, 0x2F8F5E, 0x2F8FD0, 0xD07A40, 0xC05A90}; const solo::Card& g = solo::CARD[game]; char s[40]; int open = home.levels(game);
    title(c, g.name, HUE[game]); best(s); if (game == solo::FISHING) snprintf(s, 40, "%d of %d fish", home.count(home.w.fish), solo::FISH); c.right(312, 6, s, CREAM); c.centre(33, g.how[0], CREAM); c.centre(51, g.how[1], CREAM);
    for (int i = 0; i < solo::LEVELS; i++) { int x = 10 + i * 70; bool on = i == item, can = i < open; c.card(x, 74, 64, 48, 10, on ? SUN : can ? PANEL : NIGHT); snprintf(s, 40, "%d", i + 1); c.centre(79, s, on ? DARK : can ? CREAM : mix(DIM, NIGHT, 18), 3, x + 33); c.art(x + 23, 102, colour::STAR, 9, 2, [&](int v) { Rgb q = colour::letter(v); return i < home.stars(game) ? q : mix(q, on ? SUN : can ? PANEL : NIGHT, on ? 20 : 25); }); }
    gameArt(c, 266, 109, game, tick); solo::goal(s, 40, game, item); c.centre(128, s, SUN, 2, 113); foot(c, open > 1 ? "level" : nullptr, "play", "back");
  }
  void drawFishing(Paint& c, uint32_t tick) {
    using F = solo::Fishing; const F& f = solo_.fishing; char s[32]; bool caught = f.step == F::SHOW && f.end == F::CAUGHT, out = f.step == F::WAIT || f.step == F::BITE; uint32_t t = now_ - f.at;
    outside(c, 0, 0, 320, 100); hills(c, 92, 0x7CB890, 0x5CA070); bool dk = sky().dark; Rgb sea = rgb(dk ? 0x1C3C78 : 0x3CA4DC); c.fade(0, 100, 320, 70, sea, mix(sea, rgb(0x102050), 16)); for (int i = 0; i < 16; i++) { int x = (i * 53 + (int)(now_ / 80) * (i & 1 ? 1 : 2)) % 340 - 20; c.rect(x, 104 + (i * 13) % 60, 14, 1, 0xFFFF, 12); }
    for (int i = 0; i < 3; i++) { c.rect(14 + i * 44, 108, 7, 62, rgb(0x6C4428)); c.rect(14 + i * 44, 108, 2, 62, rgb(0x90603C)); } c.rect(0, 100, 122, 10, rgb(0xB07C4C)); c.rect(0, 100, 122, 2, rgb(0xD8A470)); for (int i = 1; i < 6; i++) c.rect(i * 21, 102, 1, 8, rgb(0x7C5030));
    c.oval(60, 101, 26, 3, DARK, 10); pet(c, 20, 24, caught ? critter::HAPPY : f.step == F::SHOW ? critter::SAD : critter::IDLE, tick, 2); c.line(88, 74, 158, 32, rgb(0x8C5428), 3);
    if (out) {
      bool tug = f.tugging(now_), dip = f.step == F::BITE; int fy = dip ? 134 : 122 + (tug ? 5 : 0) + (int)(2 * sinf(now_ * 0.004f)); c.line(158, 32, 222, fy, 0xFFFF);
      if (tug || dip) for (int r = 1; r < 3; r++) c.oval(222, 130, 10 + r * (dip ? 11 : 6), 2 + r * 2, 0xFFFF, 8);
      if (dip) { c.disc(222, 134, 5, rgb(0xB82B45), 14); c.card(207, 62, 30, 36, 9, SUN); c.centre(67, "!", DARK, 4, 223); } else { c.disc(222, fy, 7, DARK); c.disc(222, fy, 5.6f, 0xFFFF); c.rect(217, fy - 5, 11, 5, rgb(0xF2505A)); c.rect(221, fy - 11, 3, 5, DARK); c.oval(222, 132, 11, 3, sea, 22); }
    }
    if (caught) { int up = t < 300 ? (300 - (int)t) / 5 : 0; if (newFish) for (int i = 0; i < 10; i++) { float a = i * 0.6283f + now_ * 0.0006f; for (int r = 30; r < 62; r += 4) c.rect((int)(222 + r * cosf(a)), (int)(84 + r * sinf(a) * 0.8f), 3, 3, SUN, 14); } c.line(158, 32, 222, 58 + up, 0xFFFF); fish(c, 182, 62 + up, f.fish, 5); }
    const char* say = f.step == F::CAST ? "Cast your line" : f.step == F::WAIT ? "Wait for it..." : f.step == F::BITE ? "Pull!" : caught ? solo::FISH_NAME[f.fish] : f.end == F::EARLY ? "Too soon!" : "It got away"; pill(c, 4, say, f.step == F::BITE || caught ? SUN : CREAM);
    if (caught && (newFish || f.fish == solo::BOOT)) pill(c, 124, newFish ? "New in the book!" : "Well, it counts", newFish ? SUN : CREAM, 212);
    snprintf(s, 32, "%d/%d", f.round + 1 > solo::CASTS ? solo::CASTS : f.round + 1, solo::CASTS); c.text(8, 6, s, DARK); chip(c, 8, 149, 'B'); c.text(30, 151, f.step == F::CAST ? "cast" : "pull", CREAM); pips(c, 158, solo::CASTS, f.wins); if (f.step == F::CAST) { chip(c, 295, 149, 'C'); c.right(290, 151, "stop", CREAM); }
  }
  void drawPancakes(Paint& c, uint32_t tick) {
    using P = solo::Pancakes; const P& p = solo_.pancakes; char s[24]; c.fade(0, 0, 320, 170, rgb(0xFFE8C0), rgb(0xFFC890)); for (int y = 0; y < 146; y += 24) for (int x = (y / 24 & 1) * 24; x < 320; x += 48) c.rect(x, y, 24, 24, 0xFFFF, 8); c.rect(0, 146, 320, 24, rgb(0xA0683C)); c.rect(0, 146, 320, 3, rgb(0xC88C58));
    constexpr float K = 1.65f; int left = 112, floor = 140, n = p.score < P::SEEN - 1 ? p.score : P::SEEN - 1; if (p.score < P::SEEN) { c.oval(left + 60 * K, 143, 66, 5, rgb(0x90A0C0)); c.oval(left + 60 * K, 141, 64, 4, 0xFFFF); }
    for (int i = n; i >= 0; i--) cake(c, left + (int)(p.left[i] * K), floor - 11 - (n - i) * 11, (int)(p.wide[i] * K)); int top = floor - 11 - (n + 1) * 11; uint32_t t = now_ - p.at;
    if (!p.missed) cake(c, left + (int)(p.x * K), top - 8, (int)(p.w * K)); if (p.chipW > 0 && t < 800) cake(c, left + (int)(p.chipX * K), top + 8 + (int)(t * t / 2600), (int)(p.chipW * K));
    if (p.won() && !p.missed) { int x = left + (int)((p.left[0] + p.wide[0] / 2) * K); c.card(x - 6, top + 7, 12, 6, 2, rgb(0xFFF0A0)); }
    c.card(6, 6, 92, 52, 10, DARK, 26); snprintf(s, 24, "%d", p.score); c.centre(11, s, SUN, 4, 53); if (p.won()) strcpy(s, "won!"); else snprintf(s, 24, "%d to win", solo::PANCAKE_WIN[level]); c.centre(42, s, CREAM, 1, 53); pet(c, 12, 68, p.missed ? critter::SAD : p.perfect && t < 800 ? critter::HAPPY : critter::IDLE, tick, 2);
    if (p.perfect && t < 600 && p.score) pill(c, 6, "Perfect!", SUN, 212); chip(c, 8, 150, 'B'); c.text(30, 152, "drop", CREAM); chip(c, 295, 150, 'C'); c.right(290, 152, "stop", CREAM);
  }
  void drawPairs(Paint& c, uint32_t tick) {
    const solo::Pairs& p = solo_.pairs; char s[24]; back(c, 0x8C3C70, 0x4A2050); int h = p.rows() == 4 ? 36 : p.rows() == 3 ? 46 : 56, w = 40, y0 = 74 - p.rows() * h / 2, k = h > 40 ? 3 : 2;
    for (int i = 0; i < p.cards(); i++) {
      int x = 8 + i % 4 * 46, y = y0 + i / 4 * h; bool on = !p.onExit() && i == p.row * 4 + p.col, up = p.up(i), done = p.open >> i & 1; if (on) c.card(x - 3, y - 2, w + 6, h, 8, SUN); c.card(x, y + 1, w, h - 6, 6, up ? rgb(done ? 0xC8F0B8 : 0xFFFDF5) : rgb(0x5C6CD8));
      if (up) food(c, x + w / 2 - 6 * k, y + (h - 6) / 2 - 6 * k + 1, p.card[i], k); else for (int q = 0; q < 6; q++) c.disc(x + 10 + q % 3 * 10, y + h / 2 - 7 + q / 3 * 10, 2.4f, rgb(0x8C9CF0));
    }
    snprintf(s, 24, "%d", p.turns); c.card(200, 6, 112, 40, 10, DARK, 22); c.centre(14, s, p.turns < 4 ? rgb(0xFF9E9E) : SUN, 3, 224); c.text(246, 19, p.turns == 1 ? "turn" : "turns", CREAM); bool hit = p.showing && p.card[p.first] == p.card[p.second];
    pet(c, 216, 48, hit ? critter::HAPPY : p.showing ? critter::SAD : critter::IDLE, tick, 2); snprintf(s, 24, "%d of %d", p.found, p.pairs); c.centre(130, s, CREAM, 2, 256); foot(c, p.onExit() ? nullptr : "next", p.onExit() ? "stop playing" : "turn", p.onExit() ? "cards" : "down");
  }
};
