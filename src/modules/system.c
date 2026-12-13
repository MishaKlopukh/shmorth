#define _POSIX_C_SOURCE 200809L
#define SECTION shm_system
#include "shmorth.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

PRIM("SYSTEM", p_system, "( cstr -- rc ) Execute shell command", 0) {
    NEED(1);
    const char *cmd = (const char *)POP();
    PUSH((cell)system(cmd));
}

PRIM("GETENV", p_getenv, "( cstr -- val|0 ) Get environment variable", 0) {
    NEED(1);
    const char *name = (const char *)POP();
    PUSH((cell)getenv(name));
}

PRIM("TIME", p_time, "( -- sec ) Current Unix timestamp", 0) {
    PUSH((cell)time(NULL));
}

PRIM("CLOCK", p_clock, "( -- ticks ) Processor time in clock ticks", 0) {
    PUSH((cell)clock());
}

PRIM("PIPE", p_pipe, "( -- rfd wfd ) Create a POSIX pipe", 0) {
    int fds[2] = {-1, -1};
    if (pipe(fds) != 0) {
        c->err = ERR_FILE;
        return;
    }
    PUSH((cell)fds[0]);
    PUSH((cell)fds[1]);
}

PRIM("FD>FILE", p_fd2file, "( fd mode -- fp|0 ) Wrap file descriptor as FILE*", 0) {
    NEED(2);
    const char *mode = (const char *)POP();
    int         fd   = (int)POP();
    PUSH((cell)((fd >= 0 && mode) ? fdopen(fd, mode) : NULL));
}

PRIM("FD-CLOSE", p_fd_close, "( fd -- ) Close raw file descriptor", 0) {
    NEED(1);
    int fd = (int)POP();
    if (fd >= 0) close(fd);
}

PRIM("SPAWN-CMD", p_spawn_cmd, "( cmd in out err -- pid|-1 ) Run cmd with fds attached (-1 to inherit)", 0) {
    NEED(4);
    int         err_fd = (int)POP();
    int         out_fd = (int)POP();
    int         in_fd  = (int)POP();
    const char *cmd    = (const char *)POP();
    if (!cmd) { PUSH(-1); return; }

    pid_t pid = fork();
    if (pid == 0) {
        if (in_fd  >= 0) { dup2(in_fd,  STDIN_FILENO);  close(in_fd);  }
        if (out_fd >= 0) { dup2(out_fd, STDOUT_FILENO); close(out_fd); }
        if (err_fd >= 0) { dup2(err_fd, STDERR_FILENO); close(err_fd); }
        execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
        _exit(127);
    }
    PUSH((cell)pid);
}

PRIM("WAITPID", p_waitpid, "( pid -- status ) Wait for child process and return exit code", 0) {
    NEED(1);
    pid_t pid    = (pid_t)POP();
    int   status = 0;
    if (waitpid(pid, &status, 0) < 0) { PUSH(-1); return; }
    PUSH((cell)(WIFEXITED(status) ? WEXITSTATUS(status) : -1));
}
