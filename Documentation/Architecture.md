# Architecture

SnakeCore owns grid generation, immutable navigation searches, gameplay and survival decisions. It has no Raylib dependency. SnakeGame owns input, rendering, recorded search playback, assets, audio and preferences. SnakeTests exercises the same core used by the application.

```mermaid
flowchart LR
  Input --> Simulation
  Simulation --> Navigation
  Navigation --> SearchResult
  Simulation --> Renderer
  SearchResult --> Playback
  Playback --> Renderer
```

Coordinates are integer cells. Rendering is independent of discrete movement ticks. Every AI move is revalidated; a recorded search is visualization data, never authority for future movement.

## Core contracts

Grid owns row-major costs: zero is impassable, positive values are destination-cell navigation weights. Grid generation clamps dimensions, reserves a launch corridor and removes disconnected islands in a bounded connectivity pass. Fruit placement enumerates candidates, preferring the head's reachable region, so near-full boards cannot cause retry loops.

Search accepts immutable grid/occupancy snapshots, a start, a goal and an optional forbidden first cell. The blocked origin is allowed because it represents the current snake head. Results contain endpoints, movement-edge count, summed edge cost excluding the origin, expanded cells, frontier snapshots, failure reason and steady-clock duration. Snapshot recording is included in measured search time, drawing/playback is excluded.

Simulation owns authoritative integer body positions, one pending manual turn, current fruit, status and seeded randomness. A candidate tail cell is legal only when the tail vacates and the move does not grow. Route search and the AI survival scoring are distinct: the latter simulates one candidate move and evaluates reachable space and tail connectivity. Future route steps are never blindly executed.

```mermaid
stateDiagram-v2
  [*] --> Stopped
  Stopped --> Running: Start
  Running --> Paused: Pause
  Paused --> Running: Resume
  Paused --> Paused: Single tick
  Running --> GameOver: Collision or no legal move
  Running --> Victory: Board complete
  GameOver --> Running: Restart or automatic restart
  Victory --> Running: Restart or automatic restart
  Running --> Stopped: Stop
  Paused --> Stopped: Stop
```

## Application resources

The graphical application resolves assets relative to Raylib's executable-directory API. A resource owner loads textures, fonts, sounds and streamed music once and unloads them before closing audio/window subsystems. Missing assets use geometric/default-font fallbacks; missing audio hardware leaves the game usable. Preferences use platform user-data directories, finite numeric parsing and bounded values.

The event loop handles input, accumulates fixed movement ticks, advances the recorded expansion cursor and renders at a target 60 FPS. Search invalidation follows resets, algorithm switches and movement. Pause freezes simulation while allowing search playback. No threads or blocking animation delays are used.
