// Plays both demos without a page and checks that the pet notices everything the page can set off.
// Run after build.py:  node demo/test.mjs
import { createRequire } from "node:module";
const need = createRequire(import.meta.url);
let checks = 0, bad = 0;
const check = (what, ok) => { checks++; if (!ok) { bad++; console.log("FAILED:", what); } };

{
  const m = await need("./dist/site/packet.js")(), screen = () => m.UTF8ToString(m._screen()), name = () => m.UTF8ToString(m._petName());
  const wait = (ms) => { for (let t = 0; t < ms; t += 40) m._frame(40); }, tap = (i) => { m._button(i, 1); m._frame(40); m._button(i, 0); wait(800); };
  const home = () => { for (let i = 0; i < 20 && screen() !== "HOME"; i++) tap(screen() === "ALERT" ? 0 : 2); };
  m._start(1798300000); wait(200); check("starts as a parcel at home", screen() === "HOME" && name() === "Parcel");
  tap(1); check("B opens Scout", screen() === "SCOUT"); wait(9000); check("the parcel opens when it finds networks", name() !== "Parcel");
  tap(0); check("the list opens", screen() === "NETS"); tap(1); check("walk to it", screen() === "FIND" && m._walking() >= 0); m._nearer(100); wait(3000); home();
  const ALERTS = ["kick-offs", "fake copy", "every name", "flood", "Pwnagotchi", "new device", "decoy", "router", "tracker", "Flipper"];
  for (const pet of [0, 3]) for (let round = 0; round < 2; round++) for (let t = 0; t < ALERTS.length; t++) {
    if (!round) home();                                       // the first round starts from the menu, the second from wherever it is
    if (t === 4 && (pet || round)) { while (m._skip(60)) if (m._trouble(4) !== 3) break; } else check(`${ALERTS[t]} is accepted`, m._trouble(t) === 0);
    wait(5000); check(`${ALERTS[t]} raises an alert (pet ${pet}, round ${round})`, screen() === "ALERT"); check("a second one has to wait", m._trouble(0) === 1); tap(0); check("A dismisses it", screen() !== "ALERT");
    if (t === 9 && round) { m._meetPet(3); check("meets a grown Scout", name() === "Scout" && screen() === "HOME"); }
  }
  // The same from Scout, with a pet that has only just arrived and has never joined the WiFi
  for (let t = 0; t < ALERTS.length; t++) {
    const n = await need("./dist/site/packet.js")(), at = () => n.UTF8ToString(n._screen()), pass = (ms) => { for (let i = 0; i < ms; i += 40) n._frame(40); };
    n._start(1798300000); n._button(1, 1); n._frame(40); n._button(1, 0); pass(1500); check("a new pet is scouting", at() === "SCOUT"); check(`${ALERTS[t]} is accepted by a new pet`, n._trouble(t) === 0); pass(5000); check(`${ALERTS[t]} raises an alert with a new pet`, at() === "ALERT");
  }
  // Every screen it can be on when the page takes over
  for (let i = 0; i < 400; i++) { if (i % 25 === 0) m._meetPet(i % 8); for (let n = 0; n < 1 + i % 9; n++) tap([0, 1, 1, 2, 0, 1][(i * 7 + n * 5) % 6]); if (screen() === "ALERT") tap(0); if (screen() === "ALERT") continue; const r = m._trouble(5); if (r === 2) { home(); m._finishSetup(); } else check(`new device from screen ${i}: ${r}`, r === 0); wait(400); if (r === 0) check(`and it says so, from screen ${i}`, screen() === "ALERT"); tap(0); }
  { m._meetPet(2); let n = 0; while (n < 99 && m._trouble(5) === 0) { n++; wait(900); tap(0); } check(`a full device list is reported, after ${n}`, n === 39 && m._trouble(5) === 5); }
  if (m._guardStays()) {
    m._meetPet(2); check("a new pet is off duty", m._guardStays() === 1); m._trouble(8); check("a tracker alert", screen() === "ALERT"); home(); check("showing Tag watch leaves Guard off", m._guardStays() === 1);
    while (m.UTF8ToString(m._placeName()) !== "At home") m._walk();
    m._trouble(5); wait(400); home(); wait(3000); check("Guard stays on at home", screen() === "HOME" && m._guardStays() === 2);
    for (const t of [0, 1, 5, 6, 7]) { check(`${ALERTS[t]} is accepted at home`, m._trouble(t) === 0); wait(5000); check(`${ALERTS[t]} is noticed from home`, screen() === "ALERT"); tap(0); check("and it goes back home", screen() === "HOME"); }
    m._walk(); wait(3000); check("away from home Guard is paused", m._guardStays() === 3); for (let i = 0; i < 3; i++) m._walk(); wait(3000); check("back home it goes on", m._guardStays() === 2 && m._trouble(0) === 0); wait(4000); check("and works", screen() === "ALERT"); tap(0);
  }
  for (const guard of [false, true]) {
    m._meetPet(2); if (guard) { m._trouble(5); wait(400); tap(0); }
    for (let i = 0; i < 8; i++) { home(); tap(0); tap(1); if (screen() === "CONSENT") break; } m._button(1, 1); wait(2500); m._button(1, 0); wait(12000); check(`the report lists the devices (Guard was used: ${guard})`, screen() === "REPORT" && m._devicesReported() >= 9);
  }
  m._meetPet(2); home(); m._save(); const at = m._saved(), size = m._saveSize(), kept = m.HEAPU8.slice(at, at + size); m._meetPet(0); check("a new parcel", name() === "Parcel");
  m.HEAPU8.set(kept, m._saved()); check("the save comes back", m._restore() === 1 && name() === "Sentry"); kept[40] ^= 1; m.HEAPU8.set(kept, m._saved()); check("a damaged save is refused", m._restore() === 0);
  for (let i = 0; i < 8; i++) { home(); tap(0); tap(1); if (screen() === "CONSENT") break; } check("checkup asks first", screen() === "CONSENT"); m._button(1, 1); wait(2500); m._button(1, 0); check("holding B starts it", screen() === "LAB"); wait(12000); check("the report arrives", screen() === "REPORT");
  m._meetPet(3); for (let i = 0; i < 8; i++) { home(); tap(0); tap(1); if (screen() === "MENU") { tap(0); tap(1); if (screen() === "VISIT") break; } } check("Merge looks for a friend", screen() === "VISIT" && !m._hasMate()); wait(5000); check("and leaves a parcel", m._hasMate() === 1);
  for (const [row, game] of [[4, "LOGS"], [5, "LOCK"]]) {                            // Dojo games: any answers at all have to lead to an end
    const n = await need("./dist/site/packet.js")(), at = () => n.UTF8ToString(n._screen()), press = (i) => { n._button(i, 1); n._frame(40); n._button(i, 0); for (let t = 0; t < 800; t += 40) n._frame(40); };
    n._start(1798300000); n._meetPet(2); for (let i = 0; i < 20 && at() !== "HOME"; i++) press(2);
    for (let i = 0; i < 3; i++) press(0); press(1); check("Dojo opens", at() === "MENU"); for (let i = 0; i < row; i++) press(0); press(1); check(`${game} starts`, at() === game);
    let k = 0; while (at() === game && k++ < 200) press([1, 0, 1, 1][k % 4]); check(`${game} comes to an end`, k < 200); if (at() === "GAME_END") { for (let t = 0; t < 1000; t += 40) n._frame(40); press(0); } check(`${game} goes back to the Dojo`, at() === "MENU");
  }
  let fixes = 0; while (m.UTF8ToString(m._worstFinding()) && fixes < 30) { m._fixWorst(); fixes++; } check("everything can be fixed", fixes > 4 && fixes < 30);
}
{
  const m = await need("./dist/site/pocket.js")(), screen = () => m.UTF8ToString(m._screen()), name = () => m.UTF8ToString(m._petName());
  const wait = (ms) => { for (let t = 0; t < ms; t += 40) m._frame(40); }, tap = (i) => { m._button(i, 1); m._frame(40); m._button(i, 0); wait(300); };
  m._start(2026, 12, 28); wait(200); check("starts as an egg", screen() === "EGG"); m._skip(5); wait(200); check("it hatches", name() === "Blip");
  for (let a = 1; a <= 14; a++) { m._meetPet(a); wait(300); check(`age ${a} is awake and at home`, !["EGG", "LEFT_HOME", "ASLEEP"].includes(screen())); }
  for (let i = 0; i < 7; i++) tap(0); tap(0); tap(1); tap(1); wait(5000); check("a visitor comes", screen() !== "VISIT");
  check("saying hello leaves no egg", !m._hasMate());
  { const n = await need("./dist/site/pocket.js")(), at = () => n.UTF8ToString(n._screen()), pass = (ms) => { for (let t = 0; t < ms; t += 40) n._frame(40); }, press = (i) => { n._button(i, 1); n._frame(40); n._button(i, 0); pass(300); };
    n._start(2026, 12, 28); n._meetPet(3); pass(9000); for (let i = 0; i < 8; i++) press(0); press(1); press(0); press(1); check("Egg for two looks for a friend", at() === "VISIT" && !n._hasMate()); pass(5000); check("and leaves an egg", n._hasMate() === 1); }
  const GAMES = ["Which way?", "Hop!", "Fruit catch", "Echo", "Stop the star", "Higher, lower", "Fishing", "Pancakes", "Pairs"];
  for (let g = 0; g < GAMES.length; g++) {
    m._meetPet(3); wait(9000); for (let i = 0; i < 9 && screen() !== "GAMES"; i++) { while (!["MAIN", "HUNGRY", "BORED", "ILL", "LIGHT", "FUSS"].includes(screen())) { tap(2); wait(1000); } for (let n = 0; n <= i; n++) tap(0); tap(1); }
    check("Play opens", screen() === "GAMES"); for (let i = 0; i < g; i++) tap(0); tap(1); check(`${GAMES[g]} shows its card`, screen() === "READY"); tap(1); check(`${GAMES[g]} starts`, screen() === GAMES[g]);
    let n = 0; while (screen() === GAMES[g] && n++ < 900) tap(n % 2); check(`${GAMES[g]} comes to an end`, screen() !== GAMES[g]);
  }
  m._meetPet(3); m._save(); const at = m._saved(), kept = m.HEAPU8.slice(at, at + m._saveSize()); m._meetPet(0); m.HEAPU8.set(kept, m._saved()); check("the save comes back", m._restore() === 1 && name() === "Fernling");
  let hours = 0; while (screen() !== "LEFT_HOME" && hours < 3000) hours += m._skip(60) / 60; check("a pet that is left alone leaves home in the end", screen() === "LEFT_HOME"); tap(1); check("and leaves an egg", screen() === "EGG");
}
console.log(`${checks} checks, ${bad} failed`); process.exit(bad ? 1 : 0);
