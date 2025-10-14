#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "common/fat12.h"

typedef struct {
	char jmp[3];
	char oemname[8];

	uint16_t bytes_per_sect;
	uint8_t sect_per_cluster;
	uint16_t num_reserved_sectors;
	uint8_t num_FAT;
	uint16_t max_root_dir_entries;
	uint16_t total_log_sectors;
	uint8_t media_desc;
	uint16_t log_sect_per_fat;
} __attribute__((packed))  BOOT_SECT;

typedef struct {
	char name[8];
	char ext[3];
	uint8_t file_attr;
	uint8_t user_attr;
	uint8_t del_char;
	uint16_t create_time;
	uint16_t create_date;
	uint16_t last_access_date;
	uint16_t access_rights;
	uint16_t last_modified_time;
	uint16_t last_modified_date;
	uint16_t start_of_clusters;
	uint32_t file_size;
} __attribute__((packed)) DIR_ENTRY;

typedef struct {
	uint8_t seq_num;
	uint16_t part_1[5];
	uint8_t file_attr;
	uint8_t user_attr;
	uint8_t del_char;
	uint16_t part_2[6];
	uint16_t start_of_clusters;
	uint16_t part_3[2];
} __attribute__((packed)) VFAT_LFN_ENTRY;


/**
 * @brief 
 */
/**
 * @brief Initialize FAT12 descriptor structure
 *
 * The FAT12 descriptor contains read-out and pre-computed
 * information about a given FAT12 image or disk.
 * FAT12_init initializes the descriptor \p fat based on the FAT
 * device that is accessible through the FAT12_read function.
 * 
 * @param fat FAT descriptor to be initialized.
 */
void FAT12_init(struct FAT12_desc *fat, struct FAT12_ops *ops) {
	BOOT_SECT boot_sect;

	fat->ops = ops;
	ops->lseek(fat, 0, 0);
	ops->read(fat, &boot_sect, sizeof(boot_sect));

	// copy FAT parameters from boot sector into fat descriptor
	fat->bytes_per_sect         = boot_sect.bytes_per_sect;
	fat->log_sect_per_fat       = boot_sect.log_sect_per_fat;
	fat->max_root_dir_entries   = boot_sect.max_root_dir_entries;
	fat->media_desc             = boot_sect.media_desc;
	fat->num_FAT                = boot_sect.num_FAT;
	fat->num_reserved_sectors   = boot_sect.num_reserved_sectors;
	fat->sect_per_cluster       = boot_sect.sect_per_cluster;
	fat->total_log_sectors      = boot_sect.total_log_sectors;

	// calculate starting addresses of FAT regions
	fat->FAT1_lba = fat->num_reserved_sectors;
	fat->FAT2_lba = fat->FAT1_lba + fat->log_sect_per_fat;
	fat->root_lba = fat->FAT1_lba + (fat->log_sect_per_fat * fat->num_FAT);

	long root_dir_size = fat->max_root_dir_entries * sizeof(DIR_ENTRY);
	fat->data_lba = fat->root_lba + (root_dir_size / fat->bytes_per_sect);

	// calculate cluster size
	fat->cluster_size = fat->bytes_per_sect * fat->sect_per_cluster;
}

static inline uint32_t FAT12_cluster_to_lba(const struct FAT12_desc *fat, uint16_t cluster) {
	/* FAT12 cluster numbering starts with 2. It just does. */
	const uint16_t real_cluster = cluster - 2;

	const uint32_t lba = fat->data_lba + (real_cluster * fat->sect_per_cluster);

	return lba;
}

static inline fatoff_t FAT12_lba_to_fatoff(const struct FAT12_desc *fat, uint16_t lba) {
	return ((fatoff_t)(lba) * fat->bytes_per_sect);
}

/**
 * @brief Read a single cluster from the FAT image.
 * 
 * @param fat FAT descriptor of the FAT device. The driver user has to
 * ensure that the descriptor corresponds to the FAT device accessible
 * through the FAT12_read function.
 * @param cluster Index of the cluster to read.
 * @param buffer Pointer to a cluster-sized buffer.
 */
void *FAT12_read_cluster(struct FAT12_desc *fat, uint16_t cluster, void *buffer) {
	struct FAT12_ops *ops = fat->ops;

	const uint32_t lba = FAT12_cluster_to_lba(fat, cluster);
	const fatoff_t offset = FAT12_lba_to_fatoff(fat, lba);

	ops->lseek(fat, offset, 0);
	ops->read(fat, buffer, fat->cluster_size);

	return buffer += fat->cluster_size;
}

typedef int (*dirent_fn)(struct FAT12_desc *, uint16_t, unsigned int, DIR_ENTRY *);

static int FAT12_read_root_dirent(struct FAT12_desc *fat, uint16_t cluster, unsigned int index, DIR_ENTRY *output) {
	struct FAT12_ops *ops = fat->ops;
	const fatoff_t root_off = FAT12_lba_to_fatoff(fat, fat->root_lba);
	const fatoff_t entry_off = index * sizeof(DIR_ENTRY);

	(void)cluster;

	if (index > fat->max_root_dir_entries) {
		return -1;
	}

	ops->lseek(fat, root_off + entry_off, 0);
	ops->read(fat, output, sizeof(DIR_ENTRY));

	return 0;
}

