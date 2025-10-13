#include <stdio.h>

#include <cedos/kernel.h>

void main(char *args) {
	(void)args;

    printf("Thank you for using CeDOS!\n");

    hard_reset();
}
