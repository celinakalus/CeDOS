#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "common/memory.h"
#include "common/linker.h"
#include "common/assert.h"
#include "common/utils.h"
#include "common/assembly.h"

#include <cedos/file.h>

#include "drivers/graphics.h"
#include "mm/paging.h"
#include "core.h"
#include "devfs.h"
#include "file.h"

#define VGA_MODE_13_WIDTH 320
#define VGA_MODE_13_HEIGHT 200

#define VGA_MODE_13_PALETTE_COUNT 256
#define VGA_MODE_13_PALETTE_SIZE 3

#define VGA_DAC_ADDR_READ_MODE_REG (0x03C7)
#define VGA_DAC_ADDR_WRITE_MODE_REG (0x03C8)

#define VGA_DAC_STATE_REG (0x03C7)
#define VGA_DAC_DATA_REG (0x03C9)

extern void int_10h(void);
extern void run_realmode(void *func, uint32_t eax, uint32_t ebx, uint32_t ecx);

static struct devfs_file *graphics_devfs_open(struct devfs_device *);
static ssize_t graphics_devfs_write(struct devfs_file *, const void *, size_t);
static off_t graphics_devfs_lseek(struct devfs_file *, off_t, int);
static off_t graphics_devfs_tell(struct devfs_file *);

typedef int (*graphics_write)(const void *, off_t, size_t);

static struct devfs_ops graphics_devfs_ops = {
		.open = graphics_devfs_open,
		.read = NULL,
		.write = graphics_devfs_write,
		.lseek = graphics_devfs_lseek,
		.tell = graphics_devfs_tell,
	};

static struct devfs_device vga_framebuf_devfs = {
		.name = "vga-framebuf",
		.ops = &graphics_devfs_ops,
	};

static struct devfs_device vga_palette_devfs = {
		.name = "vga-palette",
		.ops = &graphics_devfs_ops,
	};

struct graphics_devfs_file {
	struct devfs_file file;

	size_t size;
	off_t offset;
	graphics_write write;
};

int graphics_init(void) {
	VIRT_ADDR src = (VIRT_ADDR)((uint32_t)(KERNEL_VMA) + (uint32_t)(REALMD_LMA));
	uint32_t size = REALMD_SIZE;
	VIRT_ADDR dest = (VIRT_ADDR)(REALMD_VMA);

	memcpy(dest, src, size);

	devfs_register_device(&vga_framebuf_devfs, NULL);
	devfs_register_device(&vga_palette_devfs, NULL);

	return 0;
}

int graphics_set_mode(int mode) {
	run_realmode(int_10h, (uint32_t)(mode), 0, 0);
	return 0;
}

static int graphics_write_framebuf(const void *data, off_t offset, size_t size) {
	static char *const vgamem = (char *)(0xA0000);

	printk("VGA: Writing %i bytes to %p\n", size, vgamem + offset);
	memcpy(vgamem + offset, data, size);

	return 0;
}

static int graphics_write_palette(const void *palette, off_t offset, size_t size) {
	const char *data = palette;

	outb(offset, VGA_DAC_ADDR_WRITE_MODE_REG);
	for (size_t i = 0; i < size; i++) {
		outb(data[i], VGA_DAC_DATA_REG);
	}

	return 0;
}

static struct devfs_file *graphics_devfs_open(struct devfs_device *dev) {
	struct graphics_devfs_file *file
			= malloc(sizeof(struct graphics_devfs_file));

	if (dev == &vga_framebuf_devfs) {
		printk("VGA: opening framebuf devfs\n");
		file->offset = 0;
		file->size = VGA_MODE_13_HEIGHT * VGA_MODE_13_WIDTH;
		file->write = graphics_write_framebuf;
	} else if (dev == &vga_palette_devfs) {
		printk("VGA: opening framebuf devfs\n");
		file->offset = 0;
		file->size = VGA_MODE_13_PALETTE_COUNT * VGA_MODE_13_PALETTE_SIZE;
		file->write = graphics_write_palette;
	} else {
		assert(false);
	}

	return &(file->file);
}

static ssize_t graphics_devfs_write(struct devfs_file *file, const void *buf, size_t size) {
	struct graphics_devfs_file *gfile
			= containerof(file, struct graphics_devfs_file, file);
	int ret;

	if (gfile->offset + size > gfile->size) {
		size = gfile->size - gfile->offset;
	}

	assert(gfile->write != NULL);

	ret = gfile->write(buf, gfile->offset, size);

	if (ret < 0) {
		return ret;
	}

	gfile->offset += size;
	return size;
}

static off_t graphics_devfs_lseek(struct devfs_file *file, off_t offset, int whence) {
	struct graphics_devfs_file *gfile
			= containerof(file, struct graphics_devfs_file, file);
	off_t new_offset;

	switch (whence) {
		case SEEK_SET:
			new_offset = offset;
			break;
		case SEEK_END:
			new_offset = gfile->size + offset;
			break;
		case SEEK_CUR:
			new_offset = gfile->offset + offset;
			break;
		default:
			return -1;
	}

	if (new_offset < 0) {
		new_offset = 0;
	} else if ((size_t)new_offset > gfile->size) {
		new_offset = gfile->size;
	}

	return (gfile->offset = new_offset);
}

static off_t graphics_devfs_tell(struct devfs_file *file) {
	struct graphics_devfs_file *gfile
			= containerof(file, struct graphics_devfs_file, file);

	return gfile->offset;
}
