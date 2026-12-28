#include "forest.h"
#include "air.h"
#include "beasts.h"
#include "game.h"
#include "games.h"
#include "mountain.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "sky.h"
#include "vec.h"
#include "world.h"
#include <stdlib.h>
#include <string.h>

#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.balign 4\n.previous\n"); extern const unsigned char name[]
DATA(forest_pak, "forest.pak");
DATA(foresttex_bin, "foresttex.bin");

// ---- what is in the file: tools/forest.py wrote it ----
#define MODELS 128
#define TYPES 8
#define HIGHS 6
enum { E_HOUSE, E_REFILL, E_TREE, E_GROVE, KINDS };
typedef struct { const char *name; const unsigned char *data; float *box, step; int vn, tn, bn, glow, raw, packed; uint32_t mesh, lamps; } Shape;      // each building is packed on its own, and there is only one of each
typedef struct { unsigned char kind, what, state; short cell; V3 at; float yaw; uint32_t go; int boxes, felled; } Ent;      // state: 0 not there, 1 being built, 2 there
typedef struct { int x, z, trees; uint32_t go, mesh; char shown, failed; } Cell;
#define CELL 160.f
#define CELLS 200
static Shape shape[MODELS];
static int refill_shape, giant_shape = -1;
static Ent *ents;
static int road_n, ent_n, circle_n, solid_n, walk_n, cell_n;
static float *circle;
static const float *solid, *walk, *trunk, *road;   // the last one: 96 points around the path of the map. x, z, how wide, how high: the new things, and the trees of the map itself; x, z; for 8 kinds at 6 heights: height, x, z, how thick
static Cell cells[CELLS];

// Unpacks what zlib packed (without its own head). 1 if everything came out.
typedef struct { const unsigned char *p, *end; uint32_t bits; int n; } Bits;
typedef struct { unsigned short count[16], symbol[288]; } Codes;
static int take(Bits *b, int n)
{
    while (b->n < n) { b->bits |= (uint32_t)(b->p < b->end ? *b->p : 0) << b->n; b->p++; b->n += 8; }
    int v = (int)(b->bits & ((1u << n) - 1));
    b->bits >>= n; b->n -= n;
    return v;
}
static void codes(Codes *c, const unsigned char *len, int n)
{
    unsigned short at[16];
    memset(c->count, 0, sizeof c->count);
    for (int i = 0; i < n; i++) c->count[len[i]]++;
    c->count[0] = 0; at[1] = 0;
    for (int i = 1; i < 15; i++) at[i + 1] = at[i] + c->count[i];
    for (int i = 0; i < n; i++) if (len[i]) c->symbol[at[len[i]]++] = (unsigned short)i;
}
static int symbol(Bits *b, const Codes *c)
{
    int code = 0, first = 0, at = 0;
    for (int l = 1; l < 16; l++) {
        code |= take(b, 1);
        int n = c->count[l];
        if (code - n < first) return c->symbol[at + code - first];
        at += n; first = (first + n) << 1; code <<= 1;
    }
    return -1;
}
static int unpack(const unsigned char *in, int size, unsigned char *out, int room)
{
    static const unsigned short lb[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 }, db[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const unsigned char le[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 }, de[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 }, order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    static Codes ll, dd;
    Bits b = { in, in + size, 0, 0 };
    int o = 0, last;
    do {
        last = take(&b, 1);
        int type = take(&b, 2);
        unsigned char len[320] = { 0 };
        if (type == 0) {
            b.p -= b.n / 8; b.bits = 0; b.n = 0;             // whole bytes that were read too early go back
            int n = b.p[0] | b.p[1] << 8;
            b.p += 4;
            if (o + n > room || b.p + n > b.end) return 0;
            memcpy(out + o, b.p, n); o += n; b.p += n;
            continue;
        }
        if (type == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; codes(&ll, len, 288); memset(len, 5, 30); codes(&dd, len, 30); }
        else if (type == 2) {
            int nl = take(&b, 5) + 257, nd = take(&b, 5) + 1, nc = take(&b, 4) + 4, i = 0;
            for (int k = 0; k < nc; k++) len[order[k]] = (unsigned char)take(&b, 3);
            codes(&ll, len, 19);
            memset(len, 0, sizeof len);
            while (i < nl + nd) {
                int v = symbol(&b, &ll), n = 1, was = 0;
                if (v < 0) return 0;
                if (v < 16) was = v;
                else if (v == 16) { if (!i) return 0; was = len[i - 1]; n = 3 + take(&b, 2); }
                else n = v == 17 ? 3 + take(&b, 3) : 11 + take(&b, 7);
                if (i + n > nl + nd) return 0;
                while (n--) len[i++] = (unsigned char)was;
            }
            codes(&dd, len + nl, nd); codes(&ll, len, nl);
        }
        else return 0;
        for (;;) {
            int v = symbol(&b, &ll);
            if (v < 0 || b.p > b.end + 4) return 0;
            if (v == 256) break;
            if (v < 256) { if (o >= room) return 0; out[o++] = (unsigned char)v; continue; }
            if ((v -= 257) >= 29) return 0;
            int n = lb[v] + take(&b, le[v]), d = symbol(&b, &dd);
            if (d < 0 || d >= 30) return 0;
            d = db[d] + take(&b, de[d]);
            if (d > o || o + n > room) return 0;
            while (n--) { out[o] = out[o - d]; o++; }
        }
    } while (!last);
    return o == room;
}

static void read_file(void)
{
    const unsigned char *p = forest_pak + 4;
    int32_t h[4], z[2], n;
    memcpy(&n, p, 4); p += 4;
    for (int i = 0; i < n && i < MODELS; i++) {
        float step;
        memcpy(h, p + 12, 16); memcpy(&step, p + 28, 4); memcpy(z, p + 32, 8);
        shape[i] = (Shape){ (const char *)p, p + 40, 0, step, h[0], h[1], h[2], h[3], z[0], z[1], 0, 0 };
        p += 40 + (z[1] + 3) / 4 * 4;
        if (!strncmp(shape[i].name, "refill", 12)) refill_shape = i;
        if (!strncmp(shape[i].name, "giant", 12)) giant_shape = i;
    }
    int32_t houses, refills, trees, groves;
    const unsigned char *a = p; memcpy(&houses, a, 4); p += 4 + houses * 20;
    const unsigned char *b = p; memcpy(&refills, b, 4); p += 4 + refills * 16;
    const unsigned char *c = p; memcpy(&trees, c, 4); p += 4 + trees * 16;
    const unsigned char *d = p; memcpy(&groves, d, 4); p += 4 + groves * 12;
    ents = calloc(houses + refills + trees + groves, sizeof *ents);
    if (!ents) return;
    for (int i = 0; i < houses; i++) { const float *f = (const float *)(a + 4 + i * 20); ents[ent_n++] = (Ent){ E_HOUSE, *(const int32_t *)f, 0, -1, { f[1], f[2], f[3] }, f[4], 0, 0 }; }
    for (int i = 0; i < refills; i++) { const float *f = (const float *)(b + 4 + i * 16); ents[ent_n++] = (Ent){ E_REFILL, 0, 0, -1, { f[0], f[1], f[2] }, f[3], 0, 0 }; }
    for (int i = 0; i < trees; i++) {
        const float *f = (const float *)(c + 4 + i * 16);
        int x = (int)floorf(f[1] / CELL), z = (int)floorf(f[2] / CELL), k = 0;
        while (k < cell_n && (cells[k].x != x || cells[k].z != z)) k++;
        if (k == cell_n) { if (cell_n == CELLS) k = -1; else cells[cell_n++] = (Cell){ x, z, 0, 0, 0, 0, 0 }; }
        if (k >= 0) cells[k].trees++;
        ents[ent_n++] = (Ent){ E_TREE, *(const int32_t *)f, 0, k, { f[1], 0, f[2] }, f[3], 0, 0 };
    }
    for (int i = 0; i < groves; i++) { const float *f = (const float *)(d + 4 + i * 12); ents[ent_n++] = (Ent){ E_GROVE, 0, 0, -1, { f[0], 0, f[1] }, f[2], 0, 0 }; }          // after the trees, as in the PC version: the numbers of the trees go over the net
    memcpy(&circle_n, p, 4); circle = malloc(circle_n * 16); if (circle) memcpy(circle, p + 4, circle_n * 16); else circle_n = 0; p += 4 + circle_n * 16;
    memcpy(&solid_n, p, 4); solid = (const float *)(p + 4); p += 4 + solid_n * 16;
    memcpy(&walk_n, p, 4); walk = (const float *)(p + 4); p += 4 + walk_n * 8;
    memcpy(&road_n, p, 4); road = (const float *)(p + 4); p += 4 + road_n * 8;
    trunk = (const float *)p;
}

// ---- the game's own things ----
static void *m_find, *m_go, *m_active, *m_rend_on, *m_get, *m_mat, *m_tex, *m_clone, *m_mesh, *m_col_mesh, *m_child, *m_children, *m_scale, *m_turn, *m_agent_on, *m_agent_set_on, *m_agent_at, *m_agent_put, *m_agent_goal;
static void *t_rend, *t_filter, *t_meshcol, *t_box, *t_barrier, *f_follow, *f_scene, *f_respawning, *k_transform;
static int started, up, tried;                              // up: 1 only looks better, 2 the whole forest stands
static double next_try, busy_until;
static char where[60];
static const char *why = "";
enum { TEXTURES = 5, MATS = 6 };
static uint32_t tex[TEXTURES], mats[MATS];                   // bark, leaves, houses, floor, path. The materials: bark, floor, houses, lamps, more floor, path
static uint32_t bark[TYPES], bark_mesh[TYPES], leaf_mesh[TYPES], leaf_mat, grove_go, refill_go;
typedef struct { uint32_t mat, old; int to; } Swap;
static Swap swaps[10];
static int swap_n;
static struct { uint32_t mat; float was[4]; } tints[4];
static int tint_n;
static uint32_t floors[8], floor_go[4], floor_mesh[4];            // the floor of the game, and the new one
static int floor_n;
static void *m_terrains, *t_terrain, *m_on;
typedef struct { uint32_t tr; V3 was; } Stretch;
static Stretch stretch[8];
static int stretch_n;
static uint32_t cabin, refill_looks[12];
static int refill_look_n;
#define GUIDES 16
static struct { uint32_t tr; V3 at; int goal; } guide[GUIDES];
static uint32_t old_follow, player_was;
static double next_push, next_count, next_bring;
static void *m_objects, *t_spawner, *t_scoring, *f_max, *f_delay, *f_seconds, *f_max1, *f_now1, *m_more1;
static uint32_t counter[2];                                 // what makes the titans: in a server, and alone
static int max_was[2], outside_share;
static float delay_was;

static void init(void)
{
    started = 1;
    void *ob = il2_class("UnityEngine", "Object"), *co = il2_class("UnityEngine", "Component"), *tr = il2_class("UnityEngine", "Transform"), *go = il2_class("UnityEngine", "GameObject");
    void *re = il2_class("UnityEngine", "Renderer"), *mc = il2_class("UnityEngine", "MeshCollider"), *mf = il2_class("UnityEngine", "MeshFilter"), *ag = il2_class("UnityEngine.AI", "NavMeshAgent");
    void *load = il2_class("", "LoadCurrentScene"), *pm = il2_class("", "PlayerManager");
    t_rend = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    t_filter = il2_held(il2_hold(il2_type(mf)));
    t_meshcol = il2_held(il2_hold(il2_type(mc)));
    t_box = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "BoxCollider"))));
    t_barrier = il2_held(il2_hold(il2_type(load)));
    k_transform = tr;
    m_find = il2_method(go, "Find", 1, "String");
    m_get = il2_method(go, "GetComponent", 1, "Type");
    m_go = il2_method(co, "get_gameObject", 0, 0);
    m_active = il2_method(go, "SetActive", 1, 0);
    m_rend_on = il2_method(re, "set_enabled", 1, 0);
    m_mat = il2_method(re, "get_sharedMaterial", 0, 0);
    m_tex = il2_method(il2_class("UnityEngine", "Material"), "get_mainTexture", 0, 0);
    m_clone = il2_method(ob, "Instantiate", 1, "Object");
    m_mesh = il2_method(mf, "get_sharedMesh", 0, 0);
    m_col_mesh = il2_method(mc, "get_sharedMesh", 0, 0);
    m_child = il2_method(tr, "GetChild", 1, 0);
    m_children = il2_method(tr, "get_childCount", 0, 0);
    m_scale = il2_method(tr, "get_localScale", 0, 0);
    m_turn = il2_method(tr, "get_rotation", 0, 0);
    m_agent_on = il2_method(il2_class("UnityEngine", "Behaviour"), "get_enabled", 0, 0);
    m_agent_set_on = il2_method(il2_class("UnityEngine", "Behaviour"), "set_enabled", 1, 0);
    m_objects = il2_method(ob, "FindObjectsOfType", 1, "Type");
    void *sc = il2_class("", "NetworkSceneController"), *so = il2_class("", "Scoring");
    t_spawner = il2_held(il2_hold(il2_type(sc))); t_scoring = il2_held(il2_hold(il2_type(so)));
    f_max = il2_field(sc, "maxTitans"); f_delay = il2_field(sc, "spawnDelay"); f_seconds = il2_field(il2_class("UnityEngine", "WaitForSeconds"), "m_Seconds");
    f_max1 = il2_field(so, "maxTitans"); f_now1 = il2_field(so, "currentTitans"); m_more1 = il2_method(so, "SpawnNewTitan", 0, 0);
    void *te = il2_class("UnityEngine", "Terrain");
    m_terrains = il2_method(te, "get_activeTerrains", 0, 0); t_terrain = te ? il2_held(il2_hold(il2_type(te))) : 0;
    m_on = m_agent_set_on;
    m_agent_at = il2_method(ag, "get_nextPosition", 0, 0);
    m_agent_put = il2_method(ag, "set_nextPosition", 1, 0);
    m_agent_goal = il2_method(ag, "get_destination", 0, 0);
    f_follow = il2_field(pm, "pathFollower");
    f_scene = il2_field(pm, "loadCurrentScene");
    f_respawning = il2_field(load, "respawning");
    read_file();
}

