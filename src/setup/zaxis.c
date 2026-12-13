/*
 * Z-Axis level conversion for BMX After Dark's setup (zaxis.h): a level from
 * the player's own Aggressive Inline or Dave Mirra Freestyle BMX 2, written
 * as an extra BMX XXX level in a mod. The C form of tools/levels/ai_to_xxx.py
 * and dm2_to_xxx.py, which explain each change. Adapted from Aggro Royale's
 * setup (the same engine, converted the other way).
 */
#include <windows.h>
#include <ctype.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zaxis.h"

/* ---- memory: everything a level needs, freed at once ------------------ */

typedef struct Block {
    struct Block *next;
    size_t used, cap;
    uint8_t data[1];
} Block;

typedef struct {
    Block  *blocks;
    void  **owned;               /* malloc'd buffers (files read) */
    int     nowned, capowned;
    jmp_buf fail;
    char   *err;
    size_t  errn;
} Ctx;

static void fail(Ctx *c, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(c->err, c->errn, fmt, ap);
    va_end(ap);
    longjmp(c->fail, 1);
}

static void *alloc(Ctx *c, size_t n)
{
    Block *b = c->blocks;
    n = (n + 15) & ~(size_t)15;
    if (!b || b->used + n > b->cap) {
        size_t cap = n > (4u << 20) ? n : (4u << 20);
        b = (Block *)malloc(sizeof *b + cap);
        if (!b)
            fail(c, "Out of memory.");
        b->next = c->blocks;
        b->used = 0;
        b->cap = cap;
        c->blocks = b;
    }
    b->used += n;
    return b->data + b->used - n;
}

static void own(Ctx *c, void *p)
{
    if (c->nowned == c->capowned) {
        int cap = c->capowned ? c->capowned * 2 : 16;
        void **grown = (void **)realloc(c->owned, (size_t)cap * sizeof *grown);
        if (!grown) {
            free(p);
            fail(c, "Out of memory.");
        }
        c->owned = grown;
        c->capowned = cap;
    }
    c->owned[c->nowned++] = p;
}

static void ctx_free(Ctx *c)
{
    while (c->blocks) {
        Block *b = c->blocks;
        c->blocks = b->next;
        free(b);
    }
    while (c->nowned)
        free(c->owned[--c->nowned]);
    free(c->owned);
    c->owned = NULL;
    c->capowned = 0;
}

/* ---- files -------------------------------------------------------------- */

int zx_make_dirs(const char *path)
{
    char p[MAX_PATH], *s;
    snprintf(p, sizeof p, "%s", path);
    for (s = p; *s; s++)
        if (*s == '/')
            *s = '\\';
    for (s = p + 3; *s; s++)
        if (*s == '\\') {
            *s = 0;
            CreateDirectoryA(p, NULL);
            *s = '\\';
        }
    CreateDirectoryA(p, NULL);
    return (GetFileAttributesA(p) & FILE_ATTRIBUTE_DIRECTORY) != 0
           && GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}

int zx_write_file(const char *path, const void *data, size_t size)
{
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD wrote = 0;
    int ok;
    if (f == INVALID_HANDLE_VALUE)
        return 0;
    ok = WriteFile(f, data, (DWORD)size, &wrote, NULL) && wrote == (DWORD)size;
    return CloseHandle(f) && ok;
}

void *zx_read_file(const char *path, size_t *size)
{
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    LARGE_INTEGER sz;
    void *buf = NULL;
    DWORD got = 0;

    *size = 0;
    if (f == INVALID_HANDLE_VALUE)
        return NULL;
    if (GetFileSizeEx(f, &sz) && sz.QuadPart >= 0 && sz.QuadPart < (1LL << 31)
        && (buf = malloc(sz.QuadPart ? (size_t)sz.QuadPart : 1)) != NULL
        && ReadFile(f, buf, (DWORD)sz.QuadPart, &got, NULL) && got == (DWORD)sz.QuadPart)
        *size = (size_t)sz.QuadPart;
    else {
        free(buf);
        buf = NULL;
    }
    CloseHandle(f);
    return buf;
}

int zx_remove_tree(const char *path)
{
    char pattern[MAX_PATH], child[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    DWORD attr = GetFileAttributesA(path);

    if (attr == INVALID_FILE_ATTRIBUTES)
        return 1;
    if (!(attr & FILE_ATTRIBUTE_DIRECTORY) || (attr & FILE_ATTRIBUTE_REPARSE_POINT))
        return (attr & FILE_ATTRIBUTE_DIRECTORY) ? RemoveDirectoryA(path) : DeleteFileA(path);
    snprintf(pattern, sizeof pattern, "%s\\*", path);
    h = FindFirstFileA(pattern, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, ".."))
                continue;
            snprintf(child, sizeof child, "%s\\%s", path, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
                SetFileAttributesA(child, fd.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY);
            zx_remove_tree(child);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    return RemoveDirectoryA(path);
}

static uint8_t *read_src(Ctx *c, ArSrc *s, const char *path, size_t *size)
{
    void *p = ar_src_read(s, path, size);
    if (!p)
        fail(c, "Could not read %s from the game.", path);
    own(c, p);
    return (uint8_t *)p;
}

static uint8_t *read_host(Ctx *c, const char *path, size_t *size)
{
    void *p = zx_read_file(path, size);
    if (!p)
        fail(c, "Could not read %s.", path);
    own(c, p);
    return (uint8_t *)p;
}

/* ---- chunks ------------------------------------------------------------- */

typedef struct Chunk Chunk;
typedef struct {
    Chunk *v;
    int    n, cap;
} List;

struct Chunk {
    char           tag[4];
    const uint8_t *data;
    uint32_t       size;
    int            cont;         /* a container: kids, not data */
    List           kids;
};

static int is(const Chunk *k, const char *tag)
{
    return !memcmp(k->tag, tag, 4);
}

static int is_container(const uint8_t *tag)
{
    static const char *const names[] = { "TGEO", "TGPT", "TMTB", "TGIN", "TIVC", "TIVU",
                                         "TIFN", "TIVN", "ZDYN", "ZPVS", "TXRC" };
    size_t i;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (!memcmp(tag, names[i], 4))
            return 1;
    return 0;
}

static void push(Ctx *c, List *l, const Chunk *k)
{
    if (l->n == l->cap) {
        int cap = l->cap ? l->cap * 2 : 8;
        Chunk *v = (Chunk *)alloc(c, (size_t)cap * sizeof *v);
        if (l->n)
            memcpy(v, l->v, (size_t)l->n * sizeof *v);
        l->v = v;
        l->cap = cap;
    }
    l->v[l->n++] = *k;
}

static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }
static int16_t s16(const uint8_t *p) { int16_t v; memcpy(&v, p, 2); return v; }
static double f32(const uint8_t *p) { float v; memcpy(&v, p, 4); return (double)v; }
static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static void put16(uint8_t *p, uint16_t v) { memcpy(p, &v, 2); }
static void putf(uint8_t *p, double v) { float f = (float)v; memcpy(p, &f, 4); }

