#include "weapons.h"
#include "titans.h"
#include "dungeon.h"
#include "fair.h"
#include "frost.h"
#include "game.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static V3 add(V3 a, V3 b) { return (V3){ a.x + b.x, a.y + b.y, a.z + b.z }; }
static V3 sub(V3 a, V3 b) { return (V3){ a.x - b.x, a.y - b.y, a.z - b.z }; }
static V3 mul(V3 a, float f) { return (V3){ a.x * f, a.y * f, a.z * f }; }
static float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float size(V3 a) { return sqrtf(dot(a, a)); }
static float dist(V3 a, V3 b) { return size(sub(a, b)); }
static V3 unit(V3 a) { float l = size(a); return l > 1e-5f ? mul(a, 1 / l) : (V3){ 0, 0, 1 }; }
static int fine(V3 a) { return isfinite(a.x) && isfinite(a.y) && isfinite(a.z) && size(a) < 1e5f; }


// ---- how they look: the game's own blade, because that surely shows right in both eyes ----

static void *k_strigger[3], *f_location[3], *t_strigger[3], *m_children, *t_filter, *t_renderer, *m_child;
static void *m_mesh, *m_set_mesh, *m_mat, *m_set_mat, *m_bounds, *m_ray, *m_set_parent, *f_blade, *f_hand, *m_scale;
static void *t_tmp, *m_text, *m_size, *m_align, *m_colour, *m_cam;
static void *s_grabbed, *s_killed, *t_boss[2], *f_nape, *m_nape_hit, *m_damage;

void weapons_init(void)
{
    void *comp = il2_class("UnityEngine", "Component"), *go = il2_class("UnityEngine", "GameObject"), *filter = il2_class("UnityEngine", "MeshFilter");
    void *rend = il2_class("UnityEngine", "Renderer"), *tmp = il2_class("TMPro", "TextMeshPro"), *pm = il2_class("", "PlayerManager");
    static const char *const names[] = { "SwordTrigger", "SwordTrigger_Multi", "CrawlerSwordTrigger" };      // crawlers have their own
    for (int i = 0; i < 3; i++) {
        if (!(k_strigger[i] = il2_class("", names[i]))) continue;
        f_location[i] = il2_field(k_strigger[i], "location");
        t_strigger[i] = il2_held(il2_hold(il2_type(k_strigger[i])));
    }
    m_children = il2_method(comp, "GetComponentsInChildren", 2, "Type");
    m_child = il2_method(go, "GetComponentInChildren", 2, "Type");
    t_filter = il2_held(il2_hold(il2_type(filter)));
    t_renderer = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    m_mesh = il2_method(filter, "get_sharedMesh", 0, 0);
    m_set_mesh = il2_method(filter, "set_sharedMesh", 1, 0);
    m_mat = il2_method(rend, "get_sharedMaterial", 0, 0);
    m_set_mat = il2_method(rend, "set_sharedMaterial", 1, 0);
    m_bounds = il2_method(il2_class("UnityEngine", "Mesh"), "get_bounds", 0, 0);
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 5, "Vector3,Vector3,Single");
    m_set_parent = il2_method(il2_class("UnityEngine", "Transform"), "SetParent", 2, "Transform");
    m_scale = il2_method(il2_class("UnityEngine", "Transform"), "get_lossyScale", 0, 0);
    f_blade = il2_field(pm, "rightBlade");
    f_hand = il2_field(pm, "rightHandAnchor");
    t_tmp = il2_held(il2_hold(il2_type(tmp)));
    m_text = il2_method(tmp, "set_text", 1, "String");
    m_size = il2_method(tmp, "set_fontSize", 1, 0);
    m_align = il2_method(tmp, "set_alignment", 1, 0);
    m_colour = il2_method(tmp, "set_color", 1, 0);
    m_cam = il2_method(il2_class("UnityEngine", "Camera"), "get_main", 0, 0);
    void *v = il2_class("", "StaticVariables");
    s_grabbed = il2_field(v, "grabbed");
    s_killed = il2_field(v, "killed");
    void *arm = il2_class("", "NetworkArmouredTitanController"), *war = il2_class("Prefabs.WarhammerTitan.Scripts", "WarhammerController");
    t_boss[0] = il2_held(il2_hold(il2_type(arm)));
    t_boss[1] = il2_held(il2_hold(il2_type(war)));
    f_nape = il2_field(arm, "nape");
    m_nape_hit = il2_method(arm, "NapeHit", 1, 0);
    m_damage = il2_method(war, "DamageTaken", 3, 0);
}

