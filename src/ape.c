// The Beast Titan of Attack on Quest 0.5.0h: its real model, pictures, moves and voice. They were made by the makers of Attack on Quest and are used here
// with their permission ("Mini, Attack on Quest", 29 December 2026) and with credit to them. They are not ours.
// All of it is inside the mod (ape.pak, apetex.bin and his voice in sounds.pak, made by tools/ape.py), so the version of the game does not matter.
// He fights the way he does there. The same numbers and messages as BeastTitan.cs of the PC mod: change them only in both.
// The host moves him and counts. Every player's own game says whether he got that player, and what that player's blades hit.
// The game's functions for skin on bones may be missing in a build that has no such titan, so the skin is laid over the bones here.
#include "ape.h"
#include "arena.h"
#include "beasts.h"
#include "forest.h"
#include "frost.h"
#include "game.h"
#include "games.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "rebels.h"
#include "sfx.h"
#include "titans.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.balign 4\n.previous\n"); extern const unsigned char name[]
DATA(ape_pak, "ape.pak");
DATA(apetex_bin, "apetex.bin");

enum { IDLE, STAND, WALK, LEGR, LEGL, ARMR, ARML, SLAM, GRAB, PICK, PICKL, PITCH, PITCHL, FALL, GETUP, EYES, KILLED, MOVES };
enum { OFF, COMING, ONE, DOWN, TWO, OVER };
enum { OP_STATE, OP_HIT, OP_GONE, OP_THROW, OP_VOICE, OP_FLARE };
enum { HIPS, HEAD, LARM, RARM, LFORE, RFORE, LHAND, RHAND, LUPLEG, RUPLEG, LLEG, RLEG, LFOOT, RFOOT, CHEST, NECK };
#define HEALTH 7000
#define CUTS_OFF 1000
#define ADDS 2500
#define COOLDOWN 5.
#define SLAM_AT 1.3
#define THROW_AT 2.07
#define ROCK_AT .7
#define FALLS_AT .93
#define YELL_AT 3
#define ROCK_SPEED 140
#define ROCK_WIDE 1.7f
#define HAND_WIDE 1.5f
#define SLAM_WIDE 7.5f
#define SLAM_HAND 5
#define NEAR_STOP 10
#define SEES 100
#define FORGETS 250
#define WAITS_MOST 120
#define CALLED 4
static const float lasts[MOVES] = { 0, 2.6f, 0, 0, 0, 0, 0, 2.75f, 3.1f, 2.6f, 2.6f, 3.4f, 3.4f, 1e9f, 4.97f, 7.46f, 1e9f };
static const float blend[MOVES] = { .75f, .05f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .4f, .4f, .4f, .4f };
static const float pace[] = { 0, 0, 10.8f, 9.2f, 9.2f, 10.4f, 10.4f };
static const char *const voices[8] = { "beastintro", "beastyell", "beasthurt", "beastworry", "beastkill1", "beastkill2", "beastkill3", "beastkill4" };

// ---- what is in the pack ----

#define BONES 80
#define NUMBERS 14
typedef struct { V3 v, n; float uv[2]; unsigned char b[4], w[4]; } Vert;
typedef struct { int bone; V3 a, b; float r; int limb; } Cap;
typedef struct { int n; float ends; int loop; const unsigned char *f; } Move;
typedef struct { float m[3][4]; } Mat;
typedef struct { int parent; V3 at; Q4 turn; } Rest;
static int bones, caps_n, verts_n, fps, mouth_n, rock_vn, rock_tn;
static const Rest *rest;
static const int *key;
static const Cap *caps;
static Move moves[MOVES];
static const Vert *verts;
static const int (*range)[2];
static const Mat *binds;
static struct { int n; const uint16_t *t; } tris[4];
static const struct { int at; V3 way; } *mouths;
static struct { int n; const unsigned char *e; } talk[8];
static const float (*rock_v)[8];
static const uint16_t *rock_t;

static int unpack(void)
{
    const unsigned char *p = ape_pak + 4;
#define INT4() (p += 4, *(const int *)(p - 4))
    if (memcmp(ape_pak, "APE1", 4)) return 0;
    bones = INT4(); rest = (const Rest *)p; p += bones * sizeof(Rest);
    key = (const int *)p; p += 64;
    caps_n = INT4(); caps = (const Cap *)p; p += caps_n * sizeof(Cap);
    int n = INT4(); fps = INT4();
    if (bones > BONES || n != MOVES) return 0;
    for (int i = 0; i < MOVES; i++) { moves[i].n = INT4(); moves[i].ends = *(const float *)p; p += 4; moves[i].loop = INT4(); moves[i].f = p; p += moves[i].n * (12 + bones * 8); }
    verts_n = INT4(); verts = (const Vert *)p; p += verts_n * sizeof(Vert);
    range = (const int (*)[2])p; p += 40;
    binds = (const Mat *)p; p += bones * sizeof(Mat);
    for (int i = 0; i < 4; i++) { tris[i].n = INT4(); tris[i].t = (const uint16_t *)p; p += (tris[i].n + tris[i].n % 2) * 2; }
    mouth_n = INT4(); mouths = (const void *)p; p += mouth_n * 16;
    n = INT4();
    for (int i = 0; i < n && i < 8; i++) { talk[i].n = INT4(); talk[i].e = p; p += (talk[i].n + 3) / 4 * 4; }
    rock_vn = INT4(); rock_tn = INT4(); rock_v = (const void *)p; p += rock_vn * 32; rock_t = (const uint16_t *)p;
    return n == 8;
}

// ---- how it stands ----

static int phase, act = -1, limbs, target = -1, left_, cues, walking, hunting, leads, soon, ok;
static double phase_at, act_at, heard, next_send, next_full, quiet, next_attack, next_target, next_way, called_at, last_hurt;
static float health, most_, part01, yaw;
static V3 pos, home, way_;                                   // what the host says
static float worn[5];                                        // what each limb took already, and his eyes
static uint32_t called[CALLED];
static int called_n;
// what I see
static uint32_t root, bar, fill, rock, joint[24], look_mat[5], look_tex[5], skin_mesh[4], skin_go[4], skin_va[4], skin_na[4], rock_mesh;
static V3 shown, hip_now, hip_was;
static float syaw, move_time, head_w, left_w, right_w, mouth_;
static double blend_at, next_skin, next_bolt, safe_until, next_cut[2], next_thrown, talk_at;
static int playing = -1, shown_limbs, stepped, talk_now = -1, voice = -1;
static Q4 q_now[BONES], q_was[BONES];
static struct { V3 at; Q4 q; } w_[BONES];                    // each bone in the world
static V3 sv_[11000], sn_[11000];
static int *map_[4], map_n[4];                               // which corners belong to which picture
static struct { uint32_t go, mesh[2]; V3 at, way, spin; float left; double born, ends; int rock, lies, used; } fly[10];

