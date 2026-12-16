

milestone1simpartial: milestone1compile milestone1execute milestone1wc

milestone1actual: milestone1pipe milestone1testpipe

milestone1pipetest: milestone1pipe milestone1testpipe

milestone1fullpipetest: milestone1fullpipe milestone1fullpipeexe

milestone2: milestone2fork milestone2offset milestone2dup

auditcompiler: audit_log.c 
	gcc -Wall -Wextra -pthread -o audit_log audit_log.c

milestone1compile: test_short_write.c
	gcc -Wall -Wextra -pthread -o test_short_write test_short_write.c

milestone1execute: test_short_write
	./test_short_write

milestone1wc: short_test.bin
	wc -c short_test.bin

milestone1pipe: test_pipe.c
	gcc -Wall -Wextra -pthread -o test_pipe test_pipe.c

milestone1testpipe: test_pipe
	./test_pipe

milestone1fullpipe: test_pipe_full.c
	gcc -Wall -Wextra -pthread -o test_pipe_full test_pipe_full.c

milestone1fullpipeexe: test_pipe_full 
	./test_pipe_full

milestone2fork: offset_test.c
	gcc -Wall -Wextra -pthread -o offset_test offset_test.c

milestone2offset: offset_open_test.c
	gcc -Wall -Wextra -pthread -o offset_open_test offset_open_test.c

milestone2dup: offset_dup_test.c
	gcc -Wall -Wextra -pthread -o offset_dup_test offset_dup_test.c

milestone3: test_milestone3.sh
	bash test_milestone3.sh

milestone4: audit_log
	./audit_log test.bin 123456 Deposit 100 Loop



