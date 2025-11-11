#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <cedos/file.h>
#include <cedos/process.h>

char user_numeric[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9' };
char user_hex[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };

FILE* fopen(const char* filename, const char* mode) {
	(void)mode;
	int fd = sc_file_open(filename, 0);

	if (fd < 0) {
		return NULL;
	}

	return (FILE*)fd;
}

size_t fread(void* buffer, size_t size, size_t count, FILE* file) {
	return sc_file_read((int)(file), buffer, size * count);
}

size_t fwrite(const void* buffer, size_t size, size_t count, FILE* file) {
	return sc_file_write((int)(file), buffer, size * count);
}

int fputc ( int character, FILE * stream ) {
    int retval;
    char c = character;
    retval = fwrite(&c, 1, 1, stream);

    if (retval == 1) {
        return (int)(c);
    } else {
        return EOF;
    }
}

int putc ( int character ) {
    return fputc(character, stdout);
}

int fgetc ( FILE * stream ) {
    int retval;
    char c = 0;
    retval = fread(&c, 1, 1, stream);
    while (retval == 0) {
        yield();
        retval = fread(&c, 1, 1, stream);
    }

    return (int)(c);
}

int getc ( void ) {
    return fgetc(stdin);
}

int fputs ( const char * str, FILE * stream ) {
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

int sprintf( char * str, const char * format, ... );
int fprintf(FILE*, const char*, ...);
int printf(const char *fmt, ...);

int fseek(FILE*, long, int);
long ftell(FILE*);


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

int sprint_hex_char(uint8_t c, char *buffer) {
    buffer[0] = user_hex[c >> 4];
    buffer[1] = user_hex[c & 0x0F];
    return 2;
}

int sprint_uint32(uint32_t value, char *buffer) {
    uint8_t* mem = (uint8_t*)(&value);
    int res = 0;
    for (int i = 0; i < 4; i++) {
        res += sprint_hex_char(mem[3-i], buffer);
        buffer += 2;
    }
    return res;
}

int rek_sprint_uint(unsigned int value, char *buffer) {
    if (value > 0) {
        int i = rek_sprint_uint(value / 10, buffer);
        buffer[i] = user_numeric[value % 10];
        return i + 1;
    } else {
        return 0;
    }
}

int sprint_uint(unsigned int value, char *buffer) {
    if (value == 0) {
        buffer[0] = '0';
        return 1;
    } else {
        return rek_sprint_uint(value, buffer++);
    }
}

int sprint_int(int value, char *buffer) {
    if (value < 0) {
        buffer[0] = '-';
        return sprint_int(-value, buffer + 1) + 1;
    } else if (value == 0) {
        buffer[0] = '0';
        return 1;
    } else {
        return rek_sprint_uint((unsigned int)value, buffer);
    }
}

static size_t sprint_string(const char *str, char *buffer) {
    size_t length = 0;
    while (str[length]) { buffer[length] = str[length]; length++; }
    return length;
}

static size_t sprint_char(char c, char *buffer) {
    buffer[0] = c;
    return 1;
}

int vsprintf(char *str, const char *fmt, va_list args) {
    int offset = 0;

    while (*fmt) {
        int i = 0;
        while (fmt[i] != '\0' && fmt[i] != '%') { 
            offset += sprint_char(fmt[i++], str + offset);
        }
        if (fmt[i] == '\0') { break; }
        fmt = fmt + i + 1;

        if (*fmt == 'X') {
            offset += sprint_uint32(va_arg(args, uint32_t), str + offset);
        } else if (*fmt == 'i') {
            offset += sprint_int(va_arg(args, int), str + offset);
        } else if (*fmt == 'x') {
            offset += sprint_hex_char(va_arg(args, int), str + offset);
        } else if (*fmt == 'u') {
            offset += sprint_uint(va_arg(args, unsigned int), str + offset);
        } else if (*fmt == 'p') {
            offset += sprint_uint32(va_arg(args, uint32_t), str + offset);
        } else if (*fmt == 's') {
            const char* string = va_arg(args, const char*);
            offset += sprint_string(string, str + offset);
        } else if (*fmt == 'c') {
            offset += sprint_char(va_arg(args, int), str + offset);
        } else if (*fmt == '%') {
            offset += sprint_char('%', str + offset);
        } else {
            offset += sprint_char(*fmt, str + offset);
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

int sprintf(char *str, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    int res = vsprintf(str, fmt, args);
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
    return sc_file_lseek((int)file, offset, whence);
}

long ftell(FILE* file) {
    return sc_file_tell((int)file);
}
