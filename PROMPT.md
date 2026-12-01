# PROJECT: SNAKE | PATHFINDING SIMULATION

## 1. Mission

Act as an autonomous senior software engineering team responsible for designing, implementing, testing, and delivering a complete cross-platform Snake game and interactive pathfinding simulation.

The application must combine traditional Snake gameplay with real-time visualization of graph traversal and pathfinding algorithms.

The final product must be:

- Fully functional.
- Visually polished.
- Architecturally clean.
- Cross-platform.
- Reproducible from a clean repository.
- Educationally demonstrable.
- Maintainable and extensible.
- Appropriately documented.

This is an implementation task. Do not merely provide instructions, code snippets, architectural proposals, or an implementation plan.

Work directly within the repository and deliver the actual application.

---

## 2. Technical Environment

The following technology choices are mandatory:

| Component | Requirement |
|---|---|
| Language | Modern C++20 |
| Graphics | Raylib |
| Build system | Premake5 |
| Primary development OS | Windows |
| Windows compiler | MSVC |
| macOS compiler | Apple Clang |
| Linux compiler | GCC or Clang |
| UI | Raygui or custom Raylib UI |
| Audio | Raylib Audio API |
| Version control | Git |
| Architecture | Modular C++ |
| Testing | Automated native C++ tests |

### Target platforms

- Windows x64.
- macOS Apple Silicon ARM64.
- macOS Intel x64.
- Linux x64.

Use native builds for each operating system.

Do not assume a Windows executable can run natively on macOS or Linux.

Do not introduce CMake as a competing project build system. Premake5 must remain the authoritative build configuration.

Choose compatible, stable versions of dependencies and pin them to specific versions or commits.

---

## 3. Repository Discovery and Context Engineering

Before implementation:

1. Inspect the current working directory and repository structure.
2. Inspect the Git status and preserve all existing user changes.
3. Discover and follow applicable `AGENTS.md` instructions.
4. Read existing README files, build configurations, project documentation, and relevant source code.
5. Identify existing dependencies, assets, tools, and architectural conventions.
6. Verify the available compiler, Premake version, Git installation, operating system, and execution capabilities.
7. Identify conflicts, missing dependencies, and environmental limitations.
8. Establish the implementation architecture and dependency graph.
9. Create a phased implementation plan with explicit completion criteria.

Do not assume the repository is empty. Adapt to its actual state.

### Persistent context

Create or maintain:

- `AGENTS.md`
- `Documentation/Architecture.md`
- `Documentation/ImplementationPlan.md`
- `Documentation/Decisions.md`
- `Documentation/Progress.md`
- `Documentation/Testing.md`
- `Documentation/BuildAndDeployment.md`

Each document must serve a distinct purpose.

`AGENTS.md` must contain concise repository-wide instructions covering architecture, coding conventions, build commands, testing procedures, and development restrictions.

`Progress.md` must maintain:

- Current implementation phase.
- Completed tasks.
- Pending tasks.
- Relevant files.
- Verified functionality.
- Latest build and test results.
- Known issues.
- Next actionable task.

### Context recovery protocol

After context compaction, interruption, or agent handoff:

1. Read applicable `AGENTS.md`.
2. Read `Progress.md`.
3. Read relevant architectural decisions.
4. Inspect Git status and affected files.
5. Resume from the last verified implementation state.

Do not restart the project or repeat completed investigations unnecessarily.

Keep persistent documentation concise, factual, and synchronized with the implementation.

---

## 4. Required Repository Structure

Maintain explicit separation between headers and source files using root-level `include/` and `src/` directories.

Use the following structure as the architectural baseline:

```text
Snake/
├── .github/
│   └── workflows/
│       └── build-and-test.yml
├── .gitignore
├── .gitattributes
├── .editorconfig
├── .clang-format
├── AGENTS.md
├── README.md
├── LICENSE
├── premake5.lua
│
├── include/
│   ├── Core/
│   ├── Game/
│   ├── Entities/
│   ├── Grid/
│   ├── AI/
│   ├── Pathfinding/
│   ├── Rendering/
│   ├── UI/
│   ├── Audio/
│   ├── Resources/
│   └── Utilities/
│
├── src/
│   ├── Core/
│   ├── Game/
│   ├── Entities/
│   ├── Grid/
│   ├── AI/
│   ├── Pathfinding/
│   ├── Rendering/
│   ├── UI/
│   ├── Audio/
│   ├── Resources/
│   ├── Utilities/
│   └── main.cpp
│
├── Assets/
│   ├── Sprites/
│   ├── Textures/
│   ├── Fonts/
│   ├── UI/
│   ├── Audio/
│   │   ├── Music/
│   │   └── SFX/
│   └── CREDITS.md
│
├── Vendor/
│   ├── raylib/
│   └── raygui/
│
├── Scripts/
│   ├── Windows/
│   ├── macOS/
│   └── Linux/
│
├── Tests/
│   ├── Pathfinding/
│   ├── Gameplay/
│   ├── Grid/
│   └── Simulation/
│
├── Documentation/
│   ├── Architecture.md
│   ├── ImplementationPlan.md
│   ├── Decisions.md
│   ├── Progress.md
│   ├── Testing.md
│   └── BuildAndDeployment.md
│
├── Render/
├── Build/
├── Bin/
└── Bin-Int/
```

