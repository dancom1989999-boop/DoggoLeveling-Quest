// Paintball: a hit always knocks the other player out. In a game that is a point for the team; without one everyone is against everyone.
// The one who shot sees the hit and tells the other player's game; that one also looks itself. The host counts.
#include "arena.h"
#include "game.h"
#include "games.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#define SPEED 48
#define DROP 5
#define MAGAZINE 30
#define OUT_TIME 3
#define PROTECTED 2
typedef struct { uint32_t go; V3 at, way; int owner; double ends; } Pellet;
static Pellet balls[40];
static uint32_t blots[40], my_gun, screen[5];
static int blot_at, gun_colour = -1, on, ammo = MAGAZINE;
static Teams team;
static struct { int actor, colour, kos; uint32_t gun; double out, shot, told, safe; } seen[24];
static double starts, heard, next_send, next_shot, reloaded, my_safe, out_ends, screen_ends;

int ctf_guns(void);
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static int here(void) { int k = arena_kind(); return k == A_PAINT || (k == A_FLAGS && on); }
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
static int colour(int actor) { int s = on ? side_of(&team, actor) : -1; return s >= 0 ? s : 2 + abs(actor) % 6; }
static int enemy(int actor) { return actor != my_actor && (!on || (side_of(&team, actor) >= 0 && side_of(&team, my_actor) >= 0 && side_of(&team, actor) != side_of(&team, my_actor))); }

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
    for (int i = 0; i < 40; i++) { drop(&balls[i].go); balls[i].owner = 0; drop(&blots[i]); }
    for (int i = 0; i < 24; i++) drop(&seen[i].gun);
    for (int i = 0; i < 5; i++) drop(&screen[i]);
    memset(seen, 0, sizeof seen);
    drop(&my_gun);
    gun_colour = -1;
    out_ends = 0;
}

// ---- the host ----

static void tell_all(void)
{
    next_send = now_s() + 2;
    heard = now_s();
    double wait = starts - now_s();
    net_msg(1, 0, "paint", "bIIf", on, team.actor, team.n, team.side, team.n, wait > 0 ? wait : 0.);
}
void paint_begin(const Teams *t) { team = *t; on = 1; starts = now_s() + 6; for (int i = 0; i < 24; i++) seen[i].safe = 0; tell_all(); }
void paint_end(void) { if (!on) return; on = 0; team.n = 0; tell_all(); }
int paint_tick_host(void)
{
    if (now_s() > next_send) tell_all();
    int r = 0, b = 0;
    for (int i = 0; i < team.n; i++) if (person_of(team.actor[i]) >= 0) { if (team.side[i]) b++; else r++; }
    return r && b;
}

static void point(int hit, int by)
{
    int a = side_of(&team, hit), b = side_of(&team, by);
    if (!on || now_s() < starts || a < 0 || b < 0 || a == b) return;
    int i = about(hit);
    if (now_s() < seen[i].safe) return;
    seen[i].safe = now_s() + OUT_TIME + PROTECTED;
    if (arena_kind() == A_FLAGS) ctf_knock(hit, by, 0); else games_paint_point(b, by, hit);
}

// ---- paint everywhere ----

