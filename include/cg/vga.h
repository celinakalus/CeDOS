#ifndef INCLUDE_CG_VGA_H
#define INCLUDE_CG_VGA_H

#include <cg/imgbuf.h>
#include <cg/rect.h>

#define VGA_MODE_02 0x02
#define VGA_MODE_13 0x13

struct vga_context {
	int mode;
	struct rect screen;
	size_t buflen;
	size_t pallen;
	int framebuf_fd;
	int palette_fd;
	int palette_dirty;

	char *palette;
	char *front;
	char *back;
};

static inline int vga_set(struct vga_context *ctx, int x, int y, char color)
{
	if (x < 0 || x >= ctx->screen.width || y < 0 || y >= ctx->screen.height) {
		return -1;
	} else {
		int g_i = (ctx->screen.height - 1 - y) * ctx->screen.width + x;

		ctx->back[g_i] = color;

		return 0;
	}
}

int vga_palette_from_imgbuf(struct vga_context *ctx, struct image_buffer *imgbuf);
int vga_enter(struct vga_context *ctx, int mode);
int vga_exit(struct vga_context *ctx);
int vga_swap(struct vga_context *ctx);
int vga_clear(struct vga_context *ctx, char color);
int vga_fill_rect(struct vga_context *ctx, const struct rect *r, char color);
int vga_draw_imgbuf(struct vga_context *ctx, struct image_buffer *imgbuf, const struct rect *src, const struct rect *dst);

#endif
