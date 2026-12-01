#!/usr/bin/env python3
"""Idempotent, pinned dependency setup. Run from any working directory."""
import hashlib
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
RAYLIB_COMMIT = "c1ab645ca298a2801097931d1079b10ff7eb9df8"
PREMAKE_VERSION = "5.0.0-beta8"
CHECKSUMS = {
    "windows.zip": "e64ce2ed8778e0098f63674cca61fe33941b5f0c8d9a4afd651152bdea3758ab",
    "linux.tar.gz": "63edd3e7461eebdd45b500a3c7e8ad4e7a67d68f230010f9a97cbb71b4ec59c8",
    "macosx.tar.gz": "fa73a46f093fa6f17494a3d063421aa6cae3ea825a61c62dd59fc2f07a256d03",
    "macosx-x64.tar.gz": "84b5fa5a432dcebdc3dd12e8677d10e38e5b32a3fe06d83ae68967e4f5e2db8a",
}

def run(*args):
    subprocess.run(args, check=True, cwd=ROOT)

def main():
    raylib = ROOT / "Vendor/raylib"
    if not raylib.exists():
        run("git", "clone", "--depth", "1", "--branch", "5.5", "https://github.com/raysan5/raylib.git", str(raylib))
    actual = subprocess.check_output(["git", "-C", str(raylib), "rev-parse", "HEAD"], text=True).strip()
    if actual != RAYLIB_COMMIT:
        raise RuntimeError("Raylib commit mismatch; preserve your changes and restore the documented pinned checkout.")
    local = ROOT / "Vendor/premake" / ("premake5.exe" if os.name == "nt" else "premake5")
    existing = str(local) if local.exists() else shutil.which("premake5")
    if existing and PREMAKE_VERSION in subprocess.check_output([existing, "--version"], text=True):
        print("Verified Premake", existing)
    else:
        suffix = "windows.zip" if os.name == "nt" else ("macosx.tar.gz" if platform.machine() == "arm64" else "macosx-x64.tar.gz") if platform.system() == "Darwin" else "linux.tar.gz"
        filename = "premake-" + PREMAKE_VERSION + "-" + suffix
        local.parent.mkdir(parents=True, exist_ok=True)
        archive = local.parent / filename
        urllib.request.urlretrieve("https://github.com/premake/premake-core/releases/download/v" + PREMAKE_VERSION + "/" + filename, archive)
        if hashlib.sha256(archive.read_bytes()).hexdigest() != CHECKSUMS[suffix]:
            raise RuntimeError("Premake archive checksum mismatch")
        if suffix.endswith("zip"):
            with zipfile.ZipFile(archive) as contents:
                contents.extractall(local.parent)
        else:
            with tarfile.open(archive) as contents:
                contents.extractall(local.parent, filter="data")
            local.chmod(0o755)
        print("Verified Premake download", local)
    generator = ROOT / "Tools/GenerateAssets.py"
    if generator.exists():
        run(sys.executable, str(generator))
    print("Dependency setup complete: Raylib 5.5", actual)

if __name__ == "__main__":
    main()
