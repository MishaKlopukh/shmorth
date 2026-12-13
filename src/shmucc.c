#include "shmorth.h"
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

/* Platform-neutral relocation record collected during serialization */
typedef struct {
    uint64_t off;    /* Offset within source section */
    int      target; /* 0 = _shm_docol, 1 = cstr, 2 = body(data) */
    uint64_t addend; /* Offset within target section (0 for extern) */
} reloc_t;

static void push_rel(buf_t *r, uint64_t off, int target, uint64_t addend) {
    reloc_t rt = {off, target, addend};
    buf_push(r, &rt, sizeof(rt));
}

/* ---- Object Format Writers ---- */

#ifdef __APPLE__
#include <mach-o/arm64/reloc.h>
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <mach-o/reloc.h>
#include <mach-o/x86_64/reloc.h>

static int write_obj(const char *out_obj, const char *section, const buf_t *cstr, const buf_t *body,
                     const buf_t *words, const buf_t *brel, const buf_t *wrel) {
#if defined(__aarch64__) || defined(__arm64__)
    const cpu_type_t    cputype = CPU_TYPE_ARM64;
    const cpu_subtype_t cpusub  = CPU_SUBTYPE_ARM64_ALL;
    const uint32_t      rtype   = ARM64_RELOC_UNSIGNED;
#else
    const cpu_type_t    cputype = CPU_TYPE_X86_64;
    const cpu_subtype_t cpusub  = CPU_SUBTYPE_X86_64_ALL;
    const uint32_t      rtype   = X86_64_RELOC_UNSIGNED;
#endif

    buf_t mbrel = {0}, mwrel = {0};
    buf_t wcopy = {0};
    buf_push(&wcopy, words->data, words->len);

    const reloc_t *br = (const reloc_t *)brel->data;
    size_t         nb = brel->len / sizeof(reloc_t);
    for (size_t i = 0; i < nb; i++) {
        struct relocation_info ri = {0};
        ri.r_address              = (int32_t)br[i].off;
        ri.r_symbolnum            = (uint32_t)br[i].target; /* 1 = __cstring */
        ri.r_pcrel                = 0;
        ri.r_length               = 3;
        ri.r_extern               = (br[i].target == 0) ? 1U : 0U;
        ri.r_type                 = rtype;
        buf_push(&mbrel, &ri, sizeof(ri));
    }

    const reloc_t *wr = (const reloc_t *)wrel->data;
    size_t         nw = wrel->len / sizeof(reloc_t);
    for (size_t i = 0; i < nw; i++) {
        struct relocation_info ri = {0};
        ri.r_address              = (int32_t)wr[i].off;
        ri.r_symbolnum = (uint32_t)wr[i].target; /* 0 = extern, 1 = __cstring, 2 = __data */
        ri.r_pcrel     = 0;
        ri.r_length    = 3;
        ri.r_extern    = (wr[i].target == 0) ? 1U : 0U;
        ri.r_type      = rtype;
        buf_push(&mwrel, &ri, sizeof(ri));

        if (wr[i].target == 2) {
            uint64_t val = 0;
            memcpy(&val, wcopy.data + wr[i].off, 8);
            val += cstr->len;
            memcpy(wcopy.data + wr[i].off, &val, 8);
        }
    }

    buf_t   strtab = {0};
    uint8_t z      = 0;
    buf_push(&strtab, &z, 1);
    uint32_t sym_docol = add_str(&strtab, "_shm_docol");

    uint32_t nsects    = 3;
    uint32_t seg_sz    = sizeof(struct segment_command_64) + nsects * sizeof(struct section_64);
    uint32_t sym_sz    = sizeof(struct symtab_command);
    uint32_t hdr_sz    = sizeof(struct mach_header_64) + seg_sz + sym_sz;
    uint32_t cstr_off  = hdr_sz;
    uint32_t body_off  = cstr_off + (uint32_t)cstr->len;
    uint32_t words_off = body_off + (uint32_t)body->len;
    uint32_t brel_off  = words_off + (uint32_t)wcopy.len;
    uint32_t wrel_off  = brel_off + (uint32_t)mbrel.len;
    uint32_t sym_off   = wrel_off + (uint32_t)mwrel.len;
    uint32_t str_off   = sym_off + sizeof(struct nlist_64);

    FILE    *out       = fopen(out_obj, "wb");
    if (!out) {
        perror("fopen");
        return 1;
    }

    struct mach_header_64 mh = {0};
    mh.magic                 = MH_MAGIC_64;
    mh.cputype               = cputype;
    mh.cpusubtype            = cpusub;
    mh.filetype              = MH_OBJECT;
    mh.ncmds                 = 2;
    mh.sizeofcmds            = seg_sz + sym_sz;
    fwrite(&mh, sizeof(mh), 1, out);

    struct segment_command_64 sc = {0};
    sc.cmd                       = LC_SEGMENT_64;
    sc.cmdsize                   = seg_sz;
    sc.vmsize                    = cstr->len + body->len + wcopy.len;
    sc.fileoff                   = cstr_off;
    sc.filesize                  = cstr->len + body->len + wcopy.len;
    sc.maxprot                   = 7;
    sc.initprot                  = 7;
    sc.nsects                    = nsects;
    fwrite(&sc, sizeof(sc), 1, out);

    struct section_64 s1 = {0};
    strncpy(s1.sectname, "__cstring", 16);
    strncpy(s1.segname, "__TEXT", 16);
    s1.addr   = 0;
    s1.size   = cstr->len;
    s1.offset = cstr_off;
    s1.flags  = S_CSTRING_LITERALS;
    fwrite(&s1, sizeof(s1), 1, out);

    struct section_64 s2 = {0};
    strncpy(s2.sectname, "__data", 16);
    strncpy(s2.segname, "__DATA", 16);
    s2.addr   = cstr->len;
    s2.size   = body->len;
    s2.offset = body_off;
    s2.align  = 3;
    s2.reloff = mbrel.len ? brel_off : 0;
    s2.nreloc = (uint32_t)(mbrel.len / sizeof(struct relocation_info));
    fwrite(&s2, sizeof(s2), 1, out);

    struct section_64 s3 = {0};
    strncpy(s3.sectname, section, 16);
    strncpy(s3.segname, "__DATA", 16);
    s3.addr   = cstr->len + body->len;
    s3.size   = wcopy.len;
    s3.offset = words_off;
    s3.align  = 3;
    s3.reloff = mwrel.len ? wrel_off : 0;
    s3.nreloc = (uint32_t)(mwrel.len / sizeof(struct relocation_info));
    fwrite(&s3, sizeof(s3), 1, out);

    struct symtab_command st = {0};
    st.cmd                   = LC_SYMTAB;
    st.cmdsize               = sizeof(st);
    st.symoff                = sym_off;
    st.nsyms                 = 1;
    st.stroff                = str_off;
    st.strsize               = (uint32_t)strtab.len;
    fwrite(&st, sizeof(st), 1, out);

    if (cstr->len) fwrite(cstr->data, 1, cstr->len, out);
    if (body->len) fwrite(body->data, 1, body->len, out);
    if (wcopy.len) fwrite(wcopy.data, 1, wcopy.len, out);
    if (mbrel.len) fwrite(mbrel.data, 1, mbrel.len, out);
    if (mwrel.len) fwrite(mwrel.data, 1, mwrel.len, out);

    struct nlist_64 nl = {0};
    nl.n_un.n_strx     = sym_docol;
    nl.n_type          = N_UNDF | N_EXT;
    fwrite(&nl, sizeof(nl), 1, out);
    fwrite(strtab.data, 1, strtab.len, out);
    fclose(out);

    free(mbrel.data);
    free(mwrel.data);
    free(wcopy.data);
    free(strtab.data);
    return 0;
}

