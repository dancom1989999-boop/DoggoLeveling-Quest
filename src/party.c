#include "party.h"
#include "beasts.h"
#include "dungeon.h"
#include "arms.h"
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

static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 at_(V3 local) { return vadd(arena_place(), local); }
static uint32_t put(int model, V3 local, float yaw, float size)
{
    void *go = simple_thing(model);
    if (!go) return 0;
    game_place(go_transform(go), at_(local), qturn(0, yaw, 0));
    game_scale(go_transform(go), (V3){ size, size, size });
    return il2_hold(go);
}
static void move(uint32_t h, V3 local, Q4 turn) { void *tr = go_transform(il2_held(h)); if (tr) game_place(tr, at_(local), turn); }
static float clock_(void) { return (float)fmod(now_s(), 1000); }

// my hands: where they are in the arena, and how fast
static V3 hand[2], hand_v[2], body, body_v;
static int hand_ok[2], grips[2], was_grip[2], was_pull[2], body_ok;
static void hands(float dt)
{
    V3 p;
    Q4 q;
    if (dt < .001f) return;
    for (int i = 0; i < 2; i++) {
        int have = hand_at(i, &p, &q);
        p = vsub(p, arena_place());
        if (have) { if (hand_ok[i]) hand_v[i] = vlerp(hand_v[i], vmul(vsub(p, hand[i]), 1 / dt), .4f); hand[i] = p; }
        hand_ok[i] = have;
        grips[i] = grip(i);
    }
    int have = my_head(&p, 0);
    p = vsub(p, arena_place());
    if (have) { if (body_ok) body_v = vlerp(body_v, vmul(vsub(p, body), 1 / dt), .3f); body = p; }
    body_ok = have;
}

// ---- things to buy between the zombies ----

typedef struct { const char *name; int model, price, what, n; float x, z, size; } Stall;
#define STALLS 6
static const Stall stalls[STALLS] = {
    { "2 bombs", M_BOMB, 300, ITEM_BOMB, 2, -3, -21.6f, 1.6f }, { "5 throwing knives", M_KNIFE, 200, ITEM_KNIFE, 5, 0, -21.6f, 1.6f }, { "Potion: 2 health when you drink it", M_POTION, 400, ITEM_POTION, 1, 3, -21.6f, 2 },
    { "Strength: 25% more damage", M_POWER, 1200, 10, 0, -21, -3, 1.6f }, { "Full health", M_HEARTGEM, 600, 11, 0, 21, -3, 1.6f }, { "Strength: 25% more damage", M_POWER, 1500, 10, 0, 4, 21, 1.6f } };
static const struct { float x, z; int price; } gate[3] = { { -12, -6, 750 }, { 12, -6, 750 }, { 0, 8, 1000 } };
static uint32_t stand[STALLS], ware[STALLS];
static double said;

static void zombie_shop(void)
{
    int near_ = -1;
    float t = clock_();
    for (int i = 0; i < STALLS; i++) {
        V3 top = { stalls[i].x, i < 3 ? 1.35f : 1.4f, stalls[i].z };
        if (!il2_alive(il2_held(ware[i]))) { il2_drop(ware[i]); il2_drop(stand[i]); ware[i] = put(stalls[i].model, top, 0, stalls[i].size); stand[i] = i < 3 ? 0 : put(M_STAND, (V3){ stalls[i].x, 0, stalls[i].z }, 0, 1); }
        move(ware[i], vup(top, .05f * sinf(t * 2 + i)), qturn(0, t * 40, 0));
        for (int h = 0; h < 2; h++) {
            if (!hand_ok[h] || vdist(hand[h], top) > .8f) continue;
            near_ = i;
            if (!trigger(h) || was_pull[h]) continue;
            if (stalls[i].what < 3 && !arms_room(stalls[i].what)) { tell("You can't carry more of those"); continue; }
            if (!zombie_pay(stalls[i].price)) { tell("You have %s points, it costs %s", num(zombie_cash()), num(stalls[i].price)); continue; }
            sfx_me("buy", .8f);
            buzz(h, .7f, .15f);
            if (stalls[i].what < 3) arms_find(stalls[i].what, stalls[i].n); else if (stalls[i].what == 10) arms_stronger(); else dungeon_heal(20);
            tell("%s. %s points left", stalls[i].name, num(zombie_cash()));
        }
    }
    for (int i = 0; i < 3; i++) {
        if (arena_room() >> i & 1) continue;
        V3 d = { gate[i].x, 1.4f, gate[i].z };
        for (int h = 0; h < 2; h++) {
            if (!hand_ok[h] || fabsf(hand[h].x - d.x) > 1.9f || fabsf(hand[h].z - d.z) > 1.9f) continue;
            near_ = 100 + i;
            static double door_at[3];                        // it takes a moment until it is open: don't pay twice
            if (!trigger(h) || was_pull[h] || now_s() < door_at[i]) continue;
            if (!zombie_pay(gate[i].price)) { tell("You have %s points, the door costs %s", num(zombie_cash()), num(gate[i].price)); continue; }
            door_at[i] = now_s() + 2;
            sfx_me("buy", .8f);
            zombie_door(i, my_actor);
        }
    }
    static int last = -1;
    if (near_ >= 0 && (near_ != last || now_s() > said)) {
        said = now_s() + 4;
        if (near_ >= 100) tell("Open this door: %d points. You have %s. Trigger = open", gate[near_ - 100].price, num(zombie_cash()));
        else tell("%s: %d points. You have %s. Trigger = buy", stalls[near_].name, stalls[near_].price, num(zombie_cash()));
    }
    last = near_;
}

