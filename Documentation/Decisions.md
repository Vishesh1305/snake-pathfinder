# Decisions

- C++20 core shared by graphical application and dependency-free native tests.
- Custom Raylib UI avoids an additional UI dependency.
- Deterministic recorded expansions with frontier snapshots support nonblocking truthful playback.
- Terrain costs are abstract navigation weights; movement ticks remain uniform.
- Original procedural sprites and synthesized WAV files avoid unverifiable third-party asset licenses.
- Project source licensing remains an owner decision; do not assign a blanket license.
- Windows explicitly orders the Raylib archive before Win32 imports to resolve overlapping CloseWindow/PlaySound names correctly. MSVC runtime is linked statically for portable packages.
- Smoke captures read actual framebuffer dimensions through rlgl, avoiding Raylib 5.5's extra DPI scaling in its screenshot helper. Smoke mode exports to an absolute path and never saves preferences.
- Automatic routes are always shown immediately with highlighted cells, independently of manual assistance preferences or recorded exploration playback. Per-tick replanning can otherwise reset playback before a route ever becomes visible.
- Manual assistance chooses between BFS and Dijkstra through a pause-safe dialog. DFS remains in the automatic laboratory because it cannot promise an optimal route. All enabled routes render immediately; exploration is a separate, session-only opt-in.
- Randomize obstacle seeds in the application at launch, leaving seeded core generation unchanged for reproducible tests and manually supplied seeds.
- VGP230 rubric (2026-12-17): the course rubric governs grading; PROMPT.md is kept unchanged. Map in Documentation/RubricMap.md.
- Weighted terrain is now hotzones (diamond, 5 at centre, -1 per step to 1, count = area/160 clamped 1..6) instead of random 1/3/5 cells, so the cost gradient is progressive. Interactive launches enable it by default; the World toggle still turns it off.
- AI power-up: spawns after every 2nd regular fruit in the manual game (U drops one for demos), lasts 10 s of elapsed running time (paused time does not count), resets on a second power-up, and plans with Dijkstra regardless of the selected algorithm so its route is always minimum-cost. It follows the route's first step strictly; the space-seeking survival heuristic is used only when no route exists. Automatic Simulation keeps its original survival-weighted controller and the selected algorithm.
- Route planning blocks the whole body including the tail, as the rubric requires; movement legality still lets the head enter a vacating tail cell.
- The planner targets whichever of fruit and power-up has the cheaper route (fewer moves for BFS), then the other measure.
- All three searches stay. The approach HUD reruns BFS, DFS and Dijkstra toward the current target whenever the planner searches, for an honest side-by-side comparison.
- UI redesign (2026-12-17): road-sign visual language and Overpass typeface; settings moved into a drawer opened by a button so the play view is calmer; R now builds a new random map (Space retries the same one); interactive obstacle density lowered to 10% in the app only, so core defaults and deterministic tests are unchanged.
