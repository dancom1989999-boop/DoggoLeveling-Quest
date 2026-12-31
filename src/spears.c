// The thunder spears, the same as in the PC mod (Spears.cs). Press a thumbstick in and hold the grip for two seconds: the blades come off, and
// under each handle hangs a frame with a spear. Jolt your arm forward and press B (right) or Y (left): it flies and sticks where it hits, with
// a cord to your hand. It explodes when you pull that hand back, and only what is close to a nape is hurt.
#include "spears.h"
#include "air.h"
#include "arms.h"
#include "dungeon.h"
#include "fair.h"
#include "frost.h"
#include "game.h"
#include "hooks.h"
#include "lists.h"
#include "menu.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "titans.h"
#include "vec.h"
#include "world.h"
#include <math.h>
#include <string.h>

#define SPEED 90.f
#define DROP 5.f
#define SHOWN 8.f
#define RELOAD 2.5
#define HOLD 2.f
#define LASTS 40.
#define CORD 140.f
#define UNDER .135f
#define JOLT 1.2f                                            // metres a second your hand has to go forward and back
#define PULL 1.5f
#define TARGETS 48
enum { B_Y = 8, B_B = 2, B_LSTICK = 0x8000, B_RSTICK = 0x800000, B_LGRIP = 0x4000, B_RGRIP = 0x400000 };

typedef struct {
    uint32_t go, line, to;                                   // to: a titan or his nape, that it goes along with
    V3 at, vel, in; Q4 turn, in_turn;
    double until, since;
    float gone;
    int on, stuck, armed, boss, bone, actor, hand;
} Spear;
typedef struct { uint32_t frame, full; } Rack;
static Spear mine[2], others[24];
static Rack racks[2];
static struct { int actor; Rack r[2]; } theirs[24];
static double next[2], jolted[2] = { -9, -9 }, pressed[2] = { -9, -9 };
static float held[2];
static V3 last[2], speed[2];
static int full[2] = { 1, 1 }, out, wears, was[4];
static uint32_t blades[4];
static void *f_blades[4], *f_sword, *s_empty[2], *m_on, *m_active, *m_hier, *m_rot, *m_ray, *t_boss[2], *f_nape, *m_nape_hit, *m_damage, *t_rend, *m_kids, *m_rend_on, *t_look, *f_nblade[2], *m_view, *m_owner;

static void (*old_blades[2])(void *, void *), (*old_swap[2])(void *, void *);
static void on_blades0(void *t, void *m) { if (!wears) old_blades[0](t, m); }                       // B and Y would throw blades away, or draw new ones
static void on_blades1(void *t, void *m) { if (!wears) old_blades[1](t, m); }
static int ours(void) { return pr_get("own_spear") == 1 && game_button(B_RGRIP); }                    // stick and grip together are for the spears, not for the flare gun
static void on_swap0(void *t, void *m) { if (!ours()) old_swap[0](t, m); }
static void on_swap1(void *t, void *m) { if (!ours()) old_swap[1](t, m); }

