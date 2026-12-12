#define SECTION shm_system
#include "shmorth.h"
#include <stdlib.h>
#include <time.h>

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

PRIM("TIME", p_time, "( -- sec ) Current Unix timestamp", 0) { PUSH((cell)time(NULL)); }

PRIM("CLOCK", p_clock, "( -- ticks ) Processor time in clock ticks", 0) { PUSH((cell)clock()); }
