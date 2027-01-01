// The game's wall is one piece that can't be read back, so its shape comes from the game's own file (wallfile.c), as for the Wall Ripper. The hole is cut out of a copy of it: you see it,
// you walk and fly through it, and its broken edges and the rubble are solid. Closed again, the game's own wall is back. The same numbers as in Breach.cs of the PC mod.
#include "breach.h"
#include "air.h"
#include "beasts.h"
#include "forest.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "rip.h"
#include "sfx.h"
#include "vec.h"
#include "wallfile.h"
#include "world.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define MID_Z 55.f                                           // the front of the wall is half a circle round (0, MID_Z)
#define ROUND 400.f
#define WALK_ 404.6f                                         // the middle of what you can stand on up there, on every side of it
#define DEEP 45.f                                            // so far from its middle line the wall is cut
#define FAR_ 78.f                                            // nothing is cut further along the wall than this
#define GRAIN .00095f
#define ROWS 10
static const float turn[BREACH_HOLES] = { 0, 18.1f };        // where they are on it, in degrees from the gate
static const float edge_y[ROWS] = { -2, 5, 13, 22, 32, 43, 55, 66, 78, 96 };
static const float edge_l[BREACH_HOLES][ROWS] = { { 30, 32, 29, 33, 30, 35, 32, 38, 35, 42 }, { 48, 52, 49, 55, 51, 58, 54, 61, 57, 64 } };      // between two pillars of the wall, never through one
static const float edge_r[BREACH_HOLES][ROWS] = { { 31, 29, 33, 30, 36, 32, 39, 34, 41, 37 }, { 50, 47, 53, 49, 56, 52, 60, 55, 63, 59 } };
static const int rocks[BREACH_HOLES] = { 30, 40 };

typedef struct { V3 p, n; float u, v; } Corner;
typedef struct { Corner *c; int n, room; } List;
static WallMesh shape[2];                                    // the wall, the gate
static volatile int reading;                                 // 0 not yet, 1 under way, 2 there, 3 it did not work
static char apk[400];
static uint32_t mine[2], meshes[2], old[4], old_go[2];       // old: the game's wall and bricks, what shows them and what you bump into
static int want, made, dressed, failed, told, hid;
static double next_, next_look;
static uint32_t dice;

int breach_map(void) { return rip_map(); }
int breach_is(int w) { return w >= 0 && w < BREACH_HOLES && want >> w & 1; }
int breach_made(int w) { return w >= 0 && w < BREACH_HOLES && made >> w & 1; }
V3  breach_out(int w) { float a = turn[w == 1] * PI / 180; return (V3){ sinf(a), 0, cosf(a) }; }
V3  breach_along(int w) { V3 o = breach_out(w); return (V3){ o.z, 0, -o.x }; }
V3  breach_at(int w) { V3 o = breach_out(w); return (V3){ o.x * ROUND, 0, MID_Z + o.z * ROUND }; }
V3  breach_top(int w, float along) { float a = turn[w == 1] * PI / 180 + along / ROUND; return (V3){ sinf(a) * WALK_, BREACH_HIGH, MID_Z + cosf(a) * WALK_ }; }
V3  breach_outside(void) { return vadd(breach_at(BREACH_SIDE), vmul(breach_out(BREACH_SIDE), BREACH_COMES)); }

static void *reads(void *none) { (void)none; reading = wallfile_read(apk, &shape[0], &shape[1]) ? 2 : 3; return 0; }
void breach_ready(void)
{
    if (reading || failed || !breach_map()) return;
    if (!rip_file(apk, sizeof apk)) { reading = 3; return; }
    reading = 1;
    pthread_t p;
    if (pthread_create(&p, 0, reads, 0)) reads(0); else pthread_detach(p);
}

// ---- the copy of the wall with the holes in it ----

static void put(List *l, Corner c)
{
    if (l->n == l->room) { int room = l->room ? l->room * 2 : 4096; Corner *c2 = realloc(l->c, room * sizeof *c2); if (!c2) return; l->c = c2; l->room = room; }
    l->c[l->n++] = c;
}
static float edge(int w, int right, float y)
{
    const float *e = right ? edge_r[w] : edge_l[w];
    int i = 0;
    while (i < ROWS - 2 && y > edge_y[i + 1]) i++;
    return e[i] + (e[i + 1] - e[i]) * (y - edge_y[i]) / (edge_y[i + 1] - edge_y[i]);
}
static float roll(float a, float b) { dice = dice * 1103515245u + 12345u; return a + (b - a) * ((dice >> 16 & 0x7fff) / 32768.f); }

