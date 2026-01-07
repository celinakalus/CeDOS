#include <stddef.h>
#include <string.h>

#include "devfs.h"
#include "core.h"
#include "file.h"
#include "common/list.h"
#include "common/utils.h"
#include "common/assert.h"
#include "common/memory.h"

struct devfs_node root = {
	.sub_nodes = LIST_INIT(),
	.sub_leaves = LIST_INIT(),
	.siblings = LIST_NODE_INIT(),
	.name = "/",
};

file_operations_t devfs_fops = {
	.open = devfs_open,
	.read = devfs_read,
	.write = devfs_write,
	.dir_next = devfs_dir_next,
	.lseek = devfs_lseek,
	.tell = devfs_tell,
};

void devfs_init(void) {
	return;
}

int devfs_dir_next(file_t *file, int index, struct dirent *entry) {
	struct devfs_file *dfile = containerof(file, struct devfs_file, file);
	struct devfs_node *parent, *node;
	struct devfs_leaf *device;
	int i = 0;

	if (dfile->node == NULL) {
		return -1;
	}

	parent = dfile->node;
	printk("devfs dir_next parent %s\n", parent->name);

	LIST_FOR_EACH_ENTRY(&(parent->sub_nodes), struct devfs_node, siblings, node) {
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

	LIST_FOR_EACH_ENTRY(&(parent->sub_leaves), struct devfs_leaf, siblings, device) {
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
			file = malloc(sizeof(struct devfs_file));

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
			assert(device->dev != NULL);
			assert(device->dev->ops != NULL);

			file = device->dev->ops->open(device->dev);

			if (file == NULL) {
				return NULL;
			}

			file->device = device;
			file->node = NULL;

			file->file.flags = 0;
			file->file.fops = &devfs_fops;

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
	struct devfs_ops *ops;

	if (leaf == NULL) {
		return 0;
	}

	assert(leaf->dev != NULL);
	assert(leaf->dev->ops != NULL);

	ops = leaf->dev->ops;

	if (ops->read == NULL) {
		return 0;
	}

	return ops->read(dfile, buffer, count);
}

ssize_t devfs_write(file_t *file, const char *buffer, size_t count) {
	struct devfs_file *dfile = containerof(file, struct devfs_file, file);
	struct devfs_leaf *leaf = dfile->device;
	struct devfs_ops *ops;

	if (leaf == NULL) {
		return 0;
	}

	assert(leaf->dev != NULL);
	assert(leaf->dev->ops != NULL);

	ops = leaf->dev->ops;

	if (ops->write == NULL) {
		return 0;
	}

	return ops->write(dfile, buffer, count);
}

off_t devfs_lseek(file_t *file, off_t offset, int whence) {
	struct devfs_file *dfile = containerof(file, struct devfs_file, file);
	struct devfs_leaf *leaf = dfile->device;
	struct devfs_ops *ops;

	if (leaf == NULL) {
		return 0;
	}

	assert(leaf->dev != NULL);
	assert(leaf->dev->ops != NULL);

	ops = leaf->dev->ops;

	if (ops->lseek == NULL) {
		return 0;
	}

	return ops->lseek(dfile, offset, whence);
}

off_t devfs_tell(file_t *file) {
	struct devfs_file *dfile = containerof(file, struct devfs_file, file);
	struct devfs_leaf *leaf = dfile->device;
	struct devfs_ops *ops;

	if (leaf == NULL) {
		return 0;
	}

	assert(leaf->dev != NULL);
	assert(leaf->dev->ops != NULL);

	ops = leaf->dev->ops;

	if (ops->tell == NULL) {
		return 0;
	}

	return ops->tell(dfile);
}

int devfs_create_node(struct devfs_node *node, struct devfs_node *parent)
{
	if (node == NULL || node->name[0] == '\0') {
		return -1;
	}

	if (parent == NULL) {
		parent = &root;
	}

	printk("devfs_create_node %s -> %s\n", parent->name, node->name);

	list_append(&(parent->sub_nodes), &(node->siblings));

	node->sub_nodes  = LIST_INIT();
	node->sub_leaves = LIST_INIT();

	return 0;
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

struct static_devfs_file {
	struct devfs_file file;

	struct devfs_static_device *dev;

	size_t len;
	size_t pos;
};

static struct devfs_file *static_devfs_open(struct devfs_device *device) {
	struct static_devfs_file *ofile;
	struct devfs_static_device *sdev
			= containerof(device, struct devfs_static_device, device);

	assert(sdev->value != NULL);

	ofile = malloc(sizeof(struct static_devfs_file));
	ofile->dev = sdev;
	ofile->pos = 0;
	ofile->len = strlen(sdev->value);

	return &(ofile->file);
}

static ssize_t static_devfs_read(struct devfs_file *ofile, void *buffer, size_t size) {
	struct static_devfs_file *sofile
			= containerof(ofile, struct static_devfs_file, file);
	struct devfs_static_device *sdev
			= sofile->dev;
	char *cbuf = buffer;
	size_t i;

	for (i = 0; i < size && (i + sofile->pos <= sofile->len); i++) {
		char c = sdev->value[i + sofile->pos];
		cbuf[i] = c;
	}

	sofile->pos += i;
	return i;
}

static off_t static_devfs_lseek(struct devfs_file *ofile, off_t offset, int whence) {
	struct static_devfs_file *sofile
			= containerof(ofile, struct static_devfs_file, file);
	off_t newpos = offset;

	switch (whence) {
		case SEEK_CUR:
			newpos += sofile->pos;
			break;
		case SEEK_END:
			newpos += sofile->len;
			break;
		case SEEK_SET:
			/* nothing to do */
			break;
		default:
			return -1;
	}

	if (newpos < 0 || newpos > (off_t)sofile->len) {
		return -1;
	}

	return (sofile->pos = newpos);
}

static off_t static_devfs_tell(struct devfs_file *ofile) {
	struct static_devfs_file *sofile
			= containerof(ofile, struct static_devfs_file, file);
	return sofile->pos;
}

struct devfs_ops devfs_ops_static = {
	.open = static_devfs_open,
	.read = static_devfs_read,
	.lseek = static_devfs_lseek,
	.tell = static_devfs_tell,
};
