// Paintball: a hit always knocks the other player out. In a game that is a point for the team; without one everyone is against everyone.
// The one who shot sees the hit and tells the other player's game; that one also looks itself. The host counts.
#include "quality.h"
#include "arena.h"
#include "game.h"
#include "games.h"
#include "models.h"
#include "net.h"
#include "party.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#define OUT_TIME 3
#define PROTECTED 2
// The paint guns. Everyone has the marker; the others are bought with coins. speed, how fast it falls, seconds between shots, seconds to reload, how much it spreads.
const PaintGun paint_guns[PAINT_GUNS] = {
    { "Marker", "The gun everyone has. 30 shots, steady fire.", 0, 48, 5, .25f, 1.4f, .008f, 30, 1, 1, .43f, 0 },
    { "Pistol", "Fast and exact, and quick to reload. 12 shots, one for each pull.", 1500, 60, 4, .14f, .8f, .004f, 12, 1, 0, .21f, M_PISTOL },
    { "Shotgun", "Seven balls of paint at once. Best up close. 6 shots.", 2500, 42, 7, .9f, 2, .06f, 6, 7, 0, .53f, M_SHOTGUN },
    { "Rifle", "Automatic: hold the trigger. 40 shots, but they spread.", 4000, 52, 5, .09f, 1.8f, .022f, 40, 1, 1, .51f, M_RIFLE },
    { "Sniper", "One fast, straight shot that reaches across the map. 5 shots, and slow.", 6000, 150, .6f, 1.6f, 2.4f, 0, 5, 1, 0, .88f, M_SNIPER },
};
typedef struct { uint32_t go; V3 at, way; int owner; double ends; float drop; } Pellet;
static Pellet balls[60];
static uint32_t blots[40], my_gun, screen[5];
static int blot_at, gun_colour = -1, gun_kind = -1, on, ammo = 30, was_trigger, plain_only;
static Teams team;
static int style, level[24];                                 // gun game: the hits of everyone in the team list
static const char ladder[10] = { 1, 1, 0, 0, 3, 3, 2, 2, 4, 4 };       // two hits with each gun
#define LADDER 10
int paint_hunt(void) { return on && style == P_PROPS; }
int paint_is_prop(int actor) { return on && style == P_PROPS && side_of(&team, actor) == 1; }
int paint_level(int actor) { for (int i = 0; i < team.n; i++) if (team.actor[i] == actor) return level[i]; return 0; }
int paint_props(void) { int n = 0; for (int i = 0; i < team.n; i++) n += team.side[i] == 1 && person_of(team.actor[i]) >= 0; return n; }
static int gun_of(int actor) { int l = paint_level(actor); return ladder[l < 0 ? 0 : l >= LADDER ? LADDER - 1 : l]; }
static struct { int actor, colour, kind, kos; uint32_t gun; double out, shot, told, safe; } seen[24];

int paint_gun_owned(int w) { char k[16]; snprintf(k, sizeof k, "own_gun%d", w); return w == 0 || pr_get(k); }
/// The gun in my hand: the one I chose, if I own it and the host allows it.
int paint_gun(void) { if (on && style == P_GUNS) return gun_of(my_actor); int w = pr_get("paint_gun"); return w > 0 && w < PAINT_GUNS && paint_gun_owned(w) && !(on && plain_only) ? w : 0; }
void paint_gun_use(int w)
{
    char k[16];
    snprintf(k, sizeof k, "own_gun%d", w);
    if (w < 0 || w >= PAINT_GUNS) return;
    if (!paint_gun_owned(w)) { if (!pr_spend(paint_guns[w].price)) { note("Not enough coins yet"); return; } pr_put(k, 1); sfx_me("buy", .6f); pr_check(); }
    pr_put("paint_gun", w);
    note("Your paint gun is the %s now", paint_guns[w].name);
}
static void *make_gun(int w, int c)
{
    if (w <= 0) return simple_thing(M_GUN0 + c);
    void *go = simple_thing(paint_guns[w].model), *pot = go ? thing("paint", go_transform(go), (V3){ 0, .1f, .05f }, mesh_of(M_PELLET0 + c, 'b'), paint_of(M_PELLET0 + c)) : 0;
    if (pot) game_scale(go_transform(pot), (V3){ .8f, .6f, 1 });
    return go;
}
static uint32_t spread_seed;
static V3 spread(V3 way, float much)                         // the same on every machine
{
    float v[3];
    for (int i = 0; i < 3; i++) { spread_seed = spread_seed * 1103515245u + 12345u; v[i] = (spread_seed >> 16 & 0x7fff) / 16384.f - 1; }
    return vunit(vadd(way, vmul((V3){ v[0], v[1], v[2] }, much)));
}
static double starts, heard, next_send, next_shot, reloaded, my_safe, out_ends, screen_ends;

