#include "wallfile.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t le32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t be32(const unsigned char *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint64_t be64(const unsigned char *p) { return (uint64_t)be32(p) << 32 | be32(p + 4); }
static int at(FILE *f, uint64_t where, void *into, size_t n) { return !fseek(f, (long)where, SEEK_SET) && fread(into, 1, n, f) == n; }

/// Where data.unity3d starts in the apk. It has to be stored without compression, which it always is.
static uint64_t in_zip(FILE *f, const char *name)
{
    unsigned char tail[65557 > 4096 ? 4096 : 65557], h[46];
    if (fseek(f, 0, SEEK_END)) return 0;
    uint64_t size = (uint64_t)ftell(f), n = size < sizeof tail ? size : sizeof tail;
    if (!at(f, size - n, tail, n)) return 0;
    int64_t e = -1;
    for (int64_t i = (int64_t)n - 22; i >= 0; i--) if (le32(tail + i) == 0x06054b50) { e = i; break; }
    if (e < 0) return 0;
    uint32_t count = tail[e + 10] | tail[e + 11] << 8, dir = le32(tail + e + 16);
    uint64_t p = dir;
    size_t want = strlen(name);
    char got[300];
    for (uint32_t i = 0; i < count; i++) {
        if (!at(f, p, h, 46) || le32(h) != 0x02014b50) return 0;
        uint32_t nl = h[28] | h[29] << 8, xl = h[30] | h[31] << 8, cl = h[32] | h[33] << 8, method = h[10] | h[11] << 8, local = le32(h + 42);
        if (nl == want && nl < sizeof got && at(f, p + 46, got, nl) && !memcmp(got, name, nl)) {
            unsigned char l[30];
            if (method != 0 || !at(f, local, l, 30) || le32(l) != 0x04034b50) return 0;
            return (uint64_t)local + 30 + (l[26] | l[27] << 8) + (l[28] | l[29] << 8);
        }
        p += 46 + nl + xl + cl;
    }
    return 0;
}

/// LZ4, one block. Returns how many bytes came out, or -1.
static int unlz4(const unsigned char *in, int n, unsigned char *out, int room)
{
    int i = 0, o = 0;
    while (i < n) {
        int token = in[i++], lit = token >> 4, len = token & 15;
        if (lit == 15) { int b; do { if (i >= n) return -1; b = in[i++]; lit += b; } while (b == 255); }
        if (i + lit > n || o + lit > room) return -1;
        memcpy(out + o, in + i, lit); i += lit; o += lit;
        if (i >= n) break;                                   // the last one has only literals
        if (i + 2 > n) return -1;
        int back = in[i] | in[i + 1] << 8; i += 2;
        if (len == 15) { int b; do { if (i >= n) return -1; b = in[i++]; len += b; } while (b == 255); }
        len += 4;
        if (!back || back > o || o + len > room) return -1;
        for (int k = 0; k < len; k++, o++) out[o] = out[o - back];
    }
    return o;
}

typedef struct { FILE *f; uint64_t data; int blocks; uint32_t *usize, *csize; uint16_t *flags; unsigned char *info; int info_n, nodes_at; } Bundle;