// ---- the ball of football, volleyball and bowling: the host works out where it flies ----

#define PINS 10
static Teams team;
static int sport, held, turn_, throw_, frame_, score[24], score_n, order[24], pins = 1023, fell, last_side, waits, bowl_hand;
static V3 ball, speed, seen_ball, rolled;
static float size_ = .35f;
static double free_at, next_send, next_touch, heard, thrown_at, pin_since[PINS];
static uint32_t ball_go, pin_go[PINS];
static float pin_way[PINS];
static V3 pin_at(int i) { int r = i < 1 ? 0 : i < 3 ? 1 : i < 6 ? 2 : 3, j = i - r * (r + 1) / 2; return (V3){ 9.4f + r * .5f, .04f, (j - r * .5f) * .4f }; }
static int bowler(void) { return score_n && turn_ < score_n ? order[turn_] : 0; }

static void tell_ball(int sure)
{
    next_send = now_s() + (vlen(speed) > .1f ? .1 : 1);
    net_msg(sure, 0, "sball", "ivvb", sport, ball, speed, waits);
}
static void tell_bowl(void) { net_msg(1, 0, "sbowl", "iiiiII", turn_, throw_, frame_, pins, order, score_n, score, score_n); }
static void place_ball(V3 at, double wait) { ball = seen_ball = at; speed = (V3){ 0, 0, 0 }; waits = 1; free_at = now_s() + wait; tell_ball(1); }
static void serve(int side) { last_side = side; place_ball((V3){ side ? -6 : 6, 1.9f, 0 }, 1.5); }
static const char *bowl_text(void)
{
    static char s[200];
    int n = 0;
    for (int i = 0; i < score_n && n < 170; i++) n += snprintf(s + n, sizeof s - n, "%s%s %d", i ? "   " : "", person_name(order[i]), score[i]);
    return s;
}

void sport_begin(int which, const Teams *t)
{
    team = *t;
    sport = which;
    memset(score, 0, sizeof score);
    pins = 1023;
    turn_ = throw_ = held = 0;
    frame_ = 1;
    score_n = 0;
    size_ = which == FOOTBALL ? .35f : which == VOLLEY ? .24f : .16f;
    if (which == FOOTBALL) place_ball((V3){ 0, .35f, 0 }, 5);
    if (which == VOLLEY) serve(rand() % 2);
    if (which == BOWLING) { for (int i = 0; i < t->n; i++) order[score_n++] = t->actor[i]; place_ball((V3){ -14.5f, 1.08f, 2.3f }, 1); tell_bowl(); }
}
void sport_join(int actor, int side)
{
    int i = 0;
    while (i < team.n && team.actor[i] != actor) i++;
    if (!sport || i == 24) return;
    if (i == team.n) team.actor[team.n++] = actor;
    team.side[i] = side != 0;
}
void sport_end(void) { if (!sport) return; sport = 0; net_msg(1, 0, "sball", "ivvb", 0, ball, speed, 1); }
int sport_enough(void)
{
    if (sport == BOWLING) return 1;
    int r = 0, b = 0, had_r = 0, had_b = 0;
    for (int i = 0; i < team.n; i++) { int here = person_of(team.actor[i]) >= 0; if (team.side[i]) { b += here; had_b++; } else { r += here; had_r++; } }
    return (r || !had_r) && (b || !had_b);
}

static void point(int side, const char *what)
{
    if (!games_sport_point(side, what)) return;              // that was the last one
    if (sport == FOOTBALL) place_ball((V3){ 0, .35f, 0 }, 3); else serve(!side);
}

/// Host: it was hit, by me or by someone else.
static void kicked(int by, V3 at, V3 v)
{
    if (!sport || now_s() < free_at || !vfine(at) || !vfine(v) || vlen(v) > 40 || vdist(at, ball) > 4) return;
    if (sport == BOWLING) { if (by != bowler() || thrown_at > 0) return; thrown_at = now_s(); ball = at; rolled = at; if (v.x < 2) v.x = 2; v.x = clampf(v.x, 2, 13); v.z = clampf(v.z, -2.5f, 2.5f); v.y = clampf(v.y, -3, 2); fell = 0; }
    int s = side_of(&team, by);
    if (s >= 0) last_side = s;
    speed = v;
    waits = 0;
    tell_ball(1);
}
static void kick(V3 v)
{
    next_touch = now_s() + .3;
    speed = v;                                               // I see it right away
    waits = 0;
    heard = now_s();
    sfx(sport == VOLLEY ? "pop" : "step", at_(ball), .8f, 6, sport == VOLLEY ? .7f : 1.4f);
    buzz(0, .5f, .08f);
    buzz(1, .5f, .08f);
    if (am_host) kicked(my_actor, ball, v); else net_msg(1, 0, "skick", "vv", ball, v);
}

