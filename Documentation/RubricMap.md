# VGP230 rubric map

Each rubric requirement, where it lives in the code, and how to show it. Tests are in
`Tests/CoreTests.cpp` (`rubric()` holds the VGP230-specific checks).

## 3.1 Base Snake game (15)
| Requirement | Implementation | Evidence / demo |
|---|---|---|
| Resizable grid | Settings > Map: width/height, then "Build this map" | `environments()`, hotzone test on 12x10, 24x20, 48x36 |
| Keyboard control | WASD / arrows, `Simulation::requestDirection` | `gameplay()` buffered turn, reversal rejected |
| Fruit, growth, score | `Simulation::tick`, `spawnFruit` | "fruit growth score" |
| Body and wall collisions | `Simulation::legal` | wall, obstacle, self collision checks |
| Game over and restart | `Status::GameOver`, stop-sign overlay; Space retries the map, R builds a new one | "wall collision records run" |

## 3.2 AI power-up (15)
| Requirement | Implementation | Evidence / demo |
|---|---|---|
| Starts in Human mode | `aiControlled()` false in Manual Game | "game starts in human mode" |
| Distinct power-up, never on the snake | Pulsing blue "AI" diamond, `spawnPowerUp` (free reachable cell, not on fruit) | "power-up on a free cell"; spawns after every 2nd fruit; **U** drops one for the demo |
| Eating it starts 10 s of AI | `powerUpRemaining = powerUpDuration` in `tick` | "power-up starts AI for 10 s" |
| Player input ignored | `requestDirection` returns while `aiControlled()`; app skips steering keys | "AI executes the first step of a fresh plan; input ignored" |
| Keeps collecting fruit | Target re-chosen in every `refreshPath` | weighted scenario reaches the fruit |
| Returns control, keeps state | `elapse` ends AI; body, score unchanged | "return keeps score, length and position" |
| Second power-up resets to 10 s | Same assignment on every power-up | "second power-up resets the countdown" |
| Mode + countdown, elapsed time | Header sign `Autopilot 7.4 s` (blue; green "You're steering" in human mode) + bar, arc around head, banner on switch; `elapse(dt)` | "countdown uses elapsed seconds", "paused time does not count" |

## 3.3 Weighted grid and hotzones (15)
| Requirement | Implementation | Evidence / demo |
|---|---|---|
| Integer costs 1..5 in game data | `Grid::costs`, read by `search` | "hotzone cost range 1..5" |
| Hotzone gradient | `generateGrid`: diamond, 5 at centre, -1 per step; count scales with area (`hotzoneCount`) | "hotzone gradient steps by 1", "hotzone centers placed" |
| Visible with legend | Heat colours + cost numbers on cells; COST 1..5 scale under the board | screenshots |
| Traversable, no speed/score effect | Costs only feed search; ticks uniform | movement rules unchanged |
| Consistent after resize | Regenerated with the grid | tests on three sizes |

## 3.4 Pathfinding (30)
| Requirement | Implementation | Evidence / demo |
|---|---|---|
| Head is start, body incl. tail blocked | `Simulation::obstacles` | "planner blocks the tail but not the head", "route goes around the tail" |
| Legal moves only | 4-neighbour search, `forbiddenFirst` = neck | "first-step reversal constraint" |
| Lowest total cost | Dijkstra (`search`), power-up AI forced to Dijkstra (`activeAlgorithm`) | "cheapest route detours around the hotzone": BFS 6 moves / cost 18 vs Dijkstra 10 moves / cost 10 |
| Replan every step, execute one step | `tick` calls `refreshPath`, takes `route.path[1]` | "AI executes the first step of a fresh plan" |
| Retarget after eating | `refreshPath` picks the cheaper of fruit / power-up every step | guide sign under the board names the current target |
| Unreachable target | Legal space-seeking move (`chooseMove`), else normal game over | "unreachable fruit: legal fallback move", "no legal fallback terminates gracefully" |

Extra (student's own): BFS and DFS remain selectable. The route-finder table under the board runs all three
searches from the current state toward the same target every step and labels each
result OPTIMAL / LOWEST COST / FEWEST MOVES / NOT OPTIMAL.

## 3.5 Visual feedback (5)
Header sign (mode, countdown, score); guide sign under the board (target, arrow for the
next move, moves and cost left, next cell cost, cost-paid bar; orange Detour sign when
no route exists); route-finder table with verdicts and the detour saving; blue chosen
route + target sign; yellow lane dashes for the fewest-moves route when it differs;
cell cost 1..5 legend. Settings live in a drawer (Settings button or Tab).

## 6 Demo script
1. Manual Game: play, eat fruit, show score and growth; hit a wall, press R.
2. Press **U** (or eat 2 fruits) and take the power-up: the header sign turns blue, 10 s countdown.
3. Watch it collect fruit; when a hotzone sits between head and fruit the table says
   "Dijkstra pays N less by driving M extra moves" and the yellow dashes show the shorter route.
4. Eat a second power-up while AI: countdown jumps back to 10.0 s. Let it expire.
5. Settings > Map: change grid size, Build this map; hotzones and legend scale with it.
6. Unreachable fruit: Pause + Step near a closed pocket; the status line shows the
   search failure and the snake takes a legal move.
