#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

int main() {
    // Create a pipe
    int pipeFD[2];
    pipe(pipeFD);

    // Get the pipe capacity and its size for testing
    int capacity = fcntl(pipeFD[1], F_GETPIPE_SZ);
    int size = capacity * 2;

    // Create and fill a buffer with test data
    char *buffer = malloc(size);
    memset(buffer, 'A', size);

    // Prevent write from waiting for more space
    fcntl(pipeFD[1], F_SETFL, O_NONBLOCK);

    // Attempt to write more than the pipe's capacity
    int written = write(pipeFD[1], buffer, size);

    // Print the results
    printf("Pipe capacity: %d bytes\n", capacity);
    printf("Requested write: %d bytes\n", size);
    printf("Bytes actually written: %d\n", written);

    // Closes the pipe and frees the buffer
    close(pipeFD[0]);
    close(pipeFD[1]);
    free(buffer);

    return 0;
}