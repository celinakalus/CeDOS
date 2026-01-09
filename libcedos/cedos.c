#include <stdint.h>
#include <sys/types.h>

#include <cedos/file.h>
#include <cedos/kernel.h>
#include <cedos/process.h>
#include <cedos/time.h>

#include "common/assembly.h"

int yield() {
    volatile uint32_t res = 0;
    interrupt(0x20, res, 0, 0, 0, 0);
    return res;
}

int get_pid() {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 3, 0, 0, 0);
    return res;
}

ssize_t sc_file_read(int fd, char *buffer, size_t size) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 0, fd, buffer, size);
    return res;
}

ssize_t sc_file_write(int fd, const char *buffer, size_t size) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 1, fd, buffer, size);
    return res;
}

off_t sc_file_lseek(int fd, off_t offset, int whence) {
	volatile int32_t res = 0;
	interrupt(0x30, res, 10, fd, offset, whence);
	return (off_t)res;
}

int sc_file_tell(int fd) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 11, fd, 0, 0);
    return res;
}

int process_spawn(const char *fname, const char *args) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 4, fname, args, 0);
    return res;
}

int process_wait(int pid) {
	volatile int res = 0;
	interrupt(0x30, res, 5, pid, 0, 0);
	return res;
}

int sc_file_open(const char *pathname, uint32_t flags) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 6, pathname, flags, 0);
    return res;
}

void graphics_set_mode(int mode) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 7, mode, 0, 0);
}

void hard_reset() {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 8, 0, 0, 0);
}

int dir_next(int fd, int index, struct dirent *entry) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 9, fd, index, entry);
    return res;
}

int sc_time_get_ticks(void) {
    volatile int res = 0;
    interrupt(0x30, res, 12, 0, 0, 0);
    return res;
}

uint32_t sc_mem_usage(void) {
    volatile int res = 0;
    interrupt(0x30, res, 13, 0, 0, 0);
    return res;
}

void process_kill(int pid) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 14, pid, 0, 0);
}

void sleep(int msec) {
    volatile uint32_t res = 0;
    interrupt(0x30, res, 15, msec, 0, 0);
}

int time_now(datetime_t *buffer) {
	volatile uint32_t res = 0;
	interrupt(0x30, res, 16, buffer, 0, 0);
	return 0;
}

int sc_file_openat(int fd, const char *fname, uint32_t flags) {
	volatile uint32_t res = 0;
	interrupt(0x30, res, 17, fd, fname, flags);
	return 0;
}

void process_exit(int retval) {
	volatile uint32_t res = 0;
	interrupt(0x30, res, 18, retval, 0, 0);
}

int sc_pipe(int pipefd[2]) {
	volatile uint32_t res = 0;
	interrupt(0x30, res, 19, pipefd, 0, 0);
	return res;
}

int sc_dup(int oldfd) {
	volatile uint32_t res = 0;
	interrupt(0x30, res, 20, oldfd, 0, 0);
	return res;
}

int sc_dup2(int oldfd, int newfd) {
	volatile uint32_t res = 0;
	interrupt(0x30, res, 21, oldfd, newfd, 0);
	return res;
}

int sc_close(int fd) {
	volatile uint32_t res = 0;
	interrupt(0x30, res, 22, fd, 0, 0);
	return res;
}

