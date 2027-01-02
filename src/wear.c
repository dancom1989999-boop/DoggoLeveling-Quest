#include "forest.h"
#include "wear.h"
#include "cloak.h"
#include "game.h"
#include "models.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const Wear wears[] = {
#include "wear.inc"
};
const int wear_count = sizeof wears / sizeof *wears;

static void *k_mat, *t_mesh, *t_net, *t_own, *m_all, *m_get, *m_set, *m_view, *m_owner, *m_active;
static void *f_left, *f_right, *f_mats, *f_nleft, *f_nright, *f_nmats, *f_cloak, *f_cmesh, *f_cloaks, *f_ocloak, *f_omesh, *f_ocloaks, *f_spare[8];
static uint32_t made[sizeof wears / sizeof *wears];
static struct { uint32_t rend, old, filter, shape; int look; } on[200];     // what I changed, and how it looked before
static struct { uint32_t cloak; int look; } hidden[24];
static double next;
#define SHAPED 24                                            // how many blades have a shape of their own: blades.bin, in the order of the shop
static uint32_t shapes[SHAPED][4];
static void *t_filter, *m_comp, *m_fget, *m_fset, *m_box;
#ifndef SRC
#define SRC "."
#endif
__asm__(".section .rodata\n.balign 4\n.global blades_bin\n.hidden blades_bin\nblades_bin:\n.incbin \"" SRC "/blades.bin\"\n.balign 4\n.previous\n"); extern const unsigned char blades_bin[];

void wear_init(void)
{
    cloak_init();
    void *cos = il2_class("", "Cosmetics"), *net = il2_class("", "NetworkCosmetics"), *own = il2_class("", "Blades"), *rend = il2_class("UnityEngine", "Renderer"), *go = il2_class("UnityEngine", "GameObject");
    static const char *const spare[] = { "bladeL1", "bladeL2", "bladeL3", "bladeL4", "bladeR1", "bladeR2", "bladeR3", "bladeR4" };
    k_mat = il2_class("UnityEngine", "Material");
    void *mf = il2_class("UnityEngine", "MeshFilter");
    t_filter = il2_held(il2_hold(il2_type(mf)));
    m_comp = il2_method(il2_class("UnityEngine", "Component"), "GetComponent", 1, "Type");
    m_fget = il2_method(mf, "get_sharedMesh", 0, 0); m_fset = il2_method(mf, "set_sharedMesh", 1, 0);
    m_box = il2_method(il2_class("UnityEngine", "Mesh"), "get_bounds", 0, 0);
    t_mesh = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    t_net = il2_held(il2_hold(il2_type(net)));
    t_own = il2_held(il2_hold(il2_type(own)));
    m_all = il2_method(go, "GetComponentsInChildren", 2, "Type");
    m_active = il2_method(go, "get_activeSelf", 0, 0);
    m_get = il2_method(rend, "get_sharedMaterials", 0, 0);
    m_set = il2_method(rend, "set_sharedMaterials", 1, 0);
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0);
    m_owner = il2_method(il2_class("Photon.Pun", "PhotonView"), "get_OwnerActorNr", 0, 0);
    f_left = il2_field(cos, "leftBlade"); f_right = il2_field(cos, "rightBlade"); f_mats = il2_field(cos, "handleMat");
    f_nleft = il2_field(net, "leftBlade"); f_nright = il2_field(net, "rightBlade"); f_nmats = il2_field(net, "handleMat");
    f_cloak = il2_field(net, "cloak"); f_cmesh = il2_field(net, "cloakMesh"); f_cloaks = il2_field(net, "cloaks");
    f_ocloak = il2_field(il2_class("", "Cosmetics"), "cloak"); f_omesh = il2_field(il2_class("", "Cosmetics"), "cloakMesh"); f_ocloaks = il2_field(il2_class("", "Cosmetics"), "cloaks");
    for (int i = 0; i < 8; i++) f_spare[i] = il2_field(own, spare[i]);
}

// ---- shop ----

const char *wear_key(int i) { static char k[40]; snprintf(k, sizeof k, "own_%s_%s", wears[i].cape ? "cape" : "blade", wears[i].id); return k; }
int wear_have(int i) { return pr_get(wear_key(i)) == 1; }
static const char *slot(int cape) { return cape ? "wear_cape" : "wear_blade"; }
static int nth(int cape, int k) { for (int i = 0; i < wear_count; i++) if (wears[i].cape == cape && !k--) return i; return -1; }      // numbers count for blades and capes apart
static int number(int i) { int n = 0; for (int k = 0; k <= i; k++) n += wears[k].cape == wears[i].cape; return n; }
static int worn(int cape) { int i = nth(cape, pr_get(slot(cape)) - 1); return pr_get(slot(cape)) > 0 && i >= 0 && wear_have(i) ? i : -1; }
int wear_shown(int i) { return wears[i].price > 0 || wear_have(i); }                                // rewards only when you have them
const char *wear_reward(const char *key) { for (int i = 0; i < wear_count; i++) if (!wears[i].price && !strcmp(wear_key(i), key)) return wears[i].name; return 0; }
int wear_worn(int i) { return worn(wears[i].cape) == i; }

