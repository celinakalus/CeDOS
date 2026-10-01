#ifndef INCLUDE_IMGBUF_H
#define INCLUDE_IMGBUF_H

#include <stddef.h>
#include <stdint.h>

#include <cg/rect.h>

struct image_buffer {
	char* buffer;

	struct size size;

	uint32_t* palette;
	size_t num_colors;
};

static inline int imgbuf_sample(struct image_buffer *imgbuf, int x, int y)
{
	if (x < 0 || x >= imgbuf->size.width || y < 0 || y >= imgbuf->size.height) {
		return -1;
	} else {
		return imgbuf->buffer[y * imgbuf->size.width + x];
	}
}

static inline int imgbuf_set(struct image_buffer *imgbuf, int x, int y, char color)
{
	if (x < 0 || x >= imgbuf->size.width || y < 0 || y >= imgbuf->size.height) {
		return -1;
	} else {
		imgbuf->buffer[y * imgbuf->size.width + x] = color;
		return 0;
	}
}

#endif
