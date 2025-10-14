#include <stdint.h>
#include <stddef.h>

#include <string.h>

#include "common/fat12.h"
#include "common/assembly.h"

#define SERIAL_PORT (0x3F8)

void printc(char c) {
	outb(c, SERIAL_PORT);
}

void print_hexc(char value) {
	char lut[] = "0123456789ABCDEF";

	uint8_t low = value & 0x0F;
	uint8_t high = value >> 4;

	printc(lut[high]);
	printc(lut[low]);
}

void print_hexint(uint32_t value) {
	char *bytes = (char *)&value;

	for (int i = 3; i >= 0; i--) {
		print_hexc(bytes[i]);
	}
}

void print_string(const char *str) {
	while (*str != 0) {
		printc(*(str++));
	}
}

void assert_failed(const char *message) {
	print_string(message);

	while (1) {}
}

struct FAT12_desc fat_desc;

static fatoff_t curr_offset = 0;

static ssize_t bd_read(struct FAT12_desc *fat, void *buf, size_t size) {
	const void *FAT_addr = (void*)(0x10000);
	const void *src_addr = FAT_addr + curr_offset;

	(void)fat;

	print_string("read ");
	print_hexint((uint32_t)src_addr);
	printc(' ');
	print_hexint((uint32_t)size);
	printc('\n');

	memcpy(buf, src_addr, size);

	return size;
}

static fatoff_t bd_lseek(struct FAT12_desc *fat, fatoff_t offset, int whence) {
	(void)fat;
	(void)whence;

	print_string("lseek ");
	print_hexint((uint32_t)offset);
	printc('\n');

	curr_offset = offset;

	return curr_offset;
}

static struct FAT12_ops fat_ops = {
	.read = bd_read,
	.lseek = bd_lseek,
};

int load_kernel() {
	struct FAT12_dirent dirent;

	// debug output
	uint8_t *dbuf = (uint8_t *)(0x10000);
	for (int i = 0; i < 16; i++) {
		uint8_t value = dbuf[i];
		print_hexc(value);
		printc(' ');
	}

	print_string("FAT12_init\n");

	FAT12_init(&fat_desc, &fat_ops);

	int i = 0;

	while (1) {
		i = FAT12_dir_next(&fat_desc, 0, i, &dirent);

		print_string("dir_next: ");
		print_hexint((uint32_t)i);
		printc('\n');

		if (i <= 0) {
			print_string("kernel not found\n");
			return -1;
		}

		print_string("fname: ");
		print_string(dirent.fname);
		print_string("\n");

		if (!(strcmp(dirent.fname, "kernel.bin"))) { break; }
		if (!(strcmp(dirent.fname, "KERNEL.BIN"))) { break; }
	}

	print_string("kernel found\n");

	// copy all clusters
	uint16_t cluster = dirent.first_cluster;
	uint8_t *buffer = (uint8_t *)(0x100000);
	while (1) {
		buffer = FAT12_read_cluster(&fat_desc, cluster, buffer);
		cluster = FAT12_next_cluster(&fat_desc, cluster);

		if (cluster == 0xFFF || cluster == 0x000) { break; }
	}

	return 0;
}
