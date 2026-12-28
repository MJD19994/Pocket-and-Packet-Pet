# Browser demo

A page where anyone can play with Packet Pet or the color Pocket Pet before building one. It works on phones too.

**The pets are the real thing.** `app.cpp`, `app.h` and the files they use are compiled for the browser without changes. Only the radio is
replaced: `packet.cpp` makes up networks and devices and feeds the pet raw frames, as a board would. The page says clearly that they are made up.

| File | What it is |
|---|---|
| `packet.cpp`, `pocket.cpp` | The pretend hardware for each pet, and what the page can set off |
| `web.h`, `linux/fb.h` | The clock and buttons, and a stand-in that lets LovyanGFX compile without a screen |
| `index.html`, `demo.js` | The page |
| `build.py` | Makes `dist/site` for the website, and `dist/pet-demo.html`, one page that works by double-clicking it |
| `test.mjs` | Plays both pets without a page and checks that every button on it works |

**After changing the firmware, rebuild it:**

```
sudo apt install emscripten
python demo/build.py --lovyan <LovyanGFX folder>
node demo/test.mjs
```

Without `--lovyan` it uses the copy that `pio run` downloads for Packet Pet. If `Gear` in Packet Pet's `app.h` gets a new function, `WebGear` in `packet.cpp` needs it too.