static void *find(const char *path) { void *a[] = { il2_str(path) }, *o = m_find ? il2_call(m_find, 0, a) : 0; return il2_alive(o) ? o : 0; }
static void *comp(void *go, void *type) { void *a[] = { type }, *c = m_get && il2_alive(go) && type ? il2_call(m_get, go, a) : 0; return il2_alive(c) ? c : 0; }
static void *mesh_on(void *go) { void *f = comp(go, t_filter), *m = f ? il2_call(m_mesh, f, 0) : 0; return il2_alive(m) ? m : 0; }
static void *mat_on(void *go) { void *r = comp(go, t_rend), *m = r ? il2_call(m_mat, r, 0) : 0; return il2_alive(m) ? m : 0; }
static void *tex_on(void *mat) { void *t = il2_alive(mat) && m_tex ? il2_call(m_tex, mat, 0) : 0; return il2_alive(t) ? t : 0; }
static void shown(void *go, int yes) { unsigned char b = yes != 0; void *a[] = { &b }, *r = comp(go, t_rend); if (r) il2_call(m_rend_on, r, a); }
static void forget(uint32_t *h) { il2_drop(*h); *h = 0; }
static void gone(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); forget(h); }
static void *cloned(uint32_t h, V3 at, float yaw, Q4 own)
{
    void *a[] = { il2_held(h) }, *o = il2_alive(a[0]) && m_clone ? il2_call(m_clone, 0, a) : 0;
    if (!il2_alive(o)) return 0;
    game_place(go_transform(o), at, qmul(qturn(0, yaw, 0), own));
    return o;
}

static int forest_map(void) { return strstr(map_name(), "TitanForest") != 0; }
static int room_says;                                       // 1 on, 0 off, -1 nothing yet
int forest_wanted(void) { return in_room ? room_says == 1 : pr_get("set_forest") == 1; }
static void ask_room(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + .5;
    void *v = in_room ? room_prop("dgForest") : 0;
    room_says = il2_is(v, "Int32") ? UNBOX(v, int32_t) == 1 : -1;
    if (room_says < 0 && am_host && in_room && pr_get("set_forest") == 1) { room_put("dgForest", net_int(1), 0, 0); room_says = 1; }      // a new server, and the host has it on
}
int forest_shown(void) { return up; }
int forest_mine(void) { return am_host || !in_room; }        // may I switch it
int forest_looks(void) { return pr_get("set_forest_look") == 1; }
void forest_next_look(void)
{
    int on = !forest_looks();
    pr_put("set_forest_look", on);
    next_try = 0; tried = 0;
    note(on ? "Titan Forest: only the better look, for you alone" : "The better look on its own: off");
}
void forest_switch(void)
{
    if (!forest_mine()) { note("Only the host can switch the Better Titan Forest. You can use \"Only the better look\""); return; }
    int on = !forest_wanted();
    pr_put("set_forest", on);
    if (in_room) { room_put("dgForest", net_int(on), 0, 0); room_says = on; }
    next_try = 0; tried = 0;
    note(on ? forest_map() ? "Better Titan Forest: ON" : "Better Titan Forest: ON. Go to the Titan Forest map to see it" : "Better Titan Forest: off");
}
const char *forest_status(void) { return !forest_wanted() ? forest_mine() ? "Off" : "Off (the host decides)" : up == 2 ? "ON" : *why ? why : "ON, on the Titan Forest map"; }