Do not create empty directories, unnecessary abstractions, or placeholder classes merely to satisfy this proposed structure.

Mirror the relevant directory organization between `include/` and `src/`.

Generated build files, binaries, intermediate files, and IDE-specific user files must be excluded from Git.

Do not assign an arbitrary license to existing user-owned code. Preserve existing licensing decisions and document any unresolved licensing requirements.

---

## 5. Build System and Cross-Platform Infrastructure

### 5.1 Premake5

Create a maintainable Premake5 workspace supporting:

- Debug configuration.
- Release configuration.
- Distribution configuration.
- Platform-specific architectures.
- Platform-specific compiler settings.
- Platform-specific linking.
- Separate intermediate and executable output directories.
- Automated asset deployment.
- Dependency include directories.
- Compiler warning configuration.
- Application and test targets.

Prefer the following logical build targets:

- `Raylib`: Third-party static library.
- `SnakeCore`: Platform-independent game and simulation library.
- `SnakeGame`: Graphical executable.
- `SnakeTests`: Headless automated test executable.

Keep `SnakeCore` independent of Raylib wherever practical so gameplay and algorithms can be tested without opening a window.

### 5.2 Dependency management

Raylib must not require a global installation.

Use a reproducible dependency strategy, such as pinned Git submodules or pinned source downloads.

Requirements:

- Pin all dependency versions.
- Preserve third-party license files.
- Build Raylib from source for the target platform.
- Prefer static linking where appropriate.
- Do not download dependencies during normal gameplay.
- Make setup scripts idempotent.
- Avoid absolute machine-specific paths.
- Verify dependency integrity where feasible.
- Document required system packages separately from bundled dependencies.

If Raygui is used, ensure compatibility with the selected Raylib version and configure its implementation exactly once.

### 5.3 Windows

Support:

- Visual Studio with MSVC.
- Windows x64.
- Automated Visual Studio project generation.
- Debug and Release builds.
- Correct Windows system library linking.

Provide scripts for:

- Setup.
- Project generation.
- Building.
- Running tests.
- Launching the game.
- Packaging the game.

### 5.4 macOS

Support:

- Apple Silicon.
- Intel-based Macs.
- Apple Clang.
- Required Apple frameworks.
- Native compilation of Raylib and its dependencies.
- Premake-supported project generation.
- Correct executable-relative asset loading.

Provide executable shell scripts for setup, generation, building, testing, launching, and packaging.

Where practical, produce a native `.app` bundle for distribution.

Do not require Windows-specific tools on macOS.

### 5.5 Linux

Support:

- GCC or Clang.
- Linux x64.
- GNU Make project generation through the supported Premake action.
- Required graphics, windowing, threading, and audio system dependencies.

Document prerequisites for Ubuntu or Debian-based distributions.

Provide shell scripts for setup, generation, building, testing, launching, and packaging.

Use the supported generator commands for the pinned Premake5 version instead of assuming outdated action names.

### 5.6 Portability rules

- Use standard C++ filesystem facilities.
- Use exact-case header and asset paths.
- Avoid Windows-only APIs in shared code.
- Avoid compiler-specific language extensions.
- Avoid platform-dependent data assumptions.
- Isolate necessary platform-specific behavior.
- Support paths containing spaces.
- Do not rely on the current working directory for locating assets.
- Store writable settings and save data outside read-only installation directories.
- Handle missing audio devices and display initialization failures gracefully.

A clean checkout must be buildable using documented prerequisites and the provided setup scripts.

---

## 6. Software Architecture

Use a modular architecture with clearly defined responsibilities.

Recommended systems:

| System | Responsibility |
|---|---|
| Application | Initialization, main loop, shutdown |
| Game | Game rules and state coordination |
| GameState | Menu, playing, paused, stopped, game over, victory |
| Snake | Position, direction, body, growth |
| Fruit | Position and consumption |
| Grid | Occupancy, dimensions, cell information |
| MazeGenerator | Obstacle generation and validation |
| Pathfinding | Search algorithms and result generation |
| SnakeAI | Automatic movement and survival decisions |
| Renderer | Game world presentation |
| UI | Menus, controls, settings, statistics |
| AssetManager | Resource loading, ownership, cleanup |
| AudioManager | Music and sound effects |
| Settings | Persistent application preferences |
| Statistics | Gameplay and algorithm measurements |

These are responsibility boundaries, not a mandate to create a separate class for every minor operation.

