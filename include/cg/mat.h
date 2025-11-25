#ifndef INCLUDE_CG_MAT_H
#define INCLUDE_CG_MAT_H

#include <math.h>

#include <cg/vect.h>

struct matrix {
	struct vector col_x;
	struct vector col_y;
	struct vector col_z;
	struct vector col_w;
};

static inline void mat_vectmul(struct vector *vec, const struct matrix *m)
{
	struct vector copy = vect4_copy(vec);

	vec->x = 0.0f;
	vec->y = 0.0f;
	vec->z = 0.0f;
	vec->w = 0.0f;

	vect4_add_scaled(vec, &(m->col_x), copy.x);
	vect4_add_scaled(vec, &(m->col_y), copy.y);
	vect4_add_scaled(vec, &(m->col_z), copy.z);
	vect4_add_scaled(vec, &(m->col_w), copy.w);
}

static inline void mat_matmul(struct matrix *acc, const struct matrix *b)
{
	struct vector tmp;

	tmp = vect4(acc->col_x.x, acc->col_y.x, acc->col_z.x, acc->col_w.x);
	acc->col_x.x = vect4_dot(&tmp, &(b->col_x));
	acc->col_y.x = vect4_dot(&tmp, &(b->col_y));
	acc->col_z.x = vect4_dot(&tmp, &(b->col_z));
	acc->col_w.x = vect4_dot(&tmp, &(b->col_w));

	tmp = vect4(acc->col_x.y, acc->col_y.y, acc->col_z.y, acc->col_w.y);
	acc->col_x.y = vect4_dot(&tmp, &(b->col_x));
	acc->col_y.y = vect4_dot(&tmp, &(b->col_y));
	acc->col_z.y = vect4_dot(&tmp, &(b->col_z));
	acc->col_w.y = vect4_dot(&tmp, &(b->col_w));

	tmp = vect4(acc->col_x.z, acc->col_y.z, acc->col_z.z, acc->col_w.z);
	acc->col_x.z = vect4_dot(&tmp, &(b->col_x));
	acc->col_y.z = vect4_dot(&tmp, &(b->col_y));
	acc->col_z.z = vect4_dot(&tmp, &(b->col_z));
	acc->col_w.z = vect4_dot(&tmp, &(b->col_w));

	tmp = vect4(acc->col_x.w, acc->col_y.w, acc->col_z.w, acc->col_w.w);
	acc->col_x.w = vect4_dot(&tmp, &(b->col_x));
	acc->col_y.w = vect4_dot(&tmp, &(b->col_y));
	acc->col_z.w = vect4_dot(&tmp, &(b->col_z));
	acc->col_w.w = vect4_dot(&tmp, &(b->col_w));
}

static inline struct matrix mat_roty(scalar_t rad)
{
	return (struct matrix) {
		.col_x = (struct vector) { cosf(rad), 0.0f, -sinf(rad), 0.0f },
		.col_y = (struct vector) { 0.0f, 1.0f, 0.0f, 0.0f },
		.col_z = (struct vector) { sinf(rad), 0.0f, cosf(rad), 0.0f },
		.col_w = (struct vector) { 0.0f, 0.0f, 0.0f, 1.0f },
	};
}

static inline struct matrix mat_proj(scalar_t focal_len, scalar_t near, scalar_t far)
{
	scalar_t scale = 1.0f / (near - far);
	scalar_t alpha = (near + far) * scale;
	scalar_t beta = 2 * near * far * scale;

	return (struct matrix) {
		.col_x = (struct vector) { focal_len, 0.0f, 0.0f, 0.0f },
		.col_y = (struct vector) { 0.0f, focal_len, 0.0f, 0.0f },
		.col_z = (struct vector) { 0.0f, 0.0f, alpha, 1.0f },
		.col_w = (struct vector) { 0.0f, 0.0f, beta, 0.0f },
	};
}

#endif
