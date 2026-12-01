# Pinned dependencies

- Raylib 5.5: `c1ab645ca298a2801097931d1079b10ff7eb9df8`, https://github.com/raysan5/raylib, zlib license. Retrieved into ignored Vendor/raylib by setup. Includes GLFW and other bundled libraries with notices in the source tree.
- Premake 5.0.0-beta8: https://github.com/premake/premake-core/releases/tag/v5.0.0-beta8, BSD 3-Clause. Official release downloads are verified against SHA-256 digests embedded in Scripts/setup.py.

No global Raylib installation is needed. Setup verifies the Raylib checkout commit without resetting modified dependency files. Third-party notices are collected into packages.