int ape_here(void) { return phase > OFF && phase < OVER; }
V3  ape_at(void) { return shown; }
static int fights(void) { return phase == ONE || phase == TWO; }
static int off(int limb) { return limbs >> limb & 1; }
static int lying(void) { return phase == DOWN || (off(0) && off(1)); }
static float quick(void) { return bosses_hard() ? 1.2f : 1; }
static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static float towards(float a, float b, float step) { float d = angle_to(a, b); return a + clampf(d, -step, step); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 bone_point(int b, V3 p) { return vadd(w_[b].at, qrot(w_[b].q, p)); }
static V3 key_at(int k) { return w_[key[k]].at; }
static V3 palm(int right) { return bone_point(key[right ? RHAND : LHAND], (V3){ 0, 1.3f, 0 }); }

static void fly_gone(int i) { drop(&fly[i].mesh[0]); drop(&fly[i].mesh[1]); drop(&fly[i].go); memset(&fly[i], 0, sizeof fly[i]); }
void ape_again(void)                                         // the shapes go, he himself stays
{
    for (int i = 0; i < 4; i++) { drop(&skin_mesh[i]); il2_drop(skin_go[i]); skin_go[i] = 0; il2_drop(skin_va[i]); il2_drop(skin_na[i]); skin_va[i] = skin_na[i] = 0; }
    for (int i = 0; i < 24; i++) { il2_drop(joint[i]); joint[i] = 0; }
    il2_drop(fill); fill = 0;
    drop(&bar); drop(&rock); drop(&root);
    for (int i = 0; i < 10; i++) if (fly[i].used) fly_gone(i);
    for (int i = 0; i < 5; i++) { drop(&look_mat[i]); drop(&look_tex[i]); }
    drop(&rock_mesh);
}
static void clear(void)
{
    ape_again();
    if (talk_now >= 0) sfx_stop(voice, voices[talk_now]);
    phase = OFF; act = playing = talk_now = -1; limbs = shown_limbs = leads = hunting = walking = 0;
    for (int i = 0; i < called_n; i++) il2_drop(called[i]);
    called_n = 0;
}
static void remove_him(void) { clear(); quiet = now_s() + 2; }      // late messages must not bring him back

const char *ape_status(void)
{
    static char s[200];
    int h = (int)ceilf(part01 * 100);
    if (phase == COMING) return "The Beast Titan is coming!";
    if (phase == ONE) snprintf(s, sizeof s, "Beast Titan: %d%% health left. %s", h, lying() ? "Both his legs are off!" : "A strong cut takes off an arm or a leg.");
    else if (phase == DOWN) snprintf(s, sizeof s, "The Beast Titan is down and has called titans. %d left, then he gets up again!", left_);
    else if (phase == TWO) snprintf(s, sizeof s, "Beast Titan, second round: %d%% health left.", h);
    else return "He is not here.";
    return s;
}

// ---- the host ----

static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }
static void doit(int what) { act = what; act_at = now_s(); cues = 0; soon = 1; }
static void speaks(int what);
static void say_voice(int what) { net_msg(1, 0, "ape", "ii", OP_VOICE, what); speaks(what); }

static void send_state(int sure)
{
    double t = now_s();
    soon = 0;
    next_send = t + .125;
    heard = t;
    float f[NUMBERS] = { phase, pos.x, pos.y, pos.z, yaw, act, act >= 0 ? (float)(t - act_at) : 0, part01, limbs, hunting ? target : -1, walking, left_, (float)(t - phase_at), most_ };
    net_msg(sure, 0, "ape", "iF", OP_STATE, f, NUMBERS);
}

