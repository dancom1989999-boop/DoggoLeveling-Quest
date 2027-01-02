#include "rip.h"
#include "beasts.h"
#include "forest.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "sky.h"
#include "vec.h"
#include "wallfile.h"
#include "world.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define HOUSES 1400
#define FLIGHT 2.2f
typedef struct { uint32_t tr, col, rend, copy; V3 p0, p1; Q4 q0, q1; float u, delay, high; } House;
static House hs[HOUSES];
static int hn, looked, made, failed, told;
static const char *why = "";                               // why the wall could not be torn here
static uint32_t wall_go[6], wall_mesh[6], old[4];           // mine: the rest, the left half, the right half, each as wall and as bricks. old: the game's wall and bricks, what shows them and what you bump into
static float wall_u, want_wall;
static double thrown, driven;
static char where[60];

static void *m_find, *m_name, *m_go, *m_parent, *m_rot, *m_on, *m_rend_on, *m_get, *m_col_mesh, *m_set_col_mesh, *m_mat, *m_go_find, *m_path, *m_clone, *m_set_filter_mesh;
static void *t_meshcol, *t_rend, *t_filter;

static void init(void)
{
    if (m_find) return;
    void *ob = il2_class("UnityEngine", "Object"), *co = il2_class("UnityEngine", "Component"), *cl = il2_class("UnityEngine", "Collider"), *tr = il2_class("UnityEngine", "Transform");
    void *go = il2_class("UnityEngine", "GameObject"), *re = il2_class("UnityEngine", "Renderer"), *mc = il2_class("UnityEngine", "MeshCollider");
    t_meshcol = il2_held(il2_hold(il2_type(mc)));
    t_rend = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    m_find = il2_method(ob, "FindObjectsOfType", 1, "Type");
    m_name = il2_method(ob, "get_name", 0, 0);
    m_go = il2_method(co, "get_gameObject", 0, 0);
    m_parent = il2_method(tr, "get_parent", 0, 0);
    m_rot = il2_method(tr, "get_rotation", 0, 0);
    m_on = il2_method(cl, "set_enabled", 1, 0);
    m_rend_on = il2_method(re, "set_enabled", 1, 0);
    m_get = il2_method(go, "GetComponent", 1, "Type");
    m_col_mesh = il2_method(mc, "get_sharedMesh", 0, 0);
    m_set_col_mesh = il2_method(mc, "set_sharedMesh", 1, 0);
    m_mat = il2_method(re, "get_sharedMaterial", 0, 0);
    m_go_find = il2_method(go, "Find", 1, "String");
    m_path = il2_method(il2_class("UnityEngine", "Application"), "get_streamingAssetsPath", 0, 0);
    m_clone = il2_method(ob, "Instantiate", 1, "Object");
    void *mf = il2_class("UnityEngine", "MeshFilter");
    t_filter = il2_held(il2_hold(il2_type(mf)));
    m_set_filter_mesh = il2_method(mf, "set_sharedMesh", 1, 0);
}

static int text(void *t, char *s, int room)                  // a text of the game as plain letters
{
    int n = 0;
    if (il2_is(t, "String")) { const uint16_t *u = (const uint16_t *)((char *)t + 2 * sizeof(void *) + 4); for (; n < UNBOX(t, int32_t) && n < room - 1; n++) s[n] = (char)u[n]; }
    s[n] = 0;
    return n;
}
static void on_(void *m, uint32_t h, int yes) { unsigned char b = yes != 0; void *a[] = { &b }, *o = il2_held(h); if (m && il2_alive(o)) il2_call(m, o, a); }
static void *comp(void *go, void *type) { void *a[] = { type }, *c = m_get && il2_alive(go) && type ? il2_call(m_get, go, a) : 0; return il2_alive(c) ? c : 0; }
static void gone(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }

int rip_map(void) { return strstr(map_name(), "Shiganshina") != 0 && !town_old_here(); }      // the old map has another wall
int rip_wall_open(void) { return made; }

// ---- the houses ----

