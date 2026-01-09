#include "interrupts.h"
#include "core.h"
#include "sched/sched.h"
#include "file.h"
#include "drivers/graphics.h"
#include "time.h"
#include "mm/page_allocator.h"

void test(uint32_t ebx, uint32_t ecx, uint32_t edx) {
	printk("SYSCALL 0x01: EBX=%i ECX=%X EDX=%X\n", ebx, ecx, edx);
}

void* SYSCALL_TABLE[] = {
		[0] = file_read,
		[1] = file_write,
		[2] = sched_yield,
		[3] = get_current_process,
		[4] = sched_spawn,
		[5] = sched_wait,
		[6] = file_open,
		[7] = graphics_set_mode,
		[8] = hard_reset,
		[9] = file_dir_next,
		[10] = file_lseek,
		[11] = file_tell,
		[12] = time_get_ticks,
		[13] = mem_usage,
		[14] = sched_kill,
		[15] = sched_sleep,
		[16] = time_now,
		[17] = file_openat,
		[18] = sched_exit,
		[19] = file_pipe,
		[20] = file_dup,
		[21] = file_dup2,
		[22] = file_close,
	};

extern void syscall_interrupt(void);

/*!
 * Installs the syscall interrupt to INT 0x30
 */
int syscall_init(void) {
    install_interrupt(0x30, &syscall_interrupt, 0x18, INT_GATE);
    return 1;
}
