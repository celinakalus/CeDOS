#include <stdint.h>
#include <stdlib.h>

#include <cedos/process.h>

void main(char *args) {
    int pid = atoi(args);

    process_kill(pid);
}
