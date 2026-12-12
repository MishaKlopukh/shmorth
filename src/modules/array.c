#define SECTION shm_array
#include "shmorth.h"
#include <stdlib.h>
#include <string.h>

PRIM("ALLOC", p_alloc, "( bytes -- ptr ) Allocate memory", 0) {
    NEED(1);
    size_t n = (size_t)POP();
    PUSH((cell)calloc(1, n));
}

PRIM("FREE", p_free, "( ptr -- ) Free allocated memory", 0) {
    NEED(1);
    free((void *)POP());
}

PRIM("RESIZE", p_resize, "( ptr bytes -- newptr ) Reallocate memory", 0) {
    NEED(2);
    size_t n   = (size_t)POP();
    void  *ptr = (void *)POP();
    PUSH((cell)realloc(ptr, n));
}

PRIM("FILL", p_fill, "( addr n byte -- ) Fill n bytes with byte", 0) {
    NEED(3);
    int    b = (int)POP();
    size_t n = (size_t)POP();
    void  *p = (void *)POP();
    memset(p, b, n);
}

PRIM("CMOVE", p_cmove, "( src dst n -- ) Copy n bytes", 0) {
    NEED(3);
    size_t      n   = (size_t)POP();
    void       *dst = (void *)POP();
    const void *src = (const void *)POP();
    memmove(dst, src, n);
}

PRIM("CELLS", p_cells, "( n -- bytes ) Convert cell count to bytes", 0) {
    NEED(1);
    TOP() *= (cell)sizeof(cell);
}

PRIM("[]", p_idx, "( base idx -- addr ) Index into cell array", 0) {
    NEED(2);
    cell idx = POP();
    TOP() += idx * (cell)sizeof(cell);
}