int ctf_guns(void);
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static int here(void) { int k = arena_kind(); return arena_paints() || k == A_LOBBY || (k == A_FLAGS && on); }
static int about(int actor)                                  // what I know about this player
{
    int free_ = -1;
    for (int i = 0; i < 24; i++) { if (seen[i].actor == actor) return i; if (free_ < 0 && (!seen[i].actor || person_of(seen[i].actor) < 0)) free_ = i; }
    if (free_ < 0) free_ = 0;
    drop(&seen[free_].gun);
    memset(&seen[free_], 0, sizeof seen[0]);
    seen[free_].actor = actor;
    seen[free_].colour = -1;
    return free_;
}
static int colour(int actor) { int s = on && style != P_GUNS ? side_of(&team, actor) : -1; return s >= 0 ? s : 2 + abs(actor) % 6; }
static int enemy(int actor) { if (arena_kind() == A_LOBBY) return 0; if (on && style == P_GUNS) return actor != my_actor && side_of(&team, actor) >= 0; if (on && style == P_PROPS) return side_of(&team, my_actor) == 0 ? side_of(&team, actor) == 1 : side_of(&team, actor) == 0; return actor != my_actor && (!on || (side_of(&team, actor) >= 0 && side_of(&team, my_actor) >= 0 && side_of(&team, actor) != side_of(&team, my_actor))); }

const char *paint_best(void)
{
    static char s[120];
    int best = -1, k = 0;
    for (int i = 0; i < 24; i++) { k += seen[i].kos; if (seen[i].kos && (best < 0 || seen[i].kos > seen[best].kos)) best = i; }
    if (!k) return "Nobody has been knocked out yet.";
    snprintf(s, sizeof s, "%d knockouts. Best: %s with %d", k, seen[best].actor == my_actor ? "you" : person_name(seen[best].actor), seen[best].kos);
    return s;
}

void paint_clear(void)
{
    for (int i = 0; i < 60; i++) { drop(&balls[i].go); balls[i].owner = 0; }
    for (int i = 0; i < 40; i++) drop(&blots[i]);
    for (int i = 0; i < 24; i++) drop(&seen[i].gun);
    for (int i = 0; i < 5; i++) drop(&screen[i]);
    memset(seen, 0, sizeof seen);
    drop(&my_gun);
    gun_colour = gun_kind = -1;
    out_ends = 0;
}

// ---- the host ----

static void tell_all(void)
{
    next_send = now_s() + 2;
    heard = now_s();
    double wait = starts - now_s();
    plain_only = pr_get("set_plain_guns") != 0;
    net_msg(1, 0, "paint", "bIIfbiI", on, team.actor, team.n, team.side, team.n, wait > 0 ? wait : 0., plain_only, style, level, team.n);
}
void paint_begin(const Teams *t) { paint_begin_as(t, P_TEAMS, 6); }
void paint_begin_as(const Teams *t, int as, float wait) { team = *t; on = 1; style = as; memset(level, 0, sizeof level); starts = now_s() + wait; for (int i = 0; i < 24; i++) seen[i].safe = 0; tell_all(); }
void paint_join(int actor, int side)
{
    int i = 0;
    while (i < team.n && team.actor[i] != actor) i++;
    if (!on || i == 24) return;
    if (i == team.n) { level[i] = 0; team.actor[team.n++] = actor; }
    team.side[i] = side != 0;
    tell_all();
}
void paint_end(void) { if (!on) return; on = 0; style = 0; team.n = 0; tell_all(); }
int paint_tick_host(void)
{
    if (now_s() > next_send) tell_all();
    int r = 0, b = 0;
    for (int i = 0; i < team.n; i++) if (person_of(team.actor[i]) >= 0) { if (team.side[i]) b++; else r++; }
    return style == P_GUNS ? r + b > 1 : r && b;
}