static void thunder(V3 p);
void ape_summon(V3 where, V3 from)
{
    if (!ok || now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    remove_him();
    quiet = 0;
    leads = 1;
    home = pos = shown = where;
    yaw = syaw = yaw_of(vsub(from, where));
    most_ = health = HEALTH * frost_crowd();
    part01 = 1; left_ = CALLED; target = -1; last_hurt = -100; next_way = 0;
    memset(worn, 0, sizeof worn);
    next_attack = now_s() + 8;
    next(COMING);
    doit(STAND);
    send_state(1);
    frost_announce("Lightning! The Beast Titan is here!");
}
static void escapes(void) { thunder(shown); if (ape_here()) tell("The Beast Titan is escaping!"); remove_him(); }
void ape_dismiss(void) { if (!am_host || !phase) return; net_msg(1, 0, "ape", "ii", OP_GONE, 0); escapes(); }
void ape_weaken(int percent)
{
    if (!am_host || !fights()) { note("Not now: he can't be hurt"); return; }
    health = fmaxf(1, health * (100 - percent) / 100);
    part01 = health / most_;
    soon = 1;
    note("The Beast Titan lost %d%% of his health", percent);
}
void ape_order(int what)
{
    if (!am_host || !fights() || lying()) { note("Not now: he can't do that"); return; }
    target = my_actor; hunting = 1; next_target = now_s() + 15;
    if (what < 0) { say_voice(0); note("He is coming for you"); soon = 1; return; }
    if (act >= 0) { note("Wait until he is done"); return; }
    if (off(2) && off(3)) { note("He has no arms left for that"); return; }
    if (what == PICK && off(3)) what = PICKL;
    next_attack = now_s() + COOLDOWN + 2;
    doit(what);
}

static int head_of(int actor, V3 *head)
{
    int i = actor > 0 ? person_of(actor) : -1;
    if (i < 0) return 0;
    if (people[i].mine) return my_head(head, 0);
    *head = people[i].head;
    return people[i].seen;
}
/// The floor under him. It is looked for between his feet, below his body.
static float floor_here(V3 p, float near) { float y; return ground((V3){ p.x, near + 6, p.z }, 80, near, &y) ? y : near; }

static int gait(int goes) { return off(1) ? LEGR : off(0) ? LEGL : !goes ? IDLE : off(3) ? ARMR : off(2) ? ARML : WALK; }

static void hunt(double t, float dt)
{
    V3 head = { 0, 0, 0 }, to;
    walking = 0;
    if (t > next_target) {
        next_target = t + 1;
        target = -1;
        float near = 1e9f;
        for (int i = 0; i < people_n; i++) {
            V3 h;
            if (!(people[i].mine || people[i].has_mod) || !head_of(people[i].actor, &h) || in_arena(h) || (people[i].mine && dead_or_grabbed())) continue;
            if (flat(h, pos) < near) { near = flat(h, pos); target = people[i].actor; }
        }
    }
    int have = target >= 0 && head_of(target, &head);
    float far = have ? flat(head, pos) : 1e9f, turn = boss_turn();
    if (hunting) { if (far > FORGETS && t > last_hurt + 10) hunting = 0; }
    else if (have && ((far < SEES && (t - phase_at < 6 || fabsf(angle_to(yaw, yaw_of(vsub(head, pos)))) < 90)) || t < last_hurt + 3)) { hunting = 1; next_attack = t + COOLDOWN; say_voice(0); }
    if (lying()) return;
    if (hunting && have) {
        to = head;
        int aims = act < 0 || ((act == SLAM || act == GRAB) && t - act_at < .9) || act == PICK || act == PICKL;
        if (aims && far > 3) yaw = towards(yaw, yaw_of(vsub(head, pos)), turn * dt);
        if (act < 0 && t > next_attack && !(off(2) && off(3))) {
            next_attack = t + COOLDOWN / quick();
            if (far < 50) doit(fabsf(head.y - 1.6f - pos.y) < 10 ? SLAM : GRAB); else { doit(off(3) ? PICKL : PICK); next_attack += 3; }
            return;
        }
    } else {
        if (t > next_way) { next_way = t + 20; way_ = vadd(home, (V3){ rnd(-100, 100), 0, rnd(-100, 100) }); }
        to = way_;
        far = flat(to, pos);
        if (act < 0 && far > NEAR_STOP) yaw = towards(yaw, yaw_of(vsub(to, pos)), turn * dt);
    }
    if (act >= 0 || far < NEAR_STOP || fabsf(angle_to(yaw, yaw_of(vsub(to, pos)))) > 60) return;      // first he turns around
    walking = 1;
    float step = fminf(pace[gait(1)] * quick(), far - NEAR_STOP + 2) * dt;
    pos = forest_around(vadd(pos, vmul(ahead(yaw), step)), to, 3.5f, step);      // around the new trees and houses
}

/// He lies there until the titans he called are dead.
static void waits(double t)
{
    walking = 0;
    if (t - phase_at > YELL_AT && called_at < phase_at) {
        called_at = t;
        left_ = CALLED;
        say_voice(1);
        frost_announce("The Beast Titan calls titans! Kill all four before he gets up");
        for (int i = 0; i < CALLED; i++) {
            V3 p = vadd(pos, vmul(ahead(yaw + 45 + i * 90), 35));
            p.y = floor_at(p, pos.y);
            void *go = spawn_titan_at(i % 2 ? "Abnormal" : "Normal", 0, p);
            if (go) called[called_n++] = il2_hold(go);
        }
    }
    if (called_at < phase_at || t < called_at + 2) return;
    int alive = 0;
    for (int i = 0; i < called_n; i++) alive += il2_alive(il2_held(called[i])) != 0;
    if (!called_n) alive = left_;                            // the old host called them: I can only wait
    if (alive != left_) { left_ = alive; soon = 1; }
    if (left_ > 0 && t - called_at < (called_n ? WAITS_MOST : 30)) return;
    for (int i = 0; i < called_n; i++) il2_drop(called[i]);
    called_n = 0;
    health = most_; part01 = 1; limbs = left_ = 0; hunting = 1;
    memset(worn, 0, sizeof worn);
    next_attack = t + 7;
    next(TWO);
    doit(GETUP);
    frost_announce("The Beast Titan gets up again. Now finish him!");
}

static void lead(float dt)
{
    double t = now_s();
    if (!leads) { leads = 1; health = part01 * most_; home = pos; called_at = t; called_n = 0; next_attack = t + 3; }      // the old host has left: I go on from what I have seen
    if (act >= 0 && t - act_at > lasts[act]) {
        int done = act;
        act = -1; soon = 1;
        if ((done == PICK || done == PICKL) && !lying()) doit(done == PICK ? PITCH : PITCHL);
    }
    if (lying() && act != FALL && phase != COMING) doit(FALL);
    if (phase == COMING) { if (t - phase_at > 5) next(ONE); } else if (phase == DOWN) waits(t); else if (fights()) hunt(t, dt);
    if (walking) { float y = floor_here(pos, pos.y); pos.y += clampf(y - pos.y, -12 * dt, 12 * dt); }
    if (t > next_full) { next_full = t + 3; send_state(1); } else if (t > next_send || soon) send_state(soon);
}

static void won(void);
/// Somebody hit him. limb: 0 1 his legs, 2 3 his arms, 4 his eyes, -1 the rest. As much as you can do: there is no limit.
static void damage(int limb, float amount)
{
    if (!fights() || !(amount > 0) || limb > 4 || (limb >= 0 && limb < 4 && off(limb))) return;
    last_hurt = now_s();
    health -= amount;
    part01 = fmaxf(0, health / most_);
    soon = 1;
    if (limb >= 0) {
        worn[limb] += amount;
        if (amount >= CUTS_OFF || worn[limb] >= ADDS) {
            worn[limb] = 0;
            if (limb < 4) { limbs |= 1 << limb; if (health > 0) say_voice(2); if (limb > 1 && act >= PICK && act <= PITCHL) act = -1; }
            else if (health > 0 && !lying() && act != EYES) { doit(EYES); say_voice(3); }
        }
    }
    if (health > 0) return;
    if (phase == ONE) { called_at = -1e9; left_ = CALLED; next(DOWN); doit(FALL); send_state(1); return; }
    next(OVER);
    doit(KILLED);
    send_state(1);
    frost_announce("The Beast Titan is beaten!");
    won();
}

// ---- messages ----

static void throws(V3 a, V3 w);
static double look_until;
int ape_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (!il2_text_is(d[0], "ape")) return 0;
    if (!IS(1, "Int32") || n < 3) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == OP_STATE) {
        if (!host || am_host || t < quiet || !IS(2, "Single[]") || il2_count(d[2]) < NUMBERS || !ok) return 1;
        const float *f = (const float *)il2_items(d[2]);
        for (int i = 0; i < NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int p = (int)f[0], a = (int)f[5];
        if (p <= OFF || p > OVER || a < -1 || a >= MOVES || (p == OVER && !phase)) return 1;
        int dies = p == OVER && phase != OVER;
        if (!phase) { clear(); shown = (V3){ f[1], f[2], f[3] }; syaw = fmodf(f[4], 360); shown_limbs = (int)f[8] & 15; }
        pos = (V3){ f[1], f[2], f[3] }; yaw = fmodf(f[4], 360);
        double at = t - fmaxf(0, f[6]);
        if (a != act || (a >= 0 && a != FALL && fabs(at - act_at) > .6)) { act = a; act_at = at; cues = 0; }
        part01 = clamp01(f[7]); limbs = (int)f[8] & 15; target = (int)f[9]; hunting = target >= 0; walking = f[10] > 0; left_ = (int)f[11]; phase_at = t - f[12]; most_ = fmaxf(1, f[13]);
        phase = p; heard = t; leads = 0;
        if (dies) won();
    } else if (op == OP_HIT) {
        if (am_host && IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && net_few(from, NET_HITS, 4, .3)) damage(UNBOX(d[2], int32_t), UNBOX(d[3], float));
    } else if (op == OP_GONE) { if (host && !am_host && phase) escapes(); }
    else if (op == OP_THROW) { if (host && !am_host && phase && IS(2, "Vector3") && IS(3, "Vector3") && vfine(UNBOX(d[2], V3)) && vfine(UNBOX(d[3], V3))) throws(UNBOX(d[2], V3), UNBOX(d[3], V3)); }
    else if (op == OP_VOICE) { if (IS(2, "Int32") && phase) { int v = UNBOX(d[2], int32_t); if (v >= 0 && v < 8 && (v > 3 || host)) speaks(v); } }
    else if (op == OP_FLARE) look_until = t + 2;
    return 1;
}

