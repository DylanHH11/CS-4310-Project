#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <time.h>

typedef struct {
    char accID[7];
    int actionType; // 1 for Withdrawl, 2 for Deposit
    float USD;
} Record;
//Pipe used for mutual exclusion
static int logPipe[2] = {-1, -1};

static void printResults(int audFD, const char *accID, int withDepo, float USD, off_t offset) {
    const char *actionType;
    if (withDepo == 1) {
        actionType = "Withdrawl";
    }
    else {
        actionType = "Deposit";
    }
    printf("Audit Log: %d\nAccount ID: %s\nAction Type: %s\nDollar Amount: $%.2f\nRecord Offset: %lld\n", audFD, accID, actionType, USD, (long long)offset);
}

// Function to write all bytes to a file descriptor
static int writeFull(int fd, const void *buffer, size_t size) {
    size_t total = 0;

    while (total < size) {
        ssize_t written = write(fd, (const char *)buffer + total, size - total);

        if (written <= 0) {
            return -1;
        }

        total += written;
    }

    return 0;
}

// Reader implementation developed with ChatGPT assistance.
//Read to requested number of bytes
static ssize_t readFull(int fd, void *buffer, size_t size) {
    size_t total = 0;
    while (total < size) {
        ssize_t bytesRead = read( fd, (char *)buffer + total, size - total );
        if (bytesRead == -1) {
            return -1;
        }

        if (bytesRead == 0) {
            break;
        }
        total += bytesRead;
    }
    return (ssize_t)total;
}
// ChatGPT assisted with record validation.
//Read transaction
static int readRecord(int fd, Record *record) {
    unsigned int length;
    //Read record length
    ssize_t bytesRead = readFull(fd, &length, sizeof(length));
    if (bytesRead == 0) {
        return 0;
    }

    if (bytesRead == -1) {
        return -1;
    }

    if (bytesRead != (ssize_t)sizeof(length)) {
        return -2;
    }
    //Verify record length
    if (length != sizeof(Record)) {
        return -1;
    }

    //Read transaction
    bytesRead = readFull(fd, record, length);

    if (bytesRead == -1) {
        return -1;
    }

    if (bytesRead != (ssize_t)length) {
        return -2;
    }

    return 1;
}
// Pipe synchronization developed with ChatGPT assistance.
//Acquire the pipe token
static int lockLog(void) {
    if (logPipe[0] == -1) {
        return 0;
    }
    char token;
    if (readFull(logPipe[0], &token, 1) != 1) {
        return -1;
    }
    return 0;
}
// ChatGPT assisted with pipe token management.
//Return the pipe token
static int unlockLog(void) {
    if (logPipe[1] == -1) {
        return 0;
    }
    char token = 1;
    return writeFull(logPipe[1], &token, 1);
}
// ChatGPT assisted with offset-based reading and locking.
//Read a record at a specific offset
static int readRecordAt(int fd, off_t offset, Record *record) {
    if (lockLog() == -1) {
        return -1;
    }
    int result = -1;
    if (lseek(fd, offset, SEEK_SET) != -1) {
        result = readRecord(fd, record);
    }
    if (unlockLog() == -1) {
        return -1;
    }
    return result;
}
// ChatGPT assisted with log traversal.
//Read all complete transactions in the audit log
static int log_read(int fd, int showRecords) {
    off_t offset = 0;
    int count = 0;

    while (1) {
        Record record;
        int result = readRecordAt(fd, offset, &record);
        if (result == 0) {
            break;
        }

        if (result == -2) {
            fprintf(stderr, "Incomplete record at offset %lld\n", (long long)offset);
            break;
        }

        if (result == -1) {
            fprintf(stderr, "Error reading record\n");
            return -1;
        }

        if (showRecords) {
            record.accID[6] = '\0';
            printResults(fd, record.accID, record.actionType, record.USD, offset);
        }
        count++;
        offset += sizeof(unsigned int) + sizeof(Record);
    }
    return count;
}

// ChatGPT assisted with integrating mutual exclusion into the writer.
//Append a record using mutual exclusion and return its offset
off_t log_append(int fd, Record record) {
    if (lockLog() == -1) {
        return -1;
    }

    off_t offset = lseek(fd, 0, SEEK_END);
    unsigned int length = sizeof(record);

    if (offset == -1) {
        perror("lseek");
    }

    else if (offset % (sizeof(length) + sizeof(record)) != 0) {
        fprintf(stderr, "Audit log contains an incomplete record\n");
        offset = -1;
    }

    //Write record size
    else if (writeFull(fd, &length, sizeof(length)) == -1) {
        perror("write");
        offset = -1;
    }

    //Write transaction
    else if (writeFull(fd, &record, sizeof(record)) == -1) {
        perror("write");
        offset = -1;
    }

    if (unlockLog() == -1) {
        return -1;
    }
    return offset;
}

