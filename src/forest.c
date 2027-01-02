#include "ahead.h"
#include "forest.h"
#include "sfx.h"
#include "air.h"
#include "beasts.h"
#include "game.h"
#include "mountain.h"
#include "maps.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "rip.h"
#include "sky.h"
#include "titans.h"
#include "vec.h"
#include "world.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.balign 4\n.previous\n"); extern const unsigned char name[]
DATA(air_sheet, "airsheet.bin");                             // leaves in the air: this one picture is in the mod itself
static const unsigned char *forest_pak, *foresttex_bin;     // out of doggomaps.pak: see forest_files() and maps.c

// ---- what is in the file: tools/forest.py wrote it ----
#define MODELS 255
#define TYPES 8
#define HIGHS 6
enum { E_HOUSE, E_REFILL, E_TREE, E_GROVE, KINDS };
typedef struct { const char *name; const unsigned char *data; float *box, step; int vn, tn, bn, glow, raw, packed; uint32_t mesh, lamps; unsigned char *open; V3 *spot; int spots, tiny; uint32_t small; float wide, low, high; float x0, x1, z0, z1; } Shape;      // each building is packed on its own, and there is only one of each
typedef struct { unsigned char kind, what, state; short cell; V3 at; float yaw; uint32_t go; int boxes, felled; uint32_t look, under; signed char far, lit, mist, bare; uint32_t few; } Ent;      // state: 0 not there, 1 being built, 2 there. look: what is seen of a tree, or the lamps of a house. far: nobody can see it now
typedef struct { int x, z, trees; uint32_t go, mesh, crowns; char shown, failed, near; } Cell;
#define CELL 160.f
#define CELLS 200
static Shape shape[MODELS];
static int refill_shape, giant_shape = -1;
static Ent *ents;
static int road_n, ent_n, circle_n, solid_n, walk_n, cell_n;
static float *circle;
static const float *mid_of;                                 // whose middles are worked out: see middles()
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
    Codes ll, dd;                                            // not static: two cores unpack at the same time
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
#include "ahead.inc"