// ---- what everyone sees and hears ----

static void speaks(int what)
{
    if (talk_now >= 0) sfx_stop(voice, voices[talk_now]);
    talk_now = what;
    talk_at = now_s();
    voice = sfx(voices[what], playing >= 0 ? key_at(HEAD) : vup(shown, 20), 1, 40, 1);
}
static void bolt(V3 p)
{
    beast_bit(M_BOLT, p, (V3){ 0, 0, 0 }, .25f, rnd(2.4f, 4), .1f, 0);
    for (int i = 0; i < 4; i++) beast_bit(M_BSPARK, vup(p, 1), vup(vmul(rball(), 14), 6), .7f, 1, .05f, 1);
}
static void thunder(V3 p) { sfx("blast", p, 1, 120, .6f); sfx("rumble", p, 1, 120, .7f); bolt(p); }
static void dust(V3 p, float wide, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(vadd(p, vmul(ahead(i * 360.f / n), wide * .3f)), .5f), vup(vmul(ahead(i * 360.f / n), wide), 1), 1.2f, 1.5f, wide * .35f, 0); }
static int cue(int n, double when) { double t = now_s() - act_at; if (t < when || cues >> n & 1) return 0; cues |= 1 << n; return t < when + 1; }
static void blood(V3 p, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BLOOD, p, vup(vmul(rball(), 7), 4), .8f, rnd(.25f, .6f), .05f, 1); beast_bit(M_BFLUFF, p, (V3){ 0, 3, 0 }, 1.2f, .8f, 2, 0); }

static void won(void)
{
    phase_at = now_s();
    il2_drop(fill); fill = 0;
    drop(&bar);
    sfx("death", vup(shown, 10), 1, 80, .8f);
    pr_won_boss("ape", "Beast Titan");
}

static void *picture_of(int i)                               // 0 Skin2, 1 Skin1, 2 Skin3, 3 Hair, 4 Bark
{
    void *m = il2_held(look_mat[i]), *base;
    if (il2_alive(m)) return m;
    const unsigned char *p = apetex_bin;
    for (int k = 0; k < i; k++) p += 16 + ((const int *)p)[3];
    const int *h = (const int *)p;
    int w = h[0], hi = h[1], bytes = h[3];
    if (quality() == 0 && w > 512) { bytes -= w * hi / 2; p += w * hi / 2; w /= 2; hi /= 2; }
    if (!(base = paint_of(M_BSPARK)) || !(m = material_like(base))) return 0;
    void *t = texture_small(p + 16, bytes, w, hi, h[2]);
    if (!t) return 0;
    texture_slant(t, 4);
    material_picture(m, t, 0, 1);
    il2_drop(look_mat[i]); il2_drop(look_tex[i]);
    look_mat[i] = il2_hold(m); look_tex[i] = il2_hold(t);
    return m;
}

static void sample(int m, float time)
{
    const Move *o = &moves[m];
    float f = clampf(time * fps, 0, o->n - 1.001f), k;
    int a = (int)f, b = a + 1 < o->n ? a + 1 : o->n - 1, size = 12 + bones * 8;
    k = f - a;
    const float *ha = (const float *)(o->f + a * size), *hb = (const float *)(o->f + b * size);
    const int16_t *qa = (const int16_t *)(ha + 3), *qb = (const int16_t *)(hb + 3);
    float mix = smooth((float)(now_s() - blend_at) / blend[m]);
    hip_now = vlerp((V3){ ha[0], ha[1], ha[2] }, (V3){ hb[0], hb[1], hb[2] }, k);
    if (mix < 1) hip_now = vlerp(hip_was, hip_now, mix);
    for (int i = 0; i < bones; i++, qa += 4, qb += 4) {
        float q[4], l = 0;
        for (int j = 0; j < 4; j++) q[j] = (qa[j] + (qb[j] - qa[j]) * k) / 32767;
        if (mix < 1) {                                       // from how he stood before
            const float *w = &q_was[i].x;
            float s = w[0] * q[0] + w[1] * q[1] + w[2] * q[2] + w[3] * q[3] < 0 ? -1 : 1;
            for (int j = 0; j < 4; j++) q[j] = w[j] * (1 - mix) + q[j] * s * mix;
        }
        for (int j = 0; j < 4; j++) l += q[j] * q[j];
        l = 1 / sqrtf(l > 1e-9f ? l : 1);
        q_now[i] = (Q4){ q[0] * l, q[1] * l, q[2] * l, q[3] * l };
    }
}
/// Every bone in the world, from this one on: a bone always comes after the one it hangs on.
static void place_bones(int first)
{
    Q4 r = qturn(0, syaw, 0);
    for (int i = first; i < bones; i++) {
        int p = rest[i].parent;
        if (p < 0) { w_[i].at = vadd(shown, qrot(r, hip_now)); w_[i].q = qmul(r, q_now[i]); }
        else { w_[i].at = vadd(w_[p].at, qrot(w_[p].q, rest[i].at)); w_[i].q = qmul(w_[p].q, q_now[i]); }
    }
}
/// Turns a bone in the world so that what points along a comes to point along b, this much.
static void bend(int b, V3 from, V3 to, float weight, float most)
{
    from = vunit(from); to = vunit(to);
    V3 axis = vcross(from, to);
    float l = vlen(axis), a = fminf(atan2f(l, vdot(from, to)), most) * weight;
    if (l < 1e-4f) return;
    axis = vmul(axis, sinf(a / 2) / l);
    Q4 q = qmul((Q4){ axis.x, axis.y, axis.z, cosf(a / 2) }, w_[b].q);
    int p = rest[b].parent;
    Q4 up = p < 0 ? qturn(0, syaw, 0) : w_[p].q;
    q_now[b] = qmul((Q4){ -up.x, -up.y, -up.z, up.w }, q);
    place_bones(b);
}

