// The balls in the gym: basketball, and dodgeball on top of it. The same messages as Gym.cs and Dodge.cs of the PC mod.
// Whoever had a ball last works out where it flies. The Quest game has no ready-made physics for a mod to use, so that is done here.
#include "arena.h"
#include "game.h"
#include "games.h"
#include "menu.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#define BALLS 5
#define SIZE .13f
#define REACH 2.2f
#define HOOPX 16.625f
#define HOOPY 3.05f
#define HALFX 32
#define HALFZ 21
#define TALL 16
typedef struct { uint32_t go; int owner, stamp, held, mine, hand, live; V3 at, speed, before, thrown, seen, shown; Q4 turn; double heard, next_send, next_score; } Ball;
static Ball balls[BALLS];
static int built, was[2];
static V3 hand_was[2], hand_speed[2];

// dodgeball
static Teams team;
static int lives[24], on, was_in;
static double safe_[24], starts, heard, next_send, my_safe;

static int me_(void) { return in_room ? my_actor : 1; }
static int slot(int actor) { for (int i = 0; i < team.n; i++) if (team.actor[i] == actor) return i; return -1; }
static int left_of(int actor) { int i = slot(actor); return i >= 0 ? lives[i] : 0; }
int dodge_on(void) { return on; }
static int alive(void) { return on && left_of(me_()) > 0; }
static int live(void) { return on && now_s() > starts; }
static int enemy(int actor) { int a = side_of(&team, actor), b = side_of(&team, me_()); return on && a >= 0 && b >= 0 && a != b; }

static V3 start(int i) { float k = i - (BALLS - 1) / 2; return on ? (V3){ 0, 1.2f, k * 3.5f } : (V3){ k * 3, 1.2f, 0 }; }

static void send(int i, int sure)
{
    Ball *b = &balls[i];
    b->next_send = now_s() + (b->held || vdot(b->speed, b->speed) > .1f ? .125 : 3);
    net_msg(sure, 0, "ball", "iivvbb", i, b->stamp, b->at, b->speed, b->held, b->live);
}

static void put(Ball *b, V3 at, V3 speed) { b->at = b->before = b->shown = at; b->speed = speed; b->heard = now_s(); }

void balls_build(void)
{
    int host = me_();
    for (int i = 0; i < people_n; i++) if (people[i].master) host = people[i].actor;
    for (int i = 0; i < BALLS; i++) {
        balls[i] = (Ball){ .go = il2_hold(simple_thing(M_BALL)), .owner = in_room ? host : me_(), .turn = { 0, 0, 0, 1 } };
        put(&balls[i], start(i), (V3){ 0, 0, 0 });
        balls[i].seen = vadd(arena_place(), balls[i].at);
    }
    built = 1;
}

void balls_gone(void)
{
    for (int i = 0; i < BALLS; i++) { void *g = il2_held(balls[i].go); if (il2_alive(g)) game_destroy(g); il2_drop(balls[i].go); balls[i].go = 0; }
    built = was[0] = was[1] = 0;
}

void balls_reset(void)
{
    if (!built) return;
    for (int i = 0; i < BALLS; i++) { Ball *b = &balls[i]; b->held = b->mine = b->live = 0; b->stamp++; b->owner = me_(); put(b, start(i), (V3){ 0, 0, 0 }); send(i, 1); }
}

// ---- throwing ----

static void caught(int thrower);

static void take(int h)
{
    if (on && !alive()) return;                              // out, or only watching
    int best = -1;
    float near_ = REACH;
    for (int i = 0; i < BALLS; i++) {
        Ball *b = &balls[i];
        float d = vdist(vadd(arena_place(), b->shown), hand_was[h]);
        if (b->mine || d >= near_ || (b->held && d > .45f) || (b->live && d > .7f && enemy(b->owner))) continue;       // from someone's hands only when you touch it
        near_ = d;
        best = i;
    }
    if (best < 0) return;
    Ball *b = &balls[best];
    if (b->live && !b->held && enemy(b->owner)) caught(b->owner);
    b->live = 0;
    b->stamp++;
    b->owner = me_();
    b->held = b->mine = 1;
    b->hand = h;
    send(best, 1);
}

