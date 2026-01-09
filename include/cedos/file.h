#ifndef INCLUDE_CEDOS_FILE_H
#define INCLUDE_CEDOS_FILE_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#define F_DIRECTORY (1 << 0)

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

#define O_RDONLY 1
#define O_WRONLY 2
#define O_RDWR   3
#define O_APPEND 4
#define O_CREAT  5
#define O_TRUNC  6

struct dirent {
	uint32_t size;
	uint32_t flags;
	char fname[128];
};

ssize_t sc_file_read(int fd, char *buffer, size_t size);
ssize_t sc_file_write(int fd, const char *buffer, size_t size);
int sc_file_open(const char *buffer, uint32_t flags);
int sc_file_openat(int fd, const char *buffer, uint32_t flags);
off_t sc_file_lseek(int fd, off_t offset, int whence);
int sc_file_tell(int fd);

int dir_next(int fd, int index, struct dirent *entry);

int sc_pipe(int pipefd[2]);
int sc_dup(int oldfd);
int sc_dup2(int oldfd, int newfd);
int sc_close(int fd);

#endif
