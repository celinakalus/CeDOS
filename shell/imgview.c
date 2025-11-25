#include <cg/vga.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
	}

	// switch video mode and display image
	vga_enter(&ctx, VGA_MODE_13);

	vga_palette_from_imgbuf(&ctx, &imgbuf);
	vga_draw_imgbuf(&ctx, &imgbuf);
	vga_swap(&ctx);

	while (1) {
		char c = getchar();
		if (c == 0x1B || c == 'q') { break; }
	}

	vga_exit(&ctx);

	return 0;
}
