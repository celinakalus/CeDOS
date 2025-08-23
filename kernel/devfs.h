#ifndef INCLUDE_DEVFS_H
#define INCLUDE_DEVFS_H

#include <stdint.h>

#include "file.h"
#include "list.h"
#include "string.h"

#define DEVFS_NAME_LENGTH (32)

struct devfs_leaf;
struct devfs_device;

struct devfs_node {
	char name[DEVFS_NAME_LENGTH];

	struct list sub_nodes;
	struct list sub_leaves;

	struct list_node siblings;
};

struct devfs_leaf {
	char name[DEVFS_NAME_LENGTH];

	struct devfs_device *dev;
	struct list_node siblings;
};

struct devfs_device {
	const char *name;
	struct devfs_ops *ops;
};

struct devfs_ops {
	int (*open)(struct devfs_device *);
	ssize_t (*read)(struct devfs_device *, void *, size_t);
	off_t (*lseek)(struct devfs_device *, off_t, int);
	off_t (*tell)(struct devfs_device *);
};

void devfs_init();
int devfs_dir_next(file_t *file, int index, struct dirent *entry);
struct file *devfs_open(const char *path, int flags);
ssize_t devfs_read(file_t *file, char *buffer, size_t count);
off_t devfs_lseek(file_t *file, off_t offset, int whence);
off_t devfs_tell(file_t *file);

int devfs_register_device(struct devfs_device *, struct devfs_node *);

#endif
