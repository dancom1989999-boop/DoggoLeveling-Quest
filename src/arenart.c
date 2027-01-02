// The looks of the arenas: see arenart.h. Another core unpacks them, and the game gets a few shapes in each frame, so nothing stops. Every room of the dungeon and every sport has
// a look of its own; the doors of the graveyard are extra pieces that go when they are opened. The sky belongs to the place, so the mist of the map goes while you are in it.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "arenart.h"
#include "arena.h"
#include "board.h"
#include "forest.h"
#include "game.h"
#include "models.h"
#include "progress.h"
#include "quality.h"
#include "rooms.h"
#include "dungeon.h"
#include "vec.h"
#include "world.h"
#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.balign 4\n.previous\n"); extern const unsigned char name[]
DATA(arenas_pak, "arenas.pak");
DATA(arenatex_bin, "arenatex.bin");
#define PICS 40
#define SHAPES 130
typedef struct { int32_t kind, room, at, bytes, raw; } Entry;
typedef struct { int pic, vn, tn; V3 *v; float *uv; unsigned char *c; int *t; } Shape;
typedef struct { const Entry *e; volatile int state; unsigned char *raw; Shape s[SHAPES]; int n, next; unsigned char *tex[PICS]; } Job;      // state: 0 nothing, 1 another core works on it, 2 ready, -1 broken
static Job job;
static uint32_t root, doors[4], meshes[SHAPES + 24], pics[PICS], mats[PICS], old_root, old_meshes[SHAPES + 24];
static int mesh_n, old_n, kind, room, theme, door_due, lit_can, fog_off, fog_was, dark;
static V3 place;
static float far_was;
static uint32_t far_cam;
static double far_next;

static const Entry *entry(int k, int r)
{
    int32_t n;
    memcpy(&n, arenas_pak + 4, 4);
    for (int i = 0; i < n; i++) { const Entry *e = (const Entry *)(arenas_pak + 8) + i; if (e->kind == k && e->room == r) return e; }
    return 0;
}
/// The dungeon has six rooms that come again and again, and the shop. Zombies: the doors are extra.
static int look_room(int k, int r) { return k == A_DUNGEON ? r >= SHOP_ROOM ? 7 : (r + 5) % 6 + 1 : k == A_HALL ? (r < 1 || r > 3 ? 1 : r) : 0; }
int arenart_can(int k, int r)
{
    if (!lit_can) lit_can = forest_lit() ? 1 : -1;
    return lit_can > 0 && quality() > 1 && entry(k, look_room(k, r)) != 0;
}
int arenart_up(void) { return root ? mesh_n : 0; }

static void leave(Job *j) { for (int i = 0; i < j->n; i++) { Shape *s = &j->s[i]; free(s->v); free(s->uv); free(s->c); free(s->t); } for (int i = 0; i < PICS; i++) free(j->tex[i]); free(j->raw); memset(j, 0, sizeof *j); }

// ---- on another core ----

static int shapes(Job *j)
{
    const unsigned char *p = j->raw, *q;
    int32_t n;
    memcpy(&n, p, 4);
    if (n < 1 || n > SHAPES) return 0;
    q = p + 4 + n * 52;
    for (int i = 0; i < n; i++) {
        int32_t h[3];
        float f[10];
        memcpy(h, p + 4 + i * 52, 12); memcpy(f, p + 16 + i * 52, 40);
        int vn = h[1], tn = h[2];
        if (h[0] < 0 || h[0] >= PICS || vn < 3 || vn > 65000 || tn < 3 || q + vn * 13 + tn * 2 > p + j->e->raw) return 0;
        Shape *s = &j->s[j->n++];
        *s = (Shape){ h[0], vn, tn, malloc(vn * sizeof(V3)), malloc(vn * 8), malloc(vn * 4), malloc(tn * sizeof(int)) };
        if (!s->v || !s->uv || !s->c || !s->t) return 0;
        const unsigned char *lo = q, *hi = q + vn * 5, *col = q + vn * 10;
        for (int a = 0; a < 5; a++) {
            unsigned x = 0;
            float from = a < 3 ? f[a] : f[3 + a], size = (a < 3 ? f[3 + a] : f[5 + a]) / 65535;
            for (int k = 0; k < vn; k++) { x = (x + (lo[a * vn + k] | hi[a * vn + k] << 8)) & 65535; float y = from + x * size; if (a == 0) s->v[k].x = y; else if (a == 1) s->v[k].y = y; else if (a == 2) s->v[k].z = y; else s->uv[k * 2 + a - 3] = y; }
        }
        for (int k = 0; k < vn; k++) { s->c[k * 4] = col[k]; s->c[k * 4 + 1] = col[vn + k]; s->c[k * 4 + 2] = col[vn * 2 + k]; s->c[k * 4 + 3] = 255; }
        q = col + vn * 3;
        for (int k = 0, top = 0; k < tn; k++) { int t = top - (q[k] | q[tn + k] << 8); if (t < 0 || t >= vn) return 0; s->t[k] = t; if (t == top) top++; }
        q += tn * 2;
    }
    return 1;
}
static volatile int need_pic[PICS];
static void *work(void *none)
{
    Job *j = &job;
    (void)none;
    j->raw = malloc(j->e->raw);
    int ok = j->raw && forest_unpack(arenas_pak + j->e->at, j->e->bytes, j->raw, j->e->raw) && shapes(j);
    free(j->raw); j->raw = 0;
    int32_t n, h[4];
    memcpy(&n, arenatex_bin, 4);
    for (int i = 0; ok && i < j->n; i++) {
        int p = j->s[i].pic;
        if (!need_pic[p] || j->tex[p] || p >= n) continue;
        memcpy(h, arenatex_bin + 4 + p * 16, 16);
        if ((j->tex[p] = malloc(h[3])) && !forest_unpack(arenatex_bin + h[1], h[2], j->tex[p], h[3])) { free(j->tex[p]); j->tex[p] = 0; }
    }
    __sync_synchronize();
    j->state = ok ? 2 : -1;
    return 0;
}
static void begin(const Entry *e)
{
    memset(&job, 0, sizeof job);
    for (int i = 0; i < PICS; i++) need_pic[i] = !il2_alive(il2_held(mats[i]));
    job.e = e; job.state = 1;
    pthread_t p;
    if (pthread_create(&p, 0, work, 0)) work(0); else pthread_detach(p);
}

