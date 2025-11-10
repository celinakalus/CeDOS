#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <cedos/file.h>

void tree(const char *path, int level, int fd) {
	struct dirent entry;
	int index = 0;
	char subdir_path[512];

	const size_t path_len = strlen(path);
	char *subdir_fragment = strcpy(subdir_path, path) + path_len;

	while (1) {
		int next = dir_next(fd, index, &entry);

		if (next == -1) { return; }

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
			sprintf(subdir_fragment, "%s/", entry.fname);

			int sub = sc_file_open(entry.fname, 0);

			tree(subdir_path, level + 1, sub);
		} else {
			printf("%s\n", entry.fname);
		}
		index = next;
	}
}
int main(char *args) {
	int fd;

	(void)args;

	if (args == NULL) {
		fd = sc_file_open("/", 0);
	} else {
		fd = sc_file_open(args, 0);
	}

	if (fd == -1) {
		printf("Directory not found: '%s'\n", args);
		return -1;
	}

	tree("/", 0, fd);

	return 0;
}