int spears_start(void)
{
    void *pm = il2_class("", "PlayerManager"), *v = il2_class("", "StaticVariables"), *go = il2_class("UnityEngine", "GameObject"), *re = il2_class("UnityEngine", "Renderer");
    static const char *const names[4] = { "leftBlade", "leftBladeStub", "rightBlade", "rightBladeStub" };
    for (int i = 0; i < 4; i++) f_blades[i] = il2_field(pm, names[i]);
    f_sword = il2_field(pm, "rightSword");
    s_empty[0] = il2_field(v, "leftBladeEmpty"); s_empty[1] = il2_field(v, "rightBladeEmpty");
    m_on = il2_method(go, "SetActive", 1, "Boolean"); m_active = il2_method(go, "get_activeSelf", 0, 0); m_hier = il2_method(go, "get_activeInHierarchy", 0, 0);
    m_rot = il2_method(il2_class("UnityEngine", "Transform"), "get_rotation", 0, 0);
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 5, "Vector3,Vector3,Single");
    void *arm = il2_class("", "NetworkArmouredTitanController"), *war = il2_class("Prefabs.WarhammerTitan.Scripts", "WarhammerController"), *nc = il2_class("", "NetworkCosmetics");
    t_boss[0] = il2_held(il2_hold(il2_type(arm))); t_boss[1] = il2_held(il2_hold(il2_type(war)));
    f_nape = il2_field(arm, "nape"); m_nape_hit = il2_method(arm, "NapeHit", 1, 0); m_damage = il2_method(war, "DamageTaken", 3, 0);
    t_rend = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer")))); m_kids = il2_method(go, "GetComponentsInChildren", 2, "Type"); m_rend_on = il2_method(re, "set_enabled", 1, 0);
    t_look = il2_held(il2_hold(il2_type(nc))); f_nblade[0] = il2_field(nc, "leftBlade"); f_nblade[1] = il2_field(nc, "rightBlade");
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0); m_owner = il2_method(il2_class("Photon.Pun", "PhotonView"), "get_OwnerActorNr", 0, 0);
    return hook(il2_class("", "Blades"), "Update", 0, on_blades0, &old_blades[0]) + hook(il2_class("", "NetworkBlades"), "Update", 0, on_blades1, &old_blades[1])
        + hook(il2_class("", "WeaponSwap"), "Update", 0, on_swap0, &old_swap[0]) + hook(il2_class("", "NetworkWeaponSwap"), "Update", 0, on_swap1, &old_swap[1]);
}

// ---- how they look ----

