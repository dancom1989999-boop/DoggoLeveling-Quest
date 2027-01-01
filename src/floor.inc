// The floor that titans walk on, and the way over it: flat shapes that lie side by side, made ahead from everything solid that stands on a map (tools/ways/bake.py), so
// that whoever stays on them keeps clear of every wall. Nothing of the game is needed here: trails.c uses it on the headset, and the test tool on a computer.
// The kinds of ground: 0 wide (4 m from everything solid), 1 narrow (2.4 m: only for small titans, and they take it only if it saves them much), 2 outside of the wall of Shiganshina.
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define FL_SIDES 6
#define FL_CELL 16.f                                         // squares to find a shape quickly
#define FL_SURE 1.3f                                         // it rather goes on towards the goal than to look everywhere: a way can be a little longer than the shortest one, and is found much sooner
#define FL_NARROW 2.5f                                       // a metre of narrow ground counts like this much
enum { FL_WIDE = 1, FL_SLIM = 2, FL_OUT = 4, FL_ALL = 7 };   // which kinds somebody may walk on
typedef struct { uint16_t c[FL_SIDES]; int16_t to[FL_SIDES]; unsigned char n, kind; } FlShape;      // its corners, and which shape lies behind each side (-1 none)
typedef struct { int a, b; V3 pa, pb; } FlLink;              // a way from here to there that is no floor: a hole in the wall
static struct { int vn, sn, nx, nz, links; float x0, z0; V3 *v; FlShape *s; int *first, *list; float *g, *f; int *from, *heap, *place, heaps; uint32_t *seen, run; V3 *at; FlLink link[2]; } fl;

static void fl_free(void)
{
    free(fl.v); free(fl.s); free(fl.first); free(fl.list); free(fl.g); free(fl.f); free(fl.from); free(fl.heap); free(fl.place); free(fl.seen); free(fl.at);
    memset(&fl, 0, sizeof fl);
}
static float fl_cross(V3 a, V3 b, V3 p) { return (b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x); }
static V3 fl_c(const FlShape *s, int i) { return fl.v[s->c[i % s->n]]; }

