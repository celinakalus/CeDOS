#ifndef INCLUDE_IMGBUF_H
#define INCLUDE_IMGBUF_H

#include <stddef.h>
#include <stdint.h>

struct image_buffer {
	char* buffer;

	int width;
	int height;

	uint32_t* palette;
	size_t num_colors;
};

static inline int imgbuf_sample(struct image_buffer *imgbuf, int x, int y)
{
	if (x < 0 || x >= imgbuf->width || y < 0 || y >= imgbuf->height) {
		return -1;
	} else {
		return imgbuf->buffer[y * imgbuf->width + x];
	}
}

static inline int imgbuf_set(struct image_buffer *imgbuf, int x, int y, char color)
{
	if (x < 0 || x >= imgbuf->width || y < 0 || y >= imgbuf->height) {
		return -1;
	} else {
		imgbuf->buffer[y * imgbuf->width + x] = color;
		return 0;
	}
}

#endif
