#!/usr/bin/env python3
"""Run original Zuma via the upstream EAPP emulator, not a game remake."""
import argparse
import os
from pathlib import Path
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]

def inspect_ipg(path):
    with zipfile.ZipFile(path) as archive:
        return [i.filename for i in archive.infolist()
                if i.filename.lower().endswith((".bin", ".eapp", ".exe"))]

def command(bundle, binary, headless=False):
    if not bundle.is_dir() or bundle.name != "44444":
        raise ValueError("Supply an authorized, emulator-compatible Games_RO/44444 directory")
    if not (bundle / "Executables").is_dir():
        raise ValueError("Missing Executables directory in Zuma bundle")
    if not binary.is_file():
        raise ValueError("Emulator missing: run make desktop first")
    return [str(binary.resolve()), str(bundle.resolve())] + (["--headless"] if headless else [])

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--bundle", type=Path, default=ROOT/"Games_RO"/"44444")
    p.add_argument("--ipg", type=Path, default=ROOT/"Zuma 1.0.ipg")
    p.add_argument("--headless", action="store_true")
    a = p.parse_args()
    binary = ROOT/"build/fliwheel/target/release/eapp"
    try:
        if not a.bundle.is_dir() and a.ipg.is_file():
            print("IPG executable candidates:", inspect_ipg(a.ipg))
            raise ValueError("FliWheel cannot execute encrypted IPG packages directly. An authorized compatible game bundle is required.")
        cmd = command(a.bundle, binary, a.headless)
    except (ValueError, OSError, zipfile.BadZipFile) as exc:
        p.error(str(exc))
    env = dict(os.environ, FLIWHEEL_EXPERIMENTAL_GL_HLE="1",
               FLIWHEEL_GL_GATE_B="1", FLIWHEEL_GL_LIVE_CONTINUOUS="1")
    return subprocess.call(cmd, env=env)

if __name__ == "__main__":
    raise SystemExit(main())