static void pose(float dt)
{
    int m = act >= 0 ? act : gait(walking);
    double t = now_s();
    if (m != playing) {
        if (playing >= 0) { memcpy(q_was, q_now, sizeof q_was); hip_was = hip_now; blend_at = t; } else blend_at = -9;
        playing = m;
        move_time = 0; stepped = 0;
    }
    float before = move_time, ends = moves[m].ends;
    move_time = act >= 0 ? fminf((float)(t - act_at) * (m == STAND ? .4f : 1), ends) : move_time + dt * (walking ? quick() : m == IDLE ? 1 : .25f);
    if (moves[m].loop) { move_time = fmodf(move_time, ends); if (move_time < before) stepped = 0; }
    sample(m, move_time);
    place_bones(0);
    if (act < 0 && walking) for (int i = 0; i < 2; i++) if (!(stepped >> i & 1) && move_time > ends * (i ? .74f : .26f)) {
        stepped |= 1 << i;
        V3 p = key_at(i ? RFOOT : LFOOT);
        p.y = shown.y;
        sfx("step", p, 1, 45, .75f);
        dust(p, 4, 4);
    }
    // his head follows the one he is after, and his hands reach for whoever comes too close
    V3 head = { 0, 0, 0 };
    int have = fights() && target >= 0 && !lying() && head_of(target, &head), idle = act < 0;
    float far = have ? vdist(head, shown) : 1e9f, k = fminf(1, 4 * dt), side = have ? angle_to(syaw, yaw_of(vsub(head, shown))) : 0;
    head_w += ((have && (idle || act == SLAM || act == GRAB) ? .9f : 0) - head_w) * fminf(1, 2 * dt);
    left_w += ((have && idle && far < 12 && !off(2) && side < 5) - left_w) * k;
    right_w += ((have && idle && far < 12 && !off(3) && side > -5) - right_w) * k;
    if (!have) return;
    if (head_w > .01f) bend(key[HEAD], qrot(w_[key[HEAD]].q, (V3){ 0, 0, 1 }), vsub(head, key_at(HEAD)), head_w, 1.1f);
    for (int s = 0; s < 2; s++) {
        float w = s ? right_w : left_w;
        if (w > .01f) for (int i = 0; i < 6; i++) { int b = key[i % 2 ? (s ? RARM : LARM) : (s ? RFORE : LFORE)]; bend(b, vsub(key_at(s ? RHAND : LHAND), w_[b].at), vsub(head, w_[b].at), w * .6f, PI); }
    }
}

/// The skin over the bones, seen from where he stands.
static void skin(int from, int to)
{
    static Mat m[BONES];
    Q4 r = qturn(0, -syaw, 0);
    for (int i = 0; i < bones; i++) {
        V3 at = qrot(r, vsub(w_[i].at, shown));
        Q4 q = qmul(r, w_[i].q);
        V3 c[3] = { qrot(q, (V3){ 1, 0, 0 }), qrot(q, (V3){ 0, 1, 0 }), qrot(q, (V3){ 0, 0, 1 }) };
        const Mat *b = &binds[i];
        for (int j = 0; j < 4; j++) {
            m[i].m[0][j] = c[0].x * b->m[0][j] + c[1].x * b->m[1][j] + c[2].x * b->m[2][j];
            m[i].m[1][j] = c[0].y * b->m[0][j] + c[1].y * b->m[1][j] + c[2].y * b->m[2][j];
            m[i].m[2][j] = c[0].z * b->m[0][j] + c[1].z * b->m[1][j] + c[2].z * b->m[2][j];
        }
        m[i].m[0][3] += at.x; m[i].m[1][3] += at.y; m[i].m[2][3] += at.z;
    }
    static V3 open[11000];
    static int was;
    if (from == 0) {
        if (mouth_ > .01f || was) { for (int i = 0; i < mouth_n; i++) open[mouths[i].at] = vmul(mouths[i].way, mouth_); was = mouth_ > .01f; }
    }
    for (int i = from; i < to; i++) {
        const Vert *v = &verts[i];
        V3 p = v->v, o = { 0, 0, 0 }, n = { 0, 0, 0 };
        if (was && i < range[0][1]) p = vadd(p, open[i]);
        for (int k = 0; k < 4 && v->w[k]; k++) {
            const Mat *a = &m[v->b[k]];
            float w = v->w[k] / 255.f;
            o.x += w * (a->m[0][0] * p.x + a->m[0][1] * p.y + a->m[0][2] * p.z + a->m[0][3]);
            o.y += w * (a->m[1][0] * p.x + a->m[1][1] * p.y + a->m[1][2] * p.z + a->m[1][3]);
            o.z += w * (a->m[2][0] * p.x + a->m[2][1] * p.y + a->m[2][2] * p.z + a->m[2][3]);
            n.x += w * (a->m[0][0] * v->n.x + a->m[0][1] * v->n.y + a->m[0][2] * v->n.z);
            n.y += w * (a->m[1][0] * v->n.x + a->m[1][1] * v->n.y + a->m[1][2] * v->n.z);
            n.z += w * (a->m[2][0] * v->n.x + a->m[2][1] * v->n.y + a->m[2][2] * v->n.z);
        }
        sv_[i] = o; sn_[i] = n;
    }
}

/// The corners of one picture between these numbers as a shape of its own. at: everything around that point.
static void *shape_of(int k, int from, int to, V3 at)
{
    int vn = 0, tn = 0, *new_ = malloc(verts_n * sizeof(int)), *t = malloc(tris[k].n * sizeof(int));
    V3 *v = malloc(verts_n * sizeof(V3)), *n = malloc(verts_n * sizeof(V3));
    float *uv = malloc(verts_n * 8);
    void *m = 0;
    int *map = from == 0 && to == verts_n ? malloc(verts_n * sizeof(int)) : 0;
    for (int i = 0; i < verts_n; i++) new_[i] = -1;
    for (int i = 0; i + 2 < tris[k].n; i += 3) {
        const uint16_t *c = tris[k].t + i;
        if (c[0] < from || c[0] >= to) continue;
        for (int j = 0; j < 3; j++) {
            if (new_[c[j]] < 0) {
                if (map) map[vn] = c[j];
                v[vn] = vsub(sv_[c[j]], at); n[vn] = sn_[c[j]];
                uv[vn * 2] = verts[c[j]].uv[0]; uv[vn * 2 + 1] = verts[c[j]].uv[1];
                new_[c[j]] = vn++;
            }
            t[tn++] = new_[c[j]];
        }
    }
    if (tn) m = mesh_raw(v, n, uv, vn, t, tn);
    if (map) { free(map_[k]); map_[k] = map; map_n[k] = vn; }
    free(new_); free(t); free(v); free(n); free(uv);
    return m;
}

static int build(void)
{
    if (il2_alive(il2_held(root))) return 1;
    void *mats[5];
    for (int i = 0; i < 5; i++) if (!(mats[i] = picture_of(i))) return 0;
    if (root) { for (int i = 0; i < 4; i++) { il2_drop(skin_go[i]); skin_go[i] = 0; } il2_drop(root); root = 0; }
    void *go = thing("DoggoLeveling_BeastTitan", 0, shown, 0, 0), *tr = go_transform(go);
    if (!go) return 0;
    root = il2_hold(go);
    skin(0, verts_n);
    for (int k = 0; k < 4; k++) {
        void *m = shape_of(k, 0, verts_n, (V3){ 0, 0, 0 }), *o = m ? thing("skin", tr, (V3){ 0, 0, 0 }, m, mats[k]) : 0;
        if (!o) { drop(&root); return 0; }
        drop(&skin_mesh[k]);
        skin_mesh[k] = il2_hold(m); skin_go[k] = il2_hold(o);
        il2_drop(skin_va[k]); il2_drop(skin_na[k]); skin_va[k] = skin_na[k] = 0;
    }
    int layer = hook_layer();
    for (int i = 0; i < caps_n && i < 24; i++) {
        void *o = thing("touch", 0, w_[caps[i].bone].at, 0, 0);
        il2_drop(joint[i]);
        joint[i] = o ? il2_hold(o) : 0;
        if (!o) continue;
        tr_under(go_transform(o), tr);
        boss_bar(go_transform(o), caps[i].a, caps[i].b, caps[i].r, layer);
        if (caps[i].limb >= 0 && caps[i].limb < 4 && shown_limbs >> caps[i].limb & 1) go_show(o, 0);
    }
    return 1;
}