static int yes(void *m, void *go) { void *r = il2_alive(go) && m ? il2_call(m, go, 0) : 0; return r && UNBOX(r, unsigned char); }
static void drop(uint32_t *h) { if (!*h) return; void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static void *show(uint32_t *h, int model, V3 at, Q4 turn)
{
    void *g = *h ? il2_held(*h) : 0;
    if (!il2_alive(g)) { il2_drop(*h); g = simple_thing(model); *h = g ? il2_hold(g) : 0; }
    void *tr = g ? go_transform(g) : 0;
    if (tr) game_place(tr, at, turn);
    return tr;
}
/// From the hand to the handle in it: the game puts it 40 degrees up, and its middle a bit under the hand.
static void handle(V3 *at, Q4 *q) { *at = vadd(*at, qrot(*q, (V3){ 0, -.066f, -.008f })); *q = qmul(*q, qturn(-40, 0, 0)); }
static V3 ahead(Q4 q) { return qrot(q, (V3){ 0, 0, 1 }); }
static V3 seat(V3 hand, Q4 q) { return vadd(hand, qrot(q, (V3){ 0, -UNDER, .16f })); }
static V3 drum(V3 hand, Q4 q) { return vadd(hand, qrot(q, (V3){ 0, -.105f, -.19f })); }
static void rack(Rack *r, int here, int loaded, V3 hand, Q4 q)
{
    if (here) show(&r->frame, M_TRACK, hand, q); else drop(&r->frame);
    if (here && loaded) show(&r->full, M_TSPEAR, seat(hand, q), q); else drop(&r->full);
}
static void leaves(V3 at, V3 vel)
{
    sfx("launch", at, .7f, 14, 1.3f);
    for (int i = 0; i < 5; i++) air_smoke(at, vadd(vmul(vel, .02f + .03f * i), rball()), .5f, .6f, 0xE4E0D8A0);
}
static void trail(Spear *s, float dt) { if (s->gone > 2 && rnd(0, 1) < dt * 60) air_smoke(vsub(s->at, vmul(vunit(s->vel), .7f)), vmul(s->vel, .02f), .45f, .7f, 0xDCD8D080); }
static void lands(V3 at, int titan) { sfx(titan ? "splat" : "tink", at, .9f, 16, titan ? .7f : .6f); }
static void rope(Spear *s, V3 hand)
{
    V3 way = vsub(vsub(s->at, vmul(ahead(s->turn), .7f)), hand);
    float far = vlen(way), wide = 1 + far * .02f;            // far away it would be too thin to see
    if (far < .2f) { drop(&s->line); return; }
    void *tr = show(&s->line, M_TCORD, hand, qlook(way));
    if (tr) game_scale(tr, (V3){ wide, wide, far });
}
static void bang(V3 at, float wide)
{
    sfx("blast", at, 1, 45, 1.15f);
    air_add(&(Air){ AIR_GLOW, 1, at, { 0, 0, 0 }, .16f, wide * 1.4f, wide * 2.4f, 0, 0, 0, 0xFFF6D8FF });
    for (int i = 0; i < 10; i++) {
        V3 d = vunit(rball());
        air_flame(vadd(at, vmul(d, wide * .12f)), vmul(d, wide * rnd(.7f, 1.7f)), wide * .2f, rnd(.35f, .7f));
        if (i % 2 == 0) air_smoke(vadd(at, vmul(d, wide * .2f)), vup(vmul(d, wide * .5f), 1.2f), wide * .42f, rnd(1.2f, 2), 0x4A4440B0);
        air_add(&(Air){ AIR_STAR, 1, at, vmul(d, wide * rnd(1.5f, 3.5f)), rnd(.4f, .9f), .12f, .02f, 5, .6f, 9, 0xFFC060FF });
    }
}

// ---- what it hits ----

static struct { uint32_t titan, nape; } near_by[TARGETS];    // those there when it was fired, so they are looked up once and not every frame
static struct { V3 feet, nape; float tall; int i; } body[TARGETS];
static int near_count, body_count;
static void forget_titans(void) { for (int i = 0; i < near_count; i++) { il2_drop(near_by[i].titan); il2_drop(near_by[i].nape); } near_count = body_count = 0; }
static void remember_titans(void)
{
    void *all[TARGETS];
    forget_titans();
    near_count = game_titans(all, TARGETS);
    for (int i = 0; i < near_count; i++) { near_by[i].titan = il2_hold(all[i]); near_by[i].nape = il2_hold(titan_nape_of(all[i])); }
}
static void place_titans(void)
{
    body_count = 0;
    if (titans_hidden()) return;
    for (int i = 0; i < near_count; i++) {
        void *t = il2_held(near_by[i].titan), *n = il2_held(near_by[i].nape);
        if (!il2_alive(t)) continue;
        V3 feet = game_pos(game_transform(t)), nape = il2_alive(n) ? game_pos(n) : titan_nape(t, 0);
        body[body_count].feet = feet; body[body_count].nape = nape; body[body_count].tall = nape.y - feet.y; body[body_count++].i = i;
    }
}
static int ray(V3 from, V3 way)
{
    V3 d = vunit(way);
    float far = vlen(way);
    int layers = -1, no_triggers = 1;
    void *a[] = { &from, &d, &far, &layers, &no_triggers }, *r = m_ray ? il2_call(m_ray, 0, a) : 0;
    return r && UNBOX(r, unsigned char);
}
static int bosses(int kind, void **found, int max)
{
    void *arr = all_of(t_boss[kind], 1);
    int n = 0;
    for (int i = 0; i < il2_count(arr) && n < max; i++) if (il2_alive(il2_items(arr)[i])) found[n++] = il2_items(arr)[i];
    return n;
}
static V3 boss_middle(int kind, void *b)
{
    void *nape = kind ? 0 : il2_ref(b, f_nape);
    V3 at = il2_alive(nape) ? game_pos(go_transform(nape)) : game_pos(game_transform(b));
    if (kind) at.y += 6;
    return at;
}
/// What is at this place? to: the thing it stays in, when that moves.
static int titan_there(V3 p, int solid, void **to)
{
    *to = 0;
    for (int i = 0; i < body_count; i++) {
        V3 way = vsub(body[i].nape, body[i].feet);
        float l = vdot(way, way), f = l > 1e-4f ? vdot(vsub(p, body[i].feet), way) / l : 0;
        if (vdist(p, vadd(body[i].feet, vmul(way, clampf(f, 0, 1.15f)))) >= fmaxf(.6f, body[i].tall * (solid ? .35f : .16f))) continue;
        void *n = il2_held(near_by[body[i].i].nape);
        *to = il2_alive(n) && vdist(p, body[i].nape) < body[i].tall * .4f ? n : game_transform(il2_held(near_by[body[i].i].titan));
        return 1;
    }
    if (frost_touches(p) || dungeon_touches(p)) return 1;
    void *all[8];
    for (int k = 0; solid && k < 2; k++) for (int i = 0, n = bosses(k, all, 8); i < n; i++) if (vdist(boss_middle(k, all[i]), p) < 12) { *to = game_transform(all[i]); return 1; }
    return 0;
}

/// Only what has its nape close to it is hurt.
static void blast(V3 at)
{
    if (dungeon_fight()) { dungeon_thrown(at, 3.5f, 800, 2); return; }
    frost_speared(at, 1200);
    void *all[TARGETS];
    int n = game_titans(all, TARGETS), kills = 0, damage = 500;
    for (int i = 0; i < n; i++) {
        float tall;
        V3 nape = titan_nape(all[i], &tall);
        if (vdist(nape, at) < 1.3f + .17f * fabsf(tall) && game_cut(all[i], "spear")) kills++;
    }
    if (kills) pr_most_hits("best_spear", kills);
    n = bosses(0, all, 8);
    for (int i = 0; i < n; i++) if (il2_alive(il2_ref(all[i], f_nape)) && vdist(boss_middle(0, all[i]), at) < 4) { void *a[] = { &damage }; il2_call(m_nape_hit, all[i], a); }
    n = bosses(1, all, 8);                                   // she has no nape: anywhere on her
    for (int i = 0; i < n; i++) if (vdist(boss_middle(1, all[i]), at) < 8) { void *a[] = { &at, &damage, game_transform(all[i]) }; il2_call(m_damage, all[i], a); }
}

// ---- in the thing it hit ----

static Q4 inv(Q4 q) { return (Q4){ -q.x, -q.y, -q.z, q.w }; }
static Q4 turn_of(void *tr) { void *r = tr ? il2_call(m_rot, tr, 0) : 0; return r ? UNBOX(r, Q4) : (Q4){ 0, 0, 0, 1 }; }
static void stick(Spear *s, V3 at, void *to, double lasts)
{
    s->turn = qlook(s->vel);
    s->at = vsub(at, vmul(ahead(s->turn), .42f));
    s->stuck = 1; s->since = now_s(); s->until = now_s() + lasts;
    s->boss = -1; s->to = 0;
    V3 base; Q4 q;
    if (to) { s->to = il2_hold(to); base = game_pos(to); q = turn_of(to); }
    else if ((s->boss = frost_bone(at, &s->bone)) >= 0 && frost_bone_at(s->boss, s->bone, &base, &q)) ;
    else { s->boss = -1; return; }
    s->in = qrot(inv(q), vsub(s->at, base));
    s->in_turn = qmul(inv(q), s->turn);
}
static int follow(Spear *s)                                  // 0: what it was in is gone
{
    V3 base; Q4 q;
    if (s->to) { void *t = il2_held(s->to); if (!il2_alive(t)) return 0; base = game_pos(t); q = turn_of(t); }
    else if (s->boss >= 0) { if (!frost_bone_at(s->boss, s->bone, &base, &q)) return 0; }
    else return 1;
    s->at = vadd(base, qrot(q, s->in));
    s->turn = qmul(q, s->in_turn);
    return 1;
}
static void end(Spear *s) { drop(&s->go); drop(&s->line); if (s->to) il2_drop(s->to); memset(s, 0, sizeof *s); }

// ---- mine ----

static void lose(int k) { end(&mine[k]); next[k] = now_s() + RELOAD; if (!mine[!k].on) forget_titans(); }

static void fire(int k, V3 hand, Q4 q)
{
    fair_shot("a thunder spear");
    if (fair_counts()) return;                               // it only flies when its kills don't count
    Spear *s = &mine[k];
    if (!mine[!k].on) remember_titans();
    s->on = 1; s->at = seat(hand, q); s->turn = q; s->vel = vmul(ahead(q), SPEED); s->until = now_s() + 5; s->boss = -1;
    full[k] = 0;
    if (!show(&s->go, M_TSPEAR, s->at, q)) { end(s); return; }
    leaves(s->at, s->vel);
    buzz(k, 1, .12f);
    net_msg(1, 0, "spear", "vvi", s->at, s->vel, k);
}

static void my_spear(int k, V3 hand, Q4 q, float dt)
{
    Spear *s = &mine[k];
    if (now_s() > s->until || mods_locked() || im_dead() || (s->stuck && !follow(s))) { lose(k); net_msg(1, 0, "spearhit", "vfi", (V3){ 0, 0, 0 }, 0., k); return; }
    if (!s->stuck) {
        s->vel.y -= DROP * dt;
        V3 way = vmul(s->vel, dt), step;                     // in steps of at most half a metre, so it can't jump through a titan
        int steps = (int)(vlen(way) / .5f) + 1, titan = 0, hit = 0;
        void *to = 0;
        if (steps > 12) steps = 12;
        step = vmul(way, 1.f / steps);
        int wall = s->gone > 2.5f && ray(s->at, way);        // not on the first metres, where your own hand is
        s->gone += vlen(way);
        place_titans();
        for (int i = 0; i < steps && !hit; i++) {
            if (wall && ray(s->at, step)) { titan = titan_there(s->at, 1, &to); hit = 1; break; }
            s->at = vadd(s->at, step);
            hit = titan = titan_there(s->at, 0, &to);
        }
        s->turn = qlook(s->vel);
        if (!hit) trail(s, dt);
        else {
            stick(s, s->at, to, LASTS);
            lands(s->at, titan);
            buzz(k, .6f, .08f);
            net_msg(1, 0, "spearstuck", "vib", s->at, k, titan);
        }
    } else {
        V3 to = vunit(vsub(s->at, hand));
        float back = fmaxf(-vdot(speed[k], to), -vdot(speed[k], ahead(q)));
        if (now_s() - s->since > .2 && back < .6f) s->armed = 1;       // your arm coming back from the shot is not the pull
        if (s->armed && back > PULL) {
            V3 at = s->at;
            lose(k);
            bang(at, SHOWN);
            buzz(k, 1, .25f);
            net_msg(1, 0, "spearhit", "vfi", at, (double)SHOWN, k);
            blast(at);
            return;
        }
    }
    if (vdist(s->at, hand) > CORD) { lose(k); net_msg(1, 0, "spearhit", "vfi", (V3){ 0, 0, 0 }, 0., k); return; }
    show(&s->go, M_TSPEAR, s->at, s->turn);
    rope(s, drum(hand, q));
}

static void change(void)
{
    static double told;
    if (!out && pr_get("own_spear") != 1) { if (now_s() > told) { told = now_s() + 20; tell("Buy the thunder spears in the shop first"); } return; }
    if (!out && mods_locked()) { mods_say_locked(); return; }
    if (!out && !fair_ready()) return;
    out = !out;
    sfx_me("reload", .6f);
    buzz(0, .8f, .15f); buzz(1, .8f, .15f);
}

/// While I wear them my blades are gone, also the ones the game puts there again. Afterwards everything is as it was.
static void sheath(void *pm)
{
    static int shown_before;
    if (!wears && !shown_before) return;                     // nothing to put back
    shown_before = wears;
    for (int i = 0; i < 4; i++) {
        void *b = il2_ref(pm, f_blades[i]);
        if (b != (blades[i] ? il2_held(blades[i]) : 0)) { il2_drop(blades[i]); blades[i] = il2_alive(b) ? il2_hold(b) : 0; was[i] = 0; }
        if (!il2_alive(b)) continue;
        unsigned char on = !wears;
        void *a[] = { &on };
        if (wears) { if (yes(m_active, b)) { was[i] = 1; if (i % 2 == 0) was[i + 1] = 0; il2_call(m_on, b, a); } }
        else if (was[i]) { was[i] = 0; if (!s_empty[i / 2] || !il2_sbool(s_empty[i / 2])) il2_call(m_on, b, a); }
    }
}

// ---- the others' ----

static Spear *slot(int actor, int hand) { for (int i = 0; i < 24; i++) if (others[i].on && others[i].actor == actor && others[i].hand == hand) return &others[i]; return 0; }
static int fine(V3 a) { return isfinite(a.x) && isfinite(a.y) && isfinite(a.z) && vlen(a) < 1e5f; }

void spear_seen(int actor, V3 at, V3 vel, int hand)
{
    if (!fine(at) || !fine(vel)) return;
    Spear *s = slot(actor, hand);
    if (s) end(s);
    for (int i = 0; i < 24 && !s; i++) if (!others[i].on) s = &others[i];
    if (!s) return;
    if (vlen(vel) > 150) vel = vmul(vunit(vel), 150);
    s->on = 1; s->actor = actor; s->hand = hand; s->at = at; s->vel = vel; s->turn = qlook(vel); s->until = now_s() + 5; s->boss = -1;
    leaves(at, vel);
}
void spear_seen_stuck(int actor, V3 at, int hand, int known, int titan)
{
    Spear *s = slot(actor, hand);
    if (!s || !fine(at) || s->stuck) return;
    void *to = 0;
    if (titan) {
        remember_titans(); place_titans();
        titan_there(vadd(at, vmul(vunit(s->vel), known ? .42f : 0)), 0, &to);
        if (to) { uint32_t h = il2_hold(to); if (!mine[0].on && !mine[1].on) forget_titans(); to = il2_held(h); stick(s, vadd(at, vmul(vunit(s->vel), known ? .42f : 0)), to, LASTS + 2); il2_drop(h); lands(at, 1); return; }
        if (!mine[0].on && !mine[1].on) forget_titans();
    }
    stick(s, vadd(at, vmul(vunit(s->vel), known ? .42f : 0)), 0, known ? LASTS + 2 : 2);       // an older version: it goes away by itself
    lands(at, titan);
}
void spear_seen_hit(int actor, V3 at, float r, int hand)
{
    Spear *s = slot(actor, hand);
    if (s) end(s);
    if (fine(at) && r > 0) bang(at, clampf(r, 1, 30));
}

static void bare(void)                                       // whoever wears them has no blades
{
    static double again;
    static int hid[24];
    if (now_s() < again) return;
    again = now_s() + .5;
    int any = 0;
    for (int i = 0; i < 24; i++) any |= hid[i];
    for (int i = 0; i < people_n; i++) any |= people[i].spears && !people[i].mine;
    if (!any || !in_room) return;
    int now_hid[24] = { 0 }, n = 0;
    void *arr = all_of(t_look, 2);
    for (int i = 0; i < il2_count(arr); i++) {
        void *nc = il2_items(arr)[i], *view = il2_alive(nc) ? il2_call(m_view, nc, 0) : 0, *who = il2_alive(view) ? il2_call(m_owner, view, 0) : 0;
        int k = who ? person_of(UNBOX(who, int32_t)) : -1, before = 0;
        if (k < 0 || people[k].mine) continue;
        for (int j = 0; j < 24; j++) before |= hid[j] == people[k].actor;
        if (!people[k].spears && !before) continue;
        unsigned char on = !people[k].spears, all = 1;
        for (int h = 0; h < 2; h++) {
            void *b = il2_ref(nc, f_nblade[h]), *a[] = { t_rend, &all }, *rs = il2_alive(b) ? il2_call(m_kids, b, a) : 0;
            for (int j = 0; j < il2_count(rs); j++) { void *c[] = { &on }; il2_call(m_rend_on, il2_items(rs)[j], c); }
        }
        if (!on && n < 24) now_hid[n++] = people[k].actor;
    }
    memcpy(hid, now_hid, sizeof hid);
}

static void their_spears(float dt)
{
    for (int i = 0; i < 24; i++) {
        int k = theirs[i].actor ? person_of(theirs[i].actor) : -1;
        if (theirs[i].actor && (k < 0 || !people[k].spears)) { for (int h = 0; h < 2; h++) { drop(&theirs[i].r[h].frame); drop(&theirs[i].r[h].full); } theirs[i].actor = 0; }
    }
    for (int i = 0; i < people_n; i++) {
        if (people[i].mine || !people[i].spears) continue;
        int k = -1;
        for (int j = 0; j < 24; j++) if (theirs[j].actor == people[i].actor) k = j;
        for (int j = 0; j < 24 && k < 0; j++) if (!theirs[j].actor) { k = j; memset(&theirs[j], 0, sizeof theirs[j]); theirs[j].actor = people[i].actor; }
        if (k < 0) continue;
        for (int h = 0; h < 2; h++) { V3 at = { 0, 0, 0 }; Q4 q = { 0, 0, 0, 1 }; int here = person_hand(i, h, &at, &q); handle(&at, &q); rack(&theirs[k].r[h], here, !slot(people[i].actor, h), at, q); }
    }
    bare();
    for (int i = 0; i < 24; i++) {
        Spear *s = &others[i];
        if (!s->on) continue;
        if (now_s() > s->until || (s->stuck && !follow(s))) { end(s); continue; }
        if (!s->stuck) { s->vel.y -= DROP * dt; s->gone += vlen(s->vel) * dt; s->at = vadd(s->at, vmul(s->vel, dt)); s->turn = qlook(s->vel); trail(s, dt); }
        show(&s->go, M_TSPEAR, s->at, s->turn);
        int p = person_of(s->actor);
        V3 at; Q4 q;
        if (p >= 0 && person_hand(p, s->hand, &at, &q)) { handle(&at, &q); rope(s, drum(at, q)); } else drop(&s->line);
    }
}

// ---- every frame ----

void spears_tick(float dt)
{
    void *pm = game_player();
    V3 hand[2], eye;
    Q4 q[2];
    static double told;
    if (now_s() > told) { told = now_s() + .5; if (in_room) publish_int("dgSpear", wears); }
    their_spears(dt);
    if (!pm || !hand_at(0, &hand[0], &q[0]) || !hand_at(1, &hand[1], &q[1]) || !my_head(&eye, 0)) return;
    int dead = dead_or_grabbed(), menu = menu_open();
    static const int stick_[2] = { B_LSTICK, B_RSTICK }, grip_[2] = { B_LGRIP, B_RGRIP }, fire_[2] = { B_Y, B_B };
    static int was_down[2];
    for (int k = 0; k < 2; k++) {
        V3 from = vsub(hand[k], eye), v = dt > .001f ? vmul(vsub(from, last[k]), 1 / dt) : (V3){ 0, 0, 0 };
        last[k] = from;
        speed[k] = vlerp(speed[k], vlen(v) > 14 ? (V3){ 0, 0, 0 } : v, .5f);       // that fast: I was turned or put somewhere else
        if (dead || menu || !game_button(stick_[k]) || !game_button(grip_[k])) held[k] = 0;
        else if (held[k] >= 0 && (held[k] += dt) > HOLD) { held[k] = -1; change(); }
    }
    if (out && mods_locked()) { mods_say_locked(); out = 0; }
    if (out && pr_get("own_spear") != 1) out = 0;
    wears = out && !im_dead() && (!inside() || (dungeon_fight() && arms_mine() == 0));
    sheath(pm);
    void *sword = il2_ref(pm, f_sword);
    for (int k = 0; k < 2; k++) {
        int here = wears && (!k || !il2_alive(sword) || yes(m_hier, sword));       // the right one is away while the flare gun is out
        V3 at = hand[k];
        Q4 turn = q[k];
        handle(&at, &turn);
        int ready = !mine[k].on && now_s() > next[k], down = game_button(fire_[k]), press = down && !was_down[k];
        was_down[k] = down;
        if (ready && !full[k]) { full[k] = 1; if (here) { sfx_me("reload", .25f); buzz(k, .25f, .05f); } }
        rack(&racks[k], here, ready, at, turn);
        if (here && !dead && !menu) {
            if (vdot(speed[k], ahead(turn)) > JOLT) jolted[k] = now_s();
            if (press) pressed[k] = now_s();
            if (now_s() - jolted[k] < .3 && now_s() - pressed[k] < .3) { pressed[k] = -9; if (ready) fire(k, at, turn); }
        }
        if (mine[k].on) my_spear(k, at, turn, dt);
    }
}

void spears_rebuild(void)                                    // other graphics: they are built again
{
    for (int k = 0; k < 2; k++) { drop(&racks[k].frame); drop(&racks[k].full); }
    for (int i = 0; i < 24; i++) for (int h = 0; h < 2; h++) { drop(&theirs[i].r[h].frame); drop(&theirs[i].r[h].full); }
}
