#!/usr/bin/env bash
source "$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)/unix-common.sh"
"$ROOT/Bin/$SYSTEM/$ARCH/$CONFIGURATION/SnakeTests"
