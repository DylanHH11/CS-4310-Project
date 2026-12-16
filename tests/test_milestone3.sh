#!/bin/bash
# Integration tests developed with ChatGPT assistance.
set -euo pipefail

cd "$(dirname "$0")/.."

TESTDIR=$(mktemp -d)

trap 'rm -rf "$TESTDIR"' EXIT

BIN="$TESTDIR/audit_log"

gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -pthread \
    audit_log.c -o "$BIN"

gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -pthread \
    tests/test_reader.c -o "$TESTDIR/test_reader"

echo "=== UNIT TESTS ==="

timeout 10 "$TESTDIR/test_reader" "$TESTDIR/locked.bin"

echo "=== COMPLETE RECORDS ==="

"$BIN" "$TESTDIR/log.bin" ABC123 Deposit 25.50
"$BIN" "$TESTDIR/log.bin" ABC456 Withdrawl 10.00
"$BIN" "$TESTDIR/log.bin" ABC789 Deposit 50.00

"$BIN" --read "$TESTDIR/log.bin"

test "$("$BIN" --count "$TESTDIR/log.bin")" -eq 3

echo "PASS"

echo "=== EMPTY LOG ==="

touch "$TESTDIR/empty.bin"

test "$("$BIN" --count "$TESTDIR/empty.bin")" -eq 0

echo "PASS"

echo "=== INCOMPLETE PAYLOAD ==="

cp "$TESTDIR/log.bin" "$TESTDIR/incomplete.bin"

truncate -s 50 "$TESTDIR/incomplete.bin"

test "$("$BIN" --count "$TESTDIR/incomplete.bin")" -eq 2

echo "PASS"

echo "=== INCOMPLETE HEADER ==="

cp "$TESTDIR/log.bin" "$TESTDIR/header.bin"

truncate -s 42 "$TESTDIR/header.bin"

test "$("$BIN" --count "$TESTDIR/header.bin")" -eq 2

echo "PASS"

echo "=== REJECT APPEND TO INCOMPLETE LOG ==="

if "$BIN" "$TESTDIR/incomplete.bin" ABC999 Deposit 10.00; then
    echo "FAIL"
    exit 1
fi

test "$(wc -c < "$TESTDIR/incomplete.bin")" -eq 50

echo "PASS"

echo "=== CONCURRENT PROCESSES ==="

timeout 15 "$BIN" --concurrent "$TESTDIR/concurrent.bin"

test "$("$BIN" --count "$TESTDIR/concurrent.bin")" -eq 100

test "$(wc -c < "$TESTDIR/concurrent.bin")" -eq 2000

UNIQUE=$(
    "$BIN" --read "$TESTDIR/concurrent.bin" |
    awk '/Account ID:/ {print $3}' |
    sort -u |
    wc -l
)

test "$UNIQUE" -eq 100

echo "PASS"

echo "=== ALL MILESTONE 3 TESTS PASSED ==="
