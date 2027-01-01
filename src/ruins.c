#include "ruins.h"
#include "rip.h"
#include "rod.h"
#include "beasts.h"
#include "frost.h"
#include "colossal.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <string.h>

#define MOST 1800
#define DOWN 400                                             // so many at once; then the oldest comes back. Rod Reiss may break the whole town
#define TOLD 240                                             // so many numbers in one message: three for each that is down
typedef struct { uint32_t go; V3 at, half; int kind; double back; int kept; } Thing;
static Thing things[MOST];
static int n_, last_kind = R_HOUSE;
static double looked, next;
static char where[60];

static const struct { const char *name; int kind; } names[] = {
    { "Bark", R_TREE }, { "SmallTreesBark", R_TREE }, { "MiddleGroundTrunks", R_TREE }, { "TallTreeTrunk", R_TREE }, { "House", R_HOUSE }, { "TitanDummy", R_OTHER },
    { "WoodPlatform", R_OTHER }, { "Tower", R_BIG }, { "Bridge", R_BIG }, { "Castle", R_BIG }, { "Barn", R_BIG } };

static void forget(void) { for (int i = 0; i < n_; i++) il2_drop(things[i].go); n_ = 0; }

/// Once for each level: what stands here.
static void look(void)
{
    static void *t_mesh, *m_find, *m_go, *m_name, *m_bounds, *m_parent, *m_kids;
    if (!m_find) {
        void *ob = il2_class("UnityEngine", "Object"), *co = il2_class("UnityEngine", "Component"), *cl = il2_class("UnityEngine", "Collider"), *tr = il2_class("UnityEngine", "Transform");
        t_mesh = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshCollider"))));
        m_find = il2_method(ob, "FindObjectsOfType", 1, "Type");
        m_name = il2_method(ob, "get_name", 0, 0);
        m_go = il2_method(co, "get_gameObject", 0, 0);
        m_bounds = il2_method(cl, "get_bounds", 0, 0);
        m_parent = il2_method(tr, "get_parent", 0, 0);
        m_kids = il2_method(tr, "get_childCount", 0, 0);
    }
    if (n_ && !strcmp(where, map_name()) && il2_alive(il2_held(things[0].go))) return;
    if (now_s() < looked) return;
    looked = now_s() + 5;
    forget();
    strncpy(where, map_name(), sizeof where - 1);
    void *a[] = { t_mesh }, *all = t_mesh && m_find ? il2_call(m_find, 0, a) : 0;
    uint32_t keep = all ? il2_hold(all) : 0;
    for (int i = 0; i < il2_count(all) && n_ < MOST; i++) {
        void *c = il2_items(all)[i], *go = il2_alive(c) ? il2_call(m_go, c, 0) : 0, *t = il2_alive(go) ? il2_call(m_name, go, 0) : 0;
        if (!il2_is(t, "String")) continue;
        char s[24];
        int len = UNBOX(t, int32_t), kind = 0;
        const uint16_t *u = (const uint16_t *)((char *)t + 2 * sizeof(void *) + 4);
        for (int k = 0; k < 23; k++) s[k] = k < len ? (char)u[k] : 0;
        s[23] = 0;
        for (unsigned k = 0; k < sizeof names / sizeof *names && !kind; k++) if (!strncmp(s, names[k].name, strlen(names[k].name))) kind = names[k].kind;
        if (!kind) continue;
        void *b = il2_call(m_bounds, c, 0);
        if (!b) continue;
        struct { V3 mid, half; } box = UNBOX(b, __typeof__(box));
        if (!vfine(box.mid) || !vfine(box.half) || box.half.y < 1) continue;
        if (kind != R_BIG && (box.half.x > 30 || box.half.z > 30)) kind = R_BIG;           // a whole row in one piece: not something to throw
        if (kind == R_TREE) {                                // with its leaves: they hang on the same parent
            void *up = il2_call(m_parent, game_transform(c), 0), *k = il2_alive(up) ? il2_call(m_kids, up, 0) : 0, *top = k && UNBOX(k, int32_t) <= 5 ? il2_call(m_go, up, 0) : 0;
            if (il2_alive(top)) go = top;
        }
        things[n_++] = (Thing){ il2_hold(go), box.mid, box.half, kind, 0, 0 };
    }
    il2_drop(keep);
    say("%d houses and trees the bosses can use on %s", n_, where);
}

static float edge(const Thing *t, V3 p) { return hypotf(fmaxf(fabsf(p.x - t->at.x) - t->half.x, 0), fmaxf(fabsf(p.z - t->at.z) - t->half.z, 0)); }
/// A tree is as wide as its trunk here, not its crown.
static float off(const Thing *t, V3 p) { return t->kind == R_TREE ? fmaxf(hypotf(p.x - t->at.x, p.z - t->at.z) - 3, 0) : edge(t, p); }