/// If the throw nearly goes in, moves it most of the way to one that does.
static V3 helped(V3 at, V3 v)
{
    V3 flat = { v.x, 0, v.z };
    if (on || v.y < .5f || vlen(flat) < 1) return v;
    V3 way = vsub((V3){ v.x > 0 ? HOOPX : -HOOPX, HOOPY, 0 }, at);
    float up = way.y;
    way.y = 0;
    float far_ = vlen(way);
    if (far_ < 1 || far_ > 21 || vdot(vunit(flat), vunit(way)) < .97f) return v;       // 14 degrees
    float angle = clampf(atan2f(v.y, vlen(flat)), 48 * PI / 180, 66 * PI / 180), under = 2 * cosf(angle) * cosf(angle) * (far_ * tanf(angle) - up);
    if (under <= .01f) return v;
    float need = sqrtf(9.81f * far_ * far_ / under), have = vlen(v);
    if (have < need * .7f || have > need * 1.45f) return v;
    return vlerp(v, vmul(vadd(vmul(vunit(way), cosf(angle)), (V3){ 0, sinf(angle), 0 }), need), .8f);
}

static void let_go(int h)
{
    for (int i = 0; i < BALLS; i++) {
        Ball *b = &balls[i];
        if (!b->mine || b->hand != h) continue;
        V3 v = vmul(hand_speed[h], 1.8f);
        if (vlen(v) > 22) v = vmul(vunit(v), 22);
        b->held = b->mine = 0;
        b->thrown = b->at;
        b->live = 1;
        put(b, b->at, helped(b->at, v));
        send(i, 1);
    }
}

static void through(Ball *b, V3 at)
{
    int side = at.x > 0 ? 1 : -1;
    if (hypotf(at.x - side * HOOPX, at.z) > .27f) return;
    b->next_score = now_s() + 1.5;
    int points = hypotf(b->thrown.x - side * HOOPX, b->thrown.z) > 8.8f ? 3 : 2;
    if (!in_room || am_host) { arena_count(side, points, in_room ? person_name(my_actor) : "You"); return; }
    for (int i = 0; i < people_n; i++) if (people[i].master) net_msg(1, people[i].actor, "ballin", "ii", side, points);
}

/// One step through the gym, bouncing off its walls and floor.
static void fly(Ball *b, float dt)
{
    b->speed.y -= 9.81f * dt;
    V3 step = vmul(b->speed, dt), from = vadd(arena_place(), b->at), hit, normal;
    float far_ = vlen(step);
    if (far_ < 1e-5f) return;
    V3 way = vunit(step);
    if (!arena_wall(from, vadd(from, vmul(way, far_ + SIZE)), &hit, &normal)) { b->at = vadd(b->at, step); return; }
    float into = -vdot(b->speed, normal), room = vdist(from, hit) - SIZE;
    b->at = vadd(b->at, vmul(way, room > 0 ? room : 0));
    if (into <= 0) { b->at = vadd(b->at, vmul(normal, .01f)); return; }
    b->live = 0;
    float bounce = into < .7f ? 0 : .72f;
    V3 along = vadd(b->speed, vmul(normal, into));
    along = vmul(along, bounce > 0 ? .93f : 1 - clamp01(1.2f * dt));                 // rolling out
    b->speed = vadd(along, vmul(normal, into * bounce));
    if (vlen(b->speed) < .05f) b->speed = (V3){ 0, 0, 0 };
    if (into > 1.2f) sfx("step", vadd(arena_place(), b->at), clamp01(into * .06f), 2.5f, 2.1f);
}

