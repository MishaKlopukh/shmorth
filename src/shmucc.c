#include "shmorth.h"
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <mach-o/reloc.h>
#include <mach-o/arm64/reloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t *data;
    size_t   len;
    size_t   cap;
} buf_t;

static void buf_push(buf_t *b, const void *p, size_t n) {
    if (b->len + n > b->cap) {
        b->cap = b->cap ? b->cap * 2 : 1024;
        while (b->cap < b->len + n)
            b->cap *= 2;
        b->data = realloc(b->data, b->cap);
    }
    memcpy(b->data + b->len, p, n);
    b->len += n;
}

static void buf_u64(buf_t *b, uint64_t v) { buf_push(b, &v, 8); }
static void buf_align(buf_t *b, size_t a) {
    while (b->len % a) {
        uint8_t z = 0;
        buf_push(b, &z, 1);
    }
}

static uint32_t add_str(buf_t *b, const char *s) {
    uint32_t off = (uint32_t)b->len;
    buf_push(b, s, strlen(s) + 1);
    return off;
}

static void add_reloc(buf_t *r, int32_t addr, uint32_t sym, int ext, int type) {
    struct relocation_info ri = {0};
    ri.r_address              = addr;
    ri.r_symbolnum            = sym;
    ri.r_pcrel                = 0;
    ri.r_length               = 3; /* 8-byte pointer */
    ri.r_extern               = (uint32_t)ext;
    ri.r_type                 = (uint32_t)type;
    buf_push(r, &ri, sizeof(ri));
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <input.sth> <section> <out.o>\n", argv[0]);
        return 1;
    }
    const char *in_path = argv[1];
    const char *section = argv[2];
    const char *out_obj = argv[3];

    shm_ctx    *c       = shm_new(NULL);
    if (!c) return 1;

    word *base_head = c->current->head;
    if (shm_load(c, in_path) != OK) {
        fprintf(stderr, "shmucc: failed to load %s\n", in_path);
        shm_free(c);
        return 1;
    }

    /* Sections: 1=__TEXT,__cstring  2=__DATA,__data (bodies)  3=__DATA,<section> (words) */
    buf_t   cstr = {0}, body = {0}, words = {0};
    buf_t   wrel = {0}, brel = {0};
    buf_t   strtab = {0};
    uint8_t z      = 0;
    buf_push(&strtab, &z, 1); /* strtab[0] = "" */

    /* External symbol 0: _shm_docol */
    uint32_t sym_docol = add_str(&strtab, "_shm_docol");

    for (word *w = c->current->head; w && w != base_head; w = w->next) {
        if (w->flags & F_HIDDEN) continue;

        /* Export threaded body into __DATA,__data */
        uint32_t body_off = (uint32_t)body.len;
        if (w->body) {
            word **ip = (word **)w->body;
            while (*ip) {
                word       *op   = *(ip++);
                const char *name = op->name ? op->name : "";
                if (strcmp(name, "(LIT)") == 0) {
                    uint32_t nm_off = add_str(&cstr, name);
                    add_reloc(&brel, (int32_t)body.len, 1 /* __cstring */, 0, ARM64_RELOC_UNSIGNED);
                    buf_u64(&body, nm_off);
                    buf_u64(&body, (uint64_t)(cell)(*(ip++)));
                } else {
                    uint32_t nm_off = add_str(&cstr, name);
                    add_reloc(&brel, (int32_t)body.len, 1 /* __cstring */, 0, ARM64_RELOC_UNSIGNED);
                    buf_u64(&body, nm_off);
                }
            }
            buf_u64(&body, 0); /* NULL terminator */
        }

        /* Export struct word (48 bytes) into __DATA,<section> */
        uint32_t w_off    = (uint32_t)words.len;
        uint32_t name_off = add_str(&cstr, w->name);
        uint32_t doc_off  = w->doc ? add_str(&cstr, w->doc) : 0;

        buf_u64(&words, 0); /* next */
        add_reloc(&wrel, (int32_t)(w_off + 8), 1 /* __cstring */, 0, ARM64_RELOC_UNSIGNED);
        buf_u64(&words, name_off);
        if (w->doc) {
            add_reloc(&wrel, (int32_t)(w_off + 16), 1 /* __cstring */, 0, ARM64_RELOC_UNSIGNED);
            buf_u64(&words, doc_off);
        } else {
            buf_u64(&words, 0);
        }
        add_reloc(&wrel, (int32_t)(w_off + 24), 0 /* _shm_docol */, 1, ARM64_RELOC_UNSIGNED);
        buf_u64(&words, 0);
        if (w->body) {
            add_reloc(&wrel, (int32_t)(w_off + 32), 2 /* __data */, 0, ARM64_RELOC_UNSIGNED);
            buf_u64(&words, body_off);
        } else {
            buf_u64(&words, 0);
        }
        buf_u64(&words, (uint64_t)((w->flags & F_IMM) | F_COMPILED));
    }

    buf_align(&cstr, 8);
    buf_align(&body, 8);
    buf_align(&words, 8);

    /* Non-extern ARM64_RELOC_UNSIGNED addends in Mach-O are relative to segment vmaddr (0),
       so add the final __data section base (cstr.len) to every __data reloc in words. */
    struct relocation_info *wri      = (struct relocation_info *)wrel.data;
    size_t                  wrel_cnt = wrel.len / sizeof(struct relocation_info);
    for (size_t i = 0; i < wrel_cnt; i++) {
        if (!wri[i].r_extern && wri[i].r_symbolnum == 2) {
            uint64_t val = 0;
            memcpy(&val, words.data + wri[i].r_address, 8);
            val += cstr.len;
            memcpy(words.data + wri[i].r_address, &val, 8);
        }
    }

    uint32_t nsects    = 3;
    uint32_t seg_sz    = sizeof(struct segment_command_64) + nsects * sizeof(struct section_64);
    uint32_t sym_sz    = sizeof(struct symtab_command);
    uint32_t hdr_sz    = sizeof(struct mach_header_64) + seg_sz + sym_sz;

    uint32_t cstr_off  = hdr_sz;
    uint32_t body_off  = cstr_off + (uint32_t)cstr.len;
    uint32_t words_off = body_off + (uint32_t)body.len;
    uint32_t brel_off  = words_off + (uint32_t)words.len;
    uint32_t wrel_off  = brel_off + (uint32_t)brel.len;
    uint32_t sym_off   = wrel_off + (uint32_t)wrel.len;
    uint32_t str_off   = sym_off + sizeof(struct nlist_64);

    FILE    *out       = fopen(out_obj, "wb");
    if (!out) {
        perror("fopen");
        shm_free(c);
        return 1;
    }

    struct mach_header_64 mh = {0};
    mh.magic                 = MH_MAGIC_64;
    mh.cputype               = CPU_TYPE_ARM64;
    mh.cpusubtype            = CPU_SUBTYPE_ARM64_ALL;
    mh.filetype              = MH_OBJECT;
    mh.ncmds                 = 2;
    mh.sizeofcmds            = seg_sz + sym_sz;
    fwrite(&mh, sizeof(mh), 1, out);

    struct segment_command_64 sc = {0};
    sc.cmd                       = LC_SEGMENT_64;
    sc.cmdsize                   = seg_sz;
    sc.vmaddr                    = 0;
    sc.vmsize                    = cstr.len + body.len + words.len;
    sc.fileoff                   = cstr_off;
    sc.filesize                  = cstr.len + body.len + words.len;
    sc.maxprot                   = 7;
    sc.initprot                  = 7;
    sc.nsects                    = nsects;
    fwrite(&sc, sizeof(sc), 1, out);

    struct section_64 s1 = {0};
    strncpy(s1.sectname, "__cstring", 16);
    strncpy(s1.segname, "__TEXT", 16);
    s1.addr   = 0;
    s1.size   = cstr.len;
    s1.offset = cstr_off;
    s1.align  = 0;
    s1.flags  = S_CSTRING_LITERALS;
    fwrite(&s1, sizeof(s1), 1, out);

    struct section_64 s2 = {0};
    strncpy(s2.sectname, "__data", 16);
    strncpy(s2.segname, "__DATA", 16);
    s2.addr   = cstr.len;
    s2.size   = body.len;
    s2.offset = body_off;
    s2.align  = 3;
    s2.reloff = brel.len ? brel_off : 0;
    s2.nreloc = (uint32_t)(brel.len / sizeof(struct relocation_info));
    fwrite(&s2, sizeof(s2), 1, out);

    struct section_64 s3 = {0};
    strncpy(s3.sectname, section, 16);
    strncpy(s3.segname, "__DATA", 16);
    s3.addr   = cstr.len + body.len;
    s3.size   = words.len;
    s3.offset = words_off;
    s3.align  = 3;
    s3.reloff = wrel.len ? wrel_off : 0;
    s3.nreloc = (uint32_t)(wrel.len / sizeof(struct relocation_info));
    fwrite(&s3, sizeof(s3), 1, out);

    struct symtab_command st = {0};
    st.cmd                   = LC_SYMTAB;
    st.cmdsize               = sizeof(st);
    st.symoff                = sym_off;
    st.nsyms                 = 1;
    st.stroff                = str_off;
    st.strsize               = (uint32_t)strtab.len;
    fwrite(&st, sizeof(st), 1, out);

    if (cstr.len) fwrite(cstr.data, 1, cstr.len, out);
    if (body.len) fwrite(body.data, 1, body.len, out);
    if (words.len) fwrite(words.data, 1, words.len, out);
    if (brel.len) fwrite(brel.data, 1, brel.len, out);
    if (wrel.len) fwrite(wrel.data, 1, wrel.len, out);

    struct nlist_64 nl = {0};
    nl.n_un.n_strx     = sym_docol;
    nl.n_type          = N_UNDF | N_EXT;
    fwrite(&nl, sizeof(nl), 1, out);
    fwrite(strtab.data, 1, strtab.len, out);
    fclose(out);

    free(cstr.data);
    free(body.data);
    free(words.data);
    free(brel.data);
    free(wrel.data);
    free(strtab.data);
    shm_free(c);
    return 0;
}