int ruins_near(V3 p, float far, int kinds, float least, Ruin *out)
{
    int best = -1;
    look();
    for (int i = 0; i < n_; i++) {
        Thing *t = &things[i];
        if (t->back > 0 || t->kept || !(t->kind & kinds) || t->half.y * 2 < least) continue;
        float d = off(t, p);
        if (d < far) { far = d; best = i; }
    }
    if (best < 0) return 0;
    *out = (Ruin){ things[best].at, things[best].half, things[best].kind };
    return 1;
}

int ruins_tallest(V3 p, float far, Ruin *out)
{
    int best = -1;
    look();
    for (int i = 0; i < n_; i++) {
        Thing *t = &things[i];
        if (t->back > 0 || t->kind == R_TREE || off(t, p) > far || t->half.y < 3.5f) continue;
        if (best < 0 || t->at.y + t->half.y > things[best].at.y + things[best].half.y) best = i;
    }
    if (best < 0) return 0;
    *out = (Ruin){ things[best].at, things[best].half, things[best].kind };
    return 1;
}

int ruins_trees(V3 p, float far, float least, V3 *feet, float *high, int most)
{
    int c = 0;
    look();
    for (int i = 0; i < n_ && c < most; i++) {
        Thing *t = &things[i];
        if (t->back > 0 || t->kind != R_TREE || t->half.y * 2 < least || off(t, p) > far) continue;
        feet[c] = (V3){ t->at.x, t->at.y - t->half.y, t->at.z };
        high[c++] = t->half.y * 2;
    }
    return c;
}

int ruins_last(void) { return last_kind; }
/// The homes of this map: how many stand, and how many there are.
void ruins_homes(int *left, int *all) { look(); *left = *all = 0; for (int i = 0; i < n_; i++) if (things[i].kind == R_HOUSE) { ++*all; if (things[i].back <= 0) ++*left; } }

static void fall(int i)
{
    Thing *t = &things[i];
    void *go = il2_held(t->go);
    if (t->back > 0 || t->kept || t->kind == R_BIG || !il2_alive(go)) return;
    int down = 0, old = -1;
    for (int k = 0; k < n_; k++) if (things[k].back > 0) { down++; if (old < 0 || things[k].back < things[old].back) old = k; }
    if (down >= (rod_here() && rip_map() ? MOST : DOWN) && old >= 0) things[old].back = now_s();
    go_show(go, 0);
    t->back = now_s() + (colossal_here() || (rod_here() && rip_map()) ? 100000 : 75);     // what he breaks stays broken while he is here. So do the homes of Shiganshina that Rod Reiss is after
    last_kind = t->kind;
    V3 low = { t->at.x, t->at.y - t->half.y + 2, t->at.z };
    float size = clampf(fmaxf(t->half.x, t->half.z), 2, 9);
    sfx("break", low, 1, 40, .5f);
    sfx("rumble", low, .8f, 40, 1.2f);
    for (int k = 0; k < 5; k++) beast_bit(M_BDUST, vadd(low, vmul(rball(), size)), (V3){ 0, 1.5f, 0 }, 1.6f, size * .7f, size, 0);
    for (int k = 0; k < 8; k++) beast_bit(t->kind == R_TREE ? k % 2 ? M_BLEAF : M_TRUNK : k % 3 ? M_BROCK : M_LUMP, vup(vadd(low, vmul(rball(), size * .6f)), 2), vup(vmul(rball(), 12), 8), 1.8f, k % 3 ? .9f : 1.3f, .1f, 1);
}

static int same(V3 p)                                        // which one stands exactly here
{
    int best = -1;
    float far = 3;
    for (int i = 0; i < n_; i++) if (vdist(things[i].at, p) < far) { far = vdist(things[i].at, p); best = i; }
    return best;
}

void ruins_keep(V3 at, int away)
{
    if (!away && !n_) return;
    look();
    int i = same(at);
    void *go = i >= 0 ? il2_held(things[i].go) : 0;
    if (!il2_alive(go) || things[i].kept == away) return;
    things[i].kept = away; things[i].back = 0;
    go_show(go, !away);
}