static void move(int i, float dt)
{
    Ball *b = &balls[i];
    void *tr = go_transform(il2_held(b->go));
    if (!tr) return;
    if (b->owner != me_()) {
        float age = (float)fmin(now_s() - b->heard, .3);
        V3 guess = vadd(b->at, vmul(b->speed, age));
        if (!b->held && vdot(b->speed, b->speed) > .05f) guess.y -= 4.9f * age * age;
        guess.y = fmaxf(guess.y, SIZE);
        b->shown = vdist(b->shown, guess) > 4 ? guess : vlerp(b->shown, guess, 1 - expf(-16 * dt));
    } else if (b->mine) {
        V3 at;
        Q4 turn;
        if (hand_at(b->hand, &at, &turn)) { b->at = b->before = b->shown = vsub(vadd(at, qrot(turn, (V3){ 0, 0, .12f })), arena_place()); b->turn = turn; }
        b->speed = hand_speed[b->hand];
    } else {
        for (int k = 0; k < 2; k++) fly(b, dt / 2);
        if (fabsf(b->at.x) > HALFX || fabsf(b->at.z) > HALFZ || b->at.y < -.5f || b->at.y > TALL + .2f || !vfine(b->at)) { put(b, start(i), (V3){ 0, 0, 0 }); send(i, 1); return; }
        if (b->before.y >= HOOPY && b->at.y < HOOPY && now_s() > b->next_score) through(b, vlerp(b->before, b->at, (b->before.y - HOOPY) / fmaxf(.001f, b->before.y - b->at.y)));
        b->before = b->shown = b->at;
    }
    if (!b->mine) b->turn = qmul(qturn(b->speed.z * 60 * dt * 6, 0, -b->speed.x * 60 * dt * 6), b->turn);
    float l = sqrtf(b->turn.x * b->turn.x + b->turn.y * b->turn.y + b->turn.z * b->turn.z + b->turn.w * b->turn.w);
    b->turn = l > .01f ? (Q4){ b->turn.x / l, b->turn.y / l, b->turn.z / l, b->turn.w / l } : (Q4){ 0, 0, 0, 1 };
    game_place(tr, vadd(arena_place(), b->shown), b->turn);
    if (b->owner == me_() && now_s() > b->next_send) send(i, 0);
}

// ---- dodgeball ----

static void tell_all(void);
static void seat(void)
{
    for (int h = 0; h < 2; h++) { let_go(h); was[h] = 0; }
    if (inside()) teleport(vadd(arena_place(), (V3){ me_() % 9 * 3 - 12, 2.2f, -16.7f }), 1);
}

static void outside(void)                                    // a seat for me when I am out
{
    int now = alive();
    if (was_in && !now && on) { seat(); tell("You are out! Watch from the seats"); }
    was_in = now;
}

static void lose(int who, int by, int caught_)
{
    int a = slot(who), b = slot(by);
    if (!live() || a < 0 || b < 0 || lives[a] <= 0 || lives[b] <= 0 || team.side[a] == team.side[b] || now_s() < safe_[a]) return;
    safe_[a] = now_s() + 1.5;
    lives[a]--;
    char s[150], w[40], o[40], rest[60];
    snprintf(w, sizeof w, "%s", person_name(who));
    snprintf(o, sizeof o, "%s", person_name(by));
    if (lives[a] > 0) snprintf(rest, sizeof rest, "%s has %d left", w, lives[a]); else snprintf(rest, sizeof rest, "%s is out", w);
    if (caught_) snprintf(s, sizeof s, "%s caught it! %s", o, rest); else snprintf(s, sizeof s, "%s hit %s! %s", o, w, rest);
    tell("%s", s);
    net_say(s);
    tell_all();
}