static int bundle_open(Bundle *b, FILE *f, uint64_t start)
{
    unsigned char h[128];
    memset(b, 0, sizeof *b);
    b->f = f;
    if (!at(f, start, h, sizeof h) || memcmp(h, "UnityFS", 8) || be32(h + 8) != 6) return 0;
    int o = 12;
    for (int k = 0; k < 2; k++) { while (o < 100 && h[o]) o++; o++; }           // two names of versions
    if (o > 100) return 0;
    uint32_t cb = be32(h + o + 8), ub = be32(h + o + 12), fl = be32(h + o + 16);
    o += 20;
    if ((fl & 0x80) || cb > (1 << 24) || ub > (1 << 26)) return 0;             // the list at the end of the file: not this game
    unsigned char *c = malloc(cb);
    b->info = malloc(ub);
    int ok = c && b->info && at(f, start + o, c, cb);
    if (ok) { if ((fl & 63) == 0 && cb == ub) memcpy(b->info, c, ub); else ok = (fl & 63) >= 2 && unlz4(c, (int)cb, b->info, (int)ub) == (int)ub; }
    free(c);
    if (!ok) return 0;
    b->info_n = (int)ub;
    b->data = start + o + cb;
    b->blocks = (int)be32(b->info + 16);
    if (b->blocks < 1 || b->blocks > 1000000 || 20 + b->blocks * 10 + 4 > b->info_n) return 0;
    b->usize = malloc(b->blocks * 4); b->csize = malloc(b->blocks * 4); b->flags = malloc(b->blocks * 2);
    if (!b->usize || !b->csize || !b->flags) return 0;
    for (int i = 0; i < b->blocks; i++) { const unsigned char *p = b->info + 20 + i * 10; b->usize[i] = be32(p); b->csize[i] = be32(p + 4); b->flags[i] = (uint16_t)(p[8] << 8 | p[9]); }
    b->nodes_at = 20 + b->blocks * 10;
    return 1;
}
static void bundle_close(Bundle *b) { free(b->usize); free(b->csize); free(b->flags); free(b->info); }

/// Where this file of the game starts in the unpacked data, 0 = not there.
static int bundle_node(const Bundle *b, const char *name, uint64_t *off, uint64_t *size)
{
    int p = b->nodes_at, n = (int)be32(b->info + p);
    p += 4;
    for (int i = 0; i < n && p + 21 < b->info_n; i++) {
        const char *path = (const char *)b->info + p + 20;
        size_t l = strnlen(path, b->info_n - p - 20);
        if (!strcmp(path, name)) { *off = be64(b->info + p); *size = be64(b->info + p + 8); return 1; }
        p += 20 + (int)l + 1;
    }
    return 0;
}

static int bundle_read(const Bundle *b, uint64_t off, unsigned char *into, size_t n)
{
    uint64_t uo = 0, co = b->data;
    unsigned char *in = malloc(1 << 18), *out = malloc(1 << 18);
    int ok = in && out;
    for (int i = 0; ok && i < b->blocks && uo < off + n; i++) {
        uint32_t u = b->usize[i], c = b->csize[i];
        if (uo + u > off) {
            if (u > (1 << 18) || c > (1 << 18) || !at(b->f, co, in, c)) { ok = 0; break; }
            const unsigned char *d = in;
            int kind = b->flags[i] & 63;
            if (kind == 2 || kind == 3) { if (unlz4(in, (int)c, out, (int)u) != (int)u) { ok = 0; break; } d = out; }
            else if (kind != 0 || c != u) { ok = 0; break; }
            uint64_t a = off > uo ? off - uo : 0, e = off + n - uo < u ? off + n - uo : u;
            memcpy(into + (uo + a - off), d + a, (size_t)(e - a));
        }
        uo += u; co += c;
    }
    free(in); free(out);
    return ok && uo >= off + n;
}

static float half(uint16_t h)
{
    uint32_t s = (uint32_t)(h >> 15) << 31, e = h >> 10 & 31, m = h & 1023, v;
    if (!e) { if (!m) v = s; else { e = 1; while (!(m & 1024)) { m <<= 1; e--; } v = s | (e + 112) << 23 | (m & 1023) << 13; } }
    else v = s | (e == 31 ? 255u : e + 112) << 23 | m << 13;
    float f; memcpy(&f, &v, 4); return f;
}

void wallfile_free(WallMesh *m) { free(m->pos); free(m->uv); free(m->tri); memset(m, 0, sizeof *m); }

// ---- finding a shape in one of the game's files by its name. Nothing is known beforehand but how the game's engine writes a shape down ----

