#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include <cedos/file.h>
#include <cedos/kernel.h>
#include <cedos/process.h>

#include <string.h>
#include "tap.h"

static void test_file_seek_tell(int fd, const char *filename) {
	int ret;
	ssize_t size;

	printf("# testing consecutive lseek and tell calls for file '%s' (%x)\n",
			filename, fd);

	ret = sc_file_lseek(fd, 0, SEEK_SET);
	test_zero(ret, "seeking to start of file returns zero");

	if (ret != 0) {
		printf("# actual return: %x\n", ret);
	}

	ret = sc_file_tell(fd);
	test_zero(ret, "tell returns zero");

	if (ret != 0) {
		printf("# actual return: %x\n", ret);
	}

	size = sc_file_lseek(fd, 0, SEEK_END);
	test_true(size > 0, "seeking to end of file returns positive file size");

	ret = sc_file_tell(fd);
	test_true(size == ret, "tell returns true size of file");

	ret = sc_file_lseek(fd, 0, SEEK_CUR);
	test_true(size == ret, "seeking current position should succeed");

	ret = sc_file_tell(fd);
	test_true(size == ret, "tell returns true size of file");

	ret = sc_file_lseek(fd, -1, SEEK_CUR);
	test_true(size == ret + 1, "seeking left of current position should succeed");

	ret = sc_file_tell(fd);
	test_true(size == ret + 1, "tell returns size of file minus 1");

	ret = sc_file_lseek(fd, 2, SEEK_CUR);
	test_true(ret < 0, "seeking past end of file should fail");

	ret = sc_file_tell(fd);
	test_true(size == ret + 1, "tell output has not changed");

	ret = sc_file_lseek(fd, 0, SEEK_SET);
	test_zero(ret, "seeking back to start of file succeeds");

	ret = sc_file_tell(fd);
	test_zero(ret, "tell correctly returns 0");

	ret = sc_file_lseek(fd, 1, SEEK_CUR);
	test_true(ret == 1, "seeking right from start of file should succeed");

	ret = sc_file_tell(fd);
	test_true(ret == 1, "tell correctly returns 1");

	ret = sc_file_lseek(fd, -2, SEEK_CUR);
	test_true(ret < 0, "seeking left past start of file should fail");

	ret = sc_file_tell(fd);
	test_true(ret == 1, "tell correctly returns 1");
	printf("# return: %i\n", (int)ret);

	ret = sc_file_lseek(fd, -1, SEEK_SET);
	test_true(ret < 0, "seeking left from start of file should fail");

	ret = sc_file_tell(fd);
	test_true(ret == 1, "tell correctly returns 1");

	ret = sc_file_lseek(fd, 0, SEEK_SET);
	test_zero(ret, "seeking back to start of file succeeds");

	ret = sc_file_tell(fd);
	test_zero(ret, "tell correctly returns 0");
}

static void test_dual_file_read(int fd1, int fd2, const char *filename) {
	int ret1, ret2;
	ssize_t size1, size2;
	char c1, c2;

	printf("# testing concurrent read access to file '%s' "
			"through two file descriptors\n", filename);

	ret1 = sc_file_lseek(fd1, 0, SEEK_SET);
	ret2 = sc_file_lseek(fd2, 0, SEEK_SET);

	test_zero(ret1, "seeking to start of file successful");

	do {
		size1 = sc_file_read(fd1, &c1, 1u);
		ret1 = sc_file_tell(fd1);
		ret2 = sc_file_tell(fd2);

		if (size1 > 0 && ret1 == ret2) {
			test_true(false, "FAIL: same position in file after single read");
			printf("# failed at position %i\n", ret1);
			return;
		}

		size2 = sc_file_read(fd2, &c2, 1u);
		ret1 = sc_file_tell(fd1);
		ret2 = sc_file_tell(fd2);

		if (ret1 != ret2) {
			test_true(false, "FAIL: different positions in file");
			printf("# failed at positions %i, %i\n", ret1, ret2);
			return;
		}

		if (size1 == 0 && size2 == 0) {
			break;
		}

		if (size1 != size2) {
			test_true(false, "FAIL: read calls returned different sizes");
			printf("# failed at position %i, sizes %x, %x\n",
					ret1, size1, size2);
			return;
		}

		if (c1 != c2) {
			test_true(false, "FAIL: different values read");
			printf("# failed at position %i, values %x, %x\n",
					ret1, c1, c2);
			return;
		}
	} while (size1 > 0 && size2 > 0);

	test_true(true, "SUCCESS");
}

int main(char *args) {
	(void)args;

	/* test has no init, so we must open our own stdin/stdout */
	sc_file_openat(0, "/dev/tty-com1", 0);
	sc_file_openat(1, "/dev/tty-com1", 0);

	plan("basic_test", 59);

	int pid = 0;
	const char *filename;
	int fd = 0, fd2 = 0;
	int ret = 0;
	char buffer[128];
	ssize_t size = 0;

	test_true(true, "sanity check");
	test_zero(0, "sanity check");
	test_nonzero(1, "sanity check");

	filename = "/testfile.txt";

	pid = process_spawn("/bin/cat", filename);
	test_true(pid > 0, "successfully spawned process");

	ret = process_wait(pid);
	test_zero(ret, "process successfully terminated");

	pid = process_spawn("/bin/tree", "");
	test_true(pid > 0, "successfully spawned process");

	ret = process_wait(pid);
	test_zero(ret, "tree successfully terminated");

	pid = process_spawn("/bin/cat", "/this-file-should-not-exist");
	test_true(pid > 0, "successfully spawned process");

	ret = process_wait(pid);
	test_true(ret < 0, "process terminated with error code");

	/* FAT12 driver tests */

	printf("# testing file '%s'\n", filename);

	fd = sc_file_open(filename, 0);
	test_true(fd > 0, "successfully opened test file");

	printf("# fd: %x\n", fd);

	test_file_seek_tell(fd, filename);

	fd2 = sc_file_open(filename, 0);
	test_true(fd2 > 0, "successfully opened test file a second time");

	test_dual_file_read(fd, fd2, filename);

	/* devfs driver tests */

	filename = "/dev/kernel-ver";

	printf("# testing file '%s'\n", filename);

	fd = sc_file_open(filename, 0);
	test_true(fd > 0, "valid file descriptor");

	test_file_seek_tell(fd, filename);

	size = sc_file_read(fd, buffer, sizeof(buffer));
	test_true(size > 0, "successful read from file");

	printf("# result of reading from %s: %s", filename, buffer);

	ret = sstrcmp(buffer, "cedos-" VERSION "\n");
	test_zero(ret, "kernel version correct (expect 'cedos-" VERSION "')");

	fd2 = sc_file_open(filename, 0);
	test_true(fd2 > 0, "second valid file descriptor");

	test_dual_file_read(fd, fd2, filename);

	hard_reset();

	/* never reached */
	return 0;
}
