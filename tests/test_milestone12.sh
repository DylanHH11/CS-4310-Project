#!/usr/bin/env bash
# ChatGPT assisted with integrating and asserting the original test outputs.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
flags=(-std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -pthread)
compile() { gcc "${flags[@]}" "$root/tests/$1.c" -o "$1"; }
case "${1:-}" in
1)
    echo '=== MILESTONE 1 ==='
    for x in test_short_write test_pipe test_pipe_full; do compile "$x"; done
    "$root/audit_log" log.bin ABC123 Deposit 25.50
    "$root/audit_log" log.bin ABC456 Withdrawl 10.00
    "$root/audit_log" log.bin ABC789 Deposit 50.00
    test "$(wc -c < log.bin)" -eq 60
    for i in {1..5}; do
        echo "--- Broken and fixed /dev/full run $i ---"
        "$root/audit_log_broken" /dev/full ABC123 Deposit 100
        status=0
        "$root/audit_log" /dev/full ABC123 Deposit 100 || status=$?
        test "$status" -eq 1
    done
    out=$(./test_short_write); echo "$out"
    grep -qx 'Write result: 0' <<< "$out"
    grep -qx 'Write calls: 4' <<< "$out"
    test "$(wc -c < short_test.bin)" -eq 20
    out=$(./test_pipe); echo "$out"
    requested=$(awk '/Requested write:/ {print $3}' <<< "$out")
    written=$(awk '/Bytes actually written:/ {print $4}' <<< "$out")
    test "$written" -gt 0; test "$written" -lt "$requested"
    out=$(timeout 15 ./test_pipe_full); echo "$out"
    requested=$(awk '/Requested bytes:/ {print $3}' <<< "$out")
    received=$(awk '/Bytes received:/ {print $3}' <<< "$out")
    grep -qx 'Write result: 0' <<< "$out"
    test "$requested" -gt 0; test "$received" -eq "$requested"
    echo '=== MILESTONE 1 PASSED ==='
    ;;
2)
    echo '=== MILESTONE 2 ==='
    for x in offset_open_test offset_dup_test offset_test; do compile "$x"; ./$x; done
    for file in open_test.txt dup_test.txt offset_test.txt; do
        printf '%s: ' "$file"; cat "$file"; echo; wc -c "$file"
    done
    test "$(cat open_test.txt)" = B
    test "$(wc -c < open_test.txt)" -eq 1
    test "$(cat dup_test.txt)" = AB
    test "$(wc -c < dup_test.txt)" -eq 2
    test "$(cat offset_test.txt)" = AB
    test "$(wc -c < offset_test.txt)" -eq 2
    echo '=== MILESTONE 2 PASSED ==='
    ;;
*) exit 2;;
esac
