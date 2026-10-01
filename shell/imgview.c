#include <stdio.h>
#include <stdint.h>

#include <cedos/file.h>
#include <cedos/kernel.h>

#include <cg/imgbuf.h>
#include <cg/bitmap.h>
#include <cg/vga.h>


int main(char *args) {
	struct image_buffer imgbuf;
	struct vga_context ctx;
	int ret;

	ret = bmp_load_file(args, &imgbuf);

	if (ret < 0) {
		printf("Could not load bitmap file: %s\n", args);
		return -1;
	}

	ret = vga_enter(&ctx, VGA_MODE_13);

	if (ret < 0) {
		printf("Could not enter VGA context: %i\n", ret);
		return -1;
	}

	ret = vga_palette_from_imgbuf(&ctx, &imgbuf);

	if (ret < 0) {
		printf("Could not set VGA palette: %i\n", ret);
		return -1;
	}

	ret = vga_draw_imgbuf(&ctx, &imgbuf, NULL, NULL);

	if (ret < 0) {
		printf("Could not draw imgbuf: %i\n", ret);
		return -1;
	}

	ret = vga_swap(&ctx);

	if (ret < 0) {
		printf("Could not swap VGA front/back buffer: %i\n", ret);
		return -1;
	}

	while (1) {
		char c = getchar();
		if (c == 0x1B || c == 'q') { break; }
	}

	vga_exit(&ctx);

	return 0;
}
