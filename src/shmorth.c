#include "shmorth.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* ---- Helpers ---- */

static char *xstrdup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char  *p   = malloc(len);
    if (p) memcpy(p, s, len);
    return p;
}

static int ieq(const char *a, const char *b) {
    while (*a && *b) {
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/* Word body pointer */
static inline cell *body(word *w) { return w->body; }

static word *alloc_word(shm_ctx *c, const char *name, code_fn fn, const char *doc, uint8_t flags) {
    size_t cells = (sizeof(word) + sizeof(cell) - 1) / sizeof(cell);
    if (c->hp + cells >= c->heap_top) {
        c->err = ERR_HEAP_OVER;
        return NULL;
    }
    word *w = (word *)c->hp;
    c->hp += cells;
    w->next  = NULL;
    w->name  = xstrdup(name);
    w->doc   = doc ? xstrdup(doc) : NULL;
    w->code  = fn;
    w->body  = c->hp;
    w->flags = flags;
    return w;
}

static void link_word(vocab *v, word *w) {
    w->next = v->head;
    v->head = w;
}

void shm_comma(shm_ctx *c, cell v) {
    if (c->hp >= c->heap_top) {
        c->err = ERR_HEAP_OVER;
        return;
    }
    *(c->hp++) = v;
}
#define comma shm_comma

/* ---- Inner Interpreter ---- */

void shm_exec(shm_ctx *c, word *w) {
    c->cur = w;
    w->flags |= F_USED;
    if (c->trace) fprintf(c->out, "Trace: %s\n", w->name ? w->name : "(anon)");
    if (c->walkback && c->wb_len < 64) c->wb[c->wb_len++] = w;
    w->code(c);
    if (!c->err && c->walkback && c->wb_len > 0) c->wb_len--;
}
#define exec_word shm_exec

void shm_docol(shm_ctx *c) {
    word **p = (word **)body(c->cur);
    RPUSH(c->ip);
    c->ip = p;
    while (!c->err && *c->ip) {
        word *w = *(c->ip++);
        exec_word(c, w);
    }
    if (!c->err && c->rstk > c->rstk_base) {
        c->ip = RPOP();
    }
}

PRIM("EXIT", p_exit, "( -- ) Return from word", 0) {
    static word *end_ip = NULL;
    c->ip               = &end_ip;
}

static void p_lit(shm_ctx *c) {
    cell v = (cell)(*(c->ip++));
    PUSH(v);
}

static void p_var(shm_ctx *c) { PUSH((cell)body(c->cur)); }

static void p_const(shm_ctx *c) { PUSH(*body(c->cur)); }

static void p_dodoes(shm_ctx *c) {
    cell *b = body(c->cur);
    PUSH((cell)(b + 1));
    word **does_ip = (word **)b[0];
    if (does_ip) {
        RPUSH(c->ip);
        c->ip = does_ip;
        while (!c->err && *c->ip) {
            word *w = *(c->ip++);
            exec_word(c, w);
        }
        if (!c->err && c->rstk > c->rstk_base) c->ip = RPOP();
    }
}

static void p_branch(shm_ctx *c) {
    cell off = (cell)(*(c->ip));
    c->ip += off;
}

static void p_zbranch(shm_ctx *c) {
    NEED(1);
    cell v = POP();
    if (v == 0) {
        cell off = (cell)(*(c->ip));
        c->ip += off;
    } else {
        c->ip++;
    }
}

/* ---- Lexer ---- */

int shm_next_tok(shm_ctx *c) {
    while (*c->in && isspace((unsigned char)*c->in))
        c->in++;
    if (!*c->in) {
        c->tok[0] = '\0';
        return 0;
    }
    size_t i = 0;
    while (*c->in && !isspace((unsigned char)*c->in) && i < sizeof(c->tok) - 1) {
        c->tok[i++] = *(c->in++);
    }
    c->tok[i] = '\0';
    return 1;
}

static int hex_val(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
    if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
    return -1;
}

const char *shm_scan(shm_ctx *c, char delim) {
    if (*c->in == ' ') c->in++;
    char  *buf   = c->strbuf[c->str_idx];
    c->str_idx   = (c->str_idx + 1) % (int)c->cfg.str_cnt;
    size_t max   = c->cfg.str_len > 0 ? c->cfg.str_len - 1 : 0;
    size_t out_i = 0;

    while (*c->in && *c->in != delim) {
        char ch = *c->in++;
        if (delim == '"' && ch == '\\' && *c->in) {
            char esc = *c->in++;
            switch (esc) {
            case '"':  ch = '"';  break;
            case '\\': ch = '\\'; break;
            case 'n':  ch = '\n'; break;
            case 'r':  ch = '\r'; break;
            case 't':  ch = '\t'; break;
            case '0':  ch = '\0'; break;
            case 'a':  ch = '\a'; break;
            case 'b':  ch = '\b'; break;
            case 'e':  ch = 27;   break;
            case 'f':  ch = '\f'; break;
            case 'v':  ch = '\v'; break;
            case 'x': {
                int h1 = hex_val(c->in[0]);
                int h2 = (h1 >= 0) ? hex_val(c->in[1]) : -1;
                if (h1 >= 0 && h2 >= 0) {
                    ch = (char)((h1 << 4) | h2);
                    c->in += 2;
                } else {
                    ch = esc;
                }
                break;
            }
            default:
                ch = esc;
                break;
            }
        }
        if (out_i < max) buf[out_i++] = ch;
    }
    if (*c->in == delim) c->in++;
    buf[out_i] = '\0';
    return buf;
}

static int parse_num(shm_ctx *c, const char *s, cell *out) {
    if (!*s) return 0;
    char     *end = NULL;
    long long v   = strtoll(s, &end, (int)c->base);
    if (*end == '\0') {
        *out = (cell)v;
        return 1;
    }
    return 0;
}

/* ---- Core Primitives ---- */

#define scan_until shm_scan

/* Stack */
PRIM("DUP", p_dup, "( x -- x x ) Duplicate top of stack", 0) {
    NEED(1);
    PUSH(TOP());
}
PRIM("DROP", p_drop, "( x -- ) Discard top of stack", 0) {
    NEED(1);
    c->stk--;
}
PRIM("SWAP", p_swap, "( x y -- y x ) Swap top two items", 0) {
    NEED(2);
    cell a = TOP();
    TOP()  = NOS();
    NOS()  = a;
}
PRIM("OVER", p_over, "( x y -- x y x ) Copy second item to top", 0) {
    NEED(2);
    PUSH(NOS());
}
PRIM("ROT", p_rot, "( x y z -- y z x ) Rotate top three items", 0) {
    NEED(3);
    cell a     = c->stk[-3];
    c->stk[-3] = NOS();
    NOS()      = TOP();
    TOP()      = a;
}
PRIM("-ROT", p_nrot, "( x y z -- z x y ) Reverse rotate top three items", 0) {
    NEED(3);
    cell a     = TOP();
    TOP()      = NOS();
    NOS()      = c->stk[-3];
    c->stk[-3] = a;
}
PRIM("NIP", p_nip, "( x y -- y ) Drop second item", 0) {
    NEED(2);
    NOS() = TOP();
    c->stk--;
}
PRIM("TUCK", p_tuck, "( x y -- y x y ) Copy top under second", 0) {
    NEED(2);
    cell a = TOP();
    p_swap(c);
    PUSH(a);
}
PRIM("?DUP", p_qdup, "( x -- x x | 0 ) Duplicate if non-zero", 0) {
    NEED(1);
    if (TOP()) PUSH(TOP());
}
PRIM("PICK", p_pick, "( xn ... x0 n -- xn ... x0 xn ) Copy nth item", 0) {
    NEED(1);
    cell n = POP();
    NEED(n + 1);
    PUSH(c->stk[-1 - n]);
}
PRIM("ROLL", p_roll, "( xn ... x0 n -- xn-1 ... x0 xn ) Rotate nth item to top", 0) {
    NEED(1);
    cell n = POP();
    NEED(n + 1);
    cell v = c->stk[-1 - n];
    memmove(&c->stk[-1 - n], &c->stk[-n], (size_t)n * sizeof(cell));
    c->stk[-1] = v;
}
PRIM("CLEAR", p_clear, "( ... -- ) Clear data stack", 0) { c->stk = c->stk_base; }
PRIM("2DUP", p_2dup, "( a b -- a b a b ) Duplicate top two", 0) {
    NEED(2);
    PUSH(NOS());
    PUSH(NOS());
}
PRIM("2DROP", p_2drop, "( a b -- ) Drop top two", 0) {
    NEED(2);
    c->stk -= 2;
}
PRIM("2SWAP", p_2swap, "( a b c d -- c d a b ) Swap top two pairs", 0) {
    NEED(4);
    cell d = c->stk[-1], cc = c->stk[-2], b = c->stk[-3], a = c->stk[-4];
    c->stk[-4] = cc;
    c->stk[-3] = d;
    c->stk[-2] = a;
    c->stk[-1] = b;
}
PRIM("2OVER", p_2over, "( a b c d -- a b c d a b ) Copy second pair", 0) {
    NEED(4);
    PUSH(c->stk[-4]);
    PUSH(c->stk[-4]);
}
PRIM("2ROT", p_2rot, "( a b c d e f -- c d e f a b ) Rotate three pairs", 0) {
    NEED(6);
    cell a = c->stk[-6], b = c->stk[-5];
    memmove(&c->stk[-6], &c->stk[-4], 4 * sizeof(cell));
    c->stk[-2] = a;
    c->stk[-1] = b;
}

PRIM("DEPTH", p_depth, "( -- n ) Stack depth", 0) { PUSH((cell)(c->stk - c->stk_base)); }

/* Return stack */
PRIM(">R", p_tor, "( x -- ) ( R: -- x ) Move to return stack", 0) {
    NEED(1);
    RPUSH((word **)POP());
}
PRIM("R>", p_fromr, "( -- x ) ( R: x -- ) Move from return stack", 0) {
    if (c->rstk <= c->rstk_base) {
        c->err = ERR_RSTACK_UNDER;
        return;
    }
    PUSH((cell)RPOP());
}
PRIM("R@", p_rat, "( -- x ) Copy top of return stack", 0) {
    if (c->rstk <= c->rstk_base) {
        c->err = ERR_RSTACK_UNDER;
        return;
    }
    PUSH((cell)c->rstk[-1]);
}

/* Arithmetic & Logic */
PRIM("+", p_add, "( a b -- a+b ) Add", 0) {
    NEED(2);
    cell b = POP();
    TOP() += b;
}
PRIM("-", p_sub, "( a b -- a-b ) Subtract", 0) {
    NEED(2);
    cell b = POP();
    TOP() -= b;
}
PRIM("*", p_mul, "( a b -- a*b ) Multiply", 0) {
    NEED(2);
    cell b = POP();
    TOP() *= b;
}
PRIM("/", p_div, "( a b -- a/b ) Divide", 0) {
    NEED(2);
    cell b = POP();
    if (!b) {
        c->err = ERR_DIV_ZERO;
        return;
    }
    TOP() /= b;
}
PRIM("MOD", p_mod, "( a b -- a%b ) Remainder", 0) {
    NEED(2);
    cell b = POP();
    if (!b) {
        c->err = ERR_DIV_ZERO;
        return;
    }
    TOP() %= b;
}
PRIM("/MOD", p_dmod, "( a b -- rem quot ) Divide with remainder", 0) {
    NEED(2);
    cell b = POP();
    if (!b) {
        c->err = ERR_DIV_ZERO;
        return;
    }
    cell a = TOP();
    TOP()  = a % b;
    PUSH(a / b);
}
PRIM("1+", p_1add, "( a -- a+1 ) Increment", 0) {
    NEED(1);
    TOP() += 1;
}
PRIM("1-", p_1sub, "( a -- a-1 ) Decrement", 0) {
    NEED(1);
    TOP() -= 1;
}
PRIM("2*", p_2mul, "( a -- a*2 ) Multiply by 2", 0) {
    NEED(1);
    TOP() <<= 1;
}
PRIM("2/", p_2div, "( a -- a/2 ) Divide by 2", 0) {
    NEED(1);
    TOP() >>= 1;
}
PRIM("2+", p_2add, "( a -- a+2 ) Add 2", 0) {
    NEED(1);
    TOP() += 2;
}
PRIM("2-", p_2sub, "( a -- a-2 ) Subtract 2", 0) {
    NEED(1);
    TOP() -= 2;
}
PRIM("SHIFT", p_shift, "( a n -- a<<n|a>>-n ) Signed shift", 0) {
    NEED(2);
    cell n = POP();
    TOP()  = (n >= 0) ? (cell)((ucell)TOP() << n) : (cell)((ucell)TOP() >> (-n));
}
PRIM("0<>", p_zneq, "( a -- flag ) Not equal to zero", 0) {
    NEED(1);
    TOP() = BOOL(TOP() != 0);
}
PRIM("NOT", p_not, "( a -- !a ) Logical NOT", 0) {
    NEED(1);
    TOP() = BOOL(TOP() == 0);
}

PRIM("NEGATE", p_neg, "( a -- -a ) Negate", 0) {
    NEED(1);
    TOP() = -TOP();
}
PRIM("ABS", p_abs, "( a -- |a| ) Absolute value", 0) {
    NEED(1);
    if (TOP() < 0) TOP() = -TOP();
}
PRIM("MIN", p_min, "( a b -- min ) Minimum", 0) {
    NEED(2);
    cell b = POP();
    if (b < TOP()) TOP() = b;
}
PRIM("MAX", p_max, "( a b -- max ) Maximum", 0) {
    NEED(2);
    cell b = POP();
    if (b > TOP()) TOP() = b;
}
PRIM("AND", p_and, "( a b -- a&b ) Bitwise AND", 0) {
    NEED(2);
    cell b = POP();
    TOP() &= b;
}
PRIM("OR", p_or, "( a b -- a|b ) Bitwise OR", 0) {
    NEED(2);
    cell b = POP();
    TOP() |= b;
}
PRIM("XOR", p_xor, "( a b -- a^b ) Bitwise XOR", 0) {
    NEED(2);
    cell b = POP();
    TOP() ^= b;
}
PRIM("INVERT", p_inv, "( a -- ~a ) Bitwise NOT", 0) {
    NEED(1);
    TOP() = ~TOP();
}
PRIM("LSHIFT", p_lsh, "( a n -- a<<n ) Left shift", 0) {
    NEED(2);
    cell b = POP();
    TOP()  = (cell)((ucell)TOP() << b);
}
PRIM("RSHIFT", p_rsh, "( a n -- a>>n ) Right shift", 0) {
    NEED(2);
    cell b = POP();
    TOP()  = (cell)((ucell)TOP() >> b);
}

/* Comparisons */
PRIM("=", p_eq, "( a b -- flag ) Equal", 0) {
    NEED(2);
    cell b = POP();
    TOP()  = BOOL(TOP() == b);
}
PRIM("<>", p_neq, "( a b -- flag ) Not equal", 0) {
    NEED(2);
    cell b = POP();
    TOP()  = BOOL(TOP() != b);
}
PRIM("<", p_lt, "( a b -- flag ) Less than", 0) {
    NEED(2);
    cell b = POP();
    TOP()  = BOOL(TOP() < b);
}
PRIM(">", p_gt, "( a b -- flag ) Greater than", 0) {
    NEED(2);
    cell b = POP();
    TOP()  = BOOL((TOP() > b));
}
PRIM("<=", p_le, "( a b -- flag ) Less or equal", 0) {
    NEED(2);
    cell b = POP();
    TOP()  = BOOL(TOP() <= b);
}
PRIM(">=", p_ge, "( a b -- flag ) Greater or equal", 0) {
    NEED(2);
    cell b = POP();
    TOP()  = BOOL(TOP() >= b);
}
PRIM("0=", p_zeq, "( a -- flag ) Equal to zero", 0) {
    NEED(1);
    TOP() = BOOL(TOP() == 0);
}
PRIM("0<", p_zlt, "( a -- flag ) Less than zero", 0) {
    NEED(1);
    TOP() = BOOL(TOP() < 0);
}
PRIM("0>", p_zgt, "( a -- flag ) Greater than zero", 0) {
    NEED(1);
    TOP() = BOOL((TOP() > 0));
}

/* Memory */
PRIM("@", p_fetch, "( addr -- x ) Fetch cell", 0) {
    NEED(1);
    TOP() = *(cell *)TOP();
}
PRIM("!", p_store, "( x addr -- ) Store cell", 0) {
    NEED(2);
    cell *p = (cell *)POP();
    *p      = POP();
}
PRIM("+!", p_pstor, "( x addr -- ) Add x to cell at addr", 0) {
    NEED(2);
    cell *p = (cell *)POP();
    *p += POP();
}
PRIM("C@", p_cfetc, "( addr -- c ) Fetch byte", 0) {
    NEED(1);
    TOP() = (cell)(*(unsigned char *)TOP());
}
PRIM("C!", p_cstor, "( c addr -- ) Store byte", 0) {
    NEED(2);
    unsigned char *p = (unsigned char *)POP();
    *p               = (unsigned char)POP();
}
PRIM("2@", p_2fetch, "( addr -- x2 x1 ) Fetch two cells", 0) {
    NEED(1);
    cell *p = (cell *)POP();
    PUSH(p[1]);
    PUSH(p[0]);
}
PRIM("2!", p_2store, "( x2 x1 addr -- ) Store two cells", 0) {
    NEED(3);
    cell *p = (cell *)POP();
    p[0]    = POP();
    p[1]    = POP();
}
PRIM("C,", p_ccomma, "( c -- ) Compile byte onto heap", 0) {
    NEED(1);
    *(unsigned char *)c->hp = (unsigned char)POP();
    c->hp                   = (cell *)((unsigned char *)c->hp + 1);
}
PRIM("HERE", p_here, "( -- addr ) Dictionary heap pointer", 0) { PUSH((cell)c->hp); }
PRIM("ALLOT", p_allot, "( n -- ) Allocate n bytes on heap", 0) {
    NEED(1);
    cell n = POP();
    c->hp += (n + (cell)sizeof(cell) - 1) / (cell)sizeof(cell);
}
PRIM(",", p_comma, "( x -- ) Compile cell onto heap", 0) {
    NEED(1);
    comma(c, POP());
}

/* Defining & Compiling */
PRIM(":", p_colon, "( \"name\" -- ) Begin colon definition", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = alloc_word(c, c->tok, shm_docol, NULL, F_HIDDEN);
    if (!w) return;
    link_word(c->current, w);
    c->state = 1;
}

PRIM(":NONAME", p_noname, "( -- xt ) Begin anonymous colon definition", 0) {
    word *w = alloc_word(c, NULL, shm_docol, NULL, 0);
    if (!w) return;
    PUSH((cell)w);
    c->state = 1;
}

PRIM(";", p_semi, "( -- ) End colon definition", F_IMM) {
    if (!c->state) {
        c->err = ERR_COMPILE_ONLY;
        return;
    }
    comma(c, 0); /* NULL terminator for p_docol */
    if (c->current->head) c->current->head->flags &= ~F_HIDDEN;
    c->state = 0;
}

PRIM("IMMEDIATE", p_imm, "( -- ) Mark last word immediate", 0) {
    if (c->current->head) c->current->head->flags |= F_IMM;
}

PRIM("CREATE", p_create, "( \"name\" -- ) Create dictionary entry", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = alloc_word(c, c->tok, p_dodoes, NULL, 0);
    if (!w) return;
    link_word(c->current, w);
    comma(c, 0); /* DOES> pointer slot */
}

PRIM("VARIABLE", p_var_def, "( \"name\" -- ) Define a variable", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = alloc_word(c, c->tok, p_var, NULL, 0);
    if (!w) return;
    link_word(c->current, w);
    comma(c, 0);
}

PRIM("CONSTANT", p_const_def, "( x \"name\" -- ) Define a constant", 0) {
    NEED(1);
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = alloc_word(c, c->tok, p_const, NULL, 0);
    if (!w) return;
    link_word(c->current, w);
    comma(c, POP());
}

PRIM("'", p_tick, "( \"name\" -- xt ) Execution token of next word", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = shm_find(c, c->tok);
    if (!w) {
        c->err = ERR_UNDEF;
        return;
    }
    PUSH((cell)w);
}

PRIM("[']", p_btick, "( \"name\" -- xt ) Compile execution token", F_IMM) {
    if (!c->state) {
        c->err = ERR_COMPILE_ONLY;
        return;
    }
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = shm_find(c, c->tok);
    if (!w) {
        c->err = ERR_UNDEF;
        return;
    }
    static word w_lit = {NULL, "(LIT)", NULL, p_lit, NULL, 0};
    comma(c, (cell)&w_lit);
    comma(c, (cell)w);
}

PRIM("2VARIABLE", p_2var_def, "( \"name\" -- ) Define a 2-cell variable", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = alloc_word(c, c->tok, p_var, NULL, 0);
    if (!w) return;
    link_word(c->current, w);
    comma(c, 0);
    comma(c, 0);
}

static void p_2const(shm_ctx *c) {
    cell *b = body(c->cur);
    PUSH(b[1]);
    PUSH(b[0]);
}

PRIM("2CONSTANT", p_2const_def, "( x2 x1 \"name\" -- ) Define a 2-cell constant", 0) {
    NEED(2);
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = alloc_word(c, c->tok, p_2const, NULL, 0);
    if (!w) return;
    link_word(c->current, w);
    comma(c, POP());
    comma(c, POP());
}

static void p_does_rt(shm_ctx *c) {
    if (c->current && c->current->head) {
        *body(c->current->head) = (cell)(c->ip);
    }
    static word *end_ip = NULL;
    c->ip               = &end_ip;
}

PRIM("DOES>", p_does, "( -- ) Set runtime action for CREATEd word", F_IMM) {
    if (!c->state) {
        c->err = ERR_COMPILE_ONLY;
        return;
    }
    static word w_does = {NULL, "(DOES>)", NULL, p_does_rt, NULL, 0};
    comma(c, (cell)&w_does);
}

PRIM(">BODY", p_tobody, "( xt -- addr ) Data field address of word", 0) {
    NEED(1);
    word *w = (word *)POP();
    PUSH((cell)(body(w) + (w->code == p_dodoes ? 1 : 0)));
}
PRIM(">NAME", p_toname, "( xt -- cstr ) Name of word", 0) {
    NEED(1);
    TOP() = (cell)((word *)TOP())->name;
}
PRIM(">DOC", p_todoc, "( xt -- cstr ) Docstring of word", 0) {
    NEED(1);
    TOP() = (cell)((word *)TOP())->doc;
}
PRIM(">LINK", p_tolink, "( xt -- next ) Next word in vocab", 0) {
    NEED(1);
    TOP() = (cell)((word *)TOP())->next;
}
PRIM(">FLAGS", p_toflags, "( xt -- addr ) Flags byte addr", 0) {
    NEED(1);
    TOP() = (cell) & ((word *)TOP())->flags;
}
PRIM("LATEST", p_latest, "( -- xt ) Head word of top search-order vocab", 0) {
    PUSH(c->order_len > 0 ? (cell)c->order[0]->head : 0);
}

PRIM("FIND", p_find, "( cstr -- xt 1 | xt -1 | cstr 0 ) Find word", 0) {
    NEED(1);
    const char *s = (const char *)TOP();
    word       *w = shm_find(c, s);
    if (w) {
        TOP() = (cell)w;
        PUSH((w->flags & F_IMM) ? 1 : -1);
    } else {
        PUSH(0);
    }
}

PRIM("FORGET", p_forget, "( -- ) Forget word and all newer words in current vocab", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = shm_find(c, c->tok);
    if (!w) {
        c->err = ERR_UNDEF;
        return;
    }
    if (c->current) {
        word **pp = &c->current->head;
        while (*pp && *pp != w)
            pp = &(*pp)->next;
        if (*pp == w) *pp = w->next;
    }
}

PRIM("[", p_lbrack, "( -- ) Enter interpret state", F_IMM) { c->state = 0; }
PRIM("]", p_rbrack, "( -- ) Enter compile state", 0) { c->state = 1; }
PRIM("STATE", p_state, "( -- addr ) Compilation state variable", 0) { PUSH((cell)&c->state); }

PRIM("LITERAL", p_literal, "( x -- ) Compile literal", F_IMM) {
    NEED(1);
    if (!c->state) {
        c->err = ERR_COMPILE_ONLY;
        return;
    }
    static word w_lit = {NULL, "(LIT)", NULL, p_lit, NULL, 0};
    comma(c, (cell)&w_lit);
    comma(c, POP());
}

PRIM("COMPILE", p_compile, "( \"name\" -- ) Compile next word at runtime", F_IMM) {
    if (!c->state) {
        c->err = ERR_COMPILE_ONLY;
        return;
    }
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = shm_find(c, c->tok);
    if (!w) {
        c->err = ERR_UNDEF;
        return;
    }
    comma(c, (cell)w);
}

PRIM("[COMPILE]", p_bcompile, "( \"name\" -- ) Compile immediate word", F_IMM) { p_compile(c); }

PRIM("EXECUTE", p_exec, "( xt -- ) Execute token", 0) {
    NEED(1);
    word *w = (word *)POP();
    if (w) exec_word(c, w);
}

/* Control flow */
static word w_branch  = {NULL, "(BRANCH)", NULL, p_branch, NULL, 0};
static word w_zbranch = {NULL, "(0BRANCH)", NULL, p_zbranch, NULL, 0};

PRIM("IF", p_if, "( flag -- ) Conditional branch", F_IMM) {
    comma(c, (cell)&w_zbranch);
    PUSH((cell)c->hp);
    comma(c, 0);
}

PRIM("ELSE", p_else, "( -- ) Alternate branch", F_IMM) {
    NEED(1);
    cell *orig = (cell *)POP();
    comma(c, (cell)&w_branch);
    PUSH((cell)c->hp);
    comma(c, 0);
    *orig = (cell)(c->hp - orig);
}

PRIM("THEN", p_then, "( -- ) End IF", F_IMM) {
    NEED(1);
    cell *orig = (cell *)POP();
    *orig      = (cell)(c->hp - orig);
}

PRIM("BEGIN", p_begin, "( -- ) Begin loop", F_IMM) { PUSH((cell)c->hp); }

PRIM("UNTIL", p_until, "( flag -- ) Loop until true", F_IMM) {
    NEED(1);
    cell *dest = (cell *)POP();
    comma(c, (cell)&w_zbranch);
    comma(c, (cell)(dest - c->hp));
}

PRIM("AGAIN", p_again, "( -- ) Infinite loop", F_IMM) {
    NEED(1);
    cell *dest = (cell *)POP();
    comma(c, (cell)&w_branch);
    comma(c, (cell)(dest - c->hp));
}

PRIM("WHILE", p_while, "( flag -- ) Loop while true", F_IMM) {
    p_if(c);
    p_swap(c);
}

PRIM("REPEAT", p_repeat, "( -- ) End BEGIN/WHILE", F_IMM) {
    p_again(c);
    p_then(c);
}

/* DO / LOOP */
static void p_xdo(shm_ctx *c) {
    NEED(2);
    cell start = POP();
    cell limit = POP();
    RPUSH((word **)limit);
    RPUSH((word **)start);
}

static void p_xqdo(shm_ctx *c) {
    NEED(2);
    cell start = POP();
    cell limit = POP();
    if (start == limit) {
        cell off = (cell)(*(c->ip));
        c->ip += off;
    } else {
        c->ip++;
        RPUSH((word **)limit);
        RPUSH((word **)start);
    }
}

static void p_xloop(shm_ctx *c) {
    cell idx   = (cell)RPOP() + 1;
    cell limit = (cell)c->rstk[-1];
    if (idx < limit) {
        RPUSH((word **)idx);
        cell off = (cell)(*(c->ip));
        c->ip += off;
    } else {
        RPOP(); /* drop limit */
        c->ip++;
    }
}

static void p_xploop(shm_ctx *c) {
    NEED(1);
    cell step  = POP();
    cell old   = (cell)RPOP();
    cell idx   = old + step;
    cell limit = (cell)c->rstk[-1];
    int  done  = (step >= 0) ? (old < limit && idx >= limit) || (idx >= limit && old >= limit)
                             : (old >= limit && idx < limit);
    if (!done) {
        RPUSH((word **)idx);
        cell off = (cell)(*(c->ip));
        c->ip += off;
    } else {
        RPOP();
        c->ip++;
    }
}

static word w_xdo    = {NULL, "(XDO)", NULL, p_xdo, NULL, 0};
static word w_xqdo   = {NULL, "(X?DO)", NULL, p_xqdo, NULL, 0};
static word w_xloop  = {NULL, "(XLOOP)", NULL, p_xloop, NULL, 0};
static word w_xploop = {NULL, "(+XLOOP)", NULL, p_xploop, NULL, 0};

PRIM("DO", p_do, "( limit start -- ) Begin counted loop", F_IMM) {
    comma(c, (cell)&w_xdo);
    PUSH((cell)c->hp);
}

PRIM("?DO", p_qdo, "( limit start -- ) Begin counted loop if limit != start", F_IMM) {
    comma(c, (cell)&w_xqdo);
    PUSH((cell)c->hp);
    comma(c, 0);
}

PRIM("LOOP", p_loop, "( -- ) End DO/LOOP", F_IMM) {
    NEED(1);
    cell *dest = (cell *)POP();
    comma(c, (cell)&w_xloop);
    comma(c, (cell)(dest - c->hp));
}

PRIM("+LOOP", p_ploop, "( n -- ) End DO/+LOOP with step n", F_IMM) {
    NEED(1);
    cell *dest = (cell *)POP();
    comma(c, (cell)&w_xploop);
    comma(c, (cell)(dest - c->hp));
}

PRIM("I", p_i, "( -- n ) Innermost loop index", 0) {
    if (c->rstk <= c->rstk_base) {
        c->err = ERR_RSTACK_UNDER;
        return;
    }
    PUSH((cell)c->rstk[-1]);
}

PRIM("J", p_j, "( -- n ) Outer loop index", 0) {
    if ((size_t)(c->rstk - c->rstk_base) < 3) {
        c->err = ERR_RSTACK_UNDER;
        return;
    }
    PUSH((cell)c->rstk[-3]);
}

PRIM("LEAVE", p_leave, "( -- ) Exit DO loop immediately", 0) {
    if ((size_t)(c->rstk - c->rstk_base) < 2) {
        c->err = ERR_RSTACK_UNDER;
        return;
    }
    c->rstk[-1] = c->rstk[-2];
}

PRIM("ABORT", p_abort, "( ... -- ) Clear stack and abort", 0) {
    c->stk   = c->stk_base;
    c->rstk  = c->rstk_base;
    c->state = 0;
    c->err   = ERR_SYNTAX;
}

static void p_abortq_rt(shm_ctx *c) {
    const char *s = (const char *)(*(c->ip++));
    NEED(1);
    if (POP()) {
        fprintf(c->out, "%s\n", s);
        p_abort(c);
    }
}

PRIM("ABORT\"", p_abortq, "( flag \"ccc<quote>\" -- ) Abort with message if flag is true", F_IMM) {
    const char *s        = shm_scan(c, '"');
    static word w_abortq = {NULL, "(ABORT\")", NULL, p_abortq_rt, NULL, 0};
    comma(c, (cell)&w_abortq);
    comma(c, (cell)xstrdup(s));
}

PRIM("QUIT", p_quit, "( -- ) Reset return stack and interpret state", 0) {
    c->rstk  = c->rstk_base;
    c->state = 0;
    c->err   = OK;
}

/* Comments */
PRIM("(", p_paren, "( \"ccc<paren>\" -- ) Inline comment", F_IMM) { scan_until(c, ')'); }
PRIM("\\", p_backslash, "( \"ccc<eol>\" -- ) Line comment", F_IMM) {
    while (*c->in && *c->in != '\n')
        c->in++;
}

/* Vocabularies */
static void p_vocab_exec(shm_ctx *c) {
    if (c->order_len > 0) c->order[0] = (vocab *)(*body(c->cur));
}

PRIM("VOCABULARY", p_vocab, "( \"name\" -- ) Create a new vocabulary", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    vocab *v = shm_vocab(c, c->tok);
    (void)v;
}

PRIM("DEFINITIONS", p_defs, "( -- ) Set current vocab to top of search order", 0) {
    if (c->order_len > 0) c->current = c->order[0];
}

PRIM("ONLY", p_only, "( -- ) Reset search order to FORTH", 0) {
    c->order_len = 1;
    c->order[0]  = c->vocabs; /* FORTH root */
}

PRIM("ALSO", p_also, "( -- ) Duplicate top of search order", 0) {
    if (c->order_len > 0 && c->order_len < 16) {
        memmove(&c->order[1], &c->order[0], (size_t)c->order_len * sizeof(vocab *));
        c->order_len++;
    }
}

PRIM("PREVIOUS", p_prev, "( -- ) Drop top of search order", 0) {
    if (c->order_len > 1) {
        memmove(&c->order[0], &c->order[1], (size_t)(c->order_len - 1) * sizeof(vocab *));
        c->order_len--;
    }
}

PRIM("ORDER", p_order, "( -- ) Print vocabulary search order", 0) {
    fprintf(c->out, "Order: ");
    for (int i = 0; i < c->order_len; i++)
        fprintf(c->out, "%s ", c->order[i]->name);
    fprintf(c->out, "| Current: %s\n", c->current ? c->current->name : "(none)");
}

/* Documentation */
PRIM("DOC\"", p_docq, "( \"ccc<quote>\" -- ) Attach docstring to last word", F_IMM) {
    const char *s = scan_until(c, '"');
    if (c->current && c->current->head) {
        c->current->head->doc = xstrdup(s);
    }
}

PRIM("HELP", p_help, "( \"name\" -- ) Show docstring for next word", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    word *w = shm_find(c, c->tok);
    if (!w) {
        fprintf(c->out, "%s: not found\n", c->tok);
        return;
    }
    fprintf(c->out, "%s: %s\n", w->name, w->doc ? w->doc : "(no documentation)");
}

PRIM("WORDS", p_words, "( -- ) List words in search order", 0) {
    for (int i = 0; i < c->order_len; i++) {
        fprintf(c->out, "[%s] ", c->order[i]->name);
        for (word *w = c->order[i]->head; w; w = w->next) {
            if (!(w->flags & F_HIDDEN)) fprintf(c->out, "%s ", w->name);
        }
        fputc('\n', c->out);
    }
}

PRIM("TRACE", p_trace, "( flag -- ) Enable/disable execution trace", 0) {
    NEED(1);
    c->trace = (int)POP();
}

PRIM("WALKBACK", p_walkback, "( flag -- ) Enable/disable error walkback", 0) {
    NEED(1);
    c->walkback = (int)POP();
}

/* System */
PRIM("BASE", p_base, "( -- addr ) Number base variable", 0) { PUSH((cell)&c->base); }
PRIM("HEX", p_hex, "( -- ) Set base to 16", 0) { c->base = 16; }
PRIM("DECIMAL", p_dec, "( -- ) Set base to 10", 0) { c->base = 10; }
PRIM("EVALUATE", p_eval, "( cstr -- ) Evaluate C string", 0) {
    NEED(1);
    const char *s = (const char *)POP();
    shm_eval(c, s);
}
PRIM("PARSE-NAME", p_parse_name, "( -- cstr | 0 ) Parse next whitespace-delimited token", 0) {
    if (!shm_next_tok(c)) {
        PUSH(0);
        return;
    }
    char *buf = c->strbuf[c->str_idx++ % c->cfg.str_cnt];
    strncpy(buf, c->tok, c->cfg.str_len - 1);
    buf[c->cfg.str_len - 1] = '\0';
    PUSH((cell)buf);
}
PRIM("PARSE", p_parse, "( char -- cstr ) Scan input up to delimiter char", 0) {
    NEED(1);
    char delim = (char)POP();
    PUSH((cell)shm_scan(c, delim));
}
PRIM("CHAR", p_char, "( \"name\" -- c ) Push ASCII code of first char of next token", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    PUSH((cell)(unsigned char)c->tok[0]);
}
PRIM("[CHAR]", p_bchar, "( \"name\" -- ) Compile ASCII code of first char of next token", F_IMM) {
    if (!c->state) {
        c->err = ERR_COMPILE_ONLY;
        return;
    }
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    static word w_lit = {NULL, "(LIT)", NULL, p_lit, NULL, 0};
    comma(c, (cell)&w_lit);
    comma(c, (cell)(unsigned char)c->tok[0]);
}
PRIM(">IN", p_to_in, "( -- addr ) Address of input stream pointer", 0) {
    PUSH((cell)&c->in);
}
PRIM("BYE", p_bye, "( -- ) Exit shmorth", 0) {
    (void)c;
    exit(0);
}

/* ---- Public API ---- */

shm_ctx *shm_new(const shm_cfg *cfg) {
    shm_ctx *c = calloc(1, sizeof(shm_ctx));
    if (!c) return NULL;

    c->cfg.stk_len  = (cfg && cfg->stk_len) ? cfg->stk_len : 1024;
    c->cfg.rstk_len = (cfg && cfg->rstk_len) ? cfg->rstk_len : 1024;
    c->cfg.heap_len = (cfg && cfg->heap_len) ? cfg->heap_len : 65536;
    c->cfg.str_len  = (cfg && cfg->str_len) ? cfg->str_len : 256;
    c->cfg.str_cnt  = (cfg && cfg->str_cnt) ? cfg->str_cnt : 8;

    c->stk_base     = malloc(c->cfg.stk_len * sizeof(cell));
    c->stk          = c->stk_base;
    c->stk_top      = c->stk_base + c->cfg.stk_len;

    c->rstk_base    = malloc(c->cfg.rstk_len * sizeof(word **));
    c->rstk         = c->rstk_base;
    c->rstk_top     = c->rstk_base + c->cfg.rstk_len;

    c->heap_base    = malloc(c->cfg.heap_len * sizeof(cell));
    c->hp           = c->heap_base;
    c->heap_top     = c->heap_base + c->cfg.heap_len;

    c->strbuf       = malloc(c->cfg.str_cnt * sizeof(char *));
    for (size_t i = 0; i < c->cfg.str_cnt; i++) {
        c->strbuf[i] = malloc(c->cfg.str_len);
    }

    c->base      = 10;
    c->out       = stdout;

    vocab *forth = shm_vocab(c, "FORTH");
    c->current   = forth;
    c->order[0]  = forth;
    c->order_len = 1;

    SHM_SEC_BOUNDS(shm_core, core_start, core_end);
    shm_reg_range(c, forth, core_start, core_end);
    return c;
}

void shm_free(shm_ctx *c) {
    if (!c) return;
    free(c->stk_base);
    free(c->rstk_base);
    free(c->heap_base);
    for (size_t i = 0; i < c->cfg.str_cnt; i++)
        free(c->strbuf[i]);
    free(c->strbuf);
    free(c);
}

vocab *shm_vocab(shm_ctx *c, const char *name) {
    for (vocab *v = c->vocabs; v; v = v->next) {
        if (ieq(v->name, name)) return v;
    }
    vocab *v = calloc(1, sizeof(vocab));
    v->name  = xstrdup(name);
    /* Append so FORTH stays root at c->vocabs */
    if (!c->vocabs) {
        c->vocabs = v;
    } else {
        vocab *tail = c->vocabs;
        while (tail->next)
            tail = tail->next;
        tail->next = v;
    }
    if (c->current && !ieq(name, "FORTH")) {
        word *w = alloc_word(c, name, p_vocab_exec, NULL, 0);
        if (w) {
            link_word(c->current, w);
            comma(c, (cell)v);
        }
    }
    return v;
}

static cell *resolve_body(shm_ctx *c, const cell *raw) {
    if (!raw) return NULL;
    const char *const *sp  = (const char *const *)raw;
    cell              *dst = c->hp;
    while (*sp) {
        const char *name = *(sp++);
        if (strcmp(name, "(LIT)") == 0) {
            static word w_lit = {NULL, "(LIT)", NULL, p_lit, NULL, 0};
            comma(c, (cell)&w_lit);
            comma(c, (cell)(*(sp++)));
        } else if (strcmp(name, "(BRANCH)") == 0) {
            comma(c, (cell)&w_branch);
            comma(c, (cell)(*(sp++)));
        } else if (strcmp(name, "(0BRANCH)") == 0) {
            comma(c, (cell)&w_zbranch);
            comma(c, (cell)(*(sp++)));
        } else if (strcmp(name, "(XDO)") == 0) {
            comma(c, (cell)&w_xdo);
        } else if (strcmp(name, "(X?DO)") == 0) {
            comma(c, (cell)&w_xqdo);
            comma(c, (cell)(*(sp++)));
        } else if (strcmp(name, "(XLOOP)") == 0) {
            comma(c, (cell)&w_xloop);
            comma(c, (cell)(*(sp++)));
        } else if (strcmp(name, "(+XLOOP)") == 0) {
            comma(c, (cell)&w_xploop);
            comma(c, (cell)(*(sp++)));
        } else if (strcmp(name, "(ABORT\")") == 0) {
            static word w_abortq = {NULL, "(ABORT\")", NULL, p_abortq_rt, NULL, 0};
            comma(c, (cell)&w_abortq);
            comma(c, (cell)(*(sp++)));
        } else {
            word *op = shm_find(c, name);
            comma(c, (cell)op);
        }
    }
    comma(c, 0);
    return dst;
}

void shm_reg_range(shm_ctx *c, vocab *v, const word *start, const word *end) {
    if (!v) v = c->current;
    word *first = NULL;
    for (const word *t = start; t < end; t++) {
        word *w = alloc_word(c, t->name, t->code, t->doc, t->flags & ~F_COMPILED);
        if (!w) return;
        w->body = (t->flags & F_COMPILED) ? NULL : t->body;
        link_word(v, w);
        if (!first) first = w;
    }
    /* Second pass: resolve compiled bodies now that all words in range are linked */
    vocab *saved = c->order[0];
    int    had   = c->order_len;
    if (had > 0) {
        c->order[0] = v;
        if (had < 16) {
            memmove(&c->order[1], &c->order[0], (size_t)had * sizeof(vocab *));
            c->order_len++;
            c->order[1] = saved;
        }
    }
    const word *t = start;
    for (word *w = v->head; t < end && w; t++) {
        /* Find matching linked word */
        word *mw = v->head;
        while (mw && mw->name != t->name && strcmp(mw->name, t->name) != 0)
            mw = mw->next;
        if (mw && (t->flags & F_COMPILED) && t->body) {
            mw->body = resolve_body(c, t->body);
        }
    }
    if (had > 0 && c->order_len > had) {
        memmove(&c->order[0], &c->order[1], (size_t)had * sizeof(vocab *));
        c->order_len = had;
        c->order[0]  = saved;
    }
}

void shm_reg(shm_ctx *c, vocab *v, const word *tbl) {
    if (!v) v = c->current;
    for (size_t i = 0; tbl[i].name; i++) {
        word *w = alloc_word(c, tbl[i].name, tbl[i].code, tbl[i].doc, tbl[i].flags);
        if (!w) return;
        if (tbl[i].body) w->body = tbl[i].body;
        link_word(v, w);
    }
}

word *shm_find(shm_ctx *c, const char *name) {
    for (int i = 0; i < c->order_len; i++) {
        for (word *w = c->order[i]->head; w; w = w->next) {
            if (!(w->flags & F_HIDDEN) && ieq(w->name, name)) return w;
        }
    }
    return NULL;
}

int shm_eval(shm_ctx *c, const char *src) {
    const char *prev_in = c->in;
    c->in               = src;
    c->err              = OK;
    c->err_line         = 0;
    c->wb_len           = 0;

    static word w_lit   = {NULL, "(LIT)", NULL, p_lit, NULL, 0};

    while (!c->err && shm_next_tok(c)) {
        word *w = shm_find(c, c->tok);
        if (w) {
            if (c->state && !(w->flags & F_IMM)) {
                comma(c, (cell)w);
            } else {
                exec_word(c, w);
            }
        } else {
            cell num = 0;
            if (parse_num(c, c->tok, &num)) {
                if (c->state) {
                    comma(c, (cell)&w_lit);
                    comma(c, num);
                } else {
                    if (c->stk >= c->stk_top) {
                        c->err = ERR_STACK_OVER;
                        break;
                    }
                    *(c->stk++) = num;
                }
            } else {
                fprintf(stderr, "Undefined word: %s\n", c->tok);
                c->err = ERR_UNDEF;
            }
        }
    }

    if (c->err && c->err_line == 0 && src && c->in >= src) {
        int line = 1;
        for (const char *p = src; p < c->in && *p; p++) {
            if (*p == '\n') line++;
        }
        c->err_line = line;
    }

    if (c->err && c->walkback && c->wb_len > 0) {
        fprintf(stderr, "Walkback:\n");
        for (int i = c->wb_len - 1; i >= 0; i--) {
            fprintf(stderr, "  %s\n", c->wb[i]->name ? c->wb[i]->name : "(anon)");
        }
        c->wb_len = 0;
    }

    c->in = prev_in;
    return c->err;
}

int shm_load(shm_ctx *c, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        c->err = ERR_FILE;
        return ERR_FILE;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)sz + 1);
    if (!buf) {
        fclose(f);
        return ERR_HEAP_OVER;
    }
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n]   = '\0';
    fclose(f);
    int rc = shm_eval(c, buf);
    free(buf);
    return rc;
}

void shm_push(shm_ctx *c, cell v) { PUSH(v); }
cell shm_pop(shm_ctx *c) { return POP(); }
void shm_push_real(shm_ctx *c, real v) { FPUSH(v); }
real shm_pop_real(shm_ctx *c) { return FPOP(); }
