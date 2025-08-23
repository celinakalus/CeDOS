#ifndef FAT_H
#define FAT_H

#include <stdint.h>

#include "file.h"

void FAT_init();
int FAT_dir_next(file_t *file, int index, struct dirent *entry);
struct file *FAT_open(const char *path, int flags);
ssize_t FAT_read(file_t *file, char *buffer, size_t count);
off_t FAT_lseek(file_t *file, off_t offset, int whence);
off_t FAT_tell(file_t *file);

extern file_operations_t FAT_fops;


#endif
