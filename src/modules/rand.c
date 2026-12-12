#define SECTION shm_rand
#include "shmorth.h"
#include <stdlib.h>

PRIM("SRAND", p_srand, "( seed -- ) Seed PRNG", 0) {
    NEED(1);
    srand((unsigned int)POP());
}

PRIM("RAND", p_rand, "( -- n ) Random integer", 0) { PUSH((cell)rand()); }

PRIM("RAND-RANGE", p_rand_range, "( lo hi -- n ) Random integer in [lo, hi)", 0) {
    NEED(2);
    cell hi = POP();
    cell lo = POP();
    if (hi <= lo) {
        PUSH(lo);
        return;
    }
    PUSH(lo + ((cell)rand() % (hi - lo)));
}

PRIM("FRAND", p_frand, "( -- r ) Random float in [0.0, 1.0)", 0) {
    FPUSH((real)rand() / ((real)RAND_MAX + 1.0));
}
