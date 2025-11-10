#include <stdint.h>
#include <stdlib.h>

#include <cedos/process.h>

int main(char *args) {
	int pid = atoi(args);

	process_kill(pid);

	return 0;
}
