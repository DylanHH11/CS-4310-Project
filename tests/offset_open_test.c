#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main() {
    // Open the same file using two separate file descriptors
    int fd1 = open("open_test.txt", O_RDWR | O_CREAT | O_TRUNC, 0644);
    int fd2 = open("open_test.txt", O_RDWR);

    // Write using separate file offsets
    write(fd1, "A", 1);
    write(fd2, "B", 1);

    close(fd1);
    close(fd2);

    return 0;
}
