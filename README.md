# Payment Audit Log - CS 4310

## Project Description

A payment audit log implemented in C11 on Linux, demonstrating
partial writes, shared file offsets, concurrent process synchronization,
incomplete record detection, and preliminary durability testing.

## Prerequisites

- Linux (x86-64 tested)
- GCC with C11 support (tested with GCC 16.2.1)
- GNU Make (tested with 4.4.1)
- Bash
- GNU Coreutils
- awk and grep
- Git

## Build

    git clone https://github.com/DylanHH11/CS-4310-Project.git
    cd CS-4310-Project
    make

This builds both the corrected and broken implementations.

## Run

    DEMO=$(mktemp -d)
    ./audit_log "$DEMO/log.bin" ABC123 Deposit 25.50
    ./audit_log "$DEMO/log.bin" ABC456 Withdrawl 10.00
    ./audit_log --read "$DEMO/log.bin"
    ./audit_log --count "$DEMO/log.bin"
    ./audit_log --concurrent "$DEMO/concurrent.bin"

## Reproduce the Paper's Results

Run all available tests:

    make test

Run individual experiments:

    make milestone1
    make milestone2
    make milestone3
    make milestone4

Repeat the correctness experiments five times:

    for i in {1..5}; do
        make milestone1 milestone2 milestone3 || exit 1
    done

Repeat the preliminary durability experiment:

    for i in {1..5}; do
        make milestone4 || exit 1
    done

The messages "No space left on device" and "Killed" are intentional
parts of the tests.

The complete three-mode durability comparison and throughput
evaluation were not completed.

Recorded experimental results are available under results/.

Remove compiled executables:

    make clean

---

## Original Methodology and Development Results

The following historical transcripts document the original development
process. Standalone test source files have since been moved into tests/.
Use the Makefile commands above to reproduce the integrated experiments.

# CS-4310-Project: "Applications of Operating System Architecture and  Management: Payment Auditing Log Operations on Financial Systems"
## Payment Audit Log — Methodology and Testing

This document follows the order in which we tested the audit log. We first checked basic transaction functionality, found a failed-write bug, fixed it, and tested the fix. We then checked how file offsets behave when file descriptors are opened or shared in different ways.

Each step includes the reason for the test, what we expected, the commands we ran, the actual terminal output, and whether the result matched our expectations. A FAIL indicates a program bug, not a failed attempt to demonstrate the bug.

**Reading the commands:** `./audit_log test.bin 123456 Deposit 100` means append a $100 deposit for account 123456 to test.bin. The program prints the transaction and its starting byte offset. `wc -c` reports the file size in bytes. The shortened terminal prompt is `.../CS-4310-Project$`.

## Milestone 1 — Record Append and Partial Writes

### Step 1 — Test basic audit log functionality

This is our first test of the audit log before changing its write handling. We enter three transactions using two account IDs, both deposits and withdrawals, and different dollar amounts. Each entry should take 20 bytes (16-byte record + 4-byte length prefix), so each new transaction should start 20 bytes after the previous one. We check the printed offsets and then use `wc -c` to confirm the total file size.

**Expected result:** Offsets 0, 20, and 40; file size 60 bytes.

**Terminal commands:**

```bash
.../CS-4310-Project$ ./audit_log test.bin 123456 Deposit 100
./audit_log test.bin 123456 Withdrawl 25
./audit_log test.bin 654321 Deposit 50.25
```

**Actual output:**

```yaml
Audit Log: 3
Account ID: 123456
Action Type: Deposit
Dollar Amount: $100.00
Record Offset: 0
Audit Log: 3
Account ID: 123456
Action Type: Withdrawl
Dollar Amount: $25.00
Record Offset: 20
Audit Log: 3
Account ID: 654321
Action Type: Deposit
Dollar Amount: $50.25
Record Offset: 40
```

**Terminal commands:**

```bash
.../CS-4310-Project$ wc -c test.bin
```

**Actual output:**

```text
60 test.bin
```

**Result: PASS — all offsets and file size match.**

### Step 2 — Check invalid transaction inputs

Now that normal transactions work, we check that invalid transactions are rejected. The first command uses a three-character account ID instead of six. The second uses Transfer, which is not a supported action. We check the same file again to make sure neither input added a record.

**Expected result:** Both invalid inputs are rejected; file remains 60 bytes.

**Terminal commands:**

```bash
.../CS-4310-Project$ ./audit_log test.bin 123 Deposit 100
./audit_log test.bin 123456 Transfer 50
```

