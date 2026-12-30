// The Beast Titan of Attack on Quest 0.5.0h: its real model, pictures, moves and voice. They were made by the makers of Attack on Quest and are used here
// with their permission ("Mini, Attack on Quest", 29 December 2026) and with credit to them. They are not ours.
// All of it is inside the mod (ape.pak, apetex.bin and his voice in sounds.pak, made by tools/ape.py), so the version of the game does not matter.
// He fights the way he does there. The same numbers and messages as BeastTitan.cs of the PC mod: change them only in both.
// The host moves him and counts. Every player's own game says whether he got that player, and what that player's blades hit.
// He has the same materials, moves, lightning, blood, dust and sounds as the original. A build without the functions for skin on bones gets it laid over them here.
#include "ahead.h"
#include "ape.h"
#include "arena.h"
#include "beasts.h"
#include "looks.h"
#include "config.h"
#include "eren.h"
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
#include "ways.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.global " #name "_end\n.hidden " #name "_end\n" #name "_end:\n.balign 4\n.previous\n"); extern const unsigned char name[], name##_end[]
DATA(ape_pak, "ape.pak");
DATA(apetex_bin, "apetex.bin");

enum { IDLE, STAND, WALK, LEGR, LEGL, ARMR, ARML, SLAM, GRAB, PICK, PICKL, PITCH, PITCHL, FALL, GETUP, EYES, KILLED, SWEEP, SWEEPL, GRABL, HOLD, COVERR, COVERL, MOVES };
enum { OFF, COMING, ONE, DOWN, TWO, OVER };
enum { OP_STATE, OP_HIT, OP_GONE, OP_THROW, OP_VOICE, OP_FLARE };
enum { HIPS, HEAD, LARM, RARM, LFORE, RFORE, LHAND, RHAND, LUPLEG, RUPLEG, LLEG, RLEG, LFOOT, RFOOT, CHEST, NECK };
#define HEALTH 7000
#define CUTS_OFF 1000
#define ADDS 2500
#define COOLDOWN 5.
#define SLAM_AT 1.45
#define SWEEP_FROM 1.2
#define SWEEP_TO 1.75
#define GRAB_FROM .95
#define GRAB_TO 1.4
#define THROW_AT 1.6
#define ROCK_AT 1.1                                          // his hand is in the ground
#define CRUSH_AT 2.05
#define REGROW_WAIT 14                                       // after so long an arm or a leg starts to grow back
#define REGROW_FOR 6                                         // and this is how long it takes
#define LIMB_NEAR 16
#define LIMB_FAR 70                                          // he walks this far to fetch one
#define LIMB_SPEED 130
#define LIMB_WIDE 2.4f
#define GRAVEL_SPEED 170
#define GRAVEL_WIDE 1.1f
#define GRAVEL 11
#define FALLS_AT 1.12
#define NAPE_FROM 2.4                                        // he lies there: his nape can be cut, if no hand is on it
#define YELL_AT 3
#define ROCK_SPEED 250
#define ROCK_WIDE 1.5f
#define HAND_WIDE 1.5f
#define SLAM_WIDE 7.5f
#define SLAM_HAND 5
#define NEAR_STOP 10
#define SEES 100
#define FORGETS 250
#define WAITS_MOST 120
#define CALLED 4
// how long each one lasts, and how long the change takes: from the game's own list of moves
static const float lasts[MOVES] = { 0, 2.53f, 0, 0, 0, 0, 0, 3.2f, 2.7f, 2.6f, 2.6f, 3.3f, 3.3f, 1e9f, 4.85f, 7.47f, 1e9f, 3.1f, 3.1f, 2.7f, 0, 0, 0 };
static const float into[MOVES] = { .5f, .05f, .5f, .75f, .75f, .75f, .75f, .35f, .3f, .35f, .35f, .15f, .15f, .3f, .4f, .5f, .25f, .35f, .35f, .3f, .45f, .4f, .4f };      // from anything else into this one
static const float out_[MOVES] = { 0, 1, 0, 0, 0, 0, 0, .5f, .5f, .4f, .4f, .5f, .5f, .5f, .4f, 1, 0, .5f, .5f, .5f, .5f, .5f, .5f };                           // from one of his attacks back to standing or walking
static const float pace[] = { 0, 0, 10.66f, 8.66f, 8.66f, 10.2f, 10.2f };
static const char *const voices[8] = { "beastintro", "beastyell", "beasthurt", "beastworry", "beastkill1", "beastkill2", "beastkill3", "beastkill4" };

// ---- what is in the pack ----

#define BONES 80
#define NUMBERS 14
#define MORE 20                                              // what he has in his hand, how far each limb has grown back, and which hand is on his nape
#define FLYS 28
typedef struct { V3 v, n; float uv[2], t[4]; unsigned char b[4], w[4]; } Vert;
typedef struct { int bone; V3 a, b; float r; int limb; } Cap;
typedef struct { int n; float ends; int loop; const unsigned char *f; } Move;
typedef struct { float m[3][4]; } Mat;
typedef struct { int parent; V3 at; Q4 turn; } Rest;
static int bones, caps_n, verts_n, fps, mouth_n;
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
enum { BOULDER, CRUSHED, SHARD, TORN = 6, STONES };          // the things he fights with, made by tools/aperock.py
static struct { int vn, tn; const float (*v)[8]; const uint16_t *t; } stone[STONES];

static int unpack(void)
{
    const unsigned char *p = ape_pak + 4;
#define INT4() (p += 4, *(const int *)(p - 4))
    if (memcmp(ape_pak, "APE2", 4)) return 0;
    bones = INT4(); rest = (const Rest *)p; p += bones * sizeof(Rest);
    key = (const int *)p; p += 64;
    caps_n = INT4(); caps = (const Cap *)p; p += caps_n * sizeof(Cap);
    int n = INT4(); fps = INT4();
    if (bones > BONES || n != MOVES) return 0;
    for (int i = 0; i < MOVES; i++) { moves[i].n = INT4(); moves[i].ends = *(const float *)p; p += 4; moves[i].loop = INT4(); moves[i].f = p; p += moves[i].n * (20 + bones * 8); }
    verts_n = INT4(); verts = (const Vert *)p; p += verts_n * sizeof(Vert);
    range = (const int (*)[2])p; p += 40;
    binds = (const Mat *)p; p += bones * sizeof(Mat);
    for (int i = 0; i < 4; i++) { tris[i].n = INT4(); tris[i].t = (const uint16_t *)p; p += (tris[i].n + tris[i].n % 2) * 2; }
    mouth_n = INT4(); mouths = (const void *)p; p += mouth_n * 16;
    n = INT4();
    for (int i = 0; i < n && i < 8; i++) { talk[i].n = INT4(); talk[i].e = p; p += (talk[i].n + 3) / 4 * 4; }
    for (int i = 0; i < STONES; i++) {
        if (i == 1 && INT4() != STONES - 1) return 0;
        stone[i].vn = INT4(); stone[i].tn = INT4(); stone[i].v = (const void *)p; p += stone[i].vn * 32; stone[i].t = (const uint16_t *)p; p += (stone[i].tn + stone[i].tn % 2) * 2;
    }
    return n == 8;
}

// ---- how it stands ----

static int phase, act = -1, limbs, target = -1, left_, cues, walking, hunting, leads, soon, ok;
static double phase_at, act_at, heard, next_send, next_full, quiet, next_attack, next_target, next_way, called_at, last_hurt;
static float health, most_, part01, yaw;
static V3 pos, home, way_;                                   // what the host says
static int cover = -1;                                       // which hand is on his nape: 0 left, 1 right, -1 none
static int carries;                                          // what he throws next: 0 a rock, 1 a hand full of rubble, 2 and more one of his own limbs that were cut off
static double cut_at[4];
static float grow[4];                                        // 0 to 1: how far it has grown back
static float worn[5];                                        // what each limb took already, and his eyes
static uint32_t called[CALLED];
static int called_n;
// what I see
static uint32_t root, rock, joint[24], look_mat[5], look_tex[5], bump_tex[4], skin_mesh[4], skin_go[4], skin_va[4], skin_na[4], rock_mesh[STONES];
static V3 shown, hip_now, hip_was;
static float syaw, move_time, blend_for, old_time, head_w, left_w, right_w, mouth_;
static double blend_at, next_skin, safe_until, next_thrown, talk_at;
static int playing = -1, before = -1, shown_limbs, stepped, talk_now = -1, voice = -1;
static Q4 q_now[BONES], q_was[BONES];
static uint32_t face, bone_go[BONES], part_go[5], part_mesh[5], plain_mat[5], speaker;      // the real skin: its bones, the body and the four limbs
static int used[BONES], used_n, real;
static uint32_t raw[4][4], part_r[5];                        // what grows back has its own colours for a while
static int need_[5][4], need_n[5];
static float own_[BONES], size_was[BONES];                    // how big a bone is: less than 1 where something grows back
static struct { V3 at; Q4 q; float s; } w_[BONES];                    // each bone in the world
static V3 sv_[11000], sn_[11000];
static int *map_[4], map_n[4];                               // which corners belong to which picture
static struct { uint32_t go, mesh[2]; V3 at, way, spin; float left; double born, ends; float size; int rock, lies, held, limb, used; } fly[FLYS];      // rock: 1 a rock, 2 a limb he threw, 3 rubble. limb: which one, from 1

