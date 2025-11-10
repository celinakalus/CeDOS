#include <stdint.h>
#include <stdio.h>

#include <cedos/file.h>

int main(char *args) {
	struct dirent entry;
	int index = 0;
	int fd;

	if (args == NULL) {
		fd = sc_file_open("/", 0);
	} else {
		fd = sc_file_open(args, 0);
	}

	if (fd == -1) {
		printf("Directory not found: '%s'\n", args);
		return -1;
	}

	while (1) {
		int next = dir_next(fd, index, &entry);

		if (next == -1) { break; }

		if (entry.flags & F_DIRECTORY) {
			printf("%s/\n", entry.fname);
		} else {
			printf("%s\n", entry.fname);
		}
		index = next;
	}

	return 0;
}
