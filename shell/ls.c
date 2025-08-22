#include "cedos.h"
#include "stdio.h"

#include <stdint.h>

void main(char *args) {
	struct dirent entry;
	int index = 0;

	(void)args;

	while (1) {
		int next = dir_next(2, index, &entry);

		if (next == -1) { return; }

		printf("%s\n", entry.fname);
		index = next;
	}
}