static void parse(Ctx *c, const uint8_t *d, size_t off, size_t end, List *out, int depth)
{
    if (depth > 64)
        fail(c, "Chunks nest too deeply.");
    while (off + 8 <= end) {
        Chunk k;
        uint32_t size = u32(d + off + 4);
        memset(&k, 0, sizeof k);
        memcpy(k.tag, d + off, 4);
        if (size > end - off - 8)
            fail(c, "A %.4s chunk runs past its parent.", k.tag);
        k.size = size;
        k.data = d + off + 8;
        if (is_container(d + off)) {
            k.cont = 1;
            parse(c, d, off + 8, off + 8 + size, &k.kids, depth + 1);
        }
        push(c, out, &k);
        off += 8 + (size_t)size;
    }
    if (off != end)
        fail(c, "%u stray bytes in a chunk.", (unsigned)(end - off));
}

static size_t list_size(const List *l)
{
    size_t n = 0;
    int i;
    for (i = 0; i < l->n; i++)
        n += 8 + (l->v[i].cont ? list_size(&l->v[i].kids) : l->v[i].size);
    return n;
}

static uint8_t *build(const List *l, uint8_t *p)
{
    int i;
    for (i = 0; i < l->n; i++) {
        const Chunk *k = &l->v[i];
        uint32_t size = (uint32_t)(k->cont ? list_size(&k->kids) : k->size);
        memcpy(p, k->tag, 4);
        put32(p + 4, size);
        p += 8;
        if (k->cont)
            p = build(&k->kids, p);
        else {
            memcpy(p, k->data, size);
            p += size;
        }
    }
    return p;
}

typedef struct {
    List           chunks;
    const uint8_t *tail;
    size_t         tailn;
    int            xxx;
} Form;

static void read_form(Ctx *c, const uint8_t *d, size_t n, const char *name, Form *f)
{
    uint32_t size;
    memset(f, 0, sizeof *f);
    if (n < 8 || memcmp(d, "FORM", 4))
        fail(c, "%s is not a level file of the expected kind.", name);
    size = u32(d + 4);
    if (size > n - 8)
        fail(c, "%s is cut short.", name);
    parse(c, d, 8, 8 + (size_t)size, &f->chunks, 0);
    f->tail = d + 8 + size;
    f->tailn = n - 8 - size;
}

static void write_form(Ctx *c, const char *path, const Form *f)
{
    size_t body = list_size(&f->chunks);
    uint8_t *out = (uint8_t *)alloc(c, 8 + body + f->tailn);
    memcpy(out, "FORM", 4);
    put32(out + 4, (uint32_t)body);
    build(&f->chunks, out + 8);
    if (f->tailn)
        memcpy(out + 8 + body, f->tail, f->tailn);
    if (!zx_write_file(path, out, 8 + body + f->tailn))
        fail(c, "Could not write %s.", path);
}

/* ---- BMX XXX's compression ----------------------------------------------- */

/* LZO1X, written from the format (the LZO libraries are GPL). */
static uint8_t *lzo1x(Ctx *c, const uint8_t *src, size_t srcn, size_t outn)
{
    uint8_t *out = (uint8_t *)alloc(c, outn ? outn : 1);
    size_t ip = 0, op = 0, t = 0;
    enum { LOOP, FIRST, MATCH, DONE } state = LOOP;

#define NEED(k) do { if (ip + (k) > srcn) fail(c, "Compressed data is cut short."); } while (0)
#define LIT(k) do { NEED(k); if (op + (k) > outn) fail(c, "Compressed data is longer than it says."); \
                    memcpy(out + op, src + ip, (k)); op += (k); ip += (k); } while (0)
#define COPY(pos, k) do { size_t _p = (pos), _k = (k); \
                    if (_p >= op || op + _k > outn) fail(c, "Compressed data is damaged."); \
                    while (_k--) out[op++] = out[_p++]; } while (0)
