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
