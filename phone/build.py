"""Build the offline VODKA phone host with the optional GameShark app."""
from argparse import ArgumentParser
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
OUT = HERE / "build"
GAMESHARK = HERE.parent / "build/mods/GameShark"
TRIPLE = "x86_64-pc-windows-msvc"


def environment():
    env = os.environ.copy()
    env["CARGO_TARGET_DIR"] = str(OUT / "target")
    flags = (env["CARGO_ENCODED_RUSTFLAGS"].split("\x1f")
             if "CARGO_ENCODED_RUSTFLAGS" in env else env.get("RUSTFLAGS", "").split())
    home = Path(env.get("CARGO_HOME", Path.home() / ".cargo"))
    env["CARGO_ENCODED_RUSTFLAGS"] = "\x1f".join([
        *flags, "-Ctarget-feature=+crt-static",
        f"--remap-path-prefix={home}=/cargo", f"--remap-path-prefix={HERE}=/phone"
    ])
    return env


def build(test=False):
    OUT.mkdir(exist_ok=True)
    env = environment()
    cargo = shutil.which("cargo", path=env["PATH"])
    if not cargo:
        raise SystemExit("Install Rust for x86_64-pc-windows-msvc with the MSVC C++ tools.")
    flags = ["--release", "--locked", "--offline", "--lib", "--target", TRIPLE,
             "--no-default-features", "--features", "phone"]
    if test:
        # Never run tests in an installed mod folder or import its settings.
        env.pop("DIGAMMA_TEST_IMAGE", None)
        env.pop("DIGAMMA_TEST_GPU", None)
        if not (GAMESHARK / "Player.dll").is_file():
            raise SystemExit(f"Build GameShark before testing. Missing {GAMESHARK / 'Player.dll'}")
        # Test only the player built in this checkout and a fresh settings folder.
        with TemporaryDirectory(dir=OUT) as scratch:
            env["PAIRED_TEST_ROOT"] = scratch
            env["PAIRED_TEST_APPS"] = "GameShark"
            (Path(scratch) / "Digamma").mkdir()
            dest = Path(scratch) / "GameShark"
            dest.mkdir()
            shutil.copyfile(GAMESHARK / "Player.dll", dest / "Player.dll")
            subprocess.run([cargo, "test", *flags, "--", "--test-threads=1"],
                           cwd=HERE, env=env, check=True)
    subprocess.run([cargo, "build", *flags], cwd=HERE, env=env, check=True)
    shutil.copyfile(OUT / "target" / TRIPLE / "release/digamma.dll", OUT / "Digamma.dll")
    print("Built", OUT / "Digamma.dll")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true")
    build(**vars(parser.parse_args()))
