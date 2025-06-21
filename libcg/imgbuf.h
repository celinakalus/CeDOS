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

#endif
