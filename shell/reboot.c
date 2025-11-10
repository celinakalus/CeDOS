#include <stdio.h>

#include <cedos/kernel.h>

int main(char *args) {
	(void)args;

	printf("Thank you for using CeDOS!\n");

	hard_reset();

	return 0;
}
