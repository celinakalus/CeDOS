#include "file.h"
#include "fat.h"
#include "string.h"
#include "assert.h"
#include "core.h"

#include "memory.h"
#include "fat12.h"
#include "utils.h"

#include <stdint.h>

file_operations_t FAT_fops = {
	.open      = FAT_open,
	.read      = FAT_read,
	.dir_next  = FAT_dir_next,
	.lseek     = FAT_lseek,
	.tell      = FAT_tell
};

struct fat_file {
	struct file file;

	uint16_t fat_cluster;
};

uint8_t *cluster_buffer;

struct FAT12_desc *fat_desc;

static fatoff_t curr_offset = 0;

static ssize_t bd_read(struct FAT12_desc *fat, void *buf, size_t size) {
	const void *FAT_addr = (void*)(0x10000);
	const void *src_addr = FAT_addr + curr_offset;

	(void)fat;

	memcpy(buf, src_addr, size);

	return size;
}

static fatoff_t bd_lseek(struct FAT12_desc *fat, fatoff_t offset, int whence) {
	(void)fat;
	(void)whence;

	curr_offset = offset;

	return curr_offset;
}

static struct FAT12_ops fat_ops = {
	.read = bd_read,
	.lseek = bd_lseek,
};


void FAT_init() {
	fat_desc = malloc(sizeof(struct FAT12_desc));

	FAT12_init(fat_desc, &fat_ops);

	cluster_buffer = malloc(fat_desc->cluster_size);
}


int FAT_dir_next(file_t *file, int index, struct dirent *entry) {
	struct fat_file *container;
	struct FAT12_dirent bentry;

	if (!(file->flags & F_DIRECTORY)) {
		return -1;
	}

	entry->flags = 0;
	container = containerof(file, struct fat_file, file);

	int ret = FAT12_dir_next(fat_desc, container->fat_cluster, index, &bentry);

	if (ret < 0) {
		return ret;
	}

	strcpy(entry->fname, bentry.fname);
	entry->size = bentry.size;

	if ((bentry.flags & FAT12_DIRECTORY) && (bentry.size == 0)) {
		entry->flags |= F_DIRECTORY;
	}

	return ret;
}

static const char *next_path_fragment(const char *path, char *buffer, size_t *size) {
	size_t pos = 0;

	while (path[pos] != 0) {
		if (pos == 0 && path[pos] == '/') {
			/* skip slashes at the start */
			path++;
			continue;
		} else if (path[pos] == '/' || path[pos] == '\0') {
			break;
		} else {
			/* copy path fragment to buffer */
			buffer[pos] = path[pos];
			pos++;
		}
	}

	buffer[pos] = '\0';
	*size = pos;
	return path + pos;
}

struct file *FAT_open(const char *path, int flags) {
	int i = 0;
	struct FAT12_dirent bentry = { 0, };
	uint16_t dir_cluster = 0; /* root */
	const char *path_part = path;
	char fragment[128];
	size_t fragment_size;
	struct fat_file *container;
	struct file *handle;

	path_part = next_path_fragment(path_part, fragment, &fragment_size);
	printk("fragment: %s\n", fragment);

	while (fragment_size > 0) {
		i = FAT12_dir_next(fat_desc, dir_cluster, i, &bentry);
		if (i <= 0) { return NULL; }

		if (sstrcmp(bentry.fname, fragment) != 0) {
			/* not our fragment; continue to next file in directory */
			printk("  continuing at %s (not ours)\n", fragment);
			continue;
		}

		/* we have found the current fragment; get the next one */
		path_part = next_path_fragment(path_part, fragment, &fragment_size);
		printk("next fragment: %s\n", fragment);

		dir_cluster = bentry.first_cluster;
		if ((bentry.flags & FAT12_DIRECTORY) && (fragment_size > 0)) {
			/* there are more path fragments; continue through the tree */
			printk("  continuing at %s (not a dir)\n", fragment);
			continue;
		}

		if (fragment_size > 0) {
			/* more path fragments, but not a directory; error. */
			printk("  error at %s (path too long)\n", fragment);
			return NULL;
		}
	}

	/* file found. */
	container = malloc(sizeof(struct fat_file));
	handle = &(container->file);

	handle->pos = 0;
	handle->size = bentry.size;
	handle->fops = &FAT_fops;

	container->fat_cluster = dir_cluster;

	if ((dir_cluster == 0) || (bentry.flags & FAT12_DIRECTORY)) {
		handle->flags = F_DIRECTORY | flags;
	} else {
		handle->flags = (~F_DIRECTORY) & flags;
	}

	return handle;
}

ssize_t FAT_read(file_t *file, char *buffer, size_t count) {
	struct fat_file *container = containerof(file, struct fat_file, file);
	uint16_t cluster = container->fat_cluster;
	fpos_t offset = file->pos;
	size_t file_size = file->size, size = 0;

	if (offset + count > file_size) {
		count = file_size - offset;
	}

	while (offset >= fat_desc->cluster_size) {
		cluster = FAT12_next_cluster(fat_desc, cluster);
		if (cluster == 0xFFF || cluster == 0x000) { return -1; }
		offset -= fat_desc->cluster_size;
	}

	while (count > 0) {
		if (cluster == 0xFFF || cluster == 0x000) { break; }

		FAT12_read_cluster(fat_desc, cluster, cluster_buffer);
		cluster = FAT12_next_cluster(fat_desc, cluster);

		uint32_t memcpy_size;

		if (offset + count > fat_desc->cluster_size) {
			memcpy_size = (fat_desc->cluster_size - offset);
		} else {
			memcpy_size = count;
		}

		memcpy(buffer, (cluster_buffer + offset), memcpy_size);

		offset = 0;
		count -= memcpy_size;
		buffer += memcpy_size;
		size += memcpy_size;
	}

	file->pos += size;

	return size;
}

off_t FAT_lseek(file_t *file, off_t offset, int whence) {
	if (whence == SEEK_SET) {
		file->pos = offset;
	} else if (whence == SEEK_CUR) {
		file->pos += offset;
	} else if (whence == SEEK_END) {
		// to be implemented
	} else {
		kpanic("Wrong whence!");
	}
	return file->pos;
}

off_t FAT_tell(file_t *file) {
	return file->pos;
}
