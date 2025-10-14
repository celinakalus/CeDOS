#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cg/bitmap.h>

#define MAX(x, y) (x > y ? x : y)
#define MIN(x, y) (x < y ? x : y)

typedef struct __attribute__((packed)) {
	uint16_t signature;
	uint32_t file_size;
	uint16_t reserved_1;
	uint16_t reserved_2;
	uint32_t offset_pixelarray;
} BMP_FILE_HEADER;

/* Compression methods */
#define BI_RGB  0   // uncompressed
#define BI_RLE8 1   // RLE 8-bit/pixel
#define BI_RLE4 2   // RLE 4-bit/pixel
/* ... */

typedef struct {
	uint32_t DIB_header_size;
	uint32_t image_width;
	uint32_t image_height;
	uint16_t num_color_planes;
	uint16_t bits_per_pixel;
	uint32_t compression_method;
	uint32_t raw_data_size;
	uint32_t x_pixels_per_meter;
	uint32_t y_pixels_per_meter;
	uint32_t num_colors_in_palette;
	uint32_t reserved[22];
	/* ... */
} DIB_HEADER;

struct bitmap_buffer {
	char* buffer;

	int width;
	int height;

	int x;
	int y;

	uint8_t last_color;
};

static inline void imgbuf_newline(struct bitmap_buffer* imgobj) {
	imgobj->x = 0;
	imgobj->y = MIN(imgobj->y + 1, imgobj->height - 1);
}

static inline void imgbuf_write_single(struct bitmap_buffer* imgobj, uint8_t value) {
	if (imgobj->x >= imgobj->width) {
		imgbuf_newline(imgobj);
	}

	imgobj->buffer[imgobj->y * imgobj->width + imgobj->x] = value;
	imgobj->x++;

	imgobj->last_color = value;
}

static inline void imgbuf_fill_line(struct bitmap_buffer* imgobj) {
	while (imgobj->x > 0) {
		imgbuf_write_single(imgobj, imgobj->last_color);
	}
}

static inline void imgbuf_offset(struct bitmap_buffer* imgobj, uint8_t xoff, uint8_t yoff) {
	imgobj->x += xoff;
	imgobj->y += yoff;
	imgobj->buffer[imgobj->y * imgobj->width + imgobj->x - 1] = 2;
}

static void decode_rle(uint8_t* rle_data, int rle_size, char* img_buf, int width, int height) {
	struct bitmap_buffer imgobj = {
		.buffer = img_buf,
		.width = width,
		.height = height,
		.x = 0,
		.y = 0
	};

	int data_i = 0;

	while (1) {
		if (data_i >= rle_size) {
			break;
		}

		const int count = rle_data[data_i++];
		const int value = rle_data[data_i++];

		if (count == 0) {
			/* escape sequence */
			switch (value)
			{
				case 0:
					/* end of line */
					imgbuf_newline(&imgobj);
					break;

				case 1:
					/* end of bitmap; ignore for now */
					break;

				case 2:
					/* delta */
					uint8_t xoff = rle_data[data_i++];
					uint8_t yoff = rle_data[data_i++];
					imgbuf_offset(&imgobj, xoff, yoff);
					break;

				default:
					/* non-RLE subsequence */
					for (int i = 0; i < value; i++) {
						imgbuf_write_single(&imgobj, rle_data[data_i++]);
					}

					/* next useable datapoint is at an even location */
					data_i += value & 1;
					break;
			}
		} else {
			/* regular RLE content */
			for (int j = 0; j < count; j++) {
				imgbuf_write_single(&imgobj, value);
			}
		}
	}
}

int bmp_load_file(const char *filename, struct image_buffer *imgbuf) {
	// open image file
	FILE *fd = fopen(filename, "r");

	if (fd == NULL) {
		return -1;
	}

	BMP_FILE_HEADER bmp_header;
	DIB_HEADER dib_header;

	size_t size = 0;

	size = fread(&bmp_header, sizeof(bmp_header), 1, fd);
	if (size != sizeof(bmp_header)) {
		return -1;
	}

	size = fread(&dib_header, sizeof(dib_header), 1, fd);
	if (size != sizeof(dib_header)) {
		return -1;
	}

	const int offset = bmp_header.offset_pixelarray;
	const int width = dib_header.image_width;
	const int height = dib_header.image_height;

	if (dib_header.bits_per_pixel != 8) {
		return -1; /* TODO: ENOTSUP*/
	}

	if (dib_header.num_color_planes != 1) {
		return -1; /* TODO: ENOTSUP*/
	}

	const size_t palette_raw_size =
		dib_header.num_colors_in_palette * sizeof(uint32_t);

	uint32_t *palette = malloc(palette_raw_size);
	if (palette == NULL) {
		return -1; /* TODO: ENOMEM */
	}

	size = fread(palette, palette_raw_size, 1, fd);
	if (size != palette_raw_size) {
		return -1;
	}

	const int data_size = width * height * (dib_header.bits_per_pixel / 8);
	char *buffer = malloc(data_size);
	memset(buffer, 0, data_size);

	fseek(fd, offset, SEEK_SET);

	if (dib_header.compression_method == BI_RLE8) {
		const int rle_size = dib_header.raw_data_size;
		uint8_t *databuf = malloc(rle_size);
		size = fread(databuf, sizeof(uint8_t), rle_size, fd);
		/* TODO: check returned size */

		decode_rle(databuf, size, buffer, width, height);

		free(databuf);
	} else if (dib_header.compression_method == BI_RGB) {
		size = fread(buffer, sizeof(uint8_t), data_size, fd);
		/* TODO: check returned size */
	}

	imgbuf->buffer = buffer;
	imgbuf->palette = palette;
	imgbuf->width = width;
	imgbuf->height = height;
	imgbuf->num_colors = dib_header.num_colors_in_palette;

	return 0;
}
