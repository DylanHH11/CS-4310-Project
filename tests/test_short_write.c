#include <unistd.h>
#include <stdio.h>

//Variable to keep track of the number of calls to shortWrite
static int calls = 0;

// Function to simulate a short write by limiting the number of bytes written to 5
static ssize_t shortWrite(int fd, const void *buffer, size_t size) {
    // Only allow 5 bytes per write
    if (size > 5) {
        size = 5;
    }

    calls++;
    return write(fd, buffer, size);
}

#define write shortWrite
#define main audit_main
#include "../audit_log.c"
#undef main
#undef write

int main() {
    //creats a buffer with 20 bytes of data
    char buffer[] = "12345678901234567890";

    // Opens a file for writing
    int fd = open("short_test.bin", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    // Calls writeFull to write the buffer to the file
    int result = writeFull(fd, buffer, 20);

    // Prints the result of writeFull and the number of calls to
    printf("Write result: %d\n", result);
    printf("Write calls: %d\n", calls);

    //closes fild deescriptor and returns 0 if writeFull was successful, or 1 if it failed
    close(fd);
    return result != 0;
}