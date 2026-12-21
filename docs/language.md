# Shmorth Language Guide

Shmorth is a postfix (Reverse Polish Notation), stack-based language in the Forth family. Tokens are separated by whitespace and evaluated left to right.

## Execution Model & Stacks

Shmorth uses two stacks:

- **Data stack**: Holds 64-bit signed integers (`cell`), pointers, and bit-cast IEEE-754 doubles (`real`). Most words pop arguments from and push results to the data stack.
- **Return stack**: Holds saved instruction pointers for nested word calls, temporary values moved via `>R`/`R>`/`R@`, and loop bounds/indices for `DO`/`LOOP`.

Numbers are parsed in the current `BASE` (default `10`). Switch with `HEX`, `DECIMAL`, or by storing directly into `BASE`.

Flags follow the Forth convention: **`-1`** (all bits set) is true, **`0`** is false. Any non-zero value is treated as true by conditionals (`IF`, `UNTIL`, `WHILE`, `ABORT"`).

## Stack Effect Comments

By convention, docstrings begin with a stack effect diagram:

```text
( before -- after ) Description
```

The rightmost item is the top of stack (TOS). For example, `( a b -- a-b )` means `a` is pushed first, `b` is on top, and `a - b` is left on top.

## Comments

- **Inline comment**: `( ... )` — everything up to `)` is ignored. Note the required space after `(`.
- **Line comment**: `\` — everything up to the end of the line is ignored.

```forth
\ This is a line comment
: SQUARE ( n -- n^2 ) DUP * ;
```

## Defining Words

### Colon Definitions (`:` ... `;`)

```forth
: DOUBLE ( n -- 2n ) DUP + ;
: QUAD   ( n -- 4n ) DOUBLE DOUBLE ;
5 QUAD . CR   \ prints 20
```

Words being compiled are marked `F_HIDDEN` until `;` completes them, so redefining a word can still reference its previous definition. Word lookup is **case-insensitive**.

### Variables & Constants

```forth
VARIABLE counter
0 counter !
1 counter +!
counter @ . CR         \ prints 1

42 CONSTANT answer
answer . CR            \ prints 42

2VARIABLE pair
10 20 pair 2!
pair 2@ . . CR         \ prints 10 20

100 200 2CONSTANT dims
dims . . CR            \ prints 100 200
```

### `CREATE` and `DOES>`

`CREATE` allocates a named dictionary entry with a data field starting at `HERE`. `DOES>` attaches custom runtime behavior to the most recently `CREATE`d word—when executed, the address of the word's data field is pushed before running the `DOES>` body.

```forth
: CONSTANT-MAKER ( x -- )
    CREATE ,
    DOES> @ ;

999 CONSTANT-MAKER my999
my999 . CR             \ prints 999
```

### Immediate Words & Metaprogramming

Mark the most recently defined word as immediate with `IMMEDIATE`. Immediate words execute even while compiling, enabling custom syntax and control structures.

- `[` / `]` — switch between interpret and compile state.
- `STATE` — address of the compilation state flag (`0` = interpret, `1` = compile).
- `LITERAL` — compile the top of stack as a literal value inside a definition.
- `'` / `[']` — obtain the execution token (`xt`, a `word *`) of the next word (interpret-time / compile-time).
- `:NONAME ... ;` — compile an anonymous colon definition without adding a name to the dictionary and push its `xt` onto the stack.
- `EXECUTE` — execute an `xt`.
- `COMPILE` / `[COMPILE]` — compile the next word (including immediate words).
- `PARSE-NAME` `( -- cstr | 0 )` — parse the next whitespace-delimited token from the input stream.
- `PARSE` `( char -- cstr )` — scan the input stream up to `char` and return a ring-buffered C string.
- `CHAR` / `[CHAR]` — push (or compile) the ASCII code of the first character of the next token.
- `>IN` `( -- addr )` — address of the input stream pointer (`c->in`).

```forth
: THREE-CONST [ 1 2 + ] LITERAL ;
THREE-CONST . CR       \ prints 3
```

## Control Flow

All control-flow words are immediate and used inside colon definitions:

### Conditionals

```forth
: ABS-VAL ( n -- |n| )
    DUP 0< IF NEGATE THEN ;

: SIGN ( n -- -1|0|1 )
    DUP 0< IF DROP -1
    ELSE 0> IF 1 ELSE 0 THEN
    THEN ;
```

### Indefinite Loops

```forth
\ Post-tested loop (runs at least once)
: COUNTDOWN ( n -- )
    BEGIN
        DUP . 1-
        DUP 0=
    UNTIL DROP ;

\ Pre-tested loop
: SUM-TO ( n -- sum )
    0 SWAP
    BEGIN DUP 0> WHILE
        TUCK + SWAP 1-
    REPEAT DROP ;

\ Infinite loop (exit with EXIT or ABORT)
\ BEGIN ... AGAIN
```

### Counted Loops (`DO` / `?DO` / `LOOP` / `+LOOP`)

```forth
: SUM-RANGE ( n -- sum )
    0 SWAP 1+ 1 DO I + LOOP ;
5 SUM-RANGE . CR       \ prints 15

