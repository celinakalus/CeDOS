#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include <cedos/file.h>
#include <cedos/process.h>

char user_numeric[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9' };
char user_hex[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };

static FILE files[FOPEN_MAX] = { 0, };

FILE *stdin = &files[0];
FILE *stdout = &files[1];
FILE *stderr = &files[2];

static inline int is_file_invalid(FILE *file)
{
	return (file < files || file >= files + FOPEN_MAX);

}

void stdio_init(void)
{
	for (int i = 0; i < FOPEN_MAX; i++) {
		if (i <= 2) {
			files[i].fd = i;
		} else {
			files[i].fd = -1;
		}
	}
}

FILE* fopen(const char* filename, const char* mode) {
	int fd;
	FILE *file = NULL;

	(void)mode;

	for (int i = 0; i < FOPEN_MAX; i++) {
		if (files[i].fd == -1) {
			file = &files[i];
			break;
		}
	}

	fd = sc_file_open(filename, 0);

	if (fd < 0) {
		return NULL;
	}

	file->fd = fd;

	return file;
}

int fclose(FILE *stream)
{
	if (is_file_invalid(stream)) {
		return 0;
	}

	sc_close(stream->fd);

	stream->fd = -1;

	return 0;
}

size_t fread(void* buffer, size_t size, size_t count, FILE* file) {
	if (is_file_invalid(file)) {
		return 0;
	}

	return sc_file_read(file->fd, buffer, size * count);
}

size_t fwrite(const void* buffer, size_t size, size_t count, FILE* file) {
	if (is_file_invalid(file)) {
		return 0;
	}

	return sc_file_write(file->fd, buffer, size * count);
}

int fputc(int character, FILE *stream) {
	int retval;
	char c = character;
	retval = fwrite(&c, 1, 1, stream);

	if (retval == 1) {
		return (int)(c);
	} else {
		return EOF;
	}
}

int putc(int character, FILE *stream) {
	return fputc(character, stream);
}

int fgetc(FILE *stream) {
	int retval;
	char c = 0;
	retval = fread(&c, 1, 1, stream);

	if (retval <= 0) {
		return retval;
	} else {
		return (int)(c);
	}
}

int getc(FILE *stream) {
	return fgetc(stream);
}

int fputs(const char * str, FILE *stream) {
	int i = 0;

	while (str[i] != 0 && str[i] != '\n') { i++; }

	fwrite(str, 1, i, stream);

	return i;
}

int puts ( const char * str ) {
    return fputs(str, stdout);
}

char * fgets ( char * str, int num, FILE * stream ) {
	int i = 0;

	while (i < num) { 
		int res = fgetc(stream);

		if (res == EOF) { return NULL; }

		str[i] = res;

		if (str[i] == '\n') { break; }
		i++;
	}

	return str;
}

char * gets ( char * str, int num ) {
	return fgets(str, num, stdin);
}

int getchar ( void ) {
	return fgetc(stdin);
}
int putchar ( int character ) {
	return fputc(character, stdout);
}

int print(char *buffer, int num) {
    return fwrite(buffer, sizeof(char), num, stdout);
}

int read_char(char *buffer, int num) {
    return sc_file_read(1, buffer, num);
}

void print_char(char c) {
    print(&c, 1);
}

/*void print_hex_char(uint8_t c) {
    print_char(user_hex[c >> 4]);
    print_char(user_hex[c & 0x0F]);
}*/

static size_t snprint_hex_char(uint8_t c, char *buffer, size_t size)
{
	if (size == 0) {
		return 0;
	}

	buffer[0] = user_hex[c >> 4];

	if (size == 1) {
		return 1;
	}

	buffer[1] = user_hex[c & 0x0F];

	return 2;
}

static size_t snprint_uint32(uint32_t value, char *buffer, size_t size)
{
	uint8_t* mem = (uint8_t*)(&value);
	size_t res = 0, i;

	for (i = 0; i < 4 && i < size; i++) {
		res += snprint_hex_char(mem[3-i], buffer, size - res);
		buffer += 2;
	}

	return res;
}

static size_t rek_snprint_uint(unsigned int value, char *buffer, size_t size)
{
	if (value > 0) {
		size_t i = rek_snprint_uint(value / 10, buffer, size);

		if (size > i) {
			buffer[i] = user_numeric[value % 10];
			return i + 1;
		} else {
			return i;
		}
	} else {
		return 0;
	}
}

static size_t snprint_uint(unsigned int value, char *buffer, size_t size)
{
	if (value == 0) {
		buffer[0] = '0';
		return 1;
	} else {
		return rek_snprint_uint(value, buffer++, size - 1);
	}
}

static size_t snprint_int(int value, char *buffer, size_t size)
{
	if (value < 0) {
		buffer[0] = '-';
		return snprint_int(-value, buffer + 1, size - 1) + 1;
	} else if (value == 0) {
		buffer[0] = '0';
		return 1;
	} else {
		return rek_snprint_uint((unsigned int)value, buffer, size);
	}
}

static size_t snprint_string(const char *str, char *buffer, size_t size)
{
	size_t length = 0;

	while (length < size && str[length]) {
		buffer[length] = str[length];
		length++;
	}

	return length;
}

static size_t snprint_char(char c, char *buffer, size_t size)
{
	if (size == 0) {
		return 0;
	}

	buffer[0] = c;
	return 1;
}

int vsnprintf(char *str, size_t size, const char *fmt, va_list args)
{
	size_t offset = 0, rem;
	char *newpos;
	int i;

	while (*fmt && size > offset) {
		i = 0;
		newpos = str + offset;
		rem = size - offset - 1;

		while (offset < size && fmt[i] != '\0' && fmt[i] != '%') {
			offset += snprint_char(fmt[i++], newpos, rem);
			newpos = str + offset;
			rem = size - offset - 1;
		}
		if (fmt[i] == '\0') { break; }
		fmt = fmt + i + 1;

		if (*fmt == 'X') {
			offset += snprint_uint32(va_arg(args, uint32_t), newpos, rem);
		} else if (*fmt == 'i') {
			offset += snprint_int(va_arg(args, int), newpos, rem);
		} else if (*fmt == 'x') {
			offset += snprint_hex_char(va_arg(args, int), newpos, rem);
		} else if (*fmt == 'u') {
			offset += snprint_uint(va_arg(args, unsigned int), newpos, rem);
		} else if (*fmt == 'p') {
			offset += snprint_uint32(va_arg(args, uint32_t), newpos, rem);
		} else if (*fmt == 's') {
			const char* string = va_arg(args, const char*);
			offset += snprint_string(string, newpos, rem);
		} else if (*fmt == 'c') {
			offset += snprint_char(va_arg(args, int), newpos, rem);
		} else if (*fmt == '%') {
			offset += snprint_char('%', newpos, rem);
		} else {
			offset += snprint_char(*fmt, newpos, rem);
		}

		fmt++;
	}

	str[offset] = 0;
	return offset;
}

int vfprintf(FILE *file, const char *fmt, va_list args) {
    char buffer[512];
    int res = vsprintf(buffer, fmt, args);
    res = fwrite(buffer, sizeof(uint8_t), res, file);
    return res;
}

int snprintf(char *str, size_t size, const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	int res = vsnprintf(str, size, fmt, args);
	va_end(args);

	return res;
}

int vsprintf(char *str, const char *fmt, va_list args)
{
	return vsnprintf(str, (size_t)(-1ll), fmt, args);
}

int sprintf(char *str, const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	int res = vsnprintf(str, (size_t)(-1ll), fmt, args);
	va_end(args);

	return res;
}

int fprintf(FILE *file, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    int res = vfprintf(file, fmt, args);
    va_end(args);

    return res;
}

int vprintf(const char *fmt, va_list args) {
    return vfprintf(stdout, fmt, args);
}

int printf(const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    int res = vfprintf(stdout, fmt, args);
    va_end(args);

    return res;
}

int fseek(FILE* file, long offset, int whence) {
	off_t ret = sc_file_lseek(file->fd, offset, whence);

	if (offset >= 0) {
		return 0;
	} else {
		return ret;
	}
}

long ftell(FILE* file) {
	return sc_file_tell(file->fd);
}