/// A text that floats in the world, for effects and in case there is no blade to copy.
static void *sign(const char *text, float size_, float r, float g, float b)
{
    void *go = game_make("DoggoLeveling_Effect"), *t = go ? game_add(go, t_tmp) : 0;
    if (!il2_alive(t)) return 0;
    int centre = 514;
    struct { float r, g, b, a; } c = { r, g, b, 1 };
    void *a1[] = { il2_str(text) }, *a2[] = { &size_ }, *a3[] = { &centre }, *a4[] = { &c };
    il2_call(m_text, t, a1);
    il2_call(m_size, t, a2);
    il2_call(m_align, t, a3);
    il2_call(m_colour, t, a4);
    return go;
}

/// A copy of the look of your blade, this long, with its long side pointing forward.
static void *blade_shape(float length, float thick)
{
    void *pm = game_player(), *blade = il2_ref(pm, f_blade), *holder = 0, *mesh = 0, *mat = 0;
    unsigned char yes = 1, no = 0;
    if (il2_alive(blade) && m_child && t_filter && t_renderer) {
        void *a1[] = { t_filter, &yes }, *a2[] = { t_renderer, &yes };
        void *f = il2_call(m_child, blade, a1), *r = il2_call(m_child, blade, a2);
        mesh = il2_alive(f) ? il2_call(m_mesh, f, 0) : 0;
        mat = il2_alive(r) ? il2_call(m_mat, r, 0) : 0;
    }
    if (!il2_alive(mesh) || !il2_alive(mat)) return sign("+", length * 10, .8f, .9f, 1);
    holder = game_make("DoggoLeveling_Weapon");
    void *inside = holder ? game_make("Look") : 0, *f = inside ? game_add(inside, t_filter) : 0, *r = f ? game_add(inside, t_renderer) : 0;
    if (!il2_alive(f) || !il2_alive(r)) return holder;
    void *a3[] = { mesh }, *a4[] = { mat };
    il2_call(m_set_mesh, f, a3);
    il2_call(m_set_mat, r, a4);
    void *tr = game_transform(f), *top = game_transform(r), *b = il2_call(m_bounds, mesh, 0);
    top = il2_call(il2_method(il2_class_of(holder), "get_transform", 0, 0), holder, 0);
    void *a5[] = { top, &no };
    il2_call(m_set_parent, tr, a5);
    struct { V3 mid, half; } s = { { 0, 0, 0 }, { .05f, .05f, .5f } };
    if (b) s = UNBOX(b, __typeof__(s));
    float x = s.half.x, y = s.half.y, z = s.half.z, longest = fmaxf(x, fmaxf(y, z));
    if (!(longest > 1e-6f)) return holder;
    float k = length / 2 / longest;
    Q4 turn = { 0, 0, 0, 1 };
    V3 mid = mul(s.mid, k), at = mul(mid, -1);
    const float h = .70710678f;
    if (longest == y) { turn = (Q4){ h, 0, 0, h }; at = (V3){ -mid.x, mid.z, -mid.y }; }          // up becomes forward
    else if (longest == x) { turn = (Q4){ 0, -h, 0, h }; at = (V3){ mid.z, -mid.y, -mid.x }; }    // right becomes forward
    game_place(tr, at, turn);                    // the holder is still at 0, 0, 0
    game_scale(tr, (V3){ k * (longest == x ? 1 : thick), k * (longest == y ? 1 : thick), k * (longest == z ? 1 : thick) });
    return holder;
}

static void *tr_of(void *go)
{
    static void *m;
    if (!m) m = il2_method(il2_class("UnityEngine", "GameObject"), "get_transform", 0, 0);
    return il2_alive(go) ? il2_call(m, go, 0) : 0;
}
static void move(uint32_t h, V3 at, Q4 turn) { void *t = tr_of(il2_held(h)); if (t) game_place(t, at, turn); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }

// ---- titans ----

static void *nape_of(void *titan);
void *titan_nape_of(void *titan) { return nape_of(titan); }
static void *nape_of(void *titan)
{
    unsigned char no = 0;
    for (int i = 0; i < 3; i++) {
        if (!t_strigger[i] || !f_location[i]) continue;
        void *a[] = { t_strigger[i], &no }, *arr = il2_call(m_children, titan, a);
        for (int j = 0; j < il2_count(arr); j++) {
            void *s = il2_items(arr)[j];
            if (il2_alive(s) && il2_int(s, f_location[i]) == 0) return game_transform(s);
        }
    }
    return 0;
}

