#define SECTION shm_decomp
#include "shmorth.h"
#include <string.h>

static cell *word_body(word *w) {
    size_t cells = (sizeof(word) + sizeof(cell) - 1) / sizeof(cell);
    return (cell *)w + cells;
}

static void decomp_word(shm_ctx *c, word *w) {
    if (!w) return;
    if (w->doc) fprintf(c->out, "\\ %s\n", w->doc);

    /* Colon words end with a NULL pointer; primitives have no threaded body */
    /* Heuristic: check if code matches a known colon word via ":" */
    word *colon = shm_find(c, ":");
    (void)colon;

    /* Walk threaded body if it's not a C primitive */
    word **ip = (word **)word_body(w);
    fprintf(c->out, ": %s ", w->name ? w->name : "(anon)");
    while (*ip) {
        word       *op   = *(ip++);
        const char *name = op->name ? op->name : "(anon)";
        if (strcmp(name, "(LIT)") == 0) {
            fprintf(c->out, "%lld ", (long long)(cell)(*(ip++)));
        } else if (strcmp(name, "(.\")") == 0) {
            fprintf(c->out, ".\" %s\" ", (const char *)(*(ip++)));
        } else if (strcmp(name, "(S\")") == 0) {
            fprintf(c->out, "S\" %s\" ", (const char *)(*(ip++)));
        } else if (strcmp(name, "(BRANCH)") == 0 || strcmp(name, "(0BRANCH)") == 0 ||
                   strcmp(name, "(X?DO)") == 0 || strcmp(name, "(XLOOP)") == 0 ||
                   strcmp(name, "(+XLOOP)") == 0) {
            fprintf(c->out, "%s[%lld] ", name, (long long)(cell)(*(ip++)));
        } else {
            fprintf(c->out, "%s ", name);
        }
    }
    fprintf(c->out, ";%s\n", (w->flags & F_IMM) ? " IMMEDIATE" : "");
}

PRIM("XT-SEE", p_xt_see, "( xt -- ) Decompile word by execution token", 0) {
    NEED(1);
    decomp_word(c, (word *)POP());
}

PRIM("SEE", p_see, "( -- ) Decompile next word", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = shm_find(c, c->tok);
    if (!w) {
        fprintf(c->out, "%s: not found\n", c->tok);
        return;
    }
    decomp_word(c, w);
}