### Architecture constraints

- Separate gameplay logic from rendering.
- Separate pathfinding from AI decision-making.
- Separate simulation state from visualization state.
- Separate input processing from movement execution.
- Prefer composition over inheritance.
- Use RAII for resource ownership.
- Apply const correctness.
- Use appropriate value semantics.
- Avoid unnecessary dynamic allocation.
- Avoid excessive global state.
- Avoid unnecessary design patterns.
- Avoid circular dependencies.
- Avoid monolithic source files.
- Avoid duplicated functionality.

Use integer grid coordinates as the authoritative gameplay representation.

Floating-point coordinates should be used for rendering and visual interpolation, not collision rules.

`main.cpp` must remain a minimal application entry point.

Do not introduce an ECS, custom game engine, scripting language, networking layer, or unnecessary framework.

---

## 7. Core Gameplay

Implement a complete grid-based Snake game.

### Requirements

- Snake head, body, and tail.
- Configurable grid dimensions.
- Grid-based movement.
- Fruit spawning and consumption.
- Snake growth.
- Score and high-score tracking.
- Static obstacles.
- Maze-like environments.
- Wall collisions.
- Obstacle collisions.
- Self-collisions.
- Direction reversal prevention.
- Pause and resume.
- Restart.
- Game-over handling.
- Victory and board-completion handling.

### Simulation timing

Use a fixed simulation timestep or equivalent discrete movement-tick architecture.

Rendering must remain independent of snake movement frequency.

The application should target smooth 60 FPS rendering while allowing the simulation speed to be adjusted independently.

Implement interpolation where appropriate without changing authoritative grid positions.

Prevent rapid keyboard inputs from allowing illegal direction reversals within the same movement tick.

### Fruit spawning

Fruit must never spawn:

- Outside the grid.
- On an obstacle.
- Inside the snake.
- In an inaccessible region when a reachable alternative exists.

Fruit placement must terminate reliably even when the board is nearly full.

Do not use unbounded random retry loops.

Handle situations where no valid fruit position remains.

---

## 8. Manual Mode

The user controls the snake using WASD or arrow keys.

### Controls

| Input | Action |
|---|---|
| W / Up | Move up |
| A / Left | Move left |
| S / Down | Move down |
| D / Right | Move right |
| P | Toggle pathfinding assistance |
| Space | Pause or resume |
| R | Restart |
| Escape | Pause or return to menu |

When the user presses `P`:

1. Calculate a valid path from the snake's head to the fruit using the currently selected algorithm.
2. Render that path on the grid.
3. Update the path when the relevant game state changes.
4. Account for obstacles, walls, snake occupancy, and legal movement rules.
5. Clearly communicate when no valid route exists.

Pathfinding assistance must not take control away from the player.

For BFS and Dijkstra, display the shortest valid path under the applicable movement-cost model.

For DFS, display the discovered valid path and explicitly indicate that it is not guaranteed to be shortest.

---

## 9. Automatic Simulation Mode

In automatic mode, the snake must navigate independently using the selected pathfinding algorithm.

### Simulation lifecycle

1. Observe the current game state.
2. Locate the fruit.
3. Generate a navigation representation.
4. Execute the selected pathfinding algorithm.
5. Evaluate the resulting path.
6. Select a legal movement.
7. Advance the snake.
8. Consume fruit when reached.
9. Increase snake length.
10. Spawn the next fruit.
11. Recalculate as necessary.
12. Continue the simulation.

### Required AI behavior

Implement:

- Dynamic path recalculation.
- Obstacle awareness.
- Snake body awareness.
- Moving-tail consideration.
- Immediate reversal prevention.
- Dead-end detection.
- Reachable-space evaluation.
- Basic survival heuristics.
- Legal fallback movement.
- Tail-following where appropriate.

A cell occupied by the current tail may become available on the next movement tick if the tail moves and the snake is not growing.

Model this behavior correctly.

Before consuming fruit, evaluate whether the resulting snake configuration creates an obvious trap where practical.

Do not blindly execute an entire previously calculated route.

Validate the next movement against the current authoritative game state.

When no valid fruit route exists, attempt a safe fallback movement.

When no legal movement remains, terminate the current run gracefully and display the reason.

### Continuous simulation

Provide:

- Start.
- Stop.
- Pause.
- Resume.
- Reset.
- Single-step simulation while paused.
- Automatic restart toggle.
- Adjustable simulation speed.

Automatic restart should allow the simulation to continue across multiple runs until explicitly stopped.

Preserve appropriate aggregate statistics across automatic restarts.

Do not claim that shortest-path algorithms or basic survival heuristics guarantee indefinite survival.

Distinguish the pathfinding algorithm from the survival strategy in both code and documentation.

---

## 10. Pathfinding Algorithms

Implement all algorithms from scratch using standard C++ data structures.

External pathfinding libraries are prohibited.