// ---- on the game's own ----

static void unhold(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); if (*h) il2_drop(*h); *h = 0; }
static void old_gone(void) { unhold(&old_root); for (int i = 0; i < old_n; i++) unhold(&old_meshes[i]); old_n = 0; }
static void *paint(int p)
{
    void *m = il2_held(mats[p]);
    if (il2_alive(m)) return m;
    int32_t h[4];
    memcpy(h, arenatex_bin + 4 + p * 16, 16);
    if (!job.tex[p]) return 0;
    void *t = texture_small(job.tex[p], h[3], h[0], h[0], 45);            // ETC2
    if (!t) return 0;
    static const int fine[] = { 1, 1, 2, 4, 8, 12 };
    texture_slant(t, fine[quality()]);
    if (!(m = forest_corner(t, 1, 1, 1))) return 0;
    unhold(&pics[p]); unhold(&mats[p]);
    pics[p] = il2_hold(t); mats[p] = il2_hold(m);
    return m;
}
/// The deeper rooms of the dungeon have stone of another colour.
static void tints(void)
{
    static const float to[5][3] = { { 1, 1, 1 }, { .80f, 1.08f, .66f }, { .82f, 1.04f, 1.30f }, { 1.28f, .74f, .60f }, { 1.16f, .92f, .76f } };
    static const char stone[PICS] = { 1, 1, [6] = 1, [13] = 1, [18] = 1, [28] = 1 };           // wall, cobble, block, ashlar, rock, panel
    int t = theme < 0 || theme > 4 ? 0 : theme;
    for (int i = 0; i < PICS; i++) { void *m = il2_held(mats[i]); if (il2_alive(m)) { const float *c = to[stone[i] ? t : 0]; material_tint(m, c[0] * 2, c[1] * 2, c[2] * 2, 1); } }
}
static void *renderer_of(void *go) { static void *m, *t; if (!m) { m = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponent", 1, "Type"); t = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer")))); } void *a[] = { t }, *r = m && t ? il2_call(m, go, a) : 0; return il2_alive(r) ? r : 0; }
static int put_shape(Shape *s, void *on)
{
    void *m = paint(s->pic), *me = m && mesh_n < (int)(sizeof meshes / sizeof *meshes) ? mesh_raw(s->v, 0, s->uv, s->vn, s->t, s->tn) : 0;
    if (!me) return 0;
    static void *k, *set, *dark_;
    if (!set) { k = il2_class("UnityEngine", "Color32"); set = il2_method(il2_class("UnityEngine", "Mesh"), "set_colors32", 1, 0); dark_ = il2_method(il2_class("UnityEngine", "Renderer"), "set_shadowCastingMode", 1, 0); }
    void *all = k && set ? il2_array(k, s->vn) : 0;
    if (all) { memcpy(il2_items(all), s->c, s->vn * 4); void *a[] = { all }; il2_call(set, me, a); }
    meshes[mesh_n++] = il2_hold(me);
    forest_only_once(me);
    void *o = thing("look", on, (V3){ 0, 0, 0 }, me, m), *r = o ? renderer_of(o) : 0;
    int no = 0; void *b[] = { &no };
    if (r && dark_) il2_call(dark_, r, b);
    return 1;
}
static void fog(int off)
{
    static int (*get)(void);
    static void (*set)(int);
    static int asked;
    if (!asked) { asked = 1; get = (int (*)(void))il2_engine("UnityEngine.RenderSettings::get_fog"); set = (void (*)(int))il2_engine("UnityEngine.RenderSettings::set_fog"); }
    if (!get || !set) return;
    if (off) { if (!fog_off) fog_was = get() & 255; fog_off = 1; if (get() & 255) set(0); }
    else if (fog_off) { fog_off = 0; set(fog_was); }
}
/// The sky of the place is 230 m away.
static void see_far(int on)
{
    static void *main_, *get, *set;
    if (now_s() < far_next && on) return;
    far_next = now_s() + .5;
    if (!main_) { void *k = il2_class("UnityEngine", "Camera"); main_ = il2_method(k, "get_main", 0, 0); get = il2_method(k, "get_farClipPlane", 0, 0); set = il2_method(k, "set_farClipPlane", 1, 0); }
    if (!main_ || !get || !set) return;
    if (!on) { void *c = il2_held(far_cam); if (far_cam) { void *a[] = { &far_was }; if (il2_alive(c)) il2_call(set, c, a); il2_drop(far_cam); far_cam = 0; } return; }
    void *c = il2_call(main_, 0, 0), *v = il2_alive(c) ? il2_call(get, c, 0) : 0;
    if (!v || UNBOX(v, float) >= 400) return;
    if (far_cam && il2_held(far_cam) != c) { il2_drop(far_cam); far_cam = 0; }
    if (!far_cam) { far_cam = il2_hold(c); far_was = UNBOX(v, float); }
    float f = 400; void *a[] = { &f };
    il2_call(set, c, a);
}
static void door_look(void) { for (int i = 1; i < 4; i++) { void *o = il2_held(doors[i]); if (il2_alive(o)) go_show(o, !(dark >> (i - 1) & 1)); } }

