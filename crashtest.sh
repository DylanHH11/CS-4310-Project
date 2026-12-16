#!/bin/bash
gcc -O2 -o audit_log audit_log.c || exit 1

# Bytes per record on disk = 4-byte length prefix + sizeof(Record) (usually 16) = 20
REC=20

for mode in raw stdio stdio_nofl fsync; do
  for trial in 1 2 3 4 5; do
    rm -f log.bin progress.txt
    ./audit_loop $mode log.bin 2> progress.txt &
    pid=$!
    sleep "0.$(printf %03d $((RANDOM % 1000)))"   # random 0–0.999 s
    kill -9 $pid 2>/dev/null
    wait $pid 2>/dev/null

    issued=$(tail -n1 progress.txt)
    size=$(stat -c %s log.bin)
    echo "$mode trial $trial: issued=${issued:-0} survived=$((size / REC)) torn_bytes=$((size % REC))"
  done
done