: EVENS ( -- sum )
    0 10 0 DO I + 2 +LOOP ;
EVENS . CR             \ prints 20
```

- `?DO` skips the loop body if `limit == start`.
- `I` pushes the innermost loop index; `J` pushes the outer loop index.
- `LEAVE` sets the index to the limit so the loop exits at the next `LOOP`/`+LOOP`.

### Errors & Aborting

- `ABORT` — clears both stacks, exits compile state, and raises `ERR_SYNTAX`.
- `ABORT" message"` — pops a flag; if non-zero, prints `message` and aborts.
- `QUIT` — resets the return stack, compile state, and error flag.

## Memory & Strings

- `@` / `!` / `+!` — fetch, store, and increment 64-bit cells.
- `2@` / `2!` — fetch and store two consecutive cells.
- `C@` / `C!` — fetch and store single bytes.
- `HERE` — current heap allocation pointer.
- `ALLOT` — advance `HERE` by `n` bytes (rounded up to cell alignment).
- `,` / `C,` — compile a cell or byte onto the heap.

With the `string` module loaded:

- `S" text"` — pushes a NUL-terminated C string pointer (works in both interpret and compile mode).
- `STRLEN`, `STRCMP`/`COMPARE`, `STRCPY`/`S!`, `STRCAT`/`S+`, `STRFIND`, `STRCHAR`, `STRDUP`, `SUBSTR`, `STR>NUM`/`STRINT`, `STRREAL`, `STRFORM`, `FSTRFORM`.

With the `conio` module loaded:

- `." text"` — prints an inline string (works in both interpret and compile mode).
- `.`, `EMIT`, `CR`, `SPACE`, `SPACES`, `TYPE`, `.S`, `KEY`.

## Floating-Point Numbers

With the `float` module loaded, floating-point values (`double`) live directly on the 64-bit data stack bit-cast to `cell`:

```forth
ALSO FLOAT
9 S>F FSQRT F. CR           \ prints 3
2 S>F 3 S>F F+ F>S . CR     \ prints 5
PREVIOUS
```

Because `sizeof(real) == sizeof(cell)`, standard stack words (`DUP`, `DROP`, `SWAP`, `VARIABLE`, `CONSTANT`) work on floats as well as the explicit `FDUP`, `FSWAP`, `F@`, `F!` words. Short aliases (`SIN`, `COS`, `TAN`, `SQRT`, `POW`, `EXP`, `LOG`) are provided alongside the `F*` names.

## Vocabularies

Shmorth supports dynamic, first-class vocabularies (namespaces) with a search-order stack of up to 16 entries:

- `VOCABULARY name` — creates a new vocabulary `name` and defines a switching word `name` in the current compilation vocabulary.
- `DEFINITIONS` — sets the compilation vocabulary (`current`) to the top of the search order.
- `ONLY` — resets the search order to just `FORTH`.
- `ALSO` — duplicates the top of the search order so another vocabulary can replace slot `0` without removing `FORTH`.
- `PREVIOUS` — drops the top of the search order.
- `ORDER` — prints the current search order and compilation vocabulary.

```forth
VOCABULARY MATH
ALSO MATH DEFINITIONS
: DOUBLE 2* ;
ONLY DEFINITIONS

ALSO MATH
5 DOUBLE . CR          \ finds MATH's DOUBLE -> prints 10
PREVIOUS
```

Word lookup scans `order[0]`, `order[1]`, ..., `order[order_len - 1]` in order, returning the first non-hidden match.

## First-Class Documentation

Every word in the dictionary has a `doc` field.

- `DOC" text"` attaches a docstring to the most recently defined word in the current vocabulary.
- `HELP name` prints the name and docstring of `name`.
- `WORDS` lists all non-hidden words in the current search order.

```forth
: SQ ( n -- n^2 ) DUP * ; DOC" ( n -- n^2 ) Square a number"
HELP SQ
\ prints: SQ: ( n -- n^2 ) Square a number
```

## Dictionary Header Inspection

An execution token (`xt`) is a direct pointer to the `word` struct:

- `>BODY ( xt -- addr )` — data field address (skips the `DOES>` slot for `CREATE`d words).
- `>NAME ( xt -- cstr )` — word name string.
- `>DOC ( xt -- cstr )` — docstring pointer (or `0`).
- `>LINK ( xt -- next )` — next word pointer in the vocabulary list.
- `>FLAGS ( xt -- addr )` — address of the flags byte (`F_IMM = 1`, `F_HIDDEN = 2`, `F_USED = 4`).
- `FIND ( cstr -- xt 1 | xt -1 | cstr 0 )` — look up a word by C string (`1` if immediate, `-1` if normal).
- `FORGET name` — unlink `name` from the current vocabulary.

## Debugging & Diagnostics

- `1 TRACE` / `0 TRACE` — print `Trace: <word>` as each word executes.
- `1 WALKBACK` / `0 WALKBACK` — print the active call stack on error (up to 64 frames).
- `WORDSUSED` / `WORDSUNUSED` *(debug module)* — list words that have / have not been executed.
- `MEMSTAT` *(debug module)* — print current data stack, return stack, and heap usage.
