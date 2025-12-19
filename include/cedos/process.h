#ifndef INCLUDE_CEDOS_PROCESS_H
#define INCLUDE_CEDOS_PROCESS_H

typedef int pid_t;

int yield();
pid_t get_pid();
int process_spawn(const char *fname, const char *args);
int process_spawn_pipe(const char *fname, const char *args, int fd_in, int fd_out);
int process_wait(pid_t pid);
void process_exit(int retval);
void process_kill(pid_t pid);

#endif