static int by_place(const void *a, const void *b)
{
    const House *x = a, *y = b;
    int ax = (int)floorf(x->p0.x + .5f), bx = (int)floorf(y->p0.x + .5f), az = (int)floorf(x->p0.z + .5f), bz = (int)floorf(y->p0.z + .5f);
    return ax != bx ? (ax > bx) - (ax < bx) : (az > bz) - (az < bz);
}
// Some houses do not fly to the walls: they pile up into twenty towers in the town, as high as the Wall Ripper. You hook on to them.
#define TOWERS RIP_TOWERS
#define TOWER_HOUSES 11
static const float tower_at[TOWERS][2] = { { -110, -310 }, { 110, -310 }, { 0, -225 }, { -205, -190 }, { 205, -190 }, { -95, -105 }, { 95, -105 }, { 0, 10 }, { -190, 40 }, { 190, 40 }, { -300, -300 }, { 300, -300 }, { -310, -70 }, { 310, -70 }, { -95, 130 }, { 95, 130 }, { -270, 170 }, { 270, 170 }, { 0, 230 }, { 0, -110 } };
static float tower_y[TOWERS];
static signed char in_tower[HOUSES];
static double shake_at;
static int was_shaking;
static uint32_t dice;
static float roll(void) { dice = dice * 1103515245u + 12345u; return (dice >> 16 & 0x7fff) / 32768.f; }

/// Where each one ends up: heaped against the wall on its own side of the town, three deep, one on top of the other.
static void plan(void)
{
    static short count[2][400];
    memset(count, 0, sizeof count);
    dice = 20261227;
    memset(in_tower, -1, sizeof in_tower);
    for (int t = 0; t < TOWERS && hn > TOWERS * TOWER_HOUSES; t++)
        for (int k = 0; k < TOWER_HOUSES; k++) {             // the closest houses that are still free
            int best = -1;
            float near = 1e9f;
            for (int i = 0; i < hn; i++) { float d = hypotf(hs[i].p0.x - tower_at[t][0], hs[i].p0.z - tower_at[t][1]); if (in_tower[i] < 0 && d < near) { near = d; best = i; } }
            if (best < 0) break;
            House *h = &hs[best];
            int level = k < 8 ? k / 2 : k - 4, two = k < 8;
            float turn = level * 1.5708f + roll() * .5f, out = two ? (k % 2 ? 6.f : -6.f) : 0;
            in_tower[best] = (signed char)t;
            if (!k) tower_y[t] = h->p0.y;
            h->p1 = (V3){ tower_at[t][0] + cosf(turn) * out, tower_y[t] + level * 12.5f, tower_at[t][1] + sinf(turn) * out };
            h->q1 = qturn((roll() - .5f) * 14, roll() * 360, (roll() - .5f) * 14);
            h->delay = hypotf(h->p0.x, h->p0.z + 400) / 170 + level * .25f;
            h->high = 70 + level * 8;
        }
    for (int i = 0; i < hn; i++) {
        House *h = &hs[i];
        V3 p = h->p0;
        int side = p.x >= 0;
        if (in_tower[i] >= 0) continue;
        float s, wx, wz, nx, nz, sg = side ? 1 : -1;
        if (p.z <= 55) { s = p.z + 440; wx = sg * 392; wz = p.z; nx = -sg; nz = 0; }                // the straight walls on both sides
        else { float a = clampf(atan2f(fabsf(p.x), p.z - 55), .12f, PI / 2); s = 495 + (PI / 2 - a) * 392; wx = sg * sinf(a) * 392; wz = 55 + cosf(a) * 392; nx = -sg * sinf(a); nz = -cosf(a); }     // the round wall at the front
        int b = (int)clampf(s / 16, 0, 399), k = count[side][b]++, row = k % 3, level = k / 3;
        float in = 10 + row * 13 + roll() * 4, along = (roll() - .5f) * 8;
        h->p1 = (V3){ wx + nx * in - nz * along, p.y + level * 12.5f, wz + nz * in + nx * along };
        h->q1 = qturn((roll() - .5f) * 50 + (level ? (roll() - .5f) * 50 : 0), roll() * 360, (roll() - .5f) * 50);
        h->delay = hypotf(p.x, p.z + 400) / 170;             // the roar runs through the town from the back wall
        h->high = 30 + roll() * 45;
    }
}