static void point(int hit, int by)
{
    int a = side_of(&team, hit), b = side_of(&team, by);
    if (!on || now_s() < starts || a < 0 || b < 0 || (a == b && style != P_GUNS) || hit == by || (style == P_PROPS && a != 1)) return;
    int i = about(hit);
    if (now_s() < seen[i].safe) return;
    seen[i].safe = now_s() + OUT_TIME + PROTECTED;
    if (style == P_GUNS) {
        for (int k = 0; k < team.n; k++) if (team.actor[k] == by) { level[k]++; games_gun_point(by, hit, level[k], LADDER); if (on) tell_all(); return; }
        return;
    }
    if (style == P_PROPS) { for (int k = 0; k < team.n; k++) if (team.actor[k] == hit) team.side[k] = 0; tell_all(); games_prop_found(hit, by); return; }
    if (arena_kind() == A_FLAGS) ctf_knock(hit, by, 0); else games_paint_point(b, by, hit);
}

// ---- paint everywhere ----

static void splat(V3 at, V3 normal, int c)
{
    drop(&blots[blot_at]);
    void *go = simple_thing(M_BLOT0 + c);
    blots[blot_at] = il2_hold(go);
    blot_at = (blot_at + 1) % (const int[]){ 10, 18, 28, 40, 40, 40 }[quality()];
    if (!go) return;
    float s = rnd(.7f, 1.3f);
    game_place(go_transform(go), vadd(at, vmul(normal, .02f)), qmul(qlook(normal), qturn(0, 0, rnd(0, 360))));
    game_scale(go_transform(go), (V3){ s, s, 1 });
}

static void splash(V3 at, int c, int n)
{
    sfx("splat", at, .7f, 2, rnd(.9f, 1.15f));
    for (int i = 0; i < n; i++) { V3 h, nn, w = vunit(vup(rball(), .4f)); if (arena_wall(at, vup(vadd(at, vmul(w, 2.5f)), -1.2f), &h, &nn)) splat(h, nn, c); }
}

static void shoot(int owner, V3 at, V3 way, int w, int seed)
{
    const PaintGun *g = &paint_guns[w];
    spread_seed = (uint32_t)seed;
    for (int k = 0; k < g->pellets; k++)
        for (int i = 0; i < 60; i++) {
            if (balls[i].owner) continue;
            void *go = simple_thing(M_PELLET0 + colour(owner));
            balls[i] = (Pellet){ il2_hold(go), at, vmul(spread(way, g->spread), g->speed), owner, now_s() + 2.5, g->drop };
            if (go) { game_place(go_transform(go), at, qturn(0, 0, 0)); game_scale(go_transform(go), (V3){ 1.6f, 1.6f, 1.6f }); }
            break;
        }
    sfx("pop", at, w == 2 || w == 4 ? 1 : .8f, w == 4 ? 5 : 2, w == 2 ? .6f : w == 4 ? .45f : w == 3 ? 1.25f : rnd(.92f, 1.08f));
}

static int touches(V3 from, V3 to, V3 head)
{
    int steps = (int)(vdist(from, to) / .15f) + 1;
    if (steps > 40) steps = 40;
    for (int i = 1; i <= steps; i++) {
        V3 p = vlerp(from, to, i / (float)steps), b = head;
        b.y = clampf(p.y, head.y - 1.5f, head.y + .1f);
        if (vdist(p, b) < .36f) return 1;
    }
    return 0;
}