static void touch_ball(void)
{
    if (!inside() || dead_or_grabbed()) return;
    if (sport == BOWLING) {
        if (bowler() != my_actor || !waits) { held = 0; return; }
        for (int h = 0; h < 2; h++) {
            if (!hand_ok[h]) continue;
            if (!held && grips[h] && !was_grip[h] && vdist(hand[h], ball) < 1) { held = 1; bowl_hand = h; sfx_me("tink", .4f); }
        }
        if (!held) return;
        ball = seen_ball = hand[bowl_hand];
        if (grips[bowl_hand]) return;
        held = 0;
        if (ball.x > -6 || fabsf(ball.z) > 3) { ball = seen_ball = (V3){ -14.5f, 1.08f, 2.3f }; tell("Roll it from behind the red line"); return; }
        ball.x = fmaxf(ball.x, -13); ball.z = clampf(ball.z, -.6f, .6f);
        kick(vmul(hand_v[bowl_hand], 1.7f));
        return;
    }
    if (now_s() < next_touch) return;
    for (int h = 0; h < 2; h++) {
        if (!hand_ok[h] || vdist(hand[h], ball) > size_ + .2f) continue;
        V3 away = vunit(vsub(ball, hand[h])), v;
        if (sport == VOLLEY) {                               // up and over the net, with a bit of help
            float to = ball.x > 0 ? -1 : 1;
            v = vadd(vmul(hand_v[h], .7f), vmul(away, 1.5f));
            v.x = clampf(v.x + to * 3.2f, -11, 11);
            v.z = clampf(v.z, -4, 4);
            v.y = clampf(v.y + 3.6f, ball.y < 2.4f ? 5.2f : -4, 8.5f);
        } else { v = vadd(vmul(hand_v[h], 1.4f), vmul(away, 1.5f)); if (vlen(v) > 20) v = vmul(vunit(v), 20); }
        kick(v);
        return;
    }
    if (sport != FOOTBALL || !body_ok) return;
    V3 away = { ball.x - body.x, 0, ball.z - body.z };
    if (vlen(away) > size_ + .38f || ball.y > body.y + .3f) return;
    V3 run = { body_v.x, 0, body_v.z };
    float fast = vlen(run);
    if (fast > 9) run = vmul(run, 9 / fast);
    kick(vup(vadd(vmul(run, 1.45f), vmul(vunit(away), 2.4f)), fast > 3 ? 2.6f : 1));
}

static void pin_falls(int i, float way)
{
    if (!(pins >> i & 1)) return;
    pins &= ~(1 << i);
    fell++;
    for (int k = 0; k < PINS; k++) {                         // and takes others with it
        if (!(pins >> k & 1)) continue;
        V3 d = vsub(pin_at(k), pin_at(i));
        float far_ = vlen(d), off = fabsf(angle_to(yaw_of(d), way));
        if (far_ < .75f && off < 48 && rand() % 100 < 72) pin_falls(k, yaw_of(d));
    }
}

static void bowl_next(void)
{
    int knocked = fell, all = pins == 0;
    score[turn_] += knocked + (all ? throw_ == 0 ? 10 : 5 : 0);
    char s[120];
    snprintf(s, sizeof s, all ? throw_ == 0 ? "STRIKE! %s gets 20" : "Spare! %s cleared the rest" : "%s knocked over %d", person_name(bowler()), knocked);
    games_all(s);
    thrown_at = 0;
    if (all || throw_ == 1) {
        throw_ = 0;
        pins = 1023;
        do { if (++turn_ >= score_n) { turn_ = 0; frame_++; } } while (frame_ <= 5 && person_of(bowler()) < 0);
    } else throw_ = 1;
    if (frame_ > 5) {
        int b = 0;
        for (int i = 1; i < score_n; i++) if (score[i] > score[b]) b = i;
        tell_bowl();
        games_sport_won(order[b], score[b]);
        return;
    }
    place_ball((V3){ -14.5f, 1.08f, 2.3f }, .5);
    tell_bowl();
}

