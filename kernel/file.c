#include "file.h"
#include "fat.h"
#include "common/list.h"
#include "pipe.h"

#include "drivers/tty.h"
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

struct file *stdin_file, *stdout_file, *fat_root_file, *pipe_file;

struct file *get_stdin(void) {
	return stdin_file;
}

struct file *get_stdout(void) {
	return stdout_file;
}

int file_init() {
	stdin_file = malloc(sizeof(struct file));
	stdin_file->fops = &tty_fops;
	stdin_file->stdio_id = 0;
	list_append(&file_list, &(stdin_file->node));

	stdout_file = malloc(sizeof(struct file));
	stdout_file->fops = &tty_fops;
	stdout_file->stdio_id = 1;
	list_append(&file_list, &(stdout_file->node));

	// FAT root
	fat_root_file = malloc(sizeof(struct file));
	fat_root_file->fops = &FAT_fops;
	fat_root_file->stdio_id = 0;
	list_append(&file_list, &(fat_root_file->node));

	// pipe
	pipe_file = malloc(sizeof(struct file));
	pipe_file->fops = &pipe_fops;
	pipe_file->stdio_id = 0;
	list_append(&file_list, &(pipe_file->node));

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

	while (*pathname == '/') {
		pathname++;
	}

	return file_openat(new_fd, pathname, flags);
}

struct file *get_process_local_file(int fd) {
	PROCESS_ID pid = get_current_process();
	PRINT_DBG("pid: %i\n", pid);
	PROCESS *p = get_process(pid);

	if (fd > MAX_PROCESS_LOCAL_FILES) {
		return NULL;
	}

	return p->file_table[fd];
}

int set_process_local_file(int fd, struct file *file) {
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

int file_openat(int fd, const char *fname, int flags) {

	PRINT_DBG("Given fd: %i\n", fd);
	PRINT_DBG("New fd:   %i\n", new_fd);

	struct file *handle = NULL;
	const char *suffix;

	if (fd < 0) { return -1; }

	if ((suffix = path_rem_prefix(fname, "/dev")) != NULL) {
		handle = devfs_open(suffix, flags);
	} else {
		handle = FAT_open(fname, flags);
	}

	if (handle == NULL) { return -1; }

	set_process_local_file(fd, handle);

	return fd;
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