int ape_here(void) { return phase > OFF && phase < OVER; }
V3  ape_at(void) { return shown; }
static int fights(void) { return phase == ONE || phase == TWO; }
static int off(int limb) { return limbs >> limb & 1; }
static int hurts(void) { return fights() || (phase == DOWN && act == FALL && now_s() - act_at > NAPE_FROM); }
static int limps(void) { return limbs & 15; }              // without an arm or a leg he never stands still
static int lying(void) { return phase == DOWN || (off(0) && off(1)); }
static float quick(void) { return bosses_hard() ? 1.2f : 1; }
static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static float towards(float a, float b, float step) { float d = angle_to(a, b); return a + clampf(d, -step, step); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 bone_point(int b, V3 p) { return vadd(w_[b].at, qrot(w_[b].q, vmul(p, w_[b].s))); }
static V3 key_at(int k) { return w_[key[k]].at; }
static V3 nape(void) { return bone_point(key[NECK], (V3){ .221f, -.578f, -1.821f }); }
static V3 rock_at(int right) { return bone_point(key[right ? RHAND : LHAND], (V3){ 0, 1.5f, .75f }); }
static V3 palm(int right) { return bone_point(key[right ? RHAND : LHAND], (V3){ 0, 1.3f, 0 }); }

static void fly_gone(int i) { drop(&fly[i].mesh[0]); drop(&fly[i].mesh[1]); drop(&fly[i].go); memset(&fly[i], 0, sizeof fly[i]); }
void ape_again(void)                                         // the shapes go, he himself stays
{
    for (int i = 0; i < 4; i++) { drop(&skin_mesh[i]); il2_drop(skin_go[i]); skin_go[i] = 0; il2_drop(skin_va[i]); il2_drop(skin_na[i]); skin_va[i] = skin_na[i] = 0; }
    for (int i = 0; i < 24; i++) { il2_drop(joint[i]); joint[i] = 0; }
    drop(&rock); drop(&root);
    for (int i = 0; i < FLYS; i++) if (fly[i].used) fly_gone(i);
    il2_drop(face); il2_drop(speaker); face = speaker = 0;
    for (int i = 0; i < BONES; i++) { il2_drop(bone_go[i]); bone_go[i] = 0; }
    for (int i = 0; i < 5; i++) { il2_drop(part_go[i]); part_go[i] = 0; il2_drop(part_r[i]); part_r[i] = 0; if (i < 4) for (int k = 0; k < 4; k++) drop(&raw[i][k]); drop(&part_mesh[i]); drop(&look_mat[i]); drop(&plain_mat[i]); drop(&look_tex[i]); if (i < 4) drop(&bump_tex[i]); }
    for (int i = 0; i < STONES; i++) drop(&rock_mesh[i]);
}
static void clear(void)
{
    ape_again();
    if (talk_now >= 0) sfx_stop(voice, voices[talk_now]);
    phase = OFF; act = playing = talk_now = -1; limbs = shown_limbs = leads = hunting = walking = carries = 0;
    cover = -1;
    memset(grow, 0, sizeof grow);
    for (int i = 0; i < called_n; i++) il2_drop(called[i]);
    called_n = 0;
}
static void remove_him(void) { clear(); quiet = now_s() + 2; }      // late messages must not bring him back

const char *ape_status(void)
{
    static char s[200];
    int h = (int)ceilf(part01 * 100);
    if (phase == COMING) return "The Beast Titan is coming!";
    if (phase == ONE) snprintf(s, sizeof s, "Beast Titan: %d%% health left. %s", h, lying() ? cover >= 0 ? "He is down! Cut the hand off his nape!" : "He is down, and his nape is open!" : "A strong cut takes off an arm or a leg.");
    else if (phase == DOWN) snprintf(s, sizeof s, "The Beast Titan is down and has called titans. %d left, then he gets up again! %s", left_, cover >= 0 ? "Cut the hand off his nape." : "His nape is open: what you cut now he won't have later.");
    else if (phase == TWO) snprintf(s, sizeof s, "Beast Titan, second round: %d%% health left.", h);
    else return "He is not here.";
    return s;
}

// ---- the host ----

static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }
static void doit(int what)
{
    if (what == FALL && act != FALL) cover = !off(3) ? 1 : !off(2) ? 0 : -1;      // on his way down one hand goes over his nape
    act = what; act_at = now_s(); cues = 0; soon = 1;
}
static void speaks(int what);
static void say_voice(int what) { net_msg(1, 0, "ape", "ii", OP_VOICE, what); speaks(what); }

static void send_state(int sure)
{
    double t = now_s();
    soon = 0;
    next_send = t + .125;
    heard = t;
    float f[MORE] = { phase, pos.x, pos.y, pos.z, yaw, act, act >= 0 ? (float)(t - act_at) : 0, part01, limbs, hunting ? target : -1, walking, left_, (float)(t - phase_at), most_, carries, grow[0], grow[1], grow[2], grow[3], cover };
    net_msg(sure, 0, "ape", "iF", OP_STATE, f, MORE);
}

