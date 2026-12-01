# Implementation plan

0. Discover repository and tools; establish shared interfaces and ownership.
1. Build infrastructure: pinned Raylib/Premake, four targets, native scripts and CI; validate project generation.
2–5. Implement grid generation, Snake rules, BFS/DFS/Dijkstra, and survival AI; validate native headless tests.
6–8. Integrate responsive desktop UI, playback, original assets/audio and persistence; build and exercise application.
9. Run regression and bounded simulation checks, package, review requirements and document verification limits.

Completion requires working source and passing local builds/tests. Other platforms must be identified as configured until actually executed.

Status: phases 0–9 implemented and locally integrated. Windows build/test/package, genuine screenshot review and live UI checks passed. Evidence and acceptance checklist are in DeliveryReport.md. macOS/Linux native verification remains configured but unexecuted.
