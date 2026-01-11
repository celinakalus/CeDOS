#ifndef STDIO_H
#define STDIO_H
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
	int fd;
} FILE;

extern FILE *stdin;
extern FILE *stdout;
extern FILE *stderr;

typedef uint32_t fpos_t;

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

#define EOF (-1)

#define FOPEN_MAX (32)

FILE* fopen(const char*, const char*);
int fclose(FILE *);

int fputc(int character, FILE *stream);
int fputs(const char * str, FILE *stream);

int putc(int character, FILE *stream);
int puts(const char *str);

int fgetc(FILE *stream);
char *fgets(char *str, int num, FILE *stream);

int getc(FILE *stream);
char * gets(char *str, int num);

int getchar(void);
int putchar(int character);

size_t fread(void*, size_t, size_t, FILE*);
size_t fwrite(const void*, size_t, size_t, FILE*);

int vsprintf ( char * str, const char * format, va_list args);
int vsnprintf ( char * str, size_t size, const char * format, va_list args);
int vfprintf(FILE*, const char*, va_list args);
int vprintf(const char *fmt, va_list args);

int sprintf ( char * str, const char * format, ... );
int snprintf ( char * str, size_t size, const char * format, ... );
int fprintf(FILE*, const char*, ...);
int printf(const char *fmt, ...);

int fseek(FILE*, long, int);
long ftell(FILE*);

#endif
