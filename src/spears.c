// The thunder spears, the same as in the PC mod (Spears.cs). While you have them, the box of the blades at each hip wears a holder (holder.bin,
// made by tools/holder.py): three spears on the outer side of it. Press the grip with a hand at them: that hand takes one, and it hangs in a frame under its handle. The blades stay. Press the grip of that hand twice: its spear
// flies to where the game's own reticle of that hand is and sticks where it hits, with a cord to your hand. It explodes when you pull that hand
// back, also while it still flies, and only what is close to a nape is hurt. At the end of its cord (110 metres, more with the upgrades) it
// explodes by itself. For the next one you reach to your hip again. A refill station of the game gives three on each side again.
#include "kit.h"
#include "games.h"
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
#include "mountain.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "rebels.h"
#include "sfx.h"
#include "shigan.h"
#include "titans.h"
#include "vec.h"
#include "world.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SPEED 90.f
#define SHOWN 11.5f
#define TWICE .35                                            // two presses of the grip
#define REACH .28f                                           // a hand at the spears on the hip
#define MOST 3
#define RANGE_COST 2000
#define RANGE_LEVELS 5
#define LINKS 8
#define FLIES 20.
#define LASTS 40.
#define DEEP .42f                                             // from its middle to what it sticks in: the rest of it is inside
#define SEES (~0xC804)                                       // the layers the game's reticle stops at. Not 2 (zones nobody sees), 11, 14 (me) and 15
#define UNDER .135f
#define PULL 1.5f                                            // metres a second your hand has to go back
#define TARGETS 48
enum { B_LGRIP = 0x4000, B_RGRIP = 0x400000 };

typedef struct {
    uint32_t go, line[LINKS], to, part;                             // to: the limb or wall it is in, and part: what is solid of that
    V3 at, vel, in; Q4 turn, in_turn;
    double until, since;
    float gone;
    int on, stuck, armed, falls, boss, bone, actor, hand;
} Spear;
typedef struct { uint32_t clamp, frame, full; void *in[3]; } Rack;       // in: the hand they are a part of
static Spear mine[2], others[24];
static Rack racks[2];
typedef struct { uint32_t go[MOST], holder; void *in[MOST], *holder_in; } Hip;        // the holder on the box of the blades, and the spears in it
static struct { int actor; Rack r[2]; Hip hip[2]; } theirs[24];
static Hip hips[2];
static double pressed[2] = { -9, -9 }, next_tell;
static void *f_leg[2], *m_leg_hit;
#define DAMAGE 1000                                          // what a spear does to what it hurts, shown like a cut of that strength
static float shift[2] = { -1, -1 };
static V3 last[2], speed[2], hip_at[2], hip_base[2];
static Q4 hip_turn[2] = { { 0, 0, 0, 1 }, { 0, 0, 0, 1 } };
static int dbg_why;
static int count[2] = { MOST, MOST }, on[2], wears;      // count: what hangs at the hips. on: a spear hangs under the handle of this hand. wears: a hand has one, or one of mine is on its way
static void *f_sword, *f_eye, *f_handle[2], *f_holder[2], *f_nholder[2], *t_filter, *t_collider, *t_refill[2], *m_mesh, *m_bounds, *m_part, *m_rend_is, *m_col_bounds, *m_on, *m_active, *m_hier, *m_rot, *m_rays, *m_find_id, *m_trigger, *m_tag, *m_enabled, *m_name, *m_root, *m_in_parent, *m_radius, *m_go, *m_up, *t_titan[8], *f_dead[4], *f_hands[2], *f_body, *t_gh, *f_reticle, *f_menu, *t_boss[2], *f_nape, *m_nape_hit, *m_damage, *t_rend, *m_kids;

int spears_used(void) { return pr_get("off_spears") != 1; }
/// I can use them: they are mine and switched on, or the game Fight for Shiganshina lends them to me.
static int have_them(void) { return (pr_get("own_spear") == 1 && spears_used()) || shigan_on(); }
static void tell_counts(void);
static void refill_side(int k)
{
    if (count[k] >= MOST) return;
    count[k] = MOST;
    sfx_me("reload", .6f);
    buzz(k, .6f, .12f);
    tell(count[0] == MOST && count[1] == MOST ? "Thunder spears: 3 on each side again" : "Thunder spears: 3 on this side again");
    tell_counts();
}
static void refill(void) { refill_side(0); refill_side(1); }
void spears_refill(void) { refill(); }
/// The game has just filled the gas and the blades of a hand at a refill station: the spears of that side come with them. Only for my own swords: they are in my hands.
static void restocked(void *sword, int k)
{
    V3 hand; Q4 q;
    void *tr = il2_alive(sword) ? game_transform(sword) : 0;
    if (!have_them() || !tr || !hand_at(k, &hand, &q) || vdist(game_pos(tr), hand) > 1.5f) return;
    refill_side(k);
}
static void (*old_restock[4])(void *, void *);
static void on_restock0(void *t, void *m) { old_restock[0](t, m); restocked(t, 0); }
static void on_restock1(void *t, void *m) { old_restock[1](t, m); restocked(t, 1); }
static void on_restock2(void *t, void *m) { old_restock[2](t, m); restocked(t, 0); }
static void on_restock3(void *t, void *m) { old_restock[3](t, m); restocked(t, 1); }
/// The game takes the newest place of the hands just before the picture. After that nothing moves any more: the last moment for the cords.
static double pictured;
static void (*old_picture)(void *, void *);
static void on_picture(void *t, void *m) { old_picture(t, m); pictured = 0; spears_late(); pictured = now_s(); }

