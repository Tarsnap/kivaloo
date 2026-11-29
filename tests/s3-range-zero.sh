#!/bin/sh
# Regression test: a zero-length S3 RANGE must never build a Range header.
#
# The harness compiles the real s3/dispatch.c with the request reader stubbed
# to return a single PROTO_S3_RANGE request with len == 0, and with asprintf
# wrapped to record whether a "bytes=" Range header was formatted.

set -e

cd "$(dirname "$0")/../s3"

TMPDIR=../.temp/tarsnap-kivaloo-2/zero-range-test
mkdir -p "$TMPDIR"

INCS="-I.. -I ../libcperciva/aws -I ../libcperciva/events"
INCS="$INCS -I ../libcperciva/http -I ../libcperciva/netbuf"
INCS="$INCS -I ../libcperciva/network -I ../libcperciva/util"
INCS="$INCS -I ../lib/logging -I ../lib/proto_s3 -I ../lib/s3 -I ../lib/wire"

c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 \
    '-DCPUSUPPORT_CONFIG_FILE="cpusupport-config.h"' \
    '-DAPISUPPORT_CONFIG_FILE="apisupport-config.h"' \
    $INCS -o "$TMPDIR/probe" ../tests/s3-zero-range-harness.c \
    ../liball/liball.a \
    ../liball/optional_mutex_normal/liball_optional_mutex_normal.a \
    -Wl,--allow-multiple-definition -lrt

out=$(timeout 20 "$TMPDIR/probe")
echo "$out"
test "$out" = "range_header_seen=0"
