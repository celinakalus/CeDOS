#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cedos/file.h>
#include <cedos/kernel.h>

#include <cg/vect.h>
#include <cg/mat.h>
#include <cg/vga.h>

#define MAX2(x, y) ((x) > (y) ? (x) : (y))
#define MIN2(x, y) ((x) < (y) ? (x) : (y))

#define MAX3(x, y, z) (MAX2(x, MAX2(y, z)))
#define MIN3(x, y, z) (MIN2(x, MIN2(y, z)))

#define MAX4(x, y, z, w) (MAX2(MAX2(x, y), MAX2(z, w)))
#define MIN4(x, y, z, w) (MIN2(MIN2(x, y), MIN2(z, w)))

void vect2_print(const char *name, const struct vector *v) {
	printf("%s: %i, %i\n", name, (int)(v->x), (int)(v->y));
}
int vect2_leftside(
		const struct vector *a, const struct vector *b,
		const struct vector *test
) {
	struct vector norm = vect2(b->y - a->y, a->x - b->x);
	struct vector rel = vect2_copy(test);

	vect2_sub(&rel, a);

	return (vect2_dot(&norm, &rel) > 0.0f);
}

void raster_tri(struct vga_context *ctx, const struct vector *v1, const struct vector *v2, const struct vector *v3, char color) {
	struct vector a = vect3_copy(v2);
	struct vector b = vect3_copy(v3);

	vect3_sub(&a, v1);
	vect3_sub(&b, v1);

	scalar_t cross_z = (a.x * b.y) - (a.y * b.x);

	if (cross_z < 0.0f) {
		return;
	}

	int min_x = MIN4(v1->x, v2->x, v3->x, ctx->screen_width);
	int min_y = MIN4(v1->y, v2->y, v3->y, ctx->screen_height);

	int max_x = MAX4(v1->x, v2->x, v3->x, 0);
	int max_y = MAX4(v1->y, v2->y, v3->y, 0);

	for (int x = (int)min_x; x <= (int)max_x; x++) {
		for (int y = (int)min_y; y <= (int)max_y; y++) {
			const struct vector vtest = vect2((scalar_t)x, (scalar_t)y);

			int inside = 1;
			inside = inside && !vect2_leftside(v1, v2, &vtest);
			inside = inside && !vect2_leftside(v2, v3, &vtest);
			inside = inside && !vect2_leftside(v3, v1, &vtest);

			if (inside) {
				vga_set(ctx, x, y, color);
			}
		}
	}
}

int main(char *args) {
	struct vga_context ctx;
	(void)args;

	vga_enter(&ctx, VGA_MODE_13);

	struct vector cube[8] = {
		vect3(0.0f, 0.0f, 0.0f),
		vect3(0.0f, 0.0f, 1.0f),
		vect3(0.0f, 1.0f, 0.0f),
		vect3(0.0f, 1.0f, 1.0f),
		vect3(1.0f, 0.0f, 0.0f),
		vect3(1.0f, 0.0f, 1.0f),
		vect3(1.0f, 1.0f, 0.0f),
		vect3(1.0f, 1.0f, 1.0f),
	};

	struct vector vectors[8];

	struct matrix proj = mat_proj(1.0f, 1.0f, 3.0f);
	scalar_t rot = 0.1f;

	while (1) {
		struct matrix roty = mat_roty(rot);
		rot += 0.05f;

		vga_clear(&ctx, 0);

		for (int i = 0; i < 8; i++) {
			const struct vector pre_rot = { .x = -0.5f, .y = -0.5f, .z = -0.5f, .w = 0.0f };
			const struct vector post_rot = { .x = 0.5f, .y = 0.0f, .z = 0.0f, .w = 0.0f };
			const struct vector scale = { .x = 100.0f, .y = 100.0f, .z = 100.0f, .w = 1.0f };
			const struct vector offset = { .x = 110.0f, .y = 50.0f, .z = 0.0f, .w = 0.0f };

			vectors[i] = vect4_copy(&cube[i]);

			vect3_add(&vectors[i], &pre_rot);
			mat_vectmul(&vectors[i], &roty);
			vect3_add(&vectors[i], &post_rot);
			mat_vectmul(&vectors[i], &proj);

			vectors[i].x /= vectors[i].z;
			vectors[i].y /= vectors[i].z;
			vect3_pwmul(&vectors[i], &scale);
			vect3_add(&vectors[i], &offset);
		}

		/* front */
		raster_tri(&ctx, &vectors[0], &vectors[4], &vectors[6], 1);
		raster_tri(&ctx, &vectors[0], &vectors[6], &vectors[2], 2);

		/* right */
		raster_tri(&ctx, &vectors[4], &vectors[5], &vectors[7], 3);
		raster_tri(&ctx, &vectors[4], &vectors[7], &vectors[6], 4);

		/* back */
		raster_tri(&ctx, &vectors[7], &vectors[5], &vectors[1], 5);
		raster_tri(&ctx, &vectors[3], &vectors[7], &vectors[1], 6);

		vga_swap(&ctx);
	}

	while (1) {}

	vga_exit(&ctx);

	return 0;
}