// Concurrent testing function developed with ChatGPT assistance
//Append 50 transactions from one writer process
static int writerProcess(const char *filename, int writerID) {
    int fd = open(filename, O_WRONLY | O_APPEND);
    if (fd == -1) {
        perror("open");
        return 1;
    }

    for (int i = 0; i < 50; i++) {
        Record record = {"ABC000", 2, 1.00};
        //Generate a different account ID for each transaction
        record.accID[0] = 'A' + writerID;
        record.accID[4] = '0' + i / 10;
        record.accID[5] = '0' + i % 10;

        if (log_append(fd, record) == -1) {
            close(fd);
            return 1;
        }

        //Give the reader an opportunity to run during the demo
        if (i == 0) {
            sleep(1);
        }
    }

    close(fd);
    return 0;
}
// Concurrent testing and demonstration developed with ChatGPT assistance
//Run two writer processes and one reader
static int runConcurrent(const char *filename) {
    int fd = open(filename, O_WRONLY | O_CREAT | O_APPEND, 0644);

    if (fd == -1) {
        perror("open");
        return 1;
    }

    //Require an empty log for the demonstration
    if (lseek(fd, 0, SEEK_END) != 0) {
        fprintf(stderr, "Use an empty audit log for this test\n");
        close(fd);
        return 1;
    }

    close(fd);

    //Initialize shared pipe
    if (pipe(logPipe) == -1) {
        perror("pipe");
        return 1;
    }

    //Initialize with one available token
    char token = 1;

    if (writeFull(logPipe[1], &token, 1) == -1) {
        close(logPipe[0]);
        close(logPipe[1]);
        return 1;
    }

    pid_t writers[2];
    int started = 0;
    int failed = 0;

    // Create two writer processes
    for (int i = 0; i < 2; i++) {
        pid_t pid = fork();

        if (pid == -1) {
            perror("fork");
            failed = 1;
            break;
        }

        if (pid == 0) {
            _exit(writerProcess(filename, i));
        }

        writers[started] = pid;
        started++;
    }

    //Parent reads while writer processes are running
    fd = open(filename, O_RDONLY);

    if (fd == -1) {
        perror("open");
        failed = 1;
    } else {
        int count = log_read(fd, 0);

        if (count == -1) {
            failed = 1;
        } else {
            printf("Records during writes: %d\n", count);
        }
    }

    //Wait for both writers to finish
    for (int i = 0; i < started; i++) {
        int status;

        if (waitpid(writers[i], &status, 0) == -1) {
            failed = 1;
        } else if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            failed = 1;
        }
    }

    //Read completed log
    if (fd != -1) {
        int count = log_read(fd, 0);

        printf("Final record count: %d\n", count);

        if (count != 100) {
            failed = 1;
        }

        close(fd);
    }

    close(logPipe[0]);
    close(logPipe[1]);
    logPipe[0] = -1;
    logPipe[1] = -1;

    return failed;
}

int main(int argc, char *argv[]) {
    //Run concurrent reader and writers
    if (argc == 3 && strcmp(argv[1], "--concurrent") == 0) {
        return runConcurrent(argv[2]);
    }
    //Read or count records
    if (argc == 3 &&
        (strcmp(argv[1], "--read") == 0 || strcmp(argv[1], "--count") == 0)) {
        int fileDesc = open(argv[2], O_RDONLY);
    if (fileDesc == -1) {
        perror("open");
        return 1;
    }

    int showRecords = strcmp(argv[1], "--read") == 0;
    int count = log_read(fileDesc, showRecords);
    close(fileDesc);
    if (count == -1) {
        return 1;
    }

    if (showRecords) {
        printf("Complete records: %d\n", count);
    } else {
        printf("%d\n", count);
    }
    return 0;
        }

    // ChatGPT assisted with merging the reader and original Loop command paths.
    int loop = argc == 6 && strcmp(argv[5], "Loop") == 0;
    if (argc != 5 && !loop) {
        fprintf(stderr,
                "Usage:\n"
                "%s <file> <account ID> <Withdrawl/Deposit> <amount> [Loop]\n"
                "%s --read <file>\n"
                "%s --count <file>\n"
                "%s --concurrent <file>\n",
                argv[0], argv[0], argv[0], argv[0]);
        return 1;
    }

    int fileDesc = open(argv[1], O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fileDesc == -1) {
        perror("open");
        return 1;
    }

    Record transaction = {0};
    if (strlen(argv[2]) != 6) {
        fprintf(stderr, "account ID must be six characters long\n");
        close(fileDesc);
        return 1;
    }
    snprintf(transaction.accID, sizeof(transaction.accID), "%s", argv[2]);


    if (strcmp(argv[3], "Withdrawl") == 0) {
       transaction.actionType = 1;
    } else if (strcmp(argv[3], "Deposit") == 0) {
        transaction.actionType = 2;
    } else {
        fprintf(stderr, "account action must be a Withdrawl or Deposit\n");
        close(fileDesc);
        return 1;
    }

    transaction.USD = atof(argv[4]);
    // ChatGPT assisted with integrating main's random SIGKILL loop.
    off_t offset = -1;
    int count = loop ? 1000 : 1;
    int killAfter = 0;
    if (loop) {
        srand((unsigned int)time(NULL) ^ (unsigned int)getpid());
        killAfter = (rand() % 999) + 1;
    }
    for (int i = 0; i < count; i++) {
        offset = log_append(fileDesc, transaction);
        if (offset == -1) {
            close(fileDesc);
            return 1;
        }
        if (loop) {
            fprintf(stderr, "%d ", i + 1);
            if (i + 1 == killAfter) {
                raise(SIGKILL);
            }
            struct timespec delay = {0, 1000000L};
            nanosleep(&delay, NULL);
        }
    }

    printResults(fileDesc, transaction.accID, transaction.actionType, transaction.USD, offset);

    close(fileDesc);
    return 0;
}