### 10.1 Breadth-First Search (BFS)

Implement:

- FIFO queue.
- Visited-node tracking.
- Parent tracking.
- Path reconstruction.
- Deterministic neighbor traversal.
- Shortest-path calculation on an unweighted graph.

### 10.2 Depth-First Search (DFS)

Implement:

- Explicit stack-based traversal.
- Visited-node tracking.
- Parent tracking.
- Path reconstruction.
- Deterministic neighbor traversal.

Avoid recursive DFS to prevent unnecessary recursion-depth limitations.

DFS must remain genuine DFS.

Do not replace DFS with BFS, exhaustive shortest-path enumeration, or another algorithm while labeling it DFS.

### 10.3 Dijkstra's Algorithm

Implement:

- Min-priority queue.
- Distance tracking.
- Edge relaxation.
- Parent tracking.
- Path reconstruction.
- Non-negative movement costs.
- Correct handling of stale priority queue entries.

### 10.4 Shared pathfinding contract

Provide a common interface for all algorithms.

The input must include the relevant immutable navigation state, start position, destination, and traversal constraints.

The result must include:

- Algorithm identifier.
- Path-found status.
- Reconstructed path.
- Exploration order.
- Visited-node count.
- Path length.
- Total traversal cost.
- Execution duration.
- Failure reason where applicable.

Use `std::chrono::steady_clock` for execution measurements.

Measure actual search execution separately from rendering and exploration animation.

Define path length consistently as the number of movement edges, not the number of coordinates.

### 10.5 Algorithm semantics

- Use four-directional movement.
- Do not allow diagonal movement.
- Use deterministic tie-breaking where practical.
- Handle invalid coordinates safely.
- Handle unreachable goals.
- Handle start-equals-goal correctly.
- Avoid stale pathfinding results.

BFS and Dijkstra must return equivalent optimal path lengths on uniform-cost grids.

DFS must return a valid discovered route but is not required to return the shortest route.

### 10.6 Weighted terrain

Include an optional weighted-terrain mode to make the distinction between BFS and Dijkstra educationally meaningful.

For example:

| Terrain | Traversal cost |
|---|---:|
| Normal | 1 |
| Difficult | 3 |
| Heavy | 5 |
| Obstacle | Impassable |

BFS minimizes movement count.

Dijkstra minimizes total traversal cost.

Display path length and cost separately.

Document whether terrain costs represent abstract navigation costs or affect actual snake movement timing. Do not silently mix these concepts.

---

## 11. Algorithm Visualization

Provide visually clear, educational representations of:

- Unvisited cells.
- Frontier cells.
- Expanded cells.
- Final reconstructed path.
- Start position.
- Goal position.
- Obstacles.
- Snake occupancy.
- Weighted terrain.

### Visualization modes

**Instant mode**

Calculate the path immediately and display the final result.

**Animated exploration mode**

Visualize the algorithm's exploration order incrementally.

**Single-step mode**

Allow the user to advance the algorithm visualization one exploration step at a time.

The visualization must not block the main application loop.

Do not implement visualization using blocking delays or sleep calls.

Avoid introducing unnecessary threading. An incremental search or recorded exploration sequence is sufficient where appropriate.

Prevent outdated visualization data from being displayed after algorithm changes, maze regeneration, game resets, or significant state changes.

Provide a legend explaining all visualization colors.

---

## 12. Maze and Grid Generation

Support the following environment types:

1. Empty arena.
2. Random obstacle field.
3. Procedurally generated maze.
4. Predefined demonstration maps.
5. Optional weighted-terrain arena.

Provide configurable:

- Grid size.
- Obstacle density.
- Maze complexity.
- Random seed.

Use a deterministic random number generator when a seed is supplied.

Validate generated environments before gameplay begins.

Ensure:

- The initial snake placement is legal.
- Initial movement is possible.
- Sufficient navigable space exists.
- Fruit can be placed in an appropriate region.
- Maps do not immediately produce unavoidable failure.

Prevent map regeneration from modifying obstacles underneath an active snake.

Reset the simulation safely when necessary.

Avoid endless generation retries.

Include predefined test maps demonstrating:

- BFS shortest-path behavior.
- DFS non-optimal behavior.
- Dijkstra weighted-path behavior.
- Unreachable fruit.
- Narrow corridors.
- Dynamic snake occupancy.
- Survival fallback behavior.

---

## 13. User Interface and UX

Create a polished desktop application with a cohesive modern retro-futuristic arcade aesthetic.

Do not deliver an interface that resembles a default Raylib example.

### Main menu

- Manual Game.
- Automatic Simulation.
- Settings.
- Controls.
- Credits.
- Exit.

### In-game layout

Divide the interface into:

- Header.
- Primary game viewport.
- Simulation control panel.
- Statistics panel.
- Visualization legend.
- Status and keyboard-shortcut bar.