void *ruins_copy(V3 at, Ruin *out, V3 *place, Q4 *turn)
{
    static void *t_col, *t_rend, *m_get, *m_mesh, *m_mat, *m_rot, *m_scale;
    if (!m_get) {
        void *mc = il2_class("UnityEngine", "MeshCollider"), *tr = il2_class("UnityEngine", "Transform");
        t_col = il2_held(il2_hold(il2_type(mc)));
        t_rend = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
        m_mesh = il2_method(mc, "get_sharedMesh", 0, 0);
        m_mat = il2_method(il2_class("UnityEngine", "Renderer"), "get_sharedMaterial", 0, 0);
        m_rot = il2_method(tr, "get_rotation", 0, 0);
        m_scale = il2_method(tr, "get_lossyScale", 0, 0);
        m_get = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponent", 1, "Type");
    }
    look();
    int i = same(at);
    void *go = i >= 0 && things[i].kind == R_HOUSE ? il2_held(things[i].go) : 0;
    if (!il2_alive(go) || !m_get || !m_mesh || !m_mat || !m_rot || !m_scale || !t_col || !t_rend) return 0;
    void *a[] = { t_col }, *b[] = { t_rend }, *c = il2_call(m_get, go, a), *r = il2_call(m_get, go, b), *tr = go_transform(go);
    void *mesh = il2_alive(c) ? il2_call(m_mesh, c, 0) : 0, *mat = il2_alive(r) ? il2_call(m_mat, r, 0) : 0, *q = tr ? il2_call(m_rot, tr, 0) : 0, *s = tr ? il2_call(m_scale, tr, 0) : 0;
    if (!il2_alive(mesh) || !il2_alive(mat) || !q || !s) return 0;
    *out = (Ruin){ things[i].at, things[i].half, things[i].kind };
    *place = game_pos(tr); *turn = UNBOX(q, Q4);
    void *copy = thing("DoggoLeveling_ColossalHouse", 0, *place, mesh, mat), *ct = go_transform(copy);
    if (!ct) return 0;
    game_place(ct, *place, *turn); game_scale(ct, UNBOX(s, V3));
    return copy;
}

void ruins_smash(V3 p, float r, int most)
{
    float f[24];
    int n = 0;
    if (!am_host) return;
    look();
    for (int i = 0; i < n_ && n < most * 3 && n < 24; i++) {
        Thing *t = &things[i];
        if (t->back > 0 || t->kept || t->kind == R_BIG || off(t, p) > r || p.y > t->at.y + t->half.y + 6 || p.y < t->at.y - t->half.y - 12) continue;
        f[n++] = t->at.x; f[n++] = t->at.y; f[n++] = t->at.z;
        fall(i);
    }
    if (n) net_msg(1, 0, "beastruin", "F", f, n);
}

void ruins_fell(V3 at)
{
    int i = am_host ? same(at) : -1;
    float f[3] = { at.x, at.y, at.z };
    if (i < 0 || things[i].back > 0 || things[i].kind == R_BIG) return;
    fall(i);
    net_msg(1, 0, "beastruin", "F", f, 3);
}

void ruins_tick(void)
{
    if (now_s() < next || !n_) return;
    next = now_s() + 1;
    V3 me = { 0, 0, 0 };
    int have = my_place(&me), boss = frost_here();
    if (strcmp(where, map_name()) || !il2_alive(il2_held(things[0].go))) { forget(); return; }
    static int players;                                      // who came later sees them all standing: tell them which are down
    static double tell_all_;
    static int told;
    if (people_n > players && am_host) { tell_all_ = now_s() + 6; told = 0; }
    players = in_room ? people_n : 0;
    if (tell_all_ > 0 && now_s() > tell_all_) {
        float f[TOLD];
        int n = 0;
        tell_all_ = 0;
        for (int i; (i = told) < n_ && n + 3 <= TOLD && boss && am_host; told++) if (things[i].back > 0) { f[n++] = things[i].at.x; f[n++] = things[i].at.y; f[n++] = things[i].at.z; }
        if (boss && am_host && told < n_) tell_all_ = now_s() + .5;      // the rest in a moment: a whole town can be down
        if (n) net_msg(1, 0, "beastruin", "F", f, n);
    }
    for (int i = 0; i < n_; i++) {
        Thing *t = &things[i];
        if (t->back <= 0) continue;
        if (!boss && t->back > now_s() + 30) t->back = now_s() + rnd(15, 30);
        if (now_s() < t->back || (have && edge(t, me) < 8 && me.y < t->at.y + t->half.y + 4) || (beasts_here() && edge(t, beasts_at()) < 14)) continue;       // not on top of someone
        go_show(il2_held(t->go), 1);
        t->back = 0;
    }
}

int ruins_message(int from, int host, void **d, int n)
{
    (void)from;
    if (!il2_text_is(d[0], "beastruin")) return 0;
    if (!host || am_host || n < 2 || !il2_is(d[1], "Single[]") || !frost_here()) return 1;
    const float *f = (const float *)il2_items(d[1]);
    int c = il2_count(d[1]);
    look();
    for (int i = 0; i + 2 < c && i < TOLD; i += 3) { V3 p = { f[i], f[i + 1], f[i + 2] }; int k = vfine(p) ? same(p) : -1; if (k >= 0) fall(k); }
    return 1;
}
