#!/bin/sh
# Verify that benchmark commands reject empty workloads.

set -e

TOPDIR=$(cd ../.. && pwd)

for prog in hotspot_read random_read random_mixed; do
	if ${TOPDIR}/bench/${prog}/${prog} /nonexistent.sock 0 >/dev/null 2>&1; then
		echo "FAIL: ${prog} accepted an empty workload"
		exit 1
	fi
done

if ${TOPDIR}/bench/bulk_update/bulk_update /nonexistent.sock </dev/null >/dev/null 2>&1; then
	echo "FAIL: bulk_update accepted an empty workload"
	exit 1
fi

echo "PASS: empty workloads rejected"
exit 0