#else
/* Self-contained ELF64 ET_REL emitter (x86_64 and aarch64) */
typedef struct {
    unsigned char e_ident[16];
    uint16_t      e_type, e_machine;
    uint32_t      e_version;
    uint64_t      e_entry, e_phoff, e_shoff;
    uint32_t      e_flags;
    uint16_t      e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx;
} elf64_ehdr;

typedef struct {
    uint32_t sh_name, sh_type;
    uint64_t sh_flags, sh_addr, sh_offset, sh_size;
    uint32_t sh_link, sh_info;
    uint64_t sh_addralign, sh_entsize;
} elf64_shdr;

typedef struct {
    uint32_t      st_name;
    unsigned char st_info, st_other;
    uint16_t      st_shndx;
    uint64_t      st_value, st_size;
} elf64_sym;

typedef struct {
    uint64_t r_offset, r_info;
    int64_t  r_addend;
} elf64_rela;

#define ELF_INFO(sym, type) (((uint64_t)(sym) << 32) | (uint64_t)(type))

static int write_obj(const char *out_obj, const char *section, const buf_t *cstr, const buf_t *body,
                     const buf_t *words, const buf_t *brel, const buf_t *wrel) {
#if defined(__aarch64__) || defined(__arm64__)
    const uint16_t emach = 183; /* EM_AARCH64 */
    const uint32_t rtype = 257; /* R_AARCH64_ABS64 */
#else
    const uint16_t emach = 62; /* EM_X86_64 */
    const uint32_t rtype = 1;  /* R_X86_64_64 */
#endif

    /* Sections: 0=NULL, 1=.rodata.str1.1, 2=.data, 3=<section>, 4=.rela.data,
                 5=.rela<section>, 6=.symtab, 7=.strtab, 8=.shstrtab */
    buf_t   shstr = {0}, strtab = {0}, symtab = {0}, erela_b = {0}, erela_w = {0};
    uint8_t z = 0;
    buf_push(&shstr, &z, 1);
    buf_push(&strtab, &z, 1);

    uint32_t n_ro   = add_str(&shstr, ".rodata.str1.1");
    uint32_t n_data = add_str(&shstr, ".data");
    uint32_t n_sec  = add_str(&shstr, section);
    uint32_t n_rb   = add_str(&shstr, ".rela.data");
    char     rela_sec[64];
    snprintf(rela_sec, sizeof(rela_sec), ".rela%s", section);
    uint32_t n_rw  = add_str(&shstr, rela_sec);
    uint32_t n_sym = add_str(&shstr, ".symtab");
    uint32_t n_str = add_str(&shstr, ".strtab");
    uint32_t n_shs = add_str(&shstr, ".shstrtab");

    /* Symbols: 0=UNDEF, 1=.rodata.str1.1(local), 2=.data(local), 3=shm_docol(global) */
    elf64_sym s0 = {0};
    buf_push(&symtab, &s0, sizeof(s0));
    elf64_sym s_ro = {0};
    s_ro.st_info   = 3;
    s_ro.st_shndx  = 1;
    buf_push(&symtab, &s_ro, sizeof(s_ro));
    elf64_sym s_da = {0};
    s_da.st_info   = 3;
    s_da.st_shndx  = 2;
    buf_push(&symtab, &s_da, sizeof(s_da));
    elf64_sym s_dc = {0};
    s_dc.st_name   = add_str(&strtab, "shm_docol");
    s_dc.st_info   = (1 << 4);
    buf_push(&symtab, &s_dc, sizeof(s_dc));

    const reloc_t *br = (const reloc_t *)brel->data;
    for (size_t i = 0; i < brel->len / sizeof(reloc_t); i++) {
        uint32_t   sym = (br[i].target == 0) ? 3U : (uint32_t)br[i].target;
        elf64_rela r   = {br[i].off, ELF_INFO(sym, rtype), (int64_t)br[i].addend};
        buf_push(&erela_b, &r, sizeof(r));
    }
    const reloc_t *wr = (const reloc_t *)wrel->data;
    for (size_t i = 0; i < wrel->len / sizeof(reloc_t); i++) {
        uint32_t   sym = (wr[i].target == 0) ? 3U : (uint32_t)wr[i].target;
        elf64_rela r   = {wr[i].off, ELF_INFO(sym, rtype), (int64_t)wr[i].addend};
        buf_push(&erela_w, &r, sizeof(r));
    }

    uint64_t off_cstr = sizeof(elf64_ehdr);
    uint64_t off_body = off_cstr + cstr->len;
    uint64_t off_word = off_body + body->len;
    uint64_t off_rb   = off_word + words->len;
    uint64_t off_rw   = off_rb + erela_b.len;
    uint64_t off_sym  = off_rw + erela_w.len;
    uint64_t off_str  = off_sym + symtab.len;
    uint64_t off_shs  = off_str + strtab.len;
    uint64_t off_shdr = (off_shs + shstr.len + 7) & ~7ULL;

    FILE    *out      = fopen(out_obj, "wb");
    if (!out) {
        perror("fopen");
        return 1;
    }

    elf64_ehdr eh  = {0};
    eh.e_ident[0]  = 0x7f;
    eh.e_ident[1]  = 'E';
    eh.e_ident[2]  = 'L';
    eh.e_ident[3]  = 'F';
    eh.e_ident[4]  = 2;
    eh.e_ident[5]  = 1;
    eh.e_ident[6]  = 1;
    eh.e_type      = 1; /* ET_REL */
    eh.e_machine   = emach;
    eh.e_version   = 1;
    eh.e_shoff     = off_shdr;
    eh.e_ehsize    = sizeof(elf64_ehdr);
    eh.e_shentsize = sizeof(elf64_shdr);
    eh.e_shnum     = 9;
    eh.e_shstrndx  = 8;
    fwrite(&eh, sizeof(eh), 1, out);

    if (cstr->len) fwrite(cstr->data, 1, cstr->len, out);
    if (body->len) fwrite(body->data, 1, body->len, out);
    if (words->len) fwrite(words->data, 1, words->len, out);
    if (erela_b.len) fwrite(erela_b.data, 1, erela_b.len, out);
    if (erela_w.len) fwrite(erela_w.data, 1, erela_w.len, out);
    fwrite(symtab.data, 1, symtab.len, out);
    fwrite(strtab.data, 1, strtab.len, out);
    fwrite(shstr.data, 1, shstr.len, out);
    for (uint64_t p = off_shs + shstr.len; p < off_shdr; p++)
        fputc(0, out);

    elf64_shdr sh[9] = {0};
    sh[1]            = (elf64_shdr){n_ro, 1, 0x32, 0, off_cstr, cstr->len, 0, 0, 1, 1};
    sh[2]            = (elf64_shdr){n_data, 1, 0x03, 0, off_body, body->len, 0, 0, 8, 0};
    sh[3]            = (elf64_shdr){n_sec, 1, 0x03, 0, off_word, words->len, 0, 0, 8, 0};
    sh[4] = (elf64_shdr){n_rb, 4, 0x40, 0, off_rb, erela_b.len, 6, 2, 8, sizeof(elf64_rela)};
    sh[5] = (elf64_shdr){n_rw, 4, 0x40, 0, off_rw, erela_w.len, 6, 3, 8, sizeof(elf64_rela)};
    sh[6] = (elf64_shdr){n_sym, 2, 0x00, 0, off_sym, symtab.len, 7, 3, 8, sizeof(elf64_sym)};
    sh[7] = (elf64_shdr){n_str, 3, 0x00, 0, off_str, strtab.len, 0, 0, 1, 0};
    sh[8] = (elf64_shdr){n_shs, 3, 0x00, 0, off_shs, shstr.len, 0, 0, 1, 0};
    fwrite(sh, sizeof(sh), 1, out);
    fclose(out);

    free(shstr.data);
    free(strtab.data);
    free(symtab.data);
    free(erela_b.data);
    free(erela_w.data);
    return 0;
}
#endif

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

    buf_t cstr = {0}, body = {0}, words = {0}, brel = {0}, wrel = {0};

    for (word *w = c->current->head; w && w != base_head; w = w->next) {
        if (w->flags & F_HIDDEN) continue;

        uint32_t body_off = (uint32_t)body.len;
        if (w->body) {
            word **ip = (word **)w->body;
            while (*ip) {
                word       *op   = *(ip++);
                const char *name = op->name ? op->name : "";
                if (strcmp(name, "(LIT)") == 0 || strcmp(name, "(BRANCH)") == 0 ||
                    strcmp(name, "(0BRANCH)") == 0 || strcmp(name, "(X?DO)") == 0 ||
                    strcmp(name, "(XLOOP)") == 0 || strcmp(name, "(+XLOOP)") == 0) {
                    uint32_t nm_off = add_str(&cstr, name);
                    push_rel(&brel, body.len, 1, nm_off);
                    buf_u64(&body, nm_off);
                    buf_u64(&body, (uint64_t)(cell)(*(ip++)));
                } else if (strcmp(name, "(S\")") == 0 || strcmp(name, "(.\")") == 0 ||
                           strcmp(name, "(ABORT\")") == 0) {
                    uint32_t nm_off = add_str(&cstr, name);
                    push_rel(&brel, body.len, 1, nm_off);
                    buf_u64(&body, nm_off);
                    const char *s     = (const char *)(*(ip++));
                    uint32_t    s_off = add_str(&cstr, s ? s : "");
                    push_rel(&brel, body.len, 1, s_off);
                    buf_u64(&body, s_off);
                } else {
                    uint32_t nm_off = add_str(&cstr, name);
                    push_rel(&brel, body.len, 1, nm_off);
                    buf_u64(&body, nm_off);
                }
            }
            buf_u64(&body, 0);
        }

        uint32_t w_off    = (uint32_t)words.len;
        uint32_t name_off = add_str(&cstr, w->name);
        uint32_t doc_off  = w->doc ? add_str(&cstr, w->doc) : 0;

        buf_u64(&words, 0); /* next */
        push_rel(&wrel, w_off + 8, 1, name_off);
        buf_u64(&words, name_off);
        if (w->doc) {
            push_rel(&wrel, w_off + 16, 1, doc_off);
            buf_u64(&words, doc_off);
        } else {
            buf_u64(&words, 0);
        }
        push_rel(&wrel, w_off + 24, 0, 0); /* _shm_docol */
        buf_u64(&words, 0);
        if (w->body) {
            push_rel(&wrel, w_off + 32, 2, body_off);
            buf_u64(&words, body_off);
        } else {
            buf_u64(&words, 0);
        }
        buf_u64(&words, (uint64_t)((w->flags & F_IMM) | F_COMPILED));
    }

    buf_align(&cstr, 8);
    buf_align(&body, 8);
    buf_align(&words, 8);

    int rc = write_obj(out_obj, section, &cstr, &body, &words, &brel, &wrel);

    free(cstr.data);
    free(body.data);
    free(words.data);
    free(brel.data);
    free(wrel.data);
    shm_free(c);
    return rc;
}
