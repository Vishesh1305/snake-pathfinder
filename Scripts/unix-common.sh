#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
ARCH="${SNAKE_ARCH:-$(if [[ "$(uname -m)" == arm64 ]]; then echo ARM64; else echo x64; fi)}"
SYSTEM="$(if [[ "$(uname -s)" == Darwin ]]; then echo macosx; else echo linux; fi)"
CONFIGURATION="${1:-Debug}"
case "$CONFIGURATION" in Debug|Release|Distribution) ;; *) echo 'Expected Debug, Release or Distribution' >&2; exit 2;; esac
PREMAKE="$ROOT/Vendor/premake/premake5"
if [[ ! -x "$PREMAKE" ]]; then PREMAKE="$(command -v premake5 || true)"; fi
generate() {
    [[ -n "$PREMAKE" ]] || { echo 'Run Setup.sh first' >&2; exit 1; }
    (cd "$ROOT" && "$PREMAKE" "--target-arch=$ARCH" gmake)
}
build() {
    generate
    local jobs
    jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"
    make -C "$ROOT/Build" "config=$(printf '%s' "$CONFIGURATION" | tr '[:upper:]' '[:lower:]')" "-j$jobs"
}
