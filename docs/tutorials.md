# Shmorth Tutorials

A set of hands-on tutorials covering everyday Shmorth programming, defining words, vocabularies, docstrings, custom C modules, and embedding.

## Tutorial 1: First Steps in the REPL

Start Shmorth:

```sh
./build/shmorth
```

Try basic RPN arithmetic and stack inspection:

```forth
ok> 2 3 + . CR
5
ok> 10 20 30 .S CR
<3> 10 20 30
ok> + * . CR
500
```

Define a word and document it:

```forth
ok> : HYPOT-SQ ( a b -- a^2+b^2 ) DUP * SWAP DUP * + ; DOC" ( a b -- a^2+b^2 ) Sum of squares"
ok> 3 4 HYPOT-SQ . CR
25
ok> HELP HYPOT-SQ
HYPOT-SQ: ( a b -- a^2+b^2 ) Sum of squares
```

Use floating-point math to get the actual hypotenuse:

```forth
ok> ALSO FLOAT
ok> 3 4 HYPOT-SQ S>F FSQRT F. CR
5
ok> PREVIOUS
```

## Tutorial 2: Defining Custom Data Types with `CREATE` and `DOES>`

Suppose you want a compact 2D integer array constructor `ARRAY2D`:

```forth
: ARRAY2D ( rows cols -- )
    CREATE
        DUP ,        \ store cols at body[0]
        * CELLS ALLOT
    DOES> ( row col addr -- elem-addr )
        DUP @         \ ( row col addr cols )
        SWAP 1 CELLS + >R  \ ( row col cols ) ( R: base )
        ROT * +       \ ( row*cols+col ) ( R: base )
        CELLS R> + ;  \ ( elem-addr )
```

Create a `3 x 4` grid and use it:

```forth
3 4 ARRAY2D grid
42 1 2 grid !
1 2 grid @ . CR      \ prints 42
```

Notice how `CREATE` allocates the header and `DOES>` captures the runtime address calculation once, reused by every `ARRAY2D` instance.

## Tutorial 3: Organizing Code with Vocabularies

Create isolated namespaces so two modules can both define words like `INIT` or `RESET` without colliding:

```forth
VOCABULARY VEC
ALSO VEC DEFINITIONS

: LEN-SQ ( x y -- x^2+y^2 ) DUP * SWAP DUP * + ; DOC" Squared 2D vector length"
: DOT    ( x1 y1 x2 y2 -- d ) ROT * -ROT * + ;   DOC" 2D dot product"

ONLY DEFINITIONS

\ Use VEC temporarily without polluting the global search order
ALSO VEC
3 4 LEN-SQ . CR      \ prints 25
1 2 3 4 DOT . CR     \ prints 11
ORDER
PREVIOUS
```

## Tutorial 4: Reading & Writing Files

Use the `fileio` and `string` modules to write a line to a temporary file and read it back:

```forth
ALSO STRING
ALSO ARRAY

S" /tmp/shmorth_demo.txt" W/O FOPEN CONSTANT outfp
S" hello shmorth" outfp FPUTS
outfp FCLOSE

128 ALLOC CONSTANT buf
S" /tmp/shmorth_demo.txt" R/O FOPEN CONSTANT infp
buf 128 infp FGETS IF
    buf DUP STRLEN TYPE CR
THEN
infp FCLOSE
buf FREE
S" /tmp/shmorth_demo.txt" FDELETE DROP

PREVIOUS PREVIOUS
```

## Tutorial 5: Adding a Custom C Module

Create `src/modules/greet.c`:

```c
#define SECTION shm_greet
#include "shmorth.h"

PRIM("HELLO", p_hello, "( -- ) Print a greeting", 0) {
    fprintf(c->out, "Hello from C!\n");
}
```

Register it in `src/shmain.c` right after the other module registrations:

```c
SHM_SEC_BOUNDS(shm_greet, greet_start, greet_end);
shm_reg_range(c, NULL, greet_start, greet_end);
```

Rebuild and run:

```sh
make
./build/shmorth -e "HELLO"
# Hello from C!
```

No `init` function and no manual word array needed—`Makefile` compiles `src/modules/greet.c` automatically, and the linker packs `HELLO` into `shm_greet`.

## Tutorial 6: Embedding Shmorth in a C Program

```c
#include "shmorth.h"
#include <stdio.h>

int main(void) {
    shm_ctx *c = shm_new(NULL);
    if (!c) return 1;

    /* Push inputs from C */
    shm_push(c, 6);
    shm_push(c, 7);

    /* Run Shmorth code */
    if (shm_eval(c, "*") == OK) {
        cell result = shm_pop(c);
        printf("Result: %lld\n", (long long)result); /* 42 */
    }

    shm_free(c);
    return 0;
}
```

Compile and link against `src/shmorth.c` (plus any modules you want):

```sh
cc -std=c11 -Isrc embed.c src/shmorth.c -lm -o embed
./embed
# Result: 42
```

Because `src/shmorth.c` has no OS-specific dependencies, you can embed just the core VM by itself, or selectively link only the modules your host application needs.

## Tutorial 7: Running Words on Threads (`THREADS`)

Each spawned thread runs a word `xt` on its own isolated `shm_ctx` stacks and returns the top of its stack on `JOIN`:

```forth
: SUM-100 ( -- sum )
    0 101 1 DO I + LOOP ;

ALSO THREADS
' SUM-100 SPAWN CONSTANT t1
' SUM-100 SPAWN CONSTANT t2

t1 JOIN . CR    \ prints 5050
t2 JOIN . CR    \ prints 5050
PREVIOUS
```

When multiple threads share a mutable variable or heap block, protect access with a mutex:

```forth
VARIABLE shared 0 shared !

ALSO THREADS
MUTEX-NEW CONSTANT mtx

: INC-SHARED ( -- )
    mtx LOCK
    1 shared +!
    mtx UNLOCK ;

' INC-SHARED SPAWN
' INC-SHARED SPAWN
JOIN DROP
JOIN DROP

shared @ . CR   \ prints 2
mtx MUTEX-FREE
PREVIOUS
```

## Tutorial 8: Futures with `ASYNC`/`AWAIT` and Heap Blocks (`BLOCK`)

Use `ASYNC` to dispatch work without blocking, `POLL` to check completion, and `AWAIT` to collect the result:

```forth
: COMPUTE ( -- n ) 6 7 * ;

ALSO ASYNC
' COMPUTE ASYNC CONSTANT fut
fut POLL . CR   \ prints 0 (running) or -1 (done)
fut AWAIT . CR  \ prints 42 and frees fut
PREVIOUS
```

Combine `BLOCK` for bounds-checked heap memory:

```forth
ALSO BLOCK
24 BLK-NEW CONSTANT buf      \ 3 cells (24 bytes)
100 buf 0 BLK!
200 buf 1 BLK!
buf 0 BLK@ buf 1 BLK@ + . CR \ prints 300
buf BLK-FREE
PREVIOUS
```
