#include <stdio.h>
#include <stdint.h>

#include "cedos.h"

#include "string.h"
#include "tap.h"

void main(char *args) {
	(void)args;

	plan("basic_test", 9);

	int pid = 0;
	int fd = 0;
	int ret = 0;
	char buffer[128];
	ssize_t size = 0;

	test_true(true, "sanity check");
	test_zero(0, "sanity check");
	test_nonzero(1, "sanity check");

	pid = process_spawn("cat", "testfile.txt");
	test_nonzero(pid, "successfully spawned process");

	ret = process_wait(pid);
	test_zero(ret, "process successfully terminated");

	pid = process_spawn("tree", "");
	ret = process_wait(pid);
	test_zero(ret, "tree successfully terminated");

	fd = sc_file_open("/dev/kernel-ver", 0);
	test_true(fd > 0, "valid file descriptor for /dev/kernel-ver");

	size = sc_file_read(fd, buffer, sizeof(buffer));
	test_true(size > 0, "successful read from /dev/kernel-ver");

	printf("# result of reading /dev/kernel-ver: %s", buffer);

	ret = sstrcmp(buffer, "cedos-" VERSION "\n");
	test_zero(ret, "kernel version correct (expect 'cedos-" VERSION "')");

	hard_reset();
}