static void hit_by(int thrower)
{
    if (!live() || !alive() || now_s() < my_safe) return;
    my_safe = now_s() + 1.5;
    sfx_me("ko", .7f);
    if (am_host) lose(me_(), thrower, 0); else net_msg(1, 0, "dodgehit", "i", thrower);
}
static void caught(int thrower)
{
    if (!live() || !alive()) return;
    my_safe = now_s() + 1;
    if (am_host) lose(thrower, me_(), 1); else net_msg(1, 0, "dodgecatch", "i", thrower);
}

/// Does a ball of the other team touch me on this bit of its way?
static void hits(void)
{
    V3 head;
    if (!my_head(&head, 0)) return;
    for (int i = 0; i < BALLS; i++) {
        Ball *b = &balls[i];
        V3 now = vadd(arena_place(), b->shown), from = b->seen;
        b->seen = now;
        if (!b->live || b->held || b->owner == me_() || !enemy(b->owner) || vdot(b->speed, b->speed) < 6 || now_s() - b->heard > .6 || vdist(now, from) > 3) continue;
        for (int k = 1; k <= 4; k++) {
            V3 p = vlerp(from, now, k / 4.f), body = head;
            body.y = clampf(p.y, head.y - 1.45f, head.y + .1f);              // from the knees to the top of the head
            if (vdist(p, body) > .4f) continue;
            b->live = 0;
            hit_by(b->owner);
            break;
        }
    }
}

/// Everyone stays on their own half, and whoever is out stays with the seats.
static void keep(void)
{
    V3 at, back = { 0, 0, 0 };
    if (!on) return;
    if (!am_host && now_s() - heard > 8) { on = was_in = 0; team.n = 0; return; }       // the host is gone
    int side = side_of(&team, me_());
    if (side < 0 || !inside() || !my_place(&at)) return;
    at = vsub(at, arena_place());
    if (alive()) { if (side == 0 && at.x < .5f) back.x = .5f - at.x; else if (side == 1 && at.x > -.5f) back.x = -.5f - at.x; }
    else if (at.z > -12.5f) back.z = -12.5f - at.z;
    float l = vlen(back);
    if (l > 0) push_me(l > .5f ? vmul(back, .5f / l) : back);
}

static void tell_all(void)
{
    next_send = now_s() + 2;
    heard = now_s();
    double wait = starts - now_s();
    net_msg(1, 0, "dodge", "bIIIf", on, team.actor, team.n, team.side, team.n, lives, team.n, wait > 0 ? wait : 0.);
    outside();
}

void dodge_round(void)
{
    int n = 0;
    on = 1;
    starts = now_s() + 6;
    for (int i = 0; i < team.n; i++) if (person_of(team.actor[i]) >= 0) { team.actor[n] = team.actor[i]; team.side[n++] = team.side[i]; }
    team.n = n;
    for (int i = 0; i < n; i++) { lives[i] = pr_option("set_dodge_lives", 1); safe_[i] = 0; }
    tell_all();
    arena_spots(&team);
    balls_reset();
}
void dodge_begin(const Teams *t) { team = *t; dodge_round(); }
void dodge_join(int actor, int side)
{
    int i = 0;
    while (i < team.n && team.actor[i] != actor) i++;
    if (!on || i == 24) return;
    if (i == team.n) team.actor[team.n++] = actor;
    team.side[i] = side != 0;
    lives[i] = 0;
    tell_all();
}
void dodge_end(void) { if (!on) return; on = 0; team.n = 0; tell_all(); }

int dodge_winner(void)
{
    if (now_s() > next_send) tell_all();
    if (now_s() < starts + 6) return -1;                     // time to arrive
    int r = 0, b = 0;
    for (int i = 0; i < team.n; i++) {
        int k = person_of(team.actor[i]);
        if (lives[i] > 0 && !(k >= 0 && people[k].seen && in_arena(people[k].head))) { lives[i] = 0; tell_all(); }       // left the server or the gym
        if (lives[i] > 0) { if (team.side[i]) b++; else r++; }
    }
    return r && b ? -1 : r ? 0 : 1;
}

// ---- every frame ----

