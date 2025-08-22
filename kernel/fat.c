#include "file.h"
#include "fat.h"
#include "string.h"
#include "assert.h"
#include "core.h"

#include "memory.h"
#include "fat12.h"

#include <stdint.h>

file_operations_t FAT_fops = {
	NULL,           /* open */
	FAT_openat,     /* openat */
	FAT_read,       /* read */
	NULL,           /* write */
	FAT_dir_next,   /* dir_next */
	FAT_lseek,      /* lseek */
	FAT_tell        /* tell */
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
	struct FAT12_dirent bentry;

	(void)file;

	entry->flags = 0;

	int ret = FAT12_dir_next(fat_desc, file->fat_cluster, index, &bentry);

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

int FAT_openat(file_t *root, file_t *handle, const char *fname, int flags) {
	int i = 0;
	struct FAT12_dirent bentry;

	(void)flags;

	while (1) {
		i = FAT12_dir_next(fat_desc, root->fat_cluster, i, &bentry);
		if (i <= 0) { return -1; }

		if (sstrcmp(bentry.fname, fname) == 0) {
			// file found
			handle->pos = 0;
			handle->size = bentry.size;
			handle->fops = &FAT_fops;
			handle->fat_cluster = bentry.first_cluster;
			return 0;
		}
	}
}

ssize_t FAT_read(file_t *file, char *buffer, size_t count) {
	uint16_t cluster = file->fat_cluster;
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
