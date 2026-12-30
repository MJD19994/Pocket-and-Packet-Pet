// board.js - what the flasher knows about the inside of a board: where things sit in flash, and how to spot a saved pet.
// Nothing in here touches the page, so test.mjs can check it without a browser.

// Every pet uses this layout. The save area sits between the partition table and the boot choice, and an update skips it.
export const SAVE_AT = 0x9000, SAVE_SIZE = 0x5000, APP_AT = 0x10000;

// Refuses any file that would write into the save area. Flash is erased in blocks of 4 KB, so whole blocks count.
export function touchesSave(address, size) {
  const start = address & ~0xfff, end = (address + size + 0xfff) & ~0xfff;
  return start < SAVE_AT + SAVE_SIZE && end > SAVE_AT;
}

// Reads the board's save area (Espressif's NVS format) and returns which pets have a save there.
export function savedPets(area) {
  const spaces = new Map(), pets = new Set(), entries = [];
  for (let page = 0; page + 4096 <= area.length; page += 4096) {
    const state = area[page + 3] << 24 | area[page + 2] << 16 | area[page + 1] << 8 | area[page];
    if (state !== -2 && state !== -4 && state !== -8) continue;             // active, full, or being emptied
    for (let i = 0; i < 126;) {
      const used = area[page + 32 + (i >> 2)] >> (i % 4 * 2) & 3, at = page + 64 + i * 32;
      if (used !== 2) { i++; continue; }                                    // empty or deleted
      const e = { space: area[at], type: area[at + 1], span: area[at + 2], key: text(area, at + 8, 16), value: area[at + 24] };
      if (e.space === 0 && e.type === 1) spaces.set(e.value, e.key); else entries.push(e);
      i += Math.max(1, e.span);
    }
  }
  for (const e of entries) if ((e.key === "pet" || e.key === "pet3") && ["packetpet", "pocketpet"].includes(spaces.get(e.space))) pets.add(spaces.get(e.space));
  return pets;
}
function text(b, at, most) { let s = ""; for (let i = 0; i < most && b[at + i]; i++) s += String.fromCharCode(b[at + i]); return s; }

// MD5, because that is what the chip can work out about its own flash.
const K = Array.from({ length: 64 }, (_, i) => Math.floor(Math.abs(Math.sin(i + 1)) * 2 ** 32) >>> 0);
const R = [7, 12, 17, 22, 5, 9, 14, 20, 4, 11, 16, 23, 6, 10, 15, 21];
export function md5(bytes) {
  const size = (bytes.length + 8 >> 6) + 1 << 6, b = new Uint8Array(size), v = new DataView(b.buffer);
  b.set(bytes); b[bytes.length] = 0x80;
  v.setUint32(size - 8, bytes.length * 8 >>> 0, true); v.setUint32(size - 4, Math.floor(bytes.length / 2 ** 29), true);
  const h = [0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476], m = new Uint32Array(16);
  for (let at = 0; at < size; at += 64) {
    for (let i = 0; i < 16; i++) m[i] = v.getUint32(at + i * 4, true);
    let [a, x, y, z] = h;
    for (let i = 0; i < 64; i++) {
      const r = i >> 4;
      const f = r === 0 ? x & y | ~x & z : r === 1 ? z & x | ~z & y : r === 2 ? x ^ y ^ z : y ^ (x | ~z);
      const g = r === 0 ? i : r === 1 ? (5 * i + 1) % 16 : r === 2 ? (3 * i + 5) % 16 : 7 * i % 16;
      const t = a + f + K[i] + m[g] | 0, n = R[r * 4 + i % 4];
      a = z; z = y; y = x; x = x + (t << n | t >>> 32 - n) | 0;
    }
    h[0] = h[0] + a | 0; h[1] = h[1] + x | 0; h[2] = h[2] + y | 0; h[3] = h[3] + z | 0;
  }
  return h.map(n => [0, 8, 16, 24].map(s => (n >>> s & 255).toString(16).padStart(2, "0")).join("")).join("");
}

// Why this board can't take this pet, or an empty string if it can.
export function mismatch(build, board) {
  if (board.chip !== build.chip) return `This board has an ${board.chip} chip. ${build.name} needs ${build.board}, which has an ${build.chip}.`;
  if (!board.flashMB) return "The page could not read how much storage this board has, so it did not go on. Unplug the board, plug it in and try again.";
  if (board.flashMB < build.flashMB) return `This board has ${board.flashMB} MB of storage. ${build.name} needs ${build.board}, which has ${build.flashMB} MB, so this is a different board.`;
  return "";
}

// Worth a warning, but not a reason to stop: an early chip may simply not say that it has the memory.
export function caution(build, board) {
  return build.chip === "ESP32-S3" && !board.psram ? `This board did not report any extra memory (PSRAM), and ${build.name} needs 8 MB of it. Check that it really is a ${build.board}.` : "";
}