static V3 nape_pos(void *titan, void *nape, float *tall)
{
    V3 feet = game_pos(game_transform(titan)), at;
    if (il2_alive(nape)) at = game_pos(nape);
    else {
        void *s = il2_call(m_scale, game_transform(titan), 0);
        at = feet;
        at.y += s ? UNBOX(s, V3).y : 2;
    }
    if (tall) *tall = at.y - feet.y;
    return at;
}

V3 titan_nape(void *titan, float *tall) { return nape_pos(titan, nape_of(titan), tall); }


// ---- buttons ----

static const struct { const char *name; int b; } buttons[] = {
    { "None", 0 }, { "A", 1 }, { "B", 2 }, { "X", 4 }, { "Y", 8 }, { "Left trigger", 0x2000 }, { "Right trigger", 0x200000 },
    { "Left grip", 0x4000 }, { "Right grip", 0x400000 }, { "Left stick click", 0x8000 }, { "Right stick click", 0x800000 },
    { "Left stick up", 0x10000 }, { "Left stick down", 0x20000 }, { "Left stick left", 0x40000 }, { "Left stick right", 0x80000 },
    { "Right stick up", 0x1000000 }, { "Right stick down", 0x2000000 }, { "Right stick left", 0x4000000 }, { "Right stick right", 0x8000000 }
};
#define BUTTONS ((int)(sizeof buttons / sizeof *buttons))
static const char *const keys[1][2] = { { "off_boom_press", "off_boom_hold" } };
static const int first_choice[1][2] = { { 4, 9 } };          // left stick click + Y

static int chosen(int w, int part)
{
    int v = pr_get(keys[w][part]) - 1;                       // saved one higher, so 0 = never changed
    return v >= 0 && v < BUTTONS ? v : first_choice[w][part];
}
const char *weapon_button(int w, int part) { return buttons[chosen(w, part)].name; }
void weapon_next_button(int w, int part)
{
    int v = (chosen(w, part) + 1) % BUTTONS;
    if (!part && !v) v = 1;                                  // something has to fire it
    pr_put(keys[w][part], v + 1);
}

static int fired(int w)
{
    static int was[1];
    int press = buttons[chosen(w, 0)].b, held = buttons[chosen(w, 1)].b;
    int now = game_button(press) && (!held || game_button(held)), first = now && !was[w];
    was[w] = now;
    return first;
}

// ---- the boomerang ----

#define FLIGHT 1.6f
#define TARGETS 48
typedef struct { uint32_t go; V3 from, dir; float age, far, wide; int seeks, dungeon, mine, by, hits, count; uint32_t titan[TARGETS], nape[TARGETS]; } Throw;
static Throw throws[10];
static double next_throw;

static void throw_end(Throw *t)
{
    drop(&t->go);
    for (int i = 0; i < t->count; i++) { il2_drop(t->titan[i]); il2_drop(t->nape[i]); }
    memset(t, 0, sizeof *t);
}

static Throw *launch(V3 from, V3 dir, int mine)
{
    Throw *t = 0;
    for (int i = 0; i < 10 && !t; i++) if (!throws[i].go) t = &throws[i];
    void *go = t ? blade_shape(1.2f, 1.5f) : 0;
    if (!go) return 0;
    t->go = il2_hold(go);
    t->from = from;
    t->dir = unit(dir);
    t->mine = mine;
    t->far = 45;
    t->wide = 3.5f;
    if (!mine) return t;
    t->far *= 1 + .1f * pr_perk("boomfar");
    t->wide *= 1 + .1f * pr_perk("boomwide");
    t->dungeon = dungeon_fight();
    if (t->dungeon) t->far = 16;                             // the room is not bigger
    void *all[TARGETS];
    int n = game_titans(all, TARGETS);
    for (int i = 0; i < n; i++) { t->titan[i] = il2_hold(all[i]); t->nape[i] = il2_hold(nape_of(all[i])); }
    t->count = n;
    return t;
}

