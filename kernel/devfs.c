#include <stddef.h>
#include <string.h>

#include "devfs.h"
#include "core.h"
#include "file.h"
#include "list.h"
#include "utils.h"
#include "assert.h"
#include "memory.h"

struct devfs_node root = {
	.sub_nodes = LIST_INIT(),
	.sub_leaves = LIST_INIT(),
	.siblings = LIST_NODE_INIT(),
	.name = { 0, }
};

struct devfs_file {
	struct file file;

	struct devfs_node *node;
	struct devfs_leaf *device;
};

file_operations_t devfs_fops = {
	.open = devfs_open,
	.read = devfs_read,
	.dir_next = devfs_dir_next,
	.lseek = devfs_lseek,
	.tell = devfs_tell,
};

void devfs_init(void) {
	return;
}

int devfs_dir_next(file_t *file, int index, struct dirent *entry) {
	struct devfs_node *node;
	struct devfs_leaf *device;
	int i = 0;

	(void)file;

	LIST_FOR_EACH_ENTRY(&root.sub_nodes, struct devfs_node, siblings, node) {
		if (i != index) {
			i++;
			continue;
		}

		printk("devfs node %i name '%s'\n", i, node->name);
		entry->flags = F_DIRECTORY;
		strcpy(entry->fname, node->name);
		entry->size = 0;
		return (i + 1);
	}

	LIST_FOR_EACH_ENTRY(&root.sub_leaves, struct devfs_leaf, siblings, device) {
		if (i != index) {
			i++;
			continue;
		}

		printk("devfs device %i (%p) name '%s'\n", i, device, device->name);
		entry->flags = 0;
		strcpy(entry->fname, device->name);
		entry->size = 0;
		return (i + 1);
	}

	return -1;
}

static struct devfs_node *find_subnode_by_name(struct devfs_node *parent, const char *name) {
	struct devfs_node *node;

	LIST_FOR_EACH_ENTRY(&parent->sub_nodes, struct devfs_node, siblings, node) {
		if (sstrcmp(node->name, name) == 0) {
			return node;
		}
	}

	return NULL;
}

static struct devfs_leaf *find_subdevice_by_name(struct devfs_node *parent, const char *name) {
	struct devfs_leaf *device;

	LIST_FOR_EACH_ENTRY(&parent->sub_leaves, struct devfs_leaf, siblings, device) {
		if (sstrcmp(device->name, name) == 0) {
			return device;
		}
	}

	return NULL;
}

struct file *devfs_open(const char *path, int flags) {
	struct devfs_node *parent = &root;
	struct devfs_node *node;
	struct devfs_leaf *device;
	struct devfs_file *file = NULL;
	const char *path_part = path;
	char fragment[128];
	size_t fragment_size = 0;

	(void)flags;

	while (1) {
		path_part = next_path_fragment(path_part, fragment, &fragment_size);

		if (fragment_size <= 0) {
			/* we can only be here if the previous iteration ended on a node,
			 * not a device. */
			file = malloc(sizeof(struct devfs_leaf));

			file->node = parent;
			file->device = NULL;

			file->file.flags = F_DIRECTORY;
			file->file.fops = &devfs_fops;

			break;
		}

		node = find_subnode_by_name(parent, fragment);

		if (node != NULL) {
			/* fragment found; continue to next fragment */
			parent = node;
			continue;
		}

		device = find_subdevice_by_name(parent, fragment);

		if (device != NULL) {
			/* fragment found; leaves do not have children, so exit. */
			file = malloc(sizeof(struct devfs_leaf));

			file->device = device;
			file->node = NULL;

			file->file.flags = 0;
			file->file.fops = &devfs_fops;

			assert(device->dev != NULL);
			assert(device->dev->ops != NULL);

			device->dev->ops->open(device->dev);

			break;
		}

		/* if we are here, fragment was not found. */
		return NULL;
	}

	return &(file->file);
}

ssize_t devfs_read(file_t *file, char *buffer, size_t count) {
	struct devfs_file *dfile = containerof(file, struct devfs_file, file);
	struct devfs_leaf *leaf = dfile->device;
	struct devfs_device *dev;
	struct devfs_ops *ops;

	if (leaf == NULL) {
		return 0;
	}

	assert(leaf->dev != NULL);
	assert(leaf->dev->ops != NULL);

	dev = leaf->dev;
	ops = leaf->dev->ops;

	if (ops->read == NULL) {
		return 0;
	}

	return ops->read(dev, buffer, count);
}

off_t devfs_lseek(file_t *file, off_t offset, int whence) {
	struct devfs_file *dfile = containerof(file, struct devfs_file, file);
	struct devfs_leaf *leaf = dfile->device;
	struct devfs_device *dev;
	struct devfs_ops *ops;

	if (leaf == NULL) {
		return 0;
	}

	assert(leaf->dev != NULL);
	assert(leaf->dev->ops != NULL);

	dev = leaf->dev;
	ops = leaf->dev->ops;

	if (ops->lseek == NULL) {
		return 0;
	}

	return ops->lseek(dev, offset, whence);
}

off_t devfs_tell(file_t *file) {
	struct devfs_file *dfile = containerof(file, struct devfs_file, file);
	struct devfs_leaf *leaf = dfile->device;
	struct devfs_device *dev;
	struct devfs_ops *ops;

	if (leaf == NULL) {
		return 0;
	}

	assert(leaf->dev != NULL);
	assert(leaf->dev->ops != NULL);

	dev = leaf->dev;
	ops = leaf->dev->ops;

	if (ops->tell == NULL) {
		return 0;
	}

	return ops->tell(dev);
}

int devfs_register_device(struct devfs_device *device, struct devfs_node *parent) {
	struct devfs_leaf *leaf;

	if (device == NULL || device->name == NULL || device->ops == NULL) {
		return -1;
	}

	if (strlen(device->name) > DEVFS_NAME_LENGTH) {
		return -1;
	}

	if (parent == NULL) {
		parent = &root;
	}

	leaf = malloc(sizeof(struct devfs_leaf));
	leaf->dev = device;
	strcpy(leaf->name, device->name);
	list_append(&(parent->sub_leaves), &(leaf->siblings));

	return 0;
}

static int static_devfs_open(struct devfs_device *device) {
	struct devfs_static_device *sdev
			= containerof(device, struct devfs_static_device, device);

	assert(sdev->value);
	sdev->pos = 0;
	sdev->len = strlen(sdev->value);

	return 0;
}

static ssize_t static_devfs_read(struct devfs_device *device, void *buffer, size_t size) {
	struct devfs_static_device *sdev
			= containerof(device, struct devfs_static_device, device);
	char *cbuf = buffer;
	size_t i;

	for (i = 0; i < size && (i + sdev->pos <= sdev->len); i++) {
		char c = sdev->value[i + sdev->pos];
		cbuf[i] = c;
	}

	sdev->pos += i;
	return i;
}

struct devfs_ops devfs_ops_static = {
	.open = static_devfs_open,
	.read = static_devfs_read,
};
