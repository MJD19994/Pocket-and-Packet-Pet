// ============================================================================
//  colour_art.h - the colours: every creature's coat, clothes, food, icons.
//  The creatures' shapes come from critter.h, the same as the black and white
//  build; here they get colours, shading and rosy cheeks.
// ============================================================================
#pragma once
#include "colour_canvas.h"
#include "critter.h"

namespace colour {

// ---- letters used in the little pictures below --------------------------------
inline Rgb letter(int c) {
  switch (c) {
    case 'k': return rgb(0x2E1F3D); case 'w': return rgb(0xFFFFFF); case 'c': return rgb(0xFFF0CF); case 's': return rgb(0xC3C9D6); case 'S': return rgb(0x7F879C);
    case 'r': return rgb(0xF2505A); case 'R': return rgb(0xB82B45); case 'p': return rgb(0xFF9EB8); case 'P': return rgb(0xE0608C); case 'o': return rgb(0xFF9A3C); case 'O': return rgb(0xD96A1E);
    case 'y': return rgb(0xFFD84A); case 'Y': return rgb(0xE0A62A); case 'g': return rgb(0x6CCB5F); case 'G': return rgb(0x2F8F4E); case 'b': return rgb(0x5FB8FF); case 'B': return rgb(0x2F6FCC);
    case 'v': return rgb(0xB48CFF); case 'u': return rgb(0x7450C8); case 't': return rgb(0xE8B878); case 'T': return rgb(0xA0683C);
    default: return rgb(0xFF00FF);
  }
}

// ---- food, 12 x 12, in the order of world::FOODS, then the free meal and sweet ----
constexpr int MEAL = 8, SWEET = 9, FOODS = 10;
static const char* const FOOD[FOODS][12] = {
{"......GG....","....GG.gg...","...G...g....","..kGk..kgk..",".krrrkkvvvk.","krwrrkkvwvvk","krrrrkkvvvvk","krrrRkkvvvuk",".kRRk..kuuk.","..kk....kk..","............","............"},
{"........g.g.","......g.gG..",".......gGgg.","......kkGG..",".....kook...","....kooOk...","...kookOk...","..kokooOk...","..kooOOk....",".kooOkk.....",".kOkk.......","..k........."},
{".....GG.....","......G.....","...kkkGkkk..","..koookoook.",".kowokookook","koookoookOok","koookoookOok","koookoookOOk","koookoookOOk",".kooOkoOkOk.","..kkkkkkkk..","............"},
{"........T.T.",".......T.T..","......T.T...","..yyyyTyTy..",".ywyyrryygy.","kkkkkkkkkkkk","kbbbbbbbbbBk","kbwbbbbbbbBk",".kbbbbbbbBk.","..kbbbbbBk..","...kkkkkk...","............"},
{"............",".......kkk..",".....kkyyyk.","...kkyyyyyyk",".kkyyyyYyyyk","kkkkkkkkkkkk","kyyyyyyyyyYk","kyYYyyyyYyYk","kyYYyyyyyyYk","kyyyyyYYyyYk","kkkkkkkkkkkk","............"},
{"............","...kkkkkk...","..kooooook..",".kowooowook.",".kooOoooOok.","kkkkkkkkkkkk","kwwwwGGwwwwk","kwwwwGGwwwsk","kwswwGGwwwsk",".ksssGGsssk.","..kkkkkkkk..","............"},
{".....r......",".....y......","....kwk.....","..kkkwkkkk..",".kppppppppk.","kpwpppppppPk","kppwppwppwPk","kwwwwwwwwwwk","kttttttttttk","krrrrrrrrrRk","kttttttttTTk",".kkkkkkkkkk."},
{"......G.....",".....GGg....","...kkkkkk...","..kgGggGgk..",".kgGgyygGgk.","kgGgyyyygGgk","kgGyyyyyyGgk","kgGgyyyygGGk",".kgGyggyGGk.","..kgGggGGk..","...kkkkkk...","............"},
{"....w..w....","...w..w.....","....w..w....","..cwccccwc..",".cwccwccccs.","kkkkkkkkkkkk","krrrrrrrrrRk","krwrrrrrrrRk",".krrrrrrrRk.","..krrrrrRk..","...kkkkkk...","............"},
{"...kkkkk....","..kpppppk...",".kpwwwwppk..","kppwpppwppk.","kpwppwpwpPk.","kpwpwwpwpPk.","kppwpppppPk.",".kppwwwpPk..","..kpppPPk...","...kkskk....",".....s......",".....s......"}};

// ---- the eight things to do, 16 x 14 -------------------------------------------
static const char* const TODO[8][14] = {
{"................",".....w...w......","......w...w.....",".....w...w......","....oooyyooo....","..kooyyooyyook..",".kkkkkkkkkkkkkk.",".krrrrrrrrrrrRk.",".krwrrrrrrrrrRk.","..krrrrrrrrrRk..","...krrrrrrrRk...","....kkRRRRkk....",".....kkkkkk.....","................"},
{"......kkkk......","....kkyyyykk....","...kyywyyyyyk...","...kywyyyyyyk...","...kyyyyyyyyk...","...kyyyooyyYk...","....kyyooyYk....",".....kyooYk.....",".....kkkkkk.....",".....kssssk.....",".....kSSSSk.....",".....kssssk.....","......kkkk......","................"},
{"................","...kkkkkkkkkk...","..kvvvvvvvvvvk..",".kvvwvvvvvyvvvk.",".kvwwwvvvrvgvvk.",".kvvwvvvvvbvvvk.",".kvvvvvvvvvvvuk.",".kvvukkkkkkuvuk.",".kvuk......kuuk.",".kuk........kuk.","..k..........k..","................","................","................"},
{"................",".....kkkkkk.....",".....k....k.....",".kkkkkkkkkkkkkk.",".kwwwwwrrwwwwwk.",".kwwwwwrrwwwwwk.",".kwwwrrrrrrwwsk.",".kwwwrrrrrrwwsk.",".kwwwwwrrwwwwsk.",".kwwwwwrrwwwwsk.",".ksssssssssssSk.",".kkkkkkkkkkkkkk.","................","................"},
{"............kk..","...........kTk..","..........kTk...",".........kTk....","........kTk.....","......kkTk......",".....krrk.......","....kyrrk...b...","...kyyyyk..bwb..","..kyYyyyk...b...",".kyyYyYyk.......",".kyYyyYyk.b.....","..kkkkkk........","................"},
{"................","...kkk....kkk...","..krrrk..krrrk..",".krwwrrkkrrrrrk.",".krwrrrrrrrrrRk.",".krrrrrrrrrrrRk.","..krrrrrrrrrRk..","...krrrrrrrRk...","....krrrrrRk....",".....krrrRk.....","......krRk......",".......kk.......","................","................"},
{"................","..kkkkk..kkkkk..",".kwwwwwkkwwwwwk.","kbwssswkkwssswbk","kbwwwwwkkwwwwwbk","kbwssswkkwssswbk","kbwwwwwkkwwwwwbk","kbwssswkkwssswbk","kbwwwwwkkwwwwwbk","kbbbbbbkkbbbbbbk",".kkkkkkkkkkkkkk.","................","................","................"},
{"................","..kkkkkk........",".kppppppk.kkkk..","kppppppppkggggk.","kpkpppkppkggggGk","kpkpppkpkgkggkGk","kppppppPkgkggkGk","kppkkkpPkggggggk",".kppppPk.kgkkgGk","..kkkkk..kgggGk.","..........kkkk..","................","................","................"}};

// ---- bits and pieces -------------------------------------------------------------
static const char* const POOP[9] = {".....k......","....kTk.....","...kTTTk....","..kTtTTTk...","..kkTTTkkk..",".kTtTTTTTTk.","kTtTTTTTTTTk","kTTTTTTTTTTk",".kkkkkkkkkk."};
static const char* const GERM[9] = {"..g..g..g..","...gkkkg...",".gkgggggkg.","..kgkgkgk..","gkggggggGkg","..kgkkkGk..",".gkggGGGkg.","...gkkkg...","..g..g..g.."};
static const char* const BELL[9] = {"....k....","...kyk...","..kywyk..","..kywyk..",".kyyyyYk.",".kyyyyYk.","kyyyyyYYk","kkkkkkkkk","...kYk..."};
static const char* const COIN[7] = {"..kkk..",".kyyyk.","kywyyYk","kywyyYk","kyyyyYk",".kyYYk.","..kkk.."};
static const char* const DROP[8] = {"...k...","..kbk..","..kbk..",".kbbbk.","kbwbbBk","kbbbbBk",".kbBBk.","..kkk.."};
static const char* const STAR[9] = {"....k....","...kyk...","...kyk...","kkkyyykkk",".kywyyYk.","..kyyYk..",".kyyyYYk.",".kyk.kYk.",".kk...kk."};
static const char* const HEART[7] = {".kk.kk.","krrkrrk","krwrrRk","krrrrRk",".krrRk.","..kRk..","...k..."};
static const char* const NOTE[8] = {"...kkkk","...kvvk","...kkkk","...k..k","...k..k",".kkk.kk","kvvkkvk",".kk..k."};
static const char* const ROCK[9] = {"...kkkk..","..ksssSk.",".kswssSSk","kssssssSk","kssSsssSk","ksssssSSk","kSssSSSSk",".kSSSSSk.","..kkkkk.."};
static const char* const CACTUS[10] = {"...kkk....","...kgk.kk.","kk.kgkkgk.","kgkkgkkgk.","kgkkggggk.","kgggGkkk..",".kkgGk....","...kGk....","...kGk....","...kGk...."};

// ---- creatures --------------------------------------------------------------------
struct Dye { uint32_t body, accent; };
inline Dye dyeOf(uint8_t f) {
  static const Dye D[critter::FORM_COUNT] = {
    {0xFFF1D2, 0xFF9E80}, {0xFFB9CC, 0xE96A92}, {0xFFD48C, 0xE8963C}, {0xC4EC96, 0x3FA850}, {0xEBC08E, 0xA8703C},                                    // egg, Blip, Nubbin, Sprout, Scruff
    {0xCFF2AC, 0x36A255}, {0xFFE9D6, 0xF08FA8}, {0xB4D0F2, 0x6A90D0}, {0xF79068, 0xC03F34},                                                         // Fernling, Lopper, Tusker, Grumble
    {0xFFDD55, 0xFF8E24}, {0xDDE59A, 0x64963C}, {0xE2C8FF, 0xA067DE}, {0x8F86CC, 0x4B447E},                                                         // Pipwing, Mossback, Kittle, Sootle
    {0xD9A066, 0xF2D24B}, {0x9CE8FF, 0x3C8CE0}, {0x9CE8FF, 0x3C8CE0}, {0x9CE8FF, 0x3C8CE0}, {0x9CE8FF, 0x3C7DEB}, {0xA8F0C0, 0x2FA36B}, {0xFFD9A0, 0x8C5AD0}, // the Packet Pets, for visits
    {0xC8D8F0, 0x5468A8}, {0xB8E8A0, 0x4F7F3A}, {0xE8C8FF, 0x7A48C8}, {0xFFA0C0, 0x40E0D0},
    {0x8FA0DC, 0x3E4C96}, {0xE8E08C, 0x9A7440}, {0xFFD9EC, 0xC070C0}, {0xE8A090, 0x7C5C98}};                                                        // Duskbud, Nestback, Loppet, Rumblehorn
  return D[f < critter::FORM_COUNT ? f : 0];
}
enum Part : uint8_t { NIL, INK, BODY, SHADE, LIGHT, ACCENT, ACCENT2, WHITE, BLUSH, HAT_A, HAT_W, PARTS };
struct Suit { uint8_t p[critter::N][critter::N]; Rgb c[PARTS]; };

inline void dress(Suit& s, uint8_t form, const critter::Look& k) {
  Dye d = dyeOf(form); Rgb body = rgb(d.body), acc = rgb(d.accent);
  if (critter::hasGenes(form)) {                                        // brothers and sisters are not quite the same colour
    static const uint32_t HB[critter::HUES] = {0, 0xFF9CB8, 0x8CCBFF, 0x8CE8C0, 0xFFD45C, 0xC0A0FF, 0x8C88A8}, HC[critter::HUES] = {0, 0xD84878, 0x2F78D0, 0x209070, 0xD88820, 0x7040C8, 0x3C3858};
    if (k.g.hue && k.g.hue < critter::HUES) { body = rgb(HB[k.g.hue]); acc = rgb(HC[k.g.hue]); }
    static const uint32_t TINT[5] = {0, 0xFFC0D8, 0xFFE880, 0xA0E0FF, 0xFFFFFF}; int t = (k.g.cheek * 3 + k.g.brow * 2 + k.g.tail) % 5;
    if (t) body = mix(body, rgb(TINT[t]), 9);
    if (k.g.coat == critter::COATS - 1) acc = rgb(0xFFC928);           // the rare starry coat is gold
  }
  Rgb dark = rgb(0x24163A);
  s.c[NIL] = 0; s.c[INK] = mix(acc, dark, 26); s.c[BODY] = body; s.c[SHADE] = mix(body, acc, 9); s.c[LIGHT] = mix(body, 0xFFFF, 16); s.c[ACCENT] = acc; s.c[ACCENT2] = mix(acc, dark, 8);
  s.c[WHITE] = rgb(0xFFFDF5); s.c[BLUSH] = mix(body, rgb(0xFF6F8E), 18);
  static const uint32_t HA[critter::HAT_COUNT] = {0, 0xF2505A, 0xFF7EB6, 0x2FA8A0, 0xE0484E, 0xF2505A, 0xFFC928, 0x5A48C8, 0}, HW[critter::HAT_COUNT] = {0, 0xFFB0B8, 0xFFE34F, 0xF6FBFF, 0xF7DC86, 0xFFCB3A, 0xFF9CC4, 0xFFE34F, 0};
  int h = k.hat < critter::HAT_COUNT ? k.hat : 0; s.c[HAT_A] = rgb(HA[h]); s.c[HAT_W] = rgb(HW[h]);
}
inline void shadeIn(uint8_t (&p)[critter::N][critter::N]) {             // light from the top left
  auto out = [&](int x, int y) { return x < 0 || y < 0 || x >= critter::N || y >= critter::N || p[y][x] == NIL; };
  for (int y = 0; y < critter::N; y++) for (int x = 0; x < critter::N; x++) {
    uint8_t& v = p[y][x]; if (v != BODY && v != ACCENT) continue;
    bool low = out(x + 2, y + 2) || out(x + 3, y + 1) || out(x + 1, y + 3), high = out(x - 2, y - 3) && !out(x - 2, y - 1);
    if (low) v = v == BODY ? SHADE : ACCENT2; else if (high && v == BODY) v = LIGHT;
  }
}
// The last few are kept: working them out takes longer than drawing them.
inline const Suit& suit(uint8_t form, critter::Mood m, int frame, const critter::Look& k) {
  struct Slot { Suit s; uint64_t key = ~0ull; }; static Slot slot[8]; static uint8_t next = 0; frame &= 3;
  uint64_t key = critter::lookKey(form, m, frame, k);
  for (Slot& s : slot) if (s.key == key) return s.s;
  Slot& s = slot[next++ & 7]; s.key = key; dress(s.s, form, k);
  static critter::Grid g, h; g = critter::Grid(); h = critter::Grid(); critter::Look bare = k; bare.hat = 0; critter::draw(g, form, m, frame, bare);
  static const uint8_t PART[5] = {NIL, INK, BODY, ACCENT, WHITE};
  for (int y = 0; y < critter::N; y++) for (int x = 0; x < critter::N; x++) s.s.p[y][x] = PART[g.p[y][x]];
  shadeIn(s.s.p);
  int bob = m == critter::SLEEP ? 0 : frame & 1, e = critter::eyeRow(form) + bob;
  if (critter::headTop(form) && (m == critter::HAPPY || m == critter::EAT || k.g.cheek == 1)) for (int q = -1; q <= 1; q += 2) for (int j = 2; j < 4; j++) for (int i = 2; i < 5; i++) {
    int x = 20 + q * (critter::eyeGap(form) + i), y = e + j; if (x < 0 || x >= critter::N || y >= critter::N) continue;
    uint8_t& v = s.s.p[y][x]; if (v == BODY || v == SHADE || v == LIGHT || (k.g.cheek == 1 && v == ACCENT)) v = BLUSH;
  }
  critter::hat(h, k.hat, form, bob);
  static const uint8_t WORN[5] = {NIL, INK, HAT_A, HAT_A, HAT_W};
  for (int y = 0; y < critter::N; y++) for (int x = 0; x < critter::N; x++) if (h.p[y][x]) s.s.p[y][x] = WORN[h.p[y][x]];
  return s.s;
}
inline void paint(Paint& c, int x, int y, const Suit& s, int k, int dark = 0) {
  Rgb ink[PARTS]; for (int i = 0; i < PARTS; i++) ink[i] = dark ? mix(s.c[i], rgb(0x101848), dark) : s.c[i];
  c.enlarge(x, y, critter::N, critter::N, k, [&](int i, int j) -> int { return s.p[j][i]; }, [&](int v) { return ink[v]; });
}
inline void creature(Paint& c, int x, int y, uint8_t form, critter::Mood m, int frame, const critter::Look& l, int k = 3, int dark = 0) { paint(c, x, y, suit(form, m, frame, l), k, dark); }

// A visitor arrives as a one-bit picture. Its chequered parts were its second colour, and what is shut in by the outline is body.
inline void visitor(Suit& s, const uint8_t* pic, const char* name) {
  constexpr int N = critter::N; uint8_t form = critter::EGG;
  for (int f = 0; f < critter::FORM_COUNT; f++) if (!strcmp(critter::name(f), name)) form = f;
  dress(s, form, critter::Look());
  auto ink = [&](int x, int y) { return x >= 0 && y >= 0 && x < N && y < N && critter::portraitBit(pic, x, y); };
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
    int side = ink(x - 1, y) + ink(x + 1, y) + ink(x, y - 1) + ink(x, y + 1), corner = ink(x - 1, y - 1) + ink(x + 1, y - 1) + ink(x - 1, y + 1) + ink(x + 1, y + 1); bool on = ink(x, y);
    s.p[y][x] = on ? (side == 0 && corner >= 2 ? ACCENT : INK) : (side >= 3 && ((x + y) & 1) == 0 && corner <= 2 ? ACCENT : BODY);
  }
  static uint16_t todo[N * N * 2]; int n = 0;                           // empty the outside, starting from the edge
  auto push = [&](int x, int y) { if (x >= 0 && y >= 0 && x < N && y < N && s.p[y][x] == BODY) { s.p[y][x] = NIL; todo[n++] = y * N + x; } };
  for (int i = 0; i < N; i++) { push(i, 0); push(0, i); push(N - 1, i); push(i, N - 1); }
  while (n) { int q = todo[--n], x = q % N, y = q / N; push(x - 1, y); push(x + 1, y); push(x, y - 1); push(x, y + 1); }
  shadeIn(s.p);
}
}  // namespace colour
