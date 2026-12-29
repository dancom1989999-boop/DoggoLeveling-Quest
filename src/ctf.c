// Capture the flag in the flag arena, the same game and messages as Ctf.cs of the PC mod. The host decides, everyone else shows.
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

#define TOUCH 1.8f
#define TAKE 2.2f
#define HOME 2.6f
#define BACK 20                                              // seconds until a dropped flag goes home
#define SAFE 4.5
enum { E_COUNT, E_GO, E_TAKEN, E_DROPPED, E_RETURNED, E_SCORED, E_OUT, E_NEED, E_OVER, E_LEFT };

static Teams team;
static int on, my_side = -1, carrier[2] = { -1, -1 }, home[2] = { 1, 1 }, score[2], counted, warned, extra;
static V3 flag[2], drawn[2];
static double starts, ends, next_look, next_send, next_sure, next_need, heard, dropped[2], lost[2];
static struct { int actor, flags, kos, saved; double safe; } did[24];
static uint32_t poles[2], beams[2];

static const char *name_of(int f) { return f ? "Blue" : "Red"; }
int ctf_on(void) { return on && arena_kind() == A_FLAGS; }
int ctf_side(int actor) { return side_of(&team, actor); }
float ctf_run(void) { return !ctf_on() || !inside() ? 1 : carrier[0] == my_actor || carrier[1] == my_actor ? 1.15f : 1.35f; }
const char *ctf_status(void) { static char s[40]; snprintf(s, sizeof s, "Red %d - Blue %d", score[0], score[1]); return s; }

static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static void forget(void)
{
    on = 0;
    my_side = -1;
    team.n = 0;
    memset(did, 0, sizeof did);
    carrier[0] = carrier[1] = -1;
    home[0] = home[1] = 1;
    score[0] = score[1] = 0;
}
void ctf_clear(void) { forget(); for (int i = 0; i < 2; i++) { drop(&poles[i]); drop(&beams[i]); } }

static int about(int actor)
{
    for (int i = 0; i < 24; i++) if (did[i].actor == actor) return i;
    for (int i = 0; i < 24; i++) if (!did[i].actor) { did[i].actor = actor; return i; }
    return 23;
}
static int safely(int actor) { return now_s() < did[about(actor)].safe; }

// ---- what everyone hears and sees ----

static void say_it(int what, int a, int b)
{
    if (!inside() && what != E_OVER) return;
    int me = a == my_actor;
    const char *who = a < 0 ? "" : me ? "You" : person_name(a), *f = b ? "blue" : "red";
    switch (what) {
        case E_COUNT: sfx_me("beep", .6f); tell("%d", a); break;
        case E_GO: sfx_me("go", .6f); tell("Go! Get their flag"); break;
        case E_TAKEN: sfx_me("flagtake", .6f); tell("%s %s the %s flag!%s", who, me ? "have" : "has", f, me ? " Run home!" : ""); break;
        case E_DROPPED: sfx_me("flagdrop", .6f); tell("The %s flag was dropped!", f); break;
        case E_RETURNED: sfx_me("flaghome", .6f); if (a >= 0) tell("The %s flag is back, thanks to %s", f, me ? "you" : who); else tell("The %s flag is back", f); break;
        case E_SCORED: sfx_me(b == my_side ? "lose" : "flagwin", .6f); tell("%s brought the %s flag home! Red %d - Blue %d", who, f, score[0], score[1]); break;
        case E_OUT: if (b == my_actor) { sfx_me("splat", .6f); tell("You knocked out %s!", who); } break;
        case E_NEED: if (me) { sfx_me("beep", .6f); tell("Your own flag has to be home first!"); } break;
        case E_OVER: if (a >= 0 && my_side >= 0) sfx_me(a == my_side ? "flagwin" : "lose", .6f); break;
        case E_LEFT: sfx_me("beep", .6f); tell("%d seconds left", a); break;
    }
}

// ---- the host ----

