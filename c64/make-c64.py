#!/usr/bin/env python3
"""Build the Commodore 64 cartridge from your own copy of the original game.

    python3 c64/make-c64.py ORIGINAL_FOLDER [--output toptennis.crt]

ORIGINAL_FOLDER holds your TENNIS.EXE and TENNIS.DAT (1997 full version). Needs Python 3 with numpy and Pillow, and
cc65 (cc65, ca65, ld65). The cartridge contains the original graphics and sounds: keep it for yourself.
Costruisce la cartuccia C64 dalla tua copia del gioco. La cartuccia contiene grafica e suoni originali: non pubblicarla.
"""
import argparse, os, shutil, struct, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
BUILD = HERE / "build"
sys.path.insert(0, str(HERE.parent / "tools"))
from prepare_data import extract, find_file, validate_dat  # noqa: E402


def unpack(folder):
    exe = find_file(folder, "TENNIS.EXE").read_bytes()
    dat = find_file(folder, "TENNIS.DAT").read_bytes()
    data, _ = extract(exe)
    validate_dat(dat)
    out = BUILD / "orig"
    if out.exists():
        shutil.rmtree(out)                       # only what an earlier run of this script unpacked
    out.mkdir(parents=True)
    (out / "ds.bin").write_bytes(data)
    count, directory = struct.unpack_from("<HI", dat)
    for i in range(count):
        entry = dat[directory + i * 64:directory + i * 64 + 64]
        parts = entry[:56].split(b"\0")[0].decode("latin1").replace("\\", "/").split("/")
        size, offset = struct.unpack("<II", entry[56:])
        if any(p in ("", ".", "..") or ":" in p for p in parts):
            raise ValueError("invalid path in TENNIS.DAT")
        path = out.joinpath(*parts)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(dat[offset:offset + size])


def run(*cmd, **env):
    subprocess.run([str(c) for c in cmd], cwd=HERE, check=True, env={**os.environ, **env})


def build(output):
    print("Converting graphics and sounds, about a minute... / Converto grafica e suoni, circa un minuto...", flush=True)
    run(sys.executable, "tools/pack.py", OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1")
    for f in ("core", "game", "menu", "hof"):
        run("cc65", "-g", "-t", "none", "-Oirs", "-Cl", "-o", f"build/{f}.s", f"src/{f}.c")
        run("ca65", "-g", "-t", "none", "-o", f"build/{f}.o", f"build/{f}.s")
    run("ca65", "-g", "-t", "none", "-o", "build/sys.o", "src/sys.s")
    run("ca65", "-o", "build/boot.o", "src/boot.s")
    run("ld65", "-C", "raw.cfg", "-o", "build/boot.bin", "build/boot.o")
    run("ld65", "-C", "game.cfg", "-Ln", "build/game.lbl", "-m", "build/game.map", "-o", "build/game.bin",
        *(f"build/{f}.o" for f in ("sys", "core", "game", "menu", "hof")), "none.lib")
    run(sys.executable, "tools/mkcrt.py", OUT="build/toptennis.crt")
    if output:
        shutil.copyfile(BUILD / "toptennis.crt", output)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("original_folder", type=Path)
    parser.add_argument("--output", type=Path, help="copy of the cartridge (default: only c64/build/toptennis.crt)")
    args = parser.parse_args()
    missing = [t for t in ("cc65", "ca65", "ld65") if not shutil.which(t)]
    for module in ("numpy", "PIL"):
        try:
            __import__(module)
        except ImportError:
            missing.append("Pillow" if module == "PIL" else module)
    if missing:
        print("Missing / Mancano:", ", ".join(missing), file=sys.stderr)
        return 1
    try:
        unpack(args.original_folder)
        build(args.output)
    except (OSError, ValueError, struct.error, subprocess.CalledProcessError) as exc:
        print(f"Error / Errore: {exc}", file=sys.stderr)
        return 1
    print("Ready / Pronta:", args.output or BUILD / "toptennis.crt")
    print("Keep it for your own use / Tienila per uso personale.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