static void look(void)
{
    char s[24];
    looked = 1;
    init();
    void *a[] = { t_meshcol }, *all = t_meshcol && m_find ? il2_call(m_find, 0, a) : 0;
    uint32_t keep = all ? il2_hold(all) : 0;
    for (int i = 0; i < il2_count(all) && hn < HOUSES; i++) {
        void *c = il2_items(all)[i], *go = il2_alive(c) ? il2_call(m_go, c, 0) : 0, *tr = go_transform(go), *up = tr ? il2_call(m_parent, tr, 0) : 0;
        if (!il2_alive(up) || !text(il2_call(m_name, go, 0), s, sizeof s) || strncmp(s, "House", 5)) continue;
        void *upgo = il2_call(m_go, up, 0);
        if (!il2_alive(upgo) || !text(il2_call(m_name, upgo, 0), s, sizeof s) || strncmp(s, "Houses_", 7)) continue;
        void *r = comp(go, t_rend), *q = m_rot ? il2_call(m_rot, tr, 0) : 0;
        if (!r || !q) continue;
        House *h = &hs[hn++];
        memset(h, 0, sizeof *h);
        h->tr = il2_hold(tr); h->col = il2_hold(c); h->rend = il2_hold(r);
        h->p0 = game_pos(tr);
        h->q0 = UNBOX(q, Q4);
    }
    il2_drop(keep);
    qsort(hs, hn, sizeof *hs, by_place);
    plan();
    say("%d houses for the Wall Ripper to throw", hn);
}

static Q4 between(Q4 a, Q4 b, float k)
{
    if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = (Q4){ -b.x, -b.y, -b.z, -b.w };
    Q4 q = { a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k, a.w + (b.w - a.w) * k };
    float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return l > 1e-6f ? (Q4){ q.x / l, q.y / l, q.z / l, q.w / l } : a;
}

static void houses(float dt)
{
    double now = now_s();
    int fresh = 0;
    if (!hn || !il2_alive(il2_held(hs[0].tr))) return;
    float since = (float)(now - shake_at), shake = shake_at > 0 && since > 0 && since < 3.2f ? sinf(since / 3.2f * PI) : 0;
    int still = was_shaking;
    V3 me;
    int have_me = my_head(&me, 0);
    was_shaking = shake > 0;
    for (int i = 0; i < hn; i++) {
        House *h = &hs[i];
        float u = thrown > 0 ? clamp01((float)(now - thrown - h->delay) / FLIGHT) : clampf(h->u - dt / 1.6f, 0, 1);
        if (u == h->u && !(u >= 1 && (shake > 0 || still))) continue;
        void *tr = il2_held(h->tr);
        if (!il2_alive(tr)) continue;
        if (!h->copy) {                                      // the game draws all houses as one piece that can't move: this one gets its own picture
            if (fresh++ >= 50) continue;                     // not all in the same moment
            void *c = il2_held(h->col), *r = il2_held(h->rend), *mesh = m_col_mesh && il2_alive(c) ? il2_call(m_col_mesh, c, 0) : 0, *mat = m_mat && il2_alive(r) ? il2_call(m_mat, r, 0) : 0;
            void *go = il2_alive(mesh) && il2_alive(mat) ? thing("DoggoLeveling_House", tr, (V3){ 0, 0, 0 }, mesh, mat) : 0;
            if (!go) { h->u = u; continue; }
            h->copy = il2_hold(go);
            on_(m_rend_on, h->rend, 0);
            on_(m_on, h->col, 0);
            if (i % 9 == 0) beast_bit(M_BDUST, vup(h->p0, 3), (V3){ 0, 2, 0 }, 1.6f, 6, 9, 0);
            if (i % 40 == 0) sfx("break", h->p0, .8f, 60, rnd(.5f, .8f));
        }
        float was = h->u, e = smooth(u), air = 4 * u * (1 - u);
        h->u = u;
        if (u <= 0) {                                        // home again
            game_place(tr, h->p0, h->q0);
            gone(&h->copy);
            on_(m_rend_on, h->rend, 1);
            on_(m_on, h->col, 1);
            continue;
        }
        V3 p = vup(vlerp(h->p0, h->p1, e), h->high * air);
        if (thrown > 0 && u > .1f && u < .97f && have_me && vdist(vup(p, 5), me) < 8.5f) beasts_hurt(p);       // a house in flight
        float hop = u >= 1 ? shake * fabsf(sinf(since * 13 + i * 1.7f)) : 0;        // the quake: everything that lies there hops
        if (hop > 0) p.y += hop * (in_tower[i] >= 0 ? .7f : 2.2f);
        game_place(tr, p, qmul(between(h->q0, h->q1, e), qturn(air * 140 + hop * 5 * sinf(i * 2.3f), 0, air * 100 + hop * 5 * cosf(i * 1.9f))));
        if (u >= 1 && was < 1) {                             // it lies there now: you can stand on it and hook it
            on_(m_on, h->col, 1);
            if (i % 12 == 0) beast_bit(M_BDUST, vup(h->p1, 2), (V3){ 0, 1.5f, 0 }, 1.4f, 7, 9, 0);
            if (i % 30 == 0) sfx("break", h->p1, .9f, 70, rnd(.4f, .7f));
        } else if (u < 1 && was >= 1) on_(m_on, h->col, 0);
    }
}

