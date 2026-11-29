#!/bin/sh
# Regression test: PROTO_S3_GET must preserve valid 200 statuses when body
# is NULL, and must send len = -1 with no body for non-200 responses.

set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
TMPDIR="$ROOT/.temp/tarsnap-kivaloo-2/get-null-test"
mkdir -p "$TMPDIR"

CFLAGS="-D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700"
INCS="-I$ROOT -I$ROOT/libcperciva/util -I$ROOT/libcperciva/aws"
INCS="$INCS -I$ROOT/libcperciva/events -I$ROOT/libcperciva/http"
INCS="$INCS -I$ROOT/libcperciva/netbuf -I$ROOT/libcperciva/network"
INCS="$INCS -I$ROOT/lib/logging -I$ROOT/lib/proto_s3"
INCS="$INCS -I$ROOT/lib/s3 -I$ROOT/lib/wire"

c99 $CFLAGS '-DCPUSUPPORT_CONFIG_FILE="cpusupport-config.h"' \
    '-DAPISUPPORT_CONFIG_FILE="apisupport-config.h"' $INCS \
    -o "$TMPDIR/probe" "$ROOT/tests/s3-get-null-body-harness.c" \
    "$ROOT/liball/liball.a" \
    "$ROOT/liball/optional_mutex_normal/liball_optional_mutex_normal.a" \
    -Wl,--allow-multiple-definition -lrt

out=$(timeout 20 "$TMPDIR/probe")
echo "$out"
printf '%s\n' "$out" | grep -q '^normal status=200 len=5 body=ptr$'
printf '%s\n' "$out" | grep -q '^empty status=200 len=0 body=NULL$'
printf '%s\n' "$out" | grep -q '^big status=200 len=4294967295 body=NULL$'
printf '%s\n' "$out" | grep -q '^missing status=404 len=4294967295 body=NULL$'
printf '%s\n' "$out" | grep -q '^badt status=0 len=4294967295 body=NULL$'
