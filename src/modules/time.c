#define _POSIX_C_SOURCE 200809L
#define SECTION shm_time
#include "shmorth.h"
#include <time.h>
#include <unistd.h>

PRIM("NOW-NS", p_now_ns, "( -- ns ) Monotonic clock in nanoseconds", 0) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    PUSH((cell)ts.tv_sec * 1000000000LL + (cell)ts.tv_nsec);
}

PRIM("MS", p_ms, "( ms -- ) Sleep for ms milliseconds", 0) {
    NEED(1);
    cell ms = POP();
    if (ms > 0) {
        struct timespec ts = {ms / 1000, (ms % 1000) * 1000000L};
        nanosleep(&ts, NULL);
    }
}

PRIM("USLEEP", p_usleep, "( us -- ) Sleep for us microseconds", 0) {
    NEED(1);
    cell us = POP();
    if (us > 0) {
        struct timespec ts = {us / 1000000L, (us % 1000000L) * 1000L};
        nanosleep(&ts, NULL);
    }
}