#define LENGTH(tt, base) do { if (!(tt)) { NEED(1); while (src[ip] == 0) { (tt) += 255; ip++; NEED(1); } \
                    (tt) += (base) + src[ip]; ip++; } } while (0)

    NEED(1);
    if (src[0] > 17) {
        t = src[0] - 17u;
        ip = 1;
        LIT(t);
        if (t >= 4)
            state = FIRST;
        else {
            NEED(1);
            t = src[ip++];
            state = MATCH;
        }
    }
    for (;;) {
        if (state == LOOP) {
            NEED(1);
            t = src[ip++];
            if (t >= 16) {
                state = MATCH;
                continue;
            }
            LENGTH(t, 15);
            t += 3;
            LIT(t);
            state = FIRST;
        }
        if (state == FIRST) {
            size_t back;
            NEED(1);
            t = src[ip++];
            if (t >= 16) {
                state = MATCH;
                continue;
            }
            NEED(1);
            back = (1 + 0x0800) + (t >> 2) + ((size_t)src[ip] << 2);
            ip++;
            if (back > op)
                fail(c, "Compressed data is damaged.");
            COPY(op - back, 3);
            state = DONE;
        }
        if (state == MATCH) {
            size_t back;
            if (t >= 64) {
                NEED(1);
                back = 1 + ((t >> 2) & 7) + ((size_t)src[ip] << 3);
                ip++;
                if (back > op)
                    fail(c, "Compressed data is damaged.");
                COPY(op - back, (t >> 5) + 1);
            } else if (t >= 32) {
                t &= 31;
                LENGTH(t, 31);
                NEED(2);
                back = 1 + ((size_t)(src[ip] | src[ip + 1] << 8) >> 2);
                ip += 2;
                if (back > op)
                    fail(c, "Compressed data is damaged.");
                COPY(op - back, t + 2);
            } else if (t >= 16) {
                size_t hi = (t & 8) << 11, d;
                t &= 7;
                LENGTH(t, 7);
                NEED(2);
                d = (size_t)(src[ip] | src[ip + 1] << 8) >> 2;
                ip += 2;
                if (hi + d == 0)
                    break;                              /* end of stream */
                back = hi + d + 0x4000;
                if (back > op)
                    fail(c, "Compressed data is damaged.");
                COPY(op - back, t + 2);
            } else {
                NEED(1);
                back = 1 + (t >> 2) + ((size_t)src[ip] << 2);
                ip++;
                if (back > op)
                    fail(c, "Compressed data is damaged.");
                COPY(op - back, 2);
            }
            state = DONE;
        }
        if (state == DONE) {
            if (ip < 2)
                fail(c, "Compressed data is damaged.");
            t = src[ip - 2] & 3u;
            if (t == 0) {
                state = LOOP;
                continue;
            }
            LIT(t);
            NEED(1);
            t = src[ip++];
            state = MATCH;
        }
    }
    if (op != outn)
        fail(c, "Compressed data: %u bytes out, %u expected.", (unsigned)op, (unsigned)outn);
#undef NEED
#undef LIT
#undef COPY
#undef LENGTH
    return out;
}

static void unwrap(Ctx *c, List *l)
{
    int i;
    for (i = 0; i < l->n; i++) {
        Chunk *k = &l->v[i];
        if (is(k, "ZLZO")) {
            List inner;
            uint32_t size;
            uint8_t *data;
            if (k->cont || k->size < 4)
                fail(c, "A compressed chunk is damaged.");
            size = u32(k->data);
            data = lzo1x(c, k->data + 4, k->size - 4, size);
            memset(&inner, 0, sizeof inner);
            parse(c, data, 0, size, &inner, 0);
            if (!inner.n)
                fail(c, "A compressed chunk is empty.");
            *k = inner.v[0];
        }
        if (k->cont)
            unwrap(c, &k->kids);
    }
}

/* BMX XXX's chunks that Aggressive Inline has no reader for. */
static void drop_xxx(List *l)
{
    static const char *const tags[] = { "TGFV", "ZFPH", "ZFPD", "ZFPT", "ZSCR", "ZSCD", "WSMC", "ZPEC" };
    int i, j, k = 0;
    for (i = 0; i < l->n; i++) {
        int gone = 0;
        for (j = 0; j < (int)(sizeof tags / sizeof tags[0]); j++)
            if (is(&l->v[i], tags[j]))
                gone = 1;
        if (gone)
            continue;
        if (l->v[i].cont)
            drop_xxx(&l->v[i].kids);
        l->v[k++] = l->v[i];
    }
    l->n = k;
}

/* A level file in Aggressive Inline's terms: BMX XXX's decompressed. */
static void read_level_form(Ctx *c, const uint8_t *d, size_t n, const char *name, Form *f)
{
    int i;
    read_form(c, d, n, name, f);
    for (i = 0; i < f->chunks.n; i++)
        if (is(&f->chunks.v[i], "ZLZO"))
            f->xxx = 1;
    if (f->xxx) {
        unwrap(c, &f->chunks);
        drop_xxx(&f->chunks);
        f->tailn = 0;                  /* stale buffer bytes past the FORM */
    }
}

/* Every leaf, depth first; fn rewrites one and returns 1, or returns 0. */
static int walk(Ctx *c, List *l, int (*fn)(Ctx *, Chunk *))
{
    int i, n = 0;
    for (i = 0; i < l->n; i++)
        n += l->v[i].cont ? walk(c, &l->v[i].kids, fn) : fn(c, &l->v[i]);
    return n;
}

static uint8_t *rewrite(Ctx *c, Chunk *k, uint32_t size)
{
    uint8_t *p = (uint8_t *)alloc(c, size ? size : 1);
    k->data = p;
    k->size = size;
    return p;
}

static const Chunk *first(const List *l, const char *tag)
{
    int i;
    for (i = 0; i < l->n; i++)
        if (is(&l->v[i], tag))
            return &l->v[i];
    return NULL;
}


