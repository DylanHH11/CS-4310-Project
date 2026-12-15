#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    int fd1 = open("offset_test.txt", O_RDWR | O_CREAT | O_TRUNC, 0644);

    pid_t pid = fork();

    if (pid == 0) {
        write(fd1, "A", 1);
        close(fd1);
        _exit(0);
    }
    else if (pid > 0) {
        wait(NULL);
        write(fd1, "B", 1);
        close(fd1);
    }
    else {
        perror("fork");
        close(fd1);
        return 1;
    }

    return 0;
} 