void balls_tick(float dt)
{
    if (!built) return;
    if (in_room) for (int i = 0; i < BALLS; i++)             // whoever had it has left
        if (am_host && balls[i].owner != my_actor && person_of(balls[i].owner) < 0) { balls[i].stamp++; balls[i].owner = my_actor; balls[i].held = 0; }
    int in = inside();
    for (int h = 0; h < 2; h++) {
        V3 at;
        if (!hand_at(h, &at, 0)) continue;
        V3 v = vmul(vsub(at, hand_was[h]), 1 / fmaxf(dt, .001f));
        if (vlen(v) > 12) v = vmul(vunit(v), 12);
        hand_speed[h] = vlerp(hand_speed[h], v, .4f);
        hand_was[h] = at;
        int down = in && !dead_or_grabbed() && !menu_open() && grip(h);
        if (down && !was[h]) take(h);
        if (!down && was[h]) let_go(h);
        was[h] = down;
    }
    keep();
    for (int i = 0; i < BALLS; i++) move(i, dt);
    if (in && on) hits();
}

int balls_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "ball")) {
        if (!built || n < 6 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Int32") || !il2_is(d[3], "Vector3") || !il2_is(d[4], "Vector3") || !il2_is(d[5], "Boolean")) return 1;
        int i = UNBOX(d[1], int32_t), stamp = UNBOX(d[2], int32_t);
        V3 at = UNBOX(d[3], V3), v = UNBOX(d[4], V3);
        if (i < 0 || i >= BALLS || !vfine(at) || !vfine(v) || vlen(at) > 60 || vlen(v) > 60) return 1;
        Ball *b = &balls[i];
        // The last one to take it has it. If two do at the same moment, the lower number wins everywhere.
        if (stamp < b->stamp || (stamp == b->stamp && from > b->owner)) return 1;
        b->mine = 0;
        b->owner = from;
        b->stamp = stamp;
        b->held = UNBOX(d[5], unsigned char) != 0;
        b->live = n > 6 && il2_is(d[6], "Boolean") && UNBOX(d[6], unsigned char);
        b->at = at;
        b->speed = v;
        b->heard = now_s();
        return 1;
    }
    if (il2_text_is(d[0], "ballin")) {
        if (am_host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && net_allowed(from, NET_IN, 1)) arena_count(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t) == 3 ? 3 : 2, person_name(from));
        return 1;
    }
    if (il2_text_is(d[0], "dodgehit")) { if (am_host && n > 1 && il2_is(d[1], "Int32")) lose(from, UNBOX(d[1], int32_t), 0); return 1; }
    if (il2_text_is(d[0], "dodgecatch")) { if (am_host && n > 1 && il2_is(d[1], "Int32")) lose(UNBOX(d[1], int32_t), from, 1); return 1; }
    if (il2_text_is(d[0], "dodge")) {
        if (!host || am_host || n < 6 || !il2_is(d[1], "Boolean") || !il2_is(d[2], "Int32[]") || !il2_is(d[3], "Int32[]") || !il2_is(d[4], "Int32[]") || !il2_is(d[5], "Single")) return 1;
        int c = il2_count(d[2]), fresh = !on;
        if (c != il2_count(d[3]) || c != il2_count(d[4]) || c > 24) return 1;
        on = UNBOX(d[1], unsigned char) != 0;
        heard = now_s();
        starts = now_s() + clampf(UNBOX(d[5], float), 0, 30);
        team.n = c;
        for (int i = 0; i < c; i++) { team.actor[i] = ((int *)il2_items(d[2]))[i]; team.side[i] = ((int *)il2_items(d[3]))[i] != 0; lives[i] = ((int *)il2_items(d[4]))[i]; }
        if (fresh && on && slot(me_()) >= 0) tell("Dodgeball! You are on %s", side_of(&team, me_()) ? "Blue" : "Red");
        outside();
        return 1;
    }
    return 0;
}
