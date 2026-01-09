#include <common/memory.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cedos/file.h>

static char subdir_path[512];

static void tree(size_t pathlen, int level, int fd) {
	struct dirent entry;
	int index = 0;
	size_t ret;

	char *subdir_fragment = subdir_path + pathlen;

	while (1) {
		entry.fname[0] = '\0';
		int next = dir_next(fd, index, &entry);

		if (next < 0) { return; }

		if ((sstrcmp(entry.fname, ".") == 0)
				|| (sstrcmp(entry.fname, "..") == 0)) {
			index = next;
			continue;
		}

		for (int i = 0; i < level; i++) {
			printf("  ");
		}

		if (entry.flags & F_DIRECTORY) {
			printf("%s/\n", entry.fname);
			ret = sprintf(subdir_fragment, "%s/", entry.fname);

			int sub = sc_file_open(subdir_path, 0);

			tree(pathlen + ret, level + 1, sub);
		} else {
			printf("%s\n", entry.fname);
		}
		index = next;
	}
}
int main(char *args) {
	const char *path;
	int fd;
	size_t ret;

	if (args == NULL) {
		path = "/";
	} else {
		path = args;
	}

	fd = sc_file_open(path, 0);

	if (fd == -1) {
		printf("Directory not found: '%s'\n", args);
		return -1;
	}

	strcpy(subdir_path, path);

	ret = strlen(path);

	tree(ret, 0, fd);

	return 0;
}
