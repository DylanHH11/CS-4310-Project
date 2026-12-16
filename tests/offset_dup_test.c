#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main() {
    // Open the file and duplicate the file descriptor
    int fd1 = open("dup_test.txt", O_RDWR | O_CREAT | O_TRUNC, 0644);
    int fd2 = dup(fd1);

    // Write using the shared file offset
    write(fd1, "A", 1);
    write(fd2, "B", 1);

    close(fd1);
    close(fd2);

    return 0;
}
