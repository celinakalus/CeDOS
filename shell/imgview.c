#include "cedos.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#include "assert.h"
#include "imgbuf.h"
#include "bitmap.h"

#include <stdint.h>

#define GMODE_TEXT 0x02
#define GMODE_VIDEO 0x13

#define VGA_BUFFER (uint8_t*)(0xA0000)

#define VGA_MODE_13_WIDTH 320
#define VGA_MODE_13_HEIGHT 200

#define MAX(x, y) (x > y ? x : y)
#define MIN(x, y) (x < y ? x : y)

void main(char *args) {
	struct image_buffer imgbuf;
	int ret;

	ret = bmp_load_file(args, &imgbuf);
	if (ret < 0) {
		printf("Could not load bitmap file: %s\n", args);
	}

	// switch video mode and display image
	graphics_set_mode(GMODE_VIDEO);

	uint8_t *gbuff = VGA_BUFFER;

	for (int y = 0; y < MIN(imgbuf.height, VGA_MODE_13_HEIGHT); y++) {
		for (int x = 0; x < MIN(imgbuf.width, VGA_MODE_13_WIDTH); x++) {
			int g_i = (VGA_MODE_13_HEIGHT - 1 - y) * VGA_MODE_13_WIDTH + x;

			gbuff[g_i] = imgbuf.buffer[y * imgbuf.width + x];
		}
	}

	while (1) {
		char c = getchar();
		if (c == 0x1B || c == 'q') { break; }
	}

	graphics_set_mode(GMODE_TEXT);
}
