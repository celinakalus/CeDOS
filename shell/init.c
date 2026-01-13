#include <cedos/file.h>
#include <cedos/process.h>
#include <stdio.h>

int main(char *args)
{
	(void)args;

	sc_file_openat(0, "/dev/tty-com2", 0);
	sc_file_openat(1, "/dev/tty-com2", 0);
	process_spawn("/bin/shelf", "");

	sc_file_openat(0, "/dev/tty-ps2", 0);
	sc_file_openat(1, "/dev/tty-vga", 0);
	process_spawn("/bin/shelf", "");

	while (1) {}

	return 0;
}
