#ifndef INCLUDE_CSTD_CTYPE_H
#define INCLUDE_CSTD_CTYPE_H

#define isdigit(c) ((c) >= '0' && (c) <= '9')
#define islower(c) ((c) >= 'a' && (c) <= 'z')
#define isupper(c) ((c) >= 'A' && (c) <= 'Z')
#define isalpha(c) (islower(c) || isupper(c))
#define isalnum(c) (isalpha(c) || isdigit(c))
#define isxdigit(c) (isdigit(c) || \
		(c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))
#define tolower(c) (isupper(c) ? c - 'A' + 'a' : c)
#define toupper(c) (islower(c) ? c - 'a' + 'A' : c)

#endif
