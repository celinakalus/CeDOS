#include "paging.h"
#include "common/linker.h"
#include <string.h>

extern PAGE_DIR_ENTRY BOOT_PDIR[PAGE_ENTRY_COUNT];
extern PAGE_TABLE_ENTRY BOOT_PTBL_KERNEL[PAGE_ENTRY_COUNT];
extern PAGE_TABLE_ENTRY BOOT_PTBL_LOWMEM[PAGE_ENTRY_COUNT];

void *create_kernel_environment() {
	// set everything to zero
	memset(BOOT_PDIR, 0, sizeof(BOOT_PDIR));
	memset(BOOT_PTBL_KERNEL, 0, sizeof(BOOT_PTBL_KERNEL));
	memset(BOOT_PTBL_LOWMEM, 0, sizeof(BOOT_PTBL_LOWMEM));

	// map page directory to itself
	BOOT_PDIR[PAGE_ENTRY_COUNT - 1].entry = MAKE_PAGE_ENTRY(BOOT_PDIR, 0b000000000011);

	// map 4M of kernel to 0xC0000000
	BOOT_PDIR[PAGE_DIR_INDEX(0xC0000000)].entry = MAKE_PAGE_ENTRY(BOOT_PTBL_KERNEL, 0b000000000011);

	for (uint32_t i = 0; i < 1 << 10; i++) {
		BOOT_PTBL_KERNEL[i].entry = MAKE_PAGE_ENTRY(0x100000 + PAGE_SIZE * i, 0b000000000011);
	}

	// identity map first 4M of memory
	BOOT_PDIR[PAGE_DIR_INDEX(0)].entry = MAKE_PAGE_ENTRY(BOOT_PTBL_LOWMEM, 0b000000000011);

	for (uint32_t i = 0; i < 1 << 10; i++) {
		BOOT_PTBL_LOWMEM[i].entry = MAKE_PAGE_ENTRY(PAGE_SIZE * i, 0b000000000011);
	}

	return BOOT_PDIR;
}
