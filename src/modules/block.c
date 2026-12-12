#define SECTION shm_block
#include "shmorth.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t len;
    uint8_t data[];
} shm_blk;

PRIM("BLK-NEW", p_blk_new, "( bytes -- blk ) Allocate a zeroed heap block", 0) {
    NEED(1);
    size_t   len = (size_t)POP();
    shm_blk *b   = calloc(1, sizeof(shm_blk) + len);
    if (b) b->len = len;
    PUSH((cell)b);
}

PRIM("BLK-FREE", p_blk_free, "( blk -- ) Free a heap block", 0) {
    NEED(1);
    free((void *)POP());
}

PRIM("BLK-LEN", p_blk_len, "( blk -- bytes ) Byte length of heap block", 0) {
    NEED(1);
    shm_blk *b = (shm_blk *)POP();
    PUSH(b ? (cell)b->len : 0);
}

PRIM("BLK-DATA", p_blk_data, "( blk -- addr ) Data pointer of heap block", 0) {
    NEED(1);
    shm_blk *b = (shm_blk *)POP();
    PUSH(b ? (cell)b->data : 0);
}

PRIM("BLK-RESIZE", p_blk_resize, "( blk bytes -- blk' ) Resize a heap block", 0) {
    NEED(2);
    size_t   len = (size_t)POP();
    shm_blk *b   = (shm_blk *)POP();
    shm_blk *nb  = realloc(b, sizeof(shm_blk) + len);
    if (nb) nb->len = len;
    PUSH((cell)nb);
}

PRIM("BLK-COPY", p_blk_copy, "( src-blk -- dst-blk ) Duplicate a heap block", 0) {
    NEED(1);
    shm_blk *src = (shm_blk *)POP();
    if (!src) { PUSH(0); return; }
    shm_blk *dst = malloc(sizeof(shm_blk) + src->len);
    if (dst) {
        dst->len = src->len;
        memcpy(dst->data, src->data, src->len);
    }
    PUSH((cell)dst);
}

PRIM("BLK@", p_blk_fetch, "( blk idx -- val ) Bounds-checked cell fetch", 0) {
    NEED(2);
    size_t   idx = (size_t)POP();
    shm_blk *b   = (shm_blk *)POP();
    if (!b || (idx + 1) * sizeof(cell) > b->len) {
        c->err = ERR_HEAP_OVER;
        return;
    }
    PUSH(((cell *)b->data)[idx]);
}

PRIM("BLK!", p_blk_store, "( val blk idx -- ) Bounds-checked cell store", 0) {
    NEED(3);
    size_t   idx = (size_t)POP();
    shm_blk *b   = (shm_blk *)POP();
    cell     val = POP();
    if (!b || (idx + 1) * sizeof(cell) > b->len) {
        c->err = ERR_HEAP_OVER;
        return;
    }
    ((cell *)b->data)[idx] = val;
}