**Actual output:**

```text
account ID must be six characters long
account action must be a wWthdrawl or Deposit
```

**Terminal commands:**

```bash
.../CS-4310-Project$ wc -c test.bin
```

**Actual output:**

```text
60 test.bin
```

**Result: PASS — both inputs rejected; file size unchanged.**

### Step 3 — Find and fix the failed-write bug

After checking normal inputs, we test what happens when the operating system refuses to write data. Linux provides `/dev/full`, which returns a no-space error on writes. We use it instead of the normal log file and check the program exit status with `echo "Exit status: $?"` (0 indicates success; 1 indicates failure in our program).

**Before the fix — broken version:**

**Expected result:** A write error and nonzero exit status, both before and after the fix.

**Terminal commands:**

```bash
.../CS-4310-Project$ ./audit_log /dev/full 123456 Deposit 100
echo "Exit status: $?"
```

**Actual output:**

```yaml
Audit Log: 3
Account ID: 123456
Action Type: Deposit
Dollar Amount: $100.00
Record Offset: 0
Exit status: 0
```

**Result: FAIL** — the original program reported false success in 5/5 attempts. One run is shown.

**What changed:** The original program ignored the return values of `write()`. We added `writeFull()` to continue writing remaining bytes after a short write and return an error when a write fails. We then recompiled the program and repeated the same test.

**After the fix — corrected version:**

**Expected result:** Write error and exit status 1.

**Terminal commands:**

```bash
.../CS-4310-Project$ gcc -Wall -Wextra -o audit_log audit_log.c -pthread

./audit_log /dev/full 123456 Deposit 100
echo "Exit status: $?"
```

**Actual output:**

```yaml
write: No space left on device
Exit status: 1
```

**Result: PASS** — the recorded retest returned exit status 1.

### Step 4 — Retest normal audit log functionality

The error test now passes, but we still need to check that the fix did not break normal transactions. We append a $75 deposit to the same 60-byte log used in Steps 1 and 2. This should add one more 20-byte entry.

**Expected result:** Offset 60; file size increases to 80 bytes.

**Terminal commands:**

```bash
.../CS-4310-Project$ ./audit_log test.bin 123456 Deposit 75
wc -c test.bin
```

**Actual output:**

```yaml
Audit Log: 3
Account ID: 123456
Action Type: Deposit
Dollar Amount: $75.00
Record Offset: 60
```

**Actual output:**

```text
80 test.bin
```

**Result: PASS — normal append still works.**

### Step 5 — Test recovery from a simulated partial write

Normal file writes usually complete in one call, so we use `test_short_write.c` to limit each write to 5 bytes. We pass a 20-byte buffer to the actual `writeFull()` helper. This lets us check whether it continues from where the previous write stopped instead of losing the remaining bytes.

**Expected result:** Return value 0, four write calls, and 20 bytes stored.

**Terminal commands:**

```bash
.../CS-4310-Project$ gcc -Wall -Wextra -o test_short_write test_short_write.c -pthread
./test_short_write
wc -c short_test.bin
```

**Actual output:**

```yaml
Write result: 0
Write calls: 4
```

**Actual output:**

```text
20 short_test.bin
```

**Result: PASS — all 20 bytes written in four calls.**

### Step 6 — Demonstrate a real short write using a pipe

The previous test simulated short writes. Now we use `test_pipe.c` to demonstrate a real short write from the operating system. We create a pipe, find its capacity, and request twice that amount in a single non-blocking write. The pipe cannot hold all the data at once, so we expect only part of the request to be written.

**Expected result:** A positive byte count smaller than the requested size. With the observed pipe capacity, 65,536 of 131,072 bytes.

**Terminal commands:**

```bash
.../CS-4310-Project$ gcc -Wall -Wextra -o test_pipe test_pipe.c
./test_pipe
```

**Actual output:**

```yaml
Pipe capacity: 65536 bytes
Requested write: 131072 bytes
Bytes actually written: 65536
```

**Result: PASS — a real short write was demonstrated.**

### Step 7 — Test a full transfer using writeFull()

After demonstrating the pipe limit, we use `test_pipe_full.c` to see whether `writeFull()` can transfer a buffer larger than that limit. The parent writes the data while a child reads from the pipe, freeing space and counting the bytes received. We compare the requested amount with the received amount.

**Expected result:** Return value 0 and all 131,072 bytes received.

**Terminal commands:**

