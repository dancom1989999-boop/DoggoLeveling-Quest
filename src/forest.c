#include "forest.h"
#include "beasts.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "vec.h"
#include "world.h"
#include <stdlib.h>
#include <string.h>

#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.balign 4\n.previous\n"); extern const unsigned char name[]
DATA(forest_pak, "forest.pak");
DATA(foresttex_bin, "foresttex.bin");

// ---- what is in the file: tools/forest.py wrote it ----
#define MODELS 9
#define TYPES 8
#define HIGHS 6
enum { E_HOUSE, E_REFILL, E_TREE, E_GROVE, KINDS };
typedef struct { V3 p; signed char n[4]; unsigned short u[2]; } Corner;
typedef struct { const char *name; const Corner *v; const unsigned short *t; const float *box; int vn, tn, bn; uint32_t mesh; } Shape;
typedef struct { unsigned char kind, what, state; short cell; V3 at; float yaw; uint32_t go; int boxes; } Ent;      // state: 0 not there, 1 being built, 2 there
typedef struct { int x, z, trees; uint32_t go, mesh; char shown, failed; } Cell;
#define CELL 160.f
#define CELLS 200
static Shape shape[MODELS];
static int refill_shape;
static Ent *ents;
static int ent_n, circle_n, walk_n, cell_n;
static const float *circle, *walk, *trunk;                  // x, z, how wide; x, z; for 8 kinds at 6 heights: height, x, z, how thick
static Cell cells[CELLS];