### Mandatory controls

- Manual/Automatic mode selector.
- Pathfinding algorithm dropdown.
- BFS option.
- DFS option.
- Dijkstra option.
- Start button.
- Stop button.
- Pause/Resume button.
- Restart button.
- Simulation single-step button.
- Simulation speed slider.
- Exploration speed slider.
- Path visualization toggle.
- Exploration visualization toggle.
- Automatic restart toggle.
- Maze type selector.
- Generate maze button.
- Obstacle density control.
- Weighted terrain toggle.
- Random seed input.
- Music volume slider.
- Sound effects volume slider.

Controls must reflect actual application state and be disabled when their actions are invalid.

Prevent UI interactions from accidentally triggering gameplay input.

### Statistics panel

Display real values for:

- Current score.
- High score.
- Snake length.
- Fruits consumed.
- Selected algorithm.
- Nodes explored.
- Path length.
- Path cost.
- Algorithm execution time.
- Average search duration.
- Current simulation status.
- Completed simulation runs.
- Simulation duration.
- FPS.

Do not populate statistics using fabricated values.

### Responsive layout

Support:

- Resizable windows.
- Minimum usable window dimensions.
- Fullscreen or borderless mode.
- Different display resolutions.
- High-DPI displays.
- Aspect-ratio-aware grid scaling.

Do not hardcode the entire interface around one resolution.

Maintain readable typography and appropriately sized UI controls.

### Accessibility

- Do not rely exclusively on color to communicate game state.
- Maintain sufficient contrast.
- Provide readable text labels.
- Include mute controls.
- Display available keyboard shortcuts.

---

## 14. Art Direction and Asset Pipeline

Establish a consistent visual direction before acquiring or creating assets.

### Art direction

Use a premium retro-futuristic arcade simulation aesthetic.

Recommended characteristics:

- Dark navy or charcoal backgrounds.
- Emerald or cyan snake visuals.
- Distinctive fruit sprites.
- Textured or stylized maze walls.
- Subtle grid lines.
- Restrained glow effects.
- Clear pathfinding overlays.
- Consistent typography.
- Smooth transitions and visual feedback.

The visualization layer must remain readable over gameplay assets.

### Required visual assets

Create or obtain:

- Snake head sprites.
- Snake body sprites.
- Snake corner sprites.
- Snake tail sprites.
- Fruit sprites.
- Obstacle textures.
- Background textures.
- UI icons.
- Menu artwork.
- Suitable fonts.
- Optional application icon.

Correctly rotate and orient snake sprites based on neighboring body segments.

Use texture filtering appropriate to the chosen art style.

Provide visual feedback for:

- Fruit consumption.
- Snake growth.
- Game over.
- Victory.
- UI interaction.
- Simulation start and stop.

Avoid effects that obscure algorithm visualization.

### Asset sourcing

Potential sources:

- Kenney: https://kenney.nl/assets
- OpenGameArt: https://opengameart.org/
- Itch.io asset packs: https://itch.io/game-assets
- Freesound: https://freesound.org/

Only acquire assets whose redistribution rights and licensing terms can be verified.

Prefer CC0, public-domain, permissively licensed, or original assets.

Do not bypass account restrictions, access restrictions, or licensing requirements.

If network access or asset acquisition is unavailable, generate original procedural assets locally.

Procedurally generated assets must be intentional, visually cohesive, and suitable for the finished application.

Do not leave broken asset references or unfinished placeholder art.

### Asset attribution

For every third-party asset, record:

- File name.
- Asset title.
- Creator.
- Original source URL.
- License.
- Required attribution.
- Modifications, if any.

Maintain `Assets/CREDITS.md`.

Do not invent sources, authors, URLs, or licenses.

### Resource management

Implement centralized resource ownership.

Load resources once where appropriate.

Release textures, fonts, music, sounds, and other Raylib resources before shutting down their associated subsystems.

Provide reasonable fallback behavior when an asset cannot be loaded.

---

## 15. Audio Design

Integrate original or properly licensed music and sound effects.

### Music

- Main menu music.
- Gameplay background music.
- Ambient simulation music where appropriate.

Music should loop correctly and remain unobtrusive during long-running simulations.

### Sound effects

- Fruit consumption.
- Menu selection.
- Button interaction.
- Simulation start.
- Simulation stop.
- Game over.
- Victory.

Use subtle, rate-limited audio for repeated actions.

Do not play sounds for every expanded pathfinding node by default.

### Audio system

Implement:

- Master volume.
- Music volume.
- Sound effects volume.
- Mute.
- Music switching.
- Correct streamed music updates.
- Resource cleanup.
- Graceful behavior when no audio device is available.

Prefer portable audio formats supported by the selected Raylib version.

If suitable licensed audio cannot be obtained, generate original synthesized audio and include the actual audio files.

---

## 16. Settings and Persistence

