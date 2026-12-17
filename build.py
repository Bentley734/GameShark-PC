"""Rebuild the Windows x64 release with LLVM-MinGW and Rust MSVC on PATH."""
from pathlib import Path
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "build"
BRIDGE = ROOT / "bridge"
CC = "x86_64-w64-mingw32-clang++.exe"


def run(*args, cwd=ROOT, env=None):
    subprocess.run(args, cwd=cwd, env=env, check=True)


def vehicle_catalog():
    """The phone and plugin both build from the same full-width model IDs."""
    groups = {}
    seen = set()
    source = ROOT / "assets/vehicles.tsv"
    for line, record in enumerate(source.read_text(encoding="utf-8").splitlines(), 1):
        key, category, name = record.split("\t")
        if (not re.fullmatch(r"0x[0-9a-f]{16}", key) or not int(key, 16)
                or key in seen or not category.strip() or not name.strip()):
            raise ValueError(f"Invalid vehicle at {source}:{line}")
        seen.add(key)
        groups.setdefault(category, []).append((key, name))
    if not groups:
        raise ValueError("GameShark requires a nonempty vehicle catalog")
    models, classes = [], []
    for category, entries in groups.items():
        classes.append(f'    {{L{json.dumps(category)}, {len(models)}, {len(entries)}}},')
        for key, name in entries:
            models.append(f'    {{{key}ULL, L{json.dumps(name)}}},')
    (OUT / "vehicles.inc").write_text("\n".join([
        "inline constexpr VehicleModel models[] = {", *models, "};",
        "inline constexpr VehicleClass classes[] = {", *classes, "};", ""
    ]), encoding="ascii")
    print(f"Catalog has {len(models)} vehicles in {len(classes)} categories", flush=True)


def main():
    sdk = ROOT.parent / "menyoo-dx12/crates/menyoo-plugin-sdk/Cargo.toml"
    if not sdk.is_file():
        raise SystemExit(f"See README for the Menyoo 4.3.0 SDK checkout. Missing {sdk}")
    for tool in (CC, "x86_64-w64-mingw32-clang.exe", "cargo.exe"):
        if not shutil.which(tool):
            raise SystemExit(f"Add {tool} to PATH. See README for the build requirements.")
    player = OUT / "mods/GameShark/Player.dll"
    plugin = OUT / "menyooStuff/plugins/ifruit_gameshark.dll"
    for file in (player, plugin):
        file.parent.mkdir(parents=True, exist_ok=True)
    vehicle_catalog()
    run("x86_64-w64-mingw32-clang.exe", "-std=gnu11", "-O2", "-Wall",
        "-Wextra", "-Werror", "-c", "src/controls.c", "-o", OUT / "controls.o")
    # Both the C++ header and the Rust home-screen tile embed this exact file.
    run(CC, "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-static", "-s",
        "src/icon.cpp", "-o", OUT / "icon.exe", "-lgdiplus", "-lgdi32", "-lole32")
    run(OUT / "icon.exe", ROOT / "phone/assets/gameshark.rgba", OUT / "hero.bgra")
    for output, flags in [
        (player, ["-shared", OUT / "controls.o"]),
        ("build/preview.exe", ["-DGAMESHARK_ART", OUT / "controls.o"]),
    ]:
        run(CC, "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-static", "-s",
            "src/player.cpp", "-o", output, *flags, "-lgdiplus", "-lgdi32", "-luser32",
            "-lole32", "-lxinput1_4")
    run(OUT / "preview.exe")

    env = os.environ.copy()
    env.update(CARGO_TARGET_DIR=str(BRIDGE / "target"),
        CARGO_ENCODED_RUSTFLAGS="\x1f".join(["-Ctarget-feature=+crt-static",
            f"--remap-path-prefix={ROOT.parent}=/src", f"--remap-path-prefix={BRIDGE}=/bridge"]))
    run("cargo.exe","build","--offline","--locked","--release",cwd=BRIDGE,env=env)
    shutil.copyfile(BRIDGE / "target/release/ifruit_gameshark.dll",plugin)
    env["GAMESHARK_TEST_BUILD"] = str(OUT)
    run("cargo.exe","test","--offline","--locked","--release",cwd=BRIDGE,env=env)
    run(sys.executable,"-B","phone/build.py","--test")
    shutil.copyfile(ROOT / "phone/build/Digamma.dll",OUT / "mods/Digamma.dll")
    print("Built",player,plugin,OUT / "mods/Digamma.dll",sep="\n")


if __name__ == "__main__":
    main()
