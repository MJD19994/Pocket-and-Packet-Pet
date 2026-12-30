// gear.h - the real radio jobs behind the Gear interface (ESP32 only)
#pragma once
#include "app.h"
Gear& theGear();
void gearBegin(App* app);          // once, from setup()
void gearLoop(uint32_t now);       // often, from loop()
void gearKeep();                    // this version works, so an update that is on trial may stay