static void draw(V3 me)
{
    double t = now_s();
    void *tr = go_transform(il2_held(root));
    if (!tr) return;
    game_place(tr, shown, qturn(0, syaw, 0));
    for (int i = 0; i < caps_n && i < 24; i++) { void *j = go_transform(il2_held(joint[i])); if (j) game_place(j, w_[caps[i].bone].at, w_[caps[i].bone].q); }
    if (t < next_skin) return;
    float far = vdist(me, shown);
    int q = quality();
    next_skin = t + (far > 140 ? 1 / 15. : q < 2 ? 1 / 24. : q < 4 ? 1 / 36. : 1 / 80.);
    skin(0, verts_n);
    for (int i = 0; i < 4; i++) if (shown_limbs >> i & 1) {  // what is off is folded into the stump
        V3 p = qrot(qturn(0, -syaw, 0), vsub(key_at(i == 0 ? LLEG : i == 1 ? RLEG : i == 2 ? LFORE : RFORE), shown));
        for (int k = 0; k < range[i + 1][1]; k++) sv_[range[i + 1][0] + k] = p;
    }
    static V3 v[11000], n[11000];
    for (int k = 0; k < 4; k++) {
        if (!map_[k]) continue;
        for (int i = 0; i < map_n[k]; i++) { v[i] = sv_[map_[k][i]]; n[i] = sn_[map_[k][i]]; }
        mesh_move(il2_held(skin_mesh[k]), &skin_va[k], &skin_na[k], v, n, map_n[k]);
    }
}

static int fly_new(void) { for (int i = 0; i < 10; i++) if (!fly[i].used) return i; fly_gone(0); return 0; }

/// An arm or a leg comes off and falls next to him, or all of them are back.
static void limbs_now(void)
{
    if (shown_limbs == limbs) return;
    for (int i = 0; i < 4; i++) {
        int gone = limbs >> i & 1;
        if (gone == (shown_limbs >> i & 1)) continue;
        if (gone) {
            int from = range[i + 1][0], n = range[i + 1][1], f = fly_new();
            V3 c = { 0, 0, 0 };
            skin(from, from + n);
            for (int k = 0; k < n; k++) c = vadd(c, sv_[from + k]);
            c = vmul(c, 1.f / n);
            V3 at = vadd(shown, qrot(qturn(0, syaw, 0), c)), side = vsub(at, shown);
            side.y = 0;
            void *o = thing("DoggoLeveling_ApeLimb", 0, at, 0, 0);
            if (o) {
                memset(&fly[f], 0, sizeof fly[f]);
                fly[f].go = il2_hold(o); fly[f].at = at; fly[f].way = vup(vmul(vunit(side), 5), 6); fly[f].spin = (V3){ rnd(-90, 90), syaw, rnd(-90, 90) }; fly[f].born = now_s(); fly[f].ends = now_s() + 14; fly[f].used = 1;
                for (int k = 0, s = 0; k < 4 && s < 2; k++) { void *m = shape_of(k, from, from + n, c), *mat = picture_of(k); if (m) { fly[f].mesh[s++] = il2_hold(m); thing("part", go_transform(o), (V3){ 0, 0, 0 }, m, mat); } }
            }
            blood(at, 10);
            sfx("tear", at, 1, 40, .8f);
        }
        for (int k = 0; k < caps_n && k < 24; k++) if (caps[k].limb == i) { void *o = il2_held(joint[k]); if (il2_alive(o)) go_show(o, !gone); }
    }
    shown_limbs = limbs;
    next_skin = 0;
}

static void *rock_thing(V3 at)
{
    void *m = il2_held(rock_mesh), *mat = picture_of(4), *o;
    if (!il2_alive(m)) {
        static V3 v[128], n[128];
        static float uv[256];
        static int t[600];
        if (rock_vn > 128 || rock_tn > 600) return 0;
        for (int i = 0; i < rock_vn; i++) { memcpy(&v[i], rock_v[i], 12); memcpy(&n[i], rock_v[i] + 3, 12); uv[i * 2] = rock_v[i][6]; uv[i * 2 + 1] = rock_v[i][7]; }
        for (int i = 0; i < rock_tn; i++) t[i] = rock_t[i];
        if (!(m = mesh_raw(v, n, uv, rock_vn, t, rock_tn))) return 0;
        il2_drop(rock_mesh);
        rock_mesh = il2_hold(m);
    }
    if (!mat || !(o = thing("DoggoLeveling_ApeRock", 0, at, m, mat))) return 0;
    game_scale(go_transform(o), (V3){ 1.4f, 1.4f, 1.4f });
    return o;
}
static void rocks(void)
{
    double t = now_s() - act_at;
    int right = act == PICK || act == PITCH, want = ((act == PICK || act == PICKL) && t > ROCK_AT) || ((act == PITCH || act == PITCHL) && t < THROW_AT);
    V3 head;
    if (want) {
        if (!il2_alive(il2_held(rock))) { il2_drop(rock); void *o = rock_thing(palm(right)); rock = o ? il2_hold(o) : 0; }
        void *tr = go_transform(il2_held(rock));
        if (tr) game_place(tr, palm(right), w_[key[right ? RHAND : LHAND]].q);
    } else if (rock) drop(&rock);
    if ((act == PITCH || act == PITCHL) && cue(5, THROW_AT) && am_host && target >= 0 && head_of(target, &head)) {
        V3 a = palm(right), w = vmul(vunit(vsub(vup(head, -.4f), a)), ROCK_SPEED);
        net_msg(1, 0, "ape", "ivv", OP_THROW, a, w);
        throws(a, w);
    }
}
static void throws(V3 a, V3 w)
{
    void *o = rock_thing(a);
    if (!o) return;
    int f = fly_new();
    V3 way = vunit(w);
    memset(&fly[f], 0, sizeof fly[f]);
    fly[f].go = il2_hold(o); fly[f].at = a; fly[f].way = w; fly[f].spin = (V3){ rnd(-400, 400), 0, 400 }; fly[f].born = now_s(); fly[f].ends = now_s() + 4; fly[f].rock = fly[f].used = 1;
    fly[f].left = 9 + clear_way(vadd(a, vmul(way, 9)), way, 500);      // from outside his own arm
    sfx("launch", a, 1, 60, .7f);
}

static void got_me(void)
{
    if (dead_or_grabbed() || inside() || now_s() < safe_until || !ape_here()) return;
    safe_until = now_s() + 8;
    say_voice(4 + rand() % 4);
    frost_hurt_by("The Beast Titan got you");
}