// ---- the wall ----

#define HINGE_X 400.f
#define HINGE_Z -454.f
static const V3 none_ = { 0, 0, 0 };

/// Which piece a triangle belongs to: 0 = what stays, 1 = the left half of the back wall (x below 0), 2 = the right half, -1 = it breaks off.
static int piece(const WallMesh *m, int t, int bricks)
{
    const float *a = m->pos + m->tri[t * 3] * 3, *b = m->pos + m->tri[t * 3 + 1] * 3, *c = m->pos + m->tri[t * 3 + 2] * 3;
    float back = bricks ? 0 : -440.5f, lo = fminf(a[0], fminf(b[0], c[0])), hi = fmaxf(a[0], fmaxf(b[0], c[0]));
    if (a[2] >= back || b[2] >= back || c[2] >= back) return 0;
    if (lo < -.01f && hi > .01f) return -1;                  // right where it tears
    return a[0] + b[0] + c[0] < 0 ? 1 : 2;
}

static void *part_mesh(const WallMesh *m, int which, int bricks, V3 origin)
{
    int town = town_wall(), room = town ? m->tris * 3 : m->verts;      // the new look: every corner of a triangle has its own place in the picture
    int *map = malloc(sizeof(int) * m->verts), *t = malloc(sizeof(int) * m->tris * 3), vn = 0, tn = 0;
    V3 *v = malloc(sizeof(V3) * room), *n = calloc(room, sizeof(V3));
    float *uv = malloc(sizeof(float) * 2 * room);
    void *mesh = 0;
    if (map && t && v && n && uv) {
        for (int i = 0; i < m->verts; i++) map[i] = -1;
        for (int i = 0; i < m->tris; i++) {
            if (piece(m, i, bricks) != which) continue;
            for (int k = 0; k < 3; k++) {
                int o = m->tri[i * 3 + k];
                if (map[o] < 0 || town) { map[o] = vn; v[vn] = (V3){ m->pos[o * 3] - origin.x, m->pos[o * 3 + 1] - origin.y, m->pos[o * 3 + 2] - origin.z }; uv[vn * 2] = m->uv[o * 2]; uv[vn * 2 + 1] = m->uv[o * 2 + 1]; vn++; }
                t[tn++] = map[o];
            }
            V3 a = v[t[tn - 3]], b = v[t[tn - 2]], c = v[t[tn - 1]], face = vcross(vsub(b, a), vsub(c, a));
            for (int k = 1; k <= 3; k++) n[t[tn - k]] = vadd(n[t[tn - k]], face);
        }
        for (int i = 0; i < vn; i++) n[i] = vlen(n[i]) > 1e-9f ? vunit(n[i]) : (V3){ 0, 1, 0 };
        for (int i = 0; i < vn && town; i++) town_lay(vadd(v[i], origin), n[i], uv + i * 2);
        mesh = mesh_raw(v, n, uv, vn, t, tn);
        if (town) town_light(mesh, v, n, origin, vn);
    }
    free(map); free(t); free(v); free(n); free(uv);
    return mesh;
}

/// One piece of mine: a copy of the game's own wall with another shape in it, so it has the same stone, the same light and shade,
/// and you bump into it and can hook it the same way.
static void *piece_go(void *mesh, void *like_go, V3 at)
{
    void *a[] = { like_go }, *go = m_clone && il2_alive(mesh) && il2_alive(like_go) ? il2_call(m_clone, 0, a) : 0;
    if (!il2_alive(go)) return 0;
    void *f = comp(go, t_filter), *c = comp(go, t_meshcol), *m[] = { mesh };
    if (!f || !c || !m_set_filter_mesh || !m_set_col_mesh) { game_destroy(go); return 0; }
    il2_call(m_set_filter_mesh, f, m);
    il2_call(m_set_col_mesh, c, m);
    game_place(go_transform(go), at, qturn(0, 0, 0));
    town_dress(go);
    return go;
}

