#ifndef INCLUDE_DEVFS_H
#define INCLUDE_DEVFS_H

#include <stdint.h>

#include "file.h"
#include "common/list.h"
#include <string.h>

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

struct devfs_file {
	struct file file;

	struct devfs_node *node;
	struct devfs_leaf *device;
};

struct devfs_ops {
	struct devfs_file *(*open)(struct devfs_device *);
	ssize_t (*read)(struct devfs_file *, void *, size_t);
	ssize_t (*write)(struct devfs_file *, const void *, size_t);
	off_t (*lseek)(struct devfs_file *, off_t, int);
	off_t (*tell)(struct devfs_file *);
};

#define DEVFS_DEVICE(_name, _ops) { .name = _name, .ops = _ops }

extern struct devfs_ops devfs_ops_static;

struct devfs_static_device {
	const char *value;
	struct devfs_device device;
};

struct devfs_static_open_file {
	struct devfs_file file;

	struct devfs_static_device *device;
	size_t len;
	size_t pos;
};

#define DEVFS_STATIC_DEVICE(_name, _value) \
	(struct devfs_static_device) { .value = _value, .device = { .name = _name, .ops = &devfs_ops_static }}

void devfs_init();
int devfs_dir_next(file_t *file, int index, struct dirent *entry);
struct file *devfs_open(const char *path, int flags);
ssize_t devfs_read(file_t *file, char *buffer, size_t count);
ssize_t devfs_write(file_t *file, const char *buffer, size_t count);
off_t devfs_lseek(file_t *file, off_t offset, int whence);
off_t devfs_tell(file_t *file);

int devfs_create_node(struct devfs_node *, struct devfs_node *);
int devfs_register_device(struct devfs_device *, struct devfs_node *);

#endif