static void read_file(void)
{
    const unsigned char *p = forest_pak + 4;
    int32_t h[4], z[2], n;
    memcpy(&n, p, 4); p += 4;
    for (int i = 0; i < n && i < MODELS; i++) {
        float step;
        memcpy(h, p + 12, 16); memcpy(&step, p + 28, 4); memcpy(z, p + 32, 8);
        shape[i] = (Shape){ (const char *)p, p + 40, 0, step, h[0], h[1], h[2], h[3] & 0xffff, z[0], z[1], 0, 0, 0, 0, 0, (h[3] >> 16) * 3 };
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
        if (k == cell_n) { if (cell_n == CELLS) k = -1; else cells[cell_n++] = (Cell){ x, z, 0, 0, 0, 0, 0, 0, 0 }; }
        if (k >= 0) cells[k].trees++;
        ents[ent_n++] = (Ent){ E_TREE, *(const int32_t *)f, 0, k, { f[1], 0, f[2] }, f[3], 0, 0 };
    }
    for (int i = 0; i < groves; i++) { const float *f = (const float *)(d + 4 + i * 12); ents[ent_n++] = (Ent){ E_GROVE, 0, 0, -1, { f[0], 0, f[1] }, f[2], 0, 0 }; }          // after the trees, as in the PC version: the numbers of the trees go over the net
    mid_of = 0;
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
enum { TEXTURES = 6, OWN = 5, MATS = 6 };               // the last picture is the meadow of the Training map
static uint32_t tex[TEXTURES], mats[MATS];                   // bark, leaves, houses, floor, path, meadow. The materials: bark, floor, houses, lamps, more floor, path
static uint32_t trunk_mat;                                  // for new trunks: they have no light painted on, so they are darker than the picture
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
static struct { uint32_t tr; V3 at; Q4 turn; } boards[1];
static int refill_look_n;
#define GUIDES 30
static struct { uint32_t tr; V3 at, home; int goal; } guide[GUIDES];      // each walks around in its own part of the map
static int guide_n;
static uint32_t old_follow, player_was;
static double next_push, next_count;
static void *m_objects, *t_spawner, *t_scoring, *f_max, *f_max1, *f_now1, *m_more1;
static uint32_t counter[2];                                 // what makes the titans: in a server, and alone
static int max_was[2];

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
    f_max = il2_field(sc, "maxTitans");
    f_max1 = il2_field(so, "maxTitans"); f_now1 = il2_field(so, "currentTitans"); m_more1 = il2_method(so, "SpawnNewTitan", 0, 0);
    void *te = il2_class("UnityEngine", "Terrain");
    m_terrains = il2_method(te, "get_activeTerrains", 0, 0); t_terrain = te ? il2_held(il2_hold(il2_type(te))) : 0;
    m_on = m_agent_set_on;
    m_agent_at = il2_method_or(ag, "get_nextPosition", 0, "UnityEngine.AI.NavMeshAgent::get_nextPosition_Injected", IC_GETV3);
    m_agent_put = il2_method_or(ag, "set_nextPosition", 1, "UnityEngine.AI.NavMeshAgent::set_nextPosition_Injected", IC_SETV3);
    m_agent_goal = il2_method(ag, "get_destination", 0, 0);
    f_follow = il2_field(pm, "pathFollower");
    f_scene = il2_field(pm, "loadCurrentScene");
    f_respawning = il2_field(load, "respawning");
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
int forest_wanted(void) { return !maps_in() ? 0 : in_room ? room_says == 1 : pr_get("set_forest") == 1; }
static void ask_room(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + .5;
    void *v = in_room ? room_prop("dgForest") : 0;
    room_says = il2_is(v, "Int32") ? UNBOX(v, int32_t) == 1 : -1;
    if (room_says < 0 && am_host && in_room && pr_get("set_forest") == 1) { room_put("dgForest", net_int(1), 0, 0); room_says = 1; }      // a new server, and the host has it on
}
static int camp_up, utgard_up;
int forest_shown(void) { return camp_up || utgard_up ? 2 : up; }      // the camp and the keep have the same rules for bosses: around its houses
int forest_here(void) { return up; }
int forest_mine(void) { return am_host || !in_room; }        // may I switch it
int forest_looks(void) { return maps_in() && pr_get("set_forest_look") == 1; }
void forest_next_look(void)
{
    if (maps_need()) return;
    int on = !forest_looks();
    pr_put("set_forest_look", on);
    next_try = 0; tried = 0;
    note(on ? "Titan Forest: only the better look, for you alone" : "The better look on its own: off");
}
void forest_switch(void)
{
    if (maps_need()) return;
    if (!forest_mine()) { note("Only the host can switch the Better Titan Forest. You can use \"Only the better look\""); return; }
    int on = !forest_wanted();
    pr_put("set_forest", on);
    if (in_room) { room_put("dgForest", net_int(on), 0, 0); room_says = on; }
    next_try = 0; tried = 0;
    note(on ? forest_map() ? "Better Titan Forest: ON" : "Better Titan Forest: ON. Go to the Titan Forest map to see it" : "Better Titan Forest: off");
}
const char *forest_status(void) { return !maps_in() ? "Needs Doggo Maps" : !forest_wanted() ? forest_mine() ? "Off" : "Off (the host decides)" : up == 2 ? "ON" : *why ? why : "ON, on the Titan Forest map"; }

// ---- the pictures ----
unsigned char *forest_picture(int i, int *w, int *format, int *bytes)
{
    const unsigned char *p = i == 4 ? &air_sheet : foresttex_bin;
    int32_t h[5];
    if (!p) return 0;
    if (i == 4) i = 0;
    for (memcpy(h, p, 20); i--; memcpy(h, p, 20)) p += 20 + (h[4] + 3) / 4 * 4;
    unsigned char *d = unpacked(p + 20, h[4], h[3]);
    *w = h[0]; *format = h[2]; *bytes = h[3];
    return d;
}
static void forest_picture_ahead(int i)
{
    const unsigned char *p = foresttex_bin;
    int32_t h[5];
    if (i > 3) i++;
    for (memcpy(h, p, 20); i--; memcpy(h, p, 20)) p += 20 + (h[4] + 3) / 4 * 4;
    ahead_ask(p + 20, h[4], h[3]);
}
/// The lowest levels: a quarter and half as fine.
static int coarse(void) { return quality() == 0 ? 2 : quality() == 1; }
static void slant(void *t) { static const int n[] = { 1, 1, 2, 4, 8, 12 }; if (t) texture_slant(t, n[quality()]); }
static void pictures(int from, int to)
{
    for (int i = from; i < to; i++) {
        if (!il2_alive(il2_held(tex[i]))) {
            int w, format, all;
            unsigned char *d = forest_picture(i > 3 ? i + 1 : i, &w, &format, &all);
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

// ---- light on new things ----
// The game's trunks and grounds have shaders that know only their picture: no colour, no light. The one shader of the headset's game that does picture x corner
// colour x colour is "Particles/Standard Unlit", so the light is painted on the corners of our shapes. In the mist it gets black, not the colour of the mist:
// right for the forest, where the mist is almost black. On a map with bright mist (camp.inc) a black shape that knows the mist goes below what stands in it.
static int shaded(void) { static int is; if (!is) { void *m = il2_method(il2_class("UnityEngine", "Material"), "SetShaderPassEnabled", 2, 0) ? shader_material("Particles/Standard Unlit") : 0; is = m ? 1 : -1; if (m) game_destroy(m); } return is > 0; }
static void mat_number(void *mat, const char *what, float v)
{
    static void *m;
    if (!m) m = il2_method(il2_class("UnityEngine", "Material"), "SetFloat", 2, "String,Single");
    void *a[] = { il2_str(what), &v };
    if (m && il2_alive(mat)) il2_call(m, mat, a);
}
/// Picture x corner colour x 2 x this colour: corners are half as bright as meant, so light can go up to twice the picture. add: only adds itself to what is there.
static void *corner_material(void *picture, float r, float g, float b, int add)
{
    void *k = il2_class("UnityEngine", "Material"), *pass = il2_method(k, "SetShaderPassEnabled", 2, 0), *m = pass && il2_alive(picture) ? shader_material("Particles/Standard Unlit") : 0;
    if (!m) return 0;
    unsigned char no = 0;
    void *a[] = { il2_str("Always"), &no };                  // its first step copies the whole picture on the screen: only needed for hot air
    il2_call(pass, m, a);
    mat_number(m, "_SrcBlend", 1); mat_number(m, "_DstBlend", add); mat_number(m, "_ZWrite", !add); mat_number(m, "_Cull", 2);
    material_picture_only(m, picture);
    material_tint(m, r * 2, g * 2, b * 2, 1);
    material_queue(m, add ? 2001 : 2000);
    return m;
}
static void *mat_on(void *go);
static void *plain_mat(void) { void *m = il2_held(mats[0]); return il2_alive(m) ? m : mat_on(find("TallTreeTrunk")); }
/// Only the picture, as bright as it is, and the right mist: like the game's own trunks.
static void *picture_material(void *picture, int queue)
{
    void *m = shader_material("Mobile/Unlit (Supports Lightmap)");
    if (!m) m = material_like(plain_mat());
    if (m) { material_picture_only(m, picture); material_queue(m, queue); }
    return m;
}
/// The material for shapes with light on their corners. Without that shader: only the picture.
static void *shaded_material(void *picture, float r, float g, float b) { void *m = corner_material(picture, r, g, b, 0); return m ? m : picture_material(picture, 2000); }
/// The light on the corners of a shape: red, green, blue, each half of what is meant. In bytes: there are a million corners.
static void corner_light(void *mesh, const float *rgb, int n)
{
    static void *k, *m;
    if (!m) { k = il2_class("UnityEngine", "Color32"); m = il2_method(il2_class("UnityEngine", "Mesh"), "set_colors32", 1, 0); }
    void *all = k && m && il2_alive(mesh) ? il2_array(k, n) : 0;
    if (!all) return;
    unsigned char *o = (unsigned char *)il2_items(all);
    for (int i = 0; i < n; i++, o += 4, rgb += 3) { for (int q = 0; q < 3; q++) o[q] = (unsigned char)(clamp01(rgb[q]) * 255 + .5f); o[3] = 255; }
    void *a[] = { all };
    il2_call(m, mesh, a);
}
/// The shape goes to the graphics chip and is not kept twice: the whole map stays loaded now.
static void only_once(void *mesh)
{
    static void *m;
    if (!m) m = il2_method(il2_class("UnityEngine", "Mesh"), "UploadMeshData", 1, 0);
    unsigned char yes = 1;
    void *a[] = { &yes };
    if (m && il2_alive(mesh)) il2_call(m, mesh, a);
}
static void paint_on(void *go, void *mat)
{
    static void *m;
    if (!m) m = il2_method(il2_class("UnityEngine", "Renderer"), "set_sharedMaterial", 1, 0);
    void *a[] = { mat }, *r = comp(go, t_rend);
    if (m && r && il2_alive(mat)) il2_call(m, r, a);
}

/// The game's own material with another colour, if it knows one.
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
static void no_terrain(void)
{
    void *all = m_terrains && !floor_n ? il2_call(m_terrains, 0, 0) : 0;
    for (int i = 0, k = floor_go[0] && all ? il2_count(all) : 0; i < k && floor_n < 8; i++) {      // what you stand on stays, only its look goes
        void *o = il2_items(all)[i];
        unsigned char no = 0; void *x[] = { &no };
        if (!il2_alive(o) || !m_on) continue;
        floors[floor_n++] = il2_hold(o);
        il2_call(m_on, o, x);
    }
}
/// The new floor of the forest: one flat shape over the old one, with roots, moss and leaves in its picture.
static void new_floor(void *plain)
{
    enum { SIDE = 60, VN = SIDE * SIDE * 4, TN = SIDE * SIDE * 6 };
    const float big = 48;
    (void)plain;
    void *g = il2_alive(il2_held(tex[3])) ? shaded_material(il2_held(tex[3]), .74f, .74f, .74f) : 0;
    if (!g) return;
    mats[1] = il2_hold(g);
    V3 *v = malloc(VN * sizeof *v), *n = malloc(VN * sizeof *n);
    float *uv = malloc(VN * 2 * sizeof *uv), *c = malloc(VN * 3 * sizeof *c);
    int *t = malloc(TN * sizeof *t), a = 0, b = 0;
    if (v && n && uv && t && c) {
        for (int i = 0; i < SIDE * SIDE; i++) {
            int o = a, f[6] = { o, o + 1, o + 2, o, o + 2, o + 3 };
            for (int k = 0; k < 4; k++, a++) {               // every square has its own corners: the headset is not exact enough for big numbers in pictures
                int x = i % SIDE + (k > 1), z = i / SIDE + (k == 1 || k == 2);
                float ny = .52f + .48f * (.6f * bumps(x * .43f, z * .43f) + .4f * bumps(x * 1.1f + 9, z * 1.1f + 4));
                v[a] = (V3){ (x - SIDE / 2) * big, 0, (z - SIDE / 2) * big };
                n[a] = (V3){ sqrtf(1 - ny * ny), ny, 0 };
                c[a * 3] = c[a * 3 + 1] = c[a * 3 + 2] = ny * .5f;
                uv[a * 2] = k > 1 ? 5 : 0; uv[a * 2 + 1] = k == 1 || k == 2 ? 5 : 0;
            }
            memcpy(t + b, f, sizeof f); b += 6;
        }
        void *m = mesh_raw(v, n, uv, VN, t, TN), *o = m ? thing("DoggoLeveling_Floor", 0, (V3){ 0, .04f, 0 }, m, g) : 0;
        if (m) corner_light(m, c, VN);
        if (o) { floor_go[0] = il2_hold(o); floor_mesh[0] = il2_hold(m); }
    }
    free(v); free(n); free(uv); free(t); free(c);
    if (floor_go[0] && quality() > 1) floor_layer(1, .65f, 13.3f, 3, .35f, .95f, .055f);
    if (floor_go[0] && quality() > Q_GOOD) floor_layer(2, -1.24f, 7.3f, 11, 0, .7f, .065f);
    if (floor_go[0]) floor_road();
    no_terrain();
}
static uint32_t white_tex;
static void *white_picture(void)
{
    static const unsigned char px[16] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
    if (!il2_alive(il2_held(white_tex))) { void *t = texture_raw(px, 2, 2, 1); il2_drop(white_tex); white_tex = t ? il2_hold(t) : 0; }
    return il2_held(white_tex);
}
/// The meadow of the Training map. The picture is pushed a little here and there, so you can't see where it begins again.
static void meadow(void *plain)
{
    enum { SIDE = 110, VN = SIDE * SIDE * 4, TN = SIDE * SIDE * 6 };
    const float big = 24;
    void *g = material_like(plain);
    if (!g) return;
    mats[1] = il2_hold(g);
    material_picture_only(g, il2_held(tex[5]));
    V3 *v = malloc(VN * sizeof *v), *n = malloc(VN * sizeof *n);
    float *uv = malloc(VN * 2 * sizeof *uv), *c = malloc(VN * 3 * sizeof *c);
    int *t = malloc(TN * sizeof *t), a = 0, b = 0;
    if (v && n && uv && t && c) {
        for (int i = 0; i < SIDE * SIDE; i++) {
            int o = a, f[6] = { o, o + 1, o + 2, o, o + 2, o + 3 };
            for (int k = 0; k < 4; k++, a++) {
                int up_ = k == 1 || k == 2, x = i % SIDE + (k > 1), z = i / SIDE + up_;
                float ny = .80f + .20f * (.6f * bumps(x * .33f, z * .33f) + .4f * bumps(x * .9f + 9, z * .9f + 4));
                v[a] = (V3){ (x - SIDE / 2) * big, 0, (z - SIDE / 2) * big };
                n[a] = (V3){ 0, ny, sqrtf(1 - ny * ny) };
                float hue = .6f * bumps(x * .21f + 40, z * .21f + 7) + .4f * bumps(x * .57f + 2, z * .57f + 60) - .5f;      // here a little more yellow, there more blue: no two places alike
                c[a * 3] = 1.22f * ny * (1 + .22f * hue) - 1; c[a * 3 + 1] = 1.18f * ny * (1 + .05f * hue) - 1; c[a * 3 + 2] = 1.24f * ny * (1 - .28f * hue) - 1;      // about as bright as the old ground
                uv[a * 2] = (k > 1) + .42f * bumps(x * .47f + 3, z * .47f) + .8f * bumps(x * .19f + 70, z * .19f + 5); uv[a * 2 + 1] = up_ + .42f * bumps(x * .47f, z * .47f + 21) + .8f * bumps(x * .19f + 11, z * .19f + 90);
            }
            memcpy(t + b, f, sizeof f); b += 6;
        }
        void *m = mesh_raw(v, n, uv, VN, t, TN), *o = m ? thing("DoggoLeveling_Floor", 0, (V3){ 0, 0, 0 }, m, g) : 0;
        if (m) floor_mesh[0] = il2_hold(m);
        if (o) floor_go[0] = il2_hold(o);
        // the ground itself has only its picture and the mist. This sheet over it makes it brighter, here more and there less: what is there x (1 + corner). In the mist it does nothing
        void *k = corner_material(il2_held(tex[5]), .5f, .5f, .5f, 1);
        if (o && k) {
            void *w = white_picture();
            material_picture_only(k, w); mat_number(k, "_SrcBlend", 2); material_queue(k, 2450);
            void *m2 = w ? mesh_raw(v, n, uv, VN, t, TN) : 0;
            if (m2) {
                floor_mesh[1] = il2_hold(m2); mats[4] = il2_hold(k);
                corner_light(m2, c, VN);
                void *o2 = thing("DoggoLeveling_Floor", 0, (V3){ 0, .03f, 0 }, m2, k);
                if (o2) floor_go[1] = il2_hold(o2);
            }
        }
    }
    free(v); free(n); free(uv); free(t); free(c);
    no_terrain();
}
static void no_floor(void) { for (int i = 0; i < 4; i++) { gone(&floor_go[i]); gone(&floor_mesh[i]); } }
/// The game's own pictures, colours and ground again.
static void undo_look(void)
{
    for (int i = 0; i < swap_n; i++) { void *m = il2_held(swaps[i].mat), *t = il2_held(swaps[i].old); if (il2_alive(m) && il2_alive(t)) material_picture_only(m, t); il2_drop(swaps[i].mat); il2_drop(swaps[i].old); }
    swap_n = 0;
    for (int i = 0; i < tint_n; i++) { void *m = il2_held(tints[i].mat); const float *c = tints[i].was; if (il2_alive(m)) material_tint(m, c[0], c[1], c[2], c[3]); il2_drop(tints[i].mat); }
    tint_n = 0;
    for (int i = 0; i < floor_n; i++) { void *o = il2_held(floors[i]); unsigned char yes = 1; void *a[] = { &yes }; if (il2_alive(o)) il2_call(m_on, o, a); il2_drop(floors[i]); }
    floor_n = 0;
    no_floor();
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

static float flat(V3 a, float x, float z) { return hypotf(a.x - x, a.z - z); }
static V3 walk_at(int w) { return (V3){ walk[w * 2], 0, walk[w * 2 + 1] }; }
/// One of the places at most so far from here.
static int place_around(V3 p, float most)
{
    int best = 0;
    float near = 1e9f;
    for (int k = 0; k < 160 && walk_n; k++) {
        int w = rand() % walk_n;
        float d = flat(p, walk[w * 2], walk[w * 2 + 1]);
        if (d > 40 && d < most) return w;
        if (d < near) { near = d; best = w; }
    }
    return best;
}
/// The place outside the old part that is furthest from all the guides so far: so they cover the whole map.
static int far_place(int have)
{
    int best = 0;
    float most = -1;
    for (int w = 0; w < walk_n; w++) {
        V3 p = walk_at(w);
        if (hypotf(p.x, p.z) <= 430) continue;
        float near = have ? 1e9f : rnd(0, 1);
        for (int i = 0; i < have; i++) near = fminf(near, flat(guide[i].home, p.x, p.z));
        if (near > most) { most = near; best = w; }
    }
    return best;
}

static void titans_far(void *pm)                             // the host's titans begin at these places and walk towards them
{
    void *now = old_follow ? il2_held(old_follow) : il2_ref(pm, f_follow);
    int n = il2_count(now);
    if (!n || n > 40) return;
    void *all = il2_array(k_transform, n + GUIDES);
    if (!all) return;
    uint32_t keep_all = il2_hold(all);
    if (!old_follow) old_follow = il2_hold(now);
    for (int i = 0; i < n; i++) il2_items(all)[i] = il2_items(now)[i];
    for (int i = 0; i < GUIDES; i++) {
        if (guide_n <= i) { guide[i].home = guide[i].at = walk_at(far_place(i)); guide[i].goal = place_around(guide[i].home, 190); guide_n = i + 1; }
        void *tr = il2_held(guide[i].tr);
        if (!il2_alive(tr)) {
            tr = go_transform(thing("DoggoLeveling_Path", 0, guide[i].at, 0, 0));
            il2_drop(guide[i].tr); guide[i].tr = tr ? il2_hold(tr) : 0;
        }
        il2_items(all)[n + i] = tr ? tr : il2_items(now)[i % n];
    }
    il2_set(pm, f_follow, all);
    il2_drop(keep_all);
}

static void built(Ent *e);
static int all_there;
/// Alone, the mirror where you change how you look hung on a wall of the cabin. In the lodge: on a bare wall of the room behind the hall, beside its door. It is moved as a whole. The board with
/// the kills stays where the game has it. The same as Hang in Forest.cs.
static void hang_boards(void)
{
    static const struct { const char *name; V3 middle; float turn; V3 to; } b[1] = { { "Cutomizer", { -29.107f, 0, 1.629f }, -42, { -26.20f, 0, -7.66f } } };
    for (int i = 0; i < 1; i++) {
        void *o = find(b[i].name), *t = o ? go_transform(o) : 0, *r = t ? il2_call(m_turn, t, 0) : 0;
        if (!r) continue;
        Q4 q = qturn(0, b[i].turn, 0);
        boards[i].tr = il2_hold(t); boards[i].at = game_pos(t); boards[i].turn = UNBOX(r, Q4);
        V3 at = vadd(b[i].to, qrot(q, vsub(boards[i].at, b[i].middle)));
        at.y = boards[i].at.y;
        game_place(t, at, qmul(q, boards[i].turn));
    }
}

static int build(int whole)
{
    static const char *const types[TYPES] = { "ThickTree1", "ThickTree2", "ThickTree3", "ThickTree4", "SkinnyTree1", "SkinnyTree2", "SkinnyTree3", "SkinnyTree4" };
    void *pm = game_player(), *scene = pm ? il2_ref(pm, f_scene) : 0;
    if (!il2_alive(scene) || !ents) return 0;
    char s[90];
    int trees = 0;
    pictures(0, OWN);
    for (int i = 0; i < OWN; i++) if (!il2_alive(il2_held(tex[i]))) { why = "Its pictures could not be made on this device"; return -1; }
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
    void *h = shaded_material(il2_held(tex[2]), 1, .96f, .88f), *l = shaded_material(il2_held(tex[2]), .95f, .88f, .76f), *b = shaded_material(il2_held(tex[0]), .23f, .23f, .23f);      // the last two have white corners: half of it is meant
    if (h) mats[2] = il2_hold(h);
    if (b) trunk_mat = il2_hold(b);
    if (l) { material_queue(l, 3700); mats[3] = il2_hold(l); }      // after the dark of the night: lamps and windows shine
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
    for (int i = 0; i < ent_n; i++) { ents[i].state = 0; ents[i].go = ents[i].look = 0; ents[i].boxes = 0; ents[i].far = 0; }
    all_there = 0;
    up = 2;
    sky_place(1);
    // the lodge at once, or you would fall through where the cabin was
    if (ents[0].kind == E_HOUSE) {
        while (ents[0].state < 2) { int before = ents[0].boxes, st = ents[0].state; built(&ents[0]); if (ents[0].boxes == before && ents[0].state == st) break; }
        if (ents[0].state == 2 && w) { cabin = il2_hold(w); go_show(w, 0); hang_boards(); }
    }
    if (r) {                                                 // the old station still works; the new one shows where it is
        void *tr = go_transform(r), *n = il2_call(m_children, tr, 0);
        int kids = n ? UNBOX(n, int32_t) : 0;
        shown(r, 0);
        for (int i = 0; i < kids && refill_look_n < 12; i++) { void *a[] = { &i }, *k = il2_call(m_child, tr, a), *o = il2_alive(k) ? il2_call(m_go, k, 0) : 0; if (il2_alive(o)) { refill_looks[refill_look_n++] = il2_hold(o); go_show(o, 0); } }
    }
    if (am_host || !in_room) titans_far(pm);
    why = "";
    say("the better Titan Forest stands: %d things, %d circles", ent_n, circle_n);
    tell("Better Titan Forest: the forest goes on behind the old edge");
    return 1;
}

static int all_there;                                        // every thing of the map is built: only what can be seen changes from now on
static void cell_gone(Cell *c) { gone(&c->go); gone(&c->mesh); gone(&c->crowns); c->shown = c->failed = 0; all_there = 0; }
static void ent_gone(Ent *e) { gone(&e->go); forget(&e->look); forget(&e->under); forget(&e->few); e->bare = 0; e->state = e->boxes = 0; e->far = e->lit = e->mist = 0; all_there = 0; }
static void lose(Ent *e)
{
    ent_gone(e);
    if (e->kind == E_HOUSE) { free(shape[e->what].open); shape[e->what].open = 0; gone(&shape[e->what].mesh); gone(&shape[e->what].lamps); free(shape[e->what].box); shape[e->what].box = 0; }      // nobody else uses it
}

static void count_back(void);
static void camp_again(void), utgard_again(void);
void forest_again(void)
{
    camp_again(); utgard_again();
    static int was = -1;
    if (was != coarse()) {                                   // the pictures in another size
        uint32_t old[TEXTURES];
        memcpy(old, tex, sizeof old);
        memset(tex, 0, sizeof tex);
        if (up) {
            pictures(0, OWN);
            for (int i = 0; i < swap_n; i++) { void *m = il2_held(swaps[i].mat), *t = il2_held(tex[swaps[i].to]); if (il2_alive(m) && il2_alive(t)) material_picture_only(m, t); }
            static const int of[MATS] = { 0, 3, 2, 2, 3, 4 };
            material_picture_only(il2_held(trunk_mat), il2_held(tex[0]));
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
    for (int i = 0; i < cell_n; i++) cell_gone(&cells[i]);   // the far trunks come back one square after the other
    if (up == 2) sky_again();
}
static void clear(int same_level)
{
    undo_look();
    if (up == 2) sky_place(0);
    air_forest(0);
    if (same_level && up == 2) {
        for (int i = 0; i < stretch_n; i++) { void *t = il2_held(stretch[i].tr); if (il2_alive(t)) game_scale(t, stretch[i].was); }      // whoever stands outside is sent back by the game itself
        go_show(il2_held(cabin), 1);
        for (int i = 0; i < 1; i++) { void *t = il2_held(boards[i].tr); if (il2_alive(t)) game_place(t, boards[i].at, boards[i].turn); }
        count_back();
        for (int i = 0; i < refill_look_n; i++) go_show(il2_held(refill_looks[i]), 1);
        shown(il2_held(refill_go), 1);
        void *pm = game_player(), *old = il2_held(old_follow);
        if (pm && old) il2_set(pm, f_follow, old);
    }
    for (int i = 0; i < stretch_n; i++) il2_drop(stretch[i].tr);
    for (int i = 0; i < refill_look_n; i++) il2_drop(refill_looks[i]);
    stretch_n = refill_look_n = 0;
    forget(&boards[0].tr);
    free_barrier();
    for (int i = 0; i < ent_n; i++) lose(&ents[i]);
    for (int i = 0; i < cell_n; i++) cell_gone(&cells[i]);
    for (int i = 0; i < MODELS; i++) { gone(&shape[i].mesh); gone(&shape[i].lamps); gone(&shape[i].small); }
    // titans that still walk towards them keep them: they stay where they are until the level ends
    for (int i = 0; i < GUIDES; i++) forget(&guide[i].tr);
    guide_n = 0;
    for (int i = 0; i < TYPES; i++) { forget(&bark[i]); forget(&bark_mesh[i]); forget(&leaf_mesh[i]); }
    forget(&mats[0]); for (int i = 1; i < MATS; i++) gone(&mats[i]);
    gone(&trunk_mat);
    forget(&counter[0]); forget(&counter[1]); next_count = 0;
    forget(&leaf_mat); forget(&grove_go); forget(&refill_go); forget(&cabin); forget(&old_follow);
    up = 0;
}

// ---- one thing after the other, the nearest first ----
/// Unpacks a shape. The big ones take a while on the headset, so this is a step of its own, one frame before the rest. 1 = something was done.
static int shape_open(Shape *s)
{
    if (s->open || il2_alive(il2_held(s->mesh))) return 0;
    s->open = unpacked(s->data, s->packed, s->raw);
    return s->open != 0;
}
/// The shapes that come next: the closest ones that are missing.
static void shapes_ahead(const Ent *list, int n, V3 me)
{
    static double next;
    float near[10];
    int best[10], k = 0;
    if (now_s() < next) return;
    next = now_s() + .1;
    for (int i = 0; i < n; i++) {
        const Ent *e = &list[i];
        if (e->state || (e->kind != E_HOUSE && e->kind != E_REFILL)) continue;
        int what = e->kind == E_REFILL ? refill_shape : e->what, at;
        const Shape *s = &shape[what];
        float d = flat(me, e->at.x, e->at.z);
        if (!s->data || s->open || (k == 10 && d >= near[9]) || il2_alive(il2_held(s->mesh))) continue;
        for (at = 0; at < k && best[at] != what; at++) ;
        if (at < k) { if (d >= near[at]) continue; }         // the same shape, but this one is closer
        else if (k < 10) at = k++;
        else at = 9;
        for (; at > 0 && near[at - 1] > d; at--) { near[at] = near[at - 1]; best[at] = best[at - 1]; }
        near[at] = d; best[at] = what;
    }
    for (int i = 0; i < k; i++) ahead_ask(shape[best[i]].data, shape[best[i]].packed, shape[best[i]].raw);
}
static int camp_light(const Shape *s, const V3 *v, const V3 *n, float *rgb), ut_light(const Shape *s, const V3 *v, const V3 *n, float *rgb);
/// How bright each corner is. For the forest tools/forest.py put it into the normals, from .04 to .92. The camp has its own file.
static float *shape_light(const Shape *s, const V3 *v, const V3 *n)
{
    float *c = strncmp(s->name, "leaves", 6) ? malloc(s->vn * 3 * sizeof *c) : 0;      // leaves have the game's own material
    if (c && !camp_light(s, v, n, c) && !ut_light(s, v, n, c)) for (int i = 0; i < s->vn; i++) c[i * 3] = c[i * 3 + 1] = c[i * 3 + 2] = .5f * (.48f + .44f * n[i].y);
    return c;
}
/// Where its lamps and windows are: what lies close together is one.
static void find_spots(Shape *s, const V3 *v, int n)
{
    V3 at[24]; int many[24], k = 0;
    for (int i = 0; i + 2 < n; i += 3) {
        V3 p = vmul(vadd(vadd(v[i], v[i + 1]), v[i + 2]), 1 / 3.f);
        int j = 0;
        while (j < k && vdist(at[j], p) > 1.3f) j++;
        if (j == 24) continue;
        if (j == k) { at[k] = p; many[k++] = 1; } else { at[j] = vmul(vadd(vmul(at[j], many[j]), p), 1.f / (many[j] + 1)); many[j]++; }
    }
    free(s->spot); s->spot = malloc(k * sizeof *at + 1); s->spots = s->spot ? k : 0;
    if (s->spot) memcpy(s->spot, at, k * sizeof *at);
}
static void lamps_of(const Ent *e, const Shape *s) { for (int i = 0; i < s->spots; i++) sky_lamp(vadd(e->at, qrot(qturn(0, e->yaw, 0), s->spot[i])), 1.6f); }
/// Mugs, books, legs of chairs: a shape of their own, only drawn when you are near.
static void small_part(Shape *s, const V3 *v, const V3 *n, const float *uv, const float *c, const int *t)
{
    int *at = malloc(s->vn * sizeof *at), *q = malloc(s->tiny * sizeof *q), k = 0;
    V3 *sv = malloc(s->tiny * sizeof *sv), *sn = malloc(s->tiny * sizeof *sn);
    float *su = malloc(s->tiny * 2 * sizeof *su), *sc = malloc(s->tiny * 3 * sizeof *sc);
    if (at && q && sv && sn && su && sc) {
        memset(at, -1, s->vn * sizeof *at);
        for (int i = 0; i < s->tiny; i++) {
            int o = t[i];
            if (at[o] < 0) { at[o] = k; sv[k] = v[o]; sn[k] = n[o]; memcpy(su + k * 2, uv + o * 2, 8); if (c) memcpy(sc + k * 3, c + o * 3, 12); k++; }
            q[i] = at[o];
        }
        void *m = mesh_raw(sv, sn, su, k, q, s->tiny);
        if (m && c) corner_light(m, sc, k);
        if (m) only_once(m);
        gone(&s->small); s->small = m ? il2_hold(m) : 0;
    }
    free(at); free(q); free(sv); free(sn); free(su); free(sc);
}
static void *shape_mesh(Shape *s)
{
    void *m = il2_held(s->mesh);
    if (il2_alive(m)) return m;
    shape_open(s);
    V3 *v = malloc(s->vn * sizeof *v), *n = malloc(s->vn * sizeof *n);
    float *uv = malloc(s->vn * 2 * sizeof *uv);
    int *t = malloc(s->tn * sizeof *t);
    unsigned char *raw = s->open;
    s->open = 0;
    m = 0;
    if (v && n && uv && t && raw && s->raw == s->vn * 13 + s->tn * 2 + s->bn * 40) {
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
        s->low = s->x0 = s->z0 = 1e9f; s->high = s->x1 = s->z1 = -1e9f; s->wide = 0;
        for (int i = 0; i < s->vn; i++) { s->x0 = fminf(s->x0, v[i].x); s->x1 = fmaxf(s->x1, v[i].x); s->z0 = fminf(s->z0, v[i].z); s->z1 = fmaxf(s->z1, v[i].z); }
        for (int i = 0; i < s->vn; i++) { float r = hypotf(v[i].x, v[i].z); if (r > s->wide) s->wide = r; if (v[i].y < s->low) s->low = v[i].y; if (v[i].y > s->high) s->high = v[i].y; }
        m = mesh_raw(v, n, uv, s->vn, t, body - s->tiny);
        float *c = m && shaded() ? shape_light(s, v, n) : 0;
        if (c) corner_light(m, c, s->vn);
        if (m && s->tiny > 0) small_part(s, v, n, uv, c, t + body - s->tiny);
        free(c);
        if (m) only_once(m);
        if (m && s->glow > 0 && !il2_alive(il2_held(s->lamps))) {      // its lamps and windows are a shape of their own
            uint32_t keep = il2_hold(m);
            for (int i = body; i < s->tn; i++) {              // each corner on its own: they are few
                v[a] = v[t[i]]; n[a] = n[t[i]]; uv[a * 2] = uv[t[i] * 2]; uv[a * 2 + 1] = uv[t[i] * 2 + 1];
                a++;
            }
            for (int i = 0; i < a; i++) t[i] = i;
            find_spots(s, v, a);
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
        void *look = thing("look", tr, (V3){ 0, 0, 0 }, 0, 0), *lt = look ? go_transform(look) : 0;      // goes out of sight on its own: what you bump into stays
        if (!lt) return;
        e->look = il2_hold(look);
        thing("trunk", lt, (V3){ 0, 0, 0 }, il2_held(bark_mesh[e->what]), il2_held(trunk_mat));
        if (leaf_mesh[e->what]) thing("leaves", lt, (V3){ 0, 0, 0 }, il2_held(leaf_mesh[e->what]), il2_held(leaf_mat));
        if (e->cell >= 0 && cells[e->cell].go) { go_show(look, 0); e->far = 1; }      // the whole square changes at once, see stream
        return;
    }
    if (e->kind == E_GROVE) { void *o = cloned(grove_go, e->at, e->yaw, straight); e->state = 2; e->go = o ? il2_hold(o) : 0; return; }
    if (e->kind == E_REFILL) {
        e->state = 2;
        void *root = thing("DoggoLeveling_Refill", 0, e->at, shape_mesh(&shape[refill_shape]), il2_held(mats[2])), *tr = root ? go_transform(root) : 0, *src = il2_held(refill_go);
        if (!root) return;
        e->go = il2_hold(root);
        void *la = il2_alive(il2_held(shape[refill_shape].lamps)) ? thing("lamps", tr, (V3){ 0, 0, 0 }, il2_held(shape[refill_shape].lamps), il2_held(mats[3])) : 0;
        if (la) e->look = il2_hold(la);
        lamps_of(e, &shape[refill_shape]);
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
        void *la = il2_alive(il2_held(s->lamps)) ? thing("lamps", go_transform(o), (V3){ 0, 0, 0 }, il2_held(s->lamps), il2_held(mats[3])) : 0;
        if (la) e->look = il2_hold(la);
        void *few = il2_alive(il2_held(s->small)) ? thing("small", go_transform(o), (V3){ 0, 0, 0 }, il2_held(s->small), il2_held(mats[2])) : 0;
        if (few) e->few = il2_hold(few);
        lamps_of(e, s);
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

/// Three heaps of leaves for each tree of a far square, about where its real leaves are. The last kind of tree has none.
static void far_crowns(int c, void *under)
{
    static const signed char heap[TYPES - 1][3][4] = {       // x, height, z, how wide
        { { -1, 71, 18, 17 }, { -29, 72, -10, 16 }, { 1, 41, -24, 12 } }, { { -5, 35, -7, 21 }, { -7, 68, 19, 11 }, { 1, 47, -19, 13 } }, { { 10, 29, 7, 9 }, { 12, 69, -9, 18 }, { -17, 50, -6, 13 } },
        { { -20, 68, 0, 11 }, { 15, 69, -16, 17 }, { 10, 70, 18, 16 } }, { { 5, 71, -2, 19 }, { -18, 71, -10, 12 }, { -3, 47, -14, 14 } }, { { -8, 34, -5, 14 }, { -5, 73, -2, 22 }, { -7, 48, 11, 9 } },
        { { 8, 29, 3, 7 }, { -7, 58, 11, 9 }, { -12, 48, -8, 11 } } };
    enum { PER = 3 * 12, IDX = 3 * 18 };
    int n = cells[c].trees, a = 0, b = 0;
    V3 mid = { (cells[c].x + .5f) * CELL, 0, (cells[c].z + .5f) * CELL }, *v = malloc(n * PER * sizeof *v), *nr = malloc(n * PER * sizeof *nr);
    float *uv = malloc(n * PER * 2 * sizeof *uv);
    int *t = malloc(n * IDX * sizeof *t);
    if (v && nr && uv && t) {
        for (int i = 0; i < ent_n; i++) {
            Ent *e = &ents[i];
            if (e->kind != E_TREE || e->cell != c || e->felled || e->what >= TYPES - 1 || a + PER > n * PER) continue;
            Q4 q = qturn(0, e->yaw, 0);
            for (int h = 0; h < 3; h++) {
                const signed char *k = heap[e->what][h];
                V3 at = vsub(vadd(e->at, qrot(q, (V3){ k[0], k[1], k[2] })), mid);
                float w = k[3];
                for (int f = 0; f < 3; f++) {                // two that stand crossed, one that lies on them
                    float g = (h * 40 + i * 17 % 90 + f * 90) * PI / 180;
                    V3 x = f < 2 ? (V3){ cosf(g) * w, 0, sinf(g) * w } : (V3){ w, w * .15f, 0 }, y = f < 2 ? (V3){ 0, w * .62f, 0 } : (V3){ 0, w * .1f, w };
                    int o = a, six[6] = { o, o + 1, o + 2, o, o + 2, o + 3 };
                    for (int j = 0; j < 4; j++, a++) {
                        v[a] = vadd(at, vadd(vmul(x, j > 1 ? 1 : -1), vmul(y, j == 1 || j == 2 ? 1 : -1))); nr[a] = (V3){ 0, 1, 0 };
                        uv[a * 2] = j > 1 ? .80f : .03f; uv[a * 2 + 1] = j == 1 || j == 2 ? .56f : .04f;      // the big heap in our picture of the leaves
                    }
                    memcpy(t + b, six, sizeof six); b += 6;
                }
            }
        }
        void *m = a ? mesh_raw(v, nr, uv, a, t, b) : 0;
        if (m) { cells[c].crowns = il2_hold(m); thing("crowns", under, (V3){ 0, 0, 0 }, m, il2_held(leaf_mat)); }
    }
    free(v); free(nr); free(uv); free(t);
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
        void *m = mesh_raw(v, nr, uv, a, t, b), *o = m ? thing("DoggoLeveling_Far", 0, mid, m, il2_held(trunk_mat)) : 0;
        if (o) { cells[c].mesh = il2_hold(m); cells[c].go = il2_hold(o); cells[c].shown = 1; cells[c].failed = 0; if (quality()) far_crowns(c, go_transform(o)); }
    }
    free(v); free(nr); free(uv); free(t);
}

/// The whole map is built as soon as it stands, the nearest first, a little in every frame, and nothing is taken away again. What changes is only
/// how a square of trees is drawn: the game's own trees with all their leaves near you, further away its trunks and simple crowns in two shapes.
/// All 652 trees in full would be 1200 things to draw, too many for the headset. Houses, refills and groves are drawn on the whole map.
static float tree_reach(void) { static const float f[] = { 140, 175, 210, 230, 290, 360 }; return f[quality()]; }
static float grove_reach(void) { return quality() < 2 ? 200 : 1e9f; }
#define BUDGET .004                                          // seconds of a frame
#define STEPS 60
/// Has this frame done enough? Asked after every step.
static int enough(double began, int *steps) { return ++*steps >= STEPS || now_s() - began > BUDGET; }

static float cell_far(const Cell *c, V3 me) { float x = fabsf(me.x - (c->x + .5f) * CELL) - CELL / 2, z = fabsf(me.z - (c->z + .5f) * CELL) - CELL / 2; return hypotf(fmaxf(x, 0), fmaxf(z, 0)); }

static void stream_build(V3 me)
{
    double began = now_s();
    shapes_ahead(ents, ent_n, me);
    int steps = 0;
    do {
        Ent *best = 0;
        int cell = -1;
        float near = 1e9f, first = 1e9f;
        for (int i = 0; i < ent_n; i++) {
            Ent *e = &ents[i];
            if (e->state == 2 || (e->kind == E_GROVE && !quality())) continue;
            float d = flat(me, e->at.x, e->at.z);
            if (d < near) { near = d; best = e; }
        }
        for (int i = 0; i < cell_n; i++) if (!cells[i].go && !cells[i].failed) { float d = cell_far(&cells[i], me); if (d < first) { first = d; cell = i; } }
        if (cell >= 0 && (!best || first * .4f < near)) far_trunks(cell);      // these are quick and fill the whole view, so they come early
        else if (!best) { all_there = 1; say("the whole forest is there"); return; }
        else if (best->kind != E_HOUSE || best->state || !shape_open(&shape[best->what])) built(best);
    } while (!enough(began, &steps));
}
/// Beds, books and mugs are only drawn when you are near them.
static void few_see(Ent *e, float d, V3 me, int far)
{
    static const float seen[] = { 8, 12, 18, 24, 30, 38 };
    const Shape *s = &shape[e->what];
    float by = d - s->wide, up = me.y - e->at.y, dy = up > s->high ? up - s->high : up < s->low ? s->low - up : 0, most = seen[quality()] + (e->bare ? 0 : 4);
    if (utgard_up == 2) {                                    // Greywatch: only what nobody can see from more than 9 m outside is in there, whole rooms with all that is in them. Measured from its outline: a long hall is no big circle
        float a = e->yaw * .01745329f, ex = me.x - e->at.x, ez = me.z - e->at.z, lx = ex * cosf(a) - ez * sinf(a), lz = ex * sinf(a) + ez * cosf(a);
        by = hypotf(fmaxf(0, fmaxf(s->x0 - lx, lx - s->x1)), fmaxf(0, fmaxf(s->z0 - lz, lz - s->z1)));
        most = e->bare ? 12 : 15;
    }
    int bare = far || (by > 0 ? by * by : 0) + dy * dy > most * most;
    if (bare != e->bare) { e->bare = bare; go_show(il2_held(e->few), !bare); }
}
static void stream(V3 me)
{
    static double next_look;
    static unsigned char here[CELLS];
    if (!all_there) stream_build(me);
    if (now_s() < next_look) return;
    next_look = now_s() + .15;
    memset(here, 0, sizeof here);
    float most = tree_reach(), grove = grove_reach();
    for (int i = 0; i < ent_n; i++) if (ents[i].kind == E_TREE && ents[i].cell >= 0 && ents[i].state == 2) here[ents[i].cell]++;
    for (int i = 0; i < cell_n; i++) {
        Cell *c = &cells[i];
        c->near = cell_far(c, me) < most + (c->near ? 25 : 0);
        int want = !(c->near && here[i] >= c->trees);
        if (c->go && want != c->shown) { c->shown = want; go_show(il2_held(c->go), want); }
    }
    for (int i = 0; i < ent_n; i++) {
        Ent *e = &ents[i];
        if (e->kind == E_HOUSE && e->few) few_see(e, flat(me, e->at.x, e->at.z), me, 0);
        if (e->kind == E_GROVE && e->go) { int far = flat(me, e->at.x, e->at.z) > grove + (e->far ? 0 : 40); if (far != e->far) { e->far = far; go_show(il2_held(e->go), !far); } }
        if (e->kind != E_TREE || !e->look) continue;
        int far = e->cell >= 0 && cells[e->cell].go && cells[e->cell].shown;      // the tree or its square: never both, never none
        if (far != e->far) { e->far = far; go_show(il2_held(e->look), !far); }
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
    if (e->cell >= 0) cell_gone(&cells[e->cell]);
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
    thing("trunk", tr, off, il2_held(bark_mesh[w]), il2_held(trunk_mat));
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
/// In the camp many circles stand so close that nobody passes between them: a house with its porch and corner posts. Each of them alone would send
/// a walker its own way around, and between two of them he would be sent back and forth for ever. So all that hang together have one middle, and
/// the way around is chosen with that one.
static int mid_n; static float *mid;
static int mid_root(int *up, int i) { while (up[i] != i) i = up[i] = up[up[i]]; return i; }
static const float *middles(const float *c, int n)
{
    if (c == mid_of && n == mid_n) return mid;
    free(mid); mid = malloc(n * 8 + 8); mid_of = c; mid_n = n;
    int *up = malloc(n * 4 + 4); float *sum = calloc(n * 3 + 3, 4);
    if (!mid || !up || !sum) { free(up); free(sum); free(mid); mid = 0; mid_of = 0; return 0; }
    for (int i = 0; i < n; i++) up[i] = i;
    for (int i = 0; i < n; i++) for (int k = 0; k < i; k++) {
        float dx = c[i * 4] - c[k * 4], dz = c[i * 4 + 1] - c[k * 4 + 1], r = c[i * 4 + 2] + c[k * 4 + 2] + 6.6f;
        if (dx * dx + dz * dz < r * r) up[mid_root(up, i)] = mid_root(up, k);
    }
    for (int i = 0; i < n; i++) { float *s = sum + mid_root(up, i) * 3, w = c[i * 4 + 2] * c[i * 4 + 2]; s[0] += c[i * 4] * w; s[1] += c[i * 4 + 1] * w; s[2] += w; }
    for (int i = 0; i < n; i++) { const float *s = sum + mid_root(up, i) * 3; mid[i * 2] = s[0] / s[2]; mid[i * 2 + 1] = s[1] / s[2]; }
    free(up); free(sum);
    return mid;
}
// The way around all of it, for titans that stand against something: a map of 40 by 40 squares of 4 metres around that one, made from the same list of what is solid,
// and the cheapest way over it. Out of a corner between two houses it leads back first, which turning to the shorter side never does. The same as Route of the PC version.
#define RN 40
V3 route(const float *c, int count, V3 p, V3 goal, float wide)
{
    static unsigned char cost[RN * RN], waits[RN * RN];
    static uint16_t far[RN * RN], next[RN * RN];
    static short from[RN * RN];
    float x0 = floorf(p.x / 4) * 4 - RN * 2, z0 = floorf(p.z / 4) * 4 - RN * 2;
    memset(cost, 1, sizeof cost); memset(waits, 0, sizeof waits); memset(far, 255, sizeof far); memset(from, 255, sizeof from);
    for (int i = 0; i < count; i++, c += 4) {
        float r = c[2] + wide;
        if (p.y > c[3] || c[0] + r < x0 || c[1] + r < z0 || c[0] - r > x0 + RN * 4 || c[1] - r > z0 + RN * 4) continue;
        int zs = (int)((c[1] - r - z0) / 4) - 1, xs = (int)((c[0] - r - x0) / 4) - 1;
        for (int z = zs > 0 ? zs : 0; z < RN && z0 + z * 4 < c[1] + r + 2; z++) for (int x = xs > 0 ? xs : 0; x < RN && x0 + x * 4 < c[0] + r + 2; x++) {
            float d = hypotf(x0 + x * 4 + 2 - c[0], z0 + z * 4 + 2 - c[1]) - r;
            int v = d < -.5f ? 40 : d < 1.5f ? 4 : 1;
            if (v > cost[z * RN + x]) cost[z * RN + x] = v;
        }
    }
    int start = RN / 2 * RN + RN / 2, best = start, head = 0, n = 1;
    float least = 1e9f;
    far[start] = 0; next[0] = start;
    while (n) {
        int o = next[head], cx = o % RN, cz = o / RN;
        head = (head + 1) % (RN * RN); n--;
        waits[o] = 0;
        for (int dz = -1; dz < 2; dz++) for (int dx = -1; dx < 2; dx++) {
            if ((!dx && !dz) || cx + dx < 0 || cz + dz < 0 || cx + dx >= RN || cz + dz >= RN) continue;
            int q = o + dz * RN + dx, v = far[o] + cost[q] * (dx && dz ? 7 : 5);
            if (v >= far[q] || v > 65000) continue;
            far[q] = v; from[q] = o;
            if (!waits[q]) { waits[q] = 1; next[(head + n++) % (RN * RN)] = q; }
        }
    }
    for (int i = 0; i < RN * RN; i++) {                      // the goal, or what is closest to it on this map
        if (cost[i] >= 40 && i != start) continue;
        float d = far[i] * .8f + hypotf(x0 + i % RN * 4 + 2 - goal.x, z0 + i / RN * 4 + 2 - goal.z) * 6;
        if (d < least) { least = d; best = i; }
    }
    if (best == start) return goal;
    int steps = 0, at = best;                                // three squares from here on that way
    for (int k = best; k != start && k >= 0; k = from[k]) steps++;
    for (int k = steps; k > 3; k--) at = from[at];
    return (V3){ x0 + at % RN * 4 + 2, goal.y, z0 + at / RN * 4 + 2 };
}
/// Something solid is where it stands, or on the first metres of the straight way to there.
static int against(V3 p, V3 to, float wide, float most)
{
    const float *c = circle;
    float x = to.x - p.x, z = to.z - p.z, l = hypotf(x, z), far = fminf(l, most);
    if (l > .01f) { x /= l; z /= l; }
    for (int i = 0; i < circle_n; i++, c += 4) { float k = clampf((c[0] - p.x) * x + (c[1] - p.z) * z, 0, far), dx = p.x + x * k - c[0], dz = p.z + z * k - c[1], r = c[2] + wide; if (dx * dx + dz * dz < r * r && p.y <= c[3]) return 1; }
    return 0;
}
/// Where this one should go next. It is asked for again every second, and never for more than two of them in one frame. 0 = straight on.
static int lane_now;
static int lane(uintptr_t id, V3 p, V3 *goal, float wide)
{
    static struct { uintptr_t id; V3 to; double until; } lanes[64];
    static double frame;
    double t = now_s();
    int k = -1, old = 0;
    for (int i = 0; i < 64; i++) { if (lanes[i].id == id) { k = i; break; } if (lanes[i].until < lanes[old].until) old = i; }
    if (k < 0 || t > lanes[k].until || hypotf(p.x - lanes[k].to.x, p.z - lanes[k].to.z) < 3) {
        if (!against(p, *goal, wide + .3f, k >= 0 && t < lanes[k].until + 3 ? 40 : 0)) { if (k >= 0) lanes[k].until = t - 4; return 0; }      // whoever was led just now goes on like that until the way is free
        if (frame != t) { frame = t; lane_now = 0; }
        if (id > 200 && lane_now++ >= 2) { if (k < 0) return 0; }      // a boss never waits
        else { if (k < 0) k = old; lanes[k].id = id; lanes[k].to = route(circle, circle_n, p, *goal, wide); lanes[k].until = t + 1.2; }
    }
    *goal = lanes[k].to;
    return 1;
}
static int led;                                              // the goal is a place on such a way
/// It has just gone a step towards its goal: it goes that step on the way instead.
static V3 instead(V3 p, V3 goal, V3 way, float step)
{
    V3 a = { goal.x - p.x, 0, goal.z - p.z }, b = { way.x - p.x, 0, way.z - p.z };
    if (vlen(a) < .01f || vlen(b) < .01f) return p;
    return vadd(p, vmul(vsub(vunit(b), vunit(a)), step));
}
static V3 past(const float *c, int n, V3 p, V3 goal, float wide, float step, int *hit)
{
    const float *m = !led && camp_up && c == circle && step > 0 ? middles(c, n) : 0;
    for (int i = 0; n--; c += 4, i++) {
        float dx = p.x - c[0], dz = p.z - c[1], r = c[2] + wide, d2 = dx * dx + dz * dz;
        if (d2 >= r * r || p.y > c[3]) continue;
        float d = sqrtf(d2), a = d > .01f ? atan2f(dz, dx) : 0, side = (goal.x - c[0]) * dz - (goal.z - c[1]) * dx;     // on which side the way is shorter
        if (m) side = (goal.x - m[i * 2]) * (p.z - m[i * 2 + 1]) - (goal.z - m[i * 2 + 1]) * (p.x - m[i * 2]);
        a += (side > 0 ? -1 : 1) * step / r;
        p.x = c[0] + cosf(a) * r; p.z = c[1] + sinf(a) * r;
        *hit = 1;
    }
    return p;
}
static V3 ut_through(V3 *p, V3 goal, float wide, float step, int touch);
static V3 around(V3 p, V3 goal, float wide, float step, uintptr_t id)
{
    if (utgard_up == 2) wide = fminf(wide, 5);               // the gate is 15 metres wide
    if (utgard_up == 2) goal = ut_through(&p, goal, wide, step, 1);
    V3 far = goal;
    led = utgard_up != 2 && id && lane(id, p, &goal, wide);
    if (led) p = instead(p, far, goal, step);
    for (int k = 0, hit = 1; k < 3 && hit; k++) { hit = 0; p = past(circle, circle_n, p, goal, wide, k ? 0 : step, &hit); }      // again: out of one it may be in the next
    led = 0;
    return p;
}
/// The same for bosses and birds, with the trees of the map itself. Not for something under the ground.
V3 forest_around(V3 p, V3 goal, float wide, float step)
{
    if ((up != 2 && !camp_up && !utgard_up) || p.y < -5) return p;
    if (utgard_up == 2) wide = fminf(wide, 5);
    V3 far = goal;
    if (utgard_up == 2 && step > 0) goal = ut_through(&p, goal, wide, step, 0);
    led = utgard_up != 2 && step > 0 && wide >= 3 && lane((uintptr_t)(wide * 10), p, &goal, wide);
    if (led) p = instead(p, far, goal, step);
    for (int k = 0, hit = 1; k < 4 && hit; k++) { hit = 0; p = past(circle, circle_n, p, goal, wide, k ? 0 : step, &hit); p = past(solid, solid_n, p, goal, wide, k ? 0 : step, &hit); }
    led = 0;
    return p;
}
V3 forest_clear(V3 p, float wide) { return forest_around(p, p, wide, 0); }
int forest_touch(V3 p, float wide) { V3 q = forest_clear(p, wide); return q.x != p.x || q.z != p.z; }
void *forest_house_material(void) { return il2_held(mats[2]); }

/// They walk around in their own part of the forest, all the time, wherever the players are.
static void guides(float dt)
{
    for (int i = 0; i < guide_n; i++) {
        void *tr = il2_held(guide[i].tr);
        if (!il2_alive(tr)) continue;
        V3 to = walk_at(guide[i].goal), d = vsub(to, guide[i].at);
        if (vlen(d) < 8) { guide[i].goal = place_around(guide[i].home, 190); continue; }
        guide[i].at = around(vadd(guide[i].at, vmul(vunit(d), 2.6f * dt)), to, 4, 2.6f * dt, 0);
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
    void *a = il2_held(counter[0]), *b = il2_held(counter[1]);
    if (il2_alive(a)) il2_set(a, f_max, &max_was[0]);
    if (il2_alive(b)) il2_set(b, f_max1, &max_was[1]);
    forget(&counter[0]); forget(&counter[1]);
}
static void count_tick(void)
{
    if (titans_held()) return;                               // a boss: no new titans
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
        if (k && !in_room && m_more1 && f_now1) {            // alone the game only makes a new one after a kill: keep it going
            void *t[4];
            if (il2_int(o, f_now1) < want && game_titans(t, 4)) il2_call(m_more1, o, 0);
        }
    }
}

/// They walk the way the game made them. Only the new trunks and houses are solid for them.
static void lead_titans(void)
{
    void *t[60];
    if (walk_on()) return;                                  // then they walk on ground that knows all of it
    int n = m_agent_at && m_agent_put && m_agent_goal ? game_titans(t, 60) : 0;
    for (int i = 0; i < n; i++) {
        void *f = il2_field(il2_class_of(t[i]), "agent"), *agent = f ? il2_ref(t[i], f) : 0, *on = il2_alive(agent) ? il2_call(m_agent_on, agent, 0) : 0;
        if (!on || !UNBOX(on, unsigned char)) continue;
        void *p = il2_call(m_agent_at, agent, 0);
        if (!p) continue;
        V3 at = UNBOX(p, V3);
        void *g = il2_call(m_agent_goal, agent, 0);
        V3 goal = g ? UNBOX(g, V3) : at, to = around(at, goal, mountain_is(t[i]) ? 7 : 1.6f, .3f, (uintptr_t)t[i]);
        if (to.x != at.x || to.z != at.z) { void *a[] = { &to }; il2_call(m_agent_put, agent, a); }
    }
}

#include "camp.inc"
#include "utgard.inc"
#include "town.inc"
#include "townmap.inc"
#include "cave.inc"
#include "walk.inc"

/// Which pictures the map needs that you are on. In the menu: those of the maps that you have switched on.
static void maps_ahead(void)
{
    static char at[60];
    static double next;
    static int was = -1;
    if (now_s() < next) return;
    next = now_s() + .5;
    ahead_runs();
    const char *map = map_name();
    int shig = strstr(map, "Shiganshina") != 0, cave = strstr(map, "CrystalCaves") != 0, camp_ = camp_map(), ut = utgard_map(), wood = forest_map(), none = !(shig || cave || camp_ || ut || wood);
    int want = tm_wants() | town_looks() << 2 | (forest_wanted() || forest_looks()) << 3 | (camp_wanted() || camp_looks()) << 4 | utgard_wanted() << 5 | utgard_looks() << 7 | cave_looks() << 8 | cave_deep() << 9 | cave_ember() << 10 | cave_blue() << 11;
    if (!strcmp(at, map) && want == was) return;
    snprintf(at, sizeof at, "%s", map);
    was = want;
    ahead_tag++;
    if (shig || none) {
        if (tm_wants() == 2) { town_ahead("old_sheet"); town_ahead("old_grass"); town_ahead("old_dirt"); }
        else if (town_looks() || tm_wants() == 1) {
            if (tm_wants() == 1) town_ahead("town_sheet");
            for (int i = 0; i < TOWN_SWAPS; i++) for (int k = 0; k < town_swaps[i].kinds; k++) { char s[16]; snprintf(s, sizeof s, "%s%d", town_swaps[i].pic, k); town_ahead(s); }
            for (int i = 0; i < TOWN_GROUND; i++) town_ahead(town_ground[i].pic);
            town_ahead("wall");
        }
    }
    if ((wood || none) && (forest_wanted() || forest_looks())) for (int i = 0; i < OWN; i++) forest_picture_ahead(i);
    if ((camp_ || none) && (camp_wanted() || camp_looks())) { static const int p[] = { 0, 1, 5, 2, 4 }; for (int i = 0; i < 5; i++) forest_picture_ahead(p[i]); }
    if ((ut || none) && (utgard_wanted() || utgard_looks())) { forest_picture_ahead(0); forest_picture_ahead(1); forest_picture_ahead(4); for (int i = 0; i < UT_PICTURES; i++) ut_ahead(i); }
    if ((cave || none) && cave_pak && (cave_looks() || cave_deep() || cave_ember() || cave_blue())) { int bl = cave_blue() && !cv_which(); for (int i = 0; i < CV_MATS; i++) town_ahead(bl && i == CV_GEM ? "cave_blue" : cv_pics[i]); if (none) { if (!cv_src) cv_src = cave_ember() ? cave3_pak : cave_deep() ? deep_pak : bl ? cave4_pak : cave_pak; cv_ready(); } }
    else if ((cave || none) && cave_looks()) {
        for (int i = 0; i < CAVE_SWAPS; i++) town_ahead(cave_swaps[i].pic);
        town_ahead("cave_crystal"); town_ahead("cave_glow");
        int32_t raw;
        memcpy(&raw, crystals_pak, 4);
        if (cave) ahead_ask(crystals_pak + 4, 1 << 24, raw);
    }
    ahead_sweep();
}

/// Doggo Maps is here: at the start of the game, or it has just been fetched.
void forest_files(void)
{
    forest_pak = maps_file("forest.pak"); foresttex_bin = maps_file("foresttex.bin"); camp_pak = maps_file("camp.pak"); camp_shade = maps_file("campshade.bin");
    utgard_pak = maps_file("utgard.pak"); utgardtex_bin = maps_file("utgardtex.bin"); utgard_shade = maps_file("utgardshade.bin");
    towntex_bin = maps_file("towntex.bin"); townwall_pak = maps_file("townwall.pak"); crystals_pak = maps_file("crystals.pak"); townmap_pak = maps_file("townmap.pak"); oldmap_pak = maps_file("old_map.pak"); cave_pak = maps_file("cave.pak"); cave3_pak = maps_file("cave3.pak"); cave4_pak = maps_file("cave4.pak"); deep_pak = maps_file("deep.pak"); ways_pak = maps_file("ways.pak");
}

void forest_tick(float dt)
{
    if (!started) { if (!game_player()) return; init(); }
    maps_tick();
    static int read_;
    if (maps_in() && !read_) { read_ = 1; read_file(); }       // it can come while the game runs
    if (maps_in()) { maps_ahead(); camp_tick(); utgard_tick(); town_map_tick(); cave_tick(); town_tick(); walk_tick(dt); }
    sky_tick(dt);                                            // on whichever map stands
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
    if (am_host || !in_room) {
        if (!old_follow && game_player()) titans_far(game_player());      // also when the host has left and now it is me
        guides(dt);
        if (now_s() >= next_count) { next_count = now_s() + 4; count_tick(); }
        if (now_s() >= next_push) { next_push = now_s() + .08; lead_titans(); }
    }
}

int forest_unpack(const unsigned char *from, int most, unsigned char *to, int bytes) { return unpack(from, most, to, bytes); }      // raw deflate, for others too

/// For the arenas: the material that knows the light on the corners, and whether this game has it.
void *forest_corner(void *picture, float r, float g, float b) { return corner_material(picture, r, g, b, 0); }
int   forest_lit(void) { return shaded(); }
void  forest_only_once(void *mesh) { only_once(mesh); }
