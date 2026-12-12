#define SECTION shm_async
#include "shmorth.h"
#include <pthread.h>
#include <stdlib.h>

typedef struct {
    pthread_t       tid;
    pthread_mutex_t mtx;
    shm_ctx        *child;
    word           *xt;
    cell            res;
    int             done;
} shm_fut;

static void *async_entry(void *arg) {
    shm_fut *f = (shm_fut *)arg;
    shm_exec(f->child, f->xt);
    cell r = (f->child->stk > f->child->stk_base) ? shm_pop(f->child) : 0;
    pthread_mutex_lock(&f->mtx);
    f->res  = r;
    f->done = 1;
    pthread_mutex_unlock(&f->mtx);
    return NULL;
}

PRIM("ASYNC", p_async, "( xt -- fut ) Run word xt asynchronously, returning a future", 0) {
    NEED(1);
    word    *xt = (word *)POP();
    shm_fut *f  = calloc(1, sizeof(shm_fut));
    if (!f) {
        PUSH(0);
        return;
    }
    pthread_mutex_init(&f->mtx, NULL);
    f->child = shm_new(&c->cfg);
    if (f->child) f->child->out = c->out;
    f->xt = xt;
    if (!f->child || pthread_create(&f->tid, NULL, async_entry, f) != 0) {
        shm_free(f->child);
        pthread_mutex_destroy(&f->mtx);
        free(f);
        PUSH(0);
        return;
    }
    PUSH((cell)f);
}

PRIM("POLL", p_poll, "( fut -- flag ) Non-blocking check if future is complete", 0) {
    NEED(1);
    shm_fut *f = (shm_fut *)POP();
    if (!f) {
        PUSH(-1);
        return;
    }
    pthread_mutex_lock(&f->mtx);
    int d = f->done;
    pthread_mutex_unlock(&f->mtx);
    PUSH(BOOL(d));
}

PRIM("AWAIT", p_await, "( fut -- res ) Wait for future, return result, and free future", 0) {
    NEED(1);
    shm_fut *f = (shm_fut *)POP();
    if (!f) {
        PUSH(0);
        return;
    }
    pthread_join(f->tid, NULL);
    cell r = f->res;
    shm_free(f->child);
    pthread_mutex_destroy(&f->mtx);
    free(f);
    PUSH(r);
}
