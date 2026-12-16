#!/usr/bin/env bash
# ChatGPT assisted with verifying the existing raw-write termination loop.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
status=0
./audit_log "$tmp/log.bin" ABC123 Deposit 100 Loop > "$tmp/out" 2> "$tmp/progress" || status=$?
test "$status" -eq 137
count=$(./audit_log --count "$tmp/log.bin")
size=$(wc -c < "$tmp/log.bin")
echo "SIGKILL exit: $status; surviving complete records: $count; bytes: $size"
test "$count" -gt 0; test "$count" -lt 1000
test "$size" -eq "$((count * 20))"
echo '=== RAW-WRITE LOOP SMOKE TEST PASSED (NOT FULL MILESTONE 4) ==='
