#define SECTION shm_fileio
#include "shmorth.h"

PRIM("INCLUDE", p_include, "( \"filename\" -- ) Load and evaluate file", 0) {
    if (!shm_next_tok(c)) {
        c->err = ERR_SYNTAX;
        return;
    }
    shm_load(c, c->tok);
}

PRIM("R/O", p_ro, "( -- mode ) Read-only file mode", 0) { PUSH((cell) "rb"); }
PRIM("W/O", p_wo, "( -- mode ) Write-only file mode", 0) { PUSH((cell) "wb"); }
PRIM("R/W", p_rw, "( -- mode ) Read-write file mode", 0) { PUSH((cell) "r+b"); }

PRIM("FOPEN", p_fopen, "( cstr mode -- fp|0 ) Open file", 0) {
    NEED(2);
    const char *mode = (const char *)POP();
    const char *path = (const char *)POP();
    PUSH((cell)fopen(path, mode));
}

PRIM("FCLOSE", p_fclose, "( fp -- ) Close file", 0) {
    NEED(1);
    FILE *fp = (FILE *)POP();
    if (fp) fclose(fp);
}

PRIM("FREAD", p_fread, "( buf n fp -- actual ) Read n bytes from file", 0) {
    NEED(3);
    FILE  *fp  = (FILE *)POP();
    size_t n   = (size_t)POP();
    void  *buf = (void *)POP();
    PUSH((cell)(fp ? fread(buf, 1, n, fp) : 0));
}

PRIM("FWRITE", p_fwrite, "( buf n fp -- actual ) Write n bytes to file", 0) {
    NEED(3);
    FILE       *fp  = (FILE *)POP();
    size_t      n   = (size_t)POP();
    const void *buf = (const void *)POP();
    PUSH((cell)(fp ? fwrite(buf, 1, n, fp) : 0));
}

PRIM("FGETS", p_fgets, "( buf max fp -- flag ) Read line from file", 0) {
    NEED(3);
    FILE *fp  = (FILE *)POP();
    int   max = (int)POP();
    char *buf = (char *)POP();
    PUSH(BOOL(fp && fgets(buf, max, fp)));
}

PRIM("FPUTS", p_fputs, "( cstr fp -- ) Write C string to file", 0) {
    NEED(2);
    FILE       *fp = (FILE *)POP();
    const char *s  = (const char *)POP();
    if (fp && s) fputs(s, fp);
}

PRIM("FSEEK", p_fseek, "( off whence fp -- rc ) Seek in file", 0) {
    NEED(3);
    FILE *fp     = (FILE *)POP();
    int   whence = (int)POP();
    long  off    = (long)POP();
    PUSH(fp ? fseek(fp, off, whence) : -1);
}

PRIM("FTELL", p_ftell, "( fp -- pos ) Current file position", 0) {
    NEED(1);
    FILE *fp = (FILE *)POP();
    PUSH(fp ? (cell)ftell(fp) : -1);
}

PRIM("FGETC", p_fgetc, "( fp -- c ) Read char from file", 0) {
    NEED(1);
    FILE *fp = (FILE *)POP();
    PUSH(fp ? (cell)fgetc(fp) : -1);
}

PRIM("FPUTC", p_fputc, "( c fp -- rc ) Write char to file", 0) {
    NEED(2);
    FILE *fp = (FILE *)POP();
    int   ch = (int)POP();
    PUSH(fp ? (cell)fputc(ch, fp) : -1);
}

PRIM("FDELETE", p_fdelete, "( cstr -- rc ) Delete file", 0) {
    NEED(1);
    const char *path = (const char *)POP();
    PUSH((cell)remove(path));
}
