#define SECTION shm_string
#include "shmorth.h"
#include <stdlib.h>
#include <string.h>

static char *dup_str(const char *s) {
    size_t len = strlen(s) + 1;
    char  *p   = malloc(len);
    if (p) memcpy(p, s, len);
    return p;
}

static void p_sq_rt(shm_ctx *c) {
    const char *s = (const char *)(*(c->ip++));
    PUSH((cell)s);
}

PRIM("S\"", p_sq, "( \"ccc<quote>\" -- cstr ) Inline C string literal", F_IMM) {
    const char *s = shm_scan(c, '"');
    if (c->state) {
        static word w_sq = {NULL, "(S\")", NULL, p_sq_rt, NULL, 0};
        shm_comma(c, (cell)&w_sq);
        shm_comma(c, (cell)dup_str(s));
    } else {
        PUSH((cell)s);
    }
}

PRIM("STRLEN", p_strlen, "( cstr -- n ) String length", 0) {
    NEED(1);
    const char *s = (const char *)POP();
    PUSH(s ? (cell)strlen(s) : 0);
}

PRIM("STRCMP", p_strcmp, "( s1 s2 -- n ) Compare strings", 0) {
    NEED(2);
    const char *b = (const char *)POP();
    const char *a = (const char *)POP();
    PUSH((cell)strcmp(a, b));
}

PRIM("STRCPY", p_strcpy, "( dst src -- dst ) Copy string", 0) {
    NEED(2);
    const char *src = (const char *)POP();
    char       *dst = (char *)POP();
    PUSH((cell)strcpy(dst, src));
}

PRIM("STRCAT", p_strcat, "( dst src -- dst ) Concatenate string", 0) {
    NEED(2);
    const char *src = (const char *)POP();
    char       *dst = (char *)POP();
    PUSH((cell)strcat(dst, src));
}

PRIM("STRFIND", p_strfind, "( hay needle -- ptr|0 ) Find substring", 0) {
    NEED(2);
    const char *needle = (const char *)POP();
    const char *hay    = (const char *)POP();
    PUSH((cell)strstr(hay, needle));
}

PRIM("STRDUP", p_strdup, "( cstr -- copy ) Duplicate string on heap", 0) {
    NEED(1);
    const char *s = (const char *)POP();
    PUSH((cell)(s ? dup_str(s) : NULL));
}

PRIM("STR>NUM", p_str2num, "( cstr -- n flag ) Parse integer from string", 0) {
    NEED(1);
    const char *s   = (const char *)POP();
    char       *end = NULL;
    long long   v   = strtoll(s, &end, (int)c->base);
    PUSH((cell)v);
    PUSH(BOOL(*s && *end == '\0'));
}

PRIM("SUBSTR", p_substr, "( src start len dst -- dst ) Extract substring", 0) {
    NEED(4);
    char       *dst   = (char *)POP();
    size_t      len   = (size_t)POP();
    size_t      start = (size_t)POP();
    const char *src   = (const char *)POP();
    size_t      slen  = strlen(src);
    if (start >= slen) {
        dst[0] = '\0';
    } else {
        if (start + len > slen) len = slen - start;
        memcpy(dst, src + start, len);
        dst[len] = '\0';
    }
    PUSH((cell)dst);
}

PRIM("STRCHAR", p_strchar, "( cstr ch -- ptr|0 ) Find char in string", 0) {
    NEED(2);
    int         ch = (int)POP();
    const char *s  = (const char *)POP();
    PUSH((cell)strchr(s, ch));
}

PRIM("STRFORM", p_strform, "( n fmt dst -- dst ) Format int into dst", 0) {
    NEED(3);
    char       *dst = (char *)POP();
    const char *fmt = (const char *)POP();
    cell        n   = POP();
    sprintf(dst, fmt, (long long)n);
    PUSH((cell)dst);
}

PRIM("FSTRFORM", p_fstrform, "( r fmt dst -- dst ) Format float into dst", 0) {
    NEED(3);
    char       *dst = (char *)POP();
    const char *fmt = (const char *)POP();
    real        r   = FPOP();
    sprintf(dst, fmt, r);
    PUSH((cell)dst);
}

PRIM("STRREAL", p_strreal, "( cstr -- r flag ) Parse float from string", 0) {
    NEED(1);
    const char *s   = (const char *)POP();
    char       *end = NULL;
    real        v   = strtod(s, &end);
    FPUSH(v);
    PUSH(BOOL(*s && *end == '\0'));
}

WORD("S!", p_strcpy, "( dst src -- dst ) Alias for STRCPY", 0);
WORD("S+", p_strcat, "( dst src -- dst ) Alias for STRCAT", 0);
WORD("COMPARE", p_strcmp, "( s1 s2 -- n ) Alias for STRCMP", 0);
WORD("STRINT", p_str2num, "( cstr -- n flag ) Alias for STR>NUM", 0);
