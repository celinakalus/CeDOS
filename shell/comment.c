#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <cedos/file.h>
#include <cedos/process.h>
#include <cedos/time.h>

void main(char *args) {
	int pipefd[2];
	int ret;

	(void)args;

	ret = sc_pipe(pipefd);
	if (ret < 0) {
		printf("Could not open pipe.\n");
		return;
	}

	printf("pipefd %i %i\n", pipefd[0], pipefd[1]);

	int old_stdout = sc_dup(1);
	int new_stdout = pipefd[1];

	sc_dup2(new_stdout, 1);
	process_spawn("/bin/ls", "/");
	sc_dup2(old_stdout, 1);
	sc_close(new_stdout);

	printf("# ");

	while (1) {
		char c;
		ssize_t size;

		size = sc_file_read(pipefd[0], &c, 1);

		if (size < 1) {
			return;
		}

		printf("%c", c);

		if (c == '\n') {
			printf("# ");
		}
	}
}