/// Something to stand on and to hook, made of plain numbers: a copy of the wall that is not drawn, with another shape. For the new Shiganshina.
void *rip_solid(void *mesh, V3 at)
{
    init();
    static uint32_t walls;                                   // looking for it goes through the whole map, so only once
    void *like = il2_held(walls);
    if (!il2_alive(like)) { void *n[] = { il2_str("Walls") }; il2_drop(walls); like = m_go_find ? il2_call(m_go_find, 0, n) : 0; walls = like ? il2_hold(like) : 0; }
    void *a[] = { like };
    void *go = m_clone && il2_alive(mesh) && il2_alive(like) ? il2_call(m_clone, 0, a) : 0;
    if (!il2_alive(go)) return 0;
    void *c = comp(go, t_meshcol), *m[] = { mesh };
    if (!c || !m_set_col_mesh) { game_destroy(go); return 0; }
    unsigned char no = 0, yes = 1;
    void *r = comp(go, t_rend), *b[] = { &no }, *d[] = { &yes };
    if (r) il2_call(m_rend_on, r, b);
    game_scale(go_transform(go), (V3){ 1, 1, 1 });           // the wall of the Crystal Caverns is 1536 times as big as its shape: ours must not be
    il2_call(m_set_col_mesh, c, m);
    il2_call(m_on, c, d);
    game_place(go_transform(go), at, qturn(0, 0, 0));
    return go;
}

// ---- for the holes of breach.c ----
int rip_file(char *to, int room)
{
    char s[400], *file, *end;
    init();
    if (!m_path || !text(il2_call(m_path, 0, 0), s, sizeof s) || !(file = strstr(s, "file://")) || !(end = strchr(file, '!'))) return 0;
    *end = 0;
    strncpy(to, file + 7, room - 1); to[room - 1] = 0;
    return 1;
}
void rip_on(int solid, uint32_t h, int on) { init(); on_(solid ? m_on : m_rend_on, h, on); }
int rip_walls(uint32_t o[4], uint32_t g[2])
{
    init();
    for (int i = 0; i < 2; i++) {
        void *n[] = { il2_str(i ? "Brick" : "Walls") }, *go = m_go_find ? il2_call(m_go_find, 0, n) : 0, *r = comp(go, t_rend), *c = comp(go, t_meshcol);
        if (!r || !c) return 0;
        g[i] = il2_hold(go); o[i * 2] = il2_hold(r); o[i * 2 + 1] = il2_hold(c);
    }
    return 1;
}
void *rip_piece(void *mesh, void *like)
{
    init();
    void *go = piece_go(mesh, like, none_);
    if (!go) return 0;
    unsigned char yes = 1;
    void *a[] = { &yes };
    il2_call(m_rend_on, comp(go, t_rend), a); il2_call(m_on, comp(go, t_meshcol), a);
    return go;
}

static void wall_gone(void)
{
    for (int i = 0; i < 6; i++) gone(&wall_go[i]);
    for (int i = 0; i < 6; i++) gone(&wall_mesh[i]);
    on_(m_rend_on, old[0], 1); on_(m_on, old[1], 1); on_(m_rend_on, old[2], 1); on_(m_on, old[3], 1);
    for (int i = 0; i < 4; i++) { il2_drop(old[i]); old[i] = 0; }
    made = 0;
    town_watch();
}

static void wall_make(void)
{
    char apk[400];
    WallMesh w, b;
    init();
    void *n1[] = { il2_str("Walls") }, *n2[] = { il2_str("Brick") }, *walls = m_go_find ? il2_call(m_go_find, 0, n1) : 0, *brick = m_go_find ? il2_call(m_go_find, 0, n2) : 0;
    void *wr = comp(walls, t_rend), *wc = comp(walls, t_meshcol), *br = comp(brick, t_rend), *bc = comp(brick, t_meshcol);
    failed = 1;                                              // once for each level
    char *file = 0, *end = 0;               // "jar:file:///data/app/.../base.apk!/assets"
    why = !wr || !wc || !br || !bc ? "the wall of this map was not found" : "the game's own file was not found";
    if (!wr || !wc || !br || !bc || !m_path || !text(il2_call(m_path, 0, 0), apk, sizeof apk) || !(file = strstr(apk, "file://")) || !(end = strchr(file, '!'))) { say("the wall of this map was not found: the Wall Ripper comes through it without tearing it"); return; }
    *end = 0;
    file += 7;
    if (!wallfile_read(file, &w, &b)) { why = wallfile_why; say("the wall's shape could not be read from %s: %s", file, wallfile_why); return; }
    int ok = 1;
    for (int i = 0; i < 3; i++) {
        V3 at = i ? (V3){ i == 1 ? -HINGE_X : HINGE_X, 0, HINGE_Z } : none_;
        void *m1 = part_mesh(&w, i, 0, at), *m2 = part_mesh(&b, i, 1, at), *go = piece_go(m1, walls, at), *go2 = piece_go(m2, brick, at);
        if (m1) wall_mesh[i * 2] = il2_hold(m1);
        if (m2) wall_mesh[i * 2 + 1] = il2_hold(m2);
        if (go) wall_go[i * 2] = il2_hold(go);
        if (go2) wall_go[i * 2 + 1] = il2_hold(go2);
        ok &= go && go2;
    }
    wallfile_free(&w); wallfile_free(&b);
    old[0] = il2_hold(wr); old[1] = il2_hold(wc); old[2] = il2_hold(br); old[3] = il2_hold(bc);
    if (!ok) { why = "the pieces of the wall could not be made"; wall_gone(); say("the pieces of the wall could not be made"); return; }
    on_(m_rend_on, old[0], 0); on_(m_on, old[1], 0); on_(m_rend_on, old[2], 0); on_(m_on, old[3], 0);
    made = 1;
    failed = 0;
    say("the back wall is in three pieces now");
}

