# SNAKE / PATHFINDER

![Genuine Windows gameplay capture](Render/gameplay.png)

A native C++20 arcade game and interactive graph-search laboratory. Play manually or watch a Snake controller use breadth-first search, depth-first search, or Dijkstra's algorithm while showing the explored cells, frontier and discovered route.

The application uses Raylib 5.5, a custom Raylib interface, Premake5 5.0.0-beta8, and a graphics-independent simulation library. Windows x64, Linux x64, and macOS x64/ARM64 have native build configurations. See [verification status](Documentation/Progress.md) for what has actually run.

Features include seeded obstacle fields and mazes, weighted terrain, bounded reachable fruit placement, collision and growth rules, pause and single-step controls, continuous automatic runs, recorded exploration playback, search measurements, persistent preferences/high score, original pixel art and synthesized music/effects.

## Build

Windows prerequisites: Visual Studio 2022 or 2026 with **Desktop development with C++**, a Windows SDK, Git, and Python 3.12 or newer. Setup uses an installed Premake beta8 or downloads the pinned release with a SHA-256 check.

```powershell
./Scripts/Windows/Setup.ps1
./Scripts/Windows/Build.ps1
./Scripts/Windows/Test.ps1
./Scripts/Windows/Run.ps1
```

Linux prerequisites: Git, Python 3.12+, a C++20 GCC/Clang toolchain, GNU Make, OpenGL and X11 development packages. macOS prerequisites: Git, Python 3.12+, and Xcode command-line tools. Setup and native build/test/run/package scripts are supplied under `Scripts/Linux/` and `Scripts/macOS/`; exact commands and required packages are listed in [BuildAndDeployment.md](Documentation/BuildAndDeployment.md).

```bash
# Linux; replace Linux with macOS on a Mac
bash Scripts/Linux/Setup.sh
bash Scripts/Linux/Build.sh Debug
bash Scripts/Linux/Test.sh Debug
bash Scripts/Linux/Run.sh Debug
```

Raylib is retrieved at an exact commit under `Vendor/raylib`, built from source and statically linked. Dependencies are never downloaded during gameplay. Premake is the only project build definition.

## Controls

| Input | Action |
|---|---|
| WASD / arrows | Manual direction; one buffered turn per movement tick |
| P | Choose an optimal path algorithm in manual mode |
| Space | Pause / resume |
| R | Restart |
| Escape | Pause / menu |
| F11 | Borderless fullscreen |

Use the control panel for algorithm selection, manual/automatic mode, start/stop, paused simulation steps, independent simulation and exploration speeds, exploration playback, map settings, and audio levels. Regenerating a map resets the run safely. Terrain weights affect navigation cost, while movement ticks remain uniform.

Automatic mode always displays the current route to the fruit with a cyan line and highlighted grid cells. It updates with every movement tick independently of exploration playback. When no fruit route exists, the status explains the search failure while the controller attempts survival movement.

In manual mode, press **P** (or **Choose path algorithm**) to pause and choose **BFS** for the fewest moves or **Dijkstra** for the lowest terrain cost. The route appears immediately, including its highlighted cells. The dialog also lets you hide assistance. DFS remains an explicitly nonoptimal automatic-mode experiment.

Exploration/frontier overlays start off on every launch and can be enabled explicitly for that session. Each launch starts with a fresh random obstacle-field seed; inspect or edit the seed in World to reproduce a layout. Restart preserves the current seed for retrying the same board.

## Algorithms and AI

All three searches use four neighboring cells and deterministic traversal. Paths contain both endpoints; displayed length counts **edges**, and cost sums the destination-cell cost of each edge.

| Search | Result | Time | Extra space |
|---|---|---|---|
| BFS | Fewest moves on an unweighted grid | O(V + E) | O(V) |
| DFS | A discovered route; may be longer | O(V + E) | O(V) |
| Dijkstra | Lowest nonnegative traversal cost | O((V + E) log V) | O(V + E) |

The visualization records frontier snapshots after expansions. Recording and storing this educational trace adds work and storage beyond the algorithm-only bounds above. Execution time measures the actual search including trace recording; animation and drawing are separate.

A shortest route minimizes edges; a lowest-cost route minimizes terrain weights; a discovered route is any reconstructed search route. Collision-free navigation accounts for the current obstacles and body. Survival-aware navigation also examines the space and tail connectivity after a candidate move. The automatic controller replans each tick, validates the next step and falls back to legal space-seeking movement. These heuristics do **not** guarantee indefinite survival.

## Repository

```text
include/Core/   src/Core/    Simulation and search contracts/implementation
include/App/    src/App/     Application, UI, resources and preferences
Tests/                      Headless native behavioral tests
Assets/                     Original artwork and actual WAV files
Tools/GenerateAssets.py     Reproducible asset generation
Scripts/                    Native setup/build/test/run/package scripts
Documentation/              Architecture, decisions, plan, progress and verification
Render/                     Genuine captured application media
premake5.lua                Authoritative four-target build
```

`SnakeCore` has no Raylib dependency. `SnakeGame` links it with the source-built `Raylib` static library. `SnakeTests` exercises the same core without a graphics or audio device. See [architecture](Documentation/Architecture.md), [tests](Documentation/Testing.md), and [implementation decisions](Documentation/Decisions.md).

## Assets, licensing and limitations

Original sprites and nine audio files are reproducible with Python's standard library. Their provenance is recorded in [Assets/CREDITS.md](Assets/CREDITS.md). Raylib retains its bundled zlib license and third-party notices. Project source and original-asset licensing remain the owner's decision; no blanket project license has been selected.

Native cross-platform CI is configured, but configuration alone is not a successful CI run. Local graphical smoke testing cannot establish behavior on every display, DPI setting or audio device. Verification evidence and remaining limitations are maintained in [Progress.md](Documentation/Progress.md).
