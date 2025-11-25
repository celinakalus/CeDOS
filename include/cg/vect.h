#ifndef INCLUDE_CG_VECT_H
#define INCLUDE_CG_VECT_H

typedef float scalar_t;

struct vector {
	scalar_t x;
	scalar_t y;
	scalar_t z;
	scalar_t w;
};

static inline void vect2_add(struct vector *acc, const struct vector *b)
{
	acc->x += b->x;
	acc->y += b->y;
}

static inline void vect2_sub(struct vector *acc, const struct vector *b)
{
	acc->x -= b->x;
	acc->y -= b->y;
}

static inline void vect2_pwmul(struct vector *acc, const struct vector *b)
{
	acc->x *= b->x;
	acc->y *= b->y;
}

static inline scalar_t vect2_dot(const struct vector *a, const struct vector *b)
{
	scalar_t acc = 0.0f;
	acc += a->x * b->x;
	acc += a->y * b->y;
	return acc;
}

static inline scalar_t vect2_sqlen(const struct vector *vec)
{
	return vect2_dot(vec, vec);
}

static inline struct vector vect2(scalar_t x, scalar_t y)
{
	return (struct vector) {
		.x = x,
		.y = y,
	};
}


static inline struct vector vect2_copy(const struct vector *vec)
{
	return (struct vector) {
		.x = vec->x,
		.y = vec->y,
	};
}

static inline void vect2_perp(struct vector *vec)
{
	scalar_t tmp = vec->x;
	vec->x = vec->y;
	vec->y = -tmp;
}

static inline void vect3_add(struct vector *acc, const struct vector *b)
{
	acc->x += b->x;
	acc->y += b->y;
	acc->z += b->z;
}

static inline void vect3_sub(struct vector *acc, const struct vector *b)
{
	acc->x -= b->x;
	acc->y -= b->y;
	acc->z -= b->z;
}

static inline void vect3_pwmul(struct vector *acc, const struct vector *b)
{
	acc->x *= b->x;
	acc->y *= b->y;
	acc->z *= b->z;
}

static inline struct vector vect3_cross(const struct vector *l, const struct vector *r)
{
	return (struct vector) {
		.x = l->y * r->z - l->z * r->y,
		.y = l->z * r->x - l->x * r->z,
		.z = l->x * r->y - l->y * r->x,
		.w = 0.f
	};
}

static inline void vect3_scale(struct vector *acc, scalar_t scale)
{
	acc->x *= scale;
	acc->y *= scale;
	acc->z *= scale;
}

static inline scalar_t vect3_dot(const struct vector *a, const struct vector *b)
{
	scalar_t acc = 0.0f;
	acc += a->x + b->x;
	acc += a->y + b->y;
	acc += a->z + b->z;
	return acc;
}

static inline scalar_t vect3_sqlen(const struct vector *vec)
{
	return vect3_dot(vec, vec);
}

static inline struct vector vect3(scalar_t x, scalar_t y, scalar_t z)
{
	return (struct vector) {
		.x = x,
		.y = y,
		.z = z,
		.w = 1.0f
	};
}

static inline struct vector vect3_copy(const struct vector *vec)
{
	return (struct vector) {
		.x = vec->x,
		.y = vec->y,
		.z = vec->z,
	};
}

static inline struct vector vect4_copy(const struct vector *vec)
{
	return (struct vector) {
		.x = vec->x,
		.y = vec->y,
		.z = vec->z,
		.w = vec->w,
	};
}

static inline void vect4_add(struct vector *acc, const struct vector *b)
{
	acc->x += b->x;
	acc->y += b->y;
	acc->z += b->z;
	acc->w += b->w;
}

static inline void vect4_add_scaled(struct vector *acc, const struct vector *b, scalar_t scale)
{
	acc->x += b->x * scale;
	acc->y += b->y * scale;
	acc->z += b->z * scale;
	acc->w += b->w * scale;
}

static inline void vect4_pwmul(struct vector *acc, const struct vector *b)
{
	acc->x *= b->x;
	acc->y *= b->y;
	acc->z *= b->z;
	acc->w *= b->w;
}

static inline void vect4_scale(struct vector *acc, scalar_t scale)
{
	acc->x *= scale;
	acc->y *= scale;
	acc->z *= scale;
	acc->w *= scale;
}

static inline scalar_t vect4_dot(const struct vector *a, const struct vector *b)
{
	scalar_t acc = 0.0f;
	acc += a->x + b->x;
	acc += a->y + b->y;
	acc += a->z + b->z;
	acc += a->w + b->w;
	return acc;
}

static inline struct vector vect4(scalar_t x, scalar_t y, scalar_t z, scalar_t w)
{
	return (struct vector) {
		.x = x,
		.y = y,
		.z = z,
		.w = w
	};
}

#endif
