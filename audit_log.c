#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>

typedef struct {
    char accID[7];
    int actionType; // 1 for Withdrawl, 2 for Deposit
    float USD;
} Record;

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


// Function to append a record to the audit log and return the offset
static off_t log_append(int fd, Record record){
    off_t offset = lseek(fd, 0, SEEK_END);

    if (offset == -1) {
        perror("lseek");
        return -1;
    }
    //unsigned int length = 16;
    unsigned int length = sizeof(record);

    // Write record size
    if (writeFull(fd, &length, sizeof(length)) == -1) {
        perror("write");
        return -1;
    }
    // Write transaction
    if (writeFull(fd, &record, sizeof(record)) == -1) {
        perror("write");
        return -1;
    }

    return offset;
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "usage: %s [audit log name].txt [account ID] [Withdrawl/Deposit] [USD amount]\n", argv[0]);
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
        fprintf(stderr, "account action must be a wWthdrawl or Deposit\n");
        close(fileDesc);
        return 1;
    }

    transaction.USD = atof(argv[4]);
    off_t offset = log_append(fileDesc, transaction);

    if (offset == -1) {
        close(fileDesc);
        return 1;
    }

    printResults(fileDesc, transaction.accID, transaction.actionType, transaction.USD, offset);

    close(fileDesc);
    return 0;
}
