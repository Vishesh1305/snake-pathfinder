#!/usr/bin/env python3
"""Create a clean portable package from a previously built native executable."""
import argparse
import os
from pathlib import Path
import platform
import re
import shutil

ROOT = Path(__file__).resolve().parents[1]

def main():
    args = argparse.ArgumentParser()
    args.add_argument("--configuration", default="Distribution", choices=["Debug", "Release", "Distribution"])
    args.add_argument("--arch", default="ARM64" if platform.machine() == "arm64" else "x64")
    options = args.parse_args()
    system = "windows" if os.name == "nt" else "macosx" if platform.system() == "Darwin" else "linux"
    binary = ROOT / "Bin" / system / options.arch / options.configuration / ("SnakeGame.exe" if os.name == "nt" else "SnakeGame")
    if not binary.is_file():
        raise RuntimeError("Build the native executable before packaging: " + str(binary))
    package = ROOT / "Dist" / ("Snake-" + system + "-" + options.arch)
    if package.exists():
        # This exact, resolved package path is always a child of repository Dist.
        if package.resolve().parent != (ROOT / "Dist").resolve():
            raise RuntimeError("Unsafe package path")
        shutil.rmtree(package)
    package.mkdir(parents=True)
    runtime = package
    if system == "macosx":
        runtime = package / "Snake.app/Contents/MacOS"
        runtime.mkdir(parents=True)
        (runtime.parent / "Info.plist").write_text('''<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>CFBundleExecutable</key><string>SnakeGame</string><key>CFBundleIdentifier</key><string>local.snake.pathfinder</string><key>CFBundleName</key><string>Snake Pathfinder</string><key>CFBundlePackageType</key><string>APPL</string><key>NSHighResolutionCapable</key><true/></dict></plist>''', encoding="utf-8")
    shutil.copy2(binary, runtime / binary.name)
    shutil.copytree(ROOT / "Assets", runtime / "Assets")
    notices = package / "Licenses"
    notices.mkdir()
    raylib = ROOT / "Vendor/raylib"
    shutil.copy2(raylib / "LICENSE", notices / "Raylib-LICENSE.txt")
    # Preserve complete license comments verbatim, without distributing bundled
    # library implementations as part of a playable game package.
    collected = []
    seen = set()
    for source in sorted((raylib / "src/external").rglob("*")):
        if not source.is_file():
            continue
        if source.name.upper().startswith(("LICENSE", "COPYING")):
            collected.append(str(source.relative_to(raylib)) + "\n" + source.read_text(encoding="utf-8", errors="replace"))
        elif source.suffix in {".h", ".c", ".m"}:
            content = source.read_text(encoding="utf-8", errors="replace")
            for comment in re.findall(r"/\*[\s\S]*?\*/|(?://[^\n]*\n)+", content):
                if re.search(r"copyright|permission is|licensed? under|warranty|public domain", comment, re.I) and comment not in seen:
                    collected.append(str(source.relative_to(raylib)) + "\n" + comment)
                    seen.add(comment)
    (notices / "Raylib-bundled-notices.txt").write_text("\n\n".join(collected), encoding="utf-8")
    shutil.copy2(ROOT / "Assets/CREDITS.md", notices / "Asset-CREDITS.md")
    if (ROOT / "LICENSE").is_file():
        shutil.copy2(ROOT / "LICENSE", notices / "Project-LICENSE.txt")
    for document in ["README.md", "Documentation/BuildAndDeployment.md"]:
        if (ROOT / document).exists():
            shutil.copy2(ROOT / document, package / Path(document).name)
    # Keep README links and its genuine gameplay image usable in the package.
    shutil.copytree(ROOT / "Documentation", package / "Documentation")
    screenshot = ROOT / "Render/gameplay.png"
    if screenshot.is_file():
        (package / "Render").mkdir()
        shutil.copy2(screenshot, package / "Render/gameplay.png")
    if system == "windows":
        archive = shutil.make_archive(str(package), "zip", root_dir=package.parent, base_dir=package.name)
    else:
        archive = shutil.make_archive(str(package), "gztar", root_dir=package.parent, base_dir=package.name)
    print("Packaged", archive)

if __name__ == "__main__":
    main()
