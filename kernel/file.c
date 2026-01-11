#include "file.h"
#include "cedos/process.h"
#include "fat.h"
#include "common/list.h"
#include "pipe.h"

#include "core.h"

#include "common/memory.h"

#include "common/list.h"

#include "sched/sched.h"
#include "sched/process.h"
#include <string.h>

#include "devfs.h"

#ifdef DEBUG
#define PRINT_DBG(...) printk("[" __FILE__ "] " __VA_ARGS__)
#else
#define PRINT_DBG(...) {}
#endif

//const int root_fd = 0x1000;

struct list file_list = LIST_INIT();
int next_free = 0;

int file_init() {
	return 0;
}

static int get_process_next_free(void) {
	PROCESS_ID pid = get_current_process();
	PRINT_DBG("pid: %i\n", pid);
	PROCESS *p = get_process(pid);

	for (int fd = 0; fd < MAX_PROCESS_LOCAL_FILES; fd++) {
		if (p->file_table[fd] == NULL) { return fd; }
	}

	return -1;
}

int file_open(const char *pathname, int flags) {
	int new_fd = get_process_next_free();

	return file_openat(new_fd, pathname, flags);
}

static struct file *get_process_local_file(int fd) {
	PROCESS_ID pid = get_current_process();
	PRINT_DBG("pid: %i\n", pid);
	PROCESS *p = get_process(pid);

	if (fd < 0 || fd >= MAX_PROCESS_LOCAL_FILES) {
		return NULL;
	}

	return p->file_table[fd];
}

static int set_process_local_file(int fd, struct file *file) {
	PROCESS_ID pid = get_current_process();
	PRINT_DBG("pid: %i\n", pid);
	PROCESS *p = get_process(pid);

	if (fd > MAX_PROCESS_LOCAL_FILES) {
		return -1;
	}

	p->file_table[fd] = file;
	return fd;
}

static const char* path_rem_prefix(const char *path, const char *prefix) {
	const char *path_part = path, *pref_part = prefix;
	char path_frag[128], pref_frag[128];
	size_t path_frag_size, pref_frag_size;
	const char *suffix;

	while (1) {
		suffix = path_part;
		path_part = next_path_fragment(path_part, path_frag, &path_frag_size);
		pref_part = next_path_fragment(pref_part, pref_frag, &pref_frag_size);

		if (pref_frag_size == 0) {
			return suffix;
		}

		if (path_frag_size == 0) {
			return NULL;
		}

		if (pref_frag_size != path_frag_size) {
			return NULL;
		}

		if (sstrcmp(path_frag, pref_frag) != 0) {
			return NULL;
		}
	}
}

int file_pipe(int pipefd[2]) {
	struct pipe_file *pipe = pipe_create();
	struct file *read_end = &(pipe->read_end);
	struct file *write_end = &(pipe->write_end);

	pipefd[0] = get_process_next_free();

	if (pipefd[0] < 0) {
		return -1;
	}

	set_process_local_file(pipefd[0], read_end);

	pipefd[1] = get_process_next_free();

	if (pipefd[1] < 0) {
		return -1;
	}

	set_process_local_file(pipefd[1], write_end);

	list_append(&file_list, &(read_end->node));
	list_append(&file_list, &(write_end->node));

	return 0;
}

int file_openat(int fd, const char *fname, int flags) {

	PRINT_DBG("Given fd: %i\n", fd);
	PRINT_DBG("New fd:   %i\n", new_fd);

	struct file *handle = NULL;
	const char *suffix;

	if (fd < 0 || fname == NULL) { return -1; }

	if ((suffix = path_rem_prefix(fname, "/dev")) != NULL) {
		handle = devfs_open(suffix, flags);
	} else {
		handle = FAT_open(fname, flags);
	}

	if (handle == NULL) { return -1; }

	set_process_local_file(fd, handle);
	handle->refcnt = 1;

	return fd;
}

int file_close(int fd)
{
	struct file *file = get_process_local_file(fd);

	if (file == NULL) {
		return -1;
	}

	file->refcnt--;

	set_process_local_file(fd, NULL);

	return 0;
}

int file_dup(int oldfd)
{
	file_t *oldfile;
	int newfd;

	oldfile = get_process_local_file(oldfd);

	if (oldfile == NULL) {
		return -1;
	}

	newfd = get_process_next_free();

	if (newfd < 0) {
		return -1;
	}

	set_process_local_file(newfd, oldfile);
	oldfile->refcnt++;

	return newfd;
}

int file_dup2(int oldfd, int newfd)
{
	file_t *oldfile;

	oldfile = get_process_local_file(oldfd);

	if (oldfile == NULL) {
		return -1;
	}

	file_close(newfd);

	set_process_local_file(newfd, oldfile);
	oldfile->refcnt++;

	return newfd;
}

ssize_t file_read(int fd, char *buffer, size_t size) {
	if (fd < 0) { return 0; }

	file_t *file = get_process_local_file(fd);

	if (file == NULL) { return -1; }

	if (file->fops->read == NULL) { return -1; }

	return file->fops->read(file, buffer, size);
}

ssize_t file_write(int fd, char *buffer, size_t size) {
	if (fd < 0) { return 0; }

	file_t *file = get_process_local_file(fd);

	if (file == NULL) { return -1; }

	if (file->fops->write == NULL) { return -1; }

	return file->fops->write(file, buffer, size);
}

int file_dir_next(int fd, int index, struct dirent *entry) {
	if (fd < 0) { return -1; }

	file_t *file = get_process_local_file(fd);

	if (file == NULL) { return -1; }

	if (file->fops->dir_next == NULL) { return -1; }

	return file->fops->dir_next(file, index, entry);
}

off_t file_lseek(int fd, off_t offset, int whence) {
	if (fd < 0) { return -1; }

	file_t *file = get_process_local_file(fd);

	if (file == NULL) { return -1; }

	if (file->fops->lseek == NULL) { return -1; }

	return file->fops->lseek(file, offset, whence);
}

off_t file_tell(int fd) {
	if (fd < 0) { return -1; }

	file_t *file = get_process_local_file(fd);

	if (file == NULL) { return -1; }

	if (file->fops->tell == NULL) { return -1; }

	return file->fops->tell(file);
}
