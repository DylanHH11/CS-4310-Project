// Integration tests developed with ChatGPT assistance.
#include <sys/wait.h>
#include <assert.h>
#define main audit_main
#include "../audit_log.c"
#undef main
int main(int argc, char *argv[]) {
    int pipeFD[2];
    char buffer[10];
    //Test reading all requested bytes
    assert(pipe(pipeFD) == 0);
    assert(write(pipeFD[1], "Hello", 5) == 5);
    close(pipeFD[1]);
    assert(readFull(pipeFD[0], buffer, 5) == 5);
    assert(memcmp(buffer, "Hello", 5) == 0);
    close(pipeFD[0]);
    //Test reaching EOF before reading all requested bytes
    assert(pipe(pipeFD) == 0);
    assert(write(pipeFD[1], "Hello", 5) == 5);
    close(pipeFD[1]);
    assert(readFull(pipeFD[0], buffer, 10) == 5);
    //Test reading at EOF
    assert(readFull(pipeFD[0], buffer, 10) == 0);
    close(pipeFD[0]);
    //Test an invalid file descriptor
    assert(readFull(-1, buffer, 10) == -1);
    printf("readFull tests passed\n");
    // Test reading a complete record
    assert(pipe(pipeFD) == 0);
    Record original = {"ABC123", 2, 25.50};
    unsigned int length = sizeof(original);
    assert(writeFull(pipeFD[1], &length, sizeof(length)) == 0);
    assert(writeFull(pipeFD[1], &original, sizeof(original)) == 0);
    close(pipeFD[1]);
    Record received;
    assert(readRecord(pipeFD[0], &received) == 1);
    assert(strcmp(received.accID, "ABC123") == 0);
    assert(received.actionType == 2);
    assert(received.USD == 25.50);
    assert(readRecord(pipeFD[0], &received) == 0);
    close(pipeFD[0]);
    printf("readRecord tests passed\n");
    // Test a reader while a writer holds the token
    assert(argc == 2);

    assert(pipe(logPipe) == 0);

    char token = 1;

    assert(writeFull(logPipe[1], &token, 1) == 0);

    int fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);

    assert(fd != -1);

    // Acquire lock and write only the length
    assert(lockLog() == 0);

    assert(writeFull(fd, &length, sizeof(length)) == 0);

    int ready[2];

    assert(pipe(ready) == 0);

    pid_t pid = fork();

    assert(pid != -1);

    if (pid == 0) {
        close(fd);
        close(ready[0]);

        int readerFD = open(argv[1], O_RDONLY);

        assert(readerFD != -1);

        // Notify parent that reader is ready
        assert(writeFull(ready[1], &token, 1) == 0);

        close(ready[1]);

        Record transaction;

        assert(readRecordAt(readerFD, 0, &transaction) == 1);

        assert(strcmp(transaction.accID, "ABC123") == 0);

        close(readerFD);

        _exit(0);
    }

    close(ready[1]);

    assert(readFull(ready[0], &token, 1) == 1);

    close(ready[0]);

    // Observe whether the reader remains blocked
    sleep(1);

    int status;

    assert(waitpid(pid, &status, WNOHANG) == 0);

    // Complete the record and release the token
    assert(writeFull(fd, &original, sizeof(original)) == 0);

    assert(unlockLog() == 0);

    close(fd);

    assert(waitpid(pid, &status, 0) == pid);

    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 0);

    close(logPipe[0]);
    close(logPipe[1]);

    logPipe[0] = -1;
    logPipe[1] = -1;

    printf("Reader mutual exclusion test passed\n");
    return 0;
}