Persist appropriate user preferences locally.

Include:

- Music volume.
- Sound effects volume.
- Master volume.
- Window preferences.
- Selected algorithm.
- Simulation speed.
- Visualization settings.
- High score.
- Automatic restart preference.

Use a simple, human-readable configuration format.

Avoid introducing a database or large serialization dependency.

Handle missing, corrupted, outdated, or invalid configuration files gracefully.

Use appropriate platform-specific writable application data locations.

Never require administrator privileges for normal gameplay or settings storage.

---

## 17. Testing Strategy

Create a headless automated C++ test target.

Use a lightweight test framework or a minimal reliable test harness.

Tests must not require a graphical window or audio device.

### Pathfinding tests

- Empty grid.
- Known shortest-path length.
- Obstacle avoidance.
- Invalid start or destination.
- Unreachable destination.
- Start equals destination.
- Correct path reconstruction.
- Deterministic traversal.
- BFS and Dijkstra equivalence on uniform grids.
- Dijkstra correctness on weighted grids.
- DFS valid-path behavior.
- Correct path length and cost.
- Snake occupancy constraints.

### Gameplay tests

- Snake initialization.
- Legal movement.
- Direction reversal prevention.
- Growth.
- Fruit consumption.
- Score updates.
- Fruit placement.
- Wall collisions.
- Obstacle collisions.
- Self-collisions.
- Moving-tail behavior.
- Growth-time tail occupancy.
- Full-board handling.
- Restart.
- Pause behavior.

### Simulation tests

- Automatic route following.
- Dynamic replanning.
- Invalidated paths.
- Algorithm switching.
- Dead-end handling.
- No-path handling.
- Legal fallback movement.
- Automatic restart.
- Deterministic simulation replay.
- Long-running simulation stability.

Run bounded simulations across multiple deterministic seeds.

Verify that every executed AI movement respects game rules.

Do not interpret legitimate game-over outcomes as implementation failures.

### Resource and performance testing

Where supported, use:

- Compiler warnings.
- AddressSanitizer.
- UndefinedBehaviorSanitizer.
- Debug assertions.
- Memory and resource lifetime checks.

Investigate defects instead of suppressing warnings or disabling failing tests.

---

## 18. Cross-Platform Continuous Integration

Create a GitHub Actions workflow that builds and tests the project across supported operating systems.

Include:

- Windows with MSVC.
- macOS with Apple Clang.
- Linux with GCC or Clang.

Where runner availability permits, validate both macOS architectures.

The workflow must:

1. Check out the repository.
2. Retrieve pinned dependencies.
3. Install required platform prerequisites.
4. Install or retrieve the pinned Premake5 version.
5. Generate native project files.
6. Build the application.
7. Build the test target.
8. Execute headless tests.
9. Upload build artifacts where appropriate.

Use current, supported runner labels and action versions.

Keep CI permissions minimal.

Do not require credentials or secrets for standard builds.

Never fabricate successful CI results.

Distinguish between:

- Locally verified builds.
- CI-verified builds.
- Configured but unverified platforms.
- Platforms with known build failures.

---

## 19. Implementation Phases

Execute the following phases in dependency order.

### Phase 0: Discovery and Planning

- Repository inspection.
- Toolchain verification.
- Context documentation.
- Architecture.
- Dependency strategy.
- Implementation plan.

### Phase 1: Project Infrastructure

- Premake workspace.
- Dependency integration.
- Cross-platform build filters.
- Setup scripts.
- Application and test targets.
- Minimal graphical application.
- Initial CI configuration.

### Phase 2: Gameplay Foundation

- Grid.
- Snake.
- Fruit.
- Movement timing.
- Collision detection.
- Scoring.
- Manual gameplay.
- Gameplay tests.

### Phase 3: Environment System

- Obstacle placement.
- Maze generation.
- Seeded randomness.
- Map validation.
- Demonstration maps.

### Phase 4: Pathfinding

- Shared algorithm interface.
- BFS.
- DFS.
- Dijkstra.
- Weighted terrain.
- Metrics.
- Algorithm tests.

### Phase 5: Automatic Simulation

- AI controller.
- Dynamic pathfinding.
- Tail occupancy handling.
- Survival heuristics.
- Continuous simulation.
- Simulation tests.

### Phase 6: Visualization and UI

- Path overlay.
- Exploration visualization.
- Single-step controls.
- Menus.
- Algorithm dropdown.
- Statistics.
- Responsive layout.

### Phase 7: Asset and Audio Integration

- Art direction.
- Visual asset acquisition or generation.
- Sprite rendering.
- Fonts.
- Music.
- Sound effects.
- Asset attribution.

### Phase 8: Persistence and Polish

- Settings.
- High scores.
- Visual transitions.
- Feedback effects.
- Accessibility.
- Error handling.

### Phase 9: Verification and Packaging

