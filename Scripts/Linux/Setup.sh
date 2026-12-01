#!/usr/bin/env bash
source "$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)/unix-common.sh"
python3 "$ROOT/Scripts/setup.py"
