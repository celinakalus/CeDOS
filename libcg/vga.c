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

#define VGA_ITERATE_RECT(ctx, r, varx, vary) \
	const struct rect isect = rect_intersect((r), &((ctx)->screen)); \
	for (uint32_t vary = isect.y; vary < isect.y + isect.height; vary++) \
	for (uint32_t varx = isect.x; varx < isect.x + isect.width;  varx++)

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

int vga_draw_imgbuf(struct vga_context *ctx, struct image_buffer *imgbuf, const struct rect *src, const struct rect *dst)
{
	const struct rect imgrect = rect_from_size(&imgbuf->size);
	const struct rect *s = (src != NULL ? src : &imgrect);
	const struct rect *d = (dst != NULL ? dst : &imgrect);

	VGA_ITERATE_RECT(ctx, d, x, y) {
		const int32_t dstx = (x - d->x) * (int32_t)(s->width);
		const int32_t dsty = (y - d->y) * (int32_t)(s->height);

		const int32_t srcx = (dstx / (int32_t)d->width) + s->x;
		const int32_t srcy = (dsty / (int32_t)d->height) + s->y;

		char color = imgbuf_sample(imgbuf, srcx, srcy);
		(void)vga_set(ctx, x, y, color);
	}

	return 0;
}

int vga_fill_rect(struct vga_context *ctx, const struct rect *r, char color)
{
	VGA_ITERATE_RECT(ctx, r, x, y) {
		(void)vga_set(ctx, x, y, color);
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
