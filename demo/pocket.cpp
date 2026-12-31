// pocket.cpp - the colour Pocket Pet for the browser. Everything but the visitor is the real firmware.
#include "colour_app.h"
#include "web.h"

static ColourApp app; static Paint canvas; static uint32_t minuteAt = 60000, visitAt = 0; static int year_, month_, day_;

static void newEgg() { app.home.fresh(dice()); app.begin(false, true, dice()); app.setTime(year_, month_, day_, 10 * 60); app.dirty = false; }
static void visitor() {
  static const uint8_t WHO[] = {critter::KITTLE, critter::LOPPER, critter::PIPWING, critter::MOSSBACK}; int i = dice() % 4; visit::Hello h; memset(&h, 0, sizeof h);
  critter::Look k; k.g = {(uint8_t)(dice() % 6), (uint8_t)(dice() % 5), 2, 1}; critter::Grid g; critter::draw(g, WHO[i], critter::HAPPY, 0, k); critter::toPortrait(g, h.pic);
  strcpy(h.name, critter::name(WHO[i])); h.form = WHO[i]; memcpy(&h.g, &k.g, sizeof k.g); h.court = 1; h.gift = dice() % 8; visit::seal(h);
  visit::Hello heard; if (visit::open((const uint8_t*)&h, sizeof h, heard)) app.met(heard);
}
static void step(Keys k) {
  while ((int32_t)(now - minuteAt) >= 0) { minuteAt += 60000; app.minute(); }
  app.update(k, now);
  if (!app.wantVisit) visitAt = 0; else if (!visitAt) { visitAt = now + 3500; visit::Hello mine; app.portrait(mine); } else if ((int32_t)(now - visitAt) >= 0) visitor();
}

