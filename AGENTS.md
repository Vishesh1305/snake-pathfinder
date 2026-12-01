# Repository instructions

Read PROMPT.md for acceptance requirements and Documentation/Progress.md for current status.
Use C++20, Raylib, and Premake5 exclusively; keep SnakeCore independent of graphics/audio.
Public headers live in include/ and implementations in mirrored src/ directories.
Preserve PROMPT.md and unrelated user changes. Do not commit, push, or publish without instruction.
Use deterministic seeded simulation, bounded searches, integer grid coordinates, and RAII resources.
Build: Scripts/Windows/Build.ps1; tests: Scripts/Windows/Test.ps1. Unix equivalents live in Scripts/Linux and Scripts/macOS.
Test core changes headlessly; report actual platform verification separately from configured CI.
Update Documentation/Progress.md after integration. Do not claim unexecuted checks passed.
