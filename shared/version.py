# PlatformIO runs this before it compiles a pet. The version comes from flasher/builds.json, so the pet's Settings page,
# the web flasher and the release all show the same one.
import json, pathlib

Import("env", "projenv")
root = pathlib.Path(env.subst("$PROJECT_DIR")).resolve().parents[1]
version = json.loads((root / "flasher/builds.json").read_text("utf-8"))["version"]
projenv.Append(CPPDEFINES=[("PET_VERSION", env.StringifyMacro(version))])