/// The monster of the dungeon closest to where I point.
static int monster_there(V3 from, V3 dir, float far, V3 *out)
{
    float least = .8f, tall, wide;
    int found = 0;
    for (int i = 0; i < MON; i++) {
        V3 p;
        if (!dungeon_monster(i, &p, &tall, &wide)) continue;
        p.y += tall * .6f;
        V3 way = sub(p, from);
        if (size(way) > far || dot(unit(way), dir) < least) continue;
        least = dot(unit(way), dir);
        *out = p;
        found = 1;
    }
    return found;
}

static void fly(Throw *t, float dt, void *hand)
{
    V3 goal;
    // On the way out it bends to a weak spot of a boss, or to a monster of the dungeon, and turns around there.
    if (t->mine && t->age < FLIGHT * .45f && (t->dungeon ? monster_there(t->from, t->dir, 17, &goal) : frost_aim(t->from, t->dir, t->seeks ? 60 : t->far * 1.1f, &goal))) {
        V3 way = sub(goal, t->from);
        float k = fminf(1, dt * 9);
        t->seeks = 1;
        t->dir = unit(add(mul(t->dir, 1 - k), mul(unit(way), k)));
        t->far += (size(way) - t->far) * k;
    }
    t->age += dt;
    float f = t->age / FLIGHT;
    if (f >= 1 || !il2_alive(il2_held(t->go))) { throw_end(t); return; }
    V3 origin = t->from;
    if (t->mine && hand) origin = add(t->from, mul(sub(game_pos(hand), t->from), f));
    int who = t->mine ? -1 : person_of(t->by);              // back to where they are now
    if (who >= 0 && people[who].seen && dist(people[who].head, t->from) < 60) { V3 h = people[who].head; h.y -= .4f; origin = add(t->from, mul(sub(h, t->from), f)); }
    V3 at = add(origin, mul(t->dir, sinf(f * 3.14159265f) * t->far));
    float spin = t->age * 1500 * .0174533f / 2;
    move(t->go, at, (Q4){ 0, sinf(spin), 0, cosf(spin) });
    if (t->mine && t->dungeon) dungeon_thrown(at, 1.2f, 420, 2);
    else if (t->mine) frost_thrown(at, t->wide + 1, 800);
    for (int i = 0; i < t->count; i++) {
        if (!t->titan[i]) continue;
        void *titan = il2_held(t->titan[i]);
        int gone = !il2_alive(titan), hit = !gone && dist(nape_pos(titan, il2_held(t->nape[i]), 0), at) <= t->wide;
        if (!gone && !hit) continue;
        il2_drop(t->titan[i]);
        il2_drop(t->nape[i]);
        t->titan[i] = t->nape[i] = 0;
        if (hit && game_cut(titan, "boom")) pr_most_hits("best_throw", ++t->hits);
    }
}

void boom_seen(int by, V3 from, V3 dir, float far)
{
    Throw *t = fine(from) && fine(dir) ? launch(from, dir, 0) : 0;
    if (!t) return;
    t->by = by;
    if (far > 1 && far < 120) t->far = far;
}

// ---- every frame ----

void weapons_tick(float dt)
{
    void *pm = game_player(), *hand = il2_ref(pm, f_hand);
    if (!il2_alive(hand)) hand = 0;
    int b = pr_get("own_boomerang") == 1 && fired(0);
    if (mods_locked()) {
        if (b) mods_say_locked();
        b = 0;
        for (int i = 0; i < 10; i++) if (throws[i].go && throws[i].mine) throw_end(&throws[i]);
    }
    int can = hand && fair_ready() && !il2_sbool(s_grabbed) && !il2_sbool(s_killed);
    if (b && can && now_s() > next_throw) {
        next_throw = now_s() + 3 - .3 * pr_perk("boomwait");
        fair_shot("the boomerang");
        if (fair_counts()) return;                           // it only flies when its kills don't count
        V3 at = game_pos(hand), dir = game_forward(hand);
        Throw *t = launch(at, dir, 1);
        V3 goal;                                             // the others see it fly as far as mine, and to what it is going to bend to
        float far = t ? t->far : 45;
        if (t && (t->dungeon ? monster_there(at, t->dir, 17, &goal) : frost_aim(at, t->dir, far * 1.1f, &goal))) { dir = unit(sub(goal, at)); far = dist(goal, at); }
        net_throw(at, dir, far);
    }
    for (int i = 0; i < 10; i++) if (throws[i].go) fly(&throws[i], dt, hand);
}