// ---- the pictures ----
unsigned char *forest_picture(int i, int *w, int *format, int *bytes)
{
    const unsigned char *p = foresttex_bin;
    int32_t h[5];
    for (memcpy(h, p, 20); i--; memcpy(h, p, 20)) p += 20 + (h[4] + 3) / 4 * 4;
    unsigned char *d = malloc(h[3]);
    if (d && !unpack(p + 20, h[4], d, h[3])) { free(d); d = 0; }
    *w = h[0]; *format = h[2]; *bytes = h[3];
    return d;
}
/// The lowest levels: a quarter and half as fine.
static int coarse(void) { return quality() == 0 ? 2 : quality() == 1; }
static void slant(void *t) { static const int n[] = { 1, 1, 2, 4, 8, 12 }; if (t) texture_slant(t, n[quality()]); }
static void pictures(int from, int to)
{
    for (int i = from; i < to; i++) {
        if (!il2_alive(il2_held(tex[i]))) {
            int w, format, all;
            unsigned char *d = forest_picture(i == 4 ? 5 : i, &w, &format, &all);
            int bytes = all;
            if (!d) return;
            for (int k = coarse(); k > 0; k--) { bytes -= format == 47 ? w * w : w * w / 2; w /= 2; }
            void *t = texture_small(d + all - bytes, bytes, w, w, format);
            free(d);
            forget(&tex[i]); tex[i] = t ? il2_hold(t) : 0;
            slant(t);
        }
    }
}
static void swap(const char *path, void *old, int to)        // the game's own material gets the better picture
{
    void *m = mat_on(find(path));
    if (!m || !old || tex_on(m) != old || !il2_alive(il2_held(tex[to])) || swap_n == 10) return;
    swaps[swap_n++] = (Swap){ il2_hold(m), il2_hold(old), to };
    material_picture_only(m, il2_held(tex[to]));
}

/// The light on new things in this map is flat, about half, from every side. The numbers here are what is left to set.
static void stronger(void *m, float r, float g, float b)
{
    for (int i = 0; i < tint_n; i++) if (il2_held(tints[i].mat) == m) return;
    if (tint_n == 4 || !material_colour(m, tints[tint_n].was)) return;
    tints[tint_n++].mat = il2_hold(m);
    material_tint(m, r, g, b, 1);
}

static float bumps(float x, float z)                         // soft light and dark places
{
    float ix = floorf(x), iz = floorf(z), fx = smooth(x - ix), fz = smooth(z - iz), v[4];
    for (int i = 0; i < 4; i++) { uint32_t h = (uint32_t)((int)ix + (i & 1)) * 374761393u + (uint32_t)((int)iz + (i >> 1)) * 668265263u; h = (h ^ h >> 13) * 1274126177u; v[i] = ((h ^ h >> 16) & 1023) / 1023.f; }
    return lerpf(lerpf(v[0], v[1], fx), lerpf(v[2], v[3], fx), fz);
}
static void floor_part(int k, V3 *v, V3 *n, float *uv, float *c, int vn, int *t, int tn, int mat, float y)
{
    if (!il2_alive(il2_held(mats[mat]))) {
        void *m = shader_material("Sprites/Default");
        if (!m) return;
        material_picture_only(m, il2_held(tex[mat == 5 ? 4 : 3]));
        material_queue(m, 2600 + mat);                       // right after everything solid, before smoke and glass
        forget(&mats[mat]); mats[mat] = il2_hold(m);
    }
    void *m = mesh_raw(v, n, uv, vn, t, tn);
    if (!m) return;
    floor_mesh[k] = il2_hold(m);
    mesh_colours(m, c, vn);
    void *o = thing("DoggoLeveling_Floor", 0, (V3){ 0, y, 0 }, m, il2_held(mats[mat]));
    if (o) floor_go[k] = il2_hold(o);
}
/// The same picture once more over the floor: turned, in another size, here more and there less, in changing colours. So nothing repeats that you could see.
static void floor_layer(int k, float turn, float size, float seed, float least, float most, float y)
{
    enum { SIDE = 160, VN = (SIDE + 1) * (SIDE + 1), TN = SIDE * SIDE * 6 };
    const float cell = 12;
    V3 *v = malloc(VN * sizeof *v), *n = malloc(VN * sizeof *n);
    float *uv = malloc(VN * 2 * sizeof *uv), *c = malloc(VN * 4 * sizeof *c), co = cosf(turn), si = sinf(turn);
    int *t = malloc(TN * sizeof *t), b = 0;
    if (v && n && uv && c && t) {
        for (int i = 0; i < VN; i++) {
            float x = (i % (SIDE + 1) - SIDE / 2) * cell, z = (i / (SIDE + 1) - SIDE / 2) * cell;
            float a = clamp01((.6f * bumps(x / 19 + seed, z / 19) + .4f * bumps(x / 11, z / 11 + seed) - .5f) * 3 + .5f), light = .575f * (.68f + .6f * bumps(x / 47, z / 47 + seed)), warm = clamp01((bumps(x / 31 + seed, z / 31 + 7) - .5f) * 2 + .5f);
            v[i] = (V3){ x, 0, z }; n[i] = (V3){ 0, 1, 0 };
            uv[i * 2] = (x * co - z * si) / size; uv[i * 2 + 1] = (x * si + z * co) / size;
            c[i * 4] = light * (.82f + .28f * warm); c[i * 4 + 1] = light * (1.06f - .1f * warm); c[i * 4 + 2] = light * (.8f + .02f * warm); c[i * 4 + 3] = least + (most - least) * a;
        }
        for (int i = 0; i < SIDE * SIDE; i++) { int o = i / SIDE * (SIDE + 1) + i % SIDE, u = o + SIDE + 1, f[6] = { o, u, u + 1, o, u + 1, o + 1 }; memcpy(t + b, f, sizeof f); b += 6; }
        floor_part(k, v, n, uv, c, VN, t, TN, 4, y);
    }
    free(v); free(n); free(uv); free(c); free(t);
}
/// The round path of the map, where it always was.
static void floor_road(void)
{
    enum { FINE = 4 };
    const float half = 7.5f, tile = 15;
    int rows_ = road_n * FINE, vn = (rows_ + 1) * 2, b = 0;
    V3 *v = malloc(vn * sizeof *v), *n = malloc(vn * sizeof *n), *mid = malloc((rows_ + 1) * sizeof *mid);
    float *uv = malloc(vn * 2 * sizeof *uv), *c = malloc(vn * 4 * sizeof *c), far = 0;
    int *t = malloc(rows_ * 6 * sizeof *t);
    if (road_n > 3 && v && n && uv && c && t && mid) {
        for (int i = 0; i <= rows_; i++) {                   // a smooth line through the points
            const float *p[4];
            for (int k = 0; k < 4; k++) p[k] = road + (i / FINE + k - 1 + road_n) % road_n * 2;
            float w = i % FINE / (float)FINE, q[2];
            for (int k = 0; k < 2; k++) q[k] = .5f * (2 * p[1][k] + (p[2][k] - p[0][k]) * w + (2 * p[0][k] - 5 * p[1][k] + 4 * p[2][k] - p[3][k]) * w * w + (3 * p[1][k] - p[0][k] - 3 * p[2][k] + p[3][k]) * w * w * w);
            mid[i] = (V3){ q[0], 0, q[1] };
            if (i) far += vdist(mid[i], mid[i - 1]);
        }
        float fit = floorf(far / tile + .5f) / far, at = 0;
        for (int i = 0; i <= rows_; i++) {
            V3 d = vunit(vsub(mid[i < rows_ ? i + 1 : 1], mid[i ? i - 1 : rows_ - 1])), side = { d.z * half, 0, -d.x * half };
            if (i) at += vdist(mid[i], mid[i - 1]);
            for (int k = 0; k < 2; k++) {
                int o = i * 2 + k;
                v[o] = k ? vadd(mid[i], side) : vsub(mid[i], side); n[o] = (V3){ 0, 1, 0 };
                uv[o * 2] = k; uv[o * 2 + 1] = at * fit;
                c[o * 4] = c[o * 4 + 1] = c[o * 4 + 2] = .5f; c[o * 4 + 3] = 1;
            }
            if (i < rows_) { int o = i * 2, f[6] = { o, o + 2, o + 3, o, o + 3, o + 1 }; memcpy(t + b, f, sizeof f); b += 6; }
        }
        floor_part(3, v, n, uv, c, vn, t, b, 5, .08f);
    }
    free(v); free(n); free(uv); free(c); free(t); free(mid);
}
/// The new floor of the forest: one flat shape over the old one, with roots, moss and leaves in its picture.
static void new_floor(void *plain)
{
    enum { SIDE = 60, VN = SIDE * SIDE * 4, TN = SIDE * SIDE * 6 };
    const float big = 48;
    void *g = material_like(plain), *all = m_terrains ? il2_call(m_terrains, 0, 0) : 0;
    if (!g || !il2_alive(il2_held(tex[3]))) return;
    material_picture_only(g, il2_held(tex[3]));
    material_tint(g, 1.15f, 1.15f, 1.15f, 1);
    mats[1] = il2_hold(g);
    V3 *v = malloc(VN * sizeof *v), *n = malloc(VN * sizeof *n);
    float *uv = malloc(VN * 2 * sizeof *uv);
    int *t = malloc(TN * sizeof *t), a = 0, b = 0;
    if (v && n && uv && t) {
        for (int i = 0; i < SIDE * SIDE; i++) {
            int o = a, f[6] = { o, o + 1, o + 2, o, o + 2, o + 3 };
            for (int k = 0; k < 4; k++, a++) {               // every square has its own corners: the headset is not exact enough for big numbers in pictures
                int x = i % SIDE + (k > 1), z = i / SIDE + (k == 1 || k == 2);
                float ny = .52f + .48f * (.6f * bumps(x * .43f, z * .43f) + .4f * bumps(x * 1.1f + 9, z * 1.1f + 4));
                v[a] = (V3){ (x - SIDE / 2) * big, 0, (z - SIDE / 2) * big };
                n[a] = (V3){ sqrtf(1 - ny * ny), ny, 0 };
                uv[a * 2] = k > 1 ? 5 : 0; uv[a * 2 + 1] = k == 1 || k == 2 ? 5 : 0;
            }
            memcpy(t + b, f, sizeof f); b += 6;
        }
        void *m = mesh_raw(v, n, uv, VN, t, TN), *o = m ? thing("DoggoLeveling_Floor", 0, (V3){ 0, .04f, 0 }, m, g) : 0;
        if (o) { floor_go[0] = il2_hold(o); floor_mesh[0] = il2_hold(m); }
    }
    free(v); free(n); free(uv); free(t);
    if (floor_go[0] && quality() > 1) floor_layer(1, .65f, 13.3f, 3, .35f, .95f, .055f);
    if (floor_go[0] && quality() > Q_GOOD) floor_layer(2, -1.24f, 7.3f, 11, 0, .7f, .065f);
    if (floor_go[0]) floor_road();
    for (int i = 0, k = floor_go[0] && !floor_n ? il2_count(all) : 0; i < k && floor_n < 8; i++) {      // what you stand on stays, only its look goes
        void *o = il2_items(all)[i];
        unsigned char no = 0; void *x[] = { &no };
        if (!il2_alive(o) || !m_on) continue;
        floors[floor_n++] = il2_hold(o);
        il2_call(m_on, o, x);
    }
}