static int FAT12_read_dirent(struct FAT12_desc *fat, uint16_t cluster, unsigned int index, DIR_ENTRY *output) {
	struct FAT12_ops *ops = fat->ops;
	const size_t dirent_per_cluster = fat->cluster_size / sizeof(DIR_ENTRY);
	const size_t cluster_index = index / dirent_per_cluster;
	const fatoff_t entry_off = (index % dirent_per_cluster) * sizeof(DIR_ENTRY);

	for (size_t i = 0; i < cluster_index; i++) {
		cluster = FAT12_next_cluster(fat, cluster);
	}

	const uint32_t lba = FAT12_cluster_to_lba(fat, cluster);
	const fatoff_t cluster_off = FAT12_lba_to_fatoff(fat, lba);

	ops->lseek(fat, cluster_off + entry_off, 0);
	ops->read(fat, output, sizeof(DIR_ENTRY));

	return 0;
}

/**
 * @brief Given a cluster index, return the value of the FAT table.
 *
 * @param fat FAT descriptor of the FAT device.
 * @param cluster Cluster index.
 *
 * @return Value of the FAT at the given cluster index.
 */
int FAT12_dir_next(struct FAT12_desc *fat, uint16_t cluster, unsigned int index, struct FAT12_dirent *dirent) {
	int res;
	const dirent_fn read_dirent
			= (cluster < 2)
			? FAT12_read_root_dirent
			: FAT12_read_dirent;

	dirent->fname[0] = 0;

	while (1) {
		// index overflow
		if (index >= fat->max_root_dir_entries) {
			return -1;
		}

		DIR_ENTRY dir_entry;
		res = read_dirent(fat, cluster, index, &dir_entry);

		if (res != 0) {
			return -1;
		}

		// if first character of name is 0, then no subsequent entry is in use
		if (dir_entry.name[0] == 0x00) { 
			return -1; 
		}

		// deleted file
		if (dir_entry.name[0] == (char)(0xE5)) {
			index++;
			continue;
		}

		// VFAT LFN entry
		if (dir_entry.file_attr == 0x0F && dir_entry.start_of_clusters == 0 && dir_entry.file_size != 0) {
			VFAT_LFN_ENTRY *lfn_entry = (VFAT_LFN_ENTRY*)(&dir_entry);

			int offset = 13 * ((lfn_entry->seq_num & 0x3F) - 1);

			// read long file name
			for (int i = 0; i < 5; i++) {
				dirent->fname[offset++] = lfn_entry->part_1[i];
			}

			for (int i = 0; i < 6; i++) {
				dirent->fname[offset++] = lfn_entry->part_2[i];
			}

			for (int i = 0; i < 2; i++) {
				dirent->fname[offset++] = lfn_entry->part_3[i];
			}

			if (lfn_entry->seq_num & (1 << 6)) {
				dirent->fname[offset] = 0;
			}

			index++;
			continue;
		}

		dirent->flags = 0;

		if (index == 0 && (dir_entry.file_attr & 0x08) && dir_entry.file_size == 0) {
			// volume label
			index++;
			continue;

		} else if ((dir_entry.file_attr & 0x10) && dir_entry.file_size == 0) {
			// subdirectory
			dirent->flags |= FAT12_DIRECTORY;

		} else {
			// regular file

		}

		dirent->size = dir_entry.file_size;
		dirent->first_cluster = dir_entry.start_of_clusters;

		// if no VFAT LFN exists, use DOS name
		if (dirent->fname[0] == 0) {
			size_t fname_len = strrstrip(dirent->fname,
					dir_entry.name, sizeof(dir_entry.name));

			if (WHITESPACE(dir_entry.ext[0])) {
				goto ret_index;
			}

			dirent->fname[fname_len++] = '.';
			fname_len += strrstrip(dirent->fname + fname_len,
					dir_entry.ext, sizeof(dir_entry.ext));
		}

ret_index:
		return index + 1;
	}
}

/**
 * @brief Given a cluster index, return the value of the FAT table.
 * 
 * @param fat FAT descriptor of the FAT device.
 * @param cluster Cluster index.
 *
 * @return Value of the FAT at the given cluster index.
 */
uint16_t FAT12_next_cluster(struct FAT12_desc *fat, uint16_t cluster) {
	const struct FAT12_ops *ops = fat->ops;
	const fatoff_t fat_off = fat->FAT1_lba * fat->bytes_per_sect;
	const fatoff_t cluster_off = (cluster >> 1) * 3;
	uint8_t sect[3];

	ops->lseek(fat, fat_off + cluster_off, 0);
	ops->read(fat, sect, sizeof(sect));

	if (cluster & 0x01) {
		uint16_t high = (uint16_t)(sect[2]);
		uint16_t low = (uint16_t)(sect[1] & 0xF0) >> 4;
		return (high << 4) | low;
	} else {
		uint16_t low = (uint16_t)(sect[0]);
		uint16_t high = (uint16_t)(sect[1] & 0x0F) << 8;
		return low | high;
	}
}