/// The unpacked file of one floor: how many corners and shapes; the corners in steps of 5 cm (all x, then all y, then all z); how many corners each shape has and its kind; their numbers.
/// Everything is checked. 0: it is broken.
static int fl_read(const unsigned char *raw, int size)
{
    int32_t n[2];
    fl_free();
    if (size < 8) return 0;
    memcpy(n, raw, 8);
    if (n[0] < 3 || n[0] > 65535 || n[1] < 1 || n[1] > 32767 || size < 8 + n[0] * 6 + n[1] * 2) return 0;
    fl.vn = n[0]; fl.sn = n[1];
    fl.v = malloc(sizeof(V3) * fl.vn); fl.s = calloc(fl.sn, sizeof(FlShape));
    fl.g = malloc(4 * fl.sn); fl.f = malloc(4 * fl.sn); fl.from = malloc(4 * fl.sn); fl.heap = malloc(4 * fl.sn); fl.place = malloc(4 * fl.sn); fl.seen = calloc(fl.sn, 4); fl.at = malloc(sizeof(V3) * fl.sn);
    if (!fl.v || !fl.s || !fl.g || !fl.f || !fl.from || !fl.heap || !fl.place || !fl.seen || !fl.at) { fl_free(); return 0; }
    const unsigned char *p = raw + 8, *k = p + fl.vn * 6, *ix = k + fl.sn * 2;
    float x1 = -1e9f, z1 = -1e9f;
    fl.x0 = fl.z0 = 1e9f;
    for (int i = 0; i < fl.vn; i++) {
        int16_t c[3];
        for (int a = 0; a < 3; a++) memcpy(&c[a], p + (a * fl.vn + i) * 2, 2);
        fl.v[i] = (V3){ c[0] * .05f, c[1] * .05f, c[2] * .05f };
        fl.x0 = fminf(fl.x0, fl.v[i].x); fl.z0 = fminf(fl.z0, fl.v[i].z); x1 = fmaxf(x1, fl.v[i].x); z1 = fmaxf(z1, fl.v[i].z);
    }
    int all = 0;
    for (int i = 0; i < fl.sn; i++) { fl.s[i].n = k[i]; fl.s[i].kind = k[fl.sn + i]; if (k[i] < 3 || k[i] > FL_SIDES || fl.s[i].kind > 2) { fl_free(); return 0; } all += k[i]; }
    if (size < (int)(ix - raw) + all * 2) { fl_free(); return 0; }
    for (int i = 0; i < fl.sn; i++) for (int e = 0; e < fl.s[i].n; e++, ix += 2) { memcpy(&fl.s[i].c[e], ix, 2); fl.s[i].to[e] = -1; if (fl.s[i].c[e] >= fl.vn) { fl_free(); return 0; } }
    // who lies beside whom: the same two corners. A small table, the sides with the same lower corner hang together
    int *head = malloc(4 * fl.vn), *then = malloc(4 * all + 4), *who = malloc(4 * all + 4), m = 0;
    if (!head || !then || !who) { free(head); free(then); free(who); fl_free(); return 0; }
    memset(head, -1, 4 * fl.vn);
    for (int i = 0; i < fl.sn; i++) for (int e = 0; e < fl.s[i].n; e++) {
        int a = fl.s[i].c[e], b = fl.s[i].c[(e + 1) % fl.s[i].n], lo = a < b ? a : b, hi = a < b ? b : a, q = head[lo];
        for (; q >= 0; q = then[q]) {
            FlShape *o = &fl.s[who[q] >> 3];
            int f = who[q] & 7, c = o->c[f], d = o->c[(f + 1) % o->n];
            if ((c > d ? c : d) == hi && o->to[f] < 0 && who[q] >> 3 != i) { o->to[f] = i; fl.s[i].to[e] = who[q] >> 3; break; }
        }
        if (q < 0) { who[m] = i << 3 | e; then[m] = head[lo]; head[lo] = m++; }
    }
    free(head); free(then); free(who);
    fl.nx = (int)((x1 - fl.x0) / FL_CELL) + 1; fl.nz = (int)((z1 - fl.z0) / FL_CELL) + 1;
    fl.first = calloc(fl.nx * fl.nz + 1, 4);
    if (!fl.first) { fl_free(); return 0; }
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < fl.sn; i++) {
            float a = 1e9f, b = 1e9f, c = -1e9f, d = -1e9f;
            for (int e = 0; e < fl.s[i].n; e++) { V3 q = fl_c(&fl.s[i], e); a = fminf(a, q.x); b = fminf(b, q.z); c = fmaxf(c, q.x); d = fmaxf(d, q.z); }
            for (int z = (int)((b - fl.z0) / FL_CELL); z <= (int)((d - fl.z0) / FL_CELL); z++) for (int x = (int)((a - fl.x0) / FL_CELL); x <= (int)((c - fl.x0) / FL_CELL); x++) {
                if (!pass) fl.first[z * fl.nx + x + 1]++; else fl.list[fl.first[z * fl.nx + x]++] = i;
            }
        }
        if (!pass) { for (int i = 0; i < fl.nx * fl.nz; i++) fl.first[i + 1] += fl.first[i]; fl.list = malloc(4 * fl.first[fl.nx * fl.nz] + 4); if (!fl.list) { fl_free(); return 0; } }
        else { memmove(fl.first + 1, fl.first, 4 * fl.nx * fl.nz); fl.first[0] = 0; }
    }
    return 1;
}

static float fl_high(int i, V3 p)                            // how high this shape is there
{
    const FlShape *s = &fl.s[i];
    V3 a = fl_c(s, 0);
    for (int e = 2; e < s->n; e++) {
        V3 b = fl_c(s, e - 1), c = fl_c(s, e);
        float all = fl_cross(a, b, c), u = fabsf(all) > 1e-6f ? fl_cross(a, p, c) / all : 0, w = fabsf(all) > 1e-6f ? fl_cross(a, b, p) / all : 0;      // how much of b and of c
        if (e == s->n - 1 || (u >= -.01f && w >= -.01f && u + w <= 1.01f)) return a.y + (b.y - a.y) * clampf(u, 0, 1) + (c.y - a.y) * clampf(w, 0, 1);
    }
    return a.y;
}
static V3 fl_near_side(V3 a, V3 b, V3 p)
{
    float x = b.x - a.x, z = b.z - a.z, l = x * x + z * z, k = l > 1e-9f ? clampf(((p.x - a.x) * x + (p.z - a.z) * z) / l, 0, 1) : 0;
    return (V3){ a.x + x * k, a.y + (b.y - a.y) * k, a.z + z * k };
}
/// The closest place on this shape, seen from above.
static V3 fl_on(int i, V3 p)
{
    const FlShape *s = &fl.s[i];
    V3 best = p;
    float least = 1e18f;
    int plus = 0, minus = 0;
    for (int e = 0; e < s->n; e++) {
        V3 a = fl_c(s, e), b = fl_c(s, e + 1), q = fl_near_side(a, b, p);
        float c = fl_cross(a, b, p), d = (q.x - p.x) * (q.x - p.x) + (q.z - p.z) * (q.z - p.z);
        if (c > 1e-4f) plus = 1; else if (c < -1e-4f) minus = 1;
        if (d < least) { least = d; best = q; }
    }
    if (!(plus && minus)) { best = p; best.y = fl_high(i, p); }
    return best;
}
/// The shape under this place, or the closest one not further away than reach. -1: none. *on: the place on it. What is far above or below counts as further away.
static int fl_find(V3 p, float reach, int may, V3 *on)
{
    int cx = (int)floorf((p.x - fl.x0) / FL_CELL), cz = (int)floorf((p.z - fl.z0) / FL_CELL), best = -1;
    float least = reach * reach;
    if (!fl.sn || !isfinite(p.x + p.y + p.z)) return -1;
    for (int r = 0; r * FL_CELL - FL_CELL < reach; r++) {
        float ring = (r - 1) * FL_CELL;
        if (best >= 0 && ring > 0 && ring * ring > least) break;
        for (int z = cz - r; z <= cz + r; z++) for (int x = cx - r; x <= cx + r; x += r && abs(z - cz) != r ? 2 * r : 1) {
            if (x < 0 || z < 0 || x >= fl.nx || z >= fl.nz) continue;
            for (int k = fl.first[z * fl.nx + x]; k < fl.first[z * fl.nx + x + 1]; k++) {
                int i = fl.list[k];
                if (!(may >> fl.s[i].kind & 1)) continue;
                V3 q = fl_on(i, p);
                float d = (q.x - p.x) * (q.x - p.x) + (q.z - p.z) * (q.z - p.z), up = fabsf(q.y - p.y);
                if (up > 2) d += .01f * fminf(up, 10);       // a bridge over the floor: the one I stand on
                if (d < least) { least = d; best = i; *on = q; }
            }
        }
    }
    return best;
}

