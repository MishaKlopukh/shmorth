#define SECTION shm_threads
#include "shmorth.h"
#include <pthread.h>
#include <stdlib.h>

typedef struct {
    pthread_t tid;
    shm_ctx  *child;
    word     *xt;
} shm_thr;

static void *thr_entry(void *arg) {
    shm_thr *t = (shm_thr *)arg;
    shm_exec(t->child, t->xt);
    return NULL;
}

static shm_ctx *make_child(shm_ctx *parent) {
    shm_ctx *ch = shm_new(&parent->cfg);
    if (ch) ch->out = parent->out;
    return ch;
}

PRIM("SPAWN", p_spawn, "( xt -- thr ) Dispatch word xt on a new thread", 0) {
    NEED(1);
    word    *xt = (word *)POP();
    shm_thr *t  = calloc(1, sizeof(shm_thr));
    if (!t) { PUSH(0); return; }
    t->child = make_child(c);
    t->xt    = xt;
    if (!t->child || pthread_create(&t->tid, NULL, thr_entry, t) != 0) {
        shm_free(t->child);
        free(t);
        PUSH(0);
        return;
    }
    PUSH((cell)t);
}

PRIM("JOIN", p_join, "( thr -- res ) Wait for thread and return top of its stack", 0) {
    NEED(1);
    shm_thr *t = (shm_thr *)POP();
    if (!t) { PUSH(0); return; }
    pthread_join(t->tid, NULL);
    cell res = (t->child->stk > t->child->stk_base) ? shm_pop(t->child) : 0;
    shm_free(t->child);
    free(t);
    PUSH(res);
}

PRIM("DETACH", p_detach, "( thr -- ) Detach thread", 0) {
    NEED(1);
    shm_thr *t = (shm_thr *)POP();
    if (t) pthread_detach(t->tid);
}

PRIM("MUTEX-NEW", p_mtx_new, "( -- mtx ) Create a new mutex", 0) {
    pthread_mutex_t *m = malloc(sizeof(pthread_mutex_t));
    if (m) pthread_mutex_init(m, NULL);
    PUSH((cell)m);
}

PRIM("MUTEX-FREE", p_mtx_free, "( mtx -- ) Destroy and free a mutex", 0) {
    NEED(1);
    pthread_mutex_t *m = (pthread_mutex_t *)POP();
    if (m) {
        pthread_mutex_destroy(m);
        free(m);
    }
}

PRIM("LOCK", p_lock, "( mtx -- ) Lock mutex", 0) {
    NEED(1);
    pthread_mutex_t *m = (pthread_mutex_t *)POP();
    if (m) pthread_mutex_lock(m);
}

PRIM("UNLOCK", p_unlock, "( mtx -- ) Unlock mutex", 0) {
    NEED(1);
    pthread_mutex_t *m = (pthread_mutex_t *)POP();
    if (m) pthread_mutex_unlock(m);
}