static void thunder(V3 p);
void ape_summon(V3 where, V3 from)
{
    if (!ok || now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    remove_him();
    quiet = 0;
    leads = 1;
    home = pos = shown = where;
    (void)from;
    yaw = syaw = boss_facing();                              // the way the game's own bosses face here, whoever called him
    ways_clear();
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
static int picks(int right, int gravel);
void ape_order(int what)
{
    if (!am_host || !fights() || lying()) { note("Not now: he can't do that"); return; }
    target = my_actor; hunting = 1; next_target = now_s() + 15;
    if (what < 0) { say_voice(0); note("He is coming for you"); soon = 1; return; }
    if (act >= 0) { note("Wait until he is done"); return; }
    if (off(2) && off(3)) { note("He has no arms left for that"); return; }
    if (what == PICK && off(3)) what = PICKL;
    if (what == GRAB && off(3)) what = GRABL;
    if (what == SWEEP && (off(3) || (!off(2) && rand() % 2))) what = SWEEPL;
    if (what == PICK || what == PICKL) carries = picks(what == PICK, 0);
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

/// How far this move has carried him by now.
static V3 gone(int m, float time)
{
    const Move *o = &moves[m];
    float f = clampf(time * fps, 0, o->n - 1.001f);
    int a = (int)f, b = a + 1 < o->n ? a + 1 : o->n - 1, size = 20 + bones * 8;
    const float *x = (const float *)(o->f + a * size) + 3, *y = (const float *)(o->f + b * size) + 3;
    return (V3){ x[0] + (y[0] - x[0]) * (f - a), 0, x[1] + (y[1] - x[1]) * (f - a) };
}
/// A move takes him along: when he falls he ends up behind where he stood.
static void carry(float dt)
{
    float rate = act == STAND ? .4f : 1, b = (float)(now_s() - act_at) * rate, a = fmaxf(0, b - dt * rate);
    pos = ways_step(pos, vadd(pos, qrot(qturn(0, yaw, 0), vsub(gone(act, b), gone(act, a)))));
}

/// A limb of his that lies here: which one it is among the flying things, or -1. limb: from 1.
static int limb_lies(int limb, V3 *at)
{
    for (int i = 0; i < FLYS && limb > 0; i++) if (fly[i].used && fly[i].lies && !fly[i].held && fly[i].limb == limb) { *at = fly[i].at; return i; }
    return -1;
}
/// What he picks up: a limb that was cut off if one lies near, or else a rock or a hand full of rubble.
static int picks(int right, int gravel)
{
    float near = LIMB_NEAR;
    int best = 0;
    V3 p;
    (void)right;
    for (int l = 1; l <= 4; l++) if (limb_lies(l, &p) >= 0 && flat(p, pos) < near) { near = flat(p, pos); best = l; }
    return best ? best + 1 : gravel || rand() % 100 < 30;
}
/// The nearest limb of his that he can go and fetch.
static int limb_to_fetch(V3 *at)
{
    float near = LIMB_FAR;
    V3 p;
    int best = 0;
    for (int l = 1; l <= 4; l++) if (limb_lies(l, &p) >= 0 && flat(p, pos) < near && fabsf(p.y - pos.y) < 8) { near = flat(p, pos); best = l; *at = p; }
    return best;
}
/// What was cut off grows back, slowly, each one on its own.
static void regrows(double t)
{
    float wait = bosses_hard() ? REGROW_WAIT * .65f : REGROW_WAIT, takes = bosses_hard() ? REGROW_FOR * .75f : REGROW_FOR;
    for (int i = 0; i < 4; i++) {
        if (!off(i)) { grow[i] = 0; continue; }
        float g = clamp01((float)(t - cut_at[i] - wait) / takes);
        if (g > 0 && grow[i] <= 0) soon = 1;
        grow[i] = g;
        if (g >= 1 && fights()) { limbs &= ~(1 << i); grow[i] = worn[i] = 0; soon = 1; }
    }
    if (fights() && act == FALL && !lying()) { doit(GETUP); hunting = 1; next_attack = t + 7; }      // he has a leg to stand on again
}

static void hunt(double t, float dt)
{
    V3 head = { 0, 0, 0 }, to;
    walking = 0;
    if (t > next_target) {
        next_target = t + 1;
        float whole = HEALTH * frost_crowd();
        if (health > 0 && fabsf(whole - most_) > 1) { health = fmaxf(1, health * whole / most_); most_ = whole; soon = 1; }      // someone came or left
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
    int around = 0;
    if (lying()) return;
    if (hunting && have) {
        to = head;
        V3 own;
        int fetch = act < 0 && far > 24 && !(off(2) && off(3)) && t < next_attack + 12 && limb_to_fetch(&own) && flat(own, pos) > LIMB_NEAR - 3;
        if (fetch) { to = own; far = flat(own, pos) + 1; }
        int aims = act < 0 || ((act == SLAM || act == GRAB || act == GRABL || act == SWEEP || act == SWEEPL) && t - act_at < .9) || act == PICK || act == PICKL || ((act == PITCH || act == PITCHL) && t - act_at < 1.3);
        V3 piece;
        if ((act == PICK || act == PICKL) && t - act_at < ROCK_AT && limb_lies(carries - 1, &piece) >= 0) { aims = 0; yaw = towards(yaw, yaw_of(vsub(piece, pos)) + (act == PICK ? -34 : 34), turn * 1.5f * dt); }      // his hand goes to the limb that lies there
        if (aims && far > (limps() ? NEAR_STOP : 3)) yaw = towards(yaw, act < 0 && far > NEAR_STOP ? ways_steer(pos, ways_corner(0, pos, to), &around) : yaw_of(vsub(to, pos)), turn * dt);
        if (act < 0 && !fetch && t > next_attack && !(off(2) && off(3))) {
            int right = off(3) ? 0 : off(2) ? 1 : rand() % 2;
            float high = head.y - 1.6f - pos.y;
            if (far < 24 && high < 27) {                     // close: a slam, a swing along the ground, or he reaches up
                doit(high > 9 ? right ? GRAB : GRABL : rand() % 100 < 50 ? SLAM : right ? SWEEP : SWEEPL);
                next_attack = t + COOLDOWN / quick();
                return;
            }
            if (far >= 50 || high >= 27 || limps() || t > next_attack + 3 || limb_to_fetch(&own)) {      // far: he throws. In between he comes closer first, and throws rubble if that takes too long
                carries = picks(right, far < 70);
                doit(right ? PICK : PICKL);
                next_attack = t + COOLDOWN / quick() + 3;
                return;
            }
        }
    } else {
        if (t > next_way) { next_way = t + 20; way_ = vadd(home, (V3){ rnd(-100, 100), 0, rnd(-100, 100) }); }
        to = way_;
        far = flat(to, pos);
        if (act < 0 && far > NEAR_STOP) yaw = towards(yaw, ways_steer(pos, ways_corner(0, pos, to), &around), turn * dt);
    }
    if (act >= 0 || (!limps() && (far < NEAR_STOP || fabsf(angle_to(yaw, ways_steer(pos, ways_corner(0, pos, to), &around))) > (around ? 30 : 60)))) return;      // first he turns around
    walking = 1;
    float step = (limps() ? pace[gait(1)] * quick() : fminf(pace[gait(1)] * quick(), far - NEAR_STOP + 2)) * dt;
    pos = forest_around(ways_step(pos, vadd(pos, vmul(ahead(yaw), step))), to, 3.5f, step);      // not through walls, and around the new trees and houses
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
    most_ = HEALTH * frost_crowd();                          // whoever has joined by now counts too
    part01 = fmaxf(.25f, part01); health = most_ * part01;   // cuts into his nape while he was down count
    limbs = left_ = 0; cover = -1; hunting = 1;
    memset(worn, 0, sizeof worn);
    next_attack = t + 7;
    next(TWO);
    doit(GETUP);
    frost_announce("The Beast Titan gets up again. Now finish him!");
}

static void lead(float dt)
{
    double t = now_s();
    if (!leads) { leads = 1; health = part01 * most_; home = pos; called_at = t; called_n = 0; next_attack = t + 3; for (int i = 0; i < 4; i++) cut_at[i] = t - (grow[i] > 0 ? REGROW_WAIT + grow[i] * REGROW_FOR : 0); }      // the old host has left: I go on from what I have seen
    if (act >= 0) carry(dt);
    if (act >= 0 && t - act_at > lasts[act]) {
        int done = act;
        act = -1; soon = 1;
        if ((done == PICK || done == PICKL) && !lying()) doit(done == PICK ? PITCH : PITCHL);
    }
    regrows(t);
    if (lying() && act != FALL && phase != COMING) doit(FALL);
    if (phase == COMING) { if (t - phase_at > 5) next(ONE); } else if (phase == DOWN) waits(t); else if (fights()) hunt(t, dt);
    if (walking || act >= 0) { float y = floor_here(pos, pos.y); pos.y += clampf(y - pos.y, -12 * dt, 12 * dt); }
    if (t > next_full) { next_full = t + 3; send_state(1); } else if (t > next_send || soon) send_state(soon);
}

static void won(void);
/// Somebody hit him. limb: 0 1 his legs, 2 3 his arms, 4 his eyes, 5 his nape, -1 the rest. As much as you can do: there is no limit.
static void damage(int limb, float amount)
{
    if (!hurts() || !(amount > 0) || limb > 5 || (limb >= 0 && limb < 4 && off(limb))) return;
    last_hurt = now_s();
    soon = 1;
    if (lying()) {                                           // he is down: only his nape counts, and the hand on it can be cut off
        if (limb >= 0 && limb == 2 + cover && cover >= 0) {
            worn[limb] += amount;
            if (amount < CUTS_OFF && worn[limb] < ADDS) return;
            worn[limb] = 0;
            limbs |= 1 << limb; cut_at[limb] = last_hurt; grow[limb] = 0; cover = -1;
            say_voice(2);
            frost_announce("His hand is off! His nape is open!");
            return;
        }
        if (limb != 5 || cover >= 0) return;
        health -= amount;
        if (phase == DOWN) health = fmaxf(health, .25f * most_);
        part01 = fmaxf(0, health / most_);
    } else {
        if (limb == 5) limb = -1;
        health -= amount;
        part01 = fmaxf(0, health / most_);
        if (limb >= 0) {
            worn[limb] += amount;
            if (amount >= CUTS_OFF || worn[limb] >= ADDS) {
                worn[limb] = 0;
                if (limb < 4) { limbs |= 1 << limb; cut_at[limb] = last_hurt; grow[limb] = 0; if (health > 0) say_voice(2); if (limb > 1 && act >= PICK && act <= PITCHL) act = -1; }
                else if (health > 0 && !lying() && act != EYES) { doit(EYES); say_voice(3); }
            }
        }
    }
    if (health > 0 || phase == DOWN) return;
    if (phase == ONE) { health = most_; part01 = 1; called_at = -1e9; left_ = CALLED; next(DOWN); if (act != FALL) doit(FALL); send_state(1); return; }
    next(OVER);
    doit(KILLED);
    send_state(1);
    frost_announce("The Beast Titan is beaten!");
    won();
}

// ---- messages ----

static void throws(V3 a, V3 w, int what);
static void expect(int actor, int gold);
int ape_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (!il2_text_is(d[0], "ape")) return 0;
    if (!IS(1, "Int32") || n < 3) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == OP_STATE) {
        if (!host || am_host || t < quiet || !IS(2, "Single[]") || il2_count(d[2]) < NUMBERS || !ok) return 1;
        int many = il2_count(d[2]) >= MORE ? MORE : NUMBERS;
        const float *f = (const float *)il2_items(d[2]);
        for (int i = 0; i < many; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int p = (int)f[0], a = (int)f[5];
        if (p <= OFF || p > OVER || a < -1 || a >= MOVES || (p == OVER && !phase)) return 1;
        int dies = p == OVER && phase != OVER;
        if (!phase) { clear(); shown = (V3){ f[1], f[2], f[3] }; syaw = fmodf(f[4], 360); shown_limbs = (int)f[8] & 15; }
        pos = (V3){ f[1], f[2], f[3] }; yaw = fmodf(f[4], 360);
        double at = t - fmaxf(0, f[6]);
        if (a != act || (a >= 0 && a != FALL && fabs(at - act_at) > .6)) { act = a; act_at = at; cues = 0; }
        part01 = clamp01(f[7]); limbs = (int)f[8] & 15; target = (int)f[9]; hunting = target >= 0; walking = f[10] > 0; left_ = (int)f[11]; phase_at = t - f[12]; most_ = fmaxf(1, f[13]);
        phase = p; heard = t; leads = 0;
        if (n > 2 && il2_count(d[2]) >= MORE) { carries = (int)clampf(f[14], 0, 5); for (int i = 0; i < 4; i++) grow[i] = clamp01(f[15 + i]); cover = (int)clampf(f[19], -1, 1); }
        if (dies) won();
    } else if (op == OP_HIT) {
        if (am_host && IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && net_few(from, NET_HITS, 6, .3)) { static double told; if (now_s() > told) { told = now_s() + 10; say("Beast Titan: player %d hit him for %.0f", from, UNBOX(d[3], float)); } damage(UNBOX(d[2], int32_t), UNBOX(d[3], float)); }
    } else if (op == OP_GONE) { if (host && !am_host && phase) escapes(); }
    else if (op == OP_THROW) { if (host && !am_host && phase && IS(2, "Vector3") && IS(3, "Vector3") && vfine(UNBOX(d[2], V3)) && vfine(UNBOX(d[3], V3))) throws(UNBOX(d[2], V3), UNBOX(d[3], V3), IS(4, "Int32") ? UNBOX(d[4], int32_t) : 0); }
    else if (op == OP_VOICE) { if (IS(2, "Int32") && phase) { int v = UNBOX(d[2], int32_t); if (v >= 0 && v < 8 && (v > 3 || host)) speaks(v); } }
    else if (op == OP_FLARE) expect(from, IS(2, "Int32") && UNBOX(d[2], int32_t) == 2);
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
#define S_DEAD_ 3
static void sound(int which, const char *ours, float volume, float pitch);
static void *effect(int which, V3 at, float size, float seconds);
static void bolt(V3 p) { beast_bit(M_BOLT, p, (V3){ 0, 0, 0 }, .4f, 3.5f, .1f, 0); }
static void dust(V3 p, float wide, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(vadd(p, vmul(ahead(i * 360.f / n), wide * .3f)), .5f), vup(vmul(ahead(i * 360.f / n), wide), 1), 1.2f, 1.5f, wide * .35f, 0); }
static int cue(int n, double when) { double t = now_s() - act_at; if (t < when || cues >> n & 1) return 0; cues |= 1 << n; return t < when + 1; }

static void won(void)
{
    phase_at = now_s();
    sound(S_DEAD_, "death", 1, .8f);
    pr_won_boss("ape", "Beast Titan");
}

static const int *packed(int i) { const unsigned char *p = apetex_bin; for (int k = 0; k < i; k++) p += 16 + ((const int *)p)[3]; return (const int *)p; }
static void *texture_of(int i)
{
    const int *h = packed(i);
    const unsigned char *p = (const unsigned char *)(h + 4);
    int w = h[0], hi = h[1], bytes = h[3];
    if (quality() == 0 && w > 512) { bytes -= w * hi / 2; p += w * hi / 2; w /= 2; hi /= 2; }
    void *t = texture_small(p, bytes, w, hi, h[2]);
    if (t) texture_slant(t, 4);
    return t;
}
/// 0 Skin2, 1 Skin1, 2 Skin3, 3 Hair, 4 Bark. The same materials as the original: the game's lit shader with his picture and its bumps, so the light of the map falls on him like
/// on the other titans. The rock is plain bark. flat: without the bumps, for a piece that has come off.
static int better;                                           // he has the better look now
static void *picture_of(int i, int flat_)
{
    void *fine = better && i < 4 ? looks_paint(6 + i, 0) : 0;
    if (fine) return fine;
    uint32_t *slot = flat_ ? &plain_mat[i] : &look_mat[i];
    void *m = il2_held(*slot), *t = il2_held(look_tex[i]), *base;
    static void *m_float, *m_key, *m_tex2;
    if (il2_alive(m)) return m;
    if (!il2_alive(t)) { if (!(t = texture_of(i))) return 0; il2_drop(look_tex[i]); look_tex[i] = il2_hold(t); }
    int lit = (m = shader_material("Standard")) != 0;
    if (!m && (!(base = paint_of(M_BSPARK)) || !(m = material_like(base)))) return 0;
    material_picture(m, t, 0, 1);
    if (lit && i < 4) {
        if (!m_float) { void *k = il2_class("UnityEngine", "Material"); m_float = il2_method(k, "SetFloat", 2, "String,Single"); m_key = il2_method(k, "EnableKeyword", 1, 0); m_tex2 = il2_method(k, "SetTexture", 2, "String,Texture"); }
        float half = .5f;
        void *a[] = { il2_str("_Glossiness"), &half };
        if (m_float) il2_call(m_float, m, a);
        if (!flat_ && real && quality() > 1 && m_key && m_tex2) {
            void *b = il2_held(bump_tex[i]);
            if (!il2_alive(b) && (b = texture_of(5 + i))) { il2_drop(bump_tex[i]); bump_tex[i] = il2_hold(b); }
            void *c[] = { il2_str("_BumpMap"), b }, *d[] = { il2_str("_NORMALMAP") };
            if (il2_alive(b)) { il2_call(m_tex2, m, c); il2_call(m_key, m, d); }
        }
    }
    il2_drop(*slot);
    *slot = il2_hold(m);
    return m;
}

// ---- the game's own lightning, blood, dust and sounds: the Beast Titan has the same ones as the Warhammer Titan, and that one is in every version ----

static uint32_t effects[EFFECTS], clips[CLIPS];
static void *m_load, *m_trfind, *m_goof, *m_clone, *m_die, *m_comp, *m_comp_in, *m_pplay, *m_splay, *m_shot, *m_space, *m_near, *m_far, *t_part, *t_source, *t_warhammer, *t_step, *t_bolt, *f_clip[5], *f_bolt[4], *t_box;
static int borrowed;
static void *child_of(void *prefab, const char *path)
{
    void *tr = go_transform(prefab), *a[] = { il2_str(path) }, *t = tr && m_trfind ? il2_call(m_trfind, tr, a) : 0;
    return il2_alive(t) && m_goof ? il2_call(m_goof, t, 0) : 0;
}
static void borrow(void)
{
    if (borrowed || !m_load) return;
    borrowed = 1;
    void *t_thing = il2_type(il2_class("UnityEngine", "GameObject")), *a[] = { il2_str("WarhammerMulti"), t_thing }, *w = il2_call(m_load, 0, a), *b[] = { il2_str("NetworkArmouredTitanBig"), t_thing }, *g = il2_call(m_load, 0, b);
    static const char *const from[] = { "Lightning", "LightningBolt", "StrikeBlood", 0, "Controller/Armature/mixamorig:Hips/mixamorig:LeftUpLeg/mixamorig:LeftLeg/mixamorig:LeftFoot/Collider_LeftFoot" };
    for (int i = 0; i < EFFECTS; i++) { void *o = i == E_DUST ? child_of(g, "DustParticleLarge") : child_of(w, from[i]); if (il2_alive(o)) effects[i] = il2_hold(o); }
    unsigned char yes = 1;
    void *c[] = { t_warhammer, &yes }, *ctl = t_warhammer && il2_alive(w) && m_comp_in ? il2_call(m_comp_in, w, c) : 0, *foot = il2_held(effects[E_FOOT]), *d[] = { t_step }, *st = t_step && il2_alive(foot) ? il2_call(m_comp, foot, d) : 0;
    for (int i = 0; i < CLIPS; i++) { void *o = i == S_STEP ? st : ctl, *clip = il2_alive(o) && f_clip[i] ? il2_ref(o, f_clip[i]) : 0; if (il2_alive(clip)) clips[i] = il2_hold(clip); }
    say("the Beast Titan: effects %d%d%d%d%d, sounds %d%d%d%d%d, real skin %d", effects[0] != 0, effects[1] != 0, effects[2] != 0, effects[3] != 0, effects[4] != 0, clips[0] != 0, clips[1] != 0, clips[2] != 0, clips[3] != 0, clips[4] != 0, real);
}
static void *effect(int which, V3 at, float size, float seconds)
{
    void *from = il2_held(effects[which]), *a[] = { from }, *go = il2_alive(from) && m_clone ? il2_call(m_clone, 0, a) : 0, *tr = go_transform(go);
    if (!tr) return 0;
    if (which == E_FOOT) {                                   // only its dust
        void *b[] = { t_step }, *s = t_step ? il2_call(m_comp, go, b) : 0, *c[] = { t_box }, *x = t_box ? il2_call(m_comp, go, c) : 0;
        if (il2_alive(s)) game_destroy(s);
        if (il2_alive(x)) game_destroy(x);
    }
    void *d[] = { &at };
    static void *m_at;
    if (!m_at) m_at = il2_method(il2_class("UnityEngine", "Transform"), "set_position", 1, 0);
    il2_call(m_at, tr, d);
    game_scale(tr, (V3){ size, size, size });
    go_show(go, 1);
    unsigned char yes = 1;
    void *p[] = { t_part }, *ps = t_part ? il2_call(m_comp, go, p) : 0, *q[] = { &yes }, *k[] = { go, &seconds };
    if (il2_alive(ps) && m_pplay) il2_call(m_pplay, ps, q);
    if (m_die) il2_call(m_die, 0, k);
    return go;
}
/// One of the game's sounds, from him. If this version does not have it, one of ours.
static void sound(int which, const char *ours, float volume, float pitch)
{
    void *src = il2_held(speaker), *clip = il2_held(clips[which]);
    volume *= config_loud();
    if (volume <= .01f) return;
    if (!il2_alive(src) || !il2_alive(clip) || !m_shot) { sfx(ours, vup(shown, 5), 1, 60, pitch); return; }
    void *a[] = { clip, &volume };
    il2_call(m_shot, src, a);
}
static void near_(float metres) { void *src = il2_held(speaker), *a[] = { &metres }; if (il2_alive(src) && m_near) il2_call(m_near, src, a); }

static void blood(V3 p, int n)
{
    static double next_;
    void *go = now_s() > next_ ? effect(E_BLOOD, p, 2.5f, 4) : 0;
    if (go) {
        next_ = now_s() + .1;
        unsigned char yes = 1;
        void *a[] = { t_source, &yes }, *src = m_comp_in ? il2_call(m_comp_in, go, a) : 0;
        if (il2_alive(src) && m_splay) il2_call(m_splay, src, 0);
        return;
    }
    n = quality_much(n);
    for (int i = 0; i < n; i++) beast_bit(M_BLOOD, p, vup(vmul(rball(), 7), 4), .8f, rnd(.25f, .6f), .05f, 1);
}
/// The bolt from the sky he leaves with.
static void thunder(V3 p)
{
    sfx("blast", p, 1, 120, .6f);
    void *go = effect(E_BOLT, p, 1, 1.5f), *a[] = { t_bolt }, *s = go && t_bolt ? il2_call(m_comp, go, a) : 0;
    if (!il2_alive(s) || !f_bolt[0] || !f_bolt[1] || !f_bolt[2] || !f_bolt[3]) { if (go) game_destroy(go); bolt(p); return; }
    V3 top = vup(p, 100);
    il2_set(s, f_bolt[0], 0); il2_set(s, f_bolt[1], 0); il2_set(s, f_bolt[2], &top); il2_set(s, f_bolt[3], &p);
}
void ape_borrow(void) { borrow(); }
void *ape_effect(int which, V3 at, float size, float seconds) { return effect(which, at, size, seconds); }
void *ape_clip(int which) { return il2_held(clips[which]); }
void ape_thunder(V3 p) { thunder(p); }
void ape_blood(V3 p, int n) { blood(p, n); }
static void big_dust(V3 p) { p.y = shown.y; if (!effect(E_DUST, p, 1.5f, 12)) dust(p, 12, 14); }

static void sample(int m, float time, Q4 *to, V3 *hip)
{
    const Move *o = &moves[m];
    float f = clampf(time * fps, 0, o->n - 1.001f), k;
    int a = (int)f, b = a + 1 < o->n ? a + 1 : o->n - 1, size = 20 + bones * 8;
    k = f - a;
    const float *ha = (const float *)(o->f + a * size), *hb = (const float *)(o->f + b * size);
    const int16_t *qa = (const int16_t *)(ha + 5), *qb = (const int16_t *)(hb + 5);
    *hip = vlerp((V3){ ha[0], ha[1], ha[2] }, (V3){ hb[0], hb[1], hb[2] }, k);
    for (int i = 0; i < bones; i++, qa += 4, qb += 4) {
        float q[4], l = 0;
        for (int j = 0; j < 4; j++) { q[j] = qa[j] + (qb[j] - qa[j]) * k; l += q[j] * q[j]; }
        l = 1 / sqrtf(l > 1 ? l : 1);
        to[i] = (Q4){ q[0] * l, q[1] * l, q[2] * l, q[3] * l };
    }
}
static Q4 mixed(Q4 a, Q4 b, float k)
{
    float s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -k : k, u = 1 - k;
    Q4 q = { a.x * u + b.x * s, a.y * u + b.y * s, a.z * u + b.z * s, a.w * u + b.w * s };
    float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    l = l > 1e-6f ? 1 / l : 1;
    return (Q4){ q.x * l, q.y * l, q.z * l, q.w * l };
}
/// Every bone in the world, from this one on: a bone always comes after the one it hangs on.
static void place_bones(int first)
{
    Q4 r = qturn(0, syaw, 0);
    for (int i = first; i < bones; i++) {
        int p = rest[i].parent;
        if (p < 0) { w_[i].at = vadd(shown, qrot(r, hip_now)); w_[i].q = qmul(r, q_now[i]); w_[i].s = 1; }
        else { w_[i].at = vadd(w_[p].at, qrot(w_[p].q, vmul(rest[i].at, w_[p].s))); w_[i].q = qmul(w_[p].q, q_now[i]); w_[i].s = w_[p].s * own_[i]; }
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

static float ease(float x) { x = clamp01(x); return x * x * (3 - 2 * x); }
/// First the stump gets longer, then the hand or the foot comes out of it.
static void sizes(void)
{
    for (int i = 0; i < bones; i++) own_[i] = 1;
    for (int i = 0; i < 4; i++) if (shown_limbs >> i & 1) {
        own_[key[i < 2 ? LLEG + i : LFORE + i - 2]] = .04f + .96f * ease(grow[i] * 1.15f);
        own_[key[i < 2 ? LFOOT + i : LHAND + i - 2]] = .35f + .65f * ease(grow[i] * 1.6f - .6f);
    }
}

static void pose(float dt)
{
    sizes();
    int m = act >= 0 ? act : gait(walking);
    double t = now_s();
    if (act == FALL && t - act_at > moves[FALL].ends) m = cover == 1 ? COVERR : cover == 0 ? COVERL : HOLD;      // he lies there and breathes hard
    if (m != playing) {                                      // the old move goes on while the new one takes over, as in the game
        if (playing < 0) { before = -1; blend_at = -9; blend_for = .01f; }
        else {
            int still = t - blend_at < blend_for;            // it had not taken over yet: from how he stands right now
            memcpy(q_was, q_now, sizeof q_was); hip_was = hip_now;
            before = still ? -1 : playing; old_time = move_time;
            blend_for = m < SLAM && playing >= SLAM ? out_[playing] : into[m];
            blend_at = t;
        }
        playing = m;
        move_time = 0; stepped = 0;
    }
    float last = move_time, ends = moves[m].ends, mix = clamp01((float)(t - blend_at) / fmaxf(.01f, blend_for));
    move_time = act >= 0 && m < HOLD ? fminf((float)(t - act_at) * (m == STAND ? .4f : 1), ends) : move_time + dt * (walking ? quick() : 1);
    if (moves[m].loop) { move_time = fmodf(move_time, ends); if (move_time < last) stepped = 0; }
    if (mix < 1 && before >= 0) {
        old_time += dt * (before == STAND ? .4f : 1);
        old_time = moves[before].loop ? fmodf(old_time, moves[before].ends) : fminf(old_time, moves[before].ends);
        sample(before, old_time, q_was, &hip_was);
    }
    sample(m, move_time, q_now, &hip_now);
    mix = ease(mix);
    if (mix < 1) { hip_now = vlerp(hip_was, hip_now, mix); for (int i = 0; i < bones; i++) q_now[i] = mixed(q_was[i], q_now[i], mix); }
    place_bones(0);
    if (act < 0 && walking) for (int i = 0; i < 2; i++) if (!(stepped >> i & 1) && move_time > (m == WALK ? i ? 1.43f : .5f : ends * (i ? .74f : .26f))) {
        stepped |= 1 << i;
        V3 p = key_at(i ? RFOOT : LFOOT);
        p.y = shown.y;
        sound(S_STEP, "step", 1, .75f);
        if (!effect(E_FOOT, p, 1, 8)) dust(p, 4, 4);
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
        float big = w_[i].s;
        V3 c[3] = { qrot(q, (V3){ big, 0, 0 }), qrot(q, (V3){ 0, big, 0 }), qrot(q, (V3){ 0, 0, big }) };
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

// ---- the real skin, the way the game does it itself ----

static void *k_mesh, *k_v3, *k_v2, *k_v4, *k_bw, *k_m4, *k_int, *k_tr, *k_mat, *m_new, *m_sv, *m_sn, *m_su, *m_stg, *m_sbw, *m_sbp, *m_sub, *m_tri, *m_bounds, *m_shape, *m_smesh, *m_sbones, *m_sroot, *m_sweight, *m_smats, *m_son, *t_smr;
static void skin_init(void)
{
    void *smr = il2_class("UnityEngine", "SkinnedMeshRenderer"), *re = il2_class("UnityEngine", "Renderer"), *me = k_mesh = il2_class("UnityEngine", "Mesh");
    k_v3 = il2_class("UnityEngine", "Vector3"); k_v2 = il2_class("UnityEngine", "Vector2"); k_v4 = il2_class("UnityEngine", "Vector4"); k_bw = il2_class("UnityEngine", "BoneWeight"); k_m4 = il2_class("UnityEngine", "Matrix4x4");
    k_int = il2_class("System", "Int32"); k_tr = il2_class("UnityEngine", "Transform"); k_mat = il2_class("UnityEngine", "Material");
    m_new = il2_method(me, ".ctor", 0, 0); m_sv = il2_method(me, "set_vertices", 1, 0); m_sn = il2_method(me, "set_normals", 1, 0); m_su = il2_method(me, "set_uv", 1, 0); m_stg = il2_method(me, "set_tangents", 1, 0);
    m_sbw = il2_method(me, "set_boneWeights", 1, 0); m_sbp = il2_method(me, "set_bindposes", 1, 0); m_sub = il2_method(me, "set_subMeshCount", 1, 0); m_tri = il2_method(me, "SetTriangles", 2, "Int32[],Int32"); m_bounds = il2_method(me, "set_bounds", 1, 0);
    m_shape = il2_method(me, "AddBlendShapeFrame", 5, 0);
    m_smesh = il2_method(smr, "set_sharedMesh", 1, 0); m_sbones = il2_method(smr, "set_bones", 1, 0); m_sroot = il2_method(smr, "set_rootBone", 1, 0); m_sweight = il2_method(smr, "SetBlendShapeWeight", 2, 0);
    m_smats = il2_method(re, "set_sharedMaterials", 1, 0); m_son = il2_method(re, "set_enabled", 1, 0);
    t_smr = smr ? il2_held(il2_hold(il2_type(smr))) : 0;
    real = k_mesh && k_v3 && k_v2 && k_v4 && k_bw && k_m4 && k_int && k_tr && k_mat && m_new && m_sv && m_sn && m_su && m_stg && m_sbw && m_sbp && m_sub && m_tri && m_bounds && m_smesh && m_sbones && m_sroot && m_smats && m_son && t_smr;
    used_n = 0;
    used[used_n++] = key[HIPS];                              // only the bones that hold some skin
    for (int i = 0; i < verts_n; i++) for (int k = 0; k < 4 && verts[i].w[k]; k++) { int j = 0; while (j < used_n && used[j] != verts[i].b[k]) j++; if (j == used_n) { used[used_n++] = verts[i].b[k]; } }
}
static int bone_no(int b) { for (int i = 0; i < used_n; i++) if (used[i] == b) return i; return 0; }
static void *with(void *mesh, void *method, void *array) { void *a[] = { array }; if (array) il2_call(method, mesh, a); return array; }

/// The body (0) or one of the limbs, with the pictures it needs.
static void *skin_mesh_of(int part, int *mats, int *mats_n)
{
    int from = range[part][0], n = range[part][1];
    void *m = better ? looks_beast(part, used, used_n, binds, mats, mats_n) : 0;
    if (m) return m;
    m = il2_new(k_mesh);
    if (!m) return 0;
    uint32_t h = il2_hold(m);
    il2_call(m_new, m, 0);
    V3 *v = malloc(n * sizeof(V3)), *no = malloc(n * sizeof(V3));
    float *uv = malloc(n * 8), *ta = malloc(n * 16);
    struct { float w[4]; int b[4]; } *bw = malloc(n * 32);
    void *arr;
    for (int i = 0; i < n; i++) {
        const Vert *x = &verts[from + i];
        v[i] = x->v; no[i] = x->n; memcpy(uv + i * 2, x->uv, 8); memcpy(ta + i * 4, x->t, 16);
        for (int k = 0; k < 4; k++) { bw[i].w[k] = x->w[k] / 255.f; bw[i].b[k] = x->w[k] ? bone_no(x->b[k]) : 0; }
    }
    if ((arr = il2_array(k_v3, n))) { memcpy(il2_items(arr), v, n * 12); with(m, m_sv, arr); }
    if ((arr = il2_array(k_v3, n))) { memcpy(il2_items(arr), no, n * 12); with(m, m_sn, arr); }
    if ((arr = il2_array(k_v2, n))) { memcpy(il2_items(arr), uv, n * 8); with(m, m_su, arr); }
    if ((arr = il2_array(k_v4, n))) { memcpy(il2_items(arr), ta, n * 16); with(m, m_stg, arr); }
    if ((arr = il2_array(k_bw, n))) { memcpy(il2_items(arr), bw, n * 32); with(m, m_sbw, arr); }
    if ((arr = il2_array(k_m4, used_n))) {
        float *f = (float *)il2_items(arr);                  // column after column
        for (int i = 0; i < used_n; i++, f += 16) for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) f[c * 4 + r] = r == 3 ? c == 3 : binds[used[i]].m[r][c];
        with(m, m_sbp, arr);
    }
    int *t[4], tn[4];
    *mats_n = 0;
    for (int k = 0; k < 4; k++) {
        int *l = malloc(tris[k].n * 4 + 4), c = 0;
        for (int i = 0; i + 2 < tris[k].n; i += 3) if (tris[k].t[i] >= from && tris[k].t[i] < from + n) for (int j = 0; j < 3; j++) l[c++] = tris[k].t[i + j] - from;
        if (c) { t[*mats_n] = l; tn[*mats_n] = c; mats[(*mats_n)++] = k; } else free(l);
    }
    void *a[] = { mats_n };
    il2_call(m_sub, m, a);
    for (int k = 0; k < *mats_n; k++) { if ((arr = il2_array(k_int, tn[k]))) { memcpy(il2_items(arr), t[k], tn[k] * 4); void *b[] = { arr, &k }; il2_call(m_tri, m, b); } free(t[k]); }
    float box[6] = { 0, 0, 0, 17, 17, 17 };                  // around his hips, however he moves
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    if (!part && m_shape && (arr = il2_array(k_v3, n))) {    // his mouth
        V3 *d = (V3 *)il2_items(arr);
        for (int i = 0; i < mouth_n; i++) d[mouths[i].at] = mouths[i].way;
        float full = 100;
        void *c[] = { il2_str("mouth"), &full, arr, 0, 0 };
        il2_call(m_shape, m, c);
    }
    free(v); free(no); free(uv); free(ta); free(bw);
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}
static void part_show(int part, int on) { void *o = il2_held(part_go[part]); if (il2_alive(o)) go_show(o, on); }

static int build(void)
{
    if (il2_alive(il2_held(root))) return 1;
    void *mats[5];
    for (int i = 0; i < 5; i++) if (!(mats[i] = picture_of(i, 0))) return 0;
    borrow();
    if (root) { for (int i = 0; i < 4; i++) { il2_drop(skin_go[i]); skin_go[i] = 0; } il2_drop(root); root = 0; }
    void *go = thing("DoggoLeveling_BeastTitan", 0, shown, 0, 0), *tr = go_transform(go);
    if (!go) return 0;
    root = il2_hold(go);
    game_place(tr, shown, qturn(0, syaw, 0));
    skin(0, verts_n);
    if (real) {
        uint32_t trs[BONES] = { 0 };
        for (int i = 0; i < used_n; i++) {
            void *o = thing("bone", tr, (V3){ 0, 0, 0 }, 0, 0), *bt = go_transform(o);
            il2_drop(bone_go[i]);
            bone_go[i] = o ? il2_hold(o) : 0;
            size_was[i] = 1;
            if (bt) { game_place(bt, w_[used[i]].at, w_[used[i]].q); trs[i] = il2_hold(bt); }
        }
        for (int p = 0; p < 5; p++) {
            int need[4], n = 0;
            void *m = il2_held(part_mesh[p]), *o, *r;
            if (il2_alive(m)) game_destroy(m);
            if ((m = skin_mesh_of(p, need, &n))) { il2_drop(part_mesh[p]); part_mesh[p] = il2_hold(m); }
            o = m ? thing("skin", tr, (V3){ 0, 0, 0 }, 0, 0) : 0;
            r = o ? game_add(o, t_smr) : 0;
            void *l = il2_alive(r) ? il2_array(k_mat, n) : 0;
            if (!l) { real = 0; break; }
            for (int k = 0; k < n; k++) il2_items(l)[k] = picture_of(need[k], 0);
            void *a[] = { l };
            il2_call(m_smats, r, a);
            need_n[p] = n; for (int k = 0; k < n; k++) need_[p][k] = need[k];
            il2_drop(part_r[p]); part_r[p] = il2_hold(r);
            void *b = il2_array(k_tr, used_n), *c[] = { b }, *d[] = { il2_held(trs[0]) }, *e[] = { m };
            if (!b) { real = 0; break; }
            for (int i = 0; i < used_n; i++) il2_items(b)[i] = il2_held(trs[i]);
            il2_call(m_sbones, r, c); il2_call(m_sroot, r, d); il2_call(m_smesh, r, e);
            il2_drop(part_go[p]); part_go[p] = il2_hold(o);
            if (!p) { il2_drop(face); face = il2_hold(r); }
            if (p && shown_limbs >> (p - 1) & 1 && grow[p - 1] <= 0) part_show(p, 0);
        }
        for (int i = 0; i < used_n; i++) il2_drop(trs[i]);
        if (!real) say("the Beast Titan: no real skin, it is laid over the bones here");
    }
    if (!real) for (int k = 0; k < 4; k++) {
        void *m = shape_of(k, 0, verts_n, (V3){ 0, 0, 0 }), *o = m ? thing("skin", tr, (V3){ 0, 0, 0 }, m, picture_of(k, 1)) : 0;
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
    void *src = t_source ? game_add(go, t_source) : 0;
    il2_drop(speaker);
    speaker = il2_alive(src) ? il2_hold(src) : 0;
    if (speaker) { float one = 1, far = 600; void *a[] = { &one }, *b[] = { &far }; if (m_space) il2_call(m_space, src, a); if (m_far) il2_call(m_far, src, b); near_(10); }
    return 1;
}

static void draw(V3 me)
{
    double t = now_s();
    void *tr = go_transform(il2_held(root));
    if (!tr) return;
    game_place(tr, shown, qturn(0, syaw, 0));
    for (int i = 0; i < caps_n && i < 24; i++) { void *j = go_transform(il2_held(joint[i])); if (j) game_place(j, w_[caps[i].bone].at, w_[caps[i].bone].q); }
    if (real) {
        for (int i = 0; i < used_n; i++) {
            void *b = go_transform(il2_held(bone_go[i]));
            float s = w_[used[i]].s;
            if (!b) continue;
            game_place(b, w_[used[i]].at, w_[used[i]].q);
            if (s != size_was[i]) { size_was[i] = s; game_scale(b, (V3){ s, s, s }); }
        }
        void *f = il2_held(face);
        int first = 0;
        float open = mouth_ * 100;
        void *a[] = { &first, &open };
        if (il2_alive(f) && m_sweight && m_shape) il2_call(m_sweight, f, a);
        return;
    }
    if (t < next_skin) return;
    float far = vdist(me, shown);
    int q = quality();
    next_skin = t + (far > 140 ? 1 / 15. : q < 2 ? 1 / 24. : q < 4 ? 1 / 36. : 1 / 80.);
    skin(0, verts_n);
    for (int i = 0; i < 4; i++) if (shown_limbs >> i & 1 && grow[i] <= 0) {  // what is off is folded into the stump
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

static int fly_new(void)
{
    int old = 0;
    for (int i = 0; i < FLYS; i++) { if (!fly[i].used) return i; if (fly[i].born < fly[old].born) old = i; }
    fly_gone(old);
    return old;
}

/// What grows back is raw at first and gets its skin at the end. g: 0 to 1, 1 = done, and his own pictures again.
static void put_on(int p, int own)
{
    void *r = il2_held(part_r[p]), *l = il2_alive(r) && real ? il2_array(k_mat, need_n[p]) : 0;
    if (!l) return;
    for (int k = 0; k < need_n[p]; k++) il2_items(l)[k] = own ? picture_of(need_[p][k], 0) : il2_held(raw[p - 1][k]);
    void *a[] = { l };
    il2_call(m_smats, r, a);
}
static void fresh(int i, float g)
{
    int p = i + 1;
    if (g >= 1) {
        if (!raw[i][0]) return;
        put_on(p, 1);
        for (int k = 0; k < 4; k++) drop(&raw[i][k]);
        return;
    }
    if (!real || !need_n[p]) return;
    if (!il2_alive(il2_held(raw[i][0]))) {
        for (int k = 0; k < need_n[p]; k++) { void *m = picture_of(need_[p][k], 0); m = m ? material_like(m) : 0; il2_drop(raw[i][k]); raw[i][k] = m ? il2_hold(m) : 0; if (!m) return; }
        put_on(p, 0);
    }
    float c = ease(g * 1.25f - .25f);
    for (int k = 0; k < need_n[p]; k++) { void *m = il2_held(raw[i][k]); if (il2_alive(m)) material_tint(m, .85f + .15f * c, .16f + .84f * c, .12f + .88f * c, 1); }
}
/// Every frame: the stumps that grow, with steam.
static void growing(float dt)
{
    static double told;
    for (int i = 0; i < 4; i++) {
        static float was[4];
        float g = grow[i];
        if (!(shown_limbs >> i & 1)) { was[i] = 0; continue; }
        if (g > 0 && was[i] <= 0) {
            part_show(i + 1, 1);
            sfx("sizzle", key_at(i < 2 ? LLEG + i : LFORE + i - 2), 1, 45, .55f);
            if (now_s() > told) { told = now_s() + 8; tell("The Beast Titan grows %s back!", i < 2 ? "a leg" : "an arm"); }
        }
        was[i] = g;
        if (g <= 0) continue;
        fresh(i, fminf(g, .999f));
        V3 a = key_at(i < 2 ? LLEG + i : LFORE + i - 2), b = key_at(i < 2 ? LFOOT + i : LHAND + i - 2);
        if (rnd(0, 1) < quality_much(16) * dt) beast_bit(M_BFLUFF, vadd(vlerp(a, b, rnd(0, 1.1f)), vmul(rball(), .5f)), (V3){ rnd(-1, 1), rnd(3, 6), rnd(-1, 1) }, 1.3f, rnd(.7f, 1.4f), 1.6f, 0);
    }
}

/// An arm or a leg comes off and falls next to him, or it has grown back.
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
                fly[f].go = il2_hold(o); fly[f].at = at; fly[f].way = vup(vmul(vunit(side), 5), 6); fly[f].spin = (V3){ rnd(-90, 90), syaw, rnd(-90, 90) }; fly[f].born = now_s(); fly[f].ends = now_s() + 60; fly[f].used = 1; fly[f].limb = i + 1; fly[f].size = 1;
                for (int k = 0, s = 0; k < 4 && s < 2; k++) { void *m = shape_of(k, from, from + n, c), *mat = picture_of(k, 1); if (m) { fly[f].mesh[s++] = il2_hold(m); thing("part", go_transform(o), (V3){ 0, 0, 0 }, m, mat); } }
            }
            blood(at, 10);
        }
        part_show(i + 1, !gone);
        if (!gone) {                                         // the new one is there: the old one that lies around goes up in steam
            fresh(i, 1);
            for (int k = 0; k < FLYS; k++) if (fly[k].used && fly[k].limb == i + 1 && !fly[k].held && fly[k].rock != 2) {
                for (int n = quality_much(9); n > 0; n--) beast_bit(M_BFLUFF, vadd(fly[k].at, vmul(rball(), 1.5f)), (V3){ rnd(-1, 1), rnd(3, 6), rnd(-1, 1) }, 1.6f, rnd(1, 2), 2, 0);
                sfx("sizzle", fly[k].at, .8f, 40, .6f);
                fly_gone(k);
            }
        }
        for (int k = 0; k < caps_n && k < 24; k++) if (caps[k].limb == i) { void *o = il2_held(joint[k]); if (il2_alive(o)) go_show(o, !gone); }
    }
    shown_limbs = limbs;
    next_skin = 0;
}

static void *rock_thing(V3 at, int which)
{
    void *m = il2_held(rock_mesh[which]), *mat = picture_of(4, 0);
    if (!il2_alive(m)) {
        int vn = stone[which].vn, tn = stone[which].tn, *t = malloc(tn * sizeof(int));
        V3 *v = malloc(vn * sizeof(V3)), *n = malloc(vn * sizeof(V3));
        float *uv = malloc(vn * 8);
        for (int i = 0; i < vn; i++) { memcpy(&v[i], stone[which].v[i], 12); memcpy(&n[i], stone[which].v[i] + 3, 12); uv[i * 2] = stone[which].v[i][6]; uv[i * 2 + 1] = stone[which].v[i][7]; }
        for (int i = 0; i < tn; i++) t[i] = stone[which].t[i];
        m = mesh_raw(v, n, uv, vn, t, tn);
        free(v); free(n); free(uv); free(t);
        if (!m) return 0;
        il2_drop(rock_mesh[which]);
        rock_mesh[which] = il2_hold(m);
    }
    return mat ? thing("DoggoLeveling_ApeRock", 0, at, m, mat) : 0;
}
/// The ground he has torn up stays like that for a while.
static void torn(V3 p, float size)
{
    void *o = rock_thing(p, TORN);
    if (!o) return;
    int f = fly_new();
    memset(&fly[f], 0, sizeof fly[f]);
    fly[f].go = il2_hold(o); fly[f].at = p; fly[f].spin.y = rnd(0, 360); fly[f].born = now_s(); fly[f].ends = now_s() + 11; fly[f].rock = 4; fly[f].lies = fly[f].used = 1; fly[f].size = size;
    game_scale(go_transform(o), (V3){ size, size, size });
    game_place(go_transform(o), p, qturn(0, fly[f].spin.y, 0));
}
void ape_torn(V3 p, float size) { if (ok) torn(p, size); }
/// Where he holds a limb of his: in his fist, along his hand.
static void hold_limb(int i, int right, float k)
{
    void *tr = go_transform(il2_held(fly[i].go));
    Q4 q = qmul(w_[key[right ? RHAND : LHAND]].q, qturn(90, 0, 0));
    fly[i].held = 1;
    if (tr) game_place(tr, vlerp(fly[i].at, rock_at(right), k), q);
}
static void rocks(void)
{
    double t = now_s() - act_at;
    int right = act == PICK || act == PITCH, picks_ = act == PICK || act == PICKL, pitches = act == PITCH || act == PITCHL, piece = -1;
    V3 head, at;
    for (int i = 0; i < FLYS; i++) if (fly[i].used && fly[i].held) piece = i;
    if (piece < 0 && picks_ && t > ROCK_AT && t < ROCK_AT + .5 && carries > 1) piece = limb_lies(carries - 1, &at);
    int crushed = carries == 1 && ((picks_ && t > CRUSH_AT) || pitches), busy = (picks_ && t > ROCK_AT) || (pitches && t < THROW_AT), want = busy && piece < 0;
    if (piece >= 0 && (busy || (pitches && t < THROW_AT + .4))) hold_limb(piece, right, pitches ? 1 : ease((float)(t - ROCK_AT) / .3f));
    if (piece >= 0 && !busy && !(pitches && t < THROW_AT + .4)) { fly[piece].held = fly[piece].lies = 0; fly[piece].at = rock_at(right); fly[piece].way = (V3){ 0, 0, 0 }; }      // he was stopped: it falls down again
    if (want) {
        static int is;
        if (rock && is != crushed) drop(&rock);
        if (!il2_alive(il2_held(rock))) { il2_drop(rock); is = crushed; void *o = rock_thing(rock_at(right), crushed ? CRUSHED : BOULDER); rock = o ? il2_hold(o) : 0; }
        void *tr = go_transform(il2_held(rock));
        if (tr) game_place(tr, rock_at(right), w_[key[right ? RHAND : LHAND]].q);
    } else if (rock) drop(&rock);
    if (picks_ && carries == 1 && cue(6, CRUSH_AT)) {        // he crushes it in his fist
        V3 p = rock_at(right);
        sfx("break", p, 1, 60, .7f); sfx("crash", p, .8f, 60, 1.2f);
        for (int n = quality_much(16); n > 0; n--) beast_bit(M_BROCK, vadd(p, vmul(rball(), .6f)), vup(vmul(rball(), 8), 3), 1.5f, rnd(.12f, .4f), .05f, 1);
        dust(p, 2.5f, 5);
    }
    if (picks_ && cue(4, ROCK_AT)) {                         // he tears it out of the ground
        V3 p = palm(right);
        p.y = shown.y;
        sfx("slabrip", p, 1, 50, .8f);
        torn(p, .6f);
        dust(p, 7, 7);
        for (int n = quality_much(8); n > 0; n--) beast_bit(M_BROCK, vup(p, .5f), vup(vmul(rball(), 6), 9), 1.4f, rnd(.2f, .7f), .05f, 1);
    }
    if (pitches && cue(5, THROW_AT) && am_host && target >= 0 && head_of(target, &head)) {
        V3 a = rock_at(right), w = vmul(vunit(vsub(vup(head, -.4f), a)), carries > 1 ? LIMB_SPEED : carries ? GRAVEL_SPEED : ROCK_SPEED);
        net_msg(1, 0, "ape", "ivvi", OP_THROW, a, w, carries);
        throws(a, w, carries);
    }
}
static void thrown_one(V3 a, V3 w, float size, int kind, int which)
{
    void *o = rock_thing(a, which);
    if (!o) return;
    int f = fly_new();
    V3 way = vunit(w);
    memset(&fly[f], 0, sizeof fly[f]);
    fly[f].go = il2_hold(o); fly[f].at = a; fly[f].way = w; fly[f].spin = (V3){ rnd(-400, 400), 0, 400 }; fly[f].born = now_s(); fly[f].ends = now_s() + 4; fly[f].rock = kind; fly[f].used = 1; fly[f].size = size;
    fly[f].left = 9 + clear_way(vadd(a, vmul(way, 9)), way, 500);      // from outside his own arm
    if (size != 1) game_scale(go_transform(o), (V3){ size, size, size });
}
/// The same on every screen. what: 0 a rock, 1 rubble that flies apart, 2 and more one of his limbs.
static void throws(V3 a, V3 w, int what)
{
    V3 way = vunit(w), side = vunit(vcross((V3){ 0, 1, 0 }, way)), up = vcross(way, side);
    if (what > 1) {
        int i = -1;
        V3 at;
        for (int k = 0; k < FLYS; k++) if (fly[k].used && fly[k].held) i = k;
        if (i < 0) i = limb_lies(what - 1, &at);
        if (i >= 0) {
            fly[i].held = fly[i].lies = 0; fly[i].rock = 2; fly[i].at = a; fly[i].way = w; fly[i].born = now_s(); fly[i].ends = now_s() + 5;
            fly[i].spin = (V3){ 620, yaw_of(way), 0 };
            fly[i].left = 9 + clear_way(vadd(a, vmul(way, 9)), way, 500);
            sfx("launch", a, 1, 60, .55f);
            return;
        }
        what = 0;                                            // I came later and don't have it: a rock
    }
    if (what == 1) for (int i = 0; i < GRAVEL; i++) {
        float r = .15f * sqrtf(i / (float)GRAVEL), g = i * 2.4f;
        thrown_one(a, vmul(vunit(vadd(way, vadd(vmul(side, r * cosf(g)), vmul(up, r * sinf(g) * .7f)))), vlen(w) * (1 - .015f * i)), .55f + .07f * (i * 7 % 6), 3, SHARD + i % 4);
    } else thrown_one(a, w, 1, 1, BOULDER);
    sfx("launch", a, 1, 60, what ? .95f : .7f);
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
    for (int i = 0; i < FLYS; i++) {
        if (!fly[i].used || fly[i].held) continue;
        void *tr = go_transform(il2_held(fly[i].go));
        int kind = fly[i].rock;
        if (!tr || t > fly[i].ends) { fly_gone(i); continue; }
        float s = (float)(t - fly[i].born);
        Q4 turn = kind == 2 ? qmul(qturn(0, fly[i].spin.y, 0), qturn(fly[i].spin.x * s, 0, 0)) : kind ? qturn(fly[i].spin.x * s, 0, fly[i].spin.z * s) : qturn(fly[i].spin.x * fminf(s, 1.2f), fly[i].spin.y, fly[i].spin.z * fminf(s, 1.2f));
        if (kind == 4) turn = qturn(0, fly[i].spin.y, 0);
        if (fly[i].lies) { float sink = 3 - (float)(fly[i].ends - t); if (sink > 0) game_place(tr, vup(fly[i].at, -sink), turn); continue; }
        if (!kind) fly[i].way.y -= 18 * dt;
        V3 to = vadd(fly[i].at, vmul(fly[i].way, dt));
        if (kind) {
            V3 line = vsub(to, fly[i].at), body = vup(me, -.6f);
            float go = vlen(line), k = clamp01(vdot(vsub(body, fly[i].at), line) / fmaxf(1e-6f, vdot(line, line)));
            if (go > fly[i].left) { to = vadd(fly[i].at, vmul(line, fly[i].left / fmaxf(go, 1e-5f))); }
            if (vdist(vadd(fly[i].at, vmul(line, k)), body) < (kind == 2 ? LIMB_WIDE : kind == 3 ? GRAVEL_WIDE : ROCK_WIDE)) got_me();
            if (!fly[i].used) continue;
            fly[i].left -= go;
            if (fly[i].left <= 0) {
                if (kind == 3) { if (i % 3 == 0) dust(to, 2.5f, 3); for (int q = 0; q < 2; q++) beast_bit(M_BROCK, to, vup(vmul(rball(), 5), 4), 1, rnd(.15f, .4f), .05f, 1); if (i % 4 == 0) sfx("thud", to, .8f, 30, 1.2f); fly_gone(i); continue; }
                int n = quality_much(9);
                for (int q = 0; q < n; q++) beast_bit(M_BROCK, to, vup(vmul(rball(), 9), 6), 1.6f, rnd(.4f, 1.1f), .05f, 1);
                dust(to, 6, 6);
                sfx(kind == 2 ? "slam" : "crash", to, 1, 45, .9f);
                if (kind == 2) {                             // his arm or leg bounces off and lies there
                    blood(to, 8);
                    fly[i].rock = 0; fly[i].at = vsub(to, vmul(vunit(fly[i].way), 1.5f)); fly[i].way = vup(vmul(vunit(fly[i].way), -4), 7); fly[i].spin = (V3){ rnd(-60, 60), fly[i].spin.y, rnd(-60, 60) }; fly[i].born = t; fly[i].ends = t + 40;
                    continue;
                }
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
        double t_ = now_s() - act_at;
        int sweeps = act == (i ? SWEEP : SWEEPL) && t_ > SWEEP_FROM && t_ < SWEEP_TO, grabs = act == (i ? GRAB : GRABL) && t_ > GRAB_FROM && t_ < GRAB_TO;
        if (vdist(c, p) < HAND_WIDE || (slams && vdist(c, p) < SLAM_HAND) || (grabs && vdist(c, p) < 3.8f)) { got_me(); return; }
        if (sweeps) {                                        // his whole arm, from the elbow to the claws
            V3 e = key_at(i ? RFORE : LFORE), l = vsub(c, e), b = vup(me, -.6f);
            if (vdist(b, vadd(e, vmul(l, clamp01(vdot(vsub(b, e), l) / fmaxf(1e-5f, vdot(l, l)))))) < 3) { got_me(); return; }
        }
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
    if (lying() && act == FALL && now_s() - act_at > 1.5) {  // his nape, or the hand on it
        V3 e = nape();
        for (int i = 0; i <= 4; i++) if (vdist(vlerp(a, b, i * .25f), e) < 2) { *away = 0; *at = e; return cover >= 0 ? 2 + cover : 5; }
    }
    if (*away < .9f) {                                       // a cut across his face is one in his eyes
        V3 e = bone_point(key[HEAD], (V3){ 0, 1.1f, 1.3f });
        for (int i = 0; i <= 4; i++) if (vdist(vlerp(a, b, i * .25f), e) < .8f) { *away = 0; *at = e; return 4; }
    }
    return found;
}
static void hurt(int limb, float amount, V3 at, int blade)
{
    blood(at, 5);
    static double only;
    if (lying() && limb == 5) { tell("His nape! %.0f", amount); blood(at, 12); buzz(0, 1, .2f); buzz(1, 1, .2f); }
    else if (lying() && !(cover >= 0 && limb == 2 + cover)) { if (now_s() > only) { only = now_s() + 2.5; tell(cover >= 0 ? "Only his nape counts now: cut the hand off it!" : "Only his nape counts now!"); } }
    else if (!blade) tell("%s%.0f", limb == 4 ? "In his eyes! " : "", amount); else if (limb == 4) tell("In his eyes!");
    if (am_host) damage(limb, amount); else net_msg(1, 0, "ape", "iifv", OP_HIT, limb, (double)amount, at);
}
static void blades(void)
{
    for (int h = 0; h < 2 && hurts(); h++) {
        V3 e[5], at;
        float away;
        if (!blade_edge(h, e)) continue;
        int limb = closest(e[0], e[4], &away, &at);
        if (away > .35f || !blade_in(CUT_APE, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, limb >= 4 ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(limb, force, at, 1);
    }
}
void ape_thrown(V3 p, float reach, int amount)
{
    float away;
    V3 at;
    if (!hurts() || now_s() < next_thrown) return;
    int limb = closest(p, p, &away, &at);
    if (away > reach) return;
    next_thrown = now_s() + .4;
    hurt(limb, amount, at, 0);
}
int ape_touches(V3 p) { float away; V3 at; if (!ape_here()) return 0; closest(p, p, &away, &at); return away < .5f; }
int ape_aim(V3 from, V3 dir, float far, V3 *out)
{
    static const signed char spots[][2] = { { HEAD, -1 }, { CHEST, -1 }, { LFORE, 2 }, { RFORE, 3 }, { LLEG, 0 }, { RLEG, 1 } };
    float least = .8f;
    int found = 0;
    if (!hurts() || playing < 0) return 0;
    if (lying()) { V3 n = nape(), w = vsub(n, from); *out = n; return vlen(w) < far && vdot(vunit(w), dir) > least; }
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

// ---- the brown and the golden flare ----
// The game's gun has five colours in a server: red, green, black, purple, white. Brown is the sixth, for him, like the game's own brown flare of single player in 0.5.0h.
// Gold is the seventh, for the Attack Titan. For players without the mod both are white ones: that is what the game knows.

#define GREEN 1
#define WHITE 4
#define BROWN 5
#define GOLD_ 6
static void *t_gun, *k_go, *f_colours, *f_colour, *f_can, *f_ring, *m_objects, *m_view, *m_mine;
static uint32_t gun;
static double next_gun, comes_at;
static int comes;
static int could, colour_was;
static void *t_renderer, *m_getmat, *m_setmat, *m_name;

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
        static int looked;
        if (!g && ++looked == 20) say("coloured flares: my flare gun is not found, %d guns here", il2_count(all));
        if (!g) return;
        gun = il2_hold(g);
        looked = 0;
        say("coloured flares: my gun is ready, %d colours", il2_count(il2_ref(g, f_colours)));
    }
    void *all = il2_ref(g, f_colours);
    if (all && il2_count(all) > WHITE && il2_count(all) <= GOLD_) {
        void *more = il2_array(k_go, GOLD_ + 1);
        if (more) { for (int i = 0; i <= GOLD_; i++) il2_items(more)[i] = il2_items(all)[i < WHITE ? i : WHITE]; il2_set(g, f_colours, more); }
    }
    int colour = il2_int(g, f_colour), can = il2_bool(g, f_can);
    if (colour != colour_was) { colour_was = colour; if (colour == BROWN) { material_tint(f_ring ? il2_ref(g, f_ring) : 0, .36f, .19f, .07f, 1); tell("Brown flare: the Beast Titan"); } else if (colour == GOLD_) { material_tint(f_ring ? il2_ref(g, f_ring) : 0, 1, .72f, .08f, 1); tell("Golden flare: the Attack Titan"); } }
    if (could && !can && !rebels_here()) {
        if (colour == BROWN || colour == GOLD_) {
            int gold = colour == GOLD_;
            net_msg(1, 0, "ape", "ii", OP_FLARE, gold ? 2 : 1);
            say(gold ? "a golden flare" : "a brown flare");
            expect(my_actor, gold);
            if (!am_host) tell(gold ? "Only the host's golden flare calls the Attack Titan" : "Only the host's brown flare calls the Beast Titan");
            else if (!frost_here()) { comes_at = t + 3; comes = gold ? B_EREN : B_APE; }
            else if (!(gold ? eren_here() : ape_here())) tell("There is a boss here already");
        } else if (colour == GREEN && am_host && (ape_here() || eren_here())) frost_dismiss();
    }
    could = can;
    if (comes_at && t > comes_at) { comes_at = 0; if (am_host && !frost_here()) frost_summon(comes); }
}
/// The flare keeps the game's own smoke, only brown, like the brown flare of single player in 0.5.0h. Its shader takes no colour, so the soft puff itself is brown.
// Brown flares, also mine: each one is a white flare that has just come, or comes in a moment. It is the newest white one of whoever fired it.
static struct { int actor, gold; double until; } awaited[16];
static int awaited_n;
static void *t_view, *m_owner, *m_vid, *m_getname, *m_trof;
static void expect(int actor, int gold) { if (awaited_n < 16) { awaited[awaited_n].actor = actor; awaited[awaited_n].gold = gold; awaited[awaited_n++].until = now_s() + 3; } }
/// The smoke of that player's newest flare that is still white, or 0.
static void *white_of(int actor, void *views)
{
    int top = -1;
    void *best = 0;
    for (int i = 0; i < il2_count(views); i++) {
        void *v = il2_items(views)[i], *who = il2_alive(v) ? il2_call(m_owner, v, 0) : 0;
        if (!who || UNBOX(who, int32_t) != actor) continue;
        char name[40];
        text_plain(il2_call(m_getname, v, 0), name, sizeof name);
        if (strncmp(name, "WhiteFlare", 10)) continue;
        void *id = il2_call(m_vid, v, 0), *a[] = { il2_str("GreenFlareParticles") }, *tr = il2_call(m_trof, v, 0), *kid = il2_alive(tr) ? il2_call(m_trfind, tr, a) : 0;
        if (id && UNBOX(id, int32_t) > top && il2_alive(kid)) { top = UNBOX(id, int32_t); best = kid; }
    }
    return best ? il2_call(m_goof, best, 0) : 0;
}
static void paint_smoke(void *o, int gold);
static void smoke(void)
{
    static double next_look;
    double t = now_s();
    if (!awaited_n || t < next_look || !t_view || !m_owner || !m_vid || !m_getname || !m_trof || !m_trfind || !m_goof || !m_name || !t_renderer || !m_getmat || !m_setmat) return;
    next_look = t + .1;
    void *a[] = { t_view }, *all = il2_call(m_objects, 0, a);
    uint32_t keep = all ? il2_hold(all) : 0;
    for (int i = awaited_n - 1; i >= 0; i--) {
        void *o = all ? white_of(awaited[i].actor, il2_held(keep)) : 0;
        if (il2_alive(o)) paint_smoke(o, awaited[i].gold);
        if (o || t > awaited[i].until) { memmove(awaited + i, awaited + i + 1, sizeof *awaited * (awaited_n - i - 1)); awaited_n--; }
    }
    il2_drop(keep);
}
static void paint_smoke(void *o, int gold)
{
    static uint32_t browns[2];
    uint32_t *brown = &browns[gold];
    void *b[] = { t_renderer };
    void *r = il2_call(m_comp, o, b), *was = il2_alive(r) ? il2_call(m_getmat, r, 0) : 0, *m = il2_held(*brown);
    if (!il2_alive(m)) {
        unsigned char *px = malloc(64 * 64 * 4 * 2), *p = px;
        for (int n = 64; n; n /= 2) for (int y = 0; y < n; y++) for (int x = 0; x < n; x++, p += 4) {
            float d = hypotf(x + .5f - n * .5f, y + .5f - n * .5f) / (n * .5f), k = d < .97f ? (1 - d / .97f) * (1 - d / .97f) : 0;
            if (n == 1) k = .13f;
            p[0] = (gold ? 255 : 127) * k; p[1] = (gold ? 178 : 64) * k; p[2] = (gold ? 16 : 0) * k; p[3] = 255 * k;
        }
        void *pic = texture_small(px, (int)(p - px), 64, 64, 4);
        free(px);
        if (!pic || !il2_alive(was) || !(m = material_like(was))) return;
        material_picture_only(m, pic);
        il2_drop(*brown);
        *brown = il2_hold(m);
    }
    void *c[] = { m }, *d[] = { il2_str("BrownFlareParticles") };
    if (il2_alive(r)) il2_call(m_setmat, r, c);
    il2_call(m_name, o, d);                                  // so the next brown flare finds its own
}

void ape_init(void)
{
    void *k = il2_class("", "NetworkFlareGun"), *go = k_go = il2_class("UnityEngine", "GameObject");
    ahead_file(ape_pak, ape_pak_end - ape_pak);
    ahead_file(apetex_bin, apetex_bin_end - apetex_bin);
    ok = unpack();
    if (!ok) say("the Beast Titan's pack is broken");
    t_gun = k ? il2_held(il2_hold(il2_type(k))) : 0;
    f_colours = il2_field(k, "flareColours"); f_colour = il2_field(k, "currentColour"); f_can = il2_field(k, "canFire"); f_ring = il2_field(k, "flareGunRing");
    m_objects = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0);
    m_mine = il2_method(il2_class("Photon.Pun", "PhotonView"), "get_IsMine", 0, 0);
    void *pv = il2_class("Photon.Pun", "PhotonView");
    t_view = pv ? il2_held(il2_hold(il2_type(pv))) : 0;
    m_owner = il2_method(pv, "get_OwnerActorNr", 0, 0); m_vid = il2_method(pv, "get_ViewID", 0, 0);
    m_trof = il2_method(il2_class("UnityEngine", "Component"), "get_transform", 0, 0);
    m_getname = il2_method(il2_class("UnityEngine", "Object"), "get_name", 0, 0);
    if (!f_colours || !f_colour || !f_can) t_gun = 0;
    if (ok) skin_init();
    void *ob = il2_class("UnityEngine", "Object"), *part = il2_class("UnityEngine", "ParticleSystem"), *src = il2_class("UnityEngine", "AudioSource"), *war = il2_class("Prefabs.WarhammerTitan.Scripts", "WarhammerController"), *st = il2_class("Prefabs.WarhammerTitan.Scripts", "Footstep"), *bo = il2_class("DigitalRuby.LightningBolt", "LightningBoltScript"), *box = il2_class("UnityEngine", "CapsuleCollider"), *res = il2_class("UnityEngine", "Resources"), *trf = il2_class("UnityEngine", "Transform"), *co = il2_class("UnityEngine", "Component");
    m_load = il2_method(res, "Load", 2, "String");               // the one with only a name is a generic one there: it can not be called
     m_trfind = il2_method(trf, "Find", 1, 0); m_goof = il2_method(co, "get_gameObject", 0, 0); m_clone = il2_method(ob, "Instantiate", 1, "Object"); m_die = il2_method(ob, "Destroy", 2, "Object");
    m_comp = il2_method(go, "GetComponent", 1, "Type"); m_comp_in = il2_method(go, "GetComponentInChildren", 2, "Type"); m_pplay = il2_method(part, "Play", 1, "Boolean"); m_splay = il2_method(src, "Play", 0, 0);
    m_shot = il2_method(src, "PlayOneShot", 2, 0); m_space = il2_method(src, "set_spatialBlend", 1, 0); m_near = il2_method(src, "set_minDistance", 1, 0); m_far = il2_method(src, "set_maxDistance", 1, 0);
    void *re = il2_class("UnityEngine", "Renderer");
    t_renderer = re ? il2_held(il2_hold(il2_type(re))) : 0; m_getmat = il2_method(re, "get_sharedMaterial", 0, 0); m_setmat = il2_method(re, "set_sharedMaterial", 1, 0); m_name = il2_method(ob, "set_name", 1, 0);
    t_part = part ? il2_held(il2_hold(il2_type(part))) : 0; t_source = src ? il2_held(il2_hold(il2_type(src))) : 0; t_warhammer = war ? il2_held(il2_hold(il2_type(war))) : 0; t_step = st ? il2_held(il2_hold(il2_type(st))) : 0; t_bolt = bo ? il2_held(il2_hold(il2_type(bo))) : 0; t_box = box ? il2_held(il2_hold(il2_type(box))) : 0;
    f_clip[S_THUNDER] = il2_field(war, "_thunder"); f_clip[S_BOLTS] = il2_field(war, "_lightningBolts"); f_clip[S_FALL] = il2_field(war, "_fall"); f_clip[S_DEAD] = il2_field(war, "_death"); f_clip[S_STEP] = il2_field(st, "_footStep");
    f_bolt[0] = il2_field(bo, "StartObject"); f_bolt[1] = il2_field(bo, "EndObject"); f_bolt[2] = il2_field(bo, "StartPosition"); f_bolt[3] = il2_field(bo, "EndPosition");
}

// ---- every frame ----

static int loud;
void ape_tick(float dt)
{
    double t = now_s();
    V3 me = { 0, 0, 0 };
    if (!in_room) { if (phase) remove_him(); comes_at = 0; return; }
    flares();
    smoke();
    if (!phase && dt > 0) flying(dt, (V3){ 0, -9999, 0 });   // the torn up ground of the Attack Titan
    if (!phase || dt <= 0) return;
    if (!game_player()) { clear(); return; }                 // a new level
    if (am_host && ape_here()) lead(dt); else if (ape_here() && t - heard > 12) { remove_him(); return; }
    if (phase == OVER && t - phase_at > 10) { remove_him(); return; }
    if (better != looks_on()) {                              // the other look: he is built again as soon as its pictures are there
        int all = 1;
        if (!better) for (int i = 6; i < 10 && all; i++) all = looks_paint(i, 0) != 0;
        if (all) { better = !better; ape_again(); }
    }
    int have = my_head(&me, 0);
    float k = 1 - expf(-10 * dt);
    if (vdist(shown, pos) > 60) shown = pos;
    shown = vlerp(shown, pos, k);
    syaw += angle_to(syaw, yaw) * k;
    if (playing < 0) pose(0);
    if (!build()) return;
    limbs_now();
    pose(dt);
    growing(dt);
    draw(me);
    rocks();
    if (phase == COMING && !(cues & 1)) {                    // he comes with lightning around him, like in the game
        cues |= 1;
        near_(100);
        sound(S_THUNDER, "rumble", 1, .7f);
        sound(S_BOLTS, "blast", 1, .6f);
        if (!effect(E_LIGHTNING, vup(shown, .03f), 4, 8)) bolt(shown);
        loud = 1;
    }
    if (phase != COMING && loud) { loud = 0; near_(10); }
    if (act == SLAM && cue(1, SLAM_AT)) {
        V3 p = off(2) ? palm(1) : off(3) ? palm(0) : vlerp(palm(0), palm(1), .5f);
        p.y = shown.y;
        sound(S_FALL, "slam", 1, .8f); big_dust(p); torn(p, 1);
        for (int n = quality_much(14); n > 0; n--) beast_bit(M_BROCK, vup(p, .4f), vup(vmul(rball(), 9), 11), 1.6f, rnd(.3f, .9f), .05f, 1);
    }
    if (act == SWEEP || act == SWEEPL) {                     // his claws plough through the ground
        float when = (float)(t - act_at);
        static float next_plough;
        if (cue(1, SWEEP_FROM - .1)) { sfx("throw", shown, 1, 60, .45f); next_plough = 0; }
        if (when > SWEEP_FROM && when < SWEEP_TO && when > next_plough) {
            next_plough = when + .05f;
            V3 p = palm(act == SWEEP);
            if (p.y < shown.y + 5) { p.y = shown.y; dust(p, 3.5f, 2); beast_bit(M_BROCK, vup(p, .4f), vup(vmul(rball(), 6), 7), 1.2f, rnd(.2f, .6f), .05f, 1); }
        }
    }
    if ((act == GRAB || act == GRABL) && cue(1, .75)) sfx("throw", key_at(CHEST), 1, 60, .55f);
    if (act == FALL && cue(2, FALLS_AT)) { sound(S_FALL, "slam", 1, .6f); big_dust(shown); }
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
}