/// What of this piece lies where s*ks + y*ky is at most c.
static int cut(const Corner *a, int n, Corner *to, V3 along, V3 at, float ks, float ky, float c)
{
    int o = 0;
    for (int i = 0; i < n; i++) {
        const Corner *p = &a[i], *q = &a[(i + 1) % n];
        float dp = vdot(vsub(p->p, at), along) * ks + p->p.y * ky - c, dq = vdot(vsub(q->p, at), along) * ks + q->p.y * ky - c;
        if (dp <= 0 && o < 16) to[o++] = *p;
        if (((dp < 0 && dq > 0) || (dp > 0 && dq < 0)) && o < 16) {
            float k = dp / (dp - dq);
            to[o++] = (Corner){ vlerp(p->p, q->p, k), vlerp(p->n, q->n, k), p->u + (q->u - p->u) * k, p->v + (q->v - p->v) * k };
        }
    }
    return o;
}
static void fan(List *to, const Corner *a, int n)
{
    for (int i = 1; i + 1 < n; i++) { V3 f = vcross(vsub(a[i].p, a[0].p), vsub(a[i + 1].p, a[0].p)); if (vdot(f, f) > 1e-4f) { put(to, a[0]); put(to, a[i]); put(to, a[i + 1]); } }
}
/// One triangle of the wall, without what is in this hole.
static void hole(int w, const Corner *t, List *to)
{
    V3 at = breach_at(w), along = breach_along(w), way = breach_out(w);
    float lo = 1e9f, hi = -1e9f, deep = 0;
    for (int k = 0; k < 3; k++) { V3 d = vsub(t[k].p, at); float s = vdot(d, along); lo = fminf(lo, s); hi = fmaxf(hi, s); deep = fmaxf(deep, fabsf(vdot(d, way))); }
    if (lo > FAR_ || hi < -FAR_ || deep > DEEP) { for (int k = 0; k < 3; k++) put(to, t[k]); return; }
    for (int i = 0; i + 1 < ROWS; i++) {
        Corner a[16], b[16], c[16];
        float y0 = edge_y[i], y1 = edge_y[i + 1], kl = (edge_l[w][i + 1] - edge_l[w][i]) / (y1 - y0), kr = (edge_r[w][i + 1] - edge_r[w][i]) / (y1 - y0);
        int n = cut(t, 3, a, along, at, 0, -1, -y0);
        n = cut(a, n, b, along, at, 0, 1, y1);
        if (n < 3) continue;
        fan(to, c, cut(b, n, c, along, at, 1, kl, -(edge_l[w][i] - kl * y0)));       // left of it: s <= -edge(y)
        fan(to, c, cut(b, n, c, along, at, -1, kr, -(edge_r[w][i] - kr * y0)));      // right of it: s >= edge(y)
    }
}
static List whole(const WallMesh *m, int open)
{
    List all = { 0 };
    V3 *n = calloc(m->verts, sizeof *n);
    const V3 *pos = (const V3 *)m->pos;
    if (!n) return all;
    for (int i = 0; i < m->tris; i++) { const int *t = m->tri + i * 3; V3 f = vcross(vsub(pos[t[1]], pos[t[0]]), vsub(pos[t[2]], pos[t[0]])); for (int k = 0; k < 3; k++) n[t[k]] = vadd(n[t[k]], f); }
    for (int i = 0; i < m->tris * 3; i++) { int k = m->tri[i]; put(&all, (Corner){ pos[k], vlen(n[k]) > 1e-9f ? vunit(n[k]) : (V3){ 0, 1, 0 }, m->uv[k * 2], m->uv[k * 2 + 1] }); }
    free(n);
    for (int w = 0; w < BREACH_HOLES; w++) {
        if (!(open >> w & 1)) continue;
        List less = { 0 };
        for (int i = 0; i + 2 < all.n; i += 3) hole(w, all.c + i, &less);
        free(all.c);
        all = less;
    }
    return all;
}
/// From where to where the wall goes here, straight through it.
static void through(const WallMesh *m, int w, float s, float y, float *from, float *to)
{
    V3 at = breach_at(w), along = breach_along(w), way = breach_out(w);
    const V3 *pos = (const V3 *)m->pos;
    float lo = 1e9f, hi = -1e9f;
    for (int i = 0; i < m->tris; i++) {
        V3 a = vsub(pos[m->tri[i * 3]], at), b = vsub(pos[m->tri[i * 3 + 1]], at), c = vsub(pos[m->tri[i * 3 + 2]], at);
        float ax = vdot(a, along) - s, ay = a.y - y, bx = vdot(b, along) - s, by = b.y - y, cx = vdot(c, along) - s, cy = c.y - y;
        float u = bx * cy - by * cx, v = cx * ay - cy * ax, o = ax * by - ay * bx, all = u + v + o;
        if (fabsf(all) < 1e-6f || u * all < 0 || v * all < 0 || o * all < 0) continue;
        float d = (vdot(a, way) * u + vdot(b, way) * v + vdot(c, way) * o) / all;
        if (fabsf(d) < 30) { lo = fminf(lo, d); hi = fmaxf(hi, d); }
    }
    if (hi - lo >= 1) { *from = lo; *to = hi; }
}
static void face(List *to, V3 a, V3 b, V3 c, V3 front)
{
    V3 n = vcross(vsub(b, a), vsub(c, a));
    if (vdot(n, n) < 1e-6f) return;
    if (vdot(n, front) < 0) { V3 x = b; b = c; c = x; n = vmul(n, -1); }
    n = vunit(n);
    V3 p[3] = { a, b, c };
    for (int k = 0; k < 3; k++) {
        float u = fabsf(n.y) > .7f || fabsf(n.x) <= fabsf(n.z) ? p[k].x : p[k].z, v = fabsf(n.y) > .7f ? p[k].z : p[k].y;
        put(to, (Corner){ p[k], n, u * GRAIN, v * GRAIN });
    }
}
static void rock(List *to, V3 at, float size)
{
    static const int box[24] = { 0, 1, 3, 2, 4, 6, 7, 5, 0, 4, 5, 1, 2, 3, 7, 6, 0, 2, 6, 4, 1, 5, 7, 3 };
    float rx = roll(-25, 25), ry = roll(0, 360), rz = roll(-25, 25);
    Q4 q = qturn(rx, ry, rz);
    V3 c[8];
    for (int i = 0; i < 8; i++) { float x = roll(.32f, .62f), y = roll(.26f, .5f), z = roll(.32f, .62f); c[i] = vadd(at, vmul(qrot(q, (V3){ i & 1 ? x : -x, i & 2 ? y : -y, i & 4 ? z : -z }), size)); }
    for (int f = 0; f < 24; f += 4) {
        V3 a = c[box[f]], b = c[box[f + 1]], d = c[box[f + 2]], e = c[box[f + 3]], front = vsub(vmul(vadd(vadd(a, b), vadd(d, e)), .25f), at);
        face(to, a, b, d, front); face(to, a, d, e, front);
    }
}
#define STEPS 19
#define ACROSS 5
/// The broken inside of the wall on both sides of the hole, and the rubble.
static void broken(const WallMesh *m, int w, List *to)
{
    V3 at = breach_at(w), along = breach_along(w), way = breach_out(w), grid[STEPS][ACROSS];
    dice = 845u + (uint32_t)w * 77u;
    for (int side = -1; side <= 1; side += 2) {
        float from = -6, till = 6;
        for (int r = 0; r < STEPS; r++) {
            int i = r / 2 + 1;
            float y = r == 0 ? 0 : r == STEPS - 1 ? BREACH_HIGH : r % 2 ? ((r == 1 ? 0 : edge_y[i - 1]) + edge_y[i]) * .5f : edge_y[r / 2], e = edge(w, side > 0, y);
            through(m, w, side * e, clampf(y, .4f, BREACH_HIGH - .4f), &from, &till);
            for (int c = 0; c < ACROSS; c++) {
                float deep = 0, up = 0, k = c / (ACROSS - 1.f);
                if (c > 0 && c < ACROSS - 1 && r > 0 && r < STEPS - 1) { deep = roll(-.6f, 4); up = roll(-1.1f, 1.1f); k += roll(-.07f, .07f); }      // its edges fit the wall, what lies between is rough
                grid[r][c] = vup(vadd(vadd(at, vmul(along, side * (e + deep))), vmul(way, from + (till - from) * k)), r == 0 ? -1 : y + up);
            }
        }
        V3 front = vmul(along, (float)-side);
        for (int r = 0; r + 1 < STEPS; r++) for (int c = 0; c + 1 < ACROSS; c++) {
            V3 a = grid[r][c], b = grid[r][c + 1], d = grid[r + 1][c], e = grid[r + 1][c + 1];
            if ((r + c) % 2 == 0) { face(to, a, b, e, front); face(to, a, e, d, front); } else { face(to, a, b, d, front); face(to, b, e, d, front); }
        }
    }
    int big = rocks[w];
    for (int i = 0; i < big + 12; i++) {                     // big ones at the edges, a few small ones in the middle
        int side = i % 2 == 0 ? 1 : -1, little = i >= big;
        float e = edge(w, side > 0, 0), off = little ? roll(6, e) : roll(-2, 17), size = little ? roll(.7f, 1.7f) : fmaxf(1.6f, 8 - off * .34f);
        if (!little) size *= roll(.6f, 1.1f);
        V3 p = vadd(at, vmul(along, side * (e - off)));
        p = vadd(p, vmul(way, roll(-24, 20)));
        rock(to, vup(p, size * .22f), size);
    }
}
static void *shaped(List *l)
{
    int look = town_wall(), n = l->n;
    V3 *v = malloc(n * sizeof *v + 1), *no = malloc(n * sizeof *no + 1);
    float *uv = malloc(n * 2 * sizeof *uv + 1);
    int *t = malloc(n * sizeof *t + 1);
    void *m = 0;
    if (v && no && uv && t && n >= 3) {
        for (int i = 0; i < n; i++) {
            const Corner *c = &l->c[i];
            t[i] = i; v[i] = c->p; no[i] = c->n; uv[i * 2] = c->u; uv[i * 2 + 1] = c->v;
            if (!look) continue;                             // the new look lies on it in its own way
            const Corner *k = &l->c[i - i % 3];
            V3 f = vcross(vsub(k[1].p, k[0].p), vsub(k[2].p, k[0].p));
            no[i] = vlen(f) > 1e-9f ? vunit(f) : (V3){ 0, 1, 0 };
            town_lay(v[i], no[i], uv + i * 2);
        }
        m = mesh_raw(v, no, uv, n, t, n);
        if (look) town_light(m, v, no, (V3){ 0, 0, 0 }, n);
    }
    free(v); free(no); free(uv); free(t); free(l->c);
    return m;
}

