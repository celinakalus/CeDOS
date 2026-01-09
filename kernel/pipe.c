#include "common/utils.h"
#include "common/memory.h"

#include "core.h"
#include "file.h"
#include "sched/sched.h"
#include "pipe.h"

static ssize_t pipe_read(struct file *file, char *buffer, size_t size);
static ssize_t pipe_write(struct file *file, const char *buffer, size_t size);
int pipe_close(struct file *file);

file_operations_t pipe_read_fops = {
	.read   = pipe_read,
};

file_operations_t pipe_write_fops = {
	.write  = pipe_write,
};

struct pipe_file *pipe_create(void)
{
	struct pipe_file *pipe = malloc(sizeof(struct pipe_file));
	struct file *read_end = &(pipe->read_end);
	struct file *write_end = &(pipe->write_end);

	read_end->fops = &pipe_read_fops;
	read_end->size = 0;
	read_end->refcnt = 1;

	write_end->fops = &pipe_write_fops;
	write_end->size = 0;
	write_end->refcnt = 1;

	return pipe;
}

static int pipe_readc(struct pipe_file *pipe)
{
	if (pipe->write_head == pipe->read_head) {
		return -1;
	}

	int rh_next = (pipe->read_head + 1) % PIPE_BUFFER_SIZE;
	uint8_t res = pipe->buffer[pipe->read_head];
	pipe->read_head = rh_next;
	return res;
}

static int pipe_writec(struct pipe_file *pipe, uint8_t c)
{
	int wh_next = (pipe->write_head + 1) % PIPE_BUFFER_SIZE;
	if (wh_next == pipe->read_head) {
		return -1;
	}
	pipe->buffer[pipe->write_head] = c;
	pipe->write_head = wh_next;
	return c;
}

static inline int pipe_broken(struct pipe_file *pipe)
{
	return (pipe->read_end.refcnt <= 0 || pipe->write_end.refcnt <= 0);
}

static ssize_t pipe_read(struct file *file, char *buffer, size_t size)
{
	struct pipe_file *pipe = containerof(file, struct pipe_file, read_end);
	size_t i = 0;

	while (i < size) {
		int res = pipe_readc(pipe);

		if ((i > 0 || pipe_broken(pipe)) && res == -1) {
			break;
		} else if (res == -1) {
			sched_yield();
			continue;
		}

		buffer[i++] = (char)(res);
	}

	return i;
}

static ssize_t pipe_write(struct file *file, const char *buffer, size_t size)
{
	struct pipe_file *pipe = containerof(file, struct pipe_file, write_end);
	size_t i = 0;

	while (i < size) {
		int res = pipe_writec(pipe, buffer[i]);

		if ((i > 0 || pipe_broken(pipe)) && res == -1) {
			break;
		} else if (res == -1) {
			sched_yield();
			continue;
		}

		i++;
	}

	return i;
}