// ---- being hit ----

static void knocked(int who, int by, V3 at)
{
    seen[about(who)].out = now_s() + OUT_TIME;
    if (who != my_actor) splash(vadd(arena_place(), at), colour(by), 6);
    if (by == my_actor && who != my_actor) { pr_put("paint_kos", pr_get("paint_kos") + 1); pr_check(); }
    if (on) return;                                          // in a game the host says so
    seen[about(by)].kos++;
    if (who == my_actor || !inside()) return;
    if (by == my_actor) tell("You knocked out %s!", person_name(who)); else tell("%s knocked out %s", person_name(by), person_name(who));
}

void paint_down(int by, int paint)
{
    V3 head = { 0, 0, 0 };
    if (now_s() < my_safe) return;
    my_safe = now_s() + OUT_TIME + PROTECTED;
    out_ends = now_s() + OUT_TIME;
    ammo = paint_guns[paint_gun()].mag;
    reloaded = 0;
    my_head(&head, 0);
    V3 was = vsub(head, arena_place());
    sfx_me("ko", .8f);
    buzz(0, 1, .35f);
    buzz(1, 1, .35f);
    if (paint) for (int i = 0; i < 5; i++) { drop(&screen[i]); screen[i] = il2_hold(simple_thing(M_BLOT0 + colour(by))); }
    screen_ends = now_s() + 1.6;
    int side = ctf_on() ? ctf_side(my_actor) : on && style != P_GUNS ? side_of(&team, my_actor) : rand() % 2;
    teleport(vadd(arena_place(), arena_spot(side < 0 ? 0 : side, rand() % 5)), 1);
    tell("%s knocked you out!", person_name(by));
    seen[about(my_actor)].out = out_ends;
    if (!paint) return;                                      // a touch in capture the flag: the host tells everyone
    net_msg(1, 0, "paintko", "iv", by, was);
    knocked(my_actor, by, was);
}

static void painted(int by)
{
    if (now_s() < my_safe || !inside() || !here() || (on && (now_s() < starts || side_of(&team, my_actor) < 0))) return;
    if (on) { if (am_host) point(my_actor, by); else net_msg(1, 0, "painted", "i", by); }
    paint_down(by, 1);
}

/// I hit someone. What I see counts, so I tell their game.
static void got(int actor)
{
    int i = about(actor);
    if (now_s() < seen[i].out + PROTECTED || now_s() < seen[i].told) return;
    seen[i].told = now_s() + .4;
    sfx_me("splat", .7f);
    net_msg(1, actor, "painthit", "");
}

/// One step of a ball of paint. 0 = it is gone.
static int fly(Pellet *p, float dt)
{
    if (now_s() > p->ends) return 0;
    p->way.y -= p->drop * dt;
    V3 to = vadd(p->at, vmul(p->way, dt)), hit, normal, head;
    int wall = arena_wall(p->at, to, &hit, &normal);
    V3 end = wall ? hit : to;
    if (party_pellet(p->at, end, p->owner == my_actor)) return 0;
    if (p->owner != my_actor && inside() && my_head(&head, 0) && touches(p->at, end, head)) { if (enemy(p->owner)) painted(p->owner); splash(end, colour(p->owner), 3); return 0; }
    for (int i = 0; i < people_n; i++) {
        Person *q = &people[i];
        if (q->mine || q->actor == p->owner || !q->seen || !in_arena(q->head) || !touches(p->at, end, q->head)) continue;
        splash(end, colour(p->owner), 3);
        if (p->owner == my_actor && enemy(q->actor) && (!on || now_s() >= starts)) got(q->actor);
        return 0;
    }
    if (wall) { splat(hit, normal, colour(p->owner)); return 0; }
    p->at = to;
    void *tr = go_transform(il2_held(p->go));
    if (tr) game_place(tr, to, qturn(0, 0, 0));
    return 1;
}

