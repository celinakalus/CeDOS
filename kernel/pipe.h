#ifndef PIPE_H
#define PIPE_H

#include "file.h"

#define PIPE_BUFFER_SIZE 512

struct pipe_file {
	struct file read_end;
	struct file write_end;

	int read_head;
	int write_head;

	uint8_t buffer[PIPE_BUFFER_SIZE];
};

struct pipe_file *pipe_create(void);

#endif

