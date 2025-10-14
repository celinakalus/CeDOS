#include "common/assembly.h"

#include <stdint.h>

#include "common/memory.h"

extern void main(char *args);

int _start(char *args) {
	malloc_init((void*)0x20000000, (void*)0x30000000);

	main(args);
	return 0;
}
