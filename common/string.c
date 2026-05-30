#include <stdint.h>
#include <string.h>
#include <errno.h>

#include <common/bitfield.h>

/**
 * Copies data from one memory location to another.
 *
 * @param source Pointer to the data to be copied
 * @param destination Pointer to where the data should be copied
 * @param num Size of the data
 *
 * @return Returns the pointer destination
 */
void *memcpy(void *destination, const void *source, size_t num)
{
	if (destination >= source) {
		for (uint32_t i = 0; i < num; i++) {
			((uint8_t*)destination)[num - 1 - i] = ((uint8_t*)source)[num - 1 - i];
		}
	} else {
		for (uint32_t i = 0; i < num; i++) {
			((uint8_t*)destination)[i] = ((uint8_t*)source)[i];
		}
	}
	return destination;
}

/**
 * Copies data from one memory location to another.
 *
 * @param source Pointer to the data to be copied
 * @param destination Pointer to where the data should be copied
 * @param num Size of the data
 *
 * @return Returns the pointer destination
 */
void *memmove(void *destination, const void *source, size_t num)
{
	return memcpy(destination, source, num);
}

/**
 * Compares two blocks of memory.
 *
 * @param p1 Pointer to first block of memory
 * @param p2 Pointer to second block of memory
 * @param num Size of the blocks to compare
 *
 * @return 0 if the memory blocks are equal, <0 if the first differing byte is
 * lower in @p p1 than in @p p2, and >0 otherwise.
 */
int memcmp(const void *p1, const void *p2, size_t num)
{
	size_t i;
	const unsigned char *c1 = p1, *c2 = p2;

	for (i = 0; i < num; i++) {
		if (c1[i] != c2[i]) {
			return (int)(c2[i]) - (int)(c1[i]);
		}
	}

	return 0;
}

char *strcpy(char *destination, const char *source) {
    int i = 0;
    while (source[i]) {
        destination[i] = source[i];
        i++;
    }
    destination[i] = 0;
    return destination;
}

void *memset (void *ptr, int value, size_t num) {
    for (uint32_t i = 0; i < num; i++) {
        ((uint8_t*)ptr)[i] = (uint8_t)value;
    }
    return ptr;
}

unsigned int strlen (const char *str) {
    int i = 0;
    while (str[i]) { i++; }
    return i;
}

/**
 * Compare two strings character by character up to a maximum length.
 *
 * @param size Length of the strings to compare
 * @param str1 First string
 * @param str2 Second string
 *
 * @return 0 if both strings are equal (or size is exceeded), <0 if the first
 * differing character is smaller in @p str1, and >0 otherwise.
 */
int strncmp(size_t size, const char *str1, const char *str2)
{
	size_t i = 0;

	while (str1[i] != 0 && str2[i] != 0 && i < size) {
		if (str1[i] != str2[i]) {
			return str1[i] - str2[i];
		}

		i++;
	}

	return 0;
}

/**
 * Compare two strings character by character.
 *
 * @param str1 First string
 * @param str2 Second string
 *
 * @return 0 if both strings are equal, <0 if the first differing character is
 * smaller in @p str1, and >0 otherwise.
 */
int strcmp(const char *str1, const char *str2)
{
	return strncmp(SIZE_MAX, str1, str2);
}

/**
 * Finds the last occurence of a character in a string.
 *
 * @param s String to search
 * @param c Character to be searched
 *
 * @return Pointer to the matched character or NULL if no match was found.
 */
char *strchr(const char *str, int character)
{
	char *p = (char *)str;

	while (*p != 0 && *p != character) {
		p++;
	}

	return (*p == character) ? p : NULL;
}

/**
 * Finds the last occurence of a character in a string.
 *
 * @param s String to search
 * @param c Character to be searched
 *
 * @return Pointer to the matched character or NULL if no match was found.
 */
char *strrchr(const char *s, int c)
{
	char *p = (char *)s;

	while (*p != 0) {
		p++;
	}

	while (--p > s) {
		if (*p == c) {
			return p;
		}
	}

	return NULL;
}

/**
 * Search a string for any occurence of a character from a set
 *
 * @param s The string to be searched
 * @param accept Set of accepted characters
 *
 * @return Pointer to the first occurence of any character in @p accept in @p s,
 * or NULL if no such occurence exists.
 */
char *strpbrk(const char *s, const char *accept)
{
	uint8_t bitfield[256 >> 3]; /* assumes char is 8 bits */
	char *p = (char *)s;

	while (*accept != 0) {
		bitfield_set(bitfield, sizeof(bitfield), (int)(*accept), 1);

		accept++;
	}

	while (*p != 0) {
		if (bitfield_get(bitfield, sizeof(bitfield), (int)(*p)) != 0) {
			return p;
		}

		p++;
	}

	return NULL;
}

/**
 * Creates a copy of the string @p src into buffer @p dest with whitespace
 * stripped from the left side. Truncates the string if the buffer is too small.
 *
 * @param src Source string to be copied
 * @param dest Destination buffer to copy the stripped string into
 * @param bufflen Length of buffer dest
 *
 * @return Length of the resulting string
 */
size_t strlstrip(char *dest, const char *src, size_t bufflen) {
	/* skip whitespace at the start */
	while (WHITESPACE(*src)) {
		src++;
	}

	/* copy until string stops */
	size_t i = 0;
	for (; src[i] != 0 && i < bufflen; i++) {
		dest[i] = src[i];
	}

	dest[i] = 0;
	return i;
}

/**
 * Creates a copy of the string @p src into buffer @p dest with whitespace
 * stripped from the right side.
 *
 * @param src Source string to be copied
 * @param dest Destination buffer to copy the stripped string into
 * @param srclen Length of the original string
 *
 * @return Length of the resulting string
 */
size_t strrstrip(char *dest, const char *src, size_t srclen) {
	/* skip whitespace at the end */
	while (srclen > 0 && WHITESPACE(src[srclen - 1])) {
		srclen--;
	}

	/* copy until string stops */
	size_t i = 0;
	for (; src[i] != 0 && i < srclen; i++) {
		dest[i] = src[i];
	}

	dest[i] = 0;
	return i;
}

/**
 * Compares two strings in a case-sensitive manner.
 *
 * @param str1 String to be compared
 * @param str2 String to be compared
 *
 * @return 0 if both strings are equal,
 *   <0 if upper(str1) < upper(str2),
 *   >0 if upper(str1) > upper(str2)
 */
int sstrcmp(const char *str1, const char *str2) {
    int i = 0;

    while (1) {
        if (TO_UPPER(str1[i]) != TO_UPPER(str2[i])) {
            return TO_UPPER(str1[i]) - TO_UPPER(str2[i]);
        }

        if (str1[i] == 0) {
            return 0;
        }

        i++;
    }
}

/**
 * Returns a string to describe the given error number
 *
 * @param error The error number to describe
 *
 * @return Pointer to a string describing the error
 */
char *strerror(int error)
{
	static char *lut[] = {
			[EPERM]  = "Operation not permitted",
			[EINTR]  = "Interrupted system call",
		};

	if (error < 0 || (size_t)error > LENGTH_OF(lut)) {
		return NULL;
	}

	return lut[error];
}

/**
 * Concatenate two strings by copying one to the end of the other.
 *
 * @param dst Pointer to the first string and destination buffer.
 * @param src Pointer to the string to be appended to the first.
 *
 * @return @p dst
 */
char *strcat(char *restrict dst, const char *restrict src)
{
	char *str = dst;

	while (*str != 0) {
		str++;
	}

	while (*src != 0) {
		*(str++) = *(src++);
	}

	*str = 0;

	return dst;
}
