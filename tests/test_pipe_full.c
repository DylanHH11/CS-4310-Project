#define _GNU_SOURCE
#include <sys/wait.h>
#define main audit_main
#include "../audit_log.c"
#undef main

int main() {
    // Creates a pipe
    int pipeFD[2];
    pipe(pipeFD);

    // Get the pipe capacity and its size for testing
    int capacity = fcntl(pipeFD[1], F_GETPIPE_SZ);
    int size = capacity * 2;

    // Creates and fills a buffer with test data
    char *buffer = malloc(size);
    memset(buffer, 'A', size);

    // Creates a child process to read from the pipe
    if (fork() == 0) {
        close(pipeFD[1]);

        char data[4096];
        int total = 0;
        int bytes;

        // Reads from the pipe and counts the bytes received
        while ((bytes = read(pipeFD[0], data, sizeof(data))) > 0) {
            total += bytes;
        }

        printf("Bytes received: %d\n", total);
        close(pipeFD[0]);
        free(buffer);
        return 0;
    }

    close(pipeFD[0]);

    // Test if writeFull can write more than the pipes given capacity
    printf("Requested bytes: %d\n", size);
    printf("Write result: %d\n", writeFull(pipeFD[1], buffer, size));

    // Close the pipe and waits for chd process to end.
    close(pipeFD[1]);
    wait(NULL);
    free(buffer);

    return 0;
}