// Light for the houses of Foxwood Camp on the Quest, worked out once (the PC version works out the same while you play: Forest.Shade).
//   g++ -O2 -o campshade campshade.cpp -lz && ./campshade ../src/camp.pak ../src/campshade.bin        run it again whenever camp.pak was made again
//   ./campshade ../src/utgard.pak ../src/utgardshade.bin .14 .41 .90     the same for the keep: the way to its moon (then all layouts are looked at)
// For each corner three numbers 0..255: how open it is to the sky, how much sun it gets, how much light of lamps. File: 'DGS1', how many shapes, then for each: corners, bytes, packed bytes.
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <map>
#include <array>
#include <algorithm>
#include <zlib.h>
struct V { float x, y, z; };
static V add(V a, V b, float t) { return { a.x + b.x * t, a.y + b.y * t, a.z + b.z * t }; }
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V unit(V a) { float l = sqrtf(dot(a, a)); return l > 1e-6f ? V{ a.x / l, a.y / l, a.z / l } : V{ 0, 1, 0 }; }
static V cross(V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
struct Box { V c, h, way[3]; float r; };
static float hit(const std::vector<const Box *> &l, V o, V d, float far)
{
    for (auto *b : l) {
        V p = add(o, b->c, -1); float t0 = 0, t1 = far; bool ok = true; const float *h = &b->h.x;
        for (int a = 0; a < 3 && ok; a++) {
            float q = dot(b->way[a], p), v = dot(b->way[a], d);
            if (fabsf(v) < 1e-6f) { ok = fabsf(q) <= h[a]; continue; }
            float e = (-h[a] - q) / v, f = (h[a] - q) / v; if (e > f) std::swap(e, f);
            t0 = std::max(t0, e); t1 = std::min(t1, f); ok = t0 <= t1;
        }
        if (ok && t0 > .001f) far = t0;
    }
    return far;
}
int main(int argc, char **argv)
{
    if (argc < 3) return 1;
    FILE *f = fopen(argv[1], "rb"); std::vector<unsigned char> d; unsigned char part[65536]; size_t got;
    while (f && (got = fread(part, 1, sizeof part, f)) > 0) d.insert(d.end(), part, part + got);
    if (d.size() < 8 || memcmp(d.data(), "DGC1", 4)) return 2;
    int n; memcpy(&n, &d[4], 4); size_t p = 8;
    struct Shape { char name[13]; int h[4], raw; float step; std::vector<unsigned char> b; }; std::vector<Shape> all(n);
    for (auto &s : all) {
        int z[2]; memset(s.name, 0, 13); memcpy(s.name, &d[p], 12); memcpy(s.h, &d[p + 12], 16); s.h[3] &= 0xffff; memcpy(&s.step, &d[p + 28], 4); memcpy(z, &d[p + 32], 8);
        s.raw = z[0]; s.b.resize(z[0]); z_stream q{}; q.next_in = &d[p + 40]; q.avail_in = z[1]; q.next_out = s.b.data(); q.avail_out = z[0]; inflateInit2(&q, -15); if (inflate(&q, Z_FINISH) != Z_STREAM_END) return 3; inflateEnd(&q);
        p += 40 + (z[1] + 3) / 4 * 4;
    }
    p += n * 4; std::vector<int> stands(n); std::vector<float> yaw(n);
    for (int l = 0; l < (argc > 5 ? 2 : 1); l++) { int k; memcpy(&k, &d[p], 4); for (int i = 0; i < k; i++) { int w; float y; memcpy(&w, &d[p + 4 + i * 20], 4); memcpy(&y, &d[p + 20 + i * 20], 4); stands[w]++; yaw[w] = y; }
        if (argc > 5) { p += 4 + k * 20; for (int i = 0; i < 3; i++) { memcpy(&k, &d[p], 4); p += 4 + k * 16; } memcpy(&k, &d[p], 4); p += 4; while (k--) { int m[2]; memcpy(m, &d[p + 8], 8); p += 16 + m[0] * 24 + m[1] * 4; } } }
    const V sun0 = argc > 5 ? unit({ (float)atof(argv[3]), (float)atof(argv[4]), (float)atof(argv[5]) }) : V{ -.099f, .558f, .824f }; const int RAYS = 40; const float WIDE = 7; V dir[RAYS];
    for (int i = 0; i < RAYS; i++) { float u = (i + .5f) / RAYS, q = sqrtf(u), a = i * 2.39996f; dir[i] = { q * cosf(a), sqrtf(1 - u), q * sinf(a) }; }
    FILE *o = fopen(argv[2], "wb"); fwrite("DGS1", 1, 4, o); fwrite(&n, 4, 1, o); size_t sum = 0;
    for (int k = 0; k < n; k++) {
        Shape &s = all[k]; int vn = s.h[0], tn = s.h[1], bn = s.h[2], body = tn - s.h[3]; std::vector<V> v(vn), nn(vn); std::vector<float> uv(vn * 2); std::vector<int> t(tn); const unsigned char *r = s.b.data();
        for (int c = 0; c < 6; c++) { int many = c < 5 ? vn : tn; unsigned short at = 0; for (int i = 0; i < many; i++) { at += r[i] | r[many + i] << 8; if (c < 3) (&v[i].x)[c] = (short)at * s.step; else if (c < 5) uv[i * 2 + c - 3] = at / 65535.f; else t[i] = at; } r += many * 2; }
        for (int i = 0; i < vn; i++) nn[i] = unit({ (signed char)r[i] / 127.f, (signed char)r[vn + i] / 127.f, (signed char)r[vn * 2 + i] / 127.f }); r += vn * 3;
        std::vector<Box> bs(bn);
        for (int i = 0; i < bn; i++) { float q[10]; memcpy(q, r + i * 40, 40); float x = q[6], y = q[7], z = q[8], w = q[9]; bs[i] = { { q[0], q[1], q[2] }, { q[3], q[4], q[5] }, { { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w) }, { 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w) }, { 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) } }, 0 }; bs[i].r = sqrtf(dot(bs[i].h, bs[i].h)); }
        std::vector<V> lamps;
        for (int i = body; i + 2 < tn && lamps.size() < 60; i += 3) {
            float a = (uv[t[i] * 2] + uv[t[i + 1] * 2] + uv[t[i + 2] * 2]) / 3, b = (uv[t[i] * 2 + 1] + uv[t[i + 1] * 2 + 1] + uv[t[i + 2] * 2 + 1]) / 3; if ((int)(a * 4) + 4 * (int)((1 - b) * 4) != 11) continue;
            V c{ (v[t[i]].x + v[t[i + 1]].x + v[t[i + 2]].x) / 3, (v[t[i]].y + v[t[i + 1]].y + v[t[i + 2]].y) / 3, (v[t[i]].z + v[t[i + 1]].z + v[t[i + 2]].z) / 3 }; bool have = false; for (V l : lamps) { V e = add(l, c, -1); have |= dot(e, e) < 1.5f; } if (!have) lamps.push_back(c);
        }
        bool spun = stands[k] > 1; float w = yaw[k] * 3.14159265f / 180; V sun{ sun0.x * cosf(w) - sun0.z * sinf(w), sun0.y, sun0.x * sinf(w) + sun0.z * cosf(w) };
        std::map<std::array<int, 6>, int> known; std::vector<unsigned char> out(vn * 3);
        for (int i = 0; i < vn; i++) {
            V P = v[i], up = nn[i]; std::array<int, 6> key{ (int)lroundf(P.x * 10), (int)lroundf(P.y * 10), (int)lroundf(P.z * 10), (int)lroundf(up.x * 8), (int)lroundf(up.y * 8), (int)lroundf(up.z * 8) }; auto it = known.find(key);
            if (it != known.end()) { for (int c = 0; c < 3; c++) out[c * vn + i] = out[c * vn + it->second]; continue; } known[key] = i;
            V from = add(P, up, .05f); std::vector<const Box *> near; for (auto &b : bs) { V e = add(b.c, from, -1); if (dot(e, e) < (b.r + WIDE) * (b.r + WIDE)) near.push_back(&b); }
            V side = unit(cross(fabsf(up.y) < .9f ? V{ 0, 1, 0 } : V{ 1, 0, 0 }, up)), other = cross(up, side); float open = 0, warm = 0;
            for (V q : dir) { V e = add(add({ side.x * q.x, side.y * q.x, side.z * q.x }, up, q.y), other, q.z); float h = hit(near, from, e, WIDE) / WIDE; if (e.y < -.1f && from.y + e.y * 2 < 0) h *= .55f; open += h * (.62f + .38f * e.y); } open /= RAYS;
            float lit = dot(up, sun); if (spun) lit = .32f * hypotf(sun.x, sun.z) * hypotf(up.x, up.z) + sun.y * std::max(0.f, up.y);
            if (lit < 0 || hit(near, from, spun ? V{ 0, 1, 0 } : sun, WIDE * 3) < WIDE * 2.9f) lit = 0;
            for (V l : lamps) { V e = add(l, from, -1); float m = sqrtf(dot(e, e)); if (m > 8 || m < .01f) continue; e = { e.x / m, e.y / m, e.z / m }; float g = dot(up, e); if (g < -.2f || hit(near, from, e, m) < m - .5f) continue; warm += (.35f + .65f * std::max(0.f, g)) / (1 + m * m / 4.4f); }
            float q[3] = { open, lit, std::min(.95f, warm) }; for (int c = 0; c < 3; c++) out[c * vn + i] = (unsigned char)(std::min(63.f, std::max(0.f, q[c]) * 63 + .5f)) * 4;
        }
        for (int c = 0; c < 3; c++) for (int i = vn - 1; i > 0; i--) out[c * vn + i] -= out[c * vn + i - 1];      // steps pack better
        std::vector<unsigned char> z(compressBound(out.size()) + 64); z_stream q{}; deflateInit2(&q, 9, Z_DEFLATED, -15, 9, Z_DEFAULT_STRATEGY); q.next_in = out.data(); q.avail_in = out.size(); q.next_out = z.data(); q.avail_out = z.size(); deflate(&q, Z_FINISH); int size = q.total_out, raw = out.size(); deflateEnd(&q);
        int head[3] = { vn, raw, size }; fwrite(head, 4, 3, o); fwrite(z.data(), 1, size, o); fwrite("\0\0\0", 1, (4 - size % 4) % 4, o); sum += size;
    }
    fclose(o); printf("%d shapes, %zu KB\n", n, sum / 1024);
}
