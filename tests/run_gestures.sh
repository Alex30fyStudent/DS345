#!/bin/sh
# DS345 gesture test runner, 2026-12-30. Also checks tests/vectors.json
# (after a wanted change: tests/run_gestures.sh write).
set -eu

bin=$(mktemp)
trap 'rm -f "$bin"' EXIT HUP INT TERM
cc -std=c99 -Wall -Wextra -Werror tests/test_gestures.c -o "$bin"
"$bin"
cc -std=c99 -Wall -Wextra -Werror tests/vectors.c -o "$bin"
if [ "${1:-}" = write ]; then "$bin" > tests/vectors.json; fi
"$bin" | tr -d '\r' > "$bin.json"
tr -d '\r' < tests/vectors.json | cmp - "$bin.json"
rm -f "$bin.json"