static int mark_water(Ctx *c, List *l, int xxx)
{
    int i, j, k, count = 0;
    uint32_t word = xxx ? 7 : 6;
    for (i = 0; i < l->n; i++) {
        Chunk *geo = &l->v[i];
        const Chunk *head;
        char name[33], squeezed[33];
        int n = 0;
        if (!is(geo, "TGEO") || !geo->cont)
            continue;
        head = first(&geo->kids, "TGHD");
        name[0] = 0;
        if (head && !head->cont) {
            uint32_t a = head->size > 28 ? head->size - 28 : 0;
            if (a > 32)
                a = 32;
            memcpy(name, head->data + 28, a);
            name[a] = 0;
        }
        for (j = 0; name[j]; j++)
            if (name[j] != '_')
                squeezed[n++] = (char)tolower((unsigned char)name[j]);
        squeezed[n] = 0;
        if (!strstr(squeezed, "watersurface"))
            continue;
        for (j = 0; j < geo->kids.n; j++) {
            Chunk *table = &geo->kids.v[j];
            if (!is(table, "TMTB") || !table->cont)
                continue;
            for (k = 0; k < table->kids.n; k++) {
                Chunk *m = &table->kids.v[k];
                if (is(m, "MATI") && !m->cont && m->size > 4 * word) {
                    const uint8_t *old = m->data;
                    uint8_t *p = rewrite(c, m, m->size);
                    memcpy(p, old, m->size);
                    put32(p + 4 * word, 6);              /* BMX water */
                    count++;
                }
            }
        }
    }
    return count;
}

static int mati_dm2(Ctx *c, Chunk *k)
{
    uint32_t w[40];
    uint32_t s, stages;
    uint8_t *p;
    int i;
    if (!is(k, "MATI") || k->size != 156)
        return 0;
    memcpy(w, k->data, 156);
    stages = w[10] < 4 ? w[10] : 4;
    for (s = 0; s < stages; s++) {
        uint32_t *t = &w[11 + 7 * s];
        if (t[4]) {
            /* BMX 2's stage word 0: bits 10-11 / 12-13 address mode U / V
             * (1 = clamp), 0x20 = alpha blend (sub_000A8240); bits 8-11 are
             * not a blend -- read as one, every clamped panorama and logo
             * came out subtractive (mode 4). Here: [1 | blend << 16, clamp
             * U/V in word 1 bits 0/1]; blend 5 = alpha blend. */
            uint32_t clamp = (((t[0] >> 10) & 3) == 1) | (((t[0] >> 12) & 3) == 1) << 1;
            uint32_t blend = t[0] & 0x20 ? 5 : 0;
            t[1] = (t[1] & ~0xFFu) | (t[0] & 0x1C) | clamp;
            t[0] = 1 | (blend << 16);
            t[2] &= 0xFFFF0000u;
            t[5] = 1;
            t[6] = 1;
        }
    }
    /* BMX 2's decals (logos laid on boards) have stage word 3 0x14xxxxxx
     * and lie on the board's own plane; drawn opaque they lose to it. Alpha
     * blend (5) draws them after the opaque pass, over the board. */
    if (w[10] && w[14] >> 24 == 0x14)
        w[11] = 1 | (5u << 16);
    p = rewrite(c, k, 160);
    put32(p, w[0]);
    put32(p + 4, w[15]);
    for (i = 1; i < 39; i++)
        put32(p + 4 * (i + 1), w[i]);
    return 1;
}

/* TGCI: BMX 2's collision tree (leaves inline) in Aggressive Inline's
 * layout (8-byte leaves into face lists after the nodes). */
typedef struct {
    int      leaf;
    uint8_t  kind;
    int16_t  split;
    int      a, b, li;
} CiNode;

typedef struct {
    const uint8_t *data;
    size_t         size;
    CiNode        *nodes;
    int            nn, capn;
    const uint8_t **faces;       /* each leaf's u16 face numbers */
    uint16_t      *counts;
    int            nl, capl;
} CiTree;

static int ci_emit(Ctx *c, CiTree *t, uint32_t i, int depth)
{
    size_t at = 4 * (size_t)i;
    int me;
    if (depth > 200 || at + 4 > t->size)
        fail(c, "A collision tree is damaged.");
    if (t->nn == t->capn) {
        int cap = t->capn ? t->capn * 2 : 64;
        CiNode *v = (CiNode *)alloc(c, (size_t)cap * sizeof *v);
        if (t->nn)
            memcpy(v, t->nodes, (size_t)t->nn * sizeof *v);
        t->nodes = v;
        t->capn = cap;
    }
    me = t->nn++;
    memset(&t->nodes[me], 0, sizeof t->nodes[me]);
    if (t->data[at] == 0) {
        uint16_t n = u16(t->data + at + 2);
        if (at + 4 + 2 * (size_t)n > t->size)
            fail(c, "A collision tree is damaged.");
        if (t->nl == t->capl) {
            int cap = t->capl ? t->capl * 2 : 64;
            const uint8_t **f = (const uint8_t **)alloc(c, (size_t)cap * sizeof *f);
            uint16_t *cn = (uint16_t *)alloc(c, (size_t)cap * sizeof *cn);
            if (t->nl) {
                memcpy(f, t->faces, (size_t)t->nl * sizeof *f);
                memcpy(cn, t->counts, (size_t)t->nl * sizeof *cn);
            }
            t->faces = f;
            t->counts = cn;
            t->capl = cap;
        }
        t->nodes[me].leaf = 1;
        t->nodes[me].li = t->nl;
        t->faces[t->nl] = t->data + at + 4;
        t->counts[t->nl] = n;
        t->nl++;
    } else {
        int a, b;
        if (at + 8 > t->size)
            fail(c, "A collision tree is damaged.");
        t->nodes[me].kind = t->data[at];
        t->nodes[me].split = s16(t->data + at + 2);
        a = ci_emit(c, t, u16(t->data + at + 4), depth + 1);
        b = ci_emit(c, t, u16(t->data + at + 6), depth + 1);
        t->nodes[me].a = a;
        t->nodes[me].b = b;
    }
    return me;
}

