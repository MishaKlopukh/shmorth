# Extending & Embedding Shmorth

Shmorth is designed to be easy to embed in C programs, extend with new C or Shmorth modules, and wrap from other languages via FFI.

## Public C API (`src/shmorth.h`)

### Lifecycle & Evaluation

```c
shm_ctx *shm_new(const shm_cfg *cfg);
```
Creates and initializes a new VM context with `FORTH` as its root vocabulary and all `shm_core` words registered. Pass `NULL` for default sizes (`1024` data stack, `1024` return stack, `65536` heap cells, `8 x 256` temp string buffers).

```c
void shm_free(shm_ctx *c);
```
Frees all VM buffers and the `shm_ctx`.

```c
int shm_eval(shm_ctx *c, const char *src);
```
Evaluates a NUL-terminated string of Shmorth source code. Returns `OK` (`0`) on success or an `ERR_*` code on failure.

```c
int shm_load(shm_ctx *c, const char *path);
```
Reads a file from disk and evaluates it with `shm_eval`. Returns `ERR_FILE` if the file cannot be opened.

### Data Stack Access

```c
void shm_push(shm_ctx *c, cell v);
cell shm_pop(shm_ctx *c);
void shm_push_real(shm_ctx *c, real v);
real shm_pop_real(shm_ctx *c);
```

### Vocabularies & Word Registration

```c
vocab *shm_vocab(shm_ctx *c, const char *name);
```
Looks up an existing vocabulary by case-insensitive name, or creates and appends a new one to `c->vocabs`.

```c
void shm_reg(shm_ctx *c, vocab *v, const word *tbl);
```
Registers a `WORD_END`-terminated array of `word` entries into `v` (or `c->current` if `v == NULL`).

```c
void shm_reg_range(shm_ctx *c, vocab *v, const word *start, const word *end);
```
Registers every `word` in the contiguous range `[start, end)` into `v` (or `c->current` if `v == NULL`). Used with `SHM_SEC_BOUNDS`.

```c
word *shm_find(shm_ctx *c, const char *name);
```
Searches `c->order[0..order_len-1]` for a non-hidden word matching `name` (case-insensitive). Returns `NULL` if not found.

```c
void shm_exec(shm_ctx *c, word *w);
void shm_docol(shm_ctx *c);
```
`shm_exec` runs an execution token `w` (updating `F_USED`, `TRACE`, and `WALKBACK`). `shm_docol` is the inner interpreter entry point for colon definitions and `shmucc`-compiled threaded bodies.

### Compiler & Parser Helpers (for Modules)

```c
void        shm_comma(shm_ctx *c, cell v);
const char *shm_scan(shm_ctx *c, char delim);
int         shm_next_tok(shm_ctx *c);
```

- `shm_comma` appends one `cell` to the dictionary heap (`c->hp`).
- `shm_scan` skips a single leading space (if present), copies input up to `delim` into the next temporary string buffer, advances `c->in` past `delim`, and returns the NUL-terminated buffer.
- `shm_next_tok` reads the next whitespace-delimited token into `c->tok`, returning `1` on success or `0` at EOF.

## Primitive & Stack Macros

### Defining Words

- `#define SECTION <name>` — set the linker section name **before** `#include "shmorth.h"` (defaults to `shm_core`).
- `PRIM(name, fn, doc, flags) { ... }` — forward-declares `static void fn(shm_ctx *c)`, registers a `static const word` in `SECTION`, and starts the function body.
- `WORD(name, fn, doc, flags);` — registers a `static const word` in `SECTION` pointing to an existing function `fn` (ideal for aliases or separately defined functions).
- `WORD_ENTRY(name, fn, doc, flags)` / `WORD_END` — helpers for manual `const word[]` tables registered with `shm_reg`.
- `SHM_SEC_BOUNDS(sec, start, end)` — declares the linker section boundary pointers `[start, end)`.

### Stack Manipulation (inside `PRIM` bodies)

| Macro | Meaning |
| --- | --- |
| `NEED(n)` | Sets `ERR_STACK_UNDER` and returns if depth `< n` |
| `ROOM(n)` | Sets `ERR_STACK_OVER` and returns if free space `< n` |
| `PUSH(v)` | Bounds-checked push of `(cell)(v)` |
| `POP()` | Pop and return top `cell` (caller checks `NEED` first) |
| `TOP()` | Lvalue reference to top of stack (`c->stk[-1]`) |
| `NOS()` | Lvalue reference to second item (`c->stk[-2]`) |
| `RPUSH(v)` | Bounds-checked push onto return stack |
| `RPOP()` | Pop from return stack |
| `FPUSH(v)` | Bit-cast and push a `real` (`double`) |
| `FPOP()` | Pop and bit-cast top cell as `real` (`double`) |

> **Note:** `NEED`, `ROOM`, `PUSH`, and `RPUSH` expand to statements containing `return;`, so only use them inside `void` primitive functions (not inside functions returning `int` or `cell`).

## Writing a C Module

1. Create a file in `src/modules/`, e.g. `src/modules/mymod.c`:

```c
#define SECTION shm_mymod
#include "shmorth.h"

PRIM("TRIPLE", p_triple, "( n -- 3n ) Multiply by 3", 0) {
    NEED(1);
    TOP() *= 3;
}

/* Alias reusing the same function */
WORD("3*", p_triple, "( n -- 3n ) Alias for TRIPLE", 0);
```

2. The `Makefile` automatically picks up all `src/modules/*.c` files via `$(wildcard src/modules/*.c)`.
3. Register the section in `src/shmain.c` (or your own host program):

```c
SHM_SEC_BOUNDS(shm_mymod, mymod_start, mymod_end);
shm_reg_range(c, NULL, mymod_start, mymod_end);          /* into FORTH */
/* or into a dedicated vocabulary: */
/* vocab *v = shm_vocab(c, "MYMOD"); */
/* shm_reg_range(c, v, mymod_start, mymod_end); */
```

## Writing a Table-Based Extension (FFI-Friendly)

When wrapping Shmorth from another language (Python `ctypes`, LuaJIT FFI, Rust, Go) where linker sections aren't available, use `shm_reg` with a `WORD_ENTRY` table:

```c
static void p_add42(shm_ctx *c) {
    NEED(1);
    TOP() += 42;
}

static const word ext_words[] = {
    WORD_ENTRY("ADD42", p_add42, "( n -- n+42 ) Add 42", 0),
    WORD_END
};

void register_ext(shm_ctx *c) {
    vocab *v = shm_vocab(c, "EXT");
    shm_reg(c, v, ext_words);
}
```

## Writing a Shmorth Module (`.sth`)

Pure Shmorth modules live in `src/shmodules/` and are loaded with `INCLUDE` (provided by `fileio.c`):

```forth
\ src/shmodules/mathx.sth
VOCABULARY MATHX
ALSO MATHX DEFINITIONS

: SQUARE ( n -- n^2 ) DUP * ; DOC" ( n -- n^2 ) Square an integer"
: CUBE   ( n -- n^3 ) DUP SQUARE * ; DOC" ( n -- n^3 ) Cube an integer"

ONLY DEFINITIONS
```

Load it from Shmorth or C:

```forth
INCLUDE src/shmodules/mathx.sth
ALSO MATHX 4 CUBE . CR PREVIOUS    \ prints 64
```