typedef struct { int verts, idx; uint64_t i_at, v_at; char res[64]; } MeshAt;       // i_at: in this file. v_at: in the file called res

/// The next shape with this name at or after "from". 0 = no more.
static int mesh_find(const unsigned char *d, size_t n, const char *name, size_t from, MeshAt *m, size_t *found)
{
    size_t l = strlen(name), pad = (l + 3) & ~(size_t)3;
    for (size_t at_ = from; at_ + 4 + pad + 400 < n; at_++) {
        if (d[at_] != l || d[at_ + 1] || d[at_ + 2] || d[at_ + 3] || memcmp(d + at_ + 4, name, l)) continue;
        int zero = 1;
        for (size_t k = l; k < pad; k++) zero &= !d[at_ + 4 + k];
        if (!zero) continue;
        size_t p = at_ + 4 + pad;
        #define NEED(x) if (p + (x) > n) continue
        #define U32 le32(d + p)
        NEED(4); uint32_t sub = U32; if (sub < 1 || sub > 16) continue;
        p += 4 + sub * 48;
        NEED(36);
        int plain = 1;
        for (int k = 0; k < 9; k++) if (k != 6 && le32(d + p + k * 4)) plain = 0;       // no shapes to blend, no bones (the seventh is only a number)
        if (!plain) continue;
        p += 36 + 4;                                         // and four small switches
        NEED(8); if (U32) continue;                          // short numbers for the triangles
        p += 4;
        uint32_t isz = U32; p += 4;
        if (isz < 6 || isz > (1u << 26) || isz % 6) continue;
        m->i_at = p; m->idx = (int)(isz / 2);
        p += isz; p = (p + 3) & ~(size_t)3;
        NEED(8); uint32_t vc = U32, ch = le32(d + p + 4); p += 8;
        if (vc < 3 || vc > 400000 || ch > 32) continue;
        p += ch * 4;
        NEED(4); uint32_t ds = U32; p += 4; if (ds > (1u << 26)) continue; p += ds; p = (p + 3) & ~(size_t)3;
        int bad = 0;
        for (int k = 0; k < 10 && !bad; k++) {               // the packed way of writing it down: ten lists, all empty here
            int floats = k < 4 || k == 7;
            NEED(floats ? 20 : 12);
            p += floats ? 12 : 4;
            uint32_t c = U32; p += 4;
            if (c > (1u << 26)) { bad = 1; break; }
            p += c; p = (p + 3) & ~(size_t)3;
            p += 4;
        }
        if (bad) continue;
        p += 4 + 24 + 4;                                     // one more number, the box around it, what it is used for
        for (int k = 0; k < 2 && !bad; k++) { NEED(4); uint32_t c = U32; p += 4; if (c > (1u << 28)) { bad = 1; break; } p += c; p = (p + 3) & ~(size_t)3; }       // what you bump into, worked out beforehand
        if (bad) continue;
        p += 8;
        NEED(12); uint32_t off = U32, size = le32(d + p + 4), pl = le32(d + p + 8); p += 12;
        if (pl < 6 || pl > 60 || p + pl > n || size != vc * 32 || memcmp(d + p + pl - 5, ".resS", 5)) continue;        // 32 bytes for each corner: the place first, the place in the picture last
        memcpy(m->res, d + p, pl); m->res[pl] = 0;
        m->verts = (int)vc; m->v_at = off;
        *found = at_;
        return 1;
        #undef NEED
        #undef U32
    }
    return 0;
}

