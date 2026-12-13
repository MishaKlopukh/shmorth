# Shmorth Internals

This document describes the internal architecture of the Shmorth VM in [src/shmorth.h](../src/shmorth.h) and [src/shmorth.c](../src/shmorth.c).

## Core Types

### Scalar Types

```c
typedef int64_t  cell;
typedef uint64_t ucell;
typedef double   real;
```

Every stack slot and heap entry is a 64-bit `cell`. Pointers and `double` values are cast/bit-cast into `cell` so they fit cleanly on the single data stack.

### Word Structure

```c
typedef void (*code_fn)(shm_ctx *c);

struct word {
    word       *next;   /* Next word in vocabulary linked list */
    const char *name;   /* Case-insensitive word name */
    const char *doc;    /* Optional docstring */
    code_fn     code;   /* C implementation pointer */
    cell       *body;   /* Pointer to word body (c->hp for runtime words, NULL for C prims) */
    uint8_t     flags;  /* F_IMM (1), F_HIDDEN (2), F_USED (4) */
};
```

Word flags:

| Flag | Value | Meaning |
| --- | --- | --- |
| `F_IMM` | `1` | Immediate — executes even when `c->state == 1` |
| `F_HIDDEN` | `2` | Hidden from `shm_find` and `WORDS` (used during `: ... ;`) |
| `F_USED` | `4` | Set by `exec_word` when the word executes (used by `WORDSUSED`/`WORDSUNUSED`) |

### Vocabulary Structure

```c
struct vocab {
    const char *name;
    word       *head;   /* Head of singly linked word list */
    vocab      *next;   /* Next vocabulary in c->vocabs */
};
```

`FORTH` is always the first vocabulary in `c->vocabs`, so `ONLY` can reset the search order with `c->order[0] = c->vocabs; c->order_len = 1;`.

### Machine Context (`shm_ctx`)

All VM state lives inside a heap-allocated `shm_ctx` struct—there is no mutable global state in the VM, making it safe to run multiple independent instances concurrently.

Key fields:

- **Stacks**: `stk_base`, `stk`, `stk_top` (data stack); `rstk_base`, `rstk`, `rstk_top` (return stack).
- **Heap**: `heap_base`, `hp`, `heap_top` (holds dictionary headers and compiled code/data).
- **Vocabularies**: `vocabs` (all registered), `current` (compilation target), `order[16]` and `order_len` (lookup stack).
- **String ring buffer**: `strbuf` (`str_cnt` buffers of `str_len` bytes) used by `shm_scan` for transient strings such as comments and interpreted literals.
- **Execution & parser state**: `ip`, `cur`, `base`, `state`, `trace`, `walkback`, `wb[64]`, `wb_len`, `err`, `tok[128]`, `in`, `out`.

## Default Configuration (`shm_cfg`)

Passing `NULL` to `shm_new(NULL)` uses these defaults:

| Field | Default | Meaning |
| --- | --- | --- |
| `stk_len` | `1024` | Data stack size in cells |
| `rstk_len` | `1024` | Return stack size in cells |
| `heap_len` | `65536` | Heap size in cells (512 KiB on 64-bit) |
| `str_len` | `256` | Size of each temporary string buffer in bytes |
| `str_cnt` | `8` | Number of temporary string buffers |

Any non-zero field in a supplied `shm_cfg` overrides the corresponding default.

## Heap & Word Layout

When a word is created on the heap via `alloc_word`:

```text
[ word header (padded up to cell boundary) ][ body cell 0 ][ body cell 1 ] ...
```

The `body(word *w)` helper returns `w->body`:

```c
static inline cell *body(word *w) {
    return w->body;
}
```

For runtime words created by `alloc_word`, `w->body` is initialized to `c->hp` (immediately after the header). For C primitives, `w->body` is `NULL`. For `shmucc`-compiled `.o` modules, `w->body` points to the serialized threaded body in `__DATA,__data`.

Different word kinds use the body as follows:

- **Colon word (`p_docol`)**: `NULL`-terminated array of `word *` pointers (and inline literal/branch operands).
- **Variable (`p_var`)**: 1 cell (or 2 cells for `2VARIABLE`).
- **Constant (`p_const`)**: 1 cell holding the constant value (`2CONSTANT` uses `p_2const` and 2 cells).
- **`CREATE`d word (`p_dodoes`)**: `body[0]` stores the `DOES>` thread pointer (`0` if none); `body[1..]` is the user data field.
- **Vocabulary switcher (`p_vocab_exec`)**: `body[0]` stores the `vocab *`.

## Inner Interpreter & Execution

Shmorth uses **indirect-threaded code** driven by `exec_word` and `p_docol`:

```c
static void exec_word(shm_ctx *c, word *w) {
    c->cur = w;
    w->flags |= F_USED;
    if (c->trace) fprintf(c->out, "Trace: %s\n", w->name ? w->name : "(anon)");
    if (c->walkback && c->wb_len < 64) c->wb[c->wb_len++] = w;
    w->code(c);
    if (!c->err && c->walkback && c->wb_len > 0) c->wb_len--;
}
```

