@AGENTS.md

# VGP230 final project context

This repository is the VGP230 (LaSalle College Vancouver, Fall 2026) final project,
"AI-Powered Snake". The course rubric is the grading source; PROMPT.md is the
original build spec and stays unchanged. Where they differ, the rubric wins.

- Rubric: `~/Desktop/VGP230_Fall_2026_Final_Project.md` (outside the repo).
- Requirement -> code -> evidence map: `Documentation/RubricMap.md`. Keep it current
  when behaviour changes.
- Presentation: Thursday 2026-12-17, 18:00, live on campus, from this repo.

## Non-negotiables
- Keep all three searches (BFS, DFS, Dijkstra) selectable and visible. They are the
  student's extra work; never remove or merge them.
- The power-up AI must stay minimum-cost: it always plans with Dijkstra
  (`Simulation::activeAlgorithm`), whatever the dropdown shows.
- Planning blocks the whole body including the tail (`Simulation::obstacles`); the
  head is the start. Step cost = cost of the entered cell; start not counted.
- Replan immediately before every AI step and execute only the first step.
- Power-up time is elapsed gameplay seconds (`Simulation::elapse`), never frames.
- Hotzones: diamond, cost 5 centre, -1 per orthogonal step to 1. Costs live in
  `Grid::costs` (0 = wall from obstacle maps, a separate extra feature).
- SnakeCore has no raylib. HUD/rendering lives in `src/App/Application.cpp`.
- UI language: road signs (asphalt, guide-sign green, autopilot blue, work-zone orange,
  lane yellow), Overpass font, sentence-case labels. Settings live in a drawer.
- After asset changes, delete `Bin/<platform>/<arch>/<config>/Assets` before building
  (the post-build copy nests into an existing folder).

## macOS commands (Apple Silicon)
```
bash Scripts/macOS/Setup.sh            # pinned raylib 5.5 + premake beta8
bash Scripts/macOS/Build.sh Release
bash Scripts/macOS/Test.sh Release
bash Scripts/macOS/Run.sh Release
Bin/macosx/ARM64/Release/SnakeGame --smoke-test out.png --smoke-power-up   # HUD capture (add --smoke-drawer 0|1|2)
```

## Git
The student does all commits and pushes. Do not commit, push or publish unless asked.
