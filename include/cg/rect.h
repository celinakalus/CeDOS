#ifndef INCLUDE_CG_RECT_H
#define INCLUDE_CG_RECT_H

#include <stdint.h>

#include <cg/util.h>

struct size {
	uint32_t width;
	uint32_t height;
};

struct rect {
	int32_t  x;
	int32_t  y;
	uint32_t width;
	uint32_t height;
};

static inline struct rect rect_from_size(const struct size *x)
{
	return (struct rect) {
		.x = 0,
		.y = 0,
		.width  = x->width,
		.height = x->height
	};
}

static inline struct rect rect_intersect(const struct rect *a, const struct rect *b)
{
	int32_t xl = MAX2(a->x, b->x);
	int32_t xr = MIN2(a->x + a->width, b->x + b->width);

	int32_t yl = MAX2(a->y, b->y);
	int32_t yr = MIN2(a->y + a->height, b->y + b->height);

	return (struct rect) {
		.x      = xl,
		.y      = yl,
		.width  = xr - xl,
		.height = yr - yl
	};
}

#endif
