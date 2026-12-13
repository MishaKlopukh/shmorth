#ifndef SHMORTH_H
#define SHMORTH_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef int64_t  cell;
typedef uint64_t ucell;
typedef double   real;

#ifndef TRUE
#define TRUE (-1)
#endif
#ifndef FALSE
#define FALSE 0
#endif
#define BOOL(x) ((x) ? TRUE : FALSE)

typedef struct shm_ctx shm_ctx;
typedef struct word    word;
typedef struct vocab   vocab;
typedef void (*code_fn)(shm_ctx *c);

/* Word flags */
#define F_IMM 1      /* Immediate word */
#define F_HIDDEN 2   /* Hidden from lookup */
#define F_USED 4     /* Referenced */
#define F_COMPILED 8 /* Body contains word-name strings to resolve on load */

/* Dictionary word */
struct word {
    word       *next;
    const char *name;
    const char *doc;
    code_fn     code;
    cell       *body;
    uint8_t     flags;
};

/* Vocabulary / namespace */
struct vocab {
    const char *name;
    word       *head;
    vocab      *next;
};

/* Eval status codes */
enum {
    OK = 0,
    ERR_STACK_OVER,
    ERR_STACK_UNDER,
    ERR_RSTACK_OVER,
    ERR_RSTACK_UNDER,
    ERR_HEAP_OVER,
    ERR_UNDEF,
    ERR_DIV_ZERO,
    ERR_COMPILE_ONLY,
    ERR_SYNTAX,
    ERR_FILE
};

/* VM configuration */
typedef struct {
    size_t stk_len;
    size_t rstk_len;
    size_t heap_len;
    size_t str_len;
    size_t str_cnt;
} shm_cfg;

/* Machine context */
struct shm_ctx {
    shm_cfg cfg;

    /* Data stack */
    cell *stk_base, *stk, *stk_top;

    /* Return stack */
    word ***rstk_base, ***rstk, ***rstk_top;

    /* Heap / dictionary data space */
    cell *heap_base, *hp, *heap_top;

    /* Vocabularies */
    vocab *vocabs;    /* All registered vocabularies */
    vocab *current;   /* Compilation vocabulary */
    vocab *order[16]; /* Search order stack */
    int    order_len;

    /* Temp string ring buffer */
    char **strbuf;
    int    str_idx;

    /* Interpreter / compiler state */
    word      **ip;
    word       *cur;
    cell        base;
    int         state;    /* 0 = interpret, 1 = compile */
    int         trace;    /* Trace execution */
    int         walkback; /* Print walkback on error */
    word       *wb[64];   /* Walkback trace buffer */
    int         wb_len;
    int         err;
    int         err_line;
    int         comment;
    int         redef;
    char        tok[128];
    const char *in;
    FILE       *out;
};

/* Public C API */
shm_ctx    *shm_new(const shm_cfg *cfg);
void        shm_free(shm_ctx *c);
int         shm_eval(shm_ctx *c, const char *src);
int         shm_load(shm_ctx *c, const char *path);

void        shm_push(shm_ctx *c, cell v);
cell        shm_pop(shm_ctx *c);
void        shm_push_real(shm_ctx *c, real v);
real        shm_pop_real(shm_ctx *c);

vocab      *shm_vocab(shm_ctx *c, const char *name);
void        shm_reg(shm_ctx *c, vocab *v, const word *tbl);
void        shm_reg_range(shm_ctx *c, vocab *v, const word *start, const word *end);
word       *shm_find(shm_ctx *c, const char *name);
void        shm_exec(shm_ctx *c, word *w);
void        shm_docol(shm_ctx *c);
void        shm_comma(shm_ctx *c, cell v);
const char *shm_scan(shm_ctx *c, char delim);
int         shm_next_tok(shm_ctx *c);

/* Linker-section macros for inline word definitions */
#ifndef SECTION
#define SECTION shm_core
#endif

#define _SHM_STR(x) #x
#ifdef __APPLE__
#define _SHM_SEC(sec) __attribute__((used, section("__DATA," _SHM_STR(sec)), aligned(8)))
#define _SHM_BOUNDS(sec, start, end)                                                               \
    extern const word start[] __asm("section$start$__DATA$" _SHM_STR(sec));                        \
    extern const word end[] __asm("section$end$__DATA$" _SHM_STR(sec))
#else
#define _SHM_SEC(sec) __attribute__((used, section(_SHM_STR(sec)), aligned(8)))
#define _SHM_BOUNDS(sec, start, end)                                                               \
    extern const word        __start_##sec[];                                                      \
    extern const word        __stop_##sec[];                                                       \
    static const word *const start = __start_##sec;                                                \
    static const word *const end   = __stop_##sec
#endif
#define SHM_SEC(sec) _SHM_SEC(sec)
#define SHM_SEC_BOUNDS(sec, s, e) _SHM_BOUNDS(sec, s, e)

#define _SHM_CAT2(a, b) a##b
#define _SHM_CAT(a, b) _SHM_CAT2(a, b)

#define WORD(name, fn, doc, flags)                                                                 \
    static const word _SHM_CAT(_w_, __LINE__)                                                      \
        SHM_SEC(SECTION) = {NULL, (name), (doc), (fn), NULL, (flags)}

#define PRIM(name, fn, doc, flags)                                                                 \
    static void fn(shm_ctx *c);                                                                    \
    WORD(name, fn, doc, flags);                                                                    \
    static void fn(shm_ctx *c)

/* Table-based registration helpers */
#define WORD_ENTRY(name, fn, doc, flags) {NULL, (name), (doc), (fn), NULL, (flags)}
#define WORD_END {NULL, NULL, NULL, NULL, NULL, 0}
#define NEED(n)                                                                                    \
    do {                                                                                           \
        if ((size_t)(c->stk - c->stk_base) < (size_t)(n)) {                                        \
            c->err = ERR_STACK_UNDER;                                                              \
            return;                                                                                \
        }                                                                                          \
    } while (0)
#define ROOM(n)                                                                                    \
    do {                                                                                           \
        if ((size_t)(c->stk_top - c->stk) < (size_t)(n)) {                                         \
            c->err = ERR_STACK_OVER;                                                               \
            return;                                                                                \
        }                                                                                          \
    } while (0)
#define PUSH(v)                                                                                    \
    do {                                                                                           \
        ROOM(1);                                                                                   \
        *(c->stk++) = (cell)(v);                                                                   \
    } while (0)
#define POP() (*(--c->stk))
#define TOP() (c->stk[-1])
#define NOS() (c->stk[-2])

#define RPUSH(v)                                                                                   \
    do {                                                                                           \
        if (c->rstk >= c->rstk_top) {                                                              \
            c->err = ERR_RSTACK_OVER;                                                              \
            return;                                                                                \
        }                                                                                          \
        *(c->rstk++) = (v);                                                                        \
    } while (0)
#define RPOP() (*(--c->rstk))

#define FPUSH(v)                                                                                   \
    do {                                                                                           \
        union {                                                                                    \
            real r;                                                                                \
            cell i;                                                                                \
        } _u;                                                                                      \
        _u.r = (v);                                                                                \
        PUSH(_u.i);                                                                                \
    } while (0)
#define FPOP()                                                                                     \
    ({                                                                                             \
        union {                                                                                    \
            real r;                                                                                \
            cell i;                                                                                \
        } _u;                                                                                      \
        _u.i = POP();                                                                              \
        _u.r;                                                                                      \
    })

#endif /* SHMORTH_H */