PAGE void start(int year, int month, int day) { year_ = year; month_ = month; day_ = day; newEgg(); }
PAGE uint32_t* frame(int ms) {
  now += ms < 0 ? 0 : ms > 250 ? 250 : ms; Keys k; k.a = pressed[0]; k.b = pressed[1]; k.c = pressed[2]; memset(pressed, 0, sizeof pressed);
  step(k); app.draw(canvas, now / 500); for (int i = 0; i < 320 * 170; i++) picture[0][i] = rgba(canvas.b[0][i]);
  return picture[0];
}
PAGE const char* screen() {
  if (app.mode == App::MAIN) { if (app.core.p.stage == pet::S_EGG) return "EGG"; switch (app.core.call()) { case pet::HUNGRY: return "HUNGRY"; case pet::BORED: return "BORED"; case pet::ILL: return "ILL"; case pet::LIGHT: return "LIGHT"; case pet::FUSS: return "FUSS"; default: return app.core.p.asleep ? "ASLEEP" : "MAIN"; } }
  if (app.mode == App::GAMES) return "GAMES";
  if (app.mode == App::READY) return "READY";
  if (app.mode >= App::GUESS && app.mode <= App::PAIRS) return solo::CARD[app.mode - App::GUESS].name;
  return app.mode == App::VISIT ? "VISIT" : app.mode == App::LEFT_HOME ? "LEFT_HOME" : app.mode == App::SET_CLOCK || app.mode == App::SET_DATE ? "CLOCK" : "OTHER";
}
PAGE const char* petName() { return critter::name(app.core.p.form); }
PAGE int hasMate() { return app.core.p.hasMate; }     // for test.mjs
// The same notes that common.h plays: pitch, length, pitch, length, 0
PAGE const uint16_t* tune() {
  static const uint16_t CLICK[] = {2400, 15, 0}, OKAY[] = {2000, 60, 2700, 90, 0}, NO[] = {1200, 120, 900, 160, 0}, CALL[] = {2700, 90, 2700, 90, 2700, 90, 0}, WIN[] = {2100, 80, 2400, 80, 2700, 80, 3200, 180, 0}, LOSE[] = {2000, 120, 1700, 120, 1400, 200, 0},
    GROW[] = {1600, 90, 2000, 90, 2400, 90, 2000, 90, 3200, 220, 0}, BYE[] = {2400, 200, 2000, 200, 1600, 200, 2000, 350, 0}, ALARM[] = {2700, 120, 3200, 120, 2700, 120, 3200, 120, 0}, DO[] = {2093, 260, 0}, MI[] = {2637, 260, 0}, SO[] = {3136, 260, 0};
  App::Tune t = app.tune; app.tune = App::T_NONE; if (!app.core.p.sound && t != App::T_ALARM) return nullptr;
  switch (t) { case App::T_CLICK: return CLICK; case App::T_OK: return OKAY; case App::T_NO: return NO; case App::T_CALL: return CALL; case App::T_WIN: return WIN; case App::T_LOSE: return LOSE; case App::T_GROW: return GROW; case App::T_BYE: return BYE; case App::T_ALARM: return ALARM; case App::T_DO: return DO; case App::T_MI: return MI; case App::T_SO: return SO; default: return nullptr; }
}
PAGE int skip(int minutes) {                     // stops when the pet needs you, grows or leaves, so you do not miss it
  app.leftAlone(); int n = 0;
  while (n < minutes) { pet::Call before = app.core.call(); uint8_t form = app.core.p.form; now += 60000; n++; step(Keys()); if ((app.core.call() != before && app.core.call() != pet::NONE) || app.core.p.form != form || !app.core.alive()) break; }
  return n;
}
// 0 = a new egg, 1 = child, 2 = teen, 3 to 10 = one of the eight adults
PAGE void meetPet(int age) {
  if (age < 0 || age > 2 + critter::ADULTS) return;
  app.core.p = {}; app.mode = App::MAIN; app.wantVisit = false; newEgg(); if (!age) return;
  pet::Pet& p = app.core.p; p.stage = age == 1 ? pet::S_CHILD : age == 2 ? pet::S_TEEN : pet::S_ADULT; p.form = age == 1 ? critter::NUBBIN : age == 2 ? critter::SPROUT : critter::adult(age - 3);
  p.age = (age == 1 ? 1 : age == 2 ? 3 : 6) * 1440; p.hunger = 3; p.happy = 3; p.manners = 2; p.weight = 20 + age; world::World& w = app.home.w; w.coins = 120; w.pantry[0] = 3; w.pantry[3] = 2; w.pantry[6] = 1; w.badges = 1u << world::B_HATCH | (age > 2 ? 1u << world::B_ADULT : 0);
  if (age > 2) { w.rooms |= 1 << world::WINDOW | 1 << world::FOREST; w.room = age & 1 ? world::FOREST : world::WINDOW; w.hats |= 1 << critter::BOW | 1 << critter::BEANIE; w.seen |= 1 << (age - 3); }
  app.begin(true, true, 0);
}
struct Save { uint32_t size; pet::Pet pet; world::World world; };
struct OldSave { uint32_t size; pet::PetV2 pet; world::WorldV1 world; };        // kept by a browser that saw v0.3
static Save box;
PAGE Save* saved() { return &box; }
PAGE int saveSize() { return sizeof box; }
PAGE int wantsSaving() { bool d = app.dirty; app.dirty = false; return d; }
PAGE void save() { memset(&box, 0, sizeof box); box.size = sizeof box; box.pet = app.core.p; box.pet.sum = pet::checksum(box.pet); box.world = app.home.w; box.world.sum = world::checksum(box.world); }
PAGE int restore() {
  if (box.size == sizeof(OldSave)) { OldSave o; memcpy(&o, &box, sizeof o); if (!pet::read(&o.pet, sizeof o.pet, box.pet) || !world::read(&o.world, sizeof o.world, box.world)) return 0; }
  else if (box.size != sizeof box || !pet::valid(box.pet) || !world::valid(box.world)) return 0;
  app.core.p = box.pet; app.home.w = box.world; app.begin(true, true, 0); app.mode = App::MAIN; return 1; }
