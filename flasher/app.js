// app.js - the flasher page: pick a pet, connect the board, then install or update.
// An update never writes to the part of the board where the pet is saved, and the page checks that part before and after.
import { SAVE_AT, SAVE_SIZE, APP_AT, touchesSave, savedPets, md5, mismatch, caution } from "./board.js";

const packed = globalThis.PET_FLASHER;                                      // set only in the one-file version, which carries everything inside
const $ = id => document.getElementById(id);
const el = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
const wait = ms => new Promise(r => setTimeout(r, ms));

let data, build, esp, link, board, busy = false;

// ---- the log people can copy into a bug report ----
const log = line => { $("log").textContent += line + "\n"; };
const terminal = { clean() {}, writeLine: log, write: s => { $("log").textContent += s; } };

// ---- files ----
async function fetchFile(path) {
  if (packed) return Uint8Array.from(atob(packed.files[path]), c => c.charCodeAt(0));
  const r = await fetch(path, { cache: "no-cache" });
  if (!r.ok) throw new Error(`Could not download ${path} (${r.status}).`);
  return new Uint8Array(await r.arrayBuffer());
}
async function firmware(b) {
  return Promise.all(b.files.map(async f => {
    const bytes = await fetchFile(f.path);
    if (bytes.length !== f.size || md5(bytes) !== f.md5) throw new Error("The firmware did not download properly. Reload the page and try again.");
    if (touchesSave(f.address, bytes.length)) throw new Error(`${f.path} would overwrite the saved pet, so nothing was installed.`);
    return { data: bytes, address: f.address };
  }));
}

// ---- step 1: pick ----
function cards() {
  for (const b of data.builds) {
    const pick = el("button", { type: "button", className: `card ${b.color}${b.extra ? " extra" : ""}`, onclick: () => choose(b) });
    pick.setAttribute("aria-pressed", "false"); pick.dataset.id = b.id;
    if (b.picture) pick.append(el("span", { className: "screen" }, el("img", { src: packed ? packed.pictures[b.picture] : b.picture, alt: "" })));
    pick.append(el("strong", { textContent: b.name }), el("span", { className: "for", textContent: b.for }),
      el("span", { className: "needs", textContent: b.board }));
    if (b.state) pick.append(el("span", { className: "state" + (b.tested ? " ok" : ""), textContent: b.state }));
    $(b.extra ? "extras" : "cards").append(pick);
  }
}
async function choose(b) {
  if (busy) return;
  build = b;
  for (const c of document.querySelectorAll(".card")) c.setAttribute("aria-pressed", String(c.dataset.id === b.id));
  $("which").textContent = b.board;
  $("connect").disabled = false; $("connect").textContent = "Connect the board";
  if (link) review(); else show("connect-step");
}

