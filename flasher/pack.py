"""Puts the flasher together from firmware that PlatformIO has already built.

  python flasher/pack.py                  makes flasher/dist/site, the folder for the website
  python flasher/pack.py --one-file       also makes flasher/dist/pet-flasher.html, which works by double-clicking it

Run it from anywhere, after `pio run` for each build listed in builds.json.
"""
import base64, hashlib, json, pathlib, shutil, sys

HERE = pathlib.Path(__file__).resolve().parent
REPO = HERE.parent
SAVE_AT, SAVE_END = 0x9000, 0xE000          # where the pets are saved; the same numbers as in board.js
PICTURES = {"banner.jpg": REPO / "docs/banner.jpg", "packet_pet_screens.gif": REPO / "docs/packet_pet_screens.gif",
            "pocket_pet_screens.gif": REPO / "docs/pocket_pet_screens.gif", "lite_screen.png": HERE / "lite_screen.png"}


def boot_app0():
    """Says "start the first app". It is the same 8 KB file that PlatformIO adds, written out here so nothing has to be searched for."""
    return b"\x01\x00\x00\x00" + b"\xff" * 24 + b"\x9a\x98\x43\x47" + b"\xff" * (0x1000 - 32) + b"\x00" * 4 + b"\xff" * (0x1000 - 4)


def save_area(table):
    """Reads the partition table and returns where the save area is."""
    for i in range(0, len(table), 32):
        e = table[i:i + 32]
        if e[:2] != b"\xaa\x50":
            break
        if e[2] == 1 and e[3] == 2:
            at = int.from_bytes(e[4:8], "little")
            return at, at + int.from_bytes(e[8:12], "little")
    sys.exit("No save area in the partition table.")


def note(out, version, firmware):
    """What a pet reads when it looks for an update over WiFi. shared/update.h has the rules. Pets out there read this, so only ever add lines."""
    if f"{version}\0".encode() not in firmware:
        sys.exit(f"{out.name}: the firmware is not {version}, so pets would keep installing it. Build it again.")
    (out / "latest.txt").write_text(f"pet-update 1\nversion {version}\nsize {len(firmware)}\nsha256 {hashlib.sha256(firmware).hexdigest()}\n", "utf-8", newline="\n")


def main():
    site = HERE / "dist/site"
    shutil.rmtree(HERE / "dist", ignore_errors=True)
    (site / "vendor").mkdir(parents=True)
    data = json.loads((HERE / "builds.json").read_text("utf-8"))
    for b in data["builds"]:
        made = REPO / b.pop("source") / ".pio/build" / b.pop("env")
        parts = [("bootloader.bin", 0x0, None), ("partitions.bin", 0x8000, None), ("boot_app0.bin", 0xE000, boot_app0()), ("firmware.bin", 0x10000, None)]
        out = site / "firmware" / b["id"]
        out.mkdir(parents=True)
        b["files"] = []
        for name, address, content in parts:
            content = content or (made / name).read_bytes()
            if name == "partitions.bin" and save_area(content) != (SAVE_AT, SAVE_END):
                sys.exit(f"{b['id']}: the save area has moved, so updating would lose pets. Nothing was packed.")
            if address < SAVE_END and address + len(content) > SAVE_AT:
                sys.exit(f"{b['id']}: {name} would overwrite the save area. Nothing was packed.")
            (out / name).write_bytes(content)
            if name == "firmware.bin" and b.get("wifi"):
                note(out, data["version"], content)
            b["files"].append({"path": f"firmware/{b['id']}/{name}", "address": address, "size": len(content), "md5": hashlib.md5(content).hexdigest()})
    (site / "firmware/builds.json").write_text(json.dumps(data, indent=1), "utf-8")
    for name in ("index.html", "app.js", "board.js", "vendor/esptool.js", "vendor/LICENSES.txt"):
        shutil.copy(HERE / name, site / name)
    for name, path in PICTURES.items():
        shutil.copy(path, site / name)
    print("Made", site)
    if "--one-file" in sys.argv:
        one_file(site, data)


def one_file(site, data):
    b64 = lambda p: base64.b64encode(p.read_bytes()).decode()
    kind = {".jpg": "jpeg", ".gif": "gif", ".png": "png"}
    pictures = {n: f"data:image/{kind[pathlib.Path(n).suffix]};base64,{b64(site / n)}" for n in PICTURES}
    files = {f["path"]: b64(site / f["path"]) for b in data["builds"] for f in b["files"]}
    page = (site / "index.html").read_text("utf-8")
    board = (site / "board.js").read_text("utf-8").replace("export ", "")
    app = (site / "app.js").read_text("utf-8")
    start = app.index("import {")
    app = app[:start] + app[app.index("\n", start):]          # board.js is right above it here, so there is nothing to import
    library = b64(site / "vendor/esptool.js")
    inside = (f"globalThis.PET_FLASHER = {{builds: {json.dumps(data)}, files: {json.dumps(files)}, pictures: {json.dumps({n: p for n, p in pictures.items() if n != 'banner.jpg'})}, "
              f"library: () => import(URL.createObjectURL(new Blob([atob('{library}')], {{type: 'text/javascript'}})))}};\n")
    page = page.replace('src="banner.jpg"', f'src="{pictures["banner.jpg"]}"')
    page = page.replace('<script type="module" src="app.js"></script>', '<script type="module">\n' + (inside + board + app).replace("</script", "<\\/script") + "</script>")
    out = HERE / "dist/pet-flasher.html"
    out.write_text(page, "utf-8")
    print("Made", out, f"({out.stat().st_size / 1e6:.1f} MB)")


main()