void arenart_none(void)
{
    if (!root && !job.state && !old_root) return;
    if (job.state == 1) { while (job.state == 1) { struct timespec t = { 0, 2000000 }; nanosleep(&t, 0); } }
    leave(&job);
    for (int i = 0; i < 4; i++) { if (doors[i]) il2_drop(doors[i]); doors[i] = 0; }
    unhold(&root); for (int i = 0; i < mesh_n; i++) unhold(&meshes[i]);
    mesh_n = 0; kind = 0; door_due = 0;
    old_gone(); fog(0); see_far(0);
}
void arenart_want(int k, int r, V3 at, int th)
{
    int lr = look_room(k, r);
    if (k == A_ZOMBIES) dark = r;
    if (root && il2_alive(il2_held(root)) && k == kind && lr == room && vdist(at, place) < .01f) { theme = th; tints(); door_look(); return; }
    const Entry *e = entry(k, lr);
    if (!e) { arenart_none(); return; }
    if (job.state == 1) { while (job.state == 1) { struct timespec t = { 0, 2000000 }; nanosleep(&t, 0); } }
    leave(&job);
    old_gone();                                              // what stands stays until the new one is complete
    for (int i = 0; i < 4; i++) { if (doors[i]) il2_drop(doors[i]); doors[i] = 0; }
    old_root = root; memcpy(old_meshes, meshes, sizeof meshes); old_n = mesh_n;
    root = 0; mesh_n = 0;
    kind = k; room = lr; theme = th; place = at; door_due = k == A_ZOMBIES;
    void *go = thing("DoggoLeveling_ArenaLook", 0, at, 0, 0);
    if (!go) return;
    root = il2_hold(go);
    begin(e);
}
void arenart_tick(int in)
{
    if (!root) return;
    if (!il2_alive(il2_held(root))) { root = 0; arenart_none(); mesh_n = 0; return; }        // a new level
    fog(in);
    see_far(in);
    if (job.state == -1) { say("arena look %d/%d is broken", kind, room); leave(&job); old_gone(); door_due = 0; return; }
    if (job.state != 2) return;
    void *on = go_transform(il2_held(root));
    if (job.e->kind == A_ZOMBIES && job.e->room) {           // a door
        void *d = thing("door", on, (V3){ 0, 0, 0 }, 0, 0);
        if (d) { doors[job.e->room] = il2_hold(d); on = go_transform(d); }
    }
    double until = now_s() + .004;
    int did = 0;
    while (job.next < job.n && (did == 0 || now_s() < until || job.e->room)) { put_shape(&job.s[job.next++], on); did++; }
    if (job.next < job.n) return;
    int was = job.e->room, k = job.e->kind;
    leave(&job);
    if (k == A_ZOMBIES && was < 3) { const Entry *e = entry(k, was + 1); if (e) { begin(e); if (!was) { tints(); old_gone(); } return; } }
    tints(); door_look(); old_gone();
    say("arena look: %d shapes", mesh_n);
}

void *arenart_melt(void)
{
    static uint32_t mat, pic;
    void *m = il2_held(mat);
    if (il2_alive(m)) return m;
    if (!forest_lit()) return 0;
    int32_t h[4];
    memcpy(h, arenatex_bin + 4 + 30 * 16, 16);
    unsigned char *d = malloc(h[3]);
    void *t = d && forest_unpack(arenatex_bin + h[1], h[2], d, h[3]) ? texture_small(d, h[3], h[0], h[0], 45) : 0;
    free(d);
    if (!t || !(m = forest_corner(t, 1, 1, 1))) return 0;
    material_tint(m, 1.55f, .52f, .13f, 1);                  // there is no light on its corners, so they count as white
    if (pic) il2_drop(pic);
    if (mat) il2_drop(mat);
    pic = il2_hold(t); mat = il2_hold(m);
    return m;
}