static void flying(float dt, V3 me)
{
    double t = now_s();
    for (int i = 0; i < 10; i++) {
        if (!fly[i].used) continue;
        void *tr = go_transform(il2_held(fly[i].go));
        if (!tr || t > fly[i].ends) { fly_gone(i); continue; }
        float s = (float)(t - fly[i].born);
        Q4 turn = fly[i].rock ? qturn(fly[i].spin.x * s, 0, fly[i].spin.z * s) : qturn(fly[i].spin.x * fminf(s, 1.2f), fly[i].spin.y, fly[i].spin.z * fminf(s, 1.2f));
        if (fly[i].lies) { float sink = 3 - (float)(fly[i].ends - t); if (sink > 0) game_place(tr, vup(fly[i].at, -sink), turn); continue; }
        if (!fly[i].rock) fly[i].way.y -= 18 * dt;
        V3 to = vadd(fly[i].at, vmul(fly[i].way, dt));
        if (fly[i].rock) {
            V3 line = vsub(to, fly[i].at), body = vup(me, -.6f);
            float go = vlen(line), k = clamp01(vdot(vsub(body, fly[i].at), line) / fmaxf(1e-6f, vdot(line, line)));
            if (go > fly[i].left) { to = vadd(fly[i].at, vmul(line, fly[i].left / fmaxf(go, 1e-5f))); }
            if (vdist(vadd(fly[i].at, vmul(line, k)), body) < ROCK_WIDE) got_me();
            if (!fly[i].used) continue;
            fly[i].left -= go;
            if (fly[i].left <= 0) {
                int n = quality_much(9);
                for (int q = 0; q < n; q++) beast_bit(M_BROCK, to, vup(vmul(rball(), 9), 6), 1.6f, rnd(.4f, 1.1f), .05f, 1);
                dust(to, 6, 6);
                sfx("crash", to, 1, 45, .9f);
                fly_gone(i);
                continue;
            }
        } else if (fly[i].way.y < 0) {
            float y;
            if (!ground(vup(to, 3), 60, shown.y, &y)) y = shown.y;
            if (to.y < y + .8f) { to.y = y + .8f; fly[i].lies = 1; sfx("thud", to, 1, 30, .7f); dust(to, 3, 5); }
        }
        fly[i].at = to;
        game_place(tr, to, turn);
    }
}

// ---- me ----

static void catches(V3 me)
{
    double t = now_s() - act_at;
    int slams = act == SLAM && t > SLAM_AT && t < SLAM_AT + .25;
    if (fights() && !lying() && act != GETUP && act != EYES) for (int i = 0; i < 2; i++) {
        if (off(2 + i)) continue;
        V3 c = palm(i), p = vup(me, -clampf(me.y - c.y, 0, 1.4f));
        if (vdist(c, p) < HAND_WIDE || (slams && vdist(c, p) < SLAM_HAND)) { got_me(); return; }
    }
    if ((slams || (phase == COMING && now_s() - phase_at < 4)) && vdist(me, shown) < SLAM_WIDE) got_me();      // under him: the slam, and the lightning he comes with
}

/// What of him is closest to this line: which limb, how far away (0 = it touches) and where.
static int closest(V3 a, V3 b, float *away, V3 *at)
{
    int found = -1;
    *away = 1e9f;
    *at = a;
    if (playing < 0) return -1;
    for (int c = 0; c < caps_n; c++) {
        if (caps[c].limb >= 0 && caps[c].limb < 4 && off(caps[c].limb)) continue;
        V3 p = bone_point(caps[c].bone, caps[c].a), l = vsub(bone_point(caps[c].bone, caps[c].b), p);
        for (int i = 0; i <= 4; i++) {
            V3 s = vlerp(a, b, i * .25f), on = vadd(p, vmul(l, clamp01(vdot(vsub(s, p), l) / fmaxf(1e-6f, vdot(l, l)))));
            float d = vdist(s, on) - caps[c].r - (caps[c].limb >= 0 ? .25f : 0);      // where two parts meet, it is the one that can come off
            if (d < *away) { *away = d; found = caps[c].limb; *at = vadd(on, vmul(vunit(vsub(s, on)), caps[c].r)); }
        }
    }
    if (*away < .9f) {                                       // a cut across his face is one in his eyes
        V3 e = bone_point(key[HEAD], (V3){ 0, 1.1f, 1.3f });
        for (int i = 0; i <= 4; i++) if (vdist(vlerp(a, b, i * .25f), e) < .8f) { *away = 0; *at = e; return 4; }
    }
    return found;
}
static void hurt(int limb, float amount, V3 at)
{
    blood(at, 5);
    sfx("splat", at, 1, 12, .7f);
    tell("%s%.0f", limb == 4 ? "In his eyes! " : "", amount);
    if (am_host) damage(limb, amount); else net_msg(1, 0, "ape", "iifv", OP_HIT, limb, (double)amount, at);
}
static void blades(void)
{
    for (int h = 0; h < 2 && fights(); h++) {
        V3 p, hand, at;
        float force = blade_force(h), away;
        double now = now_s();
        if (force < 150 || now < next_cut[h] || dead_or_grabbed() || !blade_at(h, &p)) continue;
        if (!hand_at(h, &hand, 0) || vdist(hand, p) > 2) hand = p;
        int limb = closest(hand, vadd(p, vmul(vsub(p, hand), .5f)), &away, &at);
        if (away > .6f) continue;
        next_cut[h] = now + .5;
        buzz(h, .8f, .08f);
        hurt(limb, fminf(force, 1000000), at);
    }
}
void ape_thrown(V3 p, float reach, int amount)
{
    float away;
    V3 at;
    if (!fights() || now_s() < next_thrown) return;
    int limb = closest(p, p, &away, &at);
    if (away > reach) return;
    next_thrown = now_s() + .4;
    hurt(limb, amount, at);
}
int ape_touches(V3 p) { float away; V3 at; if (!ape_here()) return 0; closest(p, p, &away, &at); return away < .5f; }
int ape_aim(V3 from, V3 dir, float far, V3 *out)
{
    static const signed char spots[][2] = { { HEAD, -1 }, { CHEST, -1 }, { LFORE, 2 }, { RFORE, 3 }, { LLEG, 0 }, { RLEG, 1 } };
    float least = .8f;
    int found = 0;
    if (!fights() || playing < 0) return 0;
    for (int i = 0; i < 6; i++) {
        if (spots[i][1] >= 0 && off(spots[i][1])) continue;
        V3 p = bone_point(key[spots[i][0]], (V3){ 0, i < 2 ? 0 : i < 4 ? 3.5f : 1, 0 }), w = vsub(p, from);      // the middle of the part that can come off
        if (vlen(w) > far || vdot(vunit(w), dir) < least) continue;
        least = vdot(vunit(w), dir);
        *out = p;
        found = 1;
    }
    return found;
}

// ---- the brown flare ----
// The game's gun has five colours in a server: red, green, black, purple, white. Brown is the sixth, for him, like the game's own brown flare of single player in 0.5.0h.
// For players without the mod it is a white one: that is what the game knows.

#define GREEN 1
#define BROWN 5
static void *t_gun, *k_go, *f_colours, *f_colour, *f_can, *f_ring, *m_objects, *m_view, *m_mine, *m_findgo;
static uint32_t gun;
static double next_gun, comes_at;
static int could, colour_was;
static struct { uint32_t go; double ends, next; } trails[4];

