#define SECTION shm_conio
#include "shmorth.h"
#include <stdlib.h>
#include <string.h>

static char *dup_cstr(const char *s) {
    size_t len = strlen(s) + 1;
    char  *p   = malloc(len);
    if (p) memcpy(p, s, len);
    return p;
}

PRIM(".", p_dot, "( x -- ) Print integer", 0) {
    NEED(1);
    fprintf(c->out, "%lld ", (long long)POP());
}

PRIM("EMIT", p_emit, "( c -- ) Print character", 0) {
    NEED(1);
    fputc((int)POP(), c->out);
}

PRIM("CR", p_cr, "( -- ) Print newline", 0) { fputc('\n', c->out); }

PRIM("SPACE", p_space, "( -- ) Print space", 0) { fputc(' ', c->out); }

PRIM("SPACES", p_spaces, "( n -- ) Print n spaces", 0) {
    NEED(1);
    cell n = POP();
    for (cell i = 0; i < n; i++)
        fputc(' ', c->out);
}

PRIM("TYPE", p_type, "( addr len -- ) Print string", 0) {
    NEED(2);
    cell        n = POP();
    const char *s = (const char *)POP();
    fwrite(s, 1, (size_t)n, c->out);
}

PRIM(".S", p_dots, "( -- ) Print stack non-destructively", 0) {
    cell n = (cell)(c->stk - c->stk_base);
    fprintf(c->out, "<%lld> ", (long long)n);
    for (cell i = 0; i < n; i++)
        fprintf(c->out, "%lld ", (long long)c->stk_base[i]);
}

PRIM("KEY", p_key, "( -- c ) Read a character from stdin", 0) { PUSH((cell)getchar()); }

static void p_dotq_rt(shm_ctx *c) {
    const char *s = (const char *)(*(c->ip++));
    fputs(s, c->out);
}

PRIM(".\"", p_dotq, "( -- ) Print inline string", F_IMM) {
    const char *s = shm_scan(c, '"');
    if (c->state) {
        static word w_dotq = {NULL, "(.\")", NULL, p_dotq_rt, NULL, 0};
        shm_comma(c, (cell)&w_dotq);
        shm_comma(c, (cell)dup_cstr(s));
    } else {
        fputs(s, c->out);
    }
}