static void fly(float dt)
{
    if (waits) return;
    V3 hit, n;
    speed.y -= (sport == VOLLEY ? 5.5f : 9.81f) * dt;
    float fast = vlen(speed), bounce = sport == BOWLING ? .1f : sport == VOLLEY ? .55f : .62f;
    V3 to = vadd(ball, vmul(speed, dt));
    if (fast > .1f && arena_wall(at_(ball), at_(vadd(to, vmul(vunit(speed), size_))), &hit, &n) && n.y < .7f) {
        ball = vsub(vadd(hit, vmul(n, size_ + .01f)), arena_place());
        float in = vdot(speed, n);
        if (in < 0) speed = vsub(speed, vmul(n, in * (1 + bounce)));
    } else ball = to;
    int down = ball.y <= size_ + (sport == BOWLING ? .04f : 0);
    if (down) {
        ball.y = size_ + (sport == BOWLING ? .04f : 0);
        if (speed.y < 0) speed.y = speed.y < -1.5f ? -speed.y * bounce : 0;
        float slow = expf(-(sport == BOWLING ? .05f : .55f) * dt);
        speed.x *= slow;
        speed.z *= slow;
    }
    if (!am_host) return;
    if (sport == FOOTBALL) {
        if (fabsf(ball.x) > 25 + size_ && fabsf(ball.x) < 27.2f && fabsf(ball.z) < 3.6f && ball.y < 2.5f) { point(ball.x > 0, "Goal for"); return; }          // red stands at +x: a ball in there is a goal for blue
        if (down && fast < .05f && !waits) waits = 1;
    } else if (sport == VOLLEY) {
        if (!down) return;
        int side = ball.x > 0 ? 0 : 1, in = fabsf(ball.x) < 9.25f && fabsf(ball.z) < 4.75f;
        point(in ? !side : !last_side, in ? "Point for" : "Out! Point for");
    } else {
        if (ball.x > -12 && fabsf(ball.z) > .76f && ball.x < 12) { ball.z = ball.z > 0 ? 1 : -1; speed.z = 0; ball.y = size_ - .02f; }       // the gutter
        for (int i = 0; i < PINS; i++) if (pins >> i & 1) { V3 p = pin_at(i); if (hypotf(p.x - ball.x, p.z - ball.z) < size_ + .1f) { pin_falls(i, yaw_of((V3){ p.x - ball.x + .1f, 0, p.z - ball.z })); speed.z += (ball.z - p.z) * 1.5f; speed.x *= .93f; tell_bowl(); } }
        if (thrown_at > 0 && (ball.x > 13 - size_ || now_s() - thrown_at > 9 || (down && fast < .3f))) { waits = 1; if (now_s() - thrown_at > 1.5) bowl_next(); else waits = 0; }
    }
}

static void sport_tick(float dt)
{
    int mine = arena_kind() == A_HALL;
    static uint32_t score_sign;
    if (!am_host && sport && now_s() - heard > 8 && !(sport == BOWLING && waits)) sport = 0;
    if (!mine || !sport) { drop(&ball_go); for (int i = 0; i < PINS; i++) drop(&pin_go[i]); if (!mine) sport = 0; (void)score_sign; return; }
    touch_ball();
    for (int k = 0; k < 2; k++) fly(dt / 2);
    if (!sport) return;
    if (am_host && now_s() > next_send && !held) tell_ball(0);
    seen_ball = vdist(seen_ball, ball) > 4 ? ball : vlerp(seen_ball, ball, 1 - expf(-22 * dt));
    if (!il2_alive(il2_held(ball_go))) { il2_drop(ball_go); ball_go = put(sport == FOOTBALL ? M_SOCCER : sport == VOLLEY ? M_VOLLEY : M_BOWL, seen_ball, 0, 1); }
    static float spin;
    spin = fmodf(spin + vlen(speed) * dt * 160, 360);
    move(ball_go, seen_ball, qturn(spin, yaw_of(speed), 0));
    if (sport != BOWLING) return;
    for (int i = 0; i < PINS; i++) {
        if (!il2_alive(il2_held(pin_go[i]))) { il2_drop(pin_go[i]); pin_go[i] = put(M_PIN, pin_at(i), 0, 1.25f); pin_since[i] = 0; }
        if (pins >> i & 1) { if (pin_since[i]) { pin_since[i] = 0; } move(pin_go[i], pin_at(i), qturn(0, 0, 0)); continue; }
        if (!pin_since[i]) { pin_since[i] = now_s(); pin_way[i] = rnd(40, 140); if (rand() % 3 == 0) sfx("tink", at_(pin_at(i)), .7f, 8, rnd(.6f, .9f)); }
        float t = (float)(now_s() - pin_since[i]);
        V3 p = vadd(pin_at(i), vmul((V3){ sinf(pin_way[i] * PI / 180), 0, cosf(pin_way[i] * PI / 180) }, fminf(t, .5f) * 1.6f));
        move(pin_go[i], t > 1.4f ? (V3){ 0, -30, 0 } : vup(p, .1f), qmul(qturn(0, pin_way[i], 0), qturn(90 * smooth(t / .3f), 0, 0)));
    }
    static int told = -1;
    if (bowler() == my_actor && waits && told != frame_ * 2 + throw_) { told = frame_ * 2 + throw_; tell("Your turn! Take the ball with a grip button. Round %d of 5. %s", frame_, bowl_text()); }
    if (bowler() != my_actor) told = -1;
}

