#ifndef FAT12_H
#define FAT12_H

#include "string.h"
#include <stdint.h>
#include <stddef.h>

typedef int32_t fatoff_t;

struct FAT12_ops;
struct FAT12_desc;

/**
 * @brief Structure holding metadata about a single FAT12 partition
 */
struct FAT12_desc {
	/* logical block addresses of FAT regions */
	uint32_t FAT1_lba;
	uint32_t FAT2_lba;
	uint32_t root_lba;
	uint32_t data_lba;

	/* FAT parameters, read out from boot sector */
	uint32_t bytes_per_sect;
	uint32_t sect_per_cluster;
	uint32_t num_reserved_sectors;
	uint32_t num_FAT;
	uint32_t max_root_dir_entries;
	uint32_t total_log_sectors;
	uint32_t media_desc;
	uint32_t log_sect_per_fat;

	/* calculated cluster size in bytes */
	uint32_t cluster_size;

	struct FAT12_ops *ops;
};

/**
 * @brief Structure holding function pointers needed by the FAT12 driver
 */
struct FAT12_ops {
	ssize_t (*read)(struct FAT12_desc *desc, void *buf, size_t count);
	fatoff_t (*lseek)(struct FAT12_desc *desc, fatoff_t offset, int whence);
};

#define FAT12_DIRECTORY (1 << 0)

/**
 * @brief Interface for directory entry metadata
 */
struct FAT12_dirent {
	uint16_t first_cluster;
	uint32_t size;
	uint32_t flags;
	char fname[128];
};


void FAT12_init(struct FAT12_desc *, struct FAT12_ops *);
void *FAT12_read_cluster(struct FAT12_desc *, uint16_t, void *);
int FAT12_dir_next(struct FAT12_desc *, uint16_t, unsigned int, struct FAT12_dirent *);
uint16_t FAT12_next_cluster(struct FAT12_desc *, uint16_t);

#endif