// ---- up and down ----
static void wider(const char *path, float x, float z)
{
    void *go = find(path), *tr = go ? go_transform(go) : 0, *s = tr ? il2_call(m_scale, tr, 0) : 0;
    if (!s || stretch_n == 8) return;
    V3 v = UNBOX(s, V3);
    stretch[stretch_n++] = (Stretch){ il2_hold(tr), v };
    game_scale(tr, (V3){ v.x * x, v.y, v.z * z });
}
/// For a second nobody is sent back: the edge is just being moved.
static void hold_barrier(void)
{
    void *go = find("ReloadLevel"), *s = comp(go, t_barrier);
    if (s && f_respawning && !il2_bool(s, f_respawning)) { il2_set_bool(s, f_respawning, 1); player_was = il2_hold(s); }
    busy_until = now_s() + 1.2;
}
static void free_barrier(void) { void *s = il2_held(player_was); if (il2_alive(s)) il2_set_bool(s, f_respawning, 0); forget(&player_was); busy_until = 0; }

static V3 heads[24];
static int head_n;
static void look_heads(void)
{
    head_n = 0;
    for (int i = 0; i < people_n && head_n < 24; i++) if (people[i].seen && fabsf(people[i].head.y) < 350) heads[head_n++] = people[i].head;
    if (!head_n && my_place(&heads[0])) head_n = 1;
}
static float flat(V3 a, float x, float z) { return hypotf(a.x - x, a.z - z); }
static float nearest(float x, float z) { float best = 1e9f; for (int i = 0; i < head_n; i++) best = fminf(best, flat(heads[i], x, z)); return best; }
static int is_outside(V3 p) { return hypotf(p.x, p.z) > 430; }
/// One of the places outside. With somebody: between these distances of them, and not next to anybody. -1 = there is none.
static int outer_place(const V3 *who, float from, float to)
{
    int any = -1;
    for (int k = 0; k < 160 && walk_n; k++) {
        int w = rand() % walk_n;
        float x = walk[w * 2], z = walk[w * 2 + 1];
        if (!who) { if (hypotf(x, z) > 430) return w; any = w; continue; }
        float d = flat(*who, x, z);
        if (d >= from && d <= to && nearest(x, z) > 90) return w;
    }
    return who ? -1 : any;
}

static void titans_far(void *pm)                             // the host's titans begin at these places and walk towards them
{
    void *now = old_follow ? il2_held(old_follow) : il2_ref(pm, f_follow);
    int n = il2_count(now), twice = outside_share == 2 ? 1 : outside_share ? 2 : 3;      // the more players are outside, the more begin there
    if (!n || n > 40) return;
    void *all = il2_array(k_transform, n * twice + GUIDES);
    if (!all) return;
    uint32_t keep_all = il2_hold(all);
    if (!old_follow) old_follow = il2_hold(now);
    for (int i = 0; i < n * twice; i++) il2_items(all)[i] = il2_items(now)[i % n];
    for (int i = 0; i < GUIDES; i++) {
        void *tr = il2_held(guide[i].tr);
        if (!il2_alive(tr)) {
            int w = outer_place(0, 0, 0);
            guide[i].at = (V3){ walk[w * 2], 0, walk[w * 2 + 1] };
            guide[i].goal = outer_place(0, 0, 0);
            tr = go_transform(thing("DoggoLeveling_Path", 0, guide[i].at, 0, 0));
            il2_drop(guide[i].tr); guide[i].tr = tr ? il2_hold(tr) : 0;
        }
        il2_items(all)[n * twice + i] = tr ? tr : il2_items(now)[i % n];
    }
    il2_set(pm, f_follow, all);
    il2_drop(keep_all);
}

static void built(Ent *e);
static int build(int whole)
{
    static const char *const types[TYPES] = { "ThickTree1", "ThickTree2", "ThickTree3", "ThickTree4", "SkinnyTree1", "SkinnyTree2", "SkinnyTree3", "SkinnyTree4" };
    void *pm = game_player(), *scene = pm ? il2_ref(pm, f_scene) : 0;
    if (!il2_alive(scene) || !ents) return 0;
    char s[90];
    int trees = 0;
    pictures(0, TEXTURES);
    for (int i = 0; i < TEXTURES; i++) if (!il2_alive(il2_held(tex[i]))) { why = "Its pictures could not be made on this device"; return -1; }
    for (int i = 0; i < TYPES; i++) {
        snprintf(s, sizeof s, "CentreGround/%s/%s/Bark", types[i], types[i]);
        void *b = find(s), *c = comp(b, t_meshcol), *m = c ? il2_call(m_col_mesh, c, 0) : 0;
        snprintf(s, sizeof s, "CentreGround/%s/%s/Leaves", types[i], types[i]);
        void *l = find(s), *lm = i < 7 ? mesh_on(l) : 0;     // the last kind has no leaves
        if (il2_alive(m)) { bark[i] = il2_hold(b); bark_mesh[i] = il2_hold(m); trees++; }
        if (lm) { leaf_mesh[i] = il2_hold(lm); if (!leaf_mat && mat_on(l)) leaf_mat = il2_hold(mat_on(l)); }
    }
    void *plain = mat_on(find("MiddleGround/MiddleGroundTrees/MiddleGroundTrunks"));
    if (trees < TYPES || !plain) { why = "The trees of this map were not found: another version of the game?"; return -1; }
    // the pictures first: the new materials are copies of the game's
    void *old_bark = tex_on(plain), *old_leaf = tex_on(il2_held(leaf_mat));
    swap("CentreGround/ThickTree1/ThickTree1/Bark", old_bark, 0);
    swap("MiddleGround/MiddleGroundTrees/MiddleGroundTrunks", old_bark, 0);
    swap("CentreGround/ThickTree1/ThickTree1/Leaves", old_leaf, 1);
    swap("CentreGround/SmallTrees/SmallTrees/SmallTreesLeaves", old_leaf, 1);
    swap("OuterGround/OuterGroundTrees/OuterGroundLeaves", old_leaf, 1);
    swap("MiddleGround/MiddleGroundTrees/MiddleGroundLeaves", old_leaf, 1);
    mats[0] = il2_hold(plain);
    void *h = material_like(plain), *l = material_like(plain);
    if (h) { material_picture_only(h, il2_held(tex[2])); material_tint(h, 1.6f, 1.53f, 1.4f, 1); mats[2] = il2_hold(h); }
    if (l) { material_picture_only(l, il2_held(tex[2])); material_tint(l, 2.6f, 2.5f, 2.3f, 1); material_queue(l, 3700); mats[3] = il2_hold(l); }      // after the dark of the night: lamps and windows shine
    new_floor(plain);
    stronger(plain, .9f, .83f, .74f);
    air_forest(1);
    up = 1;
    why = "";
    if (!whole) return 1;
    // the edge, the floor that titans stamp on, the roof of leaves
    hold_barrier();
    wider("ReloadLevel", 2.7f, 2.7f);
    wider("FloorCollider", 3.2f, 3.2f);
    wider("FootstepTrigger", 3.2f, 3.2f);
    wider("OuterGround", 1.55f, 1.55f);
    wider("TreeRoof/LeavesBottom", 1.35f, 1.35f);
    wider("TreeRoof/LeavesTop", 1.35f, 1.35f);
    void *g = find("CentreGround/SmallTrees/SmallTrees"), *r = find("Refills/Box-Refill"), *w = find("WoodCabin");
    if (g) grove_go = il2_hold(g);
    if (r) refill_go = il2_hold(r);
    forest_trees_back();
    for (int i = 0; i < ent_n; i++) { ents[i].state = 0; ents[i].go = 0; ents[i].boxes = 0; }
    up = 2;
    // the lodge at once, or you would fall through where the cabin was
    if (ents[0].kind == E_HOUSE) {
        while (ents[0].state < 2) { int before = ents[0].boxes, st = ents[0].state; built(&ents[0]); if (ents[0].boxes == before && ents[0].state == st) break; }
        if (ents[0].state == 2 && w) { cabin = il2_hold(w); go_show(w, 0); }
    }
    if (r) {                                                 // the old station still works; the new one shows where it is
        void *tr = go_transform(r), *n = il2_call(m_children, tr, 0);
        int kids = n ? UNBOX(n, int32_t) : 0;
        shown(r, 0);
        for (int i = 0; i < kids && refill_look_n < 12; i++) { void *a[] = { &i }, *k = il2_call(m_child, tr, a), *o = il2_alive(k) ? il2_call(m_go, k, 0) : 0; if (il2_alive(o)) { refill_looks[refill_look_n++] = il2_hold(o); go_show(o, 0); } }
    }
    if (am_host || !in_room) { look_heads(); titans_far(pm); }
    why = "";
    say("the better Titan Forest stands: %d things, %d circles", ent_n, circle_n);
    tell("Better Titan Forest: the forest goes on behind the old edge");
    return 1;
}

