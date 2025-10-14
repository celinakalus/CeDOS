#include <stddef.h>
#include <stdint.h>

#include "common/assembly.h"
#include "devfs.h"
#include "drivers/console.h"
#include <string.h>
#include "common/utils.h"
#include "common/memory.h"
#include <sched/sched.h>

#define DATA_REG(port) (port + 0x00)
#define LINE_STATUS_REG(port) (port + 0x05)

#define DATA_READY_FLAG (1 << 0)
#define TX_EMPTY_FLAG (1 << 5)

struct tty_com_devfs {
	struct devfs_device dev;

	uint32_t port;
};

static struct devfs_ops tty_com_ops;

#define TTY_COM(i, _port) { \
		.dev = { \
			.name = "tty-com" #i, \
			.ops = &tty_com_ops, \
		}, \
		.port = _port, \
	}

static struct tty_com_devfs tty_coms[] = {
		TTY_COM(1, 0x3f8),
		TTY_COM(2, 0x2f8),
		TTY_COM(3, 0x3e8),
		TTY_COM(4, 0x2e8),
		TTY_COM(5, 0x5f8),
		TTY_COM(6, 0x4f8),
		TTY_COM(7, 0x5e8),
		TTY_COM(8, 0x4e8),
	};

#define SERIAL_PORT (0x3F8)

int serial_con_init(void);
void serial_con_write_c(const char);
void serial_con_write_n(const char *, uint32_t);

CON_DRIVER serial_con = {
	.name = "Serial console",
	.init = serial_con_init,
	.write_c = serial_con_write_c,
	.write_n = serial_con_write_n
};

int serial_con_init(void) {
	return 0;
}

void serial_con_write_c(const char c) {
	outb(c, SERIAL_PORT);
}

void serial_con_write_n(const char *string, uint32_t num) {
	for (size_t i = 0; i < num; i++) {
		outb(string[i], SERIAL_PORT);
	}
}

void serial_devfs_init(void) {
	for (size_t i = 0; i < 8; i++) {
		devfs_register_device(&(tty_coms[i].dev), NULL);
	}
}

static struct devfs_file *tty_com_open(struct devfs_device *dev) {
	(void)dev;

	return malloc(sizeof(struct devfs_file));
}

static ssize_t tty_com_read(struct devfs_file *file, void *buffer, size_t size) {
	struct devfs_device *dev = file->device->dev;
	struct tty_com_devfs *tty = containerof(dev, struct tty_com_devfs, dev);
	size_t num_read = 0;
	char *out = buffer;

	while (size > num_read) {
		if ((inb(LINE_STATUS_REG(tty->port)) & DATA_READY_FLAG) == 0) {
			sched_yield();
			continue;
		}
		out[num_read++] = inb(DATA_REG(tty->port));
	}

	return num_read;
}

static ssize_t tty_com_write(struct devfs_file *file, const void *buffer, size_t size) {
	struct devfs_device *dev = file->device->dev;
	struct tty_com_devfs *tty = containerof(dev, struct tty_com_devfs, dev);
	size_t num_written = 0;
	const char *in = buffer;

	while (size > num_written) {
		if ((inb(LINE_STATUS_REG(tty->port)) & TX_EMPTY_FLAG) == 0) {
			sched_yield();
			continue;
		}
		outb(in[num_written++], DATA_REG(tty->port));
	}

	return num_written;
}

static struct devfs_ops tty_com_ops = {
		.open = tty_com_open,
		.read = tty_com_read,
		.write = tty_com_write,
		.lseek = NULL,
		.tell = NULL,
	};
