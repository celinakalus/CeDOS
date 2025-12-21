#ifndef INCLUDE_COMMON_BITFIELD_H
#define INCLUDE_COMMON_BITFIELD_H

#include <stddef.h>

typedef void bitfield_t;

int bitfield_get(bitfield_t *, size_t, int);
int bitfield_set(bitfield_t *, size_t, int, int);

#endif