static void lose(Ent *e)
{
    gone(&e->go); e->state = 0; e->boxes = 0;
    if (e->kind == E_HOUSE) { gone(&shape[e->what].mesh); gone(&shape[e->what].lamps); free(shape[e->what].box); shape[e->what].box = 0; }      // nobody else uses it
}

static void no_floor(void) { for (int i = 0; i < 4; i++) { gone(&floor_go[i]); gone(&floor_mesh[i]); } }
static void count_back(void);
void forest_again(void)
{
    static int was = -1;
    if (was != coarse()) {                                   // the pictures in another size
        uint32_t old[TEXTURES];
        memcpy(old, tex, sizeof old);
        memset(tex, 0, sizeof tex);
        if (up) {
            pictures(0, TEXTURES);
            for (int i = 0; i < swap_n; i++) { void *m = il2_held(swaps[i].mat), *t = il2_held(tex[swaps[i].to]); if (il2_alive(m) && il2_alive(t)) material_picture_only(m, t); }
            static const int of[MATS] = { 0, 3, 2, 2, 3, 4 };
            for (int i = 1; i < MATS; i++) { void *m = il2_held(mats[i]), *t = il2_held(tex[of[i]]); if (il2_alive(m) && il2_alive(t)) material_picture_only(m, t); }
        }
        for (int i = 0; i < TEXTURES; i++) gone(&old[i]);
        was = coarse();
    }
    for (int i = 0; i < TEXTURES; i++) slant(il2_held(tex[i]));
    if (!up) return;
    no_floor();
    gone(&mats[1]);
    new_floor(il2_held(mats[0]));
    for (int i = 0; i < cell_n; i++) { gone(&cells[i].go); gone(&cells[i].mesh); cells[i].shown = cells[i].failed = 0; }      // the far trunks come back one square after the other
}
static void clear(int same_level)
{
    for (int i = 0; i < swap_n; i++) { void *m = il2_held(swaps[i].mat), *t = il2_held(swaps[i].old); if (il2_alive(m) && il2_alive(t)) material_picture_only(m, t); il2_drop(swaps[i].mat); il2_drop(swaps[i].old); }
    swap_n = 0;
    for (int i = 0; i < tint_n; i++) { void *m = il2_held(tints[i].mat); const float *c = tints[i].was; if (il2_alive(m)) material_tint(m, c[0], c[1], c[2], c[3]); il2_drop(tints[i].mat); }
    tint_n = 0;
    for (int i = 0; i < floor_n; i++) { void *o = il2_held(floors[i]); unsigned char yes = 1; void *a[] = { &yes }; if (il2_alive(o)) il2_call(m_on, o, a); il2_drop(floors[i]); }
    floor_n = 0;
    no_floor();
    sky_clear();
    air_forest(0);
    if (same_level && up == 2) {
        for (int i = 0; i < stretch_n; i++) { void *t = il2_held(stretch[i].tr); if (il2_alive(t)) game_scale(t, stretch[i].was); }      // whoever stands outside is sent back by the game itself
        go_show(il2_held(cabin), 1);
        count_back();
        for (int i = 0; i < refill_look_n; i++) go_show(il2_held(refill_looks[i]), 1);
        shown(il2_held(refill_go), 1);
        void *pm = game_player(), *old = il2_held(old_follow);
        if (pm && old) il2_set(pm, f_follow, old);
    }
    for (int i = 0; i < stretch_n; i++) il2_drop(stretch[i].tr);
    for (int i = 0; i < refill_look_n; i++) il2_drop(refill_looks[i]);
    stretch_n = refill_look_n = 0;
    free_barrier();
    for (int i = 0; i < ent_n; i++) lose(&ents[i]);
    for (int i = 0; i < cell_n; i++) { gone(&cells[i].go); gone(&cells[i].mesh); cells[i].shown = cells[i].failed = 0; }
    for (int i = 0; i < MODELS; i++) { gone(&shape[i].mesh); gone(&shape[i].lamps); }
    // titans that still walk towards them keep them: they stay where they are until the level ends
    for (int i = 0; i < GUIDES; i++) forget(&guide[i].tr);
    for (int i = 0; i < TYPES; i++) { forget(&bark[i]); forget(&bark_mesh[i]); forget(&leaf_mesh[i]); }
    forget(&mats[0]); for (int i = 1; i < MATS; i++) gone(&mats[i]);
    forget(&counter[0]); forget(&counter[1]); delay_was = 0; outside_share = 0; next_count = 0;
    forget(&leaf_mat); forget(&grove_go); forget(&refill_go); forget(&cabin); forget(&old_follow);
    up = 0;
}

// ---- one thing after the other, the nearest first ----
static void *shape_mesh(Shape *s)
{
    void *m = il2_held(s->mesh);
    if (il2_alive(m)) return m;
    V3 *v = malloc(s->vn * sizeof *v), *n = malloc(s->vn * sizeof *n);
    float *uv = malloc(s->vn * 2 * sizeof *uv);
    int *t = malloc(s->tn * sizeof *t);
    unsigned char *raw = malloc(s->raw);
    m = 0;
    if (v && n && uv && t && raw && s->raw == s->vn * 13 + s->tn * 2 + s->bn * 40 && unpack(s->data, s->packed, raw, s->raw)) {
        const unsigned char *p = raw;
        for (int c = 0; c < 6; c++) {                        // x of all corners, then y..: each is the step from the one before, first the low bytes, then the high ones
            int many = c < 5 ? s->vn : s->tn;
            unsigned short at = 0;
            for (int i = 0; i < many; i++) {
                at = (unsigned short)(at + (p[i] | p[many + i] << 8));
                if (c < 3) (&v[i].x)[c] = (short)at * s->step; else if (c < 5) uv[i * 2 + c - 3] = at / 65535.f; else t[i] = at < s->vn ? at : 0;
            }
            p += many * 2;
        }
        for (int i = 0; i < s->vn; i++) n[i] = (V3){ (signed char)p[i] / 127.f, (signed char)p[s->vn + i] / 127.f, (signed char)p[s->vn * 2 + i] / 127.f };
        if (s->bn && !s->box && (s->box = malloc(s->bn * 40))) memcpy(s->box, p + s->vn * 3, s->bn * 40);
        int body = s->tn - s->glow, a = 0;
        m = mesh_raw(v, n, uv, s->vn, t, body);
        if (m && s->glow > 0 && !il2_alive(il2_held(s->lamps))) {      // its lamps and windows are a shape of their own
            uint32_t keep = il2_hold(m);
            for (int i = body; i < s->tn; i++) {              // each corner on its own: they are few
                v[a] = v[t[i]]; n[a] = n[t[i]]; uv[a * 2] = uv[t[i] * 2]; uv[a * 2 + 1] = uv[t[i] * 2 + 1];
                a++;
            }
            for (int i = 0; i < a; i++) t[i] = i;
            void *l = mesh_raw(v, n, uv, a, t, a);
            forget(&s->lamps); s->lamps = l ? il2_hold(l) : 0;
            il2_drop(keep);
        }
    }
    free(v); free(n); free(uv); free(t); free(raw);
    forget(&s->mesh); s->mesh = m ? il2_hold(m) : 0;
    return m;
}

