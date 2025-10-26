#ifndef INCLUDE_CEDOS_FILE_H
#define INCLUDE_CEDOS_FILE_H

#include <stddef.h>
#include <stdint.h>

typedef int64_t ssize_t;

#define F_DIRECTORY (1 << 0)

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

struct dirent {
	uint32_t size;
	uint32_t flags;
	char fname[128];
};

ssize_t sc_file_read(int fd, char *buffer, size_t size);
ssize_t sc_file_write(int fd, const char *buffer, size_t size);
int sc_file_open(const char *buffer, uint32_t flags);
int sc_file_openat(int fd, const char *buffer, uint32_t flags);
int sc_file_lseek(int fd, uint32_t offset, int whence);
int sc_file_tell(int fd);

int dir_next(int fd, int index, struct dirent *entry);

#endif