int spears_start(void)
{
    void *pm = il2_class("", "PlayerManager"), *v = il2_class("", "StaticVariables"), *go = il2_class("UnityEngine", "GameObject"), *re = il2_class("UnityEngine", "Renderer");
    (void)v; (void)re;
    f_sword = il2_field(pm, "rightSword"); f_eye = il2_field(pm, "centerEyeAnchor");
    f_handle[0] = il2_field(pm, "leftSwordHandle"); f_handle[1] = il2_field(pm, "rightSwordHandle"); f_holder[0] = il2_field(pm, "leftHolder"); f_holder[1] = il2_field(pm, "rightHolder");
    m_on = il2_method(go, "SetActive", 1, "Boolean"); m_active = il2_method(go, "get_activeSelf", 0, 0); m_hier = il2_method(go, "get_activeInHierarchy", 0, 0);
    m_rot = il2_method(il2_class("UnityEngine", "Transform"), "get_rotation", 0, 0);
    void *co = il2_class("UnityEngine", "Component"), *col = il2_class("UnityEngine", "Collider"), *ob = il2_class("UnityEngine", "Object"), *tr = il2_class("UnityEngine", "Transform"), *gh = il2_class("", "GrapplingHook");
    m_rays = il2_method(il2_class("UnityEngine", "Physics"), "RaycastAll", 5, "Vector3,Vector3,Single,Int32"); m_find_id = il2_method(ob, "FindObjectFromInstanceID", 1, 0);
    m_trigger = il2_method(col, "get_isTrigger", 0, 0); m_enabled = il2_method_or(col, "get_enabled", 0, "UnityEngine.Collider::get_enabled", IC_GETBOOL); m_radius = il2_method(il2_class("UnityEngine", "SphereCollider"), "get_radius", 0, 0);
    m_tag = il2_method(co, "get_tag", 0, 0); m_name = il2_method(ob, "get_name", 0, 0); m_root = il2_method(tr, "get_root", 0, 0); m_up = il2_method(tr, "get_parent", 0, 0);
    m_in_parent = il2_method(co, "GetComponentInParent", 1, "Type"); m_go = il2_method(co, "get_gameObject", 0, 0);
    static const char *const titans[8] = { "TitanAI_Multi", "CrawlerAIMulti", "TitanAI", "CrawlerAI", "NetworkArmouredTitanController", "FemaleControllerMulti", "NetworkEnemyController", "WarhammerController" };
    for (int i = 0; i < 8; i++) {
        void *k = il2_class(i == 7 ? "Prefabs.WarhammerTitan.Scripts" : "", titans[i]);
        t_titan[i] = il2_held(il2_hold(il2_type(k)));
        if (i < 4) f_dead[i] = il2_field(k, i < 2 ? "titanKilled" : "trigger");
    }
    f_hands[0] = il2_field(pm, "leftHandAnchor"); f_hands[1] = il2_field(pm, "rightHandAnchor"); f_body = il2_field(pm, "player"); f_menu = il2_field(pm, "menu");
    t_gh = il2_held(il2_hold(il2_type(gh))); f_reticle = il2_field(gh, "leftReticle");
    void *arm = il2_class("", "NetworkArmouredTitanController"), *war = il2_class("Prefabs.WarhammerTitan.Scripts", "WarhammerController"), *nc = il2_class("", "NetworkCosmetics");
    t_boss[0] = il2_held(il2_hold(il2_type(arm))); t_boss[1] = il2_held(il2_hold(il2_type(war)));
    f_nape = il2_field(arm, "nape"); f_leg[0] = il2_field(arm, "leftLeg"); f_leg[1] = il2_field(arm, "rightLeg"); m_leg_hit = il2_method(arm, "LegStrike", 2, 0); m_nape_hit = il2_method(arm, "NapeHit", 1, 0); m_damage = il2_method(war, "DamageTaken", 3, 0);
    t_rend = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer")))); m_kids = il2_method(go, "GetComponentsInChildren", 2, "Type");
    (void)nc;
    void *na = il2_class("", "NetworkAssign");
    f_nholder[0] = il2_field(na, "leftHolder"); f_nholder[1] = il2_field(na, "rightHolder");
    t_filter = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshFilter")))); t_collider = il2_held(il2_hold(il2_type(col)));
    t_refill[0] = il2_held(il2_hold(il2_type(il2_class("", "Refills")))); t_refill[1] = il2_held(il2_hold(il2_type(il2_class("", "NetworkRefills"))));
    m_mesh = il2_method(il2_class("UnityEngine", "MeshFilter"), "get_sharedMesh", 0, 0); m_bounds = il2_method(il2_class("UnityEngine", "Mesh"), "get_bounds", 0, 0);
    m_part = il2_method(co, "GetComponent", 1, "Type"); m_rend_is = il2_method(re, "get_enabled", 0, 0);
    m_col_bounds = il2_method(col, "get_bounds", 0, 0);
    static const char *const swords[4] = { "LeftSword", "RightSword", "NetworkLeftSword", "NetworkRightSword" };
    static void *const mine_[4] = { on_restock0, on_restock1, on_restock2, on_restock3 };
    for (int i = 0; i < 4; i++) { void *k = il2_class("", swords[i]); if (k && il2_method(k, "GasRestocked", 0, 0)) hook(k, "GasRestocked", 0, mine_[i], &old_restock[i]); }      // a refill station fills the spears with the gas and the blades
    return hook(il2_class("", "OVRCameraRig"), "OnBeforeRenderCallback", 0, on_picture, &old_picture);       // the blades stay, and so do the game's own buttons for them
}