static void built(Ent *e)
{
    static const Q4 straight = { 0, 0, 0, 1 };
    if (e->kind == E_TREE && e->felled) { e->state = 2; return; }
    if (e->kind == E_TREE) {
        void *o = cloned(bark[e->what], e->at, e->yaw, straight), *tr = o ? go_transform(o) : 0;      // its copy brings what you bump into and hook on to
        e->state = 2;
        if (!o) return;
        e->go = il2_hold(o);
        shown(o, 0);
        thing("trunk", tr, (V3){ 0, 0, 0 }, il2_held(bark_mesh[e->what]), il2_held(mats[0]));
        if (leaf_mesh[e->what]) thing("leaves", tr, (V3){ 0, 0, 0 }, il2_held(leaf_mesh[e->what]), il2_held(leaf_mat));
        return;
    }
    if (e->kind == E_GROVE) { void *o = cloned(grove_go, e->at, e->yaw, straight); e->state = 2; e->go = o ? il2_hold(o) : 0; return; }
    if (e->kind == E_REFILL) {
        e->state = 2;
        void *root = thing("DoggoLeveling_Refill", 0, e->at, shape_mesh(&shape[refill_shape]), il2_held(mats[2])), *tr = root ? go_transform(root) : 0, *src = il2_held(refill_go);
        if (!root) return;
        e->go = il2_hold(root);
        if (il2_alive(il2_held(shape[refill_shape].lamps))) thing("lamps", tr, (V3){ 0, 0, 0 }, il2_held(shape[refill_shape].lamps), il2_held(mats[3]));
        void *q = il2_alive(src) ? il2_call(m_turn, go_transform(src), 0) : 0;
        void *o = q ? cloned(refill_go, vup(e->at, .8f), 0, UNBOX(q, Q4)) : 0, *ot = o ? go_transform(o) : 0;
        if (ot) {
            void *n = il2_call(m_children, ot, 0);
            shown(o, 0);
            for (int i = 0, k = n ? UNBOX(n, int32_t) : 0; i < k; i++) { void *a[] = { &i }, *c = il2_call(m_child, ot, a), *g = il2_alive(c) ? il2_call(m_go, c, 0) : 0; go_show(g, 0); }
            game_scale(ot, (V3){ 16, 16, 16 });
            tr_under(ot, tr);
        }
        game_place(tr, e->at, qturn(0, e->yaw, 0));
        return;
    }
    Shape *s = &shape[e->what];
    if (!e->state) {
        void *o = thing("DoggoLeveling_House", 0, e->at, shape_mesh(s), il2_held(mats[2]));
        e->state = o ? 1 : 2;
        if (!o) return;
        e->go = il2_hold(o);
        if (il2_alive(il2_held(s->lamps))) thing("lamps", go_transform(o), (V3){ 0, 0, 0 }, il2_held(s->lamps), il2_held(mats[3]));
        tr_turn(go_transform(o), qturn(0, e->yaw, 0));
        return;
    }
    void *tr = go_transform(il2_held(e->go));
    for (int k = 0; k < 10 && e->boxes < s->bn && tr && s->box; k++, e->boxes++) {
        const float *b = s->box + e->boxes * 10;
        void *c = thing("wall", tr, (V3){ b[0], b[1], b[2] }, 0, 0);
        if (!c) continue;
        tr_turn(go_transform(c), (Q4){ b[6], b[7], b[8], b[9] });
        game_scale(go_transform(c), (V3){ b[3] * 2, b[4] * 2, b[5] * 2 });
        game_add(c, t_box);
    }
    if (e->boxes >= s->bn || !tr || !s->box) e->state = 2;
}

/// The trunks of one square of the forest, as plain as from far away, in one shape.
static void far_trunks(int c)
{
    const int SIDES = (const int[]){ 5, 6, 8, 8, 10, 14 }[quality()];
    int n = cells[c].trees, vn = n * HIGHS * (SIDES + 1), tn = n * (HIGHS - 1) * SIDES * 6, a = 0, b = 0;
    V3 mid = { (cells[c].x + .5f) * CELL, 0, (cells[c].z + .5f) * CELL }, *v = malloc(vn * sizeof *v), *nr = malloc(vn * sizeof *nr);
    float *uv = malloc(vn * 2 * sizeof *uv);
    int *t = malloc(tn * sizeof *t);
    cells[c].failed = 1;
    if (v && nr && uv && t) {
        for (int i = 0; i < ent_n; i++) {
            Ent *e = &ents[i];
            if (e->kind != E_TREE || e->cell != c || e->felled || a >= vn) continue;
            Q4 q = qturn(0, e->yaw, 0);
            for (int h = 0; h < HIGHS; h++) for (int k = 0; k <= SIDES; k++) {
                const float *p = trunk + (e->what * HIGHS + h) * 4;
                float w = k * 2 * PI / SIDES;
                V3 out = qrot(q, (V3){ cosf(w), 0, sinf(w) });
                v[a] = vsub(vadd(vadd(e->at, qrot(q, (V3){ p[1], p[0], p[2] })), vmul(out, p[3])), mid);
                nr[a] = out; uv[a * 2] = k * 2.f / SIDES; uv[a * 2 + 1] = p[0] / 14;
                if (h < HIGHS - 1 && k < SIDES) { int o = a, u = a + SIDES + 1, f[6] = { o, u, u + 1, o, u + 1, o + 1 }; memcpy(t + b, f, sizeof f); b += 6; }
                a++;
            }
        }
        void *m = mesh_raw(v, nr, uv, a, t, b), *o = m ? thing("DoggoLeveling_Far", 0, mid, m, il2_held(mats[0])) : 0;
        if (o) { cells[c].mesh = il2_hold(m); cells[c].go = il2_hold(o); cells[c].shown = 1; cells[c].failed = 0; }
    }
    free(v); free(nr); free(uv); free(t);
}

/// How far away it is still there. The house of the giant can be seen from further.
static float reach(int kind) { static const float r[KINDS] = { 420, 190, 230, 210 }; static const float f[] = { .6f, .75f, .9f, 1, 1.25f, 1.55f }; return kind == E_GROVE && quality() == 0 ? 0 : r[kind] * f[quality()]; }

static void stream(V3 me)
{
    static unsigned char here[CELLS];
    memset(here, 0, sizeof here);
    Ent *best = 0;
    float near = 1e9f;
    int lost = 0;
    for (int i = 0; i < ent_n; i++) {
        Ent *e = &ents[i];
        float dx = e->at.x - me.x, dz = e->at.z - me.z, d = sqrtf(dx * dx + dz * dz), r = reach(e->kind) * (e->kind == E_HOUSE && e->what == giant_shape ? 1.6f : 1);
        if (e->state == 2) { if (d > r + 60 && lost < 2 && i) { lose(e); lost++; } }
        else if (d < r && d / r < near) { near = d / r; best = e; }
        if (e->kind == E_TREE && e->cell >= 0 && e->state == 2 && (e->go || e->felled)) here[e->cell]++;
    }
    if (best) built(best);
    int made = 0;
    for (int i = 0; i < cell_n; i++) {
        Cell *c = &cells[i];
        float dx = (c->x + .5f) * CELL - me.x, dz = (c->z + .5f) * CELL - me.z, d = sqrtf(dx * dx + dz * dz);
        int want = d < (const float[]){ 400, 520, 620, 680, 820, 1000 }[quality()] && here[i] < c->trees;
        if (want && !c->go && !c->failed && !made) { far_trunks(i); made = 1; }
        if (c->go && want != c->shown) { c->shown = want; go_show(il2_held(c->go), want); }
    }
}

// ---- trees that the lumberjack cuts down ----