// ---- parkour ----

static int course, reached;
static double left_at, next_paid;
static V3 safe;
static const Mark *course_mark(int c, int n) { const Mark *m; int k = arena_marks(&m); for (int i = 0; i < k; i++) if (m[i].kind == c && m[i].n == n) return &m[i]; return 0; }
static const char *const course_names[4] = { "", "Easy", "Medium", "Hard" };
const char *park_text(void)
{
    static char s[120];
    int n = 0;
    for (int c = 1; c < 4; c++) { char k[12]; snprintf(k, sizeof k, "best_par%d", c); int b = pr_get(k); if (b) n += snprintf(s + n, sizeof s - n, "%s %d.%02d s   ", course_names[c], b / 100, b % 100); else n += snprintf(s + n, sizeof s - n, "%s -   ", course_names[c]); }
    return s;
}
static void park_done(int c, float t)
{
    char k[12];
    snprintf(k, sizeof k, "best_par%d", c);
    int h = (int)(t * 100 + .5f), old = pr_get(k);
    sfx_me("flagwin", .8f);
    tell("%s course done in %.2f s!%s", course_names[c], t, !old || h < old ? " Your best time" : "");
    if (!old || h < old) pr_put(k, h);
    if (now_s() > next_paid) { next_paid = now_s() + 120; tell("%s", pr_give(W_COURSE * c, 0)); }
    net_msg(1, 0, "parkdone", "if", c, t);
    if (am_host) games_park_won(my_actor, c, t);
}
void park_begin(int c) { net_msg(1, 0, "parkgo", "i", c); arena_send_to(arena_spot(c - 1, my_actor % 10)); }
static void park_tick(void)
{
    if (arena_kind() != A_PARKOUR || !inside() || !body_ok) { course = 0; return; }
    for (int c = 1; c < 4; c++) {                            // on the first place of a course: it starts when you leave it
        const Mark *m = course_mark(c, 0);
        if (m && fabsf(body.x - m->at.x) < 2.7f && fabsf(body.z - m->at.z) < 3.2f) { course = c; reached = 0; left_at = now_s(); safe = m->at; return; }
    }
    if (!course) { if (body.y < 2.1f && !dead_or_grabbed()) teleport(at_(vup(arena_spot(0, my_actor % 5), 0)), 1); return; }
    const Mark *next = course_mark(course, reached + 1);
    if (next && fabsf(body.x - next->at.x) < 1.9f && fabsf(body.z - next->at.z) < 1.9f && body.y > next->at.y + .5f && body.y < next->at.y + 2.6f && (now_s() - left_at) > 1) {
        reached++;
        safe = next->at;
        if (course_mark(course, reached + 1)) { sfx_me("beep", .5f); tell("Checkpoint %d. %.1f s", reached, now_s() - left_at); } else { park_done(course, (float)(now_s() - left_at)); course = 0; safe = next->at; }
        return;
    }
    if (body.y < 2.05f && !dead_or_grabbed()) { sfx_me("splat", .5f); teleport(at_(vup(safe, .05f)), 1); }
}

// ---- the lobby ----