static int tgci(Ctx *c, Chunk *k)
{
    CiTree t;
    uint32_t ident, size, pos;
    size_t total;
    uint8_t *p, *o;
    int i;
    if (!is(k, "TGCI") || k->size < 8)
        return 0;
    ident = u32(k->data);
    size = u32(k->data + 4);
    if (size > k->size - 8)
        size = k->size - 8;
    memset(&t, 0, sizeof t);
    t.data = k->data + 8;
    t.size = size;
    ci_emit(c, &t, 0, 0);
    total = (size_t)t.nn * 8;
    for (i = 0; i < t.nl; i++)
        total += 2 * (size_t)t.counts[i];
    p = rewrite(c, k, (uint32_t)(8 + total));
    put32(p, ident);
    put32(p + 4, (uint32_t)total);
    o = p + 8;
    pos = (uint32_t)t.nn * 4;            /* the face lists' start, in u16s */
    {
        uint32_t *starts = (uint32_t *)alloc(c, (size_t)(t.nl ? t.nl : 1) * sizeof *starts);
        for (i = 0; i < t.nl; i++) {
            starts[i] = pos;
            pos += t.counts[i];
        }
        for (i = 0; i < t.nn; i++, o += 8) {
            const CiNode *n = &t.nodes[i];
            memset(o, 0, 8);
            if (n->leaf) {
                put16(o + 2, t.counts[n->li]);
                put32(o + 4, starts[n->li]);
            } else {
                o[0] = n->kind;
                put16(o + 2, (uint16_t)n->split);
                put16(o + 4, (uint16_t)(2 * n->a));
                put16(o + 6, (uint16_t)(2 * n->b));
            }
        }
    }
    for (i = 0; i < t.nl; i++) {
        memcpy(o, t.faces[i], 2 * (size_t)t.counts[i]);
        o += 2 * (size_t)t.counts[i];
    }
    return 1;
}

static int tgih(Ctx *c, Chunk *k)
{
    const uint8_t *old;
    uint8_t *p;
    if (!is(k, "TGIH") || k->size != 108)
        return 0;
    old = k->data;
    p = rewrite(c, k, 112);
    memcpy(p, old, 76);
    memset(p + 76, 0, 4);
    memcpy(p + 80, old + 76, 32);
    return 1;
}


#define SDPT_ENV   0x0C136653u
#define SDPT_PATH  0x06E53984u
#define SDPT_SPAWN 0x005846BEu

/* The ELF (PJW) hash of an upper-cased name. */
static uint32_t name_hash(const char *s)
{
    uint32_t h = 0, g;
    for (; *s; s++) {
        h = (h << 4) + (uint8_t)toupper((unsigned char)*s);
        g = h & 0xF0000000u;
        if (g)
            h ^= g >> 24;
        h &= ~g;
    }
    return h;
}

/* ---- collectibles --------------------------------------------------------- */

static int is_collectible(const Chunk *k)
{
    static const char *const prefixes[] = {
        "pickup", "coin", "animobj_pickup", "dynamics_letter_",
        "chip", "banana", "doughnut", "fourty", "lunchbox", "dollarsign",
        "bikepart", "boombox", "boom_box", "musicnote", "soundwave",
        "rotatebox", "innerglow", "outerglow", "checkpoint_", "ball_0" };
    const Chunk *head;
    char name[256];
    uint32_t at, n, i;
    if (!is(k, "TGIN") || !k->cont || !(head = first(&k->kids, "TGIH")) || head->cont)
        return 0;
    at = head->size == 112 ? 80 : 76;
    if (head->size <= at)
        return 0;
    for (n = 0; at + n < head->size && n < sizeof name - 1 && head->data[at + n]; n++)
        name[n] = (char)tolower(head->data[at + n]);
    name[n] = 0;
    for (i = 0; i < sizeof prefixes / sizeof prefixes[0]; i++)
        if (!strncmp(name, prefixes[i], strlen(prefixes[i])))
            return 1;
    return 0;
}

/* ---- a level --------------------------------------------------------------- */

static int ext_is(const char *name, const char *ext)
{
    const char *dot = strrchr(name, '.');
    return dot && !_stricmp(dot, ext);
}

static int by_name(const void *a, const void *b)
{
    return strcmp(((const ArSrcEntry *)a)->name, ((const ArSrcEntry *)b)->name);
}


/* ---- Aggressive Inline into BMX XXX ---------------------------------------- */

/* Surfaces: Aggressive Inline 0 general, 1 wood, 2 metal, 3 pipe, 4 grass,
 * 5 water, A brick and rock, D wet spot; BMX (both games) 0 general, 1
 * metal, 2 wood, 3 sheet metal, 4 brick, 5 grass, 6 water, 7 shallow. */
static uint32_t surface_from_ai(uint32_t v)
{
    switch (v) {
    case 1: return 2;
    case 2: return 1;
    case 3: return 3;
    case 4: return 5;
    case 5: return 6;
    case 0xA: return 4;
    default: return 0;
    }
}

static int mati_ai(Ctx *c, Chunk *k)
{
    const uint8_t *old;
    uint8_t *p;
    if (!is(k, "MATI") || k->size != 160)
        return 0;
    old = k->data;
    p = rewrite(c, k, 160);
    memcpy(p, old, 160);
    put32(p + 28, surface_from_ai(u32(old + 28)));
    return 1;
}

/* TGFE/TGFT: Aggressive Inline's 24- and 28-byte records narrowed to the
 * BMX games' 8 ([hash, flags]) and 12 ([hash, 0, type, 0x32, 0, 0]). AI's
 * ground type 0xD is BMX's plain 0. */