int forest_tree_is(int i) { return up == 2 && i >= 0 && i < ent_n && ents[i].kind == E_TREE; }
int forest_tree_stands(int i) { return up == 2 && i >= 0 && i < ent_n && ents[i].kind == E_TREE && !ents[i].felled; }
/// The middle of its trunk at the ground, how thick it is there and how high it is.
V3 forest_tree(int i, float *thick, float *high)
{
    const float *p = trunk + ents[i].what * HIGHS * 4, *top = p + (HIGHS - 1) * 4;
    if (thick) *thick = p[4 + 3];
    if (high) *high = top[0];
    return vadd(ents[i].at, qrot(qturn(0, ents[i].yaw, 0), (V3){ p[1], 0, p[2] }));
}
/// The closest one that stands, at least and at most so far from here. -1 = there is none.
int forest_tree_near(V3 p, float least, float most)
{
    int best = -1;
    if (up != 2) return -1;
    for (int i = 0; i < ent_n; i++) {
        if (ents[i].kind != E_TREE || ents[i].felled) continue;
        float d = flat(p, ents[i].at.x, ents[i].at.z);
        if (d >= least && d < most) { most = d; best = i; }
    }
    return best;
}
/// Any one that stands within this distance.
int forest_tree_any(V3 p, float most)
{
    int n = 0, pick = -1;
    if (up != 2) return -1;
    for (int i = 0; i < ent_n; i++) if (ents[i].kind == E_TREE && !ents[i].felled && flat(p, ents[i].at.x, ents[i].at.z) < most && rand() % ++n == 0) pick = i;
    return pick;
}
/// It is gone, or it stands again.
void forest_tree_fell(int i, int felled)
{
    if (up != 2 || i < 0 || i >= ent_n || ents[i].kind != E_TREE || ents[i].felled == felled) return;
    Ent *e = &ents[i];
    V3 foot = forest_tree(i, 0, 0);
    lose(e);
    e->felled = felled;
    int k = -1;
    for (int c = 0; c < circle_n; c++) if (flat(foot, circle[c * 4], circle[c * 4 + 1]) < 6 && (k < 0 || flat(foot, circle[c * 4], circle[c * 4 + 1]) < flat(foot, circle[k * 4], circle[k * 4 + 1]))) k = c;
    if (k >= 0) circle[k * 4 + 3] = felled ? -1000 : 95;     // nobody has to walk around it any more
    if (e->cell >= 0) { gone(&cells[e->cell].go); gone(&cells[e->cell].mesh); cells[e->cell].shown = cells[e->cell].failed = 0; }
}
void forest_trees_back(void) { for (int i = 0; i < ent_n; i++) if (ents[i].kind == E_TREE && ents[i].felled) forest_tree_fell(i, 0); }
int  forest_trees_felled(int *out, int most) { int n = 0; for (int i = 0; i < ent_n && up == 2; i++) if (ents[i].kind == E_TREE && ents[i].felled && n < most) out[n++] = i; return n; }
/// The look of this tree on its own, turning around the middle of its trunk at the ground.
void *forest_tree_look(int i)
{
    if (up != 2 || i < 0 || i >= ent_n || ents[i].kind != E_TREE) return 0;
    int w = ents[i].what;
    const float *p = trunk + w * HIGHS * 4;
    void *o = thing("DoggoLeveling_Felled", 0, forest_tree(i, 0, 0), 0, 0), *tr = o ? go_transform(o) : 0;
    V3 off = { -p[1], 0, -p[2] };
    if (!tr) return 0;
    thing("trunk", tr, off, il2_held(bark_mesh[w]), il2_held(mats[0]));
    if (leaf_mesh[w]) thing("leaves", tr, off, il2_held(leaf_mesh[w]), il2_held(leaf_mat));
    tr_turn(tr, qturn(0, ents[i].yaw, 0));
    return o;
}
float forest_tree_yaw(int i) { return ents[i].yaw; }
/// It leans to that side by so many degrees. Its foot stays where it is.
void forest_tree_lean(int i, float side, float deg)
{
    void *o = i >= 0 && i < ent_n && ents[i].kind == E_TREE ? il2_held(ents[i].go) : 0;
    if (!il2_alive(o)) return;
    Q4 tilt = qmul(qmul(qturn(0, side, 0), qturn(deg, 0, 0)), qturn(0, -side, 0));
    V3 foot = forest_tree(i, 0, 0);
    game_place(go_transform(o), vadd(foot, qrot(tilt, vsub(ents[i].at, foot))), qmul(tilt, qturn(0, ents[i].yaw, 0)));
}
/// All the trees around here shake. much 0 = they stand still again.
void forest_shake(V3 p, float much)
{
    float t = (float)fmod(now_s(), 1000);
    for (int i = 0; i < ent_n && up == 2; i++) if (ents[i].kind == E_TREE && ents[i].go && flat(p, ents[i].at.x, ents[i].at.z) < 330) forest_tree_lean(i, i * 77 % 360 + t * 40, much * sinf(t * 21 + i));
}
/// The giant's house: the middle of its floor, and where its door looks.
int forest_giant(V3 *at, float *yaw) { for (int i = 0; i < ent_n && up == 2; i++) if (ents[i].kind == E_HOUSE && ents[i].what == giant_shape) { *at = ents[i].at; *yaw = ents[i].yaw; return 1; } return 0; }

// ---- titans ----
/// The new trunks and houses are not on the map that titans find their way with: they are led around them here. A list: x, z, how wide, how high.
static V3 past(const float *c, int n, V3 p, V3 goal, float wide, float step, int *hit)
{
    for (; n--; c += 4) {
        float dx = p.x - c[0], dz = p.z - c[1], r = c[2] + wide, d2 = dx * dx + dz * dz;
        if (d2 >= r * r || p.y > c[3]) continue;
        float d = sqrtf(d2), a = d > .01f ? atan2f(dz, dx) : 0, side = (goal.x - c[0]) * dz - (goal.z - c[1]) * dx;     // on which side the way is shorter
        a += (side > 0 ? -1 : 1) * step / r;
        p.x = c[0] + cosf(a) * r; p.z = c[1] + sinf(a) * r;
        *hit = 1;
    }
    return p;
}
static V3 around(V3 p, V3 goal, float wide, float step)
{
    for (int k = 0, hit = 1; k < 3 && hit; k++) { hit = 0; p = past(circle, circle_n, p, goal, wide, k ? 0 : step, &hit); }      // again: out of one it may be in the next
    return p;
}
/// The same for bosses and birds, with the trees of the map itself. Not for something under the ground.
V3 forest_around(V3 p, V3 goal, float wide, float step)
{
    if (up != 2 || p.y < -5) return p;
    for (int k = 0, hit = 1; k < 4 && hit; k++) { hit = 0; p = past(circle, circle_n, p, goal, wide, k ? 0 : step, &hit); p = past(solid, solid_n, p, goal, wide, k ? 0 : step, &hit); }
    return p;
}
V3 forest_clear(V3 p, float wide) { return forest_around(p, p, wide, 0); }
int forest_touch(V3 p, float wide) { V3 q = forest_clear(p, wide); return q.x != p.x || q.z != p.z; }
void *forest_house_material(void) { return il2_held(mats[2]); }

static void guides(float dt)
{
    V3 out[24];
    int outs = 0;
    for (int i = 0; i < head_n; i++) if (is_outside(heads[i])) out[outs++] = heads[i];
    for (int i = 0; i < GUIDES; i++) {
        void *tr = il2_held(guide[i].tr);
        if (!il2_alive(tr)) continue;
        if (outs) {                                          // stay near those who are out here
            const V3 *who = &out[i % outs];
            if (flat(*who, guide[i].at.x, guide[i].at.z) > 380) {
                int w = outer_place(who, 110, 300), g = outer_place(who, 60, 320);
                if (w >= 0) { guide[i].at = (V3){ walk[w * 2], 0, walk[w * 2 + 1] }; guide[i].goal = g >= 0 ? g : w; }
            }
        }
        V3 to = { walk[guide[i].goal * 2], 0, walk[guide[i].goal * 2 + 1] }, d = vsub(to, guide[i].at);
        if (vlen(d) < 8) {
            int w = outs ? outer_place(&out[i % outs], 30, 300) : outer_place(0, 0, 0);
            if (w >= 0) guide[i].goal = w;
            continue;
        }
        guide[i].at = around(vadd(guide[i].at, vmul(vunit(d), 2.6f * dt)), to, 4, 2.6f * dt);
        game_place(tr, guide[i].at, (Q4){ 0, 0, 0, 1 });
    }
}

// ---- more titans at once, and where the players are ----
static const int limits[] = { 12, 16, 20, 24, 30 };
int forest_limit(void) { int n = pr_option("set_forest_titans", 20); return n < 12 ? 12 : n > 40 ? 40 : n; }
void forest_next_limit(void)
{
    int n = forest_limit(), next = limits[0];
    for (int i = 4; i >= 0; i--) if (limits[i] > n) next = limits[i];
    pr_put("set_forest_titans", next);
    next_count = 0;
    if (in_room && !am_host) note("The host decides how many titans there are in this server");
}

static void count_back(void)
{
    void *a = il2_held(counter[0]), *b = il2_held(counter[1]), *w = il2_alive(a) ? il2_ref(a, f_delay) : 0;
    if (il2_alive(a)) il2_set(a, f_max, &max_was[0]);
    if (w && delay_was > 0) il2_set(w, f_seconds, &delay_was);
    if (il2_alive(b)) il2_set(b, f_max1, &max_was[1]);
    forget(&counter[0]); forget(&counter[1]);
    delay_was = 0;
}
static void count_tick(void)
{
    for (int k = 0; k < 2; k++) {
        void *f = k ? f_max1 : f_max, *o = il2_held(counter[k]);
        if (!f || !m_objects) continue;
        if (!il2_alive(o)) {
            void *a[] = { k ? t_scoring : t_spawner }, *all = a[0] ? il2_call(m_objects, 0, a) : 0;
            o = il2_count(all) ? il2_items(all)[0] : 0;
            if (!il2_alive(o)) continue;
            forget(&counter[k]); counter[k] = il2_hold(o); max_was[k] = il2_int(o, f);
        }
        int want = forest_limit() > max_was[k] ? forest_limit() : max_was[k];
        if (il2_int(o, f) != want) il2_set(o, f, &want);
        void *w = !k && f_delay && f_seconds ? il2_ref(o, f_delay) : 0;
        if (w && delay_was <= 0) { float quick = 2; il2_get(w, f_seconds, &delay_was); if (delay_was > quick) il2_set(w, f_seconds, &quick); }
        if (k && !in_room && m_more1 && f_now1) {            // alone the game only makes a new one after a kill: keep it going
            void *t[4];
            if (il2_int(o, f_now1) < want && game_titans(t, 4)) il2_call(m_more1, o, 0);
        }
    }
}