static uint32_t things[24], lobby_sign[2], decoys[90];     // decoys: what looks just like a player who hides
static double hidden[12], round_ends, next_pay;
static int hits, thing_n;
int range_best(void) { return pr_get("range_best"); }
int party_can_shoot(void) { return arena_kind() == A_LOBBY && inside() && body_ok && body.z > 1.5f && body.z < 5 && body.x > -12.5f && body.x < 18.5f; }
static V3 target_at(int i, V3 at) { at.x += sinf(clock_() * (.5f + .13f * (i % 4)) + i) * (i % 3 == 0 ? 0 : 1.6f); return at; }
static void range_sign(void)
{
    char s[160];
    snprintf(s, sizeof s, now_s() < round_ends ? "<color=#FFC83D>%d</color>   %.0f s" : "Shoot a target to start: 30 seconds\n<color=#FFC83D>Your best: %d</color>", now_s() < round_ends ? hits : range_best(), round_ends - now_s());
    sign_text(lobby_sign[1], s);
}
int party_pellet(V3 from, V3 to, int mine)
{
    const Mark *m;
    if (arena_kind() != A_LOBBY) return 0;
    int n = arena_marks(&m), steps = (int)(vdist(from, to) / .2f) + 1;
    for (int i = 0; i < n; i++) {
        if (m[i].kind || m[i].n > 9 || now_s() < hidden[m[i].n]) continue;
        V3 t = at_(target_at(m[i].n, m[i].at));
        for (int k = 0; k <= steps; k++) {
            V3 p = vlerp(from, to, k / (float)steps);
            if (fabsf(p.z - t.z) > .22f || hypotf(p.x - t.x, p.y - t.y) > .66f) continue;
            sfx("tink", t, .9f, 12, 1.3f);
            if (!mine) return 1;
            hidden[m[i].n] = now_s() + 1.2;
            for (int j = 0; j < 5; j++) beast_bit(M_BSPARK, t, vup(vmul(rball(), 4), 2), .6f, .3f, .02f, 1);
            if (now_s() > round_ends) { hits = 0; round_ends = now_s() + 30; tell("Go! 30 seconds"); }
            hits += hypotf(p.x - t.x, p.y - t.y) < .15f ? 2 : 1;       // the middle counts double
            return 1;
        }
    }
    return 0;
}
static void lobby_build(void)
{
    static const char *const stats[10] = { "frost", "mountain", "monkey", "roc", "wyrm", "widow", "kraken", "ember", "golem", "samurai" };
    const Mark *m;
    int n = arena_marks(&m);
    char k[24];
    for (int i = 0; i < n; i++) {
        if (m[i].kind == 0 && m[i].n < 12) { things[m[i].n] = put(M_TARGET, m[i].at, 0, 1); if (m[i].n + 1 > thing_n) thing_n = m[i].n + 1; }
        if (m[i].kind == 1 && m[i].n < 10) { snprintf(k, sizeof k, "hard_%s", stats[m[i].n]); if (pr_get(stats[m[i].n])) things[12 + m[i].n] = put(pr_get(k) ? M_TROPHYHARD : M_TROPHY, m[i].at, 90, 1); }
        if (m[i].kind == 2) { lobby_sign[m[i].n & 1] = sign("DoggoLeveling_Lobby", at_(m[i].at), m[i].n ? 0 : -90, m[i].n ? 9 : 7); if (!m[i].n) sign_text(lobby_sign[0], "Your trophies: one for each big boss you beat, a golden one on hard"); }
    }
}
static void lobby_tick(void)
{
    static int going;
    static double next;
    const Mark *m;
    int n = arena_marks(&m);
    for (int i = 0; i < n; i++) if (m[i].kind == 0 && m[i].n < 12) { V3 p = target_at(m[i].n, m[i].at); if (now_s() < hidden[m[i].n]) p.y -= 40; move(things[m[i].n], p, qturn(0, 0, 0)); }
    int now = now_s() < round_ends;
    if (now_s() > next || going != now) { next = now_s() + .5; range_sign(); }
    if (going && !now) {
        int best = hits > range_best();
        if (best) pr_put("range_best", hits);
        tell("Time! %d points%s", hits, best ? ". Your best" : "");
        if (now_s() > next_pay && hits > 4) { next_pay = now_s() + 120; tell("%s", pr_give(hits * 5 > W_RANGE ? W_RANGE : hits * 5, 0)); }
    }
    going = now;
}

// ---- the circle of the battle royale ----

#define POSTS 32
static uint32_t posts[POSTS];
static V3 ring_at;
static float ring_wide, ring_from, ring_to;
static double ring_since, ring_ends, ring_heard, ring_send, ring_hurt;
static int ring, ring_out;
int royale_on(void) { return ring; }
void royale_begin(V3 middle, float wide, float seconds) { ring = 1; ring_at = middle; ring_from = wide; ring_to = 7; ring_since = now_s() + 15; ring_ends = ring_since + seconds; ring_send = 0; }
void royale_end(void) { if (!ring) return; ring = 0; net_msg(1, 0, "ring", "vfb", ring_at, 0., 0); }
static void ring_tick(void)
{
    double now = now_s();
    if (ring && am_host) {
        float k = clamp01((float)((now - ring_since) / (ring_ends - ring_since)));
        ring_wide = lerpf(ring_from, ring_to, floorf(k * 6) / 6 + smooth(clamp01((k * 6 - floorf(k * 6)) * 2)) / 6);     // it closes in six steps, with a rest after each
        if (now > ring_send) { ring_send = now + .4; net_msg(0, 0, "ring", "vfb", ring_at, (double)ring_wide, 1); }
    } else if (ring && now - ring_heard > 6) ring = 0;
    if (!ring || !in_room) { if (posts[0]) for (int i = 0; i < POSTS; i++) drop(&posts[i]); ring_out = 0; ring = in_room ? ring : 0; return; }
    for (int i = 0; i < POSTS; i++) {
        float a = i * 2 * PI / POSTS + clock_() * .03f;
        void *go = il2_held(posts[i]);
        if (!il2_alive(go)) { il2_drop(posts[i]); go = simple_thing(M_ZONEWALL); posts[i] = il2_hold(go); }
        void *tr = go_transform(go);
        if (!tr) continue;
        game_place(tr, (V3){ ring_at.x + sinf(a) * ring_wide, ring_at.y - 10, ring_at.z + cosf(a) * ring_wide }, qturn(0, a * 180 / PI, 0));
        game_scale(tr, (V3){ fmaxf(ring_wide * .06f, .4f), 1.6f, 1 });
    }
    V3 me;
    if (inside() || dead_or_grabbed() || !my_head(&me, 0) || hypotf(me.x - ring_at.x, me.z - ring_at.z) <= ring_wide) { ring_out = 0; ring_hurt = now + 5; return; }
    if (!ring_out) { ring_out = 1; tell("You are outside the circle! Get back in, or you lose health"); buzz(0, 1, .4f); buzz(1, 1, .4f); }
    if (now > ring_hurt) { ring_hurt = now + 3; games_ring_hurt(); }
}