static void tell_all(int sure)
{
    double now = now_s(), from = now > starts ? now : starts;
    if (now > next_sure) { next_sure = now + 2; sure = 1; }
    next_send = now + .2;
    heard = now;
    int n[7] = { carrier[0], carrier[1], home[0], home[1], score[0], score[1], (int)(ends - from + .5) };
    if (sure) net_msg(1, 0, "ctf", "IvvII", n, 7, flag[0], flag[1], team.actor, team.n, team.side, team.n);
    else net_msg(0, 0, "ctf", "Ivv00", n, 7, flag[0], flag[1]);
}
static void event(int what, int a, int b) { tell_all(1); net_msg(1, 0, "ctfev", "iii", what, a, b); say_it(what, a, b); }

void ctf_begin(const Teams *t, float minutes, int guns)
{
    (void)guns;
    forget();
    team = *t;
    on = 1;
    starts = now_s() + 7;
    ends = starts + minutes * 60;
    counted = 4;
    warned = 3;
    extra = 0;
    next_sure = 0;
    for (int f = 0; f < 2; f++) flag[f] = arena_base(f);
    my_side = side_of(&team, my_actor);
    arena_score(0, 0);
    tell_all(1);
}
/// Host: whoever changes sides with a flag in his hands: it goes home.
void ctf_join(int actor, int side)
{
    int i = 0;
    while (i < team.n && team.actor[i] != actor) i++;
    if (!on || i == 24) return;
    if (i == team.n) team.actor[team.n++] = actor;
    team.side[i] = side != 0;
    for (int f = 0; f < 2; f++) if (carrier[f] == actor) { carrier[f] = -1; home[f] = 1; flag[f] = arena_base(f); }
    if (actor == my_actor) my_side = side != 0;
    tell_all(1);
}
void ctf_end(void) { if (!on) return; forget(); net_msg(1, 0, "ctfend", ""); }

int ctf_enough(void)
{
    int r = 0, b = 0;
    for (int i = 0; i < team.n; i++) if (person_of(team.actor[i]) >= 0) { if (team.side[i]) b = 1; else r = 1; }
    return r && b;
}

static int near_(V3 a, V3 b, float reach) { float up = fabsf(a.y - b.y); a.y = b.y = 0; return up < 2.6f && vdist(a, b) < reach; }
static void bring(int f, int by) { home[f] = 1; carrier[f] = -1; flag[f] = arena_base(f); if (by >= 0) did[about(by)].saved++; event(E_RETURNED, by, f); }

static void let_go(int f, V3 where)
{
    int who = carrier[f];
    carrier[f] = -1;
    dropped[f] = now_s();
    lost[f] = 0;
    where.x = clampf(where.x, -36.5f, 36.5f);                // on the floor, and never outside the fence
    where.z = clampf(where.z, -22.5f, 22.5f);
    V3 p = vadd(arena_place(), where), hit;
    where.y = arena_wall(vup(p, .3f), vup(p, -12), &hit, 0) ? fmaxf(0, hit.y - arena_place().y) : 0;
    flag[f] = where;
    event(E_DROPPED, who, f);
}

/// Somebody is knocked out, by a touch or by paint.
void ctf_knock(int who, int by, int tell_them)
{
    int a = side_of(&team, who), b = side_of(&team, by);
    if (!am_host || !on || now_s() < starts || a < 0 || b < 0 || a == b || safely(who)) return;
    did[about(who)].safe = now_s() + SAFE;
    did[about(by)].kos++;
    for (int f = 0; f < 2; f++) if (carrier[f] == who) let_go(f, flag[f]);
    event(E_OUT, who, by);
    if (!tell_them) return;                                  // with paint their own game knew it first
    if (who == my_actor) paint_down(by, 0); else net_msg(1, who, "ctfout", "i", by);
}

static void finish(int won)
{
    char s[150];
    int best = -1, most = 0;
    for (int i = 0; i < 24; i++) { int v = did[i].flags * 5 + did[i].kos * 2 + did[i].saved * 2; if (did[i].actor && v > most) { most = v; best = i; } }
    int n = snprintf(s, sizeof s, "%s%s", won < 0 ? "A draw" : name_of(won), won < 0 ? "" : " wins");
    if (best >= 0) snprintf(s + n, sizeof s - n, ". Best player: %s (%d flags, %d knockouts)", person_name(did[best].actor), did[best].flags, did[best].kos);
    event(E_OVER, won, 0);
    games_flags_over(won, s);
}

