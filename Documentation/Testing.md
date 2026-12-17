# Verification

The native SnakeTests executable links only SnakeCore and requires no display or audio device. It covers algorithm contracts, deterministic generation, gameplay and bounded automatic runs. Tests must validate actual path edges and costs rather than a particular incidental optimal route.

Run Scripts/Windows/Test.ps1 or `bash Scripts/Linux/Test.sh` or `bash Scripts/macOS/Test.sh` after building the desired configuration. See Progress.md for executed results, compiler, configuration and outstanding checks.

Graphical smoke mode: `SnakeGame --smoke-test <absolute-screenshot.png> --smoke-frames 120`. Add `--smoke-menu` to capture the main menu, or `--smoke-power-up` for a manual game with an active AI power-up (HUD capture). Add `--smoke-drawer 0|1|2` to capture the settings drawer on its Play, Map or Sound tab. This runs a short real graphical session, captures a genuine framebuffer image and exits without writing preferences. It does not replace manual testing of every UI control, resizing, audio hardware and high-DPI displays.

Configured CI is evidence of intended automation only until a workflow actually runs. Native Windows execution cannot verify Linux/macOS binaries. Long-running simulation outcomes may legitimately end in collision or no legal move; test invariants and liveness rather than indefinite survival.

## Demonstration fixtures

`Tests/CoreTests.cpp` contains reproducible executable maps and occupancy fixtures:

| Example | Expected behavior |
|---|---|
| Empty 8x6, (0,0) to (7,5) | BFS takes 12 edges |
| Empty 8x6, (0,0) to (0,5) | East-first DFS returns a longer route than BFS's 5 edges |
| Vertical partition at x=4 with y=4 opening | Uniform BFS/Dijkstra detour takes 15 edges |
| Weighted 5x3 with three heavy center cells | BFS 4 edges/cost16; Dijkstra 6 edges/cost6 |
| Full partition | Unreachable goal reported without an endless search |
| 7x5 single-row corridor | Six-edge corridor traversal |
| Square snake with head adjacent to tail | Tail entry permitted when moving; rejected while growing |
| Enclosed fruit with open cells around head | AI chooses legal survival fallback |
| Fully surrounded head | Graceful game-over rather than illegal movement |
| Hotzones on 12x10, 24x20, 48x36 (6 seeds each) | Costs 1..5, neighbours differ by at most 1, launch corridor cost 1 |
| 9x5 with a 3x3 cost-5 block, head (1,2), fruit (7,2) | BFS 6 moves/cost 18; Dijkstra 10 moves/cost 10; power-up AI never enters the block |
| Power-up eaten, then time elapsed | AI for 10 s, input ignored, paused time not counted, second power-up resets, state kept on return |
| Body ending beside the head, fruit behind the tail | Planner treats the tail as an obstacle and routes around it |

The UI's Demonstration world provides a serpentine detour environment; the other small fixtures are automated demonstrations in the test target.
