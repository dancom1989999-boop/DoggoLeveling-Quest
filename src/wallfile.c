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

// Where they are in the files of version 0.5.0: 32 bytes for each corner (the place first, the place in the picture last), then the triangles as short numbers.
static int one(const Bundle *b, uint64_t assets, uint64_t res, int verts, uint64_t v_at, int idx, uint64_t i_at, float wide, float high, float deep, WallMesh *m)
{
    unsigned char *v = malloc((size_t)verts * 32), *t = malloc((size_t)idx * 2);
    memset(m, 0, sizeof *m);
    m->pos = malloc(sizeof(float) * 3 * verts); m->uv = malloc(sizeof(float) * 2 * verts); m->tri = malloc(sizeof(int) * idx);
    int ok = v && t && m->pos && m->uv && m->tri && bundle_read(b, res + v_at, v, (size_t)verts * 32) && bundle_read(b, assets + i_at, t, (size_t)idx * 2);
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
    free(v); free(t);
    if (!ok) { wallfile_free(m); return 0; }
    m->verts = verts; m->tris = idx / 3;
    return 1;
}

int wallfile_read(const char *apk, WallMesh *walls, WallMesh *brick)
{
    memset(walls, 0, sizeof *walls); memset(brick, 0, sizeof *brick);
    FILE *f = apk ? fopen(apk, "rb") : 0;
    if (!f) return 0;
    Bundle b;
    uint64_t start = in_zip(f, "assets/bin/Data/data.unity3d"), assets, res, s1, s2;
    int ok = start && bundle_open(&b, f, start);
    if (ok) {
        ok = bundle_node(&b, "sharedassets2.assets", &assets, &s1) && bundle_node(&b, "sharedassets2.assets.resS", &res, &s2) && s1 == 5886420 && s2 == 103569168
            && one(&b, assets, res, 5373, 102992896, 8109, 2958744, 410.94f, 91.23f, 466.91f, walls) && one(&b, assets, res, 482, 103164832, 810, 2999384, 16.77f, 87.76f, 464.46f, brick);
        if (!ok) { wallfile_free(walls); wallfile_free(brick); }
    }
    if (start) bundle_close(&b);
    fclose(f);
    return ok;
}
