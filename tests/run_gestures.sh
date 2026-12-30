#!/bin/sh
# DS345 gesture test runner, 2026-12-30.
set -eu

bin=$(mktemp)
trap 'rm -f "$bin"' EXIT HUP INT TERM
cc -std=c99 -Wall -Wextra -Werror tests/test_gestures.c -o "$bin"
"$bin"