- Complete test execution.
- Regression testing.
- Long-running simulations.
- Cross-platform build verification.
- Distribution packaging.
- Documentation.
- Final acceptance review.

### Phase completion protocol

At the end of every phase:

1. Review the changes.
2. Build affected targets.
3. Execute relevant tests.
4. Fix introduced defects.
5. Verify acceptance conditions.
6. Update `Progress.md`.
7. Record significant decisions.
8. Continue to the next phase.

Do not stop after producing a plan.

Do not postpone all testing until final implementation.

---

## 20. Agent Orchestration

If the Codex environment supports subagents, use specialized agents for independent work.

| Agent | Responsibility |
|---|---|
| Architect | System boundaries and interfaces |
| Build Engineer | Premake, dependencies, platform support, CI |
| Gameplay Engineer | Snake, fruit, grid, game rules |
| Algorithm Engineer | BFS, DFS, Dijkstra, search tests |
| AI Engineer | Automatic controller and survival logic |
| UI Engineer | Interface and visualization |
| Asset Engineer | Art, audio, licensing |
| QA Engineer | Tests and independent verification |
| Documentation Engineer | Technical documentation and README |

The primary agent remains responsible for integration and final correctness.

Before parallel implementation:

- Establish shared interfaces.
- Define dependencies.
- Assign explicit file ownership.
- Define deliverables.
- Establish acceptance criteria.

Parallelize independent tasks only.

Do not allow multiple agents to modify the same files concurrently without coordination.

Provide each agent with only the relevant project context.

Avoid sending the entire repository or master prompt to every agent unnecessarily.

Use structured handoffs containing:

- Task.
- Files owned.
- Required interfaces.
- Implementation constraints.
- Verification requirements.
- Result summary.
- Remaining issues.

If subagents are unavailable, execute these responsibilities sequentially.

Do not introduce additional agent infrastructure unless it materially improves execution.

---

## 21. Context and Execution Efficiency

Optimize for useful implementation progress rather than excessive planning.

### Context management

- Use targeted repository searches.
- Read only files relevant to the current task.
- Avoid repeatedly scanning unchanged files.
- Maintain concise persistent implementation state.
- Reuse established architectural decisions.
- Avoid duplicate documentation.
- Do not regenerate working code unnecessarily.

### Execution management

- Group related edits.
- Run targeted tests during implementation.
- Run broader regression tests at integration boundaries.
- Diagnose errors using actual compiler and test output.
- Avoid repeated unsuccessful commands without changing the approach.
- Prefer simple verified solutions over speculative abstractions.

### Decision-making

Make reasonable engineering decisions autonomously when requirements are unspecified.

Record consequential decisions and their rationale.

Do not request approval for routine implementation details.

If an environmental restriction blocks a task, complete all independent work and clearly document the blocker.

Never bypass environment permissions or sandbox restrictions.

---

## 22. Coding Standards

Follow consistent modern C++ practices.

- Prefer meaningful names.
- Use scoped enumerations.
- Apply const correctness.
- Use standard containers appropriately.
- Use RAII.
- Use strong types where beneficial.
- Avoid raw owning pointers.
- Avoid unnecessary inheritance.
- Avoid magic numbers.
- Avoid duplicated logic.
- Avoid excessively long functions.
- Prefer explicit ownership.
- Keep public interfaces small.
- Maintain consistent formatting.
- Preserve existing user-authored code and comments unless a necessary modification requires otherwise.

Comments should explain non-obvious reasoning, mathematical logic, platform behavior, or architectural constraints.

Do not add comments that merely restate the code.

Prioritize readability and demonstrability.

A student should be able to inspect the code and explain the underlying implementation.

---

## 23. Performance Requirements

Target smooth 60 FPS rendering on ordinary desktop hardware.

Ensure:

- Rendering remains independent of simulation timing.
- Pathfinding is not unnecessarily executed every rendered frame.
- Navigation updates occur when relevant state changes.
- Exploration animation is non-blocking.
- Resource loading does not occur repeatedly in the render loop.
- Memory usage remains bounded during long simulations.
- UI remains responsive at high simulation speeds.
- Search metrics reflect actual execution.

Do not introduce multithreading, custom allocators, SIMD, or complex optimization strategies without measured justification.

Measure before optimizing.

---

## 24. Distribution and Packaging

Produce reproducible distribution configurations.

### Windows

- Native executable.
- Required assets.
- Required license notices.
- Portable distribution directory or ZIP archive.

### macOS

- Native executable or application bundle.
- Required assets.
- Required license notices.
- Architecture-specific distribution where necessary.

### Linux

- Native executable.
- Required assets.
- Required license notices.
- Documented runtime system dependencies.
- Portable directory or archive where feasible.

The packaged game must locate assets correctly regardless of the launch directory.

Do not include unnecessary development files, intermediate files, or test binaries in distribution packages.

Do not claim code signing, notarization, or universal compatibility unless verified.