static int narrow_attrs(Ctx *c, Chunk *k)
{
    uint32_t head, entries, kind, width, count, new_w, r;
    size_t start;
    const uint8_t *old;
    uint8_t *p;
    int edges = is(k, "TGFE");
    if ((!edges && !is(k, "TGFT")) || k->size < 8)
        return 0;
    head = u32(k->data);
    entries = u32(k->data + 4);
    kind = head & 0xF;
    width = (head >> 4) & 0x3FF;
    count = head >> 14;
    if (width != (edges ? 24u : 28u))
        return 0;
    new_w = edges ? 8 : 12;
    start = 8 + ((2 * (size_t)entries + 15) & ~(size_t)15);
    if (start > k->size || start + (size_t)count * width > k->size)
        fail(c, "A grind/vert table is cut short.");
    old = k->data;
    p = rewrite(c, k, (uint32_t)(start + (size_t)count * new_w));
    memcpy(p, old, start);
    put32(p, kind | (new_w << 4) | (count << 14));
    for (r = 0; r < count; r++) {
        const uint8_t *rec = old + start + (size_t)r * width;
        uint8_t *o = p + start + (size_t)r * new_w;
        memset(o, 0, new_w);
        put32(o, u32(rec));
        if (edges)
            put32(o + 4, u32(rec + 8));
        else {
            uint32_t t = u32(rec + 12);
            o[8] = (uint8_t)(t <= 3 ? t : 0);
            o[9] = 0x32;
        }
    }
    return 1;
}

/* SDPT: the environment cut to BMX's two distances (fog start, fog end);
 * path nodes widened from AI's six links (80 bytes) or BMX 2's eleven (100)
 * to BMX XXX's eleven plus a path word (104; 0 here). */
static int sdpt_xxx(Ctx *c, Chunk *k)
{
    uint32_t kind;
    const uint8_t *old;
    uint8_t *p;
    if (!is(k, "SDPT") || k->size < 0x2C)
        return 0;
    kind = u32(k->data + 4);
    old = k->data;
    if (kind == SDPT_ENV && k->size == 72) {
        p = rewrite(c, k, 64);
        memcpy(p, old, 56);
        memcpy(p + 56, old + 60, 8);                 /* fog start, fog end */
        return 1;
    }
    if (kind == SDPT_PATH && k->size == 80) {
        p = rewrite(c, k, 104);
        memset(p, 0, 104);
        memcpy(p, old, 80);
        return 1;
    }
    if (kind == SDPT_PATH && k->size == 100) {
        p = rewrite(c, k, 104);
        memcpy(p, old, 100);
        memset(p + 100, 0, 4);
        return 1;
    }
    return 0;
}

/* The data point kinds BMX XXX's own levels use, every one of them. */
static int xxx_kind(uint32_t kind)
{
    static const uint32_t known[] = {
        0x005846BEu, 0x01A62423u, 0x020F5896u, 0x0320F5B6u, 0x037B56C5u, 0x0422B9CEu,
        0x0468D10Eu, 0x06E53984u, 0x06E6932Au, 0x0C136653u, 0x0D9A3A22u, 0x0E482A04u,
    };
    size_t i;
    for (i = 0; i < sizeof known / sizeof known[0]; i++)
        if (known[i] == kind)
            return 1;
    return 0;
}

/* AI's start: the instance of SCRIPTOBJ_PLAYERONE (TGIH word 15 its geometry
 * hash; rotation at 8 stored y, x, z, w; position at 24). */
typedef struct {
    int    found;
    float  pos[3], rot[4];
} AiStart;

static void ai_start(const List *ins, AiStart *s)
{
    uint32_t want = name_hash("SCRIPTOBJ_PLAYERONE");
    int i, j;
    memset(s, 0, sizeof *s);
    for (i = 0; i < ins->n && !s->found; i++) {
        const Chunk *obj = &ins->v[i];
        if (!is(obj, "TGIN") || !obj->cont)
            continue;
        for (j = 0; j < obj->kids.n; j++) {
            const Chunk *h = &obj->kids.v[j];
            if (is(h, "TGIH") && !h->cont && h->size >= 36 && u32(h->data + 60) == want) {
                float y, x, z, w;
                memcpy(&y, h->data + 8, 4);
                memcpy(&x, h->data + 12, 4);
                memcpy(&z, h->data + 16, 4);
                memcpy(&w, h->data + 20, 4);
                s->rot[0] = x; s->rot[1] = y; s->rot[2] = z; s->rot[3] = w;
                memcpy(s->pos, h->data + 24, 12);
                s->found = 1;
                break;
            }
        }
    }
}

/* BMX XXX's own start point, PLAYERONE (an SDPT of type SDPT_SPAWN, 48
 * bytes), from the player's The Bronx: the template the added one copies. */
static Chunk spawn_template(Ctx *c, const char *xxx_dir)
{
    char path[MAX_PATH];
    const uint8_t *d;
    size_t size;
    Form f;
    uint32_t want = name_hash("PLAYERONE");
    int i;
    snprintf(path, sizeof path, "%s\\media\\assets\\levels\\CHL_MULY\\CHL_MULY.DAT", xxx_dir);
    d = read_host(c, path, &size);
    read_level_form(c, d, size, "CHL_MULY.DAT", &f);
    for (i = 0; i < f.chunks.n; i++) {
        const Chunk *k = &f.chunks.v[i];
        if (is(k, "SDPT") && !k->cont && k->size >= 0x2C &&
            u32(k->data + 4) == SDPT_SPAWN && u32(k->data + 8) == want)
            return *k;
    }
    fail(c, "BMX XXX's The Bronx has no PLAYERONE start point.");
    return f.chunks.v[0];
}

/* ---- a level ---------------------------------------------------------------- */

/* The files every BMX XXX level folder has that the other games' lack:
 * Rampage's (the smallest) animation, cut-scene and model libraries. */
static const char *const XXX_EXTRAS[] = { "anims.zal", "cutcomp.zal", "cutscene.zal", "models.zal" };
static const char OBJECTIVES[] = "/*\r\n *\tImported level: free riding, no objectives.\r\n */\r\n";

