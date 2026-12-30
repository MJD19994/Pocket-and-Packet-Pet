"""Builds the browser demo from the firmware's own code.

  python demo/build.py --lovyan <folder>     makes demo/dist/site, the folder for the website,
                                             and demo/dist/pet-demo.html, which works by double-clicking it

Needs Emscripten (`sudo apt install emscripten`) and LovyanGFX, the drawing library that Packet Pet uses.
After `pio run` for Packet Pet, LovyanGFX is found by itself. Otherwise clone the version named in packet-pet/firmware/platformio.ini.
"""
import argparse, concurrent.futures, json, os, pathlib, shutil, subprocess, sys

HERE = pathlib.Path(__file__).resolve().parent
REPO = HERE.parent
DIST = HERE / "dist"
SHARED = ["-O2", "-std=c++17", "-I", str(HERE), "-I", str(REPO / "shared")]


def run(*command):
    done = subprocess.run([str(c) for c in command], capture_output=True, text=True)
    if done.returncode:
        sys.exit(f"Failed: {' '.join(map(str, command))}\n{done.stderr[-4000:]}")


def link(name, objects):
    run("em++", "-O2", *objects, "-o", DIST / f"site/{name}.js", "-sMODULARIZE", f"-sEXPORT_NAME={name}Pet", "-sSINGLE_FILE", "-sENVIRONMENT=web,node",
        "-sALLOW_MEMORY_GROWTH", "-sFILESYSTEM=0", "-sEXPORTED_RUNTIME_METHODS=UTF8ToString,HEAPU8,HEAPU16")


def main():
    ask = argparse.ArgumentParser()
    ask.add_argument("--lovyan", type=pathlib.Path, help="the LovyanGFX folder")
    found = ask.parse_args().lovyan or next(iter(REPO.glob("packet-pet/firmware/.pio/libdeps/*/LovyanGFX")), None)
    if not found or not (found / "src/LovyanGFX.hpp").exists():
        sys.exit("LovyanGFX not found: pass its folder with --lovyan")
    lovyan = found.resolve() / "src"
    shutil.rmtree(DIST, ignore_errors=True)
    (DIST / "made").mkdir(parents=True)
    (DIST / "site").mkdir()
    # LovyanGFX has no browser version without a window library. Its Linux one is fine here: the pet only draws in memory.
    shared = [*SHARED, "-DPET_VERSION=" + json.dumps(json.loads((REPO / "flasher/builds.json").read_text("utf-8"))["version"])]
    draw = [*shared, "-DLGFX_LINUX_FB", "-D__linux__", "-I", str(lovyan)]
    packet = ["-I", str(REPO / "packet-pet/firmware/src")]
    pocket = ["-I", str(REPO / "pocket-pet/firmware/src")]
    jobs = [(p, draw) for p in sorted((lovyan / "lgfx/v1").glob("*.cpp"))]
    jobs += [(REPO / "packet-pet/firmware/src/app.cpp", draw + packet), (HERE / "packet.cpp", draw + packet), (HERE / "pocket.cpp", shared + pocket)]
    made = {source: DIST / "made" / (source.stem + ".o") for source, _ in jobs}
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        list(pool.map(lambda j: run("em++", *j[1], "-c", j[0], "-o", made[j[0]]), jobs))
        last = made.pop(HERE / "pocket.cpp")
        list(pool.map(lambda a: link(*a), [("packet", list(made.values())), ("pocket", [last])]))
    for name in ("index.html", "demo.js"):
        shutil.copy(HERE / name, DIST / "site" / name)
    page = (HERE / "index.html").read_text("utf-8")
    for name in ("packet.js", "pocket.js", "demo.js"):
        tag = f'<script src="{name}"></script>'
        if tag not in page:
            sys.exit(f"index.html does not load {name}")
        page = page.replace(tag, "<script>\n" + (DIST / "site" / name).read_text("utf-8").replace("</script", "<\\/script") + "</script>")
    (DIST / "pet-demo.html").write_text(page, "utf-8")
    shutil.rmtree(DIST / "made")
    print(f"Made {DIST / 'site'} and {DIST / 'pet-demo.html'} ({(DIST / 'pet-demo.html').stat().st_size / 1e6:.1f} MB)")


main()
