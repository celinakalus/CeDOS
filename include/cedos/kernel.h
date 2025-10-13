#ifndef INCLUDE_CEDOS_KERNEL_H
#define INCLUDE_CEDOS_KERNEL_H

#include <stdint.h>

void graphics_set_mode(int mode);

void hard_reset();

uint32_t sc_mem_usage(void);

#endif
