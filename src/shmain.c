#include "shmorth.h"
#include <stdio.h>
#include <string.h>

static void repl(shm_ctx *c) {
    char line[1024];
    printf("shmorth v0.1\n");
    for (;;) {
        printf(c->state ? "... " : "ok> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;
        int err = shm_eval(c, line);
        if (err) {
            fprintf(stderr, "Error %d\n", err);
            c->state = 0;
            c->err   = 0;
        }
    }
    printf("\n");
}

int main(int argc, char **argv) {
    shm_ctx *c = shm_new(NULL);
    if (!c) return 1;

    SHM_SEC_BOUNDS(shm_conio, conio_start, conio_end);
    SHM_SEC_BOUNDS(shm_fileio, fileio_start, fileio_end);
    SHM_SEC_BOUNDS(shm_float, float_start, float_end);
    SHM_SEC_BOUNDS(shm_string, string_start, string_end);
    SHM_SEC_BOUNDS(shm_array, array_start, array_end);
    SHM_SEC_BOUNDS(shm_system, system_start, system_end);
    SHM_SEC_BOUNDS(shm_debug, debug_start, debug_end);
    SHM_SEC_BOUNDS(shm_block, block_start, block_end);
    SHM_SEC_BOUNDS(shm_threads, threads_start, threads_end);
    SHM_SEC_BOUNDS(shm_async, async_start, async_end);
    SHM_SEC_BOUNDS(shm_decomp, decomp_start, decomp_end);
    SHM_SEC_BOUNDS(shm_time, time_start, time_end);
    SHM_SEC_BOUNDS(shm_rand, rand_start, rand_end);
    SHM_SEC_BOUNDS(shm_regex, regex_start, regex_end);
    SHM_SEC_BOUNDS(shm_net, net_start, net_end);
    SHM_SEC_BOUNDS(shm_dl, dl_start, dl_end);
    SHM_SEC_BOUNDS(shm_json, json_start, json_end);
    SHM_SEC_BOUNDS(shm_http, http_start, http_end);

    shm_reg_range(c, shm_vocab(c, "CONIO"), conio_start, conio_end);
    shm_reg_range(c, shm_vocab(c, "FILEIO"), fileio_start, fileio_end);
    shm_reg_range(c, shm_vocab(c, "FLOAT"), float_start, float_end);
    shm_reg_range(c, shm_vocab(c, "STRING"), string_start, string_end);
    shm_reg_range(c, shm_vocab(c, "ARRAY"), array_start, array_end);
    shm_reg_range(c, shm_vocab(c, "SYSTEM"), system_start, system_end);
    shm_reg_range(c, shm_vocab(c, "DEBUG"), debug_start, debug_end);
    shm_reg_range(c, shm_vocab(c, "BLOCK"), block_start, block_end);
    shm_reg_range(c, shm_vocab(c, "THREADS"), threads_start, threads_end);
    shm_reg_range(c, shm_vocab(c, "ASYNC"), async_start, async_end);
    shm_reg_range(c, shm_vocab(c, "DECOMP"), decomp_start, decomp_end);
    shm_reg_range(c, shm_vocab(c, "TIMER"), time_start, time_end);
    shm_reg_range(c, shm_vocab(c, "RAND"), rand_start, rand_end);
    shm_reg_range(c, shm_vocab(c, "REGEX"), regex_start, regex_end);
    shm_reg_range(c, shm_vocab(c, "NET"), net_start, net_end);
    shm_reg_range(c, shm_vocab(c, "DL"), dl_start, dl_end);
    shm_reg_range(c, shm_vocab(c, "JSON"), json_start, json_end);
    shm_reg_range(c, shm_vocab(c, "HTTP"), http_start, http_end);

    /* Include CONIO and FILEIO in the default search order */
    shm_eval(c, "ALSO CONIO ALSO FILEIO");

    if (argc >= 3 && strcmp(argv[1], "-e") == 0) {
        int err = shm_eval(c, argv[2]);
        shm_free(c);
        return err ? 1 : 0;
    }

    if (argc >= 2) {
        int err = shm_load(c, argv[1]);
        shm_free(c);
        return err ? 1 : 0;
    }

    repl(c);
    shm_free(c);
    return 0;
}