static void read_file(void)
{
    const unsigned char *p = forest_pak + 4;
    int32_t h[3], n;
    memcpy(&n, p, 4); p += 4;
    for (int i = 0; i < n && i < MODELS; i++) {
        memcpy(h, p + 12, 12);
        shape[i] = (Shape){ (const char *)p, (const Corner *)(p + 24), (const unsigned short *)(p + 24 + h[0] * 20), 0, h[0], h[1], h[2], 0 };
        p += 24 + h[0] * 20 + (h[1] * 2 + 3) / 4 * 4;
        shape[i].box = (const float *)p;
        p += h[2] * 40;
        if (!strncmp(shape[i].name, "refill", 12)) refill_shape = i;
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
    for (int i = 0; i < groves; i++) { const float *f = (const float *)(d + 4 + i * 12); ents[ent_n++] = (Ent){ E_GROVE, 0, 0, -1, { f[0], 0, f[1] }, f[2], 0, 0 }; }
    for (int i = 0; i < trees; i++) {
        const float *f = (const float *)(c + 4 + i * 16);
        int x = (int)floorf(f[1] / CELL), z = (int)floorf(f[2] / CELL), k = 0;
        while (k < cell_n && (cells[k].x != x || cells[k].z != z)) k++;
        if (k == cell_n) { if (cell_n == CELLS) k = -1; else cells[cell_n++] = (Cell){ x, z, 0, 0, 0, 0, 0 }; }
        if (k >= 0) cells[k].trees++;
        ents[ent_n++] = (Ent){ E_TREE, *(const int32_t *)f, 0, k, { f[1], 0, f[2] }, f[3], 0, 0 };
    }
    memcpy(&circle_n, p, 4); circle = (const float *)(p + 4); p += 4 + circle_n * 12;
    memcpy(&walk_n, p, 4); walk = (const float *)(p + 4); p += 4 + walk_n * 8;
    trunk = (const float *)p;
}

// ---- the game's own things ----
static void *m_find, *m_go, *m_active, *m_rend_on, *m_get, *m_mat, *m_tex, *m_clone, *m_mesh, *m_col_mesh, *m_child, *m_children, *m_scale, *m_turn, *m_agent_on, *m_agent_at, *m_agent_put, *m_agent_goal;
static void *t_rend, *t_filter, *t_meshcol, *t_box, *t_barrier, *f_follow, *f_scene, *f_respawning, *k_transform;
static int started, up, tried;                              // up: the forest stands
static double next_try, busy_until;
static char where[60];
static const char *why = "";
static uint32_t tex[3], mats[3];                             // bark, leaves, houses
static uint32_t bark[TYPES], bark_mesh[TYPES], leaf_mesh[TYPES], leaf_mat, grove_go, refill_go;
typedef struct { uint32_t mat, old; } Swap;
static Swap swaps[10];
static int swap_n;
typedef struct { uint32_t tr; V3 was; } Stretch;
static Stretch stretch[8];
static int stretch_n;
static uint32_t cabin, refill_looks[12];
static int refill_look_n;
#define GUIDES 12
static struct { uint32_t tr; V3 at; int goal; } guide[GUIDES];
static uint32_t old_follow, player_was;
static double next_push;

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
void forest_switch(void)
{
    if (in_room && !am_host) { note("Only the host can switch the Better Titan Forest"); return; }
    int on = !forest_wanted();
    pr_put("set_forest", on);
    if (in_room) { room_put("dgForest", net_int(on), 0, 0); room_says = on; }
    next_try = 0; tried = 0;
    note(on ? forest_map() ? "Better Titan Forest: ON" : "Better Titan Forest: ON. Go to the Titan Forest map to see it" : "Better Titan Forest: off");
}
const char *forest_status(void) { return !forest_wanted() ? "Off" : up ? "ON" : *why ? why : "ON, on the Titan Forest map"; }

// ---- the pictures ----
static void pictures(void)
{
    const unsigned char *p = foresttex_bin;
    for (int i = 0; i < 3; i++) {
        int32_t h[4];
        memcpy(h, p, 16);
        if (!il2_alive(il2_held(tex[i]))) {
            int w = h[0], bytes = h[3]; const unsigned char *d = p + 16;
            if (quality() <= 1) { bytes -= h[2] == 47 ? w * w : w * w / 2; d += h[3] - bytes; w /= 2; }      // the two lowest levels: half as fine
            void *t = texture_small(d, bytes, w, w, h[2]);
            forget(&tex[i]); tex[i] = t ? il2_hold(t) : 0;
        }
        p += 16 + h[3];
    }
}
static void swap(const char *path, void *old, int to)        // the game's own material gets the better picture
{
    void *m = mat_on(find(path));
    if (!m || !old || tex_on(m) != old || !il2_alive(il2_held(tex[to])) || swap_n == 10) return;
    swaps[swap_n++] = (Swap){ il2_hold(m), il2_hold(old) };
    material_picture_only(m, il2_held(tex[to]));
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

static void titans_far(void *pm)                             // the host's titans begin at these places and walk towards them
{
    void *now = il2_ref(pm, f_follow);
    int n = il2_count(now);
    if (!n || n > 40) return;
    void *all = il2_array(k_transform, n * 2 + GUIDES);
    if (!all) return;
    uint32_t keep_all = il2_hold(all);
    old_follow = il2_hold(now);
    for (int i = 0; i < n * 2; i++) il2_items(all)[i] = il2_items(now)[i % n];
    for (int i = 0; i < GUIDES; i++) {
        int w = i * walk_n / GUIDES;
        guide[i].at = (V3){ walk[w * 2], 0, walk[w * 2 + 1] };
        guide[i].goal = (w + 1) % walk_n;
        void *tr = go_transform(thing("DoggoLeveling_Path", 0, guide[i].at, 0, 0));
        guide[i].tr = tr ? il2_hold(tr) : 0;
        il2_items(all)[n * 2 + i] = tr ? tr : il2_items(now)[i % n];
    }
    il2_set(pm, f_follow, all);
    il2_drop(keep_all);
}

static void built(Ent *e);
static int build(void)
{
    static const char *const types[TYPES] = { "ThickTree1", "ThickTree2", "ThickTree3", "ThickTree4", "SkinnyTree1", "SkinnyTree2", "SkinnyTree3", "SkinnyTree4" };
    void *pm = game_player(), *scene = pm ? il2_ref(pm, f_scene) : 0;
    if (!il2_alive(scene) || !ents) return 0;
    char s[90];
    int trees = 0;
    pictures();
    for (int i = 0; i < 3; i++) if (!il2_alive(il2_held(tex[i]))) { why = "Its pictures could not be made on this device"; return -1; }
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
    void *h = material_like(plain);
    if (h) { material_picture_only(h, il2_held(tex[2])); mats[2] = il2_hold(h); }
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
    for (int i = 0; i < ent_n; i++) { ents[i].state = 0; ents[i].go = 0; ents[i].boxes = 0; }
    up = 1;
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
    if (am_host || !in_room) titans_far(pm);
    why = "";
    say("the better Titan Forest stands: %d things, %d circles", ent_n, circle_n);
    tell("Better Titan Forest: the forest goes on behind the old edge");
    return 1;
}

static void lose(Ent *e) { gone(&e->go); e->state = 0; e->boxes = 0; }

static void clear(int same_level)
{
    for (int i = 0; i < swap_n; i++) { void *m = il2_held(swaps[i].mat), *t = il2_held(swaps[i].old); if (il2_alive(m) && il2_alive(t)) material_picture_only(m, t); il2_drop(swaps[i].mat); il2_drop(swaps[i].old); }
    swap_n = 0;
    if (same_level) {
        for (int i = 0; i < stretch_n; i++) { void *t = il2_held(stretch[i].tr); if (il2_alive(t)) game_scale(t, stretch[i].was); }      // whoever stands outside is sent back by the game itself
        go_show(il2_held(cabin), 1);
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
    for (int i = 0; i < MODELS; i++) gone(&shape[i].mesh);
    // titans that still walk towards them keep them: they stay where they are until the level ends
    for (int i = 0; i < GUIDES; i++) forget(&guide[i].tr);
    for (int i = 0; i < TYPES; i++) { forget(&bark[i]); forget(&bark_mesh[i]); forget(&leaf_mesh[i]); }
    forget(&mats[0]); gone(&mats[2]);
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
    m = 0;
    if (v && n && uv && t) {
        for (int i = 0; i < s->vn; i++) { const Corner *c = &s->v[i]; v[i] = c->p; n[i] = (V3){ c->n[0] / 127.f, c->n[1] / 127.f, c->n[2] / 127.f }; uv[i * 2] = c->u[0] / 65535.f; uv[i * 2 + 1] = c->u[1] / 65535.f; }
        for (int i = 0; i < s->tn; i++) t[i] = s->t[i];
        m = mesh_raw(v, n, uv, s->vn, t, s->tn);
    }
    free(v); free(n); free(uv); free(t);
    forget(&s->mesh); s->mesh = m ? il2_hold(m) : 0;
    return m;
}

static void built(Ent *e)
{
    static const Q4 straight = { 0, 0, 0, 1 };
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
        tr_turn(go_transform(o), qturn(0, e->yaw, 0));
        return;
    }
    void *tr = go_transform(il2_held(e->go));
    for (int k = 0; k < 10 && e->boxes < s->bn && tr; k++, e->boxes++) {
        const float *b = s->box + e->boxes * 10;
        void *c = thing("wall", tr, (V3){ b[0], b[1], b[2] }, 0, 0);
        if (!c) continue;
        tr_turn(go_transform(c), (Q4){ b[6], b[7], b[8], b[9] });
        game_scale(go_transform(c), (V3){ b[3] * 2, b[4] * 2, b[5] * 2 });
        game_add(c, t_box);
    }
    if (e->boxes >= s->bn || !tr) e->state = 2;
}

/// The trunks of one square of the forest, as plain as from far away, in one shape.
static void far_trunks(int c)
{
    enum { SIDES = 8 };
    int n = cells[c].trees, vn = n * HIGHS * (SIDES + 1), tn = n * (HIGHS - 1) * SIDES * 6, a = 0, b = 0;
    V3 mid = { (cells[c].x + .5f) * CELL, 0, (cells[c].z + .5f) * CELL }, *v = malloc(vn * sizeof *v), *nr = malloc(vn * sizeof *nr);
    float *uv = malloc(vn * 2 * sizeof *uv);
    int *t = malloc(tn * sizeof *t);
    cells[c].failed = 1;
    if (v && nr && uv && t) {
        for (int i = 0; i < ent_n; i++) {
            Ent *e = &ents[i];
            if (e->kind != E_TREE || e->cell != c || a >= vn) continue;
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

static float reach(int kind) { static const float r[KINDS] = { 420, 190, 230, 210 }; float f = quality() <= 0 ? .75f : quality() == 1 ? .85f : quality() <= Q_GOOD ? 1 : quality() == 4 ? 1.2f : 1.45f; return r[kind] * f; }

static void stream(V3 me)
{
    static unsigned char here[CELLS];
    memset(here, 0, sizeof here);
    Ent *best = 0;
    float near = 1e9f;
    int lost = 0;
    for (int i = 0; i < ent_n; i++) {
        Ent *e = &ents[i];
        float dx = e->at.x - me.x, dz = e->at.z - me.z, d = sqrtf(dx * dx + dz * dz), r = reach(e->kind);
        if (e->state == 2) { if (d > r + 60 && lost < 2 && i) { lose(e); lost++; } }
        else if (d < r && d / r < near) { near = d / r; best = e; }
        if (e->kind == E_TREE && e->cell >= 0 && e->state == 2 && e->go) here[e->cell]++;
    }
    if (best) built(best);
    int made = 0;
    for (int i = 0; i < cell_n; i++) {
        Cell *c = &cells[i];
        float dx = (c->x + .5f) * CELL - me.x, dz = (c->z + .5f) * CELL - me.z, d = sqrtf(dx * dx + dz * dz);
        int want = d < (quality() <= 1 ? 520 : 680) && here[i] < c->trees;
        if (want && !c->go && !c->failed && !made) { far_trunks(i); made = 1; }
        if (c->go && want != c->shown) { c->shown = want; go_show(il2_held(c->go), want); }
    }
}

// ---- titans ----
/// The new trunks and houses are not on the map that titans find their way with: they are led around them here.
static V3 around(V3 p, V3 goal, float wide, float step)
{
    for (int i = 0; i < circle_n; i++) {
        const float *c = circle + i * 3;
        float dx = p.x - c[0], dz = p.z - c[1], r = c[2] + wide, d2 = dx * dx + dz * dz;
        if (d2 >= r * r) continue;
        float d = sqrtf(d2), a = d > .01f ? atan2f(dz, dx) : 0, side = (goal.x - c[0]) * dz - (goal.z - c[1]) * dx;     // on which side the way is shorter
        a += (side > 0 ? -1 : 1) * step / r;
        p.x = c[0] + cosf(a) * r; p.z = c[1] + sinf(a) * r;
    }
    return p;
}

static void guides(float dt)
{
    for (int i = 0; i < GUIDES; i++) {
        void *tr = il2_held(guide[i].tr);
        if (!il2_alive(tr)) continue;
        V3 to = { walk[guide[i].goal * 2], 0, walk[guide[i].goal * 2 + 1] }, d = vsub(to, guide[i].at);
        if (vlen(d) < 8) {                                   // the next place: rather one near somebody who is out here
            float best = 1e9f;
            int from = guide[i].goal;
            for (int k = 0; k < 4; k++) {
                int w = rand() % walk_n;
                float near = 500;
                for (int j = 0; j < people_n; j++) if (people[j].seen) near = fminf(near, hypotf(people[j].head.x - walk[w * 2], people[j].head.z - walk[w * 2 + 1]));
                if (w != from && near < best) { best = near; guide[i].goal = w; }
            }
            continue;
        }
        guide[i].at = around(vadd(guide[i].at, vmul(vunit(d), 2.6f * dt)), to, 4, 2.6f * dt);
        game_place(tr, guide[i].at, (Q4){ 0, 0, 0, 1 });
    }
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
        V3 to = around(at, g ? UNBOX(g, V3) : at, 1.5f, .3f);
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
    int want = forest_map() && forest_wanted();
    if (up && !want) { clear(1); tried = 0; tell("The Better Titan Forest is off"); return; }
    if (!up) {
        if (!want || now_s() < next_try || tried > 5) return;
        next_try = now_s() + 1.5;
        V3 at;
        if (!my_place(&at)) return;
        int r = build();
        if (r <= 0) { if (r < 0) tried++; clear(1); if (tried > 5) tell("Better Titan Forest: %s", why); }
        return;
    }
    if (busy_until && now_s() > busy_until) free_barrier();
    V3 me;
    if (my_place(&me)) stream(me);
    if (am_host || !in_room) {
        if (!old_follow && game_player()) titans_far(game_player());      // the host has left and now it is me
        guides(dt);
        if (now_s() >= next_push) { next_push = now_s() + .08; lead_titans(); }
    }
}
