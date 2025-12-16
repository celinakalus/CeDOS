#include <common/linker.h>
#include <mm/paging.h>

int realmode_init(void)
{
	VIRT_ADDR src = (VIRT_ADDR)((uint32_t)(KERNEL_VMA) + (uint32_t)(REALMD_LMA));
	uint32_t size = REALMD_SIZE;
	VIRT_ADDR dest = (VIRT_ADDR)(REALMD_VMA);

	memcpy(dest, src, size);

	return 0;
}
