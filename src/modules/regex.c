#define SECTION shm_regex
#include "shmorth.h"
#include <regex.h>
#include <stdlib.h>

PRIM("RE-COMP", p_re_comp, "( pattern -- re|0 ) Compile POSIX extended regex", 0) {
    NEED(1);
    const char *pat = (const char *)POP();
    regex_t    *re  = malloc(sizeof(regex_t));
    if (!re) {
        PUSH(0);
        return;
    }
    if (regcomp(re, pat, REG_EXTENDED | REG_NOSUB) != 0) {
        free(re);
        PUSH(0);
        return;
    }
    PUSH((cell)re);
}

PRIM("RE-MATCH", p_re_match, "( str re -- flag ) Match string against compiled regex", 0) {
    NEED(2);
    regex_t    *re  = (regex_t *)POP();
    const char *str = (const char *)POP();
    PUSH(BOOL(re && str && regexec(re, str, 0, NULL, 0) == 0));
}

PRIM("RE-FREE", p_re_free, "( re -- ) Free compiled regex", 0) {
    NEED(1);
    regex_t *re = (regex_t *)POP();
    if (re) {
        regfree(re);
        free(re);
    }
}
