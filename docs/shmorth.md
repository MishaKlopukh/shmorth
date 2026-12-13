# SHMORTH Documentation

SHMORTH is a 64-bit stack-based threaded language implemented in C11, loosely inspired by John Walker's ATLAST. It emphasizes a minimal, OS-agnostic core, modular extensions via compile-time linker sections, dynamic vocabularies, first-class docstrings, and a clean C API designed for embedding and FFI wrapping.

## Documentation Index

| Document | Contents |
| --- | --- |
| [language.md](language.md) | Language guide: stacks, types, control flow, defining words, vocabularies, docstrings, debugging |
| [internals.md](internals.md) | VM architecture, inner interpreter, heap/word layout, linker-section registration |
| [extending.md](extending.md) | C API reference, primitive/stack macros, writing C and Shmorth modules, embedding/FFI |
| [words.md](words.md) | Complete reference of all core and module words |
| [tutorials.md](tutorials.md) | Hands-on tutorials for Shmorth programming, custom modules, and C embedding |

## Design Philosophy

1. **Minimal, portable core**: `src/shmorth.c` contains only core VM primitives and avoids OS-specific facilities. Console I/O (`conio.c`), file I/O (`fileio.c`), floating-point math (`float.c`), C strings (`string.c`), dynamic arrays (`array.c`), system calls (`system.c`), and diagnostics (`debug.c`) all live in optional C modules under `src/modules/`.
2. **Zero-boilerplate module registration**: Instead of maintaining manual registration tables or runtime `init` functions, modules use `PRIM(...)` and `WORD(...)` macros that place `static const word` descriptors directly into named linker sections at compile/link time.
3. **First-class documentation**: Every `word` struct carries a `doc` pointer. C primitives declare their docstring inline, and Shmorth definitions attach docstrings with `DOC" ..."`.
4. **Dynamic vocabularies**: Named word lists (`vocab`) can be created at runtime and composed with a dynamic search order (`ONLY`, `ALSO`, `PREVIOUS`, `DEFINITIONS`, `ORDER`).
5. **Concise naming**: Short, readable identifiers and macros (`word`, `vocab`, `cell`, `real`, `PUSH`, `POP`, `NEED`, `PRIM`, `WORD`) with prefixes reserved for public C API symbols (`shm_*`) and collision-prone macros.

## Project Layout

```text
.
├── Makefile
├── docs/                 # Documentation
├── src/
│   ├── shmorth.h         # Public C API, structs, and primitive/section macros
│   ├── shmorth.c         # OS-agnostic core VM and core words (section: shm_core)
│   ├── shmain.c          # CLI/REPL host registering core + standard modules
│   ├── shmucc.c          # AOT module compiler (.sth -> Mach-O/ELF .o)
│   ├── modules/          # Optional C modules (each defines its own SECTION)
│   │   ├── array.c       # shm_array
│   │   ├── async.c       # shm_async
│   │   ├── block.c       # shm_block
│   │   ├── conio.c       # shm_conio
│   │   ├── debug.c       # shm_debug
│   │   ├── decomp.c      # shm_decomp
│   │   ├── dl.c          # shm_dl
│   │   ├── fileio.c      # shm_fileio
│   │   ├── float.c       # shm_float
│   │   ├── http.c        # shm_http
│   │   ├── net.c         # shm_net
│   │   ├── rand.c        # shm_rand
│   │   ├── regex.c       # shm_regex
│   │   ├── string.c      # shm_string
│   │   ├── system.c      # shm_system
│   │   ├── threads.c     # shm_threads
│   │   └── time.c        # shm_time
│   └── shmodules/        # Shmorth source modules (.sth, compiled via shmucc)
│       └── json.sth      # shm_json
└── tests/                # Modular Shmorth test suite
    ├── suite.sth         # Entry point run by `make test`
    ├── common.sth
    ├── core.sth
    ├── float.sth
    ├── string.sth
    ├── array.sth
    └── system.sth
```

## Building & Running

```sh
make          # Builds build/shmorth and build/*.o
make test     # Runs ./build/shmorth tests/suite.sth
make clean    # Removes build/
```

All build artifacts are placed inside `build/` to keep the source tree clean.

### CLI Modes

```sh
./build/shmorth                    # Start interactive REPL
./build/shmorth -e "1 2 + . CR"    # Evaluate a single expression
./build/shmorth path/to/file.sth   # Load and evaluate a source file
```

In the REPL, the prompt is `ok> ` in interpret mode and `... ` while inside a colon definition.