```bash
.../CS-4310-Project$ gcc -Wall -Wextra -o test_pipe_full test_pipe_full.c -pthread
./test_pipe_full
```

**Actual output:**

```yaml
Requested bytes: 131072
Write result: 0
Bytes received: 131072
```

**Result: PASS — complete transfer; a short write was not confirmed in this run.**

**Milestone 1 summary:** Basic appends and input validation worked. The failed-write bug was reproduced and fixed. Simulated short-write recovery and large pipe transfer passed. The full pipe transfer does not independently prove recovery from a real short write.

## Milestone 2 — Shared File Offsets

With basic record writing tested, we move on to file offsets. These standalone tests use a fresh test file and write A followed by B, without `O_APPEND`, so we can observe whether the second write starts at byte 0 or byte 1. `cat` displays the file contents and `wc -c` checks its size. We predict B for independent offsets and AB for shared offsets before running the tests.

### Step 8 — Test shared offsets using fork() (offset_test.c)

We start with the existing fork test. The file is opened once before creating the child process. The child writes A, then the parent waits for it to finish before writing B. If they share an offset, B should follow A rather than overwrite it.

**Expected result:** AB; file size 2 bytes.

**Terminal commands:**

```bash
.../CS-4310-Project$ gcc -Wall -Wextra -pthread -o offset_test offset_test.c
./offset_test
cat offset_test.txt
echo
wc -c offset_test.txt
```

**Actual output:**

```text
AB
2 offset_test.txt
```

**Result: PASS — shared offset.**

### Step 9 — Test independent offsets using open() (offset_open_test.c)

Next we compare the fork result with two separate open calls on the same file. Both descriptors start at offset 0. After the first writes A, the second should still be at offset 0 and overwrite it with B.

**Expected result:** B; file size 1 byte.

**Terminal commands:**

```bash
.../CS-4310-Project$ gcc -Wall -Wextra -pthread -o offset_open_test offset_open_test.c
./offset_open_test
cat open_test.txt
echo
wc -c open_test.txt
```

**Actual output:**

```text
B
1 open_test.txt
```

**Result: PASS — independent offsets.**

### Step 10 — Test shared offsets using dup() (offset_dup_test.c)

Finally, we open the file once and duplicate the descriptor using dup(). We write A through the original descriptor and B through the duplicate. Both refer to the same open file description, so we expect B to follow A.

**Expected result:** AB; file size 2 bytes.

**Terminal commands:**

```bash
.../CS-4310-Project$ gcc -Wall -Wextra -pthread -o offset_dup_test offset_dup_test.c
./offset_dup_test
cat dup_test.txt
echo
wc -c dup_test.txt
```

**Actual output:**

```text
AB
2 dup_test.txt
```

**Result: PASS — shared offset.**

### Results

| Method | Offset behavior | Predicted | Actual | File size |
| --- | --- | --- | --- | --- |
| Separate `open()` calls | Independent | B | B | 1 byte |
| `dup()` | Shared | AB | AB | 2 bytes |
| `fork()` | Shared | AB | AB | 2 bytes |

All three tests matched our predictions. Concurrent write protection was not tested here.

---

Note: Terminal paths and spacing were shortened or cleaned up, repeated runs omitted, and the fork compile command typo corrected. Output values are unchanged.


## Integrated build and tests

On Linux, use GCC with C11 and GNU Make, Bash, and coreutils (including timeout).
From the repository root, run `make` to build both versions, then `make test`
for the combined correctness checks. Individual targets are `make milestone1`,
`make milestone2`, `make milestone3`, and `make milestone4`. The last target
only verifies the existing raw-write SIGKILL loop; it does not constitute the
full three-mode durability experiment. The older test transcripts above are
historical; their standalone C files are now under `tests/`.

Example: `./audit_log /tmp/new-audit.bin ABC123 Deposit 25.50`, followed by
`./audit_log --read /tmp/new-audit.bin` or `./audit_log --count /tmp/new-audit.bin`.
Use a new empty path for the `--concurrent` demonstration. The existing `Loop`
argument intentionally terminates the process with SIGKILL.

## Code attribution

ChatGPT assisted with the reader, record validation, pipe synchronization,
concurrent demonstrations, and integration tests. ChatGPT also assisted with
comparing the three branches, resolving the merge, preserving the original raw
write loop, correcting the Makefile and adapting the test paths. The merge
retains main's documentation, milestone-3's implementation and original test
results, and test-build's six relevant test sources. The unfinished early
prototype and generated binaries are not included in the integrated tree.