When a colon word runs, `p_docol` saves the caller's `ip` on the return stack, sets `c->ip` to the word's body, and loops until `*c->ip == NULL` or `c->err != OK`, then restores `c->ip`.

### Inline Runtime Words

Compiled structures emit pointers to static internal `word` descriptors:

- `(LIT)` (`p_lit`): pushes the next cell in the instruction stream.
- `(BRANCH)` (`p_branch`): adds the relative cell offset at `*c->ip` to `c->ip`.
- `(0BRANCH)` (`p_zbranch`): pops a flag; jumps by offset if `0`, otherwise skips the offset cell.
- `(XDO)` / `(X?DO)` / `(XLOOP)` / `(+XLOOP)`: push/update/pop loop limit and index on the return stack.
- `(DOES>)` (`p_does_rt`): stores the remaining `ip` into the `body[0]` slot of the most recently created word and exits the defining word cleanly via a `NULL` sentinel.

### Error Handling

Errors set `c->err` to one of:

| Code | Meaning |
| --- | --- |
| `OK` (`0`) | No error |
| `ERR_STACK_OVER` | Data stack overflow |
| `ERR_STACK_UNDER` | Data stack underflow |
| `ERR_RSTACK_OVER` | Return stack overflow |
| `ERR_RSTACK_UNDER` | Return stack underflow |
| `ERR_HEAP_OVER` | Heap exhausted |
| `ERR_UNDEF` | Undefined word |
| `ERR_DIV_ZERO` | Division/modulo by zero |
| `ERR_COMPILE_ONLY` | Word used outside a colon definition |
| `ERR_SYNTAX` | Unexpected EOF or `ABORT` |
| `ERR_FILE` | File open failure in `shm_load` |

When `c->err` becomes non-zero, `p_docol` and `shm_eval` unwind immediately. If `c->walkback` is enabled, `shm_eval` prints the recorded `wb` stack from innermost to outermost word to `stderr`.

## Compile-Time Linker Sections

Instead of maintaining a manual array of primitives per file or using runtime `__attribute__((constructor))` hooks, `shmorth.h` places every `word` descriptor directly into a named linker section:

- On **macOS (Mach-O)**: `__attribute__((used, section("__DATA,<sec>"), aligned(8)))` with `section$start$__DATA$<sec>` and `section$end$__DATA$<sec>` boundary symbols.
- On **Linux (ELF)**: `__attribute__((used, section("<sec>"), aligned(8)))` with `__start_<sec>` and `__stop_<sec>` boundary symbols.

```c
#define WORD(name, fn, doc, flags) \
    static const word _SHM_CAT(_w_, __LINE__) SHM_SEC(SECTION) = {NULL, (name), (doc), (fn), NULL, (flags)}

#define PRIM(name, fn, doc, flags) \
    static void fn(shm_ctx *c);    \
    WORD(name, fn, doc, flags);    \
    static void fn(shm_ctx *c)
```

Key details:

- `used` prevents `-O2` from stripping the unreferenced `static const word` entries.
- `aligned(8)` ensures contiguous packing matches `sizeof(word)` iteration in `shm_reg_range`.
- Two-level indirection (`SHM_SEC` -> `_SHM_SEC` -> `_SHM_STR`) forces the `SECTION` macro to expand before `#` stringifies it.
- `_SHM_CAT(_w_, __LINE__)` generates a unique static symbol name per line so multiple `WORD(...)` aliases can reference the same C function `fn`.

At startup, `shm_new` registers `shm_core` into `FORTH`, and the host (`shmain.c`) registers whichever optional module sections it wants via `SHM_SEC_BOUNDS` and `shm_reg_range`.

## Ahead-of-Time Module Compiler (`shmucc`)

`src/shmucc.c` compiles a `.sth` module directly into a native relocatable object file (`.o`) without generating intermediate C code or machine code:

- **macOS (`__APPLE__`)**: emits Mach-O `MH_OBJECT` (`arm64` / `x86_64`).
- **Linux / ELF**: self-contained ELF64 `ET_REL` emitter (`aarch64` / `x86_64`).
- Evaluates the `.sth` file in a fresh `shm_ctx` and collects newly defined words.
- Serializes each word's `struct word` into `__DATA,<section>` (Mach-O) or `<section>` (ELF) with `code` relocated to `shm_docol`, `body` relocated to its threaded body in `__DATA,__data` / `.data`, and `F_COMPILED` set.
- Handles `(LIT)`, branches/loops (`(BRANCH)`, `(0BRANCH)`, `(X?DO)`, `(XLOOP)`, `(+XLOOP)`), and inline strings (`(S")`, `(.")`, `(ABORT")`).
- At registration time, `shm_reg_range` performs a two-pass link and calls `resolve_body` to resolve word-name references into live `word *` pointers.