/// The limit is full of titans that are nowhere near anybody. Those are brought to whoever has the fewest around them, out of sight.
static void bring_titans(void)
{
    void *t[60];
    int n = m_agent_set_on && !games_on() ? game_titans(t, 60) : 0, count[24] = { 0 }, far = -1, who = 0;
    float most = 400;
    if (!n || !head_n) return;
    for (int i = 0; i < n; i++) {
        V3 p = game_pos(game_transform(t[i]));
        float near = nearest(p.x, p.z);
        for (int k = 0; k < head_n; k++) count[k] += flat(heads[k], p.x, p.z) < 320;
        if (near > most && !mountain_is(t[i])) { most = near; far = i; }
    }
    for (int k = 1; k < head_n; k++) if (count[k] < count[who]) who = k;
    if (far < 0 && count[who] < 2) {                         // somebody has none, and all of them are around the others: one from the edge of those
        most = 230;
        for (int i = 0; i < n; i++) { V3 p = game_pos(game_transform(t[i])); float near = nearest(p.x, p.z); if (near > most && !mountain_is(t[i])) { most = near; far = i; } }
    }
    int want = forest_limit() * 7 / 10 / head_n;
    if (far < 0 || count[who] >= (want < 3 ? 3 : want > 12 ? 12 : want)) return;
    int w = outer_place(&heads[who], 110, 280);
    void *k = il2_class_of(t[far]), *f = il2_field(k, "agent"), *agent = f ? il2_ref(t[far], f) : 0, *tr = game_transform(t[far]), *on = il2_alive(agent) ? il2_call(m_agent_on, agent, 0) : 0;
    if (w < 0 || !tr || !on || !UNBOX(on, unsigned char)) return;
    unsigned char no = 0, yes = 1;
    void *a[] = { &no }, *b[] = { &yes }, *q = il2_call(m_turn, tr, 0);
    if (!q) return;
    Q4 turn = UNBOX(q, Q4);
    il2_call(m_agent_set_on, agent, a);                      // the way the game itself puts a new one in its place
    game_place(tr, (V3){ walk[w * 2], 0, walk[w * 2 + 1] }, turn);
    il2_call(m_agent_set_on, agent, b);
    int g = -1;                                              // and it walks on to something near there
    for (int i = 0; i < GUIDES; i++) if (il2_alive(il2_held(guide[i].tr)) && flat(heads[who], guide[i].at.x, guide[i].at.z) < 380 && (g < 0 || rand() % 3 == 0)) g = i;
    if (g >= 0) { void *path = il2_field(k, "path"), *to = il2_field(k, "target"), *gt = il2_held(guide[g].tr); if (path) il2_set(t[far], path, gt); if (to) il2_set(t[far], to, gt); }
}

/// A titan that wants to go on but has not moved for a while is led to the side. If that does not help it begins again somewhere else.
typedef struct { void *who; V3 at; double since; int tries; } Stuck;
static Stuck stuck[64];
static V3 unstick(void *t, void *agent, V3 at, V3 goal)
{
    Stuck *s = 0;
    double now = now_s();
    for (int i = 0; i < 64; i++) if (stuck[i].who == t) s = &stuck[i];
    for (int i = 0; i < 64 && !s; i++) if (!stuck[i].who || now - stuck[i].since > 60) { s = &stuck[i]; *s = (Stuck){ t, at, now, 0 }; }
    if (!s) return at;
    float dx = goal.x - at.x, dz = goal.z - at.z;
    if (flat(at, s->at.x, s->at.z) > 2) { if (now - s->since < 3) s->tries = 0; s->at = at; s->since = now; return at; }
    if (now - s->since < 4.5 || hypotf(dx, dz) < 9 || nearest(at.x, at.z) < 22) return at;      // arrived, or it has found somebody
    if (!is_outside(at) && !forest_touch(at, 5)) return at;  // not because of us
    s->since = now;
    s->at = at;
    if (s->tries++ < 2) {                                    // to the side, a bit further each time
        float l = hypotf(dx, dz), way = (s->tries & 1 ? 1 : -1) * 6.f * s->tries;
        return forest_clear((V3){ at.x - dz / l * way + dx / l * 2, at.y, at.z + dx / l * way + dz / l * 2 }, 2.5f);
    }
    s->tries = 0;
    int w = -1;
    for (int k = 0; k < 12 && w < 0; k++) { int c = outer_place(0, 0, 0); if (c >= 0 && nearest(walk[c * 2], walk[c * 2 + 1]) > 90 && flat(at, walk[c * 2], walk[c * 2 + 1]) < 320) w = c; }
    if (w < 0 || !is_outside(at) || nearest(at.x, at.z) < 90) return at;       // never in front of somebody's eyes
    unsigned char no = 0, yes = 1;
    void *a[] = { &no }, *b[] = { &yes }, *q = il2_call(m_turn, game_transform(t), 0);
    if (!q) return at;
    Q4 turn = UNBOX(q, Q4);
    il2_call(m_agent_set_on, agent, a);
    game_place(game_transform(t), (V3){ walk[w * 2], 0, walk[w * 2 + 1] }, turn);
    il2_call(m_agent_set_on, agent, b);
    return (V3){ walk[w * 2], 0, walk[w * 2 + 1] };
}

static void lead_titans(void)
{
    void *t[60];
    int n = m_agent_at && m_agent_put && m_agent_goal ? game_titans(t, 60) : 0;
    for (int i = 0; i < n; i++) {
        void *f = il2_field(il2_class_of(t[i]), "agent"), *agent = f ? il2_ref(t[i], f) : 0, *on = il2_alive(agent) ? il2_call(m_agent_on, agent, 0) : 0;
        if (!on || !UNBOX(on, unsigned char)) continue;
        void *p = il2_call(m_agent_at, agent, 0);
        if (!p) continue;
        V3 at = UNBOX(p, V3);
        void *g = il2_call(m_agent_goal, agent, 0);
        V3 goal = g ? UNBOX(g, V3) : at, to = around(unstick(t[i], agent, at, goal), goal, mountain_is(t[i]) ? 7 : 1.6f, .3f);
        if (to.x != at.x || to.z != at.z) { void *a[] = { &to }; il2_call(m_agent_put, agent, a); }
    }
}

void forest_tick(float dt)
{
    if (!started) { if (!game_player()) return; init(); }
    const char *map = map_name();
    if (strcmp(where, map)) { if (up) clear(0); snprintf(where, sizeof where, "%s", map); tried = 0; next_try = now_s() + 1; why = ""; }
    if (up && !il2_alive(il2_held(bark[0]))) { clear(0); next_try = now_s() + 1; tried = 0; }      // the same map once more
    ask_room();
    int want = !forest_map() ? 0 : forest_wanted() ? 2 : forest_looks() ? 1 : 0;
    if (up && want != up) { if (up == 2) tell("The Better Titan Forest is off"); clear(1); tried = 0; next_try = now_s() + .2; return; }
    if (!up) {
        if (!want || now_s() < next_try || tried > 5) return;
        next_try = now_s() + 1.5;
        V3 at;
        if (!my_place(&at)) return;
        int r = build(want == 2);
        if (r <= 0) { if (r < 0) tried++; clear(1); if (tried > 5) tell("Better Titan Forest: %s", why); }
        return;
    }
    if (busy_until && now_s() > busy_until) free_barrier();
    V3 me;
    if (up != 2) return;
    if (my_place(&me)) stream(me);
    sky_tick(dt, 1);
    if (am_host || !in_room) {
        if (!old_follow && game_player()) { look_heads(); titans_far(game_player()); }      // the host has left and now it is me
        look_heads();
        int outs = 0;
        for (int i = 0; i < head_n; i++) outs += is_outside(heads[i]);
        int share = !outs ? 0 : outs == head_n ? 2 : 1;
        if (share != outside_share) { outside_share = share; if (game_player()) titans_far(game_player()); }
        guides(dt);
        if (now_s() >= next_count) { next_count = now_s() + 4; count_tick(); }
        if (now_s() >= next_bring) { next_bring = now_s() + 1.2; bring_titans(); }
        if (now_s() >= next_push) { next_push = now_s() + .08; lead_titans(); }
    }
}
