#!/usr/bin/env bash
source "$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)/unix-common.sh"
build
python3 "$ROOT/Scripts/package.py" --configuration "$CONFIGURATION" --arch "$ARCH"