// the cheapest first: a heap of shapes
static void fl_up(int k) { int i = fl.heap[k]; for (; k > 0 && fl.f[fl.heap[(k - 1) / 2]] > fl.f[i]; k = (k - 1) / 2) { fl.heap[k] = fl.heap[(k - 1) / 2]; fl.place[fl.heap[k]] = k; } fl.heap[k] = i; fl.place[i] = k; }
static int fl_pop(void)
{
    int top = fl.heap[0], i = fl.heap[--fl.heaps], k = 0;
    fl.place[top] = -1;
    if (!fl.heaps) return top;
    for (;;) {
        int c = k * 2 + 1;
        if (c >= fl.heaps) break;
        if (c + 1 < fl.heaps && fl.f[fl.heap[c + 1]] < fl.f[fl.heap[c]]) c++;
        if (fl.f[fl.heap[c]] >= fl.f[i]) break;
        fl.heap[k] = fl.heap[c]; fl.place[fl.heap[k]] = k; k = c;
    }
    fl.heap[k] = i; fl.place[i] = k;
    return top;
}
static float fl_far(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static void fl_try(int from, int to, V3 by, V3 goal, float more)
{
    float g = fl.g[from] + more;
    int is = fl.seen[to] == fl.run;
    if (is && (fl.place[to] < 0 || fl.g[to] <= g)) return;
    fl.g[to] = g; fl.f[to] = g + fl_far(by, goal) * FL_SURE; fl.from[to] = from; fl.at[to] = by;
    if (!is) { fl.seen[to] = fl.run; fl.heap[fl.heaps] = to; fl.place[to] = fl.heaps++; }
    fl_up(fl.place[to]);
}
/// A tight string from a to b through the sides between these shapes: only the corners where it bends, and the end.
static int fl_string(const int *way, int n, V3 a, V3 b, V3 *out, int most)
{
    V3 tip = a, l = a, r = a;
    int li = 0, ri = 0, o = 0;
    for (int i = 1; i <= n && o < most; i++) {
        V3 nl = b, nr = b;
        if (i < n) {
            const FlShape *s = &fl.s[way[i - 1]];
            V3 mid = { 0, 0, 0 };
            for (int e = 0; e < s->n; e++) { mid.x += fl_c(s, e).x / s->n; mid.z += fl_c(s, e).z / s->n; }
            for (int e = 0; e < s->n; e++) if (s->to[e] == way[i]) { nl = fl_c(s, e); nr = fl_c(s, e + 1); if (fl_cross(mid, nl, nr) > 0) { V3 t = nl; nl = nr; nr = t; } break; }
        }
        // seen from above with z to the front: whatever lies to the left of the line from the tip to r, and to the right of the one to l, is still seen
        if (fl_cross(tip, r, nr) >= 0) {
            if (fl_far(tip, r) < 1e-3f || fl_cross(tip, l, nr) < 0) { r = nr; ri = i; }
            else { if (!o || fl_far(out[o - 1], l) > .05f) out[o++] = l; tip = l; i = li; r = l = tip; ri = li; continue; }
        }
        if (fl_cross(tip, l, nl) <= 0) {
            if (fl_far(tip, l) < 1e-3f || fl_cross(tip, r, nl) > 0) { l = nl; li = i; }
            else { if (!o || fl_far(out[o - 1], r) > .05f) out[o++] = r; tip = r; i = ri; l = r = tip; li = ri; continue; }
        }
    }
    if (o < most && (!o || fl_far(out[o - 1], b) > .05f)) out[o++] = b;
    return o;
}
static int fl_legs;                                          // how many shapes the last search looked at
/// The way from a to b, as the corners to walk to one after the other. 0: a is nowhere near the floor. *whole: it really ends at b, else at the closest place that can be reached.
static int fl_way(V3 a, V3 b, int may, V3 *out, int most, int *whole)
{
    V3 pa, pb;
    int s = fl_find(a, 40, may, &pa), e = fl_find(b, 400, may, &pb), best = s, o = 0;
    *whole = 0; fl_legs = 0;
    if (s < 0 || e < 0) return 0;
    fl.run++; fl.heaps = 0;
    fl.seen[s] = fl.run; fl.g[s] = 0; fl.f[s] = fl_far(pa, pb); fl.at[s] = pa; fl.from[s] = -1; fl.heap[0] = s; fl.place[s] = 0; fl.heaps = 1;
    float least = fl_far(pa, pb);
    while (fl.heaps) {
        int i = fl_pop();
        const FlShape *q = &fl.s[i];
        float d = i == e ? -1 : fl_far(fl.at[i], pb), dear = q->kind == 1 ? FL_NARROW : 1;
        fl_legs++;
        if (d < least) { least = d; best = i; }
        if (i == e) break;
        for (int k = 0; k < q->n; k++) {
            int t = q->to[k];
            if (t < 0 || !(may >> fl.s[t].kind & 1) || (fl.seen[t] == fl.run && fl.place[t] < 0)) continue;
            V3 c = fl_c(q, k), w = fl_c(q, k + 1), at = fl.at[i], by;      // where the straight line to the goal leaves through this side, or what is closest to that
            float x = pb.x - at.x, z = pb.z - at.z, ex = w.x - c.x, ez = w.z - c.z, den = x * ez - z * ex, u = fabsf(den) > 1e-6f ? ((at.x - c.x) * z - (at.z - c.z) * x) / -den : -1;
            if (u < 0 || u > 1) { V3 near_ = fl_near_side(c, w, at); u = clampf(u, 0, 1); by = (V3){ c.x + ex * u, c.y + (w.y - c.y) * u, c.z + ez * u }; if (fl_far(at, near_) + fl_far(near_, pb) < fl_far(at, by) + fl_far(by, pb)) by = near_; }
            else by = (V3){ c.x + ex * u, c.y + (w.y - c.y) * u, c.z + ez * u };
            fl_try(i, t, by, pb, fl_far(at, by) * dear);
        }
        for (int k = 0; k < fl.links; k++) for (int w = 0; w < 2; w++) {
            const FlLink *l = &fl.link[k];
            if (i != (w ? l->b : l->a)) continue;
            int t = w ? l->a : l->b;
            V3 pf = w ? l->pb : l->pa, pt = w ? l->pa : l->pb;
            if (may >> fl.s[t].kind & 1) fl_try(i, t, pt, pb, fl_far(fl.at[i], pf) * dear + fl_far(pf, pt));
        }
    }
    *whole = best == e;
    if (!*whole) pb = fl_on(best, pb);
    int n = 0;
    for (int i = best; i >= 0; i = fl.from[i]) n++;
    int *way = fl.heap;                                      // nobody needs the heap any more
    for (int i = best, k = n; i >= 0; i = fl.from[i]) way[--k] = i;
    for (int i = 0, start = 0; i < n; i++) {                 // from link to link
        int beside = i + 1 < n ? 0 : -1;
        for (int k = 0; i + 1 < n && k < fl.s[way[i]].n; k++) beside |= fl.s[way[i]].to[k] == way[i + 1];
        if (beside == 1) continue;
        V3 end = pb;
        const FlLink *l = 0;
        if (!beside) { for (int k = 0; k < fl.links; k++) if ((fl.link[k].a == way[i] && fl.link[k].b == way[i + 1]) || (fl.link[k].b == way[i] && fl.link[k].a == way[i + 1])) l = &fl.link[k]; if (l) end = l->a == way[i] ? l->pa : l->pb; }
        o += fl_string(way + start, i + 1 - start, pa, end, out + o, most - o);
        if (l) { pa = l->a == way[i] ? l->pb : l->pa; if (o < most) out[o++] = pa; }
        start = i + 1;
    }
    return o;
}
static void fl_open(V3 in, V3 out_, int on)                  // a hole in the wall, from inside to outside
{
    FlLink l;
    if (!on) { fl.links = 0; return; }
    l.a = fl_find(in, 40, FL_WIDE | FL_SLIM, &l.pa); l.b = fl_find(out_, 40, FL_OUT, &l.pb);
    if (l.a >= 0 && l.b >= 0 && fl.links < 2) fl.link[fl.links++] = l;
}