/// The shape itself, once it is known where its numbers are. v: 32 bytes for each corner. t: the triangles as short numbers.
static int shape(const unsigned char *v, const unsigned char *t, int verts, int idx, float wide, float high, float deep, WallMesh *m)
{
    memset(m, 0, sizeof *m);
    m->pos = malloc(sizeof(float) * 3 * verts); m->uv = malloc(sizeof(float) * 2 * verts); m->tri = malloc(sizeof(int) * idx);
    int ok = m->pos && m->uv && m->tri;
    float most[3] = { 0, 0, 0 };
    for (int i = 0; ok && i < verts; i++) {
        memcpy(m->pos + i * 3, v + i * 32, 12);
        for (int k = 0; k < 3; k++) { float a = m->pos[i * 3 + k]; if (!(a > -1000 && a < 1000)) ok = 0; if (a > most[k]) most[k] = a; }
        uint16_t a, c; memcpy(&a, v + i * 32 + 28, 2); memcpy(&c, v + i * 32 + 30, 2);
        m->uv[i * 2] = half(a); m->uv[i * 2 + 1] = half(c);
    }
    for (int i = 0; ok && i < idx; i++) { m->tri[i] = t[i * 2] | t[i * 2 + 1] << 8; if (m->tri[i] >= verts) ok = 0; }
    // It is really the wall: as wide, as high and as long as it has to be.
    if (ok && (most[0] < wide - .5f || most[0] > wide + .5f || most[1] < high - .5f || most[1] > high + .5f || most[2] < deep - .5f || most[2] > deep + .5f)) ok = 0;
    if (!ok) { wallfile_free(m); return 0; }
    m->verts = verts; m->tris = idx / 3;
    return 1;
}

/// Every file of the game that can hold shapes, until the one with this name and this size is found.
static int look_for(const Bundle *b, const char *name, float wide, float high, float deep, WallMesh *m)
{
    int p = b->nodes_at, n = (int)be32(b->info + p);
    p += 4;
    for (int i = 0; i < n && p + 21 < b->info_n; i++) {
        const char *path = (const char *)b->info + p + 20;
        size_t l = strnlen(path, b->info_n - p - 20);
        uint64_t off = be64(b->info + p), size = be64(b->info + p + 8);
        p += 20 + (int)l + 1;
        if (l < 7 || strcmp(path + l - 7, ".assets") || size < 1000 || size > (200u << 20)) continue;
        unsigned char *d = malloc((size_t)size);
        if (!d) continue;
        if (bundle_read(b, off, d, (size_t)size)) {
            MeshAt at_;
            size_t from = 0, found;
            while (mesh_find(d, (size_t)size, name, from, &at_, &found)) {
                uint64_t res, rs;
                from = found + 1;
                if (!bundle_node(b, at_.res, &res, &rs) || at_.v_at + (uint64_t)at_.verts * 32 > rs) continue;
                unsigned char *v = malloc((size_t)at_.verts * 32);
                int ok = v && bundle_read(b, res + at_.v_at, v, (size_t)at_.verts * 32) && shape(v, d + at_.i_at, at_.verts, at_.idx, wide, high, deep, m);
                free(v);
                if (ok) { free(d); return 1; }
            }
        }
        free(d);
    }
    return 0;
}

const char *wallfile_why = "";                               // why the last reading did not work

int wallfile_read(const char *apk, WallMesh *walls, WallMesh *brick)
{
    memset(walls, 0, sizeof *walls); memset(brick, 0, sizeof *brick);
    FILE *f = apk ? fopen(apk, "rb") : 0;
    if (!f) { wallfile_why = "the game's own file could not be opened"; return 0; }
    Bundle b;
    uint64_t start = in_zip(f, "assets/bin/Data/data.unity3d");
    int ok = start && bundle_open(&b, f, start);
    if (!start) wallfile_why = "the game's data is not in its file the way it is expected";
    else if (!ok) wallfile_why = "the game's data could not be read";
    if (ok) {
        ok = look_for(&b, "Walls", 410.94f, 91.23f, 466.91f, walls);
        if (!ok) wallfile_why = "the wall was not found in the game's data";
        else if (!(ok = look_for(&b, "Brick", 16.77f, 87.76f, 464.46f, brick))) wallfile_why = "the gate was not found in the game's data";
        if (!ok) { wallfile_free(walls); wallfile_free(brick); } else wallfile_why = "";
    }
    if (start) bundle_close(&b);
    fclose(f);
    return ok;
}