static void lead(void)
{
    double now = now_s();
    if (now > next_send) tell_all(0);
    if (now < starts) {
        int n = (int)ceil(starts - now);
        if (n < counted && n <= 3) { counted = n; event(E_COUNT, n, 0); }
        return;
    }
    if (counted > 0) { counted = 0; event(E_GO, 0, 0); }
    if (now < next_look) return;
    next_look = now + .1;

    V3 at[24];
    int in[24], n = team.n;
    for (int i = 0; i < n; i++) {
        int k = person_of(team.actor[i]);
        in[i] = k >= 0 && people[k].seen && in_arena(people[k].head);
        if (in[i]) at[i] = vsub(people[k].head, arena_place());
    }
    double rest = ends - now;
    int mark = rest < 10 ? 0 : rest < 30 ? 1 : rest < 60 ? 2 : 3;
    if (mark < warned && !extra) { warned = mark; event(E_LEFT, mark == 0 ? 10 : mark == 1 ? 30 : 60, 0); }
    if (rest <= 0) {
        if (score[0] != score[1] || (extra && rest < -120)) { finish(score[0] == score[1] ? -1 : score[0] > score[1] ? 0 : 1); return; }
        if (!extra) { extra = 1; tell("It's a draw! The next flag wins"); net_say("It's a draw! The next flag wins"); }
    }
    // Knocked out by a touch: only in the other team's half. Red's half is where x is more than 0.
    for (int i = 0; i < n; i++) {
        if (!in[i] || (team.side[i] ? at[i].x < 0 : at[i].x > 0)) continue;
        for (int k = 0; k < n; k++)
            if (in[k] && team.side[k] != team.side[i] && near_(at[i], at[k], TOUCH) && !safely(team.actor[k])) { ctf_knock(team.actor[i], team.actor[k], 1); break; }
    }
    for (int f = 0; f < 2; f++) {
        if (carrier[f] >= 0) {
            int i = 0;
            while (i < n && team.actor[i] != carrier[f]) i++;
            if (i == n || !in[i]) {                          // can't be seen for a moment, for example on the way back in
                if (!lost[f]) lost[f] = now;
                if (person_of(carrier[f]) < 0 || now - lost[f] >= 1.5) let_go(f, flag[f]);
                continue;
            }
            lost[f] = 0;
            flag[f] = at[i];
            if (!near_(at[i], arena_base(1 - f), HOME)) continue;
            if (!home[1 - f]) { if (now > next_need) { next_need = now + 5; event(E_NEED, carrier[f], 1 - f); } continue; }
            int who = carrier[f];
            did[about(who)].flags++;
            carrier[f] = -1;
            home[f] = 1;
            flag[f] = arena_base(f);
            score[1 - f]++;
            arena_score(score[0], score[1]);
            event(E_SCORED, who, f);
            if (score[1 - f] >= pr_option("set_flags", 3) || extra) { finish(1 - f); return; }
            continue;
        }
        if (!home[f] && now - dropped[f] > BACK) { bring(f, -1); continue; }
        for (int i = 0; i < n; i++) {
            if (!in[i] || !near_(at[i], flag[f], TAKE) || safely(team.actor[i])) continue;
            if (team.side[i] == f) { if (home[f]) continue; bring(f, team.actor[i]); break; }
            if (carrier[1 - f] == team.actor[i]) continue;
            carrier[f] = team.actor[i];
            home[f] = 0;
            lost[f] = 0;
            event(E_TAKEN, team.actor[i], f);
            break;
        }
    }
}

// ---- every frame ----