static void wall(float dt)
{
    if (want_wall > 0 && !made && !failed && rip_map()) wall_make();
    if (!made) { wall_u = 0; return; }
    if (!il2_alive(il2_held(wall_go[2]))) { made = 0; return; }
    float before = wall_u;
    wall_u = driven > 0 ? want_wall : clampf(wall_u - dt / 3, 0, 1);         // when the boss is gone it shuts by itself
    if (wall_u == before && wall_u > 0) return;
    float e = smooth(wall_u);
    for (int i = 1; i < 3; i++) {
        float s = i == 1 ? -1 : 1;
        for (int k = 0; k < 2; k++) game_place(go_transform(il2_held(wall_go[i * 2 + k])), (V3){ s * (HINGE_X + 38 * e), 0, HINGE_Z }, qturn(0, -s * 5 * e, 0));
    }
    if (wall_u <= 0 && driven <= 0) wall_gone();
}

// ---- night: the sky of Utgard Keep, as a very big box around the town. The game on the headset has no way left to change its own sky,
// so this one stands in front of it. Its six pictures are read from the game's own file, like the wall. The town gets dark with it: sky.c. ----

#define SKY_R 1000.f
static uint32_t sky_tex[6], sky_mesh[6], sky_mat[6], sky_go, sky_white;
static int sky_tried, sky_shown;
static float town_night, town_tint = 1;

static void sky_make(void)
{
    static const char *const names[6] = { "Night Moon Burst_Cam_0_Front+Z", "Night Moon Burst_Cam_1_Back-Z", "Night Moon Burst_Cam_2_Left+X", "Night Moon Burst_Cam_3_Right-X", "Night Moon Burst_Cam_4_Up+Y", "Night Moon Burst_Cam_5_Down-Y" };
    // Each side as you see it from inside: bottom left, bottom right, top right, top left.
    static const float corner[6][4][3] = {
        { { -1, -1, 1 }, { 1, -1, 1 }, { 1, 1, 1 }, { -1, 1, 1 } },          // front: +z
        { { 1, -1, -1 }, { -1, -1, -1 }, { -1, 1, -1 }, { 1, 1, -1 } },      // back: -z
        { { 1, -1, 1 }, { 1, -1, -1 }, { 1, 1, -1 }, { 1, 1, 1 } },          // the picture called left: +x
        { { -1, -1, -1 }, { -1, -1, 1 }, { -1, 1, 1 }, { -1, 1, -1 } },      // the picture called right: -x
        { { -1, 1, 1 }, { 1, 1, 1 }, { 1, 1, -1 }, { -1, 1, -1 } },          // up: its bottom edge is over the front
        { { -1, -1, -1 }, { 1, -1, -1 }, { 1, -1, 1 }, { -1, -1, 1 } } };    // down: its top edge is under the front
    char apk[400], *file = 0, *end = 0;
    sky_tried = 1;
    init();
    int ready = 1;
    for (int i = 0; i < 6; i++) ready &= il2_alive(il2_held(sky_tex[i]));
    if (!ready) {                                            // once for as long as the game runs: they stay
        unsigned char *data[6];
        int bytes[6], wide[6], high[6], format[6];
        if (!m_path || !text(il2_call(m_path, 0, 0), apk, sizeof apk) || !(file = strstr(apk, "file://")) || !(end = strchr(file, '!'))) { why = "night sky: the game's own file was not found"; return; }
        *end = 0;
        int n = wallfile_pictures(file + 7, names, 6, data, bytes, wide, high, format);
        for (int i = 0; i < 6 && n == 6; i++) { void *t = texture_packed(data[i], bytes[i], wide[i], high[i], format[i]); il2_drop(sky_tex[i]); sky_tex[i] = t ? il2_hold(t) : 0; }
        for (int i = 0; i < 6; i++) free(data[i]);
        if (n < 6) { why = "night sky: the sky of Utgard Keep was not found in the game's data"; return; }
        for (int i = 0; i < 6; i++) if (!il2_alive(il2_held(sky_tex[i]))) { why = "night sky: its pictures could not be made"; return; }
    }
    if (!il2_alive(il2_held(sky_white))) { static const unsigned char px[16] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 }; void *t = texture_raw(px, 2, 2, 1); il2_drop(sky_white); sky_white = t ? il2_hold(t) : 0; }
    void *base = paint_of(M_WALLSLAB), *root = base ? thing("DoggoLeveling_Sky", 0, (V3){ 0, 0, 0 }, 0, 0) : 0;
    if (!root) { why = "night sky: not ready yet"; sky_tried = 0; return; }
    sky_go = il2_hold(root);
    for (int i = 0; i < 6; i++) {
        V3 v[4], nrm[4];
        float e = 1.f / 2048, uv[8] = { e, e, 1 - e, e, 1 - e, 1 - e, e, 1 - e };      // a little inside the edge, or the other edge shows through
        int t[12] = { 0, 1, 2, 0, 2, 3, 0, 2, 1, 0, 3, 2 };                             // seen from both sides
        for (int k = 0; k < 4; k++) { v[k] = (V3){ corner[i][k][0] * SKY_R, corner[i][k][1] * SKY_R, corner[i][k][2] * SKY_R }; nrm[k] = (V3){ 0, 1, 0 }; }       // the same light on every side
        void *mesh = mesh_raw(v, nrm, uv, 4, t, 12), *mat = material_like(base);
        if (!mesh || !mat) { why = "night sky: its shape could not be made"; continue; }
        material_picture(mat, il2_held(sky_tex[i]), il2_held(sky_white), 1);
        il2_drop(sky_mesh[i]); sky_mesh[i] = il2_hold(mesh);
        il2_drop(sky_mat[i]); sky_mat[i] = il2_hold(mat);
        thing("side", go_transform(root), (V3){ 0, 0, 0 }, mesh, mat);
    }
    sky_shown = 1;
    say("night over Shiganshina: the sky of Utgard Keep stands around the town");
}

