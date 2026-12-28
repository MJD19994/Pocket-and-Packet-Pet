# Web flasher

A page that installs a pet from Chrome or Edge on a computer, with no coding tools.

| File | What it is |
|---|---|
| `index.html`, `app.js` | The page |
| `board.js` | Where the save sits on a board, how a saved pet is found, and which boards are refused |
| `builds.json` | The pets on offer and the version shown. **Change the version here for each release** |
| `pack.py` | Collects the built firmware into `dist/site`. With `--one-file` it also makes one page that works by double-clicking it |
| `test.mjs` | Checks `board.js`: `node flasher/test.mjs` |
| `vendor/esptool.js` | Espressif's [esptool-js](https://github.com/espressif/esptool-js) 0.7.1, unchanged, Apache 2.0 |

**Saved pets:** the save sits at 0x9000 to 0xE000. An update writes four separate files around it, never one merged image, because a merged image
blanks that part. `pack.py` refuses to pack a build whose save area has moved, and the page compares the area before and after.

**To publish:** Actions > Web flasher > Run workflow.