// ---- prop hunt: what others look like ----

static const int prop_models[] = { 0, M_PROPCRATE, M_PROPBARREL, M_PROPBUSH, M_PROPSTONE };
#define PROPS ((int)(sizeof prop_models / sizeof *prop_models) - 1)
static int my_prop = 1;
typedef struct { int actor, shape; uint32_t go; } Dress;
static Dress dress[24];
static uint32_t my_shape;
static int my_shown;
void prop_next(void) { my_prop = my_prop % PROPS + 1; publish_int("dgProp", my_prop); }
int prop_of(int actor) { if (!paint_is_prop(actor)) return 0; if (actor == my_actor) return my_prop; int k = person_of(actor), p = k >= 0 ? people[k].prop : 1; return p >= 1 && p <= PROPS ? p : 1; }

/// Everything of this player that can be seen, on or off.
static void show_person(Person *p, int on)
{
    static void *m_all, *t_rend, *m_enable;
    if (!m_all) {
        void *rend = il2_class("UnityEngine", "Renderer");
        t_rend = il2_held(il2_hold(il2_type(rend)));
        m_enable = il2_method(rend, "set_enabled", 1, 0);
        m_all = il2_method(il2_class("UnityEngine", "Component"), "GetComponentsInChildren", 2, "Type");
    }
    void *as = il2_held(p->h_assign);
    unsigned char yes = 1, v = on != 0;
    void *a[] = { t_rend, &yes }, *b[] = { &v }, *arr = m_all && m_enable && il2_alive(as) ? il2_call(m_all, as, a) : 0;
    for (int i = 0; i < il2_count(arr); i++) if (il2_alive(il2_items(arr)[i])) il2_call(m_enable, il2_items(arr)[i], b);
}
static void undress(Dress *q) { int k = person_of(q->actor); if (k >= 0) show_person(&people[k], 1); drop(&q->go); q->actor = 0; }
static void props_tick(void)
{
    static double next;
    int again = now_s() > next;
    if (again) next = now_s() + 1;
    for (int i = 0; i < 24; i++) if (dress[i].actor && (person_of(dress[i].actor) < 0 || prop_of(dress[i].actor) != dress[i].shape)) undress(&dress[i]);
    for (int i = 0; i < people_n; i++) {
        Person *p = &people[i];
        int shape = p->mine ? 0 : prop_of(p->actor), k = -1;
        if (!shape || !p->seen) continue;
        for (int j = 0; j < 24; j++) if (dress[j].actor == p->actor) k = j;
        for (int j = 0; j < 24 && k < 0; j++) if (!dress[j].actor) { k = j; dress[j] = (Dress){ p->actor, shape, il2_hold(simple_thing(prop_models[shape])) }; again = 1; break; }
        if (k < 0) continue;
        if (again) show_person(p, 0);
        void *tr = go_transform(il2_held(dress[k].go));
        float y;
        V3 feet = vup(p->head, -1.6f);
        if (ground(vup(p->head, .1f), 4, feet.y, &y)) feet.y = y;
        if (tr) game_place(tr, feet, qturn(0, p->actor * 47 % 90, 0));
    }
    int me = prop_of(my_actor);
    if (me != my_shown) { drop(&my_shape); my_shown = me; if (me) my_shape = il2_hold(simple_thing(prop_models[me])); }
    if (me) {                                                // small, in front of me, so I know what I am
        V3 h;
        float yaw;
        void *tr = go_transform(il2_held(my_shape));
        if (tr && my_head(&h, &yaw)) { game_place(tr, vadd(h, qrot(qturn(0, yaw, 0), (V3){ .28f, -.42f, .7f })), qturn(0, clock_() * 40, 0)); game_scale(tr, (V3){ .12f, .12f, .12f }); }
        if (trigger(0) && !was_pull[0]) { prop_next(); sfx_me("tink", .4f); }
    }
}

// ---- all of it ----

