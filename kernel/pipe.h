#ifndef PIPE_H
#define PIPE_H

#include "file.h"

ssize_t pipe_read(file_t *file, char *buffer, size_t size);
ssize_t pipe_write(file_t *file, const char *buffer, size_t size);

extern file_operations_t pipe_fops;

#endif