static void splat(V3 at, V3 normal, int c)
{
    drop(&blots[blot_at]);
    void *go = simple_thing(M_BLOT0 + c);
    blots[blot_at] = il2_hold(go);
    blot_at = (blot_at + 1) % 40;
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

static void shoot(int owner, V3 at, V3 way)
{
    for (int i = 0; i < 40; i++) {
        if (balls[i].owner) continue;
        void *go = simple_thing(M_PELLET0 + colour(owner));
        balls[i] = (Pellet){ il2_hold(go), at, vmul(way, SPEED), owner, now_s() + 2.5 };
        if (go) { game_place(go_transform(go), at, qturn(0, 0, 0)); game_scale(go_transform(go), (V3){ 1.6f, 1.6f, 1.6f }); }
        break;
    }
    sfx("pop", at, .8f, 2, rnd(.92f, 1.08f));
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
    ammo = MAGAZINE;
    reloaded = 0;
    my_head(&head, 0);
    V3 was = vsub(head, arena_place());
    sfx_me("ko", .8f);
    buzz(0, 1, .35f);
    buzz(1, 1, .35f);
    if (paint) for (int i = 0; i < 5; i++) { drop(&screen[i]); screen[i] = il2_hold(simple_thing(M_BLOT0 + colour(by))); }
    screen_ends = now_s() + 1.6;
    int side = ctf_on() ? ctf_side(my_actor) : on ? side_of(&team, my_actor) : rand() % 2;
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
    p->way.y -= DROP * dt;
    V3 to = vadd(p->at, vmul(p->way, dt)), hit, normal, head;
    int wall = arena_wall(p->at, to, &hit, &normal);
    V3 end = wall ? hit : to;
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
    if (now_s() < reloaded || dead_or_grabbed() || !hand_at(1, &at, &turn)) return;
    if (reloaded > 0) { reloaded = 0; ammo = MAGAZINE; }
    if (ammo <= 0 || (ammo < MAGAZINE && grip(1))) { reloaded = now_s() + 1.4; sfx_me("reload", .5f); return; }
    if (!trigger(1) || now_s() < next_shot || (on && now_s() < starts)) return;
    next_shot = now_s() + .25;
    ammo--;
    V3 from = vadd(at, qrot(turn, (V3){ 0, .055f, .43f })), way = vunit(vadd(qrot(turn, (V3){ 0, 0, 1 }), vmul(rball(), .008f))), hit, normal;
    if (arena_wall(at, from, &hit, &normal)) { splat(hit, normal, colour(my_actor)); return; }          // not through a wall that the gun sticks out of
    shoot(my_actor, from, way);
    net_msg(1, 0, "shot", "vv", vsub(from, arena_place()), way);
    buzz(1, .5f, .06f);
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
    int in = inside(), mine = colour(my_actor), out = now_s() < out_ends;
    if (in && !out && hand_at(1, &at, &turn)) {
        if (!il2_alive(il2_held(my_gun)) || gun_colour != mine) { drop(&my_gun); my_gun = il2_hold(simple_thing(M_GUN0 + mine)); gun_colour = mine; }
        void *tr = go_transform(il2_held(my_gun));
        if (tr) game_place(tr, at, turn);
        fire();
    } else drop(&my_gun);
    for (int i = 0; i < people_n; i++) {                     // the others' guns: in front of them, where they look
        Person *q = &people[i];
        if (q->mine) continue;
        int k = about(q->actor), c = colour(q->actor);
        if (!q->seen || !in_arena(q->head) || now_s() < seen[k].out) { drop(&seen[k].gun); continue; }
        if (!il2_alive(il2_held(seen[k].gun)) || seen[k].colour != c) { drop(&seen[k].gun); seen[k].gun = il2_hold(simple_thing(M_GUN0 + c)); seen[k].colour = c; }
        Q4 look;
        V3 hand;
        if (!person_hand(i, q->left ? 0 : 1, &hand, &look)) { look = qturn(0, 0, 0); hand = vup(q->head, -.55f); }
        void *tr = go_transform(il2_held(seen[k].gun));
        if (tr) game_place(tr, hand, look);
    }
    for (int i = 0; i < 40; i++) if (balls[i].owner && !fly(&balls[i], dt)) { drop(&balls[i].go); balls[i].owner = 0; }
}

int paint_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "shot")) {
        if (!here() || n < 3 || !il2_is(d[1], "Vector3") || !il2_is(d[2], "Vector3") || !net_allowed(from, NET_SHOT, .12)) return 1;
        V3 at = UNBOX(d[1], V3), way = UNBOX(d[2], V3);
        if (!vfine(at) || !vfine(way) || vlen(at) > 60 || vlen(way) < .7f) return 1;
        seen[about(from)].shot = now_s();
        shoot(from, vadd(arena_place(), at), vunit(way));
        return 1;
    }
    if (il2_text_is(d[0], "painthit")) { if (here() && inside() && enemy(from) && now_s() - seen[about(from)].shot < 4) painted(from); return 1; }
    if (il2_text_is(d[0], "paintko")) {
        if (arena_kind() && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Vector3") && vlen(UNBOX(d[2], V3)) < 60 && net_allowed(from, NET_KO, 1)) knocked(from, UNBOX(d[1], int32_t), UNBOX(d[2], V3));
        return 1;
    }
    if (il2_text_is(d[0], "painted")) { if (am_host && n > 1 && il2_is(d[1], "Int32")) point(from, UNBOX(d[1], int32_t)); return 1; }
    if (il2_text_is(d[0], "paint")) {
        if (!host || am_host || n < 5 || !il2_is(d[1], "Boolean") || !il2_is(d[2], "Int32[]") || !il2_is(d[3], "Int32[]") || !il2_is(d[4], "Single")) return 1;
        int c = il2_count(d[2]), was = on;
        if (c != il2_count(d[3]) || c > 24) return 1;
        on = UNBOX(d[1], unsigned char) != 0;
        heard = now_s();
        starts = now_s() + clampf(UNBOX(d[4], float), 0, 30);
        team.n = c;
        memcpy(team.actor, il2_items(d[2]), c * 4);
        for (int i = 0; i < c; i++) team.side[i] = ((int *)il2_items(d[3]))[i] != 0;
        if (on && !was && side_of(&team, my_actor) >= 0) { ammo = MAGAZINE; if (arena_kind() == A_PAINT) tell("Paintball! You are on %s", side_of(&team, my_actor) ? "Blue" : "Red"); }
        return 1;
    }
    return 0;
}
