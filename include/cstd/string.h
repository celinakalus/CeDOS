/*! \file
 * Defines several functions to manipulate C strings and arrays.
 */
#ifndef STRING_H
#define STRING_H

#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>

#define LENGTH_OF(array) (sizeof(array) / sizeof(*array))
#define WHITESPACE(c) ((c) == ' ' || (c) == '\t')
#define IS_UPPER(c) ((c) >= 'A' && (c) <= 'Z')
#define IS_LOWER(c) ((c) >= 'a' && (c) <= 'z')
#define TO_UPPER(c) (IS_LOWER(c) ? (c) - 'a' + 'A' : c)
#define TO_LOWER(c) (IS_UPPER(c) ? (c) - 'A' + 'a' : c)

void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
int memcmp(const void *, const void *, size_t);

/*!
 * Sets the \p num first bytes of the block of memory pointed to by \p ptr 
 * to the specified \p value
 * \param ptr Pointer to the block of memory to be filled.
 * \param value Value to be set (Passed as int, but converted to unsigned char)
 * \param num Number of bytes to set to \p value.
 * \return \p ptr is returned.
 */
void *memset (void *ptr, int value, size_t num);

unsigned int strlen(const char *);
char *strcpy(char *restrict, const char *restrict);
int strcmp(const char *, const char *);
int sstrcmp(const char *, const char *);
int strncmp(size_t, const char *, const char *);
char *strchr (const char *, int);
char *strrchr(const char *, int);
char *strpbrk(const char *, const char *);
char *strcat(char *restrict, const char *restrict);
size_t strlstrip(char *, const char *, size_t);
size_t strrstrip(char *, const char *, size_t);

char *strerror(int);

#endif
