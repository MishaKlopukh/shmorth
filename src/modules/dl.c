#define SECTION shm_dl
#include "shmorth.h"
#include <dlfcn.h>

PRIM("DLOPEN", p_dlopen, "( path -- handle|0 ) Open shared library", 0) {
    NEED(1);
    const char *path = (const char *)POP();
    PUSH((cell)dlopen(path, RTLD_LAZY));
}

PRIM("DLSYM", p_dlsym, "( handle name -- sym|0 ) Look up symbol in shared library", 0) {
    NEED(2);
    const char *name = (const char *)POP();
    void       *h    = (void *)POP();
    PUSH((cell)dlsym(h, name));
}

PRIM("DLCLOSE", p_dlclose, "( handle -- rc ) Close shared library", 0) {
    NEED(1);
    void *h = (void *)POP();
    PUSH(h ? (cell)dlclose(h) : 0);
}

PRIM("CCALL0", p_ccall0, "( fn -- ret ) Call 0-arg C function returning cell", 0) {
    NEED(1);
    cell (*fn)(void) = (cell (*)(void))POP();
    PUSH(fn ? fn() : 0);
}

PRIM("CCALL1", p_ccall1, "( a fn -- ret ) Call 1-arg C function returning cell", 0) {
    NEED(2);
    cell (*fn)(cell) = (cell (*)(cell))POP();
    cell a           = POP();
    PUSH(fn ? fn(a) : 0);
}

PRIM("CCALL2", p_ccall2, "( a b fn -- ret ) Call 2-arg C function returning cell", 0) {
    NEED(3);
    cell (*fn)(cell, cell) = (cell (*)(cell, cell))POP();
    cell b                 = POP();
    cell a                 = POP();
    PUSH(fn ? fn(a, b) : 0);
}