static void convert_level(Ctx *c, ArSrc *src, const char *src_dir, const char *dst_dir,
                          const char *folder, int from_ai, const char *xxx_dir)
{
    ArSrcEntry *names;
    int n, i;
    char path[MAX_PATH * 2], dst[MAX_PATH];
    const uint8_t *d;
    size_t size;
    AiStart start;

    names = ar_src_list(src, src_dir, &n);
    if (!names)
        fail(c, "The game has no folder %s.", src_dir);
    own(c, names);
    qsort(names, (size_t)n, sizeof *names, by_name);
    if (!zx_make_dirs(dst_dir))
        fail(c, "Could not create %s.", dst_dir);

    memset(&start, 0, sizeof start);
    if (from_ai)
        for (i = 0; i < n; i++) {
            Form f;
            if (names[i].dir || !ext_is(names[i].name, ".INS"))
                continue;
            snprintf(path, sizeof path, "%s/%s", src_dir, names[i].name);
            d = read_src(c, src, path, &size);
            read_form(c, d, size, names[i].name, &f);
            ai_start(&f.chunks, &start);
        }

    for (i = 0; i < n; i++) {
        const char *name = names[i].name;
        Form f;
        if (names[i].dir)
            continue;
        snprintf(path, sizeof path, "%s/%s", src_dir, name);
        if (ext_is(name, ".ZIT"))                  /* the scene, by the folder's name */
            snprintf(dst, sizeof dst, "%s\\%s.ZIT", dst_dir, folder);
        else
            snprintf(dst, sizeof dst, "%s\\%s", dst_dir, name);
        if (!(ext_is(name, ".GEO") || ext_is(name, ".INS") || ext_is(name, ".DAT") ||
              ext_is(name, ".TXR") || ext_is(name, ".ZIT")))
            continue;                               /* exporter logs, scripts: not needed */
        d = read_src(c, src, path, &size);
        if (ext_is(name, ".GEO")) {
            read_form(c, d, size, name, &f);
            if (from_ai) {
                walk(c, &f.chunks, mati_ai);
                walk(c, &f.chunks, narrow_attrs);
            } else {
                mark_water(c, &f.chunks, 0);
                walk(c, &f.chunks, mati_dm2);
                walk(c, &f.chunks, tgci);
            }
            write_form(c, dst, &f);
        } else if (ext_is(name, ".INS")) {
            int k, m = 0;
            read_form(c, d, size, name, &f);
            if (!from_ai)
                walk(c, &f.chunks, tgih);
            for (k = 0; k < f.chunks.n; k++)
                if (!is_collectible(&f.chunks.v[k]))
                    f.chunks.v[m++] = f.chunks.v[k];
            f.chunks.n = m;
            write_form(c, dst, &f);
        } else if (ext_is(name, ".DAT")) {
            int k, m = 0;
            read_form(c, d, size, name, &f);
            walk(c, &f.chunks, sdpt_xxx);
            /* BMX 2's visibility sets, and data points of a kind no BMX XXX
             * level has (some of AI's crash it at the start of a ride). */
            for (k = 0; k < f.chunks.n; k++) {
                const Chunk *e = &f.chunks.v[k];
                if ((!from_ai && is(e, "ZPVS")) ||
                    (is(e, "SDPT") && !e->cont && e->size >= 8 && !xxx_kind(u32(e->data + 4))))
                    continue;
                f.chunks.v[m++] = *e;
            }
            f.chunks.n = m;
            if (from_ai && start.found) {
                Chunk sp = spawn_template(c, xxx_dir);
                uint8_t *p = alloc(c, sp.size);
                memcpy(p, sp.data, sp.size);
                memcpy(p + 0x10, start.pos, 12);
                memcpy(p + 0x1C, start.rot, 16);
                sp.data = p;
                push(c, &f.chunks, &sp);
            }
            write_form(c, dst, &f);
        } else if (!zx_write_file(dst, d, size))
            fail(c, "Could not write %s.", dst);
    }
    if (from_ai && !start.found)
        setup_log("    (no start point: the rider starts at the level's centre)");

    for (i = 0; i < (int)(sizeof XXX_EXTRAS / sizeof XXX_EXTRAS[0]); i++) {
        snprintf(path, sizeof path, "%s\\media\\assets\\levels\\CMP_RMPG\\%s", xxx_dir, XXX_EXTRAS[i]);
        d = read_host(c, path, &size);
        snprintf(dst, sizeof dst, "%s\\%s", dst_dir, XXX_EXTRAS[i]);
        if (!zx_write_file(dst, d, size))
            fail(c, "Could not write %s.", dst);
    }
    snprintf(dst, sizeof dst, "%s\\objctv.txt", dst_dir);
    if (!zx_write_file(dst, OBJECTIVES, sizeof OBJECTIVES - 1))
        fail(c, "Could not write %s.", dst);
}

/* A line in the mod's levels.txt, "NAME | FOLDER", replacing one for the
 * same folder. */
static int add_level(const char *mod, const char *display, const char *folder)
{
    char path[MAX_PATH], line[1024], kept[64][512];
    int n = 0, i;
    FILE *f;

    snprintf(path, sizeof path, "%s\\levels.txt", mod);
    f = fopen(path, "r");
    if (f) {
        while (fgets(line, sizeof line, f) && n < 63) {
            char *bar, *s, *e;
            line[strcspn(line, "\r\n")] = 0;
            for (s = line; *s == ' ' || *s == '\t'; s++)
                ;
            if (!*s || line[0] == '#')
                continue;
            bar = strchr(line, '|');
            if (bar) {
                for (s = bar + 1; *s == ' ' || *s == '\t'; s++)
                    ;
                for (e = s + strlen(s); e > s && (e[-1] == ' ' || e[-1] == '\t'); e--)
                    ;
                if ((size_t)(e - s) == strlen(folder) && !_strnicmp(s, folder, strlen(folder)))
                    continue;
            }
            snprintf(kept[n++], sizeof kept[0], "%s", line);
        }
        fclose(f);
    }
    f = fopen(path, "w");
    if (!f)
        return 0;
    fprintf(f, "# Levels this mod adds to the level select: NAME | FOLDER below assets/levels\n");
    for (i = 0; i < n; i++)
        fprintf(f, "%s\n", kept[i]);
    fprintf(f, "%s | %s\n", display, folder);
    return fclose(f) == 0;
}

