
auditcompiler: audit_log.c 
	gcc -Wall -Wextra -pthreads -o audit_log audit_log.c

milestone3: test_milestone3.sh
  bash tests/test_milestone3.sh

milestone4: audit_log
	./audit_log test.bin 123456 Deposit 100 Loop