static uint32_t gem;
void party_clear(void)
{
    for (int i = 0; i < STALLS; i++) { drop(&stand[i]); drop(&ware[i]); }
    for (int i = 0; i < 24; i++) drop(&things[i]);
    for (int i = 0; i < 90; i++) drop(&decoys[i]);
    for (int i = 0; i < 2; i++) if (lobby_sign[i]) { sign_gone(lobby_sign[i]); lobby_sign[i] = 0; }
    for (int i = 0; i < PINS; i++) drop(&pin_go[i]);
    drop(&ball_go); drop(&gem);
    course = 0;
    round_ends = 0;
    body_ok = hand_ok[0] = hand_ok[1] = 0;
}
void party_build(int kind)
{
    if (kind == A_CASTLE) gem = put(M_HEARTSTONE, (V3){ 0, .62f, -11 }, 0, 1);
    if (kind == A_LOBBY) lobby_build();
    if (kind == A_VILLAGE) { const Mark *m; int n = arena_marks(&m); for (int i = 0; i < n && i < 90; i++) if (m[i].kind == 9 && m[i].n > 0 && m[i].n <= PROPS) decoys[i] = put(prop_models[m[i].n], m[i].at, i * 47 % 90, 1); }
    if (kind == A_PARKOUR) for (int c = 1; c < 4; c++) { const Mark *m = course_mark(c, 0); if (m && c <= 2) lobby_sign[c - 1] = 0; }
}
void party_tick(float dt)
{
    int k = arena_kind();
    ring_tick();
    if (k) hands(dt);
    if (k == A_ZOMBIES && inside()) zombie_shop();
    if (k == A_CASTLE && gem) move(gem, (V3){ 0, .62f + .06f * sinf(clock_() * 1.7f), -11 }, qturn(0, clock_() * 25, 0));
    if (k == A_LOBBY) lobby_tick();
    park_tick();
    sport_tick(dt);
    props_tick();
    for (int i = 0; i < 2; i++) { was_grip[i] = grips[i]; was_pull[i] = trigger(i); }
}

int party_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (il2_text_is(d[0], "sball")) {
        if (!host || am_host || !IS(1, "Int32") || !IS(2, "Vector3") || !IS(3, "Vector3") || !IS(4, "Boolean")) return 1;
        int s = UNBOX(d[1], int32_t);
        V3 p = UNBOX(d[2], V3), v = UNBOX(d[3], V3);
        if (s < 0 || s > 3 || !vfine(p) || !vfine(v)) return 1;
        heard = now_s();
        if (s != sport) { sport = s; size_ = s == FOOTBALL ? .35f : s == VOLLEY ? .24f : .16f; drop(&ball_go); seen_ball = p; held = 0; if (s != BOWLING) pins = 1023; }
        if (held || now_s() < next_touch - .1) return 1;     // I just hit it: the host hears that a moment later
        ball = p; speed = v; waits = UNBOX(d[4], unsigned char) != 0;
        return 1;
    }
    if (il2_text_is(d[0], "sbowl")) {
        if (!host || am_host || !IS(1, "Int32") || !IS(2, "Int32") || !IS(3, "Int32") || !IS(4, "Int32") || !IS(5, "Int32[]") || !IS(6, "Int32[]")) return 1;
        int c = il2_count(d[5]);
        if (c > 24 || il2_count(d[6]) != c) return 1;
        turn_ = UNBOX(d[1], int32_t); throw_ = UNBOX(d[2], int32_t); frame_ = UNBOX(d[3], int32_t); pins = UNBOX(d[4], int32_t) & 1023;
        if (turn_ < 0 || turn_ >= c) turn_ = 0;
        score_n = c;
        memcpy(order, il2_items(d[5]), c * 4);
        memcpy(score, il2_items(d[6]), c * 4);
        return 1;
    }
    if (il2_text_is(d[0], "skick")) { if (am_host && IS(1, "Vector3") && IS(2, "Vector3") && net_allowed(from, NET_SHOT, .15)) kicked(from, UNBOX(d[1], V3), UNBOX(d[2], V3)); return 1; }
    if (il2_text_is(d[0], "parkgo")) { if (host && IS(1, "Int32") && UNBOX(d[1], int32_t) >= 1 && UNBOX(d[1], int32_t) <= 3 && net_allowed(from, NET_PARK, 3)) { arena_send_to(arena_spot(UNBOX(d[1], int32_t) - 1, my_actor % 10)); } return 1; }
    if (il2_text_is(d[0], "parkdone")) {
        if (!IS(1, "Int32") || !IS(2, "Single") || !net_allowed(from, NET_DONE, 5)) return 1;
        int c = UNBOX(d[1], int32_t);
        float t = UNBOX(d[2], float);
        if (c < 1 || c > 3 || !(t > 1 && t < 3600)) return 1;
        if (inside()) tell("%s finished the %s course in %.2f s", person_name(from), course_names[c], t);
        if (am_host) games_park_won(from, c, t);
        return 1;
    }
    if (il2_text_is(d[0], "ring")) {
        if (!host || am_host || !IS(1, "Vector3") || !IS(2, "Single") || !IS(3, "Boolean") || !vfine(UNBOX(d[1], V3))) return 1;
        ring = UNBOX(d[3], unsigned char) != 0;
        ring_at = UNBOX(d[1], V3);
        ring_wide = clampf(UNBOX(d[2], float), 1, 2000);
        ring_heard = now_s();
        return 1;
    }
    return 0;
}