static void draw(int f, float dt)
{
    if (!il2_alive(il2_held(poles[f]))) { il2_drop(poles[f]); poles[f] = il2_hold(simple_thing(f ? M_FLAGBLUE : M_FLAGRED)); drawn[f] = vadd(arena_place(), flag[f]); }
    if (!il2_alive(il2_held(beams[f]))) { il2_drop(beams[f]); beams[f] = il2_hold(simple_thing(f ? M_LIGHTBLUE : M_LIGHTRED)); }
    void *go = il2_held(poles[f]), *light = il2_held(beams[f]);
    if (!go) return;
    V3 at = vadd(arena_place(), flag[f]);
    float lean = 0, turn = (float)fmod(now_s() * 20, 360), size = 1, yaw;
    int carried = carrier[f] >= 0, mine = carried && carrier[f] == my_actor;
    if (mine && my_head(&at, &yaw)) { at = vadd(at, qrot(qturn(0, yaw, 0), (V3){ 0, -1.25f, -.42f })); turn = yaw; }
    else if (carried) { int k = person_of(carrier[f]); if (k >= 0 && people[k].seen) at = vup(people[k].head, -1.15f); turn = (float)fmod(now_s() * 40, 360); }
    if (carried) { size = .62f; lean = 12; } else if (!home[f]) lean = 16;
    drawn[f] = vdist(drawn[f], at) > 7.7f ? at : vlerp(drawn[f], at, 1 - expf(-18 * dt));
    void *tr = go_transform(go);
    game_place(tr, drawn[f], qmul(qturn(0, turn, 0), qturn(-lean, 0, 3 * sinf((float)fmod(now_s() * 3, 6.2832)))));
    game_scale(tr, (V3){ size, size, size });
    if (!light) return;
    go_show(light, !mine);                                   // a light in the sky, so you can find it
    game_place(go_transform(light), (V3){ drawn[f].x, arena_place().y + 7, drawn[f].z }, qturn(0, 0, 0));
}

void ctf_tick(float dt)
{
    if (on && am_host) { if (arena_kind() == A_FLAGS) lead(); }
    else if (on && now_s() - heard > 10) forget();           // the host is gone
    if (!ctf_on()) { for (int i = 0; i < 2; i++) { if (poles[i]) drop(&poles[i]); if (beams[i]) drop(&beams[i]); } return; }
    for (int f = 0; f < 2; f++) draw(f, dt);
}

int ctf_message(int from, int host, void **d, int n)
{
    (void)from;
    int whole = il2_text_is(d[0], "ctf"), ev = il2_text_is(d[0], "ctfev"), out = il2_text_is(d[0], "ctfout"), end = il2_text_is(d[0], "ctfend");
    if (!whole && !ev && !out && !end) return 0;
    if (!host || am_host) return 1;
#define INT(i) UNBOX(d[i], int32_t)
    if (end) forget();
    else if (out) { if (on && n > 1 && il2_is(d[1], "Int32")) paint_down(INT(1), 0); }
    else if (ev) { if (on && n > 3 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && il2_is(d[3], "Int32")) say_it(INT(1), INT(2), INT(3)); }
    else {
        if (n < 4 || !il2_is(d[1], "Int32[]") || il2_count(d[1]) < 7 || !il2_is(d[2], "Vector3") || !il2_is(d[3], "Vector3")) return 1;
        V3 r = UNBOX(d[2], V3), b = UNBOX(d[3], V3);
        if (!vfine(r) || !vfine(b) || vlen(r) > 60 || vlen(b) > 60) return 1;
        const int *v = (const int *)il2_items(d[1]);
        int fresh = !on;
        on = 1;
        heard = now_s();
        for (int f = 0; f < 2; f++) { carrier[f] = v[f]; home[f] = v[2 + f] == 1; score[f] = v[4 + f]; }
        flag[0] = r;
        flag[1] = b;
        if (n > 5 && il2_is(d[4], "Int32[]") && il2_is(d[5], "Int32[]") && il2_count(d[4]) == il2_count(d[5]) && il2_count(d[4]) <= 24) {
            team.n = il2_count(d[4]);
            memcpy(team.actor, il2_items(d[4]), team.n * 4);
            for (int i = 0; i < team.n; i++) team.side[i] = ((const int *)il2_items(d[5]))[i] != 0;
            my_side = side_of(&team, my_actor);
            if (fresh && my_side >= 0) tell("You are on %s! Bring their flag to your base", name_of(my_side));
        }
    }
    return 1;
}
