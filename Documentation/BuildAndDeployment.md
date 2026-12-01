# Build and deployment

Premake5 is authoritative. Raylib is built from pinned source; no global Raylib install or runtime download is needed. Setup scripts retrieve pinned dependencies and generate assets. The generated assets are already stored in the repository.

Windows requires Visual Studio 2022 or 2026 with Desktop development with C++, Windows SDK, Git, Python 3.12+ and Premake5 beta8. Setup retrieves Premake if absent. Use PowerShell from the repository root (paths with spaces are supported):

```powershell
./Scripts/Windows/Setup.ps1
./Scripts/Windows/Build.ps1
./Scripts/Windows/Test.ps1
./Scripts/Windows/Run.ps1
./Scripts/Windows/Package.ps1
```

Build, Test, Run and Package accept `-Configuration Debug`, `Release`, or `Distribution`. Build defaults to Debug; Package defaults to Distribution and builds it first. Generation is included in Build or can be invoked through Generate.ps1. The script locates Visual Studio with vswhere and initializes its developer environment. Premake uses vs2022 or vs2026 according to the installed toolchain.

Windows output: `Bin/windows/x64/<Configuration>/SnakeGame.exe` and `SnakeTests.exe`. Distribution links the static MSVC runtime. Assets are copied to a sibling Assets directory after the game build.

## Linux

Install Git, Python 3.12+, GCC/Clang, GNU Make and development packages. Ubuntu 24.04 example:

```bash
sudo apt-get update
sudo apt-get install -y git python3 build-essential libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev
bash Scripts/Linux/Setup.sh
bash Scripts/Linux/Build.sh Debug
bash Scripts/Linux/Test.sh Debug
bash Scripts/Linux/Run.sh Debug
bash Scripts/Linux/Package.sh Distribution
```

Output: `Bin/linux/x64/<Configuration>/SnakeGame`. Runtime needs compatible X11/OpenGL/audio libraries. It is a native X11 build; no Windows binary is used.

## macOS

Install Xcode command-line tools, Git and Python 3.12+. Frameworks are supplied by the Apple SDK; Apple Clang compiles Raylib and the application natively.

```bash
xcode-select --install
bash Scripts/macOS/Setup.sh
bash Scripts/macOS/Build.sh Debug
bash Scripts/macOS/Test.sh Debug
bash Scripts/macOS/Run.sh Debug
bash Scripts/macOS/Package.sh Distribution
```

The scripts select ARM64 on an arm64 host and x64 otherwise. `SNAKE_ARCH=ARM64` or `SNAKE_ARCH=x64` explicitly selects a target, which requires appropriate native compiler support. Output: `Bin/macosx/<architecture>/<Configuration>/SnakeGame`. Packaging produces an architecture-specific unsigned `.app` bundle. It is neither notarized nor a universal binary.

## Reproducibility and packages

Raylib 5.5 is pinned to `c1ab645ca298a2801097931d1079b10ff7eb9df8`. Setup rejects a mismatched checkout instead of overwriting it. Premake5 beta8 release downloads are SHA-256 checked in Scripts/setup.py. No dependencies are downloaded at runtime. Unix generation uses beta8's `gmake` action.

Packages appear under `Dist/Snake-<system>-<architecture>` and as a ZIP (Windows) or tar.gz (Unix). They contain the native game, Assets, README, build notes and license notices; test executables and intermediate build files are omitted. The game resolves assets relative to its executable, including inside the macOS bundle. Writable preferences use APPDATA on Windows, Library/Application Support on macOS, and XDG_CONFIG_HOME or ~/.config on Linux.

Run `python Tools/GenerateAssets.py` to reproduce all original sprite/menu artwork and WAV audio without network access. The normal setup performs this automatically.

Local verification and platform limitations are recorded in Progress.md. No signing, notarization or universal compatibility is claimed.
