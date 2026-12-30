// The page around the pet: buttons, sound, hints and the things you can set off. The pet itself is in packet.js and pocket.js.
(() => {
  const $ = (id) => document.getElementById(id), canvas = $("screen"), pen = canvas.getContext("2d");
  const small = document.createElement("canvas"); small.width = 320; small.height = 170;
  const smallPen = small.getContext("2d"), image = smallPen.createImageData(320, 170);
  pen.imageSmoothingEnabled = false;

  const PETS = {
    packet: {
      name: "Packet Pet", make: () => packetPet(), begin: (m) => m._start(Date.now() / 1000 - new Date().getTimezoneOffset() * 60),
      ages: ["A new parcel", "Nibble, still small", "Sentry, raised on guard duty", "Scout, raised on networks", "Scholar, raised on questions", "Warden, a master guard", "Ranger, a master scout", "Oracle, a master scholar"],
    },
    pocket: {
      name: "Pocket Pet", make: () => pocketPet(), begin: (m) => { const d = new Date(); m._start(d.getFullYear(), d.getMonth() + 1, d.getDate()); },
      ages: ["A new egg", "Nubbin, a child", "Sprout, a teenager", "Fernling", "Lopper", "Tusker", "Grumble", "Pipwing", "Mossback", "Kittle", "Sootle", "Duskbud", "Nestback", "Loppet", "Rumblehorn"],
    },
  };
  const HINTS = {
    packet: {
      HOME: "A moves down the menu, B opens what is lit, C moves back up. On most other screens C takes you back.",
      SCOUT: "It listens on one channel after another and eats every new network it finds. A shows the list.",
      NETS: "Pick a network with A. B helps you walk to it.",
      GUARD: "It joined your made-up WiFi, MyLab, and is watching. Now set off some trouble and see if it notices.",
      CONSENT: "Hold B down for about two seconds. On a real board this keeps you from checking someone else's network by accident.",
      LAB: "It is looking for devices on your made-up network and trying 15 risky services on each.",
      REPORT: "A steps through what it found.",
      PORTAL: "On a real board you would join this network with your phone and pick your WiFi there.",
      VISIT: "Another pet is on its way. On real boards you hold two pets close together.",
      ALERT: "Read what it found. A dismisses the alert. If the screen offers B, that means you know about it and it is fine.",
      MENU: "A moves, B opens, C goes back.",
      WEB: "On a real board this opens a page on your phone that helps you fix what it found. That page is not part of this demo.",
      TAGS: "It listens for Bluetooth trackers. One that is still with you after you have moved gets a warning.",
      METER: "The bars show how busy each WiFi channel is, with made-up traffic.",
      FIND: "Move the slider to walk around. It ticks faster as you get closer.",
    },
    pocket: {
      EGG: "The egg hatches after three minutes. You can wait, or skip 5 minutes.",
      MAIN: "A picks one of the pictures around the edge and B opens it. C opens places such as the garden and the shop.",
      HUNGRY: "It is calling because it is hungry. Press A until the bowl is lit, then B.",
      BORED: "It is calling because it is bored. The game controller has six games.",
      ILL: "It is ill. The first aid box is what it needs.",
      LIGHT: "It fell asleep with the light on. Switch it off with the lamp.",
      FUSS: "It is making a fuss over nothing. The book teaches it manners.",
      ASLEEP: "It is asleep, and wakes up at 8 in the morning.",
      VISIT: "Another pet is on its way. On real boards you hold two pets close together.",
      LEFT_HOME: "It has left home, and an egg is waiting. B looks after it.",
      CLOCK: "A and B change the time and C is done.",
      OTHER: "Follow the buttons on its screen. C usually goes back.",
    },
  };
  const loaded = {};
  let which = "", m = null, shown = "", last = 0, sound = true, speaker = null, lastSave = 0, noteTimer = 0;

  const text = (pointer) => m.UTF8ToString(pointer);
  function note(words) { $("note").textContent = words; clearTimeout(noteTimer); noteTimer = setTimeout(() => { $("note").textContent = ""; }, 9000); }

  // ---- remembering the pet; a browser that refuses storage just starts fresh ----
  const KEY = (w) => `pet-demo-${w}`;
  function store() { if (!m) return; try { m._save(); const at = m._saved(); localStorage.setItem(KEY(which), btoa(String.fromCharCode(...m.HEAPU8.subarray(at, at + m._saveSize())))); } catch (e) { /* private window */ } }
  function recall() {
    try {
      const kept = localStorage.getItem(KEY(which)); if (!kept) return false;
      const bytes = Uint8Array.from(atob(kept), (c) => c.charCodeAt(0)); if (bytes.length > m._saveSize()) return false;      // a shorter one is from an older version, and is brought up to date
      m.HEAPU8.set(bytes, m._saved()); return !!m._restore();
    } catch (e) { return false; }
  }

  async function choose(name) {
    if (which === name) return;
    store(); which = name; m = null; shown = "";
    document.body.classList.toggle("pocket", name === "pocket");
    for (const p of ["packet", "pocket"]) $(`pick-${p}`).setAttribute("aria-pressed", String(p === name));
    $("packet-panel").hidden = name !== "packet"; $("note").textContent = "";
    $("age").replaceChildren(new Option("Choose...", ""), ...PETS[name].ages.map((a, i) => new Option(a, i)));
    try {
      const fresh = !loaded[name]; if (fresh) loaded[name] = await PETS[name].make();
      if (which !== name) return;
      m = loaded[name]; if (fresh) { PETS[name].begin(m); recall(); }
      last = 0; if (location.hash !== `#${name}`) history.replaceState(null, "", `#${name}`);
    } catch (e) { $("hint").textContent = "The pet did not start in this browser. Try a current version of Chrome, Edge, Firefox or Safari."; console.error(e); }
  }

  // ---- sound: a square wave, like the buzzer on the board, but quieter ----
  function play(pointer) {
    if (!pointer || !sound || !speaker || speaker.state !== "running") return;
    let at = speaker.currentTime; const volume = speaker.createGain(); volume.gain.value = 0.035; volume.connect(speaker.destination);
    for (let i = pointer >> 1; m.HEAPU16[i]; i += 2) { const o = speaker.createOscillator(); o.type = "square"; o.frequency.value = m.HEAPU16[i]; o.connect(volume); o.start(at); at += m.HEAPU16[i + 1] / 1000; o.stop(at); at += 0.01; }
  }
  function wakeSound() { if (!speaker && window.AudioContext) speaker = new AudioContext(); if (speaker && speaker.state === "suspended") speaker.resume(); }

  // ---- what the page says under the pet ----
  function hints() {
    const s = text(m._screen()), form = text(m._petName()); let words = HINTS[which][s] || (which === "packet" ? "Follow the buttons on its screen. C usually goes back." : HINTS.pocket.OTHER), button = "";
    if (which === "packet") {
      $("place").textContent = text(m._placeName());
      if (s === "HOME" && form === "Parcel") words = "Something is in the parcel. Press B to scout for networks: its first meal opens it.";
      const guard = m._guardStays();
      if (s === "HOME" && guard === 2) words = "Guard is still on. Set off some trouble, and it will notice from here too.";
      if (s === "HOME" && guard === 3) words = "Guard is paused, because you are out of reach of your own WiFi. Walk on until you are home again.";
      if (s === "GUARD" && guard) words += " C goes home with Guard still on, and B stops it.";
      if (s === "PORTAL") button = "Pretend I did that";
      if (s === "REPORT") { const f = text(m._worstFinding()); if (f) { button = `Pretend I fixed ${f}`; words += " Fix something, then run the checkup again and watch the grade."; } else words = "Nothing left to fix. Run it again if this report still shows something."; }
      const near = m._walking(); $("walk").hidden = near < 0; if (near >= 0 && document.activeElement !== $("near")) $("near").value = near;
      canvas.style.opacity = 0.55 + 0.45 * Math.min(1, m._brightness() / 66);
    } else { $("walk").hidden = true; canvas.style.opacity = 1; }
    const now = s + words + button; if (now === shown) return;
    shown = now; $("hint").textContent = words; $("hint-button").hidden = !button; $("hint-button").textContent = button;
    canvas.setAttribute("aria-label", `${PETS[which].name}'s screen: ${form}`);
  }

  function frame(t) {
    requestAnimationFrame(frame); if (!m) return;
    const ms = last ? t - last : 16; if (last && ms < 30) return;       // about 30 pictures a second is plenty
    last = t; const at = m._frame(Math.round(ms));
    image.data.set(m.HEAPU8.subarray(at, at + 320 * 170 * 4)); smallPen.putImageData(image, 0, 0); pen.drawImage(small, 0, 0, 1280, 680);
    play(m._tune()); hints();
    if (m._wantsSaving() || t - lastSave > 20000) { lastSave = t; store(); }
  }

  // ---- the three buttons ----
  const down = [false, false, false];
  function key(i, on) { if (down[i] === on) return; down[i] = on; if (on) wakeSound(); $(`k${i}`).classList.toggle("down", on); if (m) m._button(i, on ? 1 : 0); }
  for (let i = 0; i < 3; i++) {
    const b = $(`k${i}`);
    b.addEventListener("pointerdown", (e) => { if (e.button) return; b.setPointerCapture(e.pointerId); key(i, true); });
    for (const end of ["pointerup", "pointercancel", "lostpointercapture"]) b.addEventListener(end, () => key(i, false));
    b.addEventListener("contextmenu", (e) => e.preventDefault());
    b.addEventListener("keydown", (e) => { if (e.key === " " || e.key === "Enter") { e.preventDefault(); key(i, true); } });
    b.addEventListener("keyup", (e) => { if (e.key === " " || e.key === "Enter") key(i, false); });
    b.addEventListener("blur", () => key(i, false));
  }
  const LETTERS = { a: 0, b: 1, c: 2 };
  addEventListener("keydown", (e) => { const i = LETTERS[e.key.toLowerCase()]; if (i === undefined || e.ctrlKey || e.metaKey || e.altKey || e.target.tagName === "SELECT") return; key(i, true); });
  addEventListener("keyup", (e) => { const i = LETTERS[e.key.toLowerCase()]; if (i !== undefined) key(i, false); });
  addEventListener("blur", () => [0, 1, 2].forEach((i) => key(i, false)));

  // ---- everything else ----
  $("pick-packet").addEventListener("click", () => choose("packet"));
  $("pick-pocket").addEventListener("click", () => choose("pocket"));
  $("sound").addEventListener("click", () => { sound = !sound; $("sound").textContent = `Sound: ${sound ? "on" : "off"}`; $("sound").setAttribute("aria-pressed", String(sound)); wakeSound(); });
  const show = () => { if (matchMedia("(max-width: 860px)").matches) document.querySelector(".pick").scrollIntoView({ behavior: "smooth" }); };
  document.querySelectorAll("[data-trouble]").forEach((b) => b.addEventListener("click", () => {
    if (!m || which !== "packet") return;
    wakeSound(); const before = text(m._screen()), answer = m._trouble(Number(b.dataset.trouble)), after = text(m._screen());
    if (answer === 1) note("It is still showing an alert. Press A to dismiss that one first.");
    else if (answer === 2) note("It has no WiFi to watch. Open Me > Settings > Set up my WiFi first.");
    else if (answer === 3) note("It mentions a Pwnagotchi once an hour at most. Skip an hour to hear it again.");
    else if (answer === 4) note("That did not work from this screen. Press C until you are back at the menu, then try again.");
    else if (answer === 5) note("Its list of known devices is full, so it can't tell a new one apart. Meet a new pet to start over.");
    else { note(b.dataset.trouble === "8" ? "You walked around for a while with a tracker in your bag." : after === "GUARD" && before !== "GUARD" ? "It is on guard now, because that is where it notices this." : after === "TAGS" && before !== "TAGS" ? "It opened Tag watch, because that is where it notices this." : "Watch its screen."); show(); }
  }));
  document.querySelectorAll("[data-skip]").forEach((b) => b.addEventListener("click", () => {
    if (!m) return;
    wakeSound(); const want = Number(b.dataset.skip), n = m._skip(want), h = Math.floor(n / 60), left = [h ? `${h} hour${h > 1 ? "s" : ""}` : "", n % 60 ? `${n % 60} minute${n % 60 > 1 ? "s" : ""}` : ""].filter(Boolean).join(" and ");
    note(!n ? "Answer the alert on its screen first." : n < want ? `Stopped after ${left}, because something happened.` : `${left} later.`); show();
  }));
  $("go").addEventListener("click", () => { if (m && which === "packet") { m._walk(); note(`${text(m._placeName())} now, with other networks around you.`); } });
  $("near").addEventListener("input", () => { if (m && which === "packet") m._nearer(Number($("near").value)); });
  $("hint-button").addEventListener("click", () => { if (!m || which !== "packet") return; if (text(m._screen()) === "PORTAL") m._finishSetup(); else { const f = text(m._worstFinding()); m._fixWorst(); note(`${f}: fixed. Run the checkup again.`); } });
  $("age").addEventListener("change", () => { if (!m || $("age").value === "") return; m._meetPet(Number($("age").value)); $("age").value = ""; store(); note("Say hello."); show(); });
  addEventListener("pagehide", store);
  if (matchMedia("(hover: none)").matches) $("keyboard").hidden = true;

  choose(location.hash === "#pocket" ? "pocket" : "packet"); requestAnimationFrame(frame);
})();