static void flares(void)
{
    double t = now_s();
    void *g = il2_held(gun);
    if (!il2_alive(g)) {
        could = 0;
        if (!t_gun || !m_objects || t < next_gun) return;
        next_gun = t + 1;
        il2_drop(gun); gun = 0; g = 0;
        void *a[] = { t_gun }, *all = il2_call(m_objects, 0, a);
        for (int i = 0; i < il2_count(all) && !g; i++) {
            void *o = il2_items(all)[i], *v = il2_alive(o) && m_view ? il2_call(m_view, o, 0) : 0, *mine = il2_alive(v) && m_mine ? il2_call(m_mine, v, 0) : 0;
            if (mine && UNBOX(mine, unsigned char)) g = o;
        }
        if (!g) return;
        gun = il2_hold(g);
    }
    void *all = il2_ref(g, f_colours);
    if (all && il2_count(all) == BROWN) {
        void *more = il2_array(k_go, BROWN + 1);
        if (more) { for (int i = 0; i <= BROWN; i++) il2_items(more)[i] = il2_items(all)[i < BROWN ? i : BROWN - 1]; il2_set(g, f_colours, more); }
    }
    int colour = il2_int(g, f_colour), can = il2_bool(g, f_can);
    if (colour != colour_was) { colour_was = colour; if (colour == BROWN) { material_tint(f_ring ? il2_ref(g, f_ring) : 0, .36f, .19f, .07f, 1); tell("Brown flare: the Beast Titan"); } }
    if (could && !can && !rebels_here()) {
        if (colour == BROWN) {
            net_msg(1, 0, "ape", "ii", OP_FLARE, 1);
            look_until = t + 2;
            if (!am_host) tell("Only the host's brown flare calls the Beast Titan");
            else if (!frost_here()) comes_at = t + 3;
            else if (!ape_here()) tell("There is a boss here already");
        } else if (colour == GREEN && am_host && ape_here()) frost_dismiss();
    }
    could = can;
    if (comes_at && t > comes_at) { comes_at = 0; if (am_host && !frost_here()) frost_summon(B_APE); }
}
/// Brown smoke behind the flare, in place of the white.
static void smoke(void)
{
    double t = now_s();
    static double next_look;
    if (t < look_until && t > next_look && m_findgo) {
        next_look = t + .1;
        void *a[] = { il2_str("WhiteFlare-Network(Clone)/GreenFlareParticles") }, *o = il2_call(m_findgo, 0, a);
        if (il2_alive(o)) for (int i = 0; i < 4; i++) if (!trails[i].go) { trails[i].go = il2_hold(o); trails[i].ends = t + 25; trails[i].next = 0; go_show(o, 0); look_until = 0; break; }
    }
    for (int i = 0; i < 4; i++) {
        if (!trails[i].go) continue;
        void *tr = go_transform(il2_held(trails[i].go));
        if (!tr || t > trails[i].ends) { il2_drop(trails[i].go); trails[i].go = 0; continue; }
        if (t < trails[i].next) continue;
        trails[i].next = t + .15;
        beast_bit(M_BROWNPUFF, game_pos(tr), vup(vmul(rball(), .5f), .6f), 4, .5f, 2.2f, 0);
    }
}

void ape_init(void)
{
    void *k = il2_class("", "NetworkFlareGun"), *go = k_go = il2_class("UnityEngine", "GameObject");
    ok = unpack();
    if (!ok) say("the Beast Titan's pack is broken");
    t_gun = k ? il2_held(il2_hold(il2_type(k))) : 0;
    f_colours = il2_field(k, "flareColours"); f_colour = il2_field(k, "currentColour"); f_can = il2_field(k, "canFire"); f_ring = il2_field(k, "flareGunRing");
    m_objects = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0);
    m_mine = il2_method(il2_class("Photon.Pun", "PhotonView"), "get_IsMine", 0, 0);
    m_findgo = il2_method(go, "Find", 1, "String");
    if (!f_colours || !f_colour || !f_can) t_gun = 0;
}

// ---- every frame ----

void ape_tick(float dt)
{
    double t = now_s();
    V3 me = { 0, 0, 0 };
    if (!in_room) { if (phase) remove_him(); comes_at = 0; return; }
    flares();
    smoke();
    if (!phase || dt <= 0) return;
    if (!game_player()) { clear(); return; }                 // a new level
    if (am_host && ape_here()) lead(dt); else if (ape_here() && t - heard > 12) { remove_him(); return; }
    if (phase == OVER && t - phase_at > 10) { remove_him(); return; }
    int have = my_head(&me, 0);
    float k = 1 - expf(-10 * dt);
    if (vdist(shown, pos) > 60) shown = pos;
    shown = vlerp(shown, pos, k);
    syaw += angle_to(syaw, yaw) * k;
    if (playing < 0) pose(0);
    if (!build()) return;
    limbs_now();
    pose(dt);
    draw(me);
    rocks();
    if (phase == COMING && t - phase_at < 4 && t > next_bolt) {
        next_bolt = t + rnd(.12f, .4f);
        if (!(cues & 1)) { cues |= 1; thunder(shown); }
        bolt(vadd(shown, vmul(ahead(rnd(0, 360)), rnd(0, 9))));
    }
    if (act == SLAM && cue(1, SLAM_AT)) { V3 p = vmul(vadd(key_at(LHAND), key_at(RHAND)), .5f); p.y = shown.y; sfx("slam", p, 1, 70, .8f); dust(p, 12, 14); dust(shown, 8, 8); }
    if ((act == FALL && cue(2, FALLS_AT)) || (act == KILLED && cue(3, 1.9))) { sfx("slam", shown, 1, 70, .6f); dust(shown, 14, 16); }
    if (phase == OVER && rnd(0, 1) < 8 * dt) beast_bit(M_BFLUFF, vadd(key_at(CHEST), vmul(rball(), 6)), (V3){ 0, 5, 0 }, 2, 2, 4, 0);
    float open = 0;
    if (talk_now >= 0) {
        int i = (int)((t - talk_at) * 20);
        if (i < talk[talk_now].n) { open = talk[talk_now].e[i] / 255.f; sfx_follow(voice, voices[talk_now], key_at(HEAD)); } else talk_now = -1;
    }
    mouth_ += (open - mouth_) * fminf(1, dt * 25);
    flying(dt, me);
    if (!ape_here() || !phase) return;
    if (have && !inside()) { catches(me); if (!ape_here()) return; blades(); }
    if (!ape_here() || !models_ready() || !have) return;
    if (!il2_alive(il2_held(bar))) { il2_drop(bar); il2_drop(fill); bar = frost_bar(&fill); }
    void *b = go_transform(il2_held(bar)), *f = go_transform(il2_held(fill));
    V3 p = vup(key_at(HEAD), 5);
    if (b) game_place(b, p, qlook(vsub(p, me)));
    if (f) game_scale(f, (V3){ clampf(part01, .001f, 1), 1, 1 });
}
