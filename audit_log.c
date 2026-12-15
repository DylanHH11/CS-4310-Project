#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>

typedef struct {
    char accID[7];
    int withDepo; // 1 for Withdrawl, 2 for Deposit
    float USD;
} Record;

static void printResults(int audFD, const char *accID, int withDepo, float USD) {
    const char *actionType;
    if (withDepo == 1) {
        actionType = "Withdrawl";
    }
    else {
        actionType = "Deposit";
    }
    printf("Audit Log: %d\nAccount ID: %s\nAction Type: %s\nDollar Amount: $%.2f\n", audFD, accID, actionType, USD);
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
       transaction.withDepo = 1;
    } else if (strcmp(argv[3], "Deposit") == 0) {
        transaction.withDepo = 2;
    } else {
        fprintf(stderr, "account action must be a wWthdrawl or Deposit\n");
        close(fileDesc);
        return 1;
    }

    transaction.USD = atof(argv[4]);
    printResults(fileDesc, transaction.accID, transaction.withDepo, transaction.USD);

    close(fileDesc);
    return 0;
}