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

/// Turns "forward" to where v points.
static Q4 look(V3 v)
{
    v = unit(v);
    float yaw = atan2f(v.x, v.z) / 2, pitch = -asinf(fmaxf(-1, fminf(1, v.y))) / 2;
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    return (Q4){ cy * sp, sy * cp, -sy * sp, cy * cp };
}

// ---- how they look: the game's own blade, because that surely shows right in both eyes ----

static void *k_strigger[2], *f_location[2], *t_strigger[2], *m_children, *t_filter, *t_renderer, *m_child;
static void *m_mesh, *m_set_mesh, *m_mat, *m_set_mat, *m_bounds, *m_ray, *m_set_parent, *f_blade, *f_hand, *m_scale;
static void *t_tmp, *m_text, *m_size, *m_align, *m_colour, *m_cam;
static void *s_grabbed, *s_killed, *t_boss[2], *f_nape, *m_nape_hit, *m_damage;

void weapons_init(void)
{
    void *comp = il2_class("UnityEngine", "Component"), *go = il2_class("UnityEngine", "GameObject"), *filter = il2_class("UnityEngine", "MeshFilter");
    void *rend = il2_class("UnityEngine", "Renderer"), *tmp = il2_class("TMPro", "TextMeshPro"), *pm = il2_class("", "PlayerManager");
    static const char *const names[] = { "SwordTrigger", "SwordTrigger_Multi" };
    for (int i = 0; i < 2; i++) {
        k_strigger[i] = il2_class("", names[i]);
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

// ---- explosions ----

static struct { uint32_t go; double from; V3 at; float size; } booms[12];

static void explode(V3 at, float radius)
{
    int i = 0;
    while (i < 11 && booms[i].go) i++;
    if (booms[i].go) return;
    booms[i].go = il2_hold(sign("*", 10, 1, .55f, .1f));
    booms[i].from = now_s();
    booms[i].at = at;
    booms[i].size = radius;
}

static void booms_tick(void)
{
    V3 eye = { 0, 0, 0 };
    int looked = 0;
    for (int i = 0; i < 12; i++) {
        if (!booms[i].go) continue;
        float f = (float)(now_s() - booms[i].from) / .6f;
        void *t = tr_of(il2_held(booms[i].go));
        if (f >= 1 || !t) { drop(&booms[i].go); continue; }
        if (!looked++) { void *cam = il2_call(m_cam, 0, 0); if (il2_alive(cam)) eye = game_pos(game_transform(cam)); }
        float k = booms[i].size * (.6f + 1.4f * f);
        game_place(t, booms[i].at, look(sub(booms[i].at, eye)));
        game_scale(t, (V3){ k, k, k });
    }
}

// ---- titans ----

static void *nape_of(void *titan)
{
    unsigned char no = 0;
    for (int i = 0; i < 2; i++) {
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

/// How far the point is from the titan's middle line, feet to nape.
static float from_body(V3 p, V3 feet, V3 nape)
{
    V3 way = sub(nape, feet);
    float l = dot(way, way), f = l > 1e-4f ? dot(sub(p, feet), way) / l : 0;
    return dist(p, add(feet, mul(way, fmaxf(0, fminf(1.15f, f)))));
}

// ---- buttons ----

static const struct { const char *name; int b; } buttons[] = {
    { "None", 0 }, { "A", 1 }, { "B", 2 }, { "X", 4 }, { "Y", 8 }, { "Left trigger", 0x2000 }, { "Right trigger", 0x200000 },
    { "Left grip", 0x4000 }, { "Right grip", 0x400000 }, { "Left stick click", 0x8000 }, { "Right stick click", 0x800000 },
    { "Left stick up", 0x10000 }, { "Left stick down", 0x20000 }, { "Left stick left", 0x40000 }, { "Left stick right", 0x80000 },
    { "Right stick up", 0x1000000 }, { "Right stick down", 0x2000000 }, { "Right stick left", 0x4000000 }, { "Right stick right", 0x8000000 }
};
#define BUTTONS ((int)(sizeof buttons / sizeof *buttons))
static const char *const keys[2][2] = { { "off_boom_press", "off_boom_hold" }, { "off_spear_press", "off_spear_hold" } };
static const int first_choice[2][2] = { { 4, 9 }, { 3, 9 } };          // left stick click + Y, left stick click + X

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
    static int was[2];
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
static double next_throw, next_spear;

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

// ---- the spears ----

#define DROP 5
#define BLAST 8.f
static struct { uint32_t go; V3 at, vel; double until; float gone; int stuck, actor; } mine, others[16];
// The titans there when it was fired, so they are looked up once and not every frame.
static struct { uint32_t titan, nape; } near_by[TARGETS];
static struct { V3 feet, nape; float tall; } body[TARGETS];
static int near_count, body_count;

static void forget_titans(void)
{
    for (int i = 0; i < near_count; i++) { il2_drop(near_by[i].titan); il2_drop(near_by[i].nape); }
    near_count = body_count = 0;
}
static void remember_titans(void)
{
    void *all[TARGETS];
    forget_titans();
    near_count = game_titans(all, TARGETS);
    for (int i = 0; i < near_count; i++) { near_by[i].titan = il2_hold(all[i]); near_by[i].nape = il2_hold(nape_of(all[i])); }
}
static void place_titans(void)
{
    body_count = 0;
    if (titans_hidden()) return;
    for (int i = 0; i < near_count; i++) {
        void *t = il2_held(near_by[i].titan);
        if (!il2_alive(t)) continue;
        body[body_count].feet = game_pos(game_transform(t));
        body[body_count].nape = nape_pos(t, il2_held(near_by[i].nape), &body[body_count].tall);
        body_count++;
    }
}
static void spear_end(void) { drop(&mine.go); forget_titans(); }

static int ray(V3 from, V3 way)
{
    V3 d = unit(way);
    float far = size(way);
    int layers = -1, no_triggers = 1;
    void *a[] = { &from, &d, &far, &layers, &no_triggers }, *r = il2_call(m_ray, 0, a);
    return r && UNBOX(r, unsigned char);
}

static int bosses(int kind, void **out, int max)
{
    static void *m_find;
    if (!m_find) m_find = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    void *a[] = { t_boss[kind] }, *arr = t_boss[kind] ? il2_call(m_find, 0, a) : 0;
    int n = 0;
    for (int i = 0; i < il2_count(arr) && n < max; i++) if (il2_alive(il2_items(arr)[i])) out[n++] = il2_items(arr)[i];
    return n;
}

static V3 boss_middle(int kind, void *b)
{
    void *nape = kind ? 0 : il2_ref(b, f_nape);
    V3 at = il2_alive(nape) ? game_pos(tr_of(nape)) : game_pos(game_transform(b));
    if (kind) at.y += 6;
    return at;
}

static int titan_there(V3 p, int solid)
{
    for (int i = 0; i < body_count; i++)
        if (from_body(p, body[i].feet, body[i].nape) < fmaxf(.6f, body[i].tall * (solid ? .35f : .16f))) return 1;
    if (frost_touches(p) || dungeon_touches(p)) return 1;
    void *all[8];
    int n;
    for (int k = 0; solid && k < 2; k++) {
        n = bosses(k, all, 8);
        for (int i = 0; i < n; i++) if (dist(boss_middle(k, all[i]), p) < 12) return 1;
    }
    return 0;
}

static void blast(V3 at)
{
    if (dungeon_fight()) { dungeon_thrown(at, 3.5f, 800, 2); return; }
    frost_thrown(at, BLAST, 1200);
    void *all[TARGETS];
    int n = game_titans(all, TARGETS), kills = 0, damage = 300;
    for (int i = 0; i < n; i++) {
        float tall;
        V3 feet = game_pos(game_transform(all[i])), nape = nape_pos(all[i], nape_of(all[i]), &tall);
        if ((dist(nape, at) < BLAST || dist(feet, at) < BLAST + tall) && game_cut(all[i], "spear")) kills++;
    }
    if (kills) pr_most_hits("best_spear", kills);
    n = bosses(0, all, 8);
    for (int i = 0; i < n; i++) if (dist(boss_middle(0, all[i]), at) < BLAST + 3) { void *a[] = { &damage }; il2_call(m_nape_hit, all[i], a); }
    n = bosses(1, all, 8);
    for (int i = 0; i < n; i++) if (dist(boss_middle(1, all[i]), at) < BLAST + 6) { void *a[] = { &at, &damage, game_transform(all[i]) }; il2_call(m_damage, all[i], a); }
}

static void my_spear(float dt)
{
    if (!mine.go) return;
    if (now_s() > mine.until || !il2_alive(il2_held(mine.go))) { spear_end(); return; }
    if (mine.stuck) return;
    mine.vel.y -= DROP * dt;
    // In steps of at most half a metre, so it can't jump through a titan.
    V3 way = mul(mine.vel, dt);
    int steps = (int)(size(way) / .5f) + 1;
    if (steps > 12) steps = 12;
    V3 step = mul(way, 1.f / steps);
    // Not on the first metres, where your own blade is.
    int wall = mine.gone > 2.5f && m_ray && ray(mine.at, way), titan = 0;
    mine.gone += size(way);
    place_titans();
    for (int i = 0; i < steps && !titan; i++) {
        if (wall && ray(mine.at, step)) { titan = titan_there(mine.at, 1); if (!titan) mine.stuck = 1; break; }
        mine.at = add(mine.at, step);
        titan = titan_there(mine.at, 0);
    }
    move(mine.go, mine.at, look(mine.vel));
    if (titan) {
        spear_end();
        explode(mine.at, BLAST);
        net_spear_hit(mine.at, BLAST);
        blast(mine.at);
    } else if (mine.stuck) {
        mine.until = now_s() + 2;
        net_spear_stuck(mine.at);
    }
}

static int slot_of(int actor) { for (int i = 0; i < 16; i++) if (others[i].go && others[i].actor == actor) return i; return -1; }

void spear_seen(int actor, V3 at, V3 speed)
{
    if (!fine(at) || !fine(speed)) return;
    int i = slot_of(actor);
    if (i >= 0) drop(&others[i].go);
    for (i = 0; i < 16 && others[i].go; i++) ;
    if (i == 16) return;
    if (size(speed) > 150) speed = mul(unit(speed), 150);
    others[i].go = il2_hold(blade_shape(1.4f, .7f));
    others[i].at = at;
    others[i].vel = speed;
    others[i].actor = actor;
    others[i].stuck = 0;
    others[i].until = now_s() + 4;
}
void spear_seen_stuck(int actor, V3 at)
{
    int i = slot_of(actor);
    if (i < 0 || !fine(at)) return;
    others[i].stuck = 1;
    others[i].until = now_s() + 2;
    move(others[i].go, at, look(others[i].vel));
}
void spear_seen_hit(int actor, V3 at, float r)
{
    int i = slot_of(actor);
    if (i >= 0) drop(&others[i].go);
    if (fine(at) && r > 0) explode(at, fmaxf(1, fminf(30, r)));
}

// ---- every frame ----

void weapons_tick(float dt)
{
    void *pm = game_player(), *hand = il2_ref(pm, f_hand);
    if (!il2_alive(hand)) hand = 0;
    int b = pr_get("own_boomerang") == 1 && fired(0), s = pr_get("own_spear") == 1 && fired(1);
    if (mods_locked()) {
        if (b || s) mods_say_locked();
        b = s = 0;
        for (int i = 0; i < 10; i++) if (throws[i].go && throws[i].mine) throw_end(&throws[i]);
        if (mine.go) spear_end();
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
    if (s && can && now_s() > next_spear) {
        next_spear = now_s() + 2;
        fair_shot("a thunder spear");
        if (fair_counts()) return;
        drop(&mine.go);
        V3 dir = game_forward(hand);
        mine.at = add(game_pos(hand), mul(dir, .5f));
        mine.vel = mul(dir, 90);
        mine.stuck = 0;
        mine.gone = 0;
        mine.until = now_s() + 4;
        remember_titans();
        mine.go = il2_hold(blade_shape(1.4f, .7f));
        net_spear(mine.at, mine.vel);
    }
    for (int i = 0; i < 10; i++) if (throws[i].go) fly(&throws[i], dt, hand);
    my_spear(dt);
    for (int i = 0; i < 16; i++) {
        if (!others[i].go) continue;
        if (now_s() > others[i].until || !il2_alive(il2_held(others[i].go))) { drop(&others[i].go); continue; }
        if (others[i].stuck) continue;
        others[i].vel.y -= DROP * dt;
        others[i].at = add(others[i].at, mul(others[i].vel, dt));
        move(others[i].go, others[i].at, look(others[i].vel));
    }
    booms_tick();
}