/// Pictures of the game, found by their names: for each one its raw bytes (to be freed), how wide and high it is, and how it is packed.
/// Returns how many were found.
int wallfile_pictures(const char *apk, const char *const *names, int count, unsigned char **data, int *bytes, int *wide, int *high, int *format)
{
    int have = 0;
    for (int i = 0; i < count; i++) { data[i] = 0; bytes[i] = wide[i] = high[i] = format[i] = 0; }
    FILE *f = apk ? fopen(apk, "rb") : 0;
    if (!f) return 0;
    Bundle b;
    uint64_t start = in_zip(f, "assets/bin/Data/data.unity3d");
    if (!start || !bundle_open(&b, f, start)) { if (start) bundle_close(&b); fclose(f); return 0; }
    int p = b.nodes_at, n = (int)be32(b.info + p);
    p += 4;
    for (int k = 0; k < n && p + 21 < b.info_n && have < count; k++) {
        const char *path = (const char *)b.info + p + 20;
        size_t l = strnlen(path, b.info_n - p - 20);
        uint64_t off = be64(b.info + p), size = be64(b.info + p + 8);
        p += 20 + (int)l + 1;
        if (l < 7 || strcmp(path + l - 7, ".assets") || size < 1000 || size > (200u << 20)) continue;
        unsigned char *d = malloc((size_t)size);
        if (!d) continue;
        if (bundle_read(&b, off, d, (size_t)size)) for (int i = 0; i < count; i++) {
            size_t nl = strlen(names[i]), pad = (nl + 3) & ~(size_t)3;
            if (data[i]) continue;
            for (size_t at_ = 0; at_ + 4 + pad + 260 < size && !data[i]; at_++) {
                if (d[at_] != nl || d[at_ + 1] || d[at_ + 2] || d[at_ + 3] || memcmp(d + at_ + 4, names[i], nl)) continue;
                size_t q0 = at_ + 4 + pad;
                int w = (int)le32(d + q0 + 8), h = (int)le32(d + q0 + 12), sz = (int)le32(d + q0 + 16), fm = (int)le32(d + q0 + 20);
                if (w < 4 || w > 8192 || h < 4 || h > 8192 || sz < 16 || sz > (64 << 20)) continue;
                for (size_t q = q0 + 36; q < q0 + 200; q++) {    // further on: where it is in the other file, how long, and that file's name
                    if (memcmp(d + q, "shar", 4)) continue;
                    uint32_t pl = le32(d + q - 4);
                    char res[64];
                    uint64_t ro, rs;
                    if (pl < 6 || pl > 60 || le32(d + q - 8) != (uint32_t)sz) continue;
                    memcpy(res, d + q, pl); res[pl] = 0;
                    uint32_t from = le32(d + q - 12);
                    if (!bundle_node(&b, res, &ro, &rs) || (uint64_t)from + sz > rs) break;
                    unsigned char *px = malloc((size_t)sz);
                    if (px && bundle_read(&b, ro + from, px, (size_t)sz)) { data[i] = px; bytes[i] = sz; wide[i] = w; high[i] = h; format[i] = fm; have++; }
                    else free(px);
                    break;
                }
            }
        }
        free(d);
    }
    bundle_close(&b);
    fclose(f);
    return have;
}

#ifdef WALLFILE_TEST
/// For trying it on a file of the PC version: where the shapes with this name are.
int wallfile_test(const unsigned char *d, size_t n, const char *name)
{
    MeshAt m;
    size_t from = 0, found;
    int c = 0;
    while (mesh_find(d, n, name, from, &m, &found)) { printf("%s at %zu: %d corners at %llu of %s, %d numbers at %llu\n", name, found, m.verts, (unsigned long long)m.v_at, m.res, m.idx, (unsigned long long)m.i_at); from = found + 1; c++; }
    return c;
}
#endif