static void fire(void)
{
    V3 at;
    Q4 turn;
    int w = paint_gun(), pull = trigger(1), fresh = pull && !was_trigger, seed = rand() & 0xffff;
    const PaintGun *g = &paint_guns[w];
    was_trigger = pull;
    if (now_s() < reloaded || dead_or_grabbed() || !hand_at(1, &at, &turn)) return;
    if (reloaded > 0) { reloaded = 0; ammo = g->mag; }
    if (ammo > g->mag) ammo = g->mag;
    if (ammo <= 0 || (ammo < g->mag && grip(1))) { reloaded = now_s() + g->reload; sfx_me("reload", .5f); return; }
    if (!(g->hold ? pull : fresh) || now_s() < next_shot || (on && now_s() < starts)) return;
    next_shot = now_s() + g->every;
    ammo--;
    V3 from = vadd(at, qrot(turn, (V3){ 0, .055f, g->muzzle })), way = qrot(turn, (V3){ 0, 0, 1 }), hit, normal;
    if (arena_wall(at, from, &hit, &normal)) { splat(hit, normal, colour(my_actor)); return; }          // not through a wall that the gun sticks out of
    shoot(my_actor, from, way, w, seed);
    net_msg(1, 0, "shot", "vvii", vsub(from, arena_place()), way, w, seed);
    buzz(1, w == 2 || w == 4 ? 1 : .5f, w == 2 || w == 4 ? .12f : .06f);
}

void paint_tick(float dt)
{
    if (on && !am_host && now_s() - heard > 8) { on = 0; team.n = 0; }           // the host is gone
    V3 at;
    Q4 turn;
    for (int i = 0; i < 5; i++) {                            // paint right in front of my eyes, getting smaller
        void *tr = go_transform(il2_held(screen[i]));
        float left = (float)(screen_ends - now_s()), yaw;
        if (!tr) { il2_drop(screen[i]); screen[i] = 0; continue; }
        if (left <= 0 || !my_head(&at, &yaw)) { drop(&screen[i]); continue; }
        static const float off[5][2] = { { 0, 0 }, { .2f, .1f }, { -.2f, .12f }, { .16f, -.16f }, { -.17f, -.13f } };
        Q4 q = qturn(0, yaw, 0);
        game_place(tr, vadd(at, qrot(q, (V3){ off[i][0], off[i][1] - (1.6f - left) * .05f, .6f + .01f * i })), qmul(q, qturn(0, 0, i * 77)));
        float s = clamp01(left / .9f) * (i ? .5f : .8f);
        game_scale(tr, (V3){ s, s, s });
    }
    if (!here()) return;
    int k_lobby = arena_kind() == A_LOBBY, in = inside(), mine = colour(my_actor), out = now_s() < out_ends;
    if (in && !out && !paint_is_prop(my_actor) && (k_lobby ? party_can_shoot() : 1) && hand_at(1, &at, &turn)) {
        int w = paint_gun();
        if (!il2_alive(il2_held(my_gun)) || gun_colour != mine || gun_kind != w) { drop(&my_gun); my_gun = il2_hold(make_gun(w, mine)); gun_colour = mine; if (gun_kind != w) { ammo = paint_guns[w].mag; reloaded = 0; } gun_kind = w; publish_int("dgGun", w); }
        void *tr = go_transform(il2_held(my_gun));
        if (tr) game_place(tr, at, turn);
        fire();
    } else drop(&my_gun);
    for (int i = 0; i < people_n; i++) {                     // the others' guns: in front of them, where they look
        Person *q = &people[i];
        if (q->mine) continue;
        int k = about(q->actor), c = colour(q->actor);
        if (!q->seen || !in_arena(q->head) || now_s() < seen[k].out || paint_is_prop(q->actor) || (k_lobby && (q->head.z - arena_place().z < 1.5f || q->head.z - arena_place().z > 5))) { drop(&seen[k].gun); continue; }
        int theirs = on && style == P_GUNS ? gun_of(q->actor) : on && plain_only ? 0 : q->gun;
        if (!il2_alive(il2_held(seen[k].gun)) || seen[k].colour != c || seen[k].kind != theirs) { drop(&seen[k].gun); seen[k].gun = il2_hold(make_gun(theirs, c)); seen[k].colour = c; seen[k].kind = theirs; }
        Q4 look;
        V3 hand;
        if (!person_hand(i, q->left ? 0 : 1, &hand, &look)) { look = qturn(0, 0, 0); hand = vup(q->head, -.55f); }
        void *tr = go_transform(il2_held(seen[k].gun));
        if (tr) game_place(tr, hand, look);
    }
    for (int i = 0; i < 60; i++) if (balls[i].owner && !fly(&balls[i], dt)) { drop(&balls[i].go); balls[i].owner = 0; }
}

