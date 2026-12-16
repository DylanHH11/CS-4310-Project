# ChatGPT assisted with integrating the original milestone targets.
CC = gcc
CPPFLAGS = -D_POSIX_C_SOURCE=200809L
CFLAGS = -std=c11 -Wall -Wextra -pthread
.DEFAULT_GOAL := all

.PHONY: all auditcompiler test milestone1 milestone2 milestone3 milestone4 clean \
        milestone1simpartial milestone1actual milestone1pipetest milestone1fullpipetest

all: audit_log audit_log_broken

audit_log: audit_log.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $< -o $@

audit_log_broken: audit_log_broken.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $< -o $@

auditcompiler: audit_log

milestone1: all
	bash tests/test_milestone12.sh 1

milestone1simpartial milestone1actual milestone1pipetest milestone1fullpipetest: milestone1

milestone2:
	bash tests/test_milestone12.sh 2

milestone3:
	bash tests/test_milestone3.sh

# This is a raw-write smoke test, not the complete durability benchmark.
milestone4: audit_log
	bash tests/test_loop.sh

test: milestone1 milestone2 milestone3 milestone4

clean:
	rm -f audit_log audit_log_broken