void wear_soon(void) { next = 0; }
void wear_use(int i)
{
    next = 0;
    if (wear_worn(i)) { pr_put(slot(wears[i].cape), 0); note("Back to your own"); return; }
    if (!wear_have(i)) {
        if (wears[i].price <= 0 || !pr_spend(wears[i].price)) return;
        pr_put(wear_key(i), 1);
        sfx_me("buy", .6f);
        pr_check();
    }
    pr_put(slot(wears[i].cape), number(i));
    if (wears[i].cape) note("You wear the %s. Others with this mod see it on you", wears[i].name); else note("You now use: %s", wears[i].name);
}

// ---- putting it on ----

// The pictures of the capes: capes.bin, 1024 dots wide, made by tools/pack_bigcapes.py. They are unpacked, and painted for a shape of the cloak, beside the game; only the finished picture is handed over here.
__asm__(".section .rodata\n.balign 4\n.global capes_bin\n.hidden capes_bin\ncapes_bin:\n.incbin \"" SRC "/capes.bin\"\n.balign 4\n.previous\n"); extern const unsigned char capes_bin[];
#define BIG 1024
static struct { int look, shape, bytes, levels; volatile int state; unsigned char *px; double done; } big;      // state: 0 free, 1 at work, 2 ready, 3 it did not work
static void *big_work(void *none)
{
    (void)none;
    const unsigned char *p = capes_bin + 4;
    int many, h[2], n = BIG * BIG, all = 0;
    const Wear *w = &wears[big.look];
    memcpy(&many, capes_bin, 4);
    for (;; p += 8 + 768 + h[1]) { if (!many--) { big.state = 3; return 0; } memcpy(h, p, 8); if (h[0] == w->pic) break; }
    const unsigned char *pal = p + 8;
    unsigned char *k = malloc(n), a[256];
    for (int s = BIG; s; s /= 2) all += s * s * 4;
    unsigned char *px = malloc(all);
    float *to = big.shape >= 0 ? cloak_fit(big.shape, BIG, BIG) : 0;
    if (!k || !px || (big.shape >= 0 && !to) || !forest_unpack(pal + 768, h[1], k, n)) { free(k); free(px); free(to); big.state = 3; return 0; }
    for (int i = 0; i < 256; i++) { const unsigned char *c = pal + i * 3; a[i] = (unsigned char)(255 * w->glow * clamp01((fmaxf(c[0], fmaxf(c[1], c[2])) / 255.f - w->from) / fmaxf(.05f, 1 - w->from))); }
    for (int i = 0; i < n; i++) {
        unsigned char *o = px + i * 4;
        if (!to || to[i * 2] < 0) { memcpy(o, pal + k[i] * 3, 3); o[3] = a[k[i]]; continue; }
        float x = clampf(to[i * 2] * BIG - .5f, 0, BIG - 1.001f), y = clampf(to[i * 2 + 1] * BIG - .5f, 0, BIG - 1.001f);
        int ix = (int)x, iy = (int)y;
        const unsigned char *q = k + iy * BIG + ix;
        float fx = x - ix, fy = y - iy, f[4] = { (1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy };
        int m[4] = { q[0], q[1], q[BIG], q[BIG + 1] };
        for (int c = 0; c < 4; c++) { float s = .5f; for (int j = 0; j < 4; j++) s += f[j] * (c < 3 ? pal[m[j] * 3 + c] : a[m[j]]); o[c] = (unsigned char)s; }
    }
    free(k); free(to);
    unsigned char *from = px;                                // and all the smaller ones, for when he is far away
    big.levels = 1;
    for (int s = BIG / 2; s; s /= 2, big.levels++) {
        unsigned char *o = from + s * s * 16;
        for (int y = 0; y < s; y++) for (int x = 0; x < s; x++) for (int c = 0; c < 4; c++) { const unsigned char *q = from + (y * 2 * s * 2 + x * 2) * 4 + c; o[(y * s + x) * 4 + c] = (unsigned char)((q[0] + q[4] + q[s * 8] + q[s * 8 + 4] + 2) / 4); }
        from = o;
    }
    big.px = px; big.bytes = all;
    __sync_synchronize();
    big.state = 2;
    return 0;
}
/// The picture of a cape for a shape, -1: the cloak of the game. 0 = not yet: ask again.
static void *big_picture(int look, int shape)
{
    if (big.state == 3) { static int told; if (!told++) say("a cape could not be painted"); big.state = 0; return 0; }
    if (big.state == 2) {
        if (!big.done) big.done = now_s();
        int mine_ = big.look == look && big.shape == shape;
        void *t = mine_ ? texture_levels(big.px, big.bytes, BIG, BIG, 4, big.levels) : 0;
        if (mine_ || now_s() - big.done > 3) { free(big.px); big.px = 0; big.state = 0; }      // nobody wants it any more
        return t;
    }
    if (big.state) return 0;
    pthread_t p;
    big.look = look; big.shape = shape; big.done = 0; big.state = 1;
    if (pthread_create(&p, 0, big_work, 0)) big.state = 0; else pthread_detach(p);
    return 0;
}
static void *look_of(int i, void *from)
{
    void *m = il2_held(made[i]);
    if (il2_alive(m)) return m;
    il2_drop(made[i]);
    made[i] = 0;
    void *tex = wears[i].cape ? big_picture(i, -1) : glow_picture(wears[i].pic, wears[i].glow, wears[i].from);
    m = tex ? material_like(from) : 0;
    if (m) material_picture(m, tex, wears[i].cape ? 0 : tex, 1);
    made[i] = il2_hold(m);
    return m;
}

// a design painted for a shape of the cloak: made when somebody wears it, and gone a minute after nobody does
static struct { int look, shape; uint32_t mat, tex; double used; } fits[16];
static void fit_drop(int k) { void *m = il2_held(fits[k].mat), *t = il2_held(fits[k].tex); if (il2_alive(m)) game_destroy(m); if (il2_alive(t)) game_destroy(t); il2_drop(fits[k].mat); il2_drop(fits[k].tex); memset(&fits[k], 0, sizeof fits[k]); }
static void *fitted(int look, int shape)
{
    int k = -1;
    for (int i = 0; i < 16; i++) {
        if (fits[i].mat && fits[i].look == look && fits[i].shape == shape) { void *m = il2_held(fits[i].mat); if (il2_alive(m)) { fits[i].used = now_s(); return m; } fit_drop(i); }
        if (fits[i].mat && now_s() - fits[i].used > 60) fit_drop(i);
        if (!fits[i].mat) k = i;
    }
    if (k < 0) {                                             // full: what was not worn for the longest time goes
        int old = 0;
        for (int i = 1; i < 16; i++) if (fits[i].used < fits[old].used) old = i;
        if (now_s() - fits[old].used > 2.5) { fit_drop(old); k = old; }
    }
    void *like = il2_held(made[look]);
    if (k < 0 || !il2_alive(like)) return 0;        // one at a time: until then it wears the usual one
    void *tex = big_picture(look, shape), *m = tex ? material_like(like) : 0;
    if (!m) return 0;
    material_picture(m, tex, 0, 1);
    fits[k].look = look; fits[k].shape = shape; fits[k].mat = il2_hold(m); fits[k].tex = il2_hold(tex); fits[k].used = now_s();
    return m;
}

static int is_mine(void *mat) { for (int i = 0; i < wear_count; i++) if (made[i] && il2_held(made[i]) == mat) return 1; return 0; }

// ---- the shapes of the blades. Only what you see: the game works out every hit with its own boxes ----

static void *shape_of(int blade_, int kind)
{
    void *m = il2_held(shapes[blade_][kind]);
    if (il2_alive(m)) return m;
    il2_drop(shapes[blade_][kind]);
    shapes[blade_][kind] = 0;
    const unsigned char *p = blades_bin + 4;
    int h[2];
    for (int i = 0;; i++) { memcpy(h, p, 8); p += 8; if (i == blade_ * 4 + kind) break; p += h[0] * 9 + h[1] * 2; }
    V3 *v = malloc(h[0] * sizeof(V3) * 2), *n = v + h[0];
    float *uv = malloc(h[0] * 8);
    int *t = malloc(h[1] * sizeof(int));
    if (v && uv && t) {
        const unsigned char *no = p + h[0] * 6, *tr = no + h[0] * 3;
        for (int i = 0; i < h[0]; i++) {
            int16_t a[3];
            memcpy(a, p + i * 6, 6);
            v[i] = (V3){ a[0] * (10 / 32767.f), a[1] * (10 / 32767.f), a[2] * (10 / 32767.f) };
            n[i] = (V3){ (signed char)no[i * 3] / 127.f, (signed char)no[i * 3 + 1] / 127.f, (signed char)no[i * 3 + 2] / 127.f };
            uv[i * 2] = v[i].y / 12.934f * 4 + .5f;
            uv[i * 2 + 1] = (5.084f - v[i].z) / 12.934f * 2;      // the picture holds the pattern twice, up and down again
        }
        for (int i = 0; i < h[1]; i++) { uint16_t q; memcpy(&q, tr + i * 2, 2); t[i] = q; }
        m = mesh_raw(v, n, uv, h[0], t, h[1]);
    } else m = 0;
    free(v); free(uv); free(t);
    shapes[blade_][kind] = m ? il2_hold(m) : 0;
    return m;
}
static void shape_back(int k)
{
    void *f = il2_held(on[k].filter), *old = il2_held(on[k].shape), *a[] = { old };
    if (il2_alive(f) && il2_alive(old)) il2_call(m_fset, f, a);
    il2_drop(on[k].filter); il2_drop(on[k].shape);
    on[k].filter = on[k].shape = 0;
}
/// The game's blade is there whole, without its root, as a stub, and as the end that broke off: which one it is, its size says.
static void shape(int k, void *rend, int look)
{
    static const float ends[4][2] = { { -7.85f, 5.084f }, { -7.85f, 4.367f }, { .354f, 4.367f }, { -7.85f, 1.159f } };
    if (look < 0 || wears[look].cape || number(look) > SHAPED || !m_comp || !m_fget || !m_fset || !m_box) return;
    void *a[] = { t_filter }, *f = il2_call(m_comp, rend, a), *now = il2_alive(f) ? il2_call(m_fget, f, 0) : 0;
    if (!il2_alive(now)) return;
    int mine = 0, kind = -1;
    for (int i = 0; i < SHAPED && !mine; i++) for (int j = 0; j < 4; j++) if (shapes[i][j] && il2_held(shapes[i][j]) == now) mine = 1;
    if (!mine) { il2_drop(on[k].filter); il2_drop(on[k].shape); on[k].filter = il2_hold(f); on[k].shape = il2_hold(now); }      // the game's own; also when it just put another one there
    void *own = il2_held(on[k].shape), *b = il2_alive(own) ? il2_call(m_box, own, 0) : 0;
    if (!b) return;
    struct { V3 mid, half; } q = UNBOX(b, __typeof__(q));
    for (int i = 0; i < 4; i++) if (fabsf(q.mid.z - q.half.z - ends[i][0]) < .05f && fabsf(q.mid.z + q.half.z - ends[i][1]) < .05f) kind = i;
    void *want = kind < 0 ? own : shape_of(number(look) - 1, kind), *s[] = { want };
    if (want && want != now) il2_call(m_fset, f, s);
}

/// look -1: as it was.
static void dress(void *rend, int look, void *from)
{
    int k = -1, free_ = -1;
    if (!il2_alive(rend)) return;
    for (int i = 0; i < 200; i++) { if (!on[i].rend) { if (free_ < 0) free_ = i; } else if (il2_held(on[i].rend) == rend) { k = i; break; } }
    if (look < 0) {
        if (k < 0) return;
        void *old = il2_held(on[k].old), *a[] = { old };
        if (old) il2_call(m_set, rend, a);
        shape_back(k);
        il2_drop(on[k].rend); il2_drop(on[k].old);
        on[k].rend = on[k].old = 0;
        return;
    }
    void *mat = look_of(look, from), *now = mat ? il2_call(m_get, rend, 0) : 0;
    int n = il2_count(now);
    if (k >= 0 && mat) shape(k, rend, look);
    if (!n || il2_items(now)[0] == mat || (k < 0 && free_ < 0)) return;
    if (k < 0) { k = free_; on[k].rend = il2_hold(rend); on[k].old = 0; }
    if (!is_mine(il2_items(now)[0])) { il2_drop(on[k].old); on[k].old = il2_hold(now); }       // also when they just picked another one of the game's
    on[k].look = look;
    void *fresh = il2_array(k_mat, n), *a[] = { fresh };
    if (!fresh) return;
    for (int i = 0; i < n; i++) il2_items(fresh)[i] = mat;
    il2_call(m_set, rend, a);
    shape(k, rend, look);
}

static void blade(void *go, int look, void *mats)
{
    if (!il2_alive(go) || !m_all || il2_count(mats) < 2) return;
    int any = look >= 0;
    for (int i = 0; i < 200 && !any; i++) any = on[i].rend != 0;
    if (!any) return;                                        // nobody has any: nothing to look at
    unsigned char yes = 1;
    void *a[] = { t_mesh, &yes }, *arr = il2_call(m_all, go, a);
    for (int i = 0; i < il2_count(arr); i++) dress(il2_items(arr)[i], look, il2_items(mats)[1]);
}

static void cape(void *cloak, void *mesh, void *all, int look)
{
    void *from = 0;
    if (!il2_alive(mesh)) return;
    int k = -1, free_ = -1;
    for (int i = 0; i < 24; i++) { void *c = il2_held(hidden[i].cloak); if (c && !il2_alive(c)) { il2_drop(hidden[i].cloak); hidden[i].cloak = 0; } if (!hidden[i].cloak) free_ = i; else if (c == cloak) k = i; }
    if (look < 0) {
        dress(mesh, -1, 0);
        if (k >= 0) { go_show(cloak, 0); il2_drop(hidden[k].cloak); hidden[k].cloak = 0; }
        return;
    }
    for (int i = 0; i < il2_count(all) && !from; i++) if (il2_alive(il2_items(all)[i])) from = il2_items(all)[i];
    if (!from) return;
    void *is = il2_alive(cloak) ? il2_call(m_active, cloak, 0) : 0;
    if (is && !UNBOX(is, unsigned char)) { if (k < 0 && free_ >= 0) hidden[free_].cloak = il2_hold(cloak); go_show(cloak, 1); }      // someone without a cape
    dress(mesh, look, from);
}

void wear_tick(void)
{
    if (now_s() < next) return;
    next = now_s() + 1;
    for (int i = 0; i < 200; i++) if (on[i].rend && !il2_alive(il2_held(on[i].rend))) { il2_drop(on[i].rend); il2_drop(on[i].old); il2_drop(on[i].filter); il2_drop(on[i].shape); memset(&on[i], 0, sizeof on[i]); }
    cloak_tick();
    int b = worn(0), c = worn(1);
    void *rig = cosmetics(), *mats = il2_ref(rig, f_mats);
    if (mats) {
        blade(il2_ref(rig, f_left), b, mats);
        blade(il2_ref(rig, f_right), b, mats);
        void *arr = b >= 0 ? all_of(t_own, 2) : 0, *own = il2_count(arr) ? il2_items(arr)[0] : 0;
        for (int i = 0; i < 8 && own; i++) blade(il2_ref(own, f_spare[i]), b, mats);                     // the spare ones at your hips
    }
    if (rig && f_omesh) {                                    // on me too, as my own mirror shows me: also alone, where nobody else has a cape to look at
        cape(il2_ref(rig, f_ocloak), il2_ref(rig, f_omesh), il2_ref(rig, f_ocloaks), c);
        cloak_dress(il2_ref(rig, f_ocloak), il2_ref(rig, f_omesh), cloak_worn(), cloak_worn() && c >= 0 ? fitted(c, cloak_worn() - 1) : 0);
    }
    if (!in_room) return;
    publish_int("dgBlade", b >= 0 ? number(b) : 0);
    publish_int("dgCape", c >= 0 ? number(c) : 0);
    publish_int("dgCloak", cloak_worn());
    void *arr = all_of(t_net, 2);
    for (int i = 0; i < il2_count(arr); i++) {
        void *nc = il2_items(arr)[i], *view = il2_alive(nc) ? il2_call(m_view, nc, 0) : 0, *who = il2_alive(view) ? il2_call(m_owner, view, 0) : 0;
        int k = who ? person_of(UNBOX(who, int32_t)) : -1;
        if (k < 0) continue;
        int tb = people[k].mine ? b : people[k].blade > 0 ? nth(0, people[k].blade - 1) : -1, tc = people[k].mine ? c : people[k].cape > 0 ? nth(1, people[k].cape - 1) : -1;
        void *m = il2_ref(nc, f_nmats);
        blade(il2_ref(nc, f_nleft), tb, m);
        blade(il2_ref(nc, f_nright), tb, m);
        cape(il2_ref(nc, f_cloak), il2_ref(nc, f_cmesh), il2_ref(nc, f_cloaks), tc);
        int shape_ = people[k].mine ? cloak_worn() : people[k].cloak;
        if (shape_ < 0 || shape_ > cloak_count) shape_ = 0;
        cloak_dress(il2_ref(nc, f_cloak), il2_ref(nc, f_cmesh), shape_, shape_ && tc >= 0 ? fitted(tc, shape_ - 1) : 0);
    }
}
