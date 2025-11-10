#include <stdint.h>

#include "common/assembly.h"
#include "common/memory.h"

#include <cedos/process.h>

extern int main(char *args);

void _start(char *args) {
	int ret = 0;

	malloc_init((void*)0x20000000, (void*)0x30000000);

	ret = main(args);
	process_exit(ret);
}