// ---- step 2: connect ----
async function connect() {
  if (busy || !build) return;
  let port;
  try { port = await navigator.serial.requestPort(build.anyPort ? {} : { filters: [{ usbVendorId: 0x303a }] }); }
  catch (e) {
    if (e.name === "NotFoundError") return say("connect-note", "No board was picked. If yours was not in the list, open “The board does not answer, or is not in the list” below.", "warn");
    return say("connect-note", `The browser would not open the list of boards: ${e.message}`, "bad");
  }
  work(true); say("connect-note", "Talking to the board…");
  try {
    const { ESPLoader, Transport } = await library();
    const native = port.getInfo().usbProductId === 0x1001;                  // the chip's own USB, where speed settings mean nothing
    link = new Transport(port, false);
    esp = new ESPLoader({ transport: link, baudrate: native ? 115200 : 460800, terminal });
    await start(esp, native);
    const size = await esp.detectFlashSize(), features = await esp.chip.getChipFeatures(esp);
    board = { chip: esp.chip.CHIP_NAME, flashMB: size && size.endsWith("MB") ? parseInt(size) : 0, psram: features.some(f => /PSRAM/.test(f)) };
    board.pets = savedPets(await esp.readFlash(SAVE_AT, SAVE_SIZE));
    say("connect-note", "");
    work(false); await review();
  } catch (e) {
    log(`Failed: ${e.stack || e}`); await hangUp(); work(false);
    const taken = /open/i.test(e.message) && ["NetworkError", "InvalidStateError"].includes(e.name);
    say("connect-note", taken ? "Another program is using the board. Close any serial monitor, PlatformIO or other flasher tab, then try again."
      : "The board did not answer. Follow the steps below, then try again.", "bad");
    if (!taken) $("stuck").open = true;
  }
}
// The library's own start-up reads the chip version from an address that only the older ESP32 has. On an ESP32-S3 that can
// crash the chip's loader, so this does the same steps with the right address.
async function start(esp, native) {
  await esp.detectChip();
  const chip = esp.chip;
  if (chip.CHIP_NAME === "ESP32-S3") chip.getChipRevision = async l => await chip.getMajorChipVersion(l) * 100 + await chip.getMinorChipVersion(l);
  log(`Chip is ${await chip.getChipDescription(esp)}`);
  await chip.postConnect?.(esp);
  await esp.runStub();
  if (!native) await esp.changeBaud();
}
function library() { return packed ? packed.library() : import("./vendor/esptool.js"); }
async function hangUp() { const l = link; link = esp = board = undefined; if (l) try { await l.disconnect(); } catch (e) { log(`Closing: ${e.message}`); } }

// ---- step 3: say what will happen, then do it ----
const PETS = { packetpet: "Packet Pet", pocketpet: "Pocket Pet" };
async function review() {
  show("install-step"); $("fresh-ask").hidden = true; $("go").hidden = $("fresh").hidden = true;
  const facts = [`${board.chip} chip`, `${board.flashMB || "unknown"} MB of storage`]; if (board.psram) facts.push("extra memory");
  $("found").textContent = facts.join(", ");
  const no = mismatch(build, board);
  if (no) { $("saved").textContent = ""; $("same").textContent = ""; return say("install-note", no, "bad"); }
  say("install-note", caution(build, board), "warn");
  const mine = board.pets.has(build.saves), others = [...board.pets].filter(p => p !== build.saves).map(p => PETS[p]);
  $("saved").textContent = (mine ? `Your ${PETS[build.saves]} is saved on this board and will be kept.` : `There is no saved ${PETS[build.saves]} on this board, so you start with a new one.`)
    + (others.length ? ` The ${others.join(" and ")} saved here is kept too, for when you switch back.` : "");
  $("same").textContent = "";
  work(true);
  try {
    const app = build.files.find(f => f.address === APP_AT);
    if (await esp.flashMd5sum(APP_AT, app.size) === app.md5) $("same").textContent = `This board already has ${build.name} ${data.version}. Installing it again does no harm.`;
  } catch (e) {
    log(`Failed: ${e.stack || e}`); await hangUp(); work(false); show("connect-step");
    return say("connect-note", "The connection to the board was lost. Connect it again.", "bad");
  }
  work(false);
  $("go").textContent = mine ? `Update and keep my pet` : `Install ${build.name}`; $("go").hidden = false;
  $("fresh").hidden = !board.pets.size;
}