int spears_range_level(void) { int n = pr_get("spear_range"); return n < 0 ? 0 : n > RANGE_LEVELS ? RANGE_LEVELS : n; }
int spears_range(void) { return 110 + 10 * spears_range_level(); }       // how long the cord is: there it explodes by itself
void spears_buy_range(void)
{
    if (pr_get("own_spear") != 1) { note("Buy the thunder spears first"); return; }
    if (spears_range_level() >= RANGE_LEVELS) { note("The cord is as long as it gets: %d metres", spears_range()); return; }
    if (!pr_spend(RANGE_COST)) return;
    pr_put("spear_range", spears_range_level() + 1);
    note("A longer cord: your thunder spears fly %d metres now", spears_range());
}
void spears_switch(void)
{
    int off = spears_used();
    pr_put("off_spears", off);
    pr_save(1);
    note(!off ? "Thunder spears are on: they hang at your hips" : shigan_on() ? "They stay while you need them here, and are off after that" : "Thunder spears are off");
}
int spears_left(int right) { return count[right != 0]; }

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
static V3 seat(V3 hand, Q4 q) { return vadd(hand, qrot(q, (V3){ 0, -UNDER, 0 })); }       // its middle is right under the middle of the grip
static Q4 looks_(Q4 q) { return qmul(q, qturn(40, 0, 0)); }      // the blade looks up from the hand, the spear looks where the hand does
static V3 drum(V3 hand, Q4 q) { return vadd(seat(hand, q), qrot(looks_(q), (V3){ 0, .079f, -.3f })); }      // the reel on the cradle (REEL in holder.py)
/// The same turn, brought to look along `way` the shortest way round: it keeps what is up.
static Q4 towards(Q4 q, V3 way)
{
    V3 f = qrot(q, (V3){ 0, 0, 1 });
    way = vunit(way);
    Q4 d = { f.y * way.z - f.z * way.y, f.z * way.x - f.x * way.z, f.x * way.y - f.y * way.x, 1 + vdot(f, way) };
    float l = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z + d.w * d.w);
    if (d.w < .01f || l < .01f) return q;
    return qmul((Q4){ d.x / l, d.y / l, d.z / l, d.w / l }, q);
}
static void hang(uint32_t *h, void **in, int which, const char *name, V3 at, Q4 q, void *on);
/// Something I wear is a part of the hand, so that it moves with it in the same moment, however fast that is.
static void worn(uint32_t *h, void **in, int model, V3 at, Q4 q, void *on)
{
    int fresh = !*h || !il2_alive(il2_held(*h));
    void *tr = show(h, model, at, q);
    if (!tr || !il2_alive(on) || (!fresh && *in == on)) return;
    tr_under(tr, on);
    *in = on;
}
/// points: where the spear looks. The cradle that grips it turns with it, in the swivel of the clamp on the handle.
static void rack(Rack *r, int here, int loaded, V3 hand, Q4 q, Q4 points, void *on)
{
    if (here) { hang(&r->clamp, &r->in[2], 2, "DoggoLeveling_tclamp", hand, q, on); hang(&r->frame, &r->in[0], 3, "DoggoLeveling_track", seat(hand, q), points, on); } else { drop(&r->clamp); drop(&r->frame); }
    if (here && loaded) worn(&r->full, &r->in[1], M_TSPEAR, seat(hand, q), points, on); else drop(&r->full);
}
static void leaves(V3 at, V3 vel)
{
    sfx("launch", at, .7f, 14, 1.3f);
    for (int i = 0; i < 5; i++) air_smoke(at, vadd(vmul(vel, .02f + .03f * i), rball()), .5f, .6f, 0xE4E0D8A0);
}
static void trail(Spear *s, float dt) { if (s->gone > 2 && rnd(0, 1) < dt * 60) air_smoke(vsub(s->at, vmul(vunit(s->vel), .7f)), vmul(s->vel, .02f), .45f, .7f, 0xDCD8D080); }
static void lands(V3 at, int titan) { sfx(titan ? "splat" : "tink", at, .9f, 16, titan ? .7f : .6f); }
static void no_rope(Spear *s) { for (int i = 0; i < LINKS; i++) drop(&s->line[i]); }
/// The cord: it hangs a little between the hand and the spear, in eight pieces.
static void rope(Spear *s, V3 hand)
{
    V3 way = vsub(vsub(s->at, vmul(ahead(s->turn), .7f)), hand), from = hand;
    float far = vlen(way), sag = fminf(.035f * far, 1.2f), wide = 1 + far * .02f;       // far away it would be too thin to see
    if (far < .2f) { no_rope(s); return; }
    for (int i = 0; i < LINKS; i++) {
        float t = (i + 1.f) / LINKS;
        V3 to = vup(vadd(hand, vmul(way, t)), -sag * 4 * t * (1 - t));
        void *tr = show(&s->line[i], M_TCORD, from, qlook(vsub(to, from)));
        if (tr) game_scale(tr, (V3){ wide, wide, vdist(to, from) });
        from = to;
    }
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

static int says(void *m, void *o) { void *r = m && o ? il2_call(m, o, 0) : 0; return r && UNBOX(r, unsigned char); }
static float reach_of(void *tr, V3 middle, V3 way) { return vdist(tr_point(tr, way), middle); }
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
/// Is it a part of a titan or a boss? 2: of a boss of this mod. gone: one that is dead or not there for me now.
static int titan_part(void *c, int *gone)
{
    *gone = 0;
    for (int i = 0; i < 8; i++) {
        void *a[] = { t_titan[i] }, *t = t_titan[i] && m_in_parent ? il2_call(m_in_parent, c, a) : 0;
        if (!il2_alive(t)) continue;
        if (i < 4) *gone = (titans_hidden() && !mountain_is(t)) || (f_dead[i] && (i < 2 ? il2_bool(t, f_dead[i]) : il2_int(t, f_dead[i]) == 5));
        return 1;
    }
    void *n = il2_is(c, "CapsuleCollider") && m_name ? il2_call(m_name, c, 0) : 0;
    return n && il2_text_is(n, "body") ? 2 : 0;              // see boss_bar()
}
/// The bosses of this mod are solid in the shape of tubes, and their skin lies a bit further in: so far it goes on. The object itself is stretched: 1 wide and 2 high.
static V3 deeper(void *tr, V3 at, V3 dir)
{
    V3 middle = game_pos(tr), up = vunit(vsub(tr_point(tr, (V3){ 0, 1, 0 }), middle));
    float wide = .5f * reach_of(tr, middle, (V3){ 1, 0, 0 }), half = fmaxf(0, reach_of(tr, middle, (V3){ 0, 1, 0 }) - wide);
    V3 in = vsub(vadd(middle, vmul(up, clampf(vdot(vsub(at, middle), up), -half, half))), at);
    return vadd(at, vadd(vmul(vunit(in), fminf(wide * .3f, .8f)), vmul(dir, fminf(wide * .3f, .4f))));
}
/// What it hits first on this bit of the way, and is that a titan? back: so much of the way behind it is looked at again, for a limb that came to where it was.
/// Only what one can see counts: not me, not the zones titans see and grab you with, nor those who are dead or gone. what: the solid thing, if it is one.
static int hits(V3 from, V3 way, float back, V3 *at, int *titan, void **what)
{
    *at = from; *titan = 0; *what = 0;
    float far = vlen(way), first = 1e9f;
    if (far < 1e-4f) return 0;
    V3 dir = vunit(way), start = vsub(from, vmul(dir, back));
    float all = far + back;
    int layers = SEES, with_triggers = 2;
    void *body = go_transform(il2_ref(game_player(), f_body)), *me = body ? il2_call(m_root, body, 0) : 0;
    void *a[] = { &start, &dir, &all, &layers, &with_triggers }, *found = m_rays ? il2_call(m_rays, 0, a) : 0;
    const char *hit = found ? (const char *)il2_items(found) : 0;
    for (int i = 0; i < il2_count(found); i++, hit += 44) {  // a RaycastHit: place, direction, face, distance, two numbers for the picture, and the number of what it hit
        float dist = ((const float *)hit)[7];
        if (dist >= first) continue;
        void *n[] = { (void *)(hit + 40) }, *c = il2_call(m_find_id, 0, n), *tr = il2_alive(c) ? game_transform(c) : 0;
        if (!tr || (me && il2_call(m_root, tr, 0) == me)) continue;
        int gone, part = titan_part(c, &gone);
        if (gone) continue;
        if (says(m_trigger, c)) { void *tag = part && m_tag ? il2_call(m_tag, c, 0) : 0; if (!tag || !il2_text_is(tag, "Enemy")) continue; }      // his legs are triggers too, but those have the name of a part of him
        if (il2_is(c, "SphereCollider") && m_radius) { void *r = il2_call(m_radius, c, 0); if (r && UNBOX(r, float) * reach_of(tr, game_pos(tr), (V3){ 1, 0, 0 }) > 6) continue; }      // around a place where titans come
        first = dist; *titan = part; *what = c;
        *at = *(const V3 *)hit;
    }
    if (dungeon_fight() || rebels_here()) {                  // these have nothing solid
        V3 end = *what ? *at : vadd(from, way);
        int steps = (int)clampf(vdist(from, end) / .3f + 1, 1, 1700);
        for (int i = 1; i <= steps; i++) {
            V3 p = vlerp(from, end, i / (float)steps);
            if (!dungeon_touches(p) && !(rebels_here() && rebels_touches(p))) continue;
            *at = vadd(p, vmul(dir, .35f)); *titan = 1; *what = 0;
            return 1;
        }
    }
    if (*what && *titan == 2) *at = deeper(game_transform(*what), *at, dir);
    return *what != 0;
}

/// Only what has its nape close to it is hurt.
/// The Female Titan: the part of her it went off at, like a cut there.
static void female(V3 at, int damage)
{
    static void *t_part, *f_her, *f_where;
    static int looked;
    if (!looked++) { void *k = il2_class("", "FemaleBodyStrikeMulti"); if (k) { t_part = il2_held(il2_hold(il2_type(k))); f_her = il2_field(k, "femaleControllerMulti"); f_where = il2_field(k, "location"); } }
    if (!t_part || !f_her || !f_where) return;
    void *arr = all_of(t_part, 1), *best = 0;
    float near = 3.5f;
    for (int i = 0; i < il2_count(arr); i++) {
        void *p = il2_items(arr)[i], *tr = il2_alive(p) ? game_transform(p) : 0;
        if (!tr) continue;
        float d = vdist(game_pos(tr), at);
        if (d < near) { near = d; best = p; }
    }
    void *her = best ? il2_ref(best, f_her) : 0;
    if (!il2_alive(her)) return;
    int where = il2_int(best, f_where);
    void *a[] = { net_int(where) }, *b[] = { net_int(damage), net_int(where) };
    photon_rpc(her, "BloodSpray_RPC", 0, a, 1);
    blade_number(damage);
    photon_rpc(her, "SwordStrike_RPC", 2, b, 2);
}
static void blast(V3 at)
{
    if (dungeon_fight()) { dungeon_thrown(at, 3.5f, DAMAGE, 2); return; }
    frost_speared(at, DAMAGE);
    int shigan = shigan_blast(at);                           // there the Armoured Titan has plates, and rules of his own
    void *all[TARGETS];
    int n = game_titans(all, TARGETS), damage = DAMAGE, one = -1;
    float best = 1e9f;                                       // no blast that kills all around: only the one whose nape it is closest to, and it has to be right at it
    for (int i = 0; i < n; i++) {
        float tall;
        V3 nape = titan_nape(all[i], &tall);
        float d = vdist(nape, at);
        if (il2_is(all[i], "CrawlerAIMulti") || il2_is(all[i], "CrawlerAI")) tall = fmaxf(fabsf(tall), 9);      // he lies on his belly, but he is just as big
        if (d < .85f + .1f * fabsf(tall) && d < best) { best = d; one = i; }
    }
    if (one >= 0 && game_cut(all[one], "spear")) { pr_most_hits("best_spear", 1); blade_number(DAMAGE); }
    n = shigan ? 0 : bosses(0, all, 8);
    for (int i = 0; i < n; i++) {
        if (il2_alive(il2_ref(all[i], f_nape)) && vdist(boss_middle(0, all[i]), at) < 4) { void *a[] = { &damage }; il2_call(m_nape_hit, all[i], a); continue; }
        int leg = -1;                                        // else the leg it went off at: the game shows the number itself
        float near = 4;
        for (int k = 0; k < 2; k++) { void *l = f_leg[k] ? il2_ref(all[i], f_leg[k]) : 0; if (!il2_alive(l)) continue; float d = vdist(game_pos(go_transform(l)), at); if (d < near) { near = d; leg = k; } }
        if (leg >= 0 && m_leg_hit) { void *a[] = { &leg, &damage }; il2_call(m_leg_hit, all[i], a); }
    }
    female(at, damage);
    n = bosses(1, all, 8);                                   // she has no nape: anywhere on her
    for (int i = 0; i < n; i++) if (vdist(boss_middle(1, all[i]), at) < 6.8f) { void *a[] = { &at, &damage, game_transform(all[i]) }; il2_call(m_damage, all[i], a); }
}

// ---- in the thing it hit ----

static Q4 inv(Q4 q) { return (Q4){ -q.x, -q.y, -q.z, q.w }; }
static Q4 turn_of(void *tr) { void *r = tr ? il2_call(m_rot, tr, 0) : 0; return r ? UNBOX(r, Q4) : (Q4){ 0, 0, 0, 1 }; }
static void stick(Spear *s, V3 at, void *what, double lasts)
{
    s->turn = qlook(s->vel);
    s->at = vsub(at, vmul(ahead(s->turn), DEEP));
    s->stuck = 1; s->since = now_s(); s->until = now_s() + lasts;
    s->boss = -1; s->to = s->part = 0;
    V3 base; Q4 q;
    void *to = il2_alive(what) ? game_transform(what) : 0;
    if (to) { s->to = il2_hold(to); s->part = il2_hold(what); base = game_pos(to); q = turn_of(to); }
    else if ((s->boss = frost_bone(at, &s->bone)) >= 0 && frost_bone_at(s->boss, s->bone, &base, &q)) ;
    else { s->boss = -1; return; }
    s->in = qrot(inv(q), vsub(s->at, base));
    s->in_turn = qmul(inv(q), s->turn);
}
static int follow(Spear *s)                                  // 0: what it was in is gone
{
    V3 base; Q4 q;
    if (s->to) { void *t = il2_held(s->to), *p = il2_held(s->part); if (!il2_alive(t) || !il2_alive(p) || !yes(m_hier, il2_call(m_go, t, 0)) || (m_enabled && !says(m_enabled, p))) return 0; base = game_pos(t); q = turn_of(t); }
    else if (s->boss >= 0) { if (!frost_bone_at(s->boss, s->bone, &base, &q)) return 0; }
    else return 1;
    s->at = vadd(base, qrot(q, s->in));
    s->turn = qmul(q, s->in_turn);
    return 1;
}
static void let_go(Spear *s) { if (s->to) il2_drop(s->to); if (s->part) il2_drop(s->part); s->to = s->part = 0; s->boss = -1; }
static void end(Spear *s) { drop(&s->go); no_rope(s); let_go(s); memset(s, 0, sizeof *s); }
/// What it was in is not there any more. A boss that goes takes it along into the ground: then it comes loose down there, with nothing below it, and has to be on the ground.
static void fall(Spear *s)
{
    V3 at;
    int titan;
    void *what;
    let_go(s); s->stuck = s->armed = 0; s->falls = 1; s->vel = (V3){ 0, -.5f, 0 }; s->gone = 0; s->until = now_s() + FLIES;
    if (!hits(s->at, (V3){ 0, -400, 0 }, 0, &at, &titan, &what) && hits(vup(s->at, 80), (V3){ 0, -80, 0 }, 0, &at, &titan, &what)) s->at = vup(at, .3f);
}
/// One frame of its way, straight on, or down when it has come loose. 1: it hits something.
static int fly(Spear *s, float dt, V3 *at, int *titan, void **what)
{
    if (s->falls) s->vel.y -= 9.81f * dt;
    V3 way = vmul(s->vel, dt);
    if (hits(s->at, way, fminf(s->gone, 1), at, titan, what)) return 1;
    s->gone += vlen(way);
    s->at = vadd(s->at, way);
    if (!s->falls) { s->turn = qlook(s->vel); trail(s, dt); }
    return 0;
}

// ---- mine ----

static void tell_counts(void);
static void lose(int k) { end(&mine[k]); tell_counts(); }      // nothing comes by itself: for the next one you reach to your hip

/// Which way it has to fly from its frame to come to where the reticle of this hand is: the reticle lies on a straight line out of the hand, on the first thing there.
static V3 aim(int k, V3 tube)
{
    V3 from, at, way;
    Q4 q;
    int titan;
    void *what;
    if (!hand_at(k, &from, &q)) return (V3){ 0, 0, 1 };
    way = ahead(q);
    V3 to = vsub(hits(from, vmul(way, 500), 0, &at, &titan, &what) ? at : vadd(from, vmul(way, 200)), tube);
    return vdot(to, way) > 1.5f ? vunit(to) : way;
}

static void fire(int k, V3 hand, Q4 q)
{
    fair_shot("a thunder spear");
    if (!fair_ready() && now_s() > next_tell) { next_tell = now_s() + 4; tell("Thunder spears are off: %s. Start the game again", fair_why()); }
    if (fair_counts() || !fair_ready()) return;              // it only flies when its kills don't count
    Spear *s = &mine[k];
    on[k] = 0;                                               // what hangs at the hips stays as it is
    s->on = 1; s->at = seat(hand, q); s->vel = vmul(aim(k, s->at), SPEED); s->turn = qlook(s->vel); s->until = s->since = now_s(); s->until += FLIES; s->boss = -1;
    if (!show(&s->go, M_TSPEAR, s->at, s->turn)) { end(s); return; }
    leaves(s->at, s->vel);
    buzz(k, 1, .12f);
    net_msg(1, 0, "spear", "vvi", s->at, s->vel, k);
    tell_counts();
}

static void explode(int k)
{
    V3 at = mine[k].at;
    lose(k);
    bang(at, SHOWN);
    buzz(k, 1, .25f);
    net_msg(1, 0, "spearhit", "vfi", at, (double)SHOWN, k);
    blast(at);
}

/// Your hand goes back fast, away from the spear: that sets it off. From the moment it has left the handle.
static int pulled(int k, Spear *s, V3 hand, Q4 q)
{
    V3 to = vunit(vsub(s->at, hand));
    float back = fmaxf(-vdot(speed[k], to), -vdot(speed[k], ahead(q)));
    if (now_s() - s->since > .2 && back < .6f) s->armed = 1;           // a hand that still moves from the shot is not the pull
    return s->armed && back > PULL && !dead_or_grabbed();
}

static void my_spear(int k, V3 hand, Q4 q, float dt)
{
    Spear *s = &mine[k];
    if (im_dead() || (s->stuck && now_s() > s->until)) { lose(k); net_msg(1, 0, "spearhit", "vfi", (V3){ 0, 0, 0 }, 0., k); return; }
    if (s->stuck && !follow(s)) fall(s);
    if (!s->stuck) {
        V3 at;
        int titan;
        void *what;
        if (now_s() > s->until || s->gone >= spears_range()) { explode(k); return; }      // the cord is at its end
        if (!s->falls && pulled(k, s, hand, q)) { explode(k); return; }       // pulled back while it still flies
        if (fly(s, dt, &at, &titan, &what)) {
            if (s->falls) { s->at = at; explode(k); return; }
            stick(s, at, what, LASTS);
            lands(at, titan);
            buzz(k, .6f, .08f);
            net_msg(1, 0, "spearstuck", "vib", s->at, k, titan != 0);
        }
    } else if (pulled(k, s, hand, q)) { explode(k); return; }
    show(&s->go, M_TSPEAR, s->at, s->turn);
}

static void brushed(V3 at) { sfx("tink", at, 1, 40, .5f); for (int i = 0; i < 4; i++) air_smoke(at, vmul(vunit(rball()), 3), 1.2f, .7f, 0xDCD8D080); }
int spears_wiped(V3 at, float wide)
{
    int n = 0;
    for (int k = 0; k < 2; k++) {
        if (!mine[k].on || !mine[k].stuck || vdist(mine[k].at, at) > wide) continue;
        brushed(mine[k].at); lose(k); n++;
        buzz(k, .8f, .2f);
        net_msg(1, 0, "spearhit", "vfi", (V3){ 0, 0, 0 }, 0., k);
    }
    for (int i = 0; i < (int)(sizeof others / sizeof *others); i++) if (others[i].on && others[i].stuck && vdist(others[i].at, at) <= wide) brushed(others[i].at);      // gone when its owner says so
    return n;
}
/// 256: the hands are told one by one.
static void tell_counts(void)
{
    static int told;                                         // the others know my numbers
    if (!in_room) return;
    publish_int("dgSpear", wears);
    if (!have_them()) { if (told) publish_int("dgSpearN", 0); return; }       // not mine any more: no spears and no holder at my hips
    told = 1;
    publish_int("dgSpearN", count[0] + count[1] * 4 + (on[0] ? 16 : 0) + (on[1] ? 32 : 0) + (mine[0].on ? 64 : 0) + (mine[1].on ? 128 : 0) + 256);
}

/// A hand at a hip: it takes a spear from there, or hangs the one it has back.
static void take(int k, int hip)
{
    if (on[k]) {
        if (count[hip] >= MOST) hip = 1 - hip;
        if (count[hip] >= MOST) return;
        on[k] = 0; count[hip]++; dbg_why = 1;
        sfx_me("reload", .5f);
    }
    else if (mine[k].on) { if (now_s() > next_tell) { next_tell = now_s() + 5; tell("This hand still has a spear on its cord. Pull it back first"); } return; }
    else if (count[hip] <= 0) { if (now_s() > next_tell) { next_tell = now_s() + 5; tell("No spears left on this side. Go to a refill station"); } return; }
    else { on[k] = 1; count[hip]--; sfx_me("reload", .5f); }
    buzz(k, .7f, .12f);
    tell_counts();
}

// ---- under the handle ----

static int starts(void *str, const char *with)
{
    if (!str) return 0;
    int n = UNBOX(str, int32_t);
    const uint16_t *c = (const uint16_t *)((char *)str + 2 * sizeof(void *) + 4);
    for (int i = 0; with[i]; i++) if (i >= n || c[i] != (unsigned char)with[i]) return 0;
    return 1;
}
typedef struct { V3 middle, half; } Box;
#define FINE 13
#define USUAL .0534f        // of the game's own handle: when it cannot be measured
/// How far under the grip the frame hangs: at the lowest point of the handle that one sees. The frame begins 2.6 cm under the middle of the grip by itself.
static float shift_of(int k)
{
    if (shift[k] >= 0) return shift[k];
    void *pm = game_player(), *h = pm && f_handle[k] ? il2_ref(pm, f_handle[k]) : 0;
    V3 at; Q4 q;
    if (!il2_alive(h) || !hand_at(k, &at, &q)) return USUAL;
    handle(&at, &q);
    float low = 0;
    int any = 0;
    unsigned char hidden_too = 0;
    void *a[] = { t_filter, &hidden_too }, *found = t_filter && m_kids && m_mesh && m_bounds && m_part ? il2_call(m_kids, h, a) : 0;
    for (int i = 0; i < il2_count(found); i++) {
        void *mf = il2_items(found)[i], *mesh = il2_alive(mf) ? il2_call(m_mesh, mf, 0) : 0, *r[] = { t_rend }, *rend = il2_alive(mesh) ? il2_call(m_part, mf, r) : 0;
        if (!il2_alive(rend) || (m_rend_is && !says(m_rend_is, rend)) || starts(m_name ? il2_call(m_name, mf, 0) : 0, "DoggoLeveling")) continue;
        void *b = il2_call(m_bounds, mesh, 0), *tr = game_transform(mf);
        if (!b || !tr) continue;
        Box box = UNBOX(b, Box);
        for (int c = 0; c < FINE * FINE * FINE; c++) {       // all through its box, not only the corners: those are at its two ends, further from the grip than what counts
            float fx = c % FINE * 2.f / (FINE - 1) - 1, fy = c / FINE % FINE * 2.f / (FINE - 1) - 1, fz = c / (FINE * FINE) * 2.f / (FINE - 1) - 1;
            V3 p = tr_point(tr, (V3){ box.middle.x + fx * box.half.x, box.middle.y + fy * box.half.y, box.middle.z + fz * box.half.z });
            V3 in = qrot(inv(q), vsub(p, at));
            if (fabsf(in.z) < .12f && fabsf(in.x) < .08f) { low = any ? fminf(low, in.y) : in.y; any = 1; }      // only what is around the grip, not the blade's end
        }
    }
    return shift[k] = any ? clampf(-low - .026f, 0, .12f) : USUAL;
}
/// From the hand to where the frame hangs: the handle in it, and down to its lower end. Another player's handle is taken to be like mine.
static void grip_at(int k, V3 *at, Q4 *q, int mine_) { handle(at, q); *at = vadd(*at, qrot(*q, (V3){ 0, -(mine_ ? shift_of(k) : shift[k] >= 0 ? shift[k] : USUAL), 0 })); }

// ---- at the hips, and the stations ----

// ---- the metal: holder.bin, clamp.bin and cradle.bin, made by tools/holder.py ----

#define FILE_IN(n) __asm__(".section .rodata\n.balign 4\n.global " #n "_bin\n.hidden " #n "_bin\n" #n "_bin:\n.incbin \"" SRC "/" #n ".bin\"\n.balign 4\n.previous\n"); extern const unsigned char n##_bin[]
FILE_IN(holder);
FILE_IN(clamp);
FILE_IN(cradle);
static uint32_t shapes[4], metal;                            // the holder of the right hip, the same in a mirror for the left one, what is bolted to a handle, what grips the spear
static float racked = .8f;                                   // a spear in the holder is shown this much smaller
static V3 slots[MOST] = { { .139f, .03f, -.087f }, { .139f, .03f, -.014f }, { .139f, .03f, .059f } };       // where the three spears sit, as the right box sees it. The file says it again
/// One of the four shapes and the paint: the corners, where they look, and the number of the colour of each, as where it is on the strip of colours.
static int shape_ready(int which)
{
    static int bad[4];
    if (il2_alive(il2_held(shapes[which])) && il2_alive(il2_held(metal))) return 1;
    if (bad[which] || !models_ready()) return 0;
    const unsigned char *p = which < 2 ? holder_bin : which == 2 ? clamp_bin : cradle_bin;
    uint32_t n[3], colours[16];
    float f[1 + 3 * MOST];
    if (memcmp(p, "DGH1", 4)) { bad[which] = 1; return 0; }
    memcpy(f, p + 4, sizeof f); memcpy(n, p + 4 + sizeof f, sizeof n); p += 4 + sizeof f + sizeof n;
    int cn = n[0], vn = n[1], tn = n[2];
    if (cn < 1 || cn > 16 || vn < 3 || vn > 65000 || tn < 3) { bad[which] = 1; return 0; }
    if (which < 2) {
        racked = f[0];
        for (int i = 0; i < MOST; i++) slots[i] = (V3){ f[1 + 3 * i], f[2 + 3 * i], f[3 + 3 * i] };
    }
    memcpy(colours, p, 4 * cn); p += 4 * cn;
    V3 *v = malloc(vn * sizeof(V3)), *nn = malloc(vn * sizeof(V3));
    float *uv = malloc(vn * 2 * sizeof(float));
    int *t = malloc(tn * sizeof(int));
    if (v && nn && uv && t) {
        const unsigned char *pn = p + 6 * vn, *pc = pn + 3 * vn, *pt = pc + vn;
        float side = which == 1 ? -1 : 1;
        for (int i = 0; i < vn; i++) {
            int16_t c[3];
            memcpy(c, p + 6 * i, 6);
            v[i] = (V3){ side * c[0] / 32767.f, c[1] / 32767.f, c[2] / 32767.f };
            nn[i] = (V3){ side * (signed char)pn[3 * i] / 127.f, (signed char)pn[3 * i + 1] / 127.f, (signed char)pn[3 * i + 2] / 127.f };
            uv[2 * i] = (pc[i] + .5f) / cn; uv[2 * i + 1] = .5f + .4f * (which < 2 ? nn[i].z : nn[i].y);       // lighter where it looks up
        }
        for (int i = 0; i < tn; i++) { uint16_t x; memcpy(&x, pt + 2 * i, 2); t[i] = x; }
        if (which == 1) for (int i = 0; i + 2 < tn; i += 3) { int x = t[i]; t[i] = t[i + 1]; t[i + 1] = x; }
        void *m = il2_alive(il2_held(shapes[which])) ? il2_held(shapes[which]) : mesh_raw(v, nn, uv, vn, t, tn), *mat = il2_alive(il2_held(metal)) ? il2_held(metal) : material_of(colours, cn, 0);
        if (m && !il2_alive(il2_held(shapes[which]))) { il2_drop(shapes[which]); shapes[which] = il2_hold(m); }
        if (mat && !il2_alive(il2_held(metal))) { il2_drop(metal); metal = il2_hold(mat); }
    }
    free(v); free(nn); free(uv); free(t);
    return il2_alive(il2_held(shapes[which])) && il2_alive(il2_held(metal));
}
/// One of the shapes, as a part of something.
static void hang(uint32_t *h, void **in, int which, const char *name, V3 at, Q4 q, void *on)
{
    if (!shape_ready(which)) { drop(h); return; }
    void *g = *h ? il2_held(*h) : 0;
    if (!il2_alive(g)) { il2_drop(*h); g = thing(name, 0, (V3){ 0, 0, 0 }, il2_held(shapes[which]), il2_held(metal)); *h = g ? il2_hold(g) : 0; *in = 0; }
    void *tr = g ? go_transform(g) : 0;
    if (!tr) return;
    game_place(tr, at, q);
    if (il2_alive(on) && *in != on) { tr_under(tr, on); *in = on; }
}

// ---- at the hips, and the stations ----

/// Where the holder of a side is: on the game's box of the blades itself, turned like it. Only without that box: under this head, where the game has its boxes.
static void hip_place(void *box, V3 head, V3 looks, int k, V3 *at, Q4 *turn, void **on)
{
    void *tr = il2_alive(box) && yes(m_hier, box) ? go_transform(box) : 0;
    if (tr) { *on = tr; *at = game_pos(tr); *turn = turn_of(tr); return; }
    V3 flat = looks;
    flat.y = 0;
    if (vdot(flat, flat) < .01f) flat = (V3){ 0, 0, 1 };
    Q4 body = qlook(flat);
    *on = 0; *at = vadd(head, qrot(body, (V3){ k ? .3f : -.24f, -.8f, -.3f })); *turn = qmul(body, qturn(-110, 0, 0));       // how the game has its box on the body
}
static void no_hip(Hip *h) { for (int i = 0; i < MOST; i++) drop(&h->go[i]); drop(&h->holder); }
/// Where a spear of a hip sits, as its box sees it: outside. The lowest goes last.
static V3 slot_of(int k, int i) { return (V3){ k ? slots[i].x : -slots[i].x, slots[i].y, slots[i].z }; }
/// The holder of one hip and the spears that are left in it.
static void hip(Hip *h, int k, int wears_, int shown, V3 at, Q4 turn, void *on)
{
    int which = k ? 0 : 1;
    if (!wears_ || !shape_ready(which)) { no_hip(h); return; }
    hang(&h->holder, &h->holder_in, which, "DoggoLeveling_Holder", at, turn, on);
    if (!h->holder) { no_hip(h); return; }
    Q4 lies = qmul(qmul(turn, qturn(90, 0, 0)), qturn(0, 0, k ? 90 : -90));       // a spear in the holder points along the box, to the front, its back to the box
    for (int i = 0; i < MOST; i++) {
        if (i >= shown) { drop(&h->go[i]); continue; }
        int fresh = !h->go[i] || !il2_alive(il2_held(h->go[i]));
        void *sp = show(&h->go[i], M_TSPEAR, vadd(at, qrot(turn, slot_of(k, i))), lies);
        if (!sp) continue;
        if (fresh) { game_scale(sp, (V3){ racked, racked, racked }); h->in[i] = 0; }
        if (il2_alive(on) && h->in[i] != on) { tr_under(sp, on); h->in[i] = on; }
    }
}
static void my_hips(void *pm, V3 eye, V3 looks, int can)
{
    for (int k = 0; k < 2; k++) {
        V3 at; Q4 turn; void *on;
        hip_place(f_holder[k] ? il2_ref(pm, f_holder[k]) : 0, eye, looks, k, &at, &turn, &on);
        shape_ready(0);
        hip_base[k] = at; hip_turn[k] = turn; hip_at[k] = vadd(at, qrot(turn, slot_of(k, 1)));
        hip(&hips[k], k, can, can ? count[k] : 0, at, turn, on);
    }
}
/// At the holder of which hip a hand is: 0 the left one, -1 at none. All along its spears, and in to the middle of the box.
static int at_hip(V3 hand)
{
    int best = -1;
    float near = REACH;
    for (int k = 0; k < 2; k++) {
        V3 q = qrot(inv(hip_turn[k]), vsub(hand, hip_base[k]));
        if (!k) q.x = -q.x;
        q.x -= clampf(q.x, 0, slots[1].x); q.y -= clampf(q.y, slots[1].y - .52f * racked, slots[1].y + .464f * racked); q.z -= clampf(q.z, slots[0].z, slots[2].z);
        if (vlen(q) < near) { near = vlen(q); best = k; }
    }
    return best;
}
/// A hand is in one of the game's refill stations, or 30 cm from it.
static int in_station(void *st, V3 hand)
{
    void *tr = il2_alive(st) ? game_transform(st) : 0, *go = tr && m_go ? il2_call(m_go, st, 0) : 0;
    if (!il2_alive(go) || vdist(game_pos(tr), hand) > 20) return 0;
    unsigned char hidden_too = 0;
    void *a[] = { t_collider, &hidden_too }, *found = t_collider && m_kids ? il2_call(m_kids, go, a) : 0;
    for (int i = 0; i < il2_count(found); i++) {
        void *c = il2_items(found)[i];
        if (!il2_alive(c) || (m_enabled && !says(m_enabled, c))) continue;
        void *b = m_col_bounds ? il2_call(m_col_bounds, c, 0) : 0;       // the Quest game has no ClosestPoint: the box around it, along the map's own directions
        if (!b) continue;
        Box box = UNBOX(b, Box);
        V3 near = { clampf(hand.x, box.middle.x - box.half.x, box.middle.x + box.half.x), clampf(hand.y, box.middle.y - box.half.y, box.middle.y + box.half.y), clampf(hand.z, box.middle.z - box.half.z, box.middle.z + box.half.z) };
        if (vdist(near, hand) < .3f) return 1;
    }
    return 0;
}
static int at_station(V3 hand)
{
    for (int kind = 0; kind < 2; kind++) {
        void *arr = t_refill[kind] ? all_of(t_refill[kind], 2) : 0;
        for (int i = 0; i < il2_count(arr); i++) if (in_station(il2_items(arr)[i], hand)) return 1;
    }
    return 0;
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
    s->on = 1; s->actor = actor; s->hand = hand; s->at = at; s->vel = vel; s->turn = qlook(vel); s->until = now_s() + FLIES + 1; s->boss = -1;
    leaves(at, vel);
}
void spear_seen_stuck(int actor, V3 at, int hand, int known, int titan)
{
    Spear *s = slot(actor, hand);
    if (!s || !fine(at) || s->stuck) return;
    V3 way = vunit(s->vel), tip = vadd(at, vmul(way, known ? DEEP : 0)), there;
    int his;
    void *what;
    if (!hits(vsub(tip, vmul(way, 2)), vmul(way, 4), 0, &there, &his, &what) || !his != !titan) what = 0;       // the limb it is in, on my screen
    stick(s, tip, what, known ? LASTS + 2 : 2);              // an older version: it goes away by itself
    lands(at, titan);
}
void spear_seen_hit(int actor, V3 at, float r, int hand)
{
    Spear *s = slot(actor, hand);
    if (s) end(s);
    if (fine(at) && r > 0) bang(at, clampf(r, 1, 30));
}

static void their_spears(float dt)
{
    int wanted[24];
    for (int i = 0; i < people_n && i < 24; i++) wanted[i] = !people[i].mine && (people[i].spears || people[i].spear_n >= 0);       // an older version tells no numbers: then only while they are on
    for (int i = 0; i < 24; i++) {
        int k = theirs[i].actor ? person_of(theirs[i].actor) : -1;
        if (theirs[i].actor && (k < 0 || k >= 24 || !wanted[k])) { for (int h = 0; h < 2; h++) { drop(&theirs[i].r[h].clamp); drop(&theirs[i].r[h].frame); drop(&theirs[i].r[h].full); no_hip(&theirs[i].hip[h]); } theirs[i].actor = 0; }
    }
    for (int i = 0; i < people_n && i < 24; i++) {
        if (!wanted[i]) continue;
        int k = -1, n = people[i].spear_n;
        for (int j = 0; j < 24; j++) if (theirs[j].actor == people[i].actor) k = j;
        for (int j = 0; j < 24 && k < 0; j++) if (!theirs[j].actor) { k = j; memset(&theirs[j], 0, sizeof theirs[j]); theirs[j].actor = people[i].actor; }
        if (k < 0) continue;
        void *as = people[i].h_assign ? il2_held(people[i].h_assign) : 0, *holder[2] = { 0, 0 }, *body = il2_alive(as) ? game_transform(as) : 0;
        if (body) for (int h = 0; h < 2; h++) holder[h] = f_nholder[h] ? il2_ref(as, f_nholder[h]) : 0;
        for (int h = 0; h < 2; h++) {
            V3 at = { 0, 0, 0 }; Q4 q = { 0, 0, 0, 1 };
            int each = n >= 0 && (n & 256), away = slot(people[i].actor, h) != 0;       // each: from 1.99.1 on every hand is told by itself
            int left = n < 0 ? 0 : (n >> (h * 2)) & 3, full_ = each ? (n >> (4 + h)) & 1 : !away && (n < 0 || left > 0);
            int here = (each ? full_ || away || ((n >> (6 + h)) & 1) : people[i].spears) && person_hand(i, h, &at, &q);
            grip_at(h, &at, &q, 0);
            rack(&theirs[k].r[h], here, full_, at, q, looks_(q), here ? person_holds(i, h) : 0);
            void *on;                                        // what hangs at his hip. 1.99.0 counted the one on his handle with them
            int shown = (left > MOST ? MOST : left) - (!each && here && full_);
            if (n > 0 && body) {                             // 0: he has none any more. His holder is on his own box of the blades
                V3 head; Q4 looks;
                if (!person_head(i, &head, &looks)) head = game_pos(body);       // only for someone without the boxes: his head as the game shows it, not his name
                hip_place(holder[h], head, game_forward(body), h, &at, &q, &on);
                hip(&theirs[k].hip[h], h, 1, shown, at, q, on);
            } else no_hip(&theirs[k].hip[h]);
        }
    }
    for (int i = 0; i < 24; i++) {
        Spear *s = &others[i];
        if (!s->on) continue;
        if (now_s() > s->until) { end(s); continue; }
        if (s->stuck && !follow(s)) fall(s);
        if (s->falls) { V3 at; int titan; void *what; if (!s->stuck && fly(s, dt, &at, &titan, &what)) { s->at = at; s->stuck = 1; s->until = now_s() + 2; } }      // his own game says when it explodes
        else if (!s->stuck) { s->gone += vlen(s->vel) * dt; s->at = vadd(s->at, vmul(s->vel, dt)); s->turn = qlook(s->vel); trail(s, dt); }
        show(&s->go, M_TSPEAR, s->at, s->turn);
    }
}

// ---- every frame ----

/// After everything has moved: what is stuck in a limb goes along with it, and the cords start at the hands. What hangs under a handle is a part of the hand and needs nothing.
void spears_late(void)
{
    if (now_s() - pictured < .5) return;                     // it comes again just before the picture
    for (int k = 0; k < 2; k++) {
        Spear *s = &mine[k];
        V3 at; Q4 q;
        if (!s->on || !s->go || !hand_at(k, &at, &q)) continue;
        grip_at(k, &at, &q, 1);
        if (s->stuck && follow(s)) show(&s->go, M_TSPEAR, s->at, s->turn);
        rope(s, drum(at, q));
    }
    for (int i = 0; i < 24; i++) {
        Spear *s = &others[i];
        V3 at; Q4 q;
        if (!s->on || !s->go) continue;
        if (s->stuck && follow(s)) show(&s->go, M_TSPEAR, s->at, s->turn);
        int p = person_of(s->actor);
        if (p >= 0 && person_hand(p, s->hand, &at, &q)) { grip_at(s->hand, &at, &q, 0); rope(s, drum(at, q)); } else no_rope(s);
    }
}

/// The spears go where the game's reticles are, so those are there while I wear them, also when they are switched off in the game's options. Afterwards they are off again.
static void reticles(int want)
{
    static uint32_t mine_on;                                 // the game had it off, and I switched it on
    if (!want) { if (mine_on) { void *g = il2_held(mine_on); if (il2_alive(g)) go_show(g, 0); il2_drop(mine_on); mine_on = 0; } return; }
    void *gh = game_part(il2_ref(game_player(), f_body), t_gh), *one = il2_alive(gh) ? il2_ref(gh, f_reticle) : 0, *up = il2_alive(one) ? il2_call(m_up, game_transform(one), 0) : 0, *both = il2_alive(up) ? il2_call(m_go, up, 0) : 0;
    if (!il2_alive(both) || yes(m_active, both)) return;
    if (mine_on) il2_drop(mine_on);
    mine_on = il2_hold(both);
    go_show(both, 1);
}

void spears_tick(float dt)
{
    void *pm = game_player();
    V3 hand[2], eye;
    Q4 q[2];
    static double told, next_fill;
    static uint32_t seen;                                    // the player these spears belong to
    void *old = seen ? il2_held(seen) : 0;
    if (pm && pm != old && !il2_alive(old)) {                // another map: all of them again. Only when the old player is gone: 2.0.0 also did it when the game named another one for a moment, and that took the spear out of the hand
        if (seen) il2_drop(seen);
        seen = il2_hold(pm); dbg_why = 2;
        for (int k = 0; k < 2; k++) { count[k] = MOST; on[k] = 0; shift[k] = -1; pressed[k] = -9; }
    }
    if (now_s() > told) { told = now_s() + .5; tell_counts(); }
    their_spears(dt);
    if (!pm || !hand_at(0, &hand[0], &q[0]) || !hand_at(1, &hand[1], &q[1]) || !my_head(&eye, 0)) return;
    int dead = dead_or_grabbed(), menu = menu_open();
    static const int grip_[2] = { B_LGRIP, B_RGRIP };
    static int was_down[2];
    for (int k = 0; k < 2; k++) {
        V3 from = vsub(hand[k], eye), v = dt > .001f ? vmul(vsub(from, last[k]), 1 / dt) : (V3){ 0, 0, 0 };
        last[k] = from;
        speed[k] = vlerp(speed[k], vlen(v) > 14 ? (V3){ 0, 0, 0 } : v, .5f);       // that fast: I was turned or put somewhere else
    }
    int can = have_them() && !im_dead() && (!inside() || (dungeon_fight() && arms_mine() == 0)), worn_ = wears;
    if (!can) for (int k = 0; k < 2; k++) if (on[k]) { dbg_why = 3; on[k] = 0; if (count[k] < MOST) count[k]++; }       // back to the hip
    wears = on[0] || on[1] || mine[0].on || mine[1].on;
    if (worn_ != wears) tell_counts();
    void *sword = il2_ref(pm, f_sword), *menu_ = f_menu ? il2_ref(pm, f_menu) : 0, *eyes = f_eye ? go_transform(il2_ref(pm, f_eye)) : 0;
    reticles(wears && !dead && !menu && !yes(m_active, menu_));
    my_hips(pm, eye, eyes ? game_forward(eyes) : (V3){ 0, 0, 1 }, can);
    static int was_dead;
    if (im_dead() && !was_dead) { dbg_why = 4; count[0] = count[1] = MOST; on[0] = on[1] = 0; tell_counts(); }      // dead: all six are there again
    was_dead = im_dead();
    for (int k = 0; k < 2; k++) {
        int here = !k || !il2_alive(sword) || yes(m_hier, sword);       // the right one is away while the flare gun is out
        V3 at = hand[k];
        Q4 turn = q[k];
        grip_at(k, &at, &turn, 1);                           // where the handle is and where its blade points: the frame hangs at its lower end
        int down = game_button(grip_[k]), press = down && !was_down[k];
        was_down[k] = down;
        Q4 points = looks_(turn);
        if (here && on[k]) points = towards(points, aim(k, seat(at, turn)));       // it points at where the reticle of this hand is: there it will fly
        rack(&racks[k], here && (on[k] || mine[k].on), on[k], at, turn, points, il2_ref(pm, f_hands[k]));       // the frame stays while its spear is on the cord: the drum
        if (press && !dead && !(can && !menu) && at_hip(hand[k]) >= 0 && now_s() > next_tell) {      // a grip at the spears did nothing: say why
            const char *why = !have_them() ? 0 : inside() ? "No thunder spears in here" : menu ? "Close the menu first, then take a thunder spear" : 0;
            if (why) { next_tell = now_s() + 4; tell("%s", why); }
        }
        if (can && !dead && !menu && press) {
            int hip_ = at_hip(hand[k]);
            if (hip_ >= 0) { pressed[k] = -9; take(k, hip_); }       // at the spears on a hip: take one, or hang it back
            else if (on[k] && here && now_s() - pressed[k] < TWICE) { pressed[k] = -9; fire(k, at, turn); }
            else pressed[k] = now_s();
        }
        if (mine[k].on) my_spear(k, at, turn, dt);
    }
    spears_late();
}

void spears_rebuild(void)                                    // other graphics: they are built again
{
    for (int k = 0; k < 2; k++) { drop(&racks[k].clamp); drop(&racks[k].frame); drop(&racks[k].full); no_hip(&hips[k]); }
    for (int i = 0; i < 24; i++) for (int h = 0; h < 2; h++) { drop(&theirs[i].r[h].clamp); drop(&theirs[i].r[h].frame); drop(&theirs[i].r[h].full); no_hip(&theirs[i].hip[h]); }
}
