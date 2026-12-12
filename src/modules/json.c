#define SECTION shm_json
#include "shmorth.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* Lightweight JSON key lookup for flat/nested JSON strings */
static const char *skip_ws(const char *p) {
    while (*p && isspace((unsigned char)*p))
        p++;
    return p;
}

PRIM("JSON-GET", p_json_get, "( json key buf max -- flag ) Extract string/number value for key",
     0) {
    NEED(4);
    size_t      max  = (size_t)POP();
    char       *buf  = (char *)POP();
    const char *key  = (const char *)POP();
    const char *json = (const char *)POP();
    if (!json || !key || !buf || max == 0) {
        PUSH(FALSE);
        return;
    }

    size_t      klen = strlen(key);
    const char *p    = json;
    while ((p = strchr(p, '"')) != NULL) {
        p++;
        if (strncmp(p, key, klen) == 0 && p[klen] == '"') {
            p = skip_ws(p + klen + 1);
            if (*p == ':') {
                p = skip_ws(p + 1);
                if (*p == '"') {
                    p++;
                    size_t i = 0;
                    while (*p && *p != '"' && i + 1 < max)
                        buf[i++] = *(p++);
                    buf[i] = '\0';
                    PUSH(TRUE);
                    return;
                } else {
                    size_t i = 0;
                    while (*p && *p != ',' && *p != '}' && *p != ']' &&
                           !isspace((unsigned char)*p) && i + 1 < max) {
                        buf[i++] = *(p++);
                    }
                    buf[i] = '\0';
                    PUSH(BOOL(i > 0));
                    return;
                }
            }
        }
    }
    buf[0] = '\0';
    PUSH(FALSE);
}
