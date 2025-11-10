#ifndef INCLUDE_CEDOS_PROCESS_H
#define INCLUDE_CEDOS_PROCESS_H

int yield();
int get_pid();
int process_spawn(const char *fname, const char *args);
int process_spawn_pipe(const char *fname, const char *args, int fd_in, int fd_out);
int process_wait(int pid);
void process_exit(int retval);
void process_kill(int pid);

#endif
