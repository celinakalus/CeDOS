#ifndef INCLUDE_CG_UTIL_H
#define INCLUDE_CG_UTIL_H

#define MAX2(x, y) ((x) > (y) ? (x) : (y))
#define MIN2(x, y) ((x) < (y) ? (x) : (y))

#define MAX3(x, y, z) (MAX2(MAX2(x, y), z))
#define MIN3(x, y, z) (MIN2(MIN2(x, y), z))

#define MAX4(x, y, z, w) (MAX2(MAX2(x, y), MAX2(z, w)))
#define MIN4(x, y, z, w) (MIN2(MIN2(x, y), MIN2(z, w)))

#endif