static void town_sky(float dt)
{
    int want = driven > 0 && thrown > 0 && now_s() >= thrown && rip_map();
    void *go = il2_held(sky_go);
    if (want && !il2_alive(go) && !sky_tried) {
        const char *before = why;
        sky_make();
        if (why != before && sky_tried) { tell("The night sky can't be shown on this device: %s", why); net_msg(1, 0, "beastwhy", "s", why); }
        go = il2_held(sky_go);
    }
    if (il2_alive(go) && want != sky_shown) { sky_shown = want; go_show(go, want); }
    town_night += clampf((want && il2_alive(go) ? 1 : 0) - town_night, -dt * .5f, dt * .5f);
    sky_town(town_night);
    float k = 1 / (1 - sky_town_veil() * .9f);               // the night lies over the sky, too: so that one is brighter by as much
    if (fabsf(k - town_tint) > .01f) { town_tint = k; for (int i = 0; i < 6; i++) material_tint(il2_held(sky_mat[i]), k, k, k, 1); }
}

void rip_drive(float w, double thrown_at)
{
    if (strcmp(where, map_name())) { rip_clear(); strncpy(where, map_name(), sizeof where - 1); }      // another level: what I knew is gone
    want_wall = clamp01(w); thrown = thrown_at; driven = now_s();
    if (!looked && rip_map()) look();
}

// ---- the three bridges with their towers over the river: the Wall Ripper tears one out and throws it ----

#define BRIDGES 3
static uint32_t bridge_go[BRIDGES];
static V3 bridge_p0[BRIDGES];
static int bridge_looked, bridge_gone_;                      // bridge_gone_: one bit for each that was thrown

