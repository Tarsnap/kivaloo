#!/bin/sh
# Regression test: bench_tick must account for every elapsed second, including
# seconds with no operations (server stalls).

set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
TMPDIR="$ROOT/.temp/tarsnap-kivaloo-2/bench-stall-test"
mkdir -p "$TMPDIR"

c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 \
    -I"$ROOT/libcperciva/util" -I"$ROOT/lib/bench" \
    -o "$TMPDIR/probe" "$ROOT/tests/bench-stalled-seconds-harness.c" \
    "$ROOT/liball/liball.a" \
    "$ROOT/liball/optional_mutex_normal/liball_optional_mutex_normal.a" -lrt

out=$(timeout 20 "$TMPDIR/probe")
echo "$out"
printf '%s\n' "$out" | grep -q '^tick\[0\]=1001$'
printf '%s\n' "$out" | grep -q '^tick\[1\]=999$'
printf '%s\n' "$out" | grep -q '^tick\[2\]=0$'
printf '%s\n' "$out" | grep -q '^tick\[3\]=0$'
printf '%s\n' "$out" | grep -q '^tick\[4\]=0$'
printf '%s\n' "$out" | grep -q '^done=1 mean=400 median=0$'
