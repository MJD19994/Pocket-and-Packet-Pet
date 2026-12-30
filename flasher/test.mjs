// Checks the parts of the flasher that keep a saved pet safe:  node flasher/test.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { SAVE_AT, SAVE_SIZE, caution, md5, mismatch, savedPets, touchesSave } from "./board.js";

// The same MD5 as Node's, at every length around the block edges
for (const n of [0, 1, 55, 56, 57, 63, 64, 65, 119, 120, 1000, 70001]) {
  const b = Uint8Array.from({ length: n }, (_, i) => i * 31 + 7);
  assert.equal(md5(b), createHash("md5").update(b).digest("hex"), `md5 of ${n} bytes`);
}

// The files of an update stay off the save area; a merged image doesn't
assert(!touchesSave(0x0, 0x5000)); assert(!touchesSave(0x8000, 0xc00)); assert(!touchesSave(0xe000, 0x2000)); assert(!touchesSave(0x10000, 0x190000));
assert(touchesSave(0x0, 0x190000)); assert(touchesSave(0x8000, 0x1001)); assert(touchesSave(SAVE_AT, 1)); assert(touchesSave(0xdfff, 1));

// Finding saved pets: one page with the given entries, the way the chip lays it out
function page(entries, state = 0xfffffffe) {
  const p = new Uint8Array(4096).fill(0xff), v = new DataView(p.buffer); v.setUint32(0, state, true);
  entries.forEach(({ space, type, key, value = 0, deleted }, i) => {
    const at = 64 + i * 32; p.fill(0, at, at + 32); p.set([space, type, 1, 0xff], at); p.set(new TextEncoder().encode(key), at + 8); p[at + 24] = value;
    p[32 + (i >> 2)] &= ~((deleted ? 3 : 1) << i % 4 * 2);
  });
  return p;
}
const name = (key, value) => ({ space: 0, type: 1, key, value }), pet = (space, more = {}) => ({ space, type: 0x48, key: "pet", ...more });
const found = (...pages) => [...savedPets(Uint8Array.from(pages.flatMap(p => [...p])))].sort().join();
assert.equal(savedPets(new Uint8Array(SAVE_SIZE).fill(0xff)).size, 0);
assert.equal(savedPets(new Uint8Array(SAVE_SIZE)).size, 0);
assert.equal(found(page([name("packetpet", 1), pet(1)])), "packetpet");
assert.equal(found(page([name("packetpet", 1), pet(1), name("pocketpet", 2), pet(2)])), "packetpet,pocketpet");
assert.equal(found(page([name("packetpet", 1), pet(1, { key: "pet3" }), name("pocketpet", 2), pet(2, { key: "pet3" })])), "packetpet,pocketpet", "v0.4 saves under a new name");
assert.equal(found(page([name("pocketpet", 1), pet(1, { key: "world2" })])), "", "the rest of a save is not a pet");
assert.equal(found(page([pet(1)]), page([name("pocketpet", 1)])), "pocketpet", "the name may sit on another page");
assert.equal(found(page([name("packetpet", 1), pet(1, { deleted: true })])), "", "a deleted save is not a save");
assert.equal(found(page([name("packetpet", 1), name("other", 2), pet(2)])), "", "another program's save is not a pet");
assert.equal(found(page([name("packetpet", 1), pet(1)], 0xffffffff)), "", "an unused page is skipped");

// The wrong board is refused, whatever the pet
const tdisplay = { name: "Packet Pet", board: "LilyGO T-Display-S3", chip: "ESP32-S3", flashMB: 16 }, lite = { name: "Lite", board: "XIAO ESP32C3", chip: "ESP32-C3", flashMB: 4 };
assert.equal(mismatch(tdisplay, { chip: "ESP32-S3", flashMB: 16, psram: true }), "");
assert.equal(mismatch(lite, { chip: "ESP32-C3", flashMB: 4, psram: false }), "");
assert(mismatch(tdisplay, { chip: "ESP32-C3", flashMB: 16 })); assert(mismatch(tdisplay, { chip: "ESP32-S3", flashMB: 8, psram: true }));
assert(mismatch(tdisplay, { chip: "ESP32-S3", flashMB: 0, psram: true })); assert(mismatch(lite, { chip: "ESP32-S3", flashMB: 16 }));
assert(caution(tdisplay, { psram: false })); assert.equal(caution(tdisplay, { psram: true }), ""); assert.equal(caution(lite, { psram: false }), "");
console.log("Flasher checks passed");
