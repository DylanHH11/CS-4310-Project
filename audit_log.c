#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>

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

    char accountIDBuffer[7];
    if (strlen(argv[2]) != 6) {
        fprintf(stderr, "account ID must be six characters long\n");
        close(fileDesc);
        return 1;
    }
    snprintf(accountIDBuffer, sizeof(accountIDBuffer), "%s", argv[2]);

    int actionType;
    if (strcmp(argv[3], "Withdrawl") == 0) {
        actionType = 1;
    } else if (strcmp(argv[3], "Deposit") == 0) {
        actionType = 2;
    } else {
        fprintf(stderr, "account action must be a wWthdrawl or Deposit\n");
        close(fileDesc);
        return 1;
    }

    float amountUSD = atof(argv[4]);
    printResults(fileDesc, accountIDBuffer, actionType, amountUSD);

    close(fileDesc);
    return 0;
}