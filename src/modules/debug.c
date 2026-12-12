#define SECTION shm_debug
#include "shmorth.h"

PRIM("WORDSUSED", p_wordsused, "( -- ) List words that have been executed", 0) {
    for (int i = 0; i < c->order_len; i++) {
        fprintf(c->out, "[%s] ", c->order[i]->name);
        for (word *w = c->order[i]->head; w; w = w->next) {
            if (!(w->flags & F_HIDDEN) && (w->flags & F_USED)) {
                fprintf(c->out, "%s ", w->name);
            }
        }
        fputc('\n', c->out);
    }
}

PRIM("WORDSUNUSED", p_wordsunused, "( -- ) List words that have not been executed", 0) {
    for (int i = 0; i < c->order_len; i++) {
        fprintf(c->out, "[%s] ", c->order[i]->name);
        for (word *w = c->order[i]->head; w; w = w->next) {
            if (!(w->flags & F_HIDDEN) && !(w->flags & F_USED)) {
                fprintf(c->out, "%s ", w->name);
            }
        }
        fputc('\n', c->out);
    }
}

PRIM("MEMSTAT", p_memstat, "( -- ) Print stack, return stack, and heap usage", 0) {
    fprintf(c->out, "Stack:  %zu / %zu cells\n", (size_t)(c->stk - c->stk_base), c->cfg.stk_len);
    fprintf(c->out, "RStack: %zu / %zu cells\n", (size_t)(c->rstk - c->rstk_base), c->cfg.rstk_len);
    fprintf(c->out, "Heap:   %zu / %zu cells\n", (size_t)(c->hp - c->heap_base), c->cfg.heap_len);
}