int paint_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "shot")) {
        if (!here() || n < 3 || !il2_is(d[1], "Vector3") || !il2_is(d[2], "Vector3") || !net_allowed(from, NET_SHOT, .07)) return 1;
        V3 at = UNBOX(d[1], V3), way = UNBOX(d[2], V3);
        if (!vfine(at) || !vfine(way) || vlen(at) > 100 || vlen(way) < .7f) return 1;
        seen[about(from)].shot = now_s();
        int w = n > 3 && il2_is(d[3], "Int32") ? UNBOX(d[3], int32_t) : 0;
        shoot(from, vadd(arena_place(), at), vunit(way), w > 0 && w < PAINT_GUNS ? w : 0, n > 4 && il2_is(d[4], "Int32") ? UNBOX(d[4], int32_t) : 1);
        return 1;
    }
    if (il2_text_is(d[0], "painthit")) { if (here() && inside() && enemy(from) && now_s() - seen[about(from)].shot < 4) painted(from); return 1; }
    if (il2_text_is(d[0], "paintko")) {
        if (arena_kind() && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Vector3") && vlen(UNBOX(d[2], V3)) < 100 && net_allowed(from, NET_KO, 1)) knocked(from, UNBOX(d[1], int32_t), UNBOX(d[2], V3));
        return 1;
    }
    if (il2_text_is(d[0], "painted")) { if (am_host && n > 1 && il2_is(d[1], "Int32")) point(from, UNBOX(d[1], int32_t)); return 1; }
    if (il2_text_is(d[0], "paint")) {
        if (!host || am_host || n < 5 || !il2_is(d[1], "Boolean") || !il2_is(d[2], "Int32[]") || !il2_is(d[3], "Int32[]") || !il2_is(d[4], "Single")) return 1;
        int c = il2_count(d[2]), was = on;
        if (c != il2_count(d[3]) || c > 24) return 1;
        on = UNBOX(d[1], unsigned char) != 0;
        heard = now_s();
        starts = now_s() + clampf(UNBOX(d[4], float), 0, 60);
        team.n = c;
        plain_only = n > 5 && il2_is(d[5], "Boolean") && UNBOX(d[5], unsigned char);
        memcpy(team.actor, il2_items(d[2]), c * 4);
        style = on && n > 6 && il2_is(d[6], "Int32") ? UNBOX(d[6], int32_t) : 0;
        if (n > 7 && il2_is(d[7], "Int32[]") && il2_count(d[7]) == c) memcpy(level, il2_items(d[7]), c * 4); else memset(level, 0, sizeof level);
        for (int i = 0; i < c; i++) team.side[i] = ((int *)il2_items(d[3]))[i] != 0;
        if (on && !was && style == P_PROPS && side_of(&team, my_actor) >= 0) tell(paint_is_prop(my_actor) ? "Hide! You look like a thing now. Left trigger = another thing" : "You seek! Wait at your side until they have hidden");
        if (on && !was && side_of(&team, my_actor) >= 0) { ammo = paint_guns[paint_gun()].mag; if (arena_paints() && !style) tell("Paintball! You are on %s", side_of(&team, my_actor) ? "Blue" : "Red"); }
        return 1;
    }
    return 0;
}
