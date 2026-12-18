# Progress

Phase: 9 complete for local Windows delivery; other native platforms await verification.

Repository initially contained only untracked PROMPT.md, preserved unchanged. Tools: Git 2.55.0, Premake 5.0.0-beta8, Visual Studio 18 Community/MSVC 14.51, Python 3.12.

Completed: infrastructure, core gameplay, four environments, three search algorithms, weighted terrain, survival AI, full custom UI, search playback, settings, original sprite/menu assets and nine audio files, CI configuration and packaging scripts.

Relevant files: include/Core/Simulation.h, src/Core/Simulation.cpp, Tests/CoreTests.cpp, src/App/*.cpp, premake5.lua, Scripts/, Tools/GenerateAssets.py.

Verified:
- Native Windows Debug, Release and Distribution builds passed.
- Optimized direct MSVC core test and Premake Debug/Release/Distribution tests passed: 241,735 checks, 17,982 movement ticks across 12 deterministic scenarios per run.
- Real graphical smoke session exited zero; OpenGL/Intel UHD 770 and WASAPI initialized; all sprites, artwork, music and effects loaded; screenshot inspected.
- Windows package generated under Dist/ and launched successfully from Render/ as a different working directory.
- Premake Linux x64 and macOS ARM64 generation checked; native builds unverified.
- Python setup/package/asset scripts compile successfully.

Issues found and fixed: Win32/Raylib static library link order, terminal automatic-restart scheduling/audio, UI keyboard interaction gating, telemetry overlap, absolute screenshot export/high-DPI capture and menu artwork aspect ratio. Final framebuffer captures inspected at 1600x1050 physical pixels / 125% DPI. Live UI pause, dropdown, DFS switch, paused movement step, safe maze generation, main menu and clean exit verified.

Environment limitation: sandboxed symbol-enabled MSVC compilation failed C1902/PDB manager mismatch; approved outside-sandbox build succeeded. Debug long-run tests passed (roughly 124 CPU seconds versus about 2.6 seconds optimized). No CI runs have been submitted. macOS/Linux runtime, sanitizers and display/audio failure injection unverified.

Pending external verification: native Linux/macOS hosts and hosted CI. No blocker remains for delivered Windows application. Full acceptance and limitation report: Documentation/DeliveryReport.md.
Next actionable task: run configured CI when authorized to push; inspect native results on Linux and both Mac architectures. Project licensing remains an owner decision.

## Automatic route highlighting update

Automatic mode now always renders the current fruit route immediately, with a cyan connecting line and filled/outlined grid cells. It bypasses exploration-playback completion and the manual path preference; manual assistance remains togglable with P. Missing routes display the search failure rather than a stale path. File: src/App/Application.cpp.

Verified updated Windows Debug/Release/Distribution builds and a real Release smoke session at 125% DPI, including visual inspection of Render/automatic-path.png with animated exploration active. Refreshed portable package. Core logic is unchanged; existing core test results above remain applicable, without an unnecessary rerun for this rendering change.

## Manual assistance and randomized startup update

- Exploration/frontier overlays now start disabled on every launch, including when an old settings file enables them. They remain an explicit session-only opt-in.
- Manual P opens a modal chooser for BFS (optimal edge count) or Dijkstra (optimal terrain cost). Active play pauses while choosing and resumes afterward; cancel/hide preserve the appropriate prior state. DFS remains available for automatic experiments, never labeled optimal manual assistance.
- Manual routes and highlighted cells render immediately, independent of search playback. Paused/stopped inspection does not cover a found route with a central status banner.
- P now uses the press-event queue as well as held-state detection, so quick taps between frames work.
- Each app launch selects a fresh obstacle-field seed, visible/editable in World. The core remains deterministic for a supplied seed; restart keeps the selected layout.
- Corrected Windows DPI layout/input dimensions after resizing and capped oversized saved window sizes to the current monitor.

Verified latest Debug/Release/Distribution builds without warnings; reran Release tests: 241,735 checks passed and 17,982 movement ticks. Live UI verified quick P opening the modal, BFS and Dijkstra selection, immediate highlighted routes with overlays off, safe stopped-map regeneration, clean close, and distinct obstacle layouts across successive launches. Package refreshed after documentation updates. macOS/Linux native execution remains unverified.

## Pre-commit ignore review

Reviewed .gitignore and added stray native binaries/intermediates, IDE state, Python caches/virtual environments and OS metadata. Verified 29 exclusion cases and 27 required-file cases using Git's own ignore engine. All 67 commit candidates are source, assets, scripts, configuration, documentation or genuine screenshots; README links resolve and no generated outputs or ignored files are already tracked. Raylib checkout is clean at the pinned commit and is restored by setup rather than committed. Release suite rerun passed all 241,735 checks. No staging or commit was performed.

README now features the user-provided Render/render.gif at the top. Verified the referenced file exists; documentation-only change, no build required.

## VGP230 rubric alignment and approach HUD (2026-12-17, macOS)

Brought the project in line with the VGP230 "AI-Powered Snake" rubric while keeping BFS, DFS and Dijkstra. Map of every requirement to code and tests: Documentation/RubricMap.md. Agent context: CLAUDE.md (imports AGENTS.md).

- Core: diamond hotzones (5 centre, -1 per step to 1) replace random 1/3/5 weights; AI power-up (every 2nd fruit, 10 s elapsed time, resets on a second one, input ignored, state kept on return); power-up AI always plans with Dijkstra and executes only the first step of a fresh plan; planner blocks the tail; target = cheaper of fruit and power-up; `compareAlgorithms()` for the HUD.
- App: header mode badge with countdown bar and score, countdown arc on the head, mode-change banner, power-up sprite, hotzone heat colours and COST 1-5 legend, target ring with remaining cost/moves tag, fewest-moves route as dots, Approach panel (target, next move and cost, cost-left bar, live BFS/DFS/Dijkstra table with verdicts, detour savings), U key drops a power-up, `--smoke-power-up` capture flag. Interactive launches enable hotzones.

Verified on macOS 26 (Apple Silicon, Apple clang, Premake 5.0.0-beta8, Raylib 5.5 pinned commit via Scripts/macOS/Setup.sh): Release and Debug builds without warnings; Release and Debug tests pass, 364,024 checks (17,982 replay ticks unchanged). Real graphical smoke sessions (automatic, power-up, menu) captured at 2560x1680 framebuffer / 2.0 DPI and inspected.

Not yet verified: live keyboard play of the new features (U, steering lock during AI, expiry hand-back) in an interactive window; Windows/Linux builds of these changes.

### Road-sign interface redesign (2026-12-17)
Game HUD and main menu redesigned around road-sign vernacular (the AI is a route planner): asphalt board, green/blue guide signs for mode and the next target, orange Detour sign when no route exists, work-zone orange hotzones, yellow lane dashes for the fewest-moves route, stop-sign octagon on a crash. Typeface: Overpass Regular and ExtraBold (SIL OFL 1.1, Assets/Fonts with license), rasterised at 96 px with mipmaps; raylib's default font is the fallback. The old always-visible control panel is now a settings drawer (Settings button or Tab) with Play / Map / Sound tabs, plain-language labels, segmented choices and switches; the search visualiser is folded away by default. The main menu shows a live Dijkstra autopilot preview on its own random map and supports arrow keys and Enter. Interactive games use a lighter obstacle field (10% of cells instead of 18%) and every new game (menu or R) gets a fresh random map; Space retries the same map. Core defaults and tests are unchanged. New capture flag: `--smoke-drawer [0|1|2]`.

Verified on macOS (Apple Silicon): Release and Debug builds without warnings; Release tests pass, 364,024 checks; smoke captures of the menu, the power-up HUD, automatic mode and all three drawer tabs inspected. Not verified: live mouse/keyboard interaction with the drawer, crash/paused overlays (not reachable in smoke mode), Windows/Linux.

Font loading builds the atlas with raylib's skyline packer: LoadFontEx's default packer under-sized the ExtraBold atlas at 96 px and dropped [ \ ] ^. The remaining log warning about '|' being taller than the font size is harmless; the UI never draws it.

Review fixes: a crash during a power-up now ends the countdown (new test, 364,025 checks); a manual game waits while the settings drawer is open (the autopilot keeps driving); building a new map no longer shows a stale mode banner; Esc and Tab release the map number field and close the drawer; the font loader frees its glyphs if the texture upload fails; stale docs updated.

Build note: on rebuilds the post-build asset copy nests into Bin/.../Assets/Assets when the folder already exists; delete Bin/<platform>/<arch>/<config>/Assets before rebuilding after asset changes.

Media: Render/render.gif re-recorded with the power-up, hotzones and road-sign HUD (1200 px wide, about 15 fps, 4.9 MB). The older Render screenshots were removed.

Windows CI: the windows-2025 job failed on every push at the Distribution build with "'xcopy' is not recognized". Build.ps1 ran Launch-VsDevShell on each call, and the CI step calls it three times in one shell, growing PATH each time. Initialize-VSEnvironment in Scripts/Windows/Common.ps1 now skips the launch when VSCMD_VER is already set. Not yet verified: it needs a push to run the Windows job.