int zx_port_level(ArSrc *src, int from_ai, const char *level, const char *folder,
                  const char *mod_dir, const char *display, const char *xxx_dir,
                  char *err, size_t errn)
{
    static Ctx c;                /* one level at a time */
    char src_dir[MAX_PATH], dst[MAX_PATH];
    ArSrcEntry *levels;
    int n, i;

    memset(&c, 0, sizeof c);
    c.err = err;
    c.errn = errn;
    if (setjmp(c.fail)) {
        ctx_free(&c);
        return 0;
    }
    levels = ar_src_list(src, "media/assets/levels", &n);
    if (!levels)
        fail(&c, "The game has no media/assets/levels folder.");
    own(&c, levels);
    for (i = 0; i < n; i++)
        if (levels[i].dir && !_stricmp(levels[i].name, level))
            break;
    if (i == n)
        fail(&c, "The game has no level %s.", level);
    snprintf(src_dir, sizeof src_dir, "media/assets/levels/%s", levels[i].name);
    snprintf(dst, sizeof dst, "%s\\media\\assets\\levels\\%s", mod_dir, folder);
    convert_level(&c, src, src_dir, dst, folder, from_ai, xxx_dir);
    if (!add_level(mod_dir, display, folder))
        fail(&c, "Could not write %s\\levels.txt.", mod_dir);
    ctx_free(&c);
    return 1;
}

/* mods\!levels-scene\media\Scene.txt: the player's BMX XXX Scene.txt with a
 * "local.<FOLDER>" scene for every level in every mod's levels.txt, put
 * before its closing END. ("!" sorts first, so the game takes this
 * Scene.txt over any other mod's.) Removed when no level is added. */
#define SCENE_MOD "!levels-scene"

int zx_build_scene(const char *mods_dir, const char *xxx_dir, char *err, size_t errn)
{
    char path[MAX_PATH], line[1024], folders[128][32], *text, *end, *out, mod_dir[MAX_PATH];
    size_t size, len;
    int n = 0, i;
    FILE *f;
    WIN32_FIND_DATAA fd;
    HANDLE h;

    snprintf(mod_dir, sizeof mod_dir, "%s\\" SCENE_MOD, mods_dir);
    snprintf(path, sizeof path, "%s\\*", mods_dir);
    h = FindFirstFileA(path, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == '.' ||
                fd.cFileName[0] == '_' || fd.cFileName[0] == '!')
                continue;
            snprintf(path, sizeof path, "%s\\%s\\levels.txt", mods_dir, fd.cFileName);
            f = fopen(path, "r");
            if (!f)
                continue;
            while (fgets(line, sizeof line, f) && n < 128) {
            char *bar = strchr(line, '|'), *s, *e;
            if (line[0] == '#' || !bar)
                continue;
            for (s = bar + 1; *s == ' ' || *s == '\t'; s++)
                ;
            for (e = s; *e && *e != ' ' && *e != '\t' && *e != '\r' && *e != '\n'; e++)
                ;
            if (e > s && (size_t)(e - s) < sizeof folders[0]) {
                memcpy(folders[n], s, (size_t)(e - s));
                folders[n++][e - s] = 0;
            }
            }
            fclose(f);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    if (!n) {
        zx_remove_tree(mod_dir);
        return 0;
    }
    {
        char from[MAX_PATH];
        snprintf(from, sizeof from, "%s\\media\\Scene.txt", xxx_dir);
        text = zx_read_file(from, &size);
    }
    if (!text) {
        snprintf(err, errn, "BMX XXX has no media\\Scene.txt.");
        return -1;
    }
    for (end = text + size; end > text && (end[-1] == '\r' || end[-1] == '\n' || end[-1] == ' ' ||
                                           end[-1] == '\t' || end[-1] == 0); end--)
        ;
    if (end - text < 3 || _strnicmp(end - 3, "END", 3)) {
        free(text);
        snprintf(err, errn, "BMX XXX's Scene.txt does not end with END.");
        return -1;
    }
    end -= 3;
    len = (size_t)(end - text);
    out = malloc(size + (size_t)n * 160 + 64);
    if (!out) {
        free(text);
        snprintf(err, errn, "Out of memory.");
        return -1;
    }
    memcpy(out, text, len);
    len += (size_t)sprintf(out + len, "// imported levels\r\n");
    for (i = 0; i < n; i++)
        len += (size_t)sprintf(out + len, "SCENE\r\n{\r\n\tNAME\t\"local.%s\"\r\n"
                               "\tFILE\t\"assets\\levels\\%s\\%s.zit\"\r\n}\r\n", folders[i], folders[i], folders[i]);
    len += (size_t)sprintf(out + len, "\r\nEND\r\n");
    free(text);
    snprintf(path, sizeof path, "%s\\media", mod_dir);
    zx_make_dirs(path);
    snprintf(path, sizeof path, "%s\\media\\Scene.txt", mod_dir);
    i = zx_write_file(path, out, len);
    free(out);
    if (!i) {
        snprintf(err, errn, "Could not write %s.", path);
        return -1;
    }
    return n;
}
