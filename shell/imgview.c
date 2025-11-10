#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include <cedos/file.h>
#include <cedos/kernel.h>

#include <cg/imgbuf.h>
#include <cg/bitmap.h>


#define GMODE_TEXT 0x02
#define GMODE_VIDEO 0x13

#define VGA_MODE_13_WIDTH 320
#define VGA_MODE_13_HEIGHT 200

#define MAX(x, y) (x > y ? x : y)
#define MIN(x, y) (x < y ? x : y)

static void graphics_write_palette(const char *data, size_t size) {
	static int fd = -1;

	if (fd < 0) {
		fd = sc_file_open("/dev/vga-palette", 0);
	}

	sc_file_write(fd, data, size);
}

static void graphics_write_framebuf(const char *data, size_t size) {
	static int fd = -1;

	if (fd < 0) {
		fd = sc_file_open("/dev/vga-framebuf", 0);
	}

	sc_file_write(fd, data, size);
}

int main(char *args) {
	struct image_buffer imgbuf;
	int ret;

	ret = bmp_load_file(args, &imgbuf);
	if (ret < 0) {
		printf("Could not load bitmap file: %s\n", args);
	}

	// switch video mode and display image
	graphics_set_mode(GMODE_VIDEO);

	uint8_t vga_palette[256 * 3];

	for (size_t i = 0; i < imgbuf.num_colors; i++) {
		vga_palette[3 * i + 0] = ((uint8_t*)imgbuf.palette)[4 * i + 2] >> 2;
		vga_palette[3 * i + 1] = ((uint8_t*)imgbuf.palette)[4 * i + 1] >> 2;
		vga_palette[3 * i + 2] = ((uint8_t*)imgbuf.palette)[4 * i + 0] >> 2;
	}

	graphics_write_palette((const char *)vga_palette, imgbuf.num_colors * 3);

	uint8_t *gbuff = malloc(VGA_MODE_13_WIDTH * VGA_MODE_13_HEIGHT);

	for (int y = 0; y < MIN(imgbuf.height, VGA_MODE_13_HEIGHT); y++) {
		for (int x = 0; x < MIN(imgbuf.width, VGA_MODE_13_WIDTH); x++) {
			int g_i = (VGA_MODE_13_HEIGHT - 1 - y) * VGA_MODE_13_WIDTH + x;

			gbuff[g_i] = imgbuf.buffer[y * imgbuf.width + x];
		}
	}

	graphics_write_framebuf((const char *)gbuff,
			VGA_MODE_13_WIDTH * VGA_MODE_13_HEIGHT);

	while (1) {
		char c = getchar();
		if (c == 0x1B || c == 'q') { break; }
	}

	graphics_set_mode(GMODE_TEXT);

	return 0;
}
