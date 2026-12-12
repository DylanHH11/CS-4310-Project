
//to do:
//functions to make are 
//log on open, read, write and lseek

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

static void log_append (int fd, record){ //way to write everything onto a file, fd being 

}

static void read (){

}

static void open(){

}