static void bridges_look(void)
{
    static const char *const names[BRIDGES] = { "ShigBridge", "ShigBridge (1)", "ShigBridge (2)" };
    bridge_looked = 1;
    init();
    for (int i = 0; i < BRIDGES; i++) {
        void *n[] = { il2_str(names[i]) }, *go = m_go_find ? il2_call(m_go_find, 0, n) : 0, *tr = il2_alive(go) ? go_transform(go) : 0;
        il2_drop(bridge_go[i]);
        bridge_go[i] = tr ? il2_hold(go) : 0;
        if (tr) bridge_p0[i] = game_pos(tr);
    }
}
/// The bridge closest to this place that still stands, -1 = none.
int rip_bridge_near(V3 p)
{
    int best = -1;
    float near = 1e9f;
    if (!rip_map()) return -1;
    if (!bridge_looked) bridges_look();
    for (int i = 0; i < BRIDGES; i++) if (!(bridge_gone_ >> i & 1) && il2_alive(il2_held(bridge_go[i])) && vdist(p, bridge_p0[i]) < near) { near = vdist(p, bridge_p0[i]); best = i; }
    return best;
}
V3 rip_bridge_at(int i) { return i >= 0 && i < BRIDGES ? bridge_p0[i] : (V3){ 0, 0, 0 }; }
/// Where it is right now: in its claws, or in the air.
void rip_bridge_put(int i, V3 at, Q4 turn)
{
    void *go = i >= 0 && i < BRIDGES ? il2_held(bridge_go[i]) : 0;
    if (il2_alive(go)) game_place(go_transform(go), at, turn);
}
/// It was thrown and broke: it is not there until the boss is gone.
void rip_bridge_broke(int i)
{
    void *go = i >= 0 && i < BRIDGES ? il2_held(bridge_go[i]) : 0;
    if (!il2_alive(go)) return;
    bridge_gone_ |= 1 << i;
    go_show(go, 0);
}
static void bridges_back(void)
{
    for (int i = 0; i < BRIDGES && bridge_looked; i++) {
        void *go = il2_held(bridge_go[i]);
        if (!il2_alive(go)) continue;
        go_show(go, 1);
        game_place(go_transform(go), bridge_p0[i], qturn(0, 0, 0));
    }
    bridge_gone_ = 0;
}

int rip_tower(V3 p)
{
    if (thrown <= 0 || now_s() - thrown < FLIGHT + 7 || hn <= TOWERS * TOWER_HOUSES) return -1;
    for (int t = 0; t < TOWERS; t++) if (hypotf(p.x - tower_at[t][0], p.z - tower_at[t][1]) < 19 && p.y < tower_y[t] + 96 && p.y > tower_y[t] - 2) return t;
    return -1;
}
V3 rip_tower_top(int t) { return t >= 0 && t < TOWERS ? (V3){ tower_at[t][0], tower_y[t] + 80, tower_at[t][1] } : (V3){ 0, 0, 0 }; }
void rip_shake(double at) { shake_at = at; }

void rip_heard_why(void *t, const char *who)
{
    char s[120];
    if (!text(t, s, sizeof s)) return;
    say("%s: the wall is not torn on their device: %s", who, s);
    if (am_host) tell("%s does not see the wall torn: %s", who, s);
}

void rip_tick(float dt)
{
    if (!looked && !made) return;
    if ((hn && !il2_alive(il2_held(hs[0].tr))) || strcmp(where, map_name())) { rip_clear(); return; }
    if (driven > 0 && now_s() - driven > .6) { driven = 0; want_wall = 0; thrown = 0; bridges_back(); }       // it is gone
    wall(dt);
    houses(dt);
    town_sky(dt);
    if (failed && !told && want_wall > 0) {                  // say it, and tell the host, so it can be mended
        told = 1;
        tell("The wall can't be torn open on this device: %s. The fight is the same", why);
        net_msg(1, 0, "beastwhy", "s", why);
    }
}

void rip_clear(void)
{
    for (int i = 0; i < hn; i++) { il2_drop(hs[i].tr); il2_drop(hs[i].col); il2_drop(hs[i].rend); il2_drop(hs[i].copy); }
    for (int i = 0; i < 6; i++) { il2_drop(wall_go[i]); wall_go[i] = 0; il2_drop(wall_mesh[i]); wall_mesh[i] = 0; }
    for (int i = 0; i < 4; i++) { il2_drop(old[i]); old[i] = 0; }
    for (int i = 0; i < BRIDGES; i++) { il2_drop(bridge_go[i]); bridge_go[i] = 0; }
    bridge_looked = bridge_gone_ = 0;
    for (int i = 0; i < 6; i++) { il2_drop(sky_mesh[i]); sky_mesh[i] = 0; il2_drop(sky_mat[i]); sky_mat[i] = 0; }      // the pictures stay: they are made once
    il2_drop(sky_go); sky_go = 0; sky_tried = sky_shown = 0;
    town_night = 0; town_tint = 1; sky_town(0);
    hn = looked = made = failed = told = 0;
    wall_u = want_wall = 0;
    thrown = driven = 0;
    shake_at = 0; was_shaking = 0;
}
