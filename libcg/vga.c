#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <cedos/kernel.h>
#include <cedos/file.h>

#include <cg/imgbuf.h>
#include <cg/rect.h>
#include <cg/util.h>
#include <cg/vga.h>

#define VGA_MODE_13_WIDTH 320
#define VGA_MODE_13_HEIGHT 200

#define SWAP(x, y) do { \
		typeof(x) tmp = x; \
		x = y; \
		y = tmp; \
	} while (0)

int vga_palette_from_imgbuf(struct vga_context *ctx, struct image_buffer *imgbuf)
{
	for (size_t i = 0; i < imgbuf->num_colors; i++) {
		ctx->palette[3 * i + 0] = ((uint8_t*)imgbuf->palette)[4 * i + 2] >> 2;
		ctx->palette[3 * i + 1] = ((uint8_t*)imgbuf->palette)[4 * i + 1] >> 2;
		ctx->palette[3 * i + 2] = ((uint8_t*)imgbuf->palette)[4 * i + 0] >> 2;
	}

	ctx->palette_dirty = 1;

	return 0;
}

int vga_draw_imgbuf(struct vga_context *ctx, struct image_buffer *imgbuf)
{
	for (uint32_t y = 0; y < MIN2(imgbuf->size.height, ctx->screen.height); y++) {
		for (uint32_t x = 0; x < MIN2(imgbuf->size.width, ctx->screen.width); x++) {
			char color = imgbuf_sample(imgbuf, x, y);
			(void)vga_set(ctx, x, y, color);
		}
	}

	return 0;
}

int vga_fill_rect(struct vga_context *ctx, const struct rect *r, char color)
{
	const int xr = r->x + r->width;
	const int yr = r->y + r->height;

	for (uint32_t y = r->y; y < MIN2(yr, ctx->screen.height); y++) {
		for (uint32_t x = r->x; x < MIN2(xr, ctx->screen.height); x++) {
			(void)vga_set(ctx, x, y, color);
		}
	}

	return 0;
}

int vga_enter(struct vga_context *ctx, int mode)
{
	memset(ctx, 0, sizeof(*ctx));

	switch (mode) {
		case VGA_MODE_13:
			ctx->screen = (struct rect) {
				.x      = 0,
				.y      = 0,
				.width  = VGA_MODE_13_WIDTH,
				.height = VGA_MODE_13_HEIGHT
			};
			ctx->buflen = VGA_MODE_13_WIDTH * VGA_MODE_13_HEIGHT;
			ctx->pallen = 256 * 3;
			break;
		default:
			return -1;
	}

	ctx->framebuf_fd = sc_file_open("/dev/vga-framebuf", 0);

	if (ctx->framebuf_fd < 0) {
		return -1;
	}

	ctx->palette_fd = sc_file_open("/dev/vga-palette", 0);

	if (ctx->palette_fd < 0) {
		return -1;
	}

	ctx->front = malloc(ctx->buflen);

	if (ctx->front == NULL) {
		return -1;
	}

	ctx->back = malloc(ctx->buflen);

	if (ctx->back == NULL) {
		return -1;
	}

	ctx->palette = malloc(ctx->pallen);

	if (ctx->palette == NULL) {
		return -1;
	}

	graphics_set_mode(mode);

	return 0;
}

int vga_exit(struct vga_context *ctx)
{
	(void)ctx;

	graphics_set_mode(VGA_MODE_02);

	return 0;
}

int vga_clear(struct vga_context *ctx, char color)
{
	memset(ctx->back, color, ctx->buflen);

	return 0;
}

int vga_swap(struct vga_context *ctx)
{
	int ret;

	if (ctx->palette_dirty != 0) {
		ret = sc_file_write(ctx->palette_fd, ctx->palette, ctx->pallen);

		if (ret < 0) {
			return ret;
		}

		ret = sc_file_lseek(ctx->palette_fd, 0, SEEK_SET);

		if (ret != 0) {
			return -1;
		}

		ctx->palette_dirty = 0;
	}

	SWAP(ctx->front, ctx->back);

	ret = sc_file_write(ctx->framebuf_fd, ctx->front, ctx->buflen);

	if (ret < 0) {
		return ret;
	}

	ret = sc_file_lseek(ctx->framebuf_fd, 0, SEEK_SET);

	if (ret != 0) {
		return -1;
	}

	return 0;
}