async function install(erase) {
  if (busy || !esp) return;
  work(true); show("install-step"); $("go").hidden = $("fresh").hidden = $("fresh-ask").hidden = true; $("bar").hidden = false; progress(0);
  let started = false;
  try {
    say("install-note", "Getting the firmware ready…");
    const files = await firmware(build), before = erase ? "" : await esp.flashMd5sum(SAVE_AT, SAVE_SIZE);
    if (erase) files.unshift({ data: new Uint8Array(SAVE_SIZE).fill(0xff), address: SAVE_AT });
    const total = files.reduce((n, f) => n + f.data.length, 0), done = i => files.slice(0, i).reduce((n, f) => n + f.data.length, 0);
    say("install-note", "Installing. Leave the board plugged in and this tab open."); started = true;
    await esp.writeFlash({ fileArray: files, flashMode: "keep", flashFreq: "keep", flashSize: "keep", eraseAll: false, compress: true, calculateMD5Hash: md5,
      reportProgress: (i, sent, all) => progress((done(i) + files[i].data.length * sent / all) / total) });
    const kept = !erase && await esp.flashMd5sum(SAVE_AT, SAVE_SIZE) === before;
    const had = board.pets.size > 0;
    log(erase ? "Save area erased as asked." : `Save area ${kept ? "unchanged" : "CHANGED"}: ${before}`);
    await restart(); await hangUp();
    progress(1); finish(erase, had, kept);
  } catch (e) {
    log(`Failed: ${e.stack || e}`); await hangUp(); work(false); $("bar").hidden = true; show("connect-step");
    say("connect-note", !started ? e.message : erase ? "It stopped before it was finished. Unplug the board, plug it in, connect and install again."
      : "It stopped before it was finished, so the pet may not start yet. The part with your saved pet was not being written. Unplug the board, plug it in, connect and update again.", "bad");
  }
}
// The library's own reset only lets go of the reset line without pulling it first, so do both here.
async function restart() { await link.setDTR(false); await link.setRTS(true); await wait(150); await link.setRTS(false); await wait(50); }

function finish(erase, had, kept) {
  work(false); show("done-step"); $("bar").hidden = true;
  $("done-title").textContent = `${build.name} ${data.version} is on your board`;
  $("done-save").textContent = erase ? "The old save was erased. You start with a new pet." : !had ? "It starts with a new pet."
    : kept ? "Your saved pet was compared before and after, and it is exactly the same." : "The save area does not match what was there before, so check on your pet. Please report this, with the technical log below.";
  $("done-save").className = "note " + (!erase && had && !kept ? "bad" : "good");
}

// ---- small helpers ----
function show(step) { for (const s of ["connect-step", "install-step", "done-step"]) $(s).hidden = s !== step; }
function say(id, text, kind = "") { $(id).textContent = text; $(id).className = "note " + kind; $(id).hidden = !text; }
function work(on) { busy = on; document.body.classList.toggle("busy", on); for (const b of document.querySelectorAll("button:not(#copy)")) b.disabled = on || b.id === "connect" && !build; }
function progress(p) { $("fill").style.width = `${p * 100}%`; $("bar").setAttribute("aria-valuenow", String(Math.round(p * 100))); $("percent").textContent = `${Math.round(p * 100)}%`; }

$("connect").onclick = connect;
$("go").onclick = () => install(false);
$("fresh").onclick = () => { $("fresh-ask").hidden = false; $("fresh-no").focus(); };
$("fresh-no").onclick = () => { $("fresh-ask").hidden = true; };
$("fresh-yes").onclick = () => install(true);
$("again").onclick = () => { say("connect-note", ""); show("connect-step"); };
$("copy").onclick = async () => { await navigator.clipboard.writeText($("log").textContent); $("copy").textContent = "Copied"; setTimeout(() => $("copy").textContent = "Copy", 1500); };
addEventListener("beforeunload", e => { if (busy && !$("bar").hidden) e.preventDefault(); });
navigator.serial?.addEventListener("disconnect", async () => {
  if (busy || !link) return;                                                // during an install, the install itself reports it
  await hangUp(); show("connect-step"); say("connect-note", "The board was unplugged. Plug it in and connect again.", "warn");
});

data = packed ? packed.builds : await (await fetch("firmware/builds.json", { cache: "no-cache" })).json();
$("version").textContent = data.version;
cards();
if (!("serial" in navigator)) { $("no-serial").hidden = false; for (const c of document.querySelectorAll(".card")) c.disabled = true; }
