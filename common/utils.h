#ifndef INCLUDE_UTILS_H
#define INCLUDE_UTILS_H

#include <stddef.h>

#define containerof(ptr, type, member) ((void*)(ptr) - offsetof(type, member))

#endif