static void gone(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static void mine_gone(void) { for (int i = 0; i < 2; i++) { gone(&mine[i]); gone(&meshes[i]); } }
/// The game's own wall, or the one of the new look: shown or not.
static void theirs(int on)
{
    int look = town_wall();
    if (look) town_show(on);
    rip_on(0, old[0], on && !look); rip_on(0, old[2], on && !look);
    hid = !on;
}
static void solid(int on) { rip_on(1, old[1], on); rip_on(1, old[3], on); }
static void fails(const char *why)
{
    failed = 1;
    if (told) return;
    told = 1;
    say("the wall can't be opened here: %s", why);
    tell("The wall can't be opened on this device: %s. The fight is the same", why);
}
static void build(void)
{
    town_gate(!breach_is(BREACH_GATE));
    if (!want) { mine_gone(); made = 0; theirs(1); solid(1); return; }
    if (!il2_alive(il2_held(old_go[0])) || !il2_alive(il2_held(old_go[1]))) {
        for (int i = 0; i < 4; i++) { il2_drop(old[i]); old[i] = 0; }
        for (int i = 0; i < 2; i++) { il2_drop(old_go[i]); old_go[i] = 0; }
        if (!rip_walls(old, old_go)) { fails("the wall of this map was not found"); return; }
    }
    List l = whole(&shape[0], want), g = whole(&shape[1], want);
    for (int w = 0; w < BREACH_HOLES; w++) if (breach_is(w)) broken(&shape[0], w, &l);
    mine_gone();
    dressed = town_wall();
    void *m[2] = { shaped(&l), shaped(&g) };
    int ok = 1;
    for (int i = 0; i < 2; i++) {
        meshes[i] = m[i] ? il2_hold(m[i]) : 0;
        void *go = m[i] ? rip_piece(m[i], il2_held(old_go[i])) : 0;
        mine[i] = go ? il2_hold(go) : 0;
        ok &= go != 0;
    }
    if (!ok) { mine_gone(); made = 0; theirs(1); solid(1); fails("the pieces could not be made"); return; }
    theirs(0); solid(0);
    made = want;
}
/// I am in the wall right now: it does not shut on me.
static int in_it(void)
{
    V3 p;
    if (!my_head(&p, 0) || p.y > BREACH_HIGH + 1) return 0;
    for (int w = 0; w < BREACH_HOLES; w++) if (breach_made(w) && !breach_is(w)) { V3 d = vsub(p, breach_at(w)); if (fabsf(vdot(d, breach_out(w))) < 16 && fabsf(vdot(d, breach_along(w))) < FAR_) return 1; }
    return 0;
}
/// It breaks: dust, and pieces that fly into the town.
static void falls(int w)
{
    V3 at = breach_at(w), along = breach_along(w), way = vmul(breach_out(w), -1);
    float wide = w ? BREACH_WIDE_SIDE : BREACH_WIDE;
    sfx("crash", vup(at, 20), 1, 380, .5f); sfx("blast", vup(at, 30), 1, 420, .45f); sfx("rumble", at, 1, 420, .6f);
    for (int i = quality_much(30); i > 0; i--)
        air_smoke(vup(vadd(at, vmul(along, rnd(-.5f, .5f) * wide)), rnd(3, 84)), vup(vmul(way, rnd(6, 26)), rnd(-4, 5)), rnd(22, 40), rnd(3.5f, 6), i % 3 ? 0x9A8E80C8u : 0x5A524AB0u);
    for (int i = quality_much(22); i > 0; i--)
        beast_bit(M_BROCK, vup(vadd(at, vmul(along, rnd(-.5f, .5f) * wide)), rnd(10, 80)), vup(vadd(vmul(way, rnd(14, 48)), vmul(along, rnd(-8, 8))), rnd(0, 14)), rnd(2.5f, 4), rnd(2, 6), .05f, 1);
}

void breach_open(int w, int sudden)
{
    if (w < 0 || w >= BREACH_HOLES || !breach_map() || breach_is(w)) return;
    want |= 1 << w; next_ = 0;
    breach_ready(); breach_tick();
    if (sudden) falls(w);
}
void breach_close(int w) { if (breach_is(w)) { want &= ~(1 << w); next_ = 0; } }
/// Another level: the objects went with it. The shape stays.
void breach_clear(void)
{
    mine_gone();
    for (int i = 0; i < 4; i++) { il2_drop(old[i]); old[i] = 0; }
    for (int i = 0; i < 2; i++) { il2_drop(old_go[i]); old_go[i] = 0; }
    want = made = told = failed = hid = 0; next_look = 0;
    if (reading == 3) reading = 0;
}
void breach_tick(void)
{
    static char where[60];
    if (!want && !made) return;
    if (!breach_map() || (made && strcmp(where, map_name()))) { breach_clear(); return; }
    if (rip_wall_open()) { if (made) { mine_gone(); made = 0; } return; }      // the Wall Ripper has the wall in his hands
    if (made && !il2_alive(il2_held(mine[0]))) { made = 0; next_ = 0; }
    if (made && now_s() > next_look) { next_look = now_s() + .5; if (breach_made(BREACH_GATE)) town_gate(0); if (dressed != town_wall()) { made = 0; next_ = 0; } else theirs(0); }      // the look of the town came, or went
    if (want == made || failed || now_s() < next_) return;
    next_ = now_s() + .1;
    if (reading == 0) breach_ready();
    if (reading == 1) return;
    if (reading == 3) { fails(*wallfile_why ? wallfile_why : "the game's own file was not found"); return; }
    if (in_it()) return;
    strncpy(where, map_name(), sizeof where - 1);
    build();
}
