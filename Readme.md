# SHMORTH

A 64-bit stack-based threaded language implemented in C11, loosely inspired by John Walker's ATLAST.

## Features

- **Minimal, OS-agnostic core** (`src/shmorth.c`) with optional C modules under `src/modules/` and Shmorth modules under `src/shmodules/`
- **Compile-time module registration** via linker sections (`SECTION`, `PRIM`, `WORD`) — no manual word tables or `init` functions required
- **Dynamic vocabularies** with a runtime search-order stack (`VOCABULARY`, `ALSO`, `ONLY`, `PREVIOUS`, `DEFINITIONS`, `ORDER`)
- **First-class docstrings** on every word (`DOC" ..."`, `HELP`, `WORDS`)
- **Embeddable, FFI-friendly C API** (`src/shmorth.h`) with no global VM state
- **Built-in debugging & diagnostics** (`TRACE`, `WALKBACK`, `MEMSTAT`, `WORDSUSED`, `WORDSUNUSED`)

## Quick Start

```sh
make                          # Build into build/shmorth
make test                     # Run tests/suite.sth
./build/shmorth               # Start interactive REPL
./build/shmorth -e "1 2 + . CR"
./build/shmorth path/to/file.sth
```

## Documentation

- [Overview & Index](docs/shmorth.md)
- [Language Guide](docs/language.md)
- [VM Internals](docs/internals.md)
- [Extending & Embedding (C API)](docs/extending.md)
- [Word Reference](docs/words.md) (293 words)
- [Tutorials](docs/tutorials.md)
