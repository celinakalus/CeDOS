#include <stdio.h>

#include <cedos/process.h>

void assert_failed(const char * message) {
	printf(message);

	int pid = get_pid();
	process_kill(pid);
}