---

## 25. Documentation

Create a professional README with:

- Project name and overview.
- Gameplay screenshots or GIFs, when genuinely captured.
- Feature list.
- Technology stack.
- Supported operating systems.
- System prerequisites.
- Setup instructions.
- Windows build instructions.
- macOS build instructions.
- Linux build instructions.
- Gameplay controls.
- Simulation controls.
- Algorithm explanations.
- Repository structure.
- Architecture overview.
- Test execution instructions.
- Asset attribution.
- Known limitations.

If an authentic gameplay GIF is captured, display it prominently at the beginning of the README.

Store genuine captured media in `Render/`.

Do not fabricate gameplay screenshots or claim mockups represent the running application.

### Technical documentation

Include Mermaid diagrams where useful for:

- Application lifecycle.
- Game-state transitions.
- Simulation update cycle.
- Pathfinding data flow.
- AI decision-making.
- Resource ownership.
- System dependencies.

Document algorithm time and space complexities.

Explain the difference between:

- Shortest path.
- Lowest-cost path.
- Discovered path.
- Collision-free path.
- Survival-aware navigation.

Clearly explain why DFS is not inherently optimal and why shortest-path navigation alone cannot guarantee indefinite Snake survival.

---

## 26. Definition of Done

The project is complete only when the following requirements are implemented and verified, or when specific verification limitations are explicitly documented.

### Infrastructure

- [ ] Premake5 workspace.
- [ ] Separate `include/` and `src/` directories.
- [ ] Pinned dependencies.
- [ ] Reproducible setup.
- [ ] Windows build configuration.
- [ ] macOS build configuration.
- [ ] Linux build configuration.
- [ ] Debug, Release, and Distribution configurations.
- [ ] Automated test target.
- [ ] Cross-platform CI configuration.

### Gameplay

- [ ] Manual mode.
- [ ] Automatic mode.
- [ ] Snake movement and growth.
- [ ] Fruit generation.
- [ ] Obstacle collisions.
- [ ] Self-collisions.
- [ ] Maze generation.
- [ ] Game-over handling.
- [ ] Victory handling.
- [ ] Pause, resume, restart, and stop.

### Algorithms

- [ ] BFS.
- [ ] DFS.
- [ ] Dijkstra.
- [ ] Runtime algorithm switching.
- [ ] Algorithm dropdown.
- [ ] P-key pathfinding assistance.
- [ ] Animated exploration.
- [ ] Single-step visualization.
- [ ] Weighted terrain.
- [ ] Accurate pathfinding metrics.
- [ ] Dynamic replanning.
- [ ] Moving-tail handling.
- [ ] Survival fallback.

### Presentation

- [ ] Main menu.
- [ ] Responsive game interface.
- [ ] Consistent visual direction.
- [ ] Actual visual assets.
- [ ] Actual music files.
- [ ] Actual sound effects.
- [ ] Audio settings.
- [ ] Persistent preferences.
- [ ] High-score tracking.
- [ ] Asset attribution.

### Quality

- [ ] Relevant automated tests pass.
- [ ] No known critical gameplay defects.
- [ ] No unfinished core implementations.
- [ ] Resource ownership is correct.
- [ ] Long-running simulation tested.
- [ ] README complete.
- [ ] Architecture documentation complete.
- [ ] Build documentation complete.
- [ ] Verification limitations disclosed.

---

## 27. Final Delivery Report

After completing implementation, provide a concise, evidence-based report containing:

1. Implementation summary.
2. Final repository structure.
3. Completed features.
4. Significant architectural decisions.
5. Dependency versions.
6. Windows build and execution commands.
7. macOS build and execution commands.
8. Linux build and execution commands.
9. Automated test results.
10. Cross-platform verification matrix.
11. Asset and audio licensing summary.
12. Known limitations.
13. Remaining blockers.
14. Completed acceptance checklist.

Clearly distinguish:

- Implemented.
- Locally verified.
- CI verified.
- Configured but unverified.
- Blocked.

Do not fabricate execution logs, test results, screenshots, performance measurements, or platform compatibility claims.

---

## 28. Non-Negotiable Execution Instructions

- Implement the application rather than merely describing it.
- Continue through all implementation phases.
- Work autonomously within available permissions.
- Preserve existing unrelated user work.
- Do not silently remove requirements.
- Do not replace requested algorithms with different algorithms.
- Do not hardcode fake statistics.
- Do not leave core functionality as TODOs.
- Do not introduce unnecessary dependencies.
- Do not ignore failed builds or tests.
- Do not use destructive Git operations.
- Do not publish, push, or create external releases without explicit authorization.
- Do not claim cross-platform verification without evidence.
- Prefer complete, tested functionality over unnecessary complexity.

Begin by inspecting the repository, verifying the development environment, establishing persistent context, and creating the implementation plan.

Then proceed directly with implementation.