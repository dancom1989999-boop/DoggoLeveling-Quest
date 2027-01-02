// The Ymir Founding Titan: 80 metres tall, half flesh and half bone. The body is made from "AoT 4 - Ymir Founding Titan (F.V) (3D Model)" by HiGuys920 (Sketchfab, licence CC BY 4.0), with a new mesh,
// skeleton, pictures and moves made for this mod.
// How she fights, the numbers and the messages: the same as YmirTitan.cs of the PC mod, change them only in both. The host moves her and counts. Every player's own game says whether
// she got that player, and what that player's blades hit.
#include "records.h"
#include "bosspak.h"
#include "air.h"
#include "ape.h"
#include "arena.h"
#include "beasts.h"
#include "config.h"
#include "forest.h"
#include "frost.h"
#include "game.h"
#include "games.h"
#include "ymir.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "ruins.h"
#include "sfx.h"
#include "titans.h"
#include "vec.h"
#include "kit.h"
#include "ways.h"
#include "world.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
void extra_boss_nape(V3 nape, float feet);                   // extra.c

// out of doggobosses.pak: see files() and bosspak.inc. 0 as long as Doggo Bosses is not here
static const unsigned char *ymir_pak, *ymir_pak_end, *ymirtex_bin, *ymirtex_bin_end;
static int files(void) { ymir_pak = bosspak_file("ymir.pak", &ymir_pak_end); ymirtex_bin = bosspak_file("ymirtex.bin", &ymirtex_bin_end); return ymir_pak && ymirtex_bin; }

enum { IDLE, WALK, TURN, REACHL, REACHR, SWEEPL, SWEEPR, STOMP, PALM, SPIKES, SPEARS, HARDEN, SCREAM, DOWN, KILLED, ARISE, MOVES };
enum { OFF, COMING, BATTLE, ENDED };
enum { OP_STATE, OP_HIT, OP_GONE, OP_VOICE, OP_SPIKES, OP_SPEARS };
enum { HIPS, HEAD, LARM, RARM, LFORE, RFORE, LHAND, RHAND, LUPLEG, RUPLEG, LLEG, RLEG, LFOOT, RFOOT, CHEST, NECK };
enum { V_SCREAM, V_HURT, V_KILL, V_SIGH, VOICES };
enum { WALKS = 1, TURNS = 2 };
#define HEALTH 20000                                         // her nape on hard, for every place in the server
#define HELD 9.f                                             // so much longer she stays on her knees
#define STANDING .4f                                         // her nape while she stands
#define NAPE_WIDE 5.2f
#define CRUSH 13.f                                           // so close to where her hand or her foot comes down
#define PACE 1.136f                                          // her walk against how it was made: 11 metres a second
#define WORN 5000                                            // her ankles on hard: alone,
#define WORN_MORE 2500                                       // and for every place more. The normal one has half of both
#define SAFE 12
#define FORGETS 520
#define SPEED 12.5f
#define TURNS_BY 28.f
#define PLATE_PART .05f                                      // the plate over her nape holds so much of her health
#define PLATE_FOR 40
#define TOUCH_AT 1.4f                                        // her hand is on the ground
#define SECOND_AT 3.1f
#define THROW_AT 2.4f
#define SCREAM_AT 1.5f
#define SCREAM_FAR 130.f
#define RISES .4f
#define CRUMBLES .9f
#define OVER_FOR 15.f
#define MOST 24                                              // so many bones there are at once, spikes and spears together; on PC 40
static const float lasts[MOVES] = { 0, 0, 0, 4.5f, 4.5f, 5.2f, 5.2f, 4, 5.6f, 6, 5, 3.2f, 4.5f, 9, 1e9f, 6 };
// when a blow gets you: what of her, from when to when, and when it hits the ground (0 = never)
static const struct { int move, with; float from, to, down; } blows[] = {
    { REACHL, LHAND, 1.35f, 2.05f, 0 }, { REACHR, RHAND, 1.35f, 2.05f, 0 }, { SWEEPL, LHAND, 1.4f, 2.55f, 0 }, { SWEEPR, RHAND, 1.4f, 2.55f, 0 },
    { STOMP, LFOOT, 1.38f, 1.7f, 1.62f }, { PALM, LHAND, 1.78f, 2.16f, 2.1f }, { PALM, RHAND, 1.8f, 2.16f, 2.1f },
};
#define EACH_BLOW for (unsigned i = 0; i < sizeof blows / sizeof *blows; i++) if (blows[i].move == act)

// ---- what is in the packs ----

#define BONES 60
#define NUMBERS 16
#define PARTS 3                                              // flesh, bone, hair
#define CAPS 40
typedef struct { V3 v, n; float uv[2], t[4]; unsigned char b[4], w[4]; } Vert;
typedef struct { int bone; V3 a, b; float r; int limb; } Cap;
typedef struct { int n; float ends; int loop; const unsigned char *f; } Move;
typedef struct { float m[3][4]; } Mat;
typedef struct { int parent; V3 at; Q4 turn; } Rest;
static int bones, caps_n, verts_n, fps;
static const Rest *rest;
static const int *key;
static const Cap *caps;
static V3 nape_;
static Move moves[MOVES];
static const Vert *verts;
static const Mat *binds;
static struct { int n; const uint16_t *t; } tris[PARTS];


static int had;
static int unpack(void)
{
    if (!ymir_pak) return 0;                                   // Doggo Bosses is not here
    if (had) return 1;
    const unsigned char *b = ymir_pak, *p = b + 4, *end = ymir_pak_end;
#define INT4() (p += 4, *(const int *)(p - 4))
    if (memcmp(b, "ERN1", 4)) return 0;
    bones = INT4(); rest = (const Rest *)p; p += bones * sizeof(Rest);
    key = (const int *)p; p += 64;
    caps_n = INT4(); caps = (const Cap *)p; p += caps_n * sizeof(Cap);
    nape_ = *(const V3 *)p; p += 12;
    int n = INT4(); fps = INT4();
    if (bones > BONES || n < MOVES || caps_n > CAPS) return 0;
    for (int i = 0; i < n; i++) { Move m; m.n = INT4(); m.ends = *(const float *)p; p += 4; m.loop = INT4(); m.f = p; p += m.n * (20 + bones * 8); if (i < MOVES) moves[i] = m; }
    verts_n = INT4(); verts = (const Vert *)p; p += verts_n * sizeof(Vert);
    binds = (const Mat *)p; p += bones * sizeof(Mat);
    for (int i = 0; i < PARTS; i++) { tris[i].n = INT4(); tris[i].t = (const uint16_t *)p; p += (tris[i].n + tris[i].n % 2) * 2; }
    if (p != end) return 0;
    had = 1;
    return 1;
}

// ---- how it stands ----

static int phase, act = -1, flags, target = -1, cues, hunting, leads, soon, ok, last_act, angry_at;
static double phase_at, act_at, heard, next_send, next_full, quiet, next_attack, next_target, next_way, last_hurt, safe_from, next_grunt, angry_until, next_spears, next_spikes, next_scream, next_harden, plate_until;
static float health, most_, part01, worn, yaw, climbs, rate = 1, plate01 /* the bone over her nape: 0 = none */;
static V3 pos, home, roam;
// what I see
static uint32_t root, joint[CAPS], bone_go[BONES] /* their Transforms */, look_mat[PARTS], look_tex[PARTS], bump_tex[2], skin_r, mesh_;
static V3 shown, hip_now, hip_was, shoved;
static float syaw, move_time, blend_for, old_time, plate_shown;
static double blend_at, safe_until, next_thrown, shove_, flung_, next_puff, glow_next;
static int playing = -1, before = -1, foot_was = -1;
static Q4 q_now[BONES], q_was[BONES];
static int used[BONES], used_n;
static struct { V3 at; Q4 q; } w_[BONES];
enum { FREE, WAITS, STANDS, FLIES, FALLS };
/// A bone: a spike that comes out of the ground, or a spear. All of them are made once and used again and again.
static struct { uint32_t go; int is, spear, turn; V3 at, way, to; double born, next; float lasts, wide; Q4 q; } shards[MOST];
static uint32_t held, plate, shard_mesh, plate_mesh;
#define WAVES 8
static struct { V3 at; double born, next; float far; int hit, on; } waves[WAVES];      // they run over the ground from where she stamped
static void wave(V3 at, float later, float far, int hit) { for (int i = 0; i < WAVES; i++) if (!waves[i].on) { waves[i].at = at; waves[i].born = now_s() + later; waves[i].next = 0; waves[i].far = far; waves[i].hit = hit; waves[i].on = 1; return; } }
static Voice says = { .file = { { "ymirscream" }, { "ymirhurt1", "ymirhurt2" }, { "ymirkill1" }, { "ymirsigh1", "ymirsigh2" } }, .loud = { 1, .95f, 1, .8f } };
#define SAYS (&says)
static Life life;
static Passage passage;
static float drawn_big;

int ymir_here(void) { return phase > OFF && phase < ENDED; }
V3  ymir_at(void) { return shown; }
// the hard one: more spikes, a shorter warning, quicker blows
static int hard_(void) { return hard_of(B_YMIR); }
static float whole_(void) { return HEALTH * frost_slots() * (hard_() ? 1 : .5f); }
static float ankles(void) { return (WORN + WORN_MORE * (frost_slots() - 1)) * (hard_() ? 1 : .5f); }
static float pick(float hard, float normal) { return hard_() ? hard : normal; }
static float warning(void) { return pick(.95f, 1.4f); }      // so long the ground glows before a spike comes out: never less than 0.8
static int spikes_now(void) { return hard_() ? 18 : 12; }
static int spears_now(void) { return hard_() ? 8 : 5; }
static float clock_of(int m, float t) { return m != DOWN || t < 5 ? t : t > 5 + HELD ? t - HELD : 5 - .3f * (1 - cosf((t - 5) * 6.2832f / 3)); }      // she kneels there and breathes
static int down(void) { return act == DOWN; }
static int mad(void) { return part01 < .5f; }
static float act_time(void) { return (float)(now_s() - act_at) * rate; }
static int nape_open(void) { return phase == BATTLE; }
static float quick(void) { return (mad() ? 1.25f : 1) * pick(1, .9f); }
static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static float towards(float a, float b, float step) { float d = angle_to(a, b); return a + clampf(d, -step, step); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 bone_point(int b, V3 p) { return vadd(w_[b].at, qrot(w_[b].q, p)); }
static V3 key_at(int k) { return w_[key[k]].at; }
static V3 nape(void) { return bone_point(key[NECK], nape_); }
static int rolls(int n) { return rand() % n; }
static void announce(const char *how, ...) { char b[160]; va_list v; va_start(v, how); vsnprintf(b, sizeof b, how, v); va_end(v); frost_announce(b); }

void ymir_again(void)
{
    drawn_big = 0;
    for (int i = 0; i < CAPS; i++) { il2_drop(joint[i]); joint[i] = 0; }
    for (int i = 0; i < BONES; i++) { il2_drop(bone_go[i]); bone_go[i] = 0; }
    for (int i = 0; i < MOST; i++) { drop(&shards[i].go); shards[i].is = FREE; }
    drop(&held); drop(&plate); drop(&shard_mesh); drop(&plate_mesh);
    drop(&root); drop(&mesh_);
    il2_drop(skin_r); skin_r = 0;
    for (int i = 0; i < PARTS; i++) { drop(&look_mat[i]); drop(&look_tex[i]); if (i < 2) drop(&bump_tex[i]); }
}
static void clear(void)
{
    ymir_again();
    kit_hush(SAYS);
    memset(&life, 0, sizeof life); memset(&passage, 0, sizeof passage); drawn_big = 0;
    phase = OFF; act = playing = foot_was = -1; flags = leads = hunting = 0;
    shoved = (V3){ 0, 0, 0 }; plate01 = plate_shown = 0; rate = 1;
    memset(waves, 0, sizeof waves);
}
static void remove_him(void) { clear(); quiet = now_s() + 2; }

const char *ymir_status(void)
{
    static char s[220];
    if (phase == COMING) return "The Ymir Founding Titan is coming!";
    if (phase != BATTLE) return "She is not here.";
    int n = snprintf(s, sizeof s, "Ymir Founding Titan: her nape %d%%. ", (int)ceilf(part01 * 100)), legs = (int)(100 * worn);
    if (act == SPIKES) snprintf(s + n, sizeof s - n, "Get away from where the ground glows!");
    else if (down()) snprintf(s + n, sizeof s - n, "She is on her knees! Cut her nape!");
    else if (plate01 > 0) snprintf(s + n, sizeof s - n, "A plate of bone covers it: %d%% left. Break it, or cut her ankles: %d%% done.", (int)ceilf(100 * plate01), legs);
    else snprintf(s + n, sizeof s - n, "Climb her and cut her nape, or cut her ankles: %d%% done.", legs);
    return s;
}

// ---- the host ----

static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }
static void doit(int what) { act = what; act_at = now_s(); cues = 0; soon = 1; rate = what >= REACHL && what <= SCREAM ? pick(mad() ? 1.15f : 1, mad() ? 1 : .88f) : 1; }      // slower blows on normal
static void speaks(int what);
static void sandy(int n);
static void loose(void);
static void grows(int seed, V3 from, V3 goal, int many, float warn);
static void hurls(int seed, V3 from, V3 goal, int many);
static void say_voice(int what) { net_msg(1, 0, "ymir", "ii", OP_VOICE, what); speaks(what); }
static void send_state(int sure)
{
    double t = now_s();
    soon = 0; next_send = t + .125; heard = t;
    float f[NUMBERS] = { 0, phase, pos.x, pos.y, pos.z, yaw, act, act >= 0 ? (float)(t - act_at) : 0, part01, flags, hunting ? target : -1, worn, rate, plate01, (float)(t - phase_at), most_ };
    net_msg(sure, 0, "ymir", "iF", OP_STATE, f, NUMBERS);
}
void ymir_summon(V3 where)
{
    if (!ok || now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    remove_him();
    if (!unpack()) { note("Not now. Try again in a moment"); return; }
    quiet = 0; leads = 1;
    home = pos = shown = where;
    yaw = syaw = boss_facing();
    ways_who = 8; ways_clear();
    most_ = health = whole_();
    part01 = 1; worn = climbs = plate01 = 0; target = -1; last_hurt = -100; next_way = safe_from = next_spears = next_spikes = 0; angry_until = 0; last_act = -1;
    next_attack = now_s() + 7; next_scream = now_s() + 14; next_harden = now_s() + 25;
    next(COMING);
    doit(ARISE);
    send_state(1);
    announce("The Ymir Founding Titan is here!");
}
static void escapes(void) { if (!ymir_here() || !root) { remove_him(); return; } tell("The Ymir Founding Titan fades away into sand and light!"); sandy(18); loose(); phase = ENDED; phase_at = now_s(); act = -1; flags = leads = 0; kit_go(&passage, 5, shown); }
void ymir_dismiss(void) { if (!am_host || !phase) return; net_msg(1, 0, "ymir", "ii", OP_GONE, 0); escapes(); }
void ymir_weaken(int percent)
{
    if (!am_host || phase != BATTLE) { note("Not now: she can't be hurt"); return; }
    health = fmaxf(1, health * (100 - percent) / 100);
    part01 = health / most_; soon = 1;
    note("The Ymir Founding Titan lost %d%% of his health", percent);
}

static int head_of(int actor, V3 *head)
{
    int i = actor > 0 ? person_of(actor) : -1;
    if (i < 0) return 0;
    if (people[i].mine) return my_head(head, 0);
    *head = people[i].head;
    return people[i].seen;
}
/// The floor under her. It is looked for between her feet, below her body.
static float floor_here(V3 p, float near) { float y; return ground((V3){ p.x, near + 6, p.z }, 80, near, &y) ? y : near; }
static float wait_(float a, float b) { return rnd(a, b) / quick(); }
static void find(double t)
{
    if (t < next_target) return;
    next_target = t + .5;
    float whole = whole_(), near = 1e9f;
    if (health > 0 && fabsf(whole - most_) > 1) { health = fmaxf(1, health * whole / most_); most_ = whole; soon = 1; }
    int on = 0;
    target = -1;
    for (int i = 0; i < people_n; i++) {
        V3 h;
        if (!(people[i].mine || people[i].has_mod) || !head_of(people[i].actor, &h) || in_arena(h) || (people[i].mine && dead_or_grabbed())) continue;
        float far = flat(h, pos), up = h.y - pos.y, d = far - (people[i].actor == angry_at && t < angry_until ? 40 : 0);
        if (far < 22 && up > (down() ? 18 : 32) && up < 92) on = 1;
        if (d < near) { near = d; target = people[i].actor; }
    }
    climbs = on ? climbs + .5f : fmaxf(0, climbs - .25f);    // how long somebody has been up there
    hunting = target >= 0 && (near < FORGETS || t < last_hurt + 10);
}
static void goes(V3 there, float far, float stop, float dt)
{
    float want = yaw_of(vsub(there, pos)), off = angle_to(yaw, want);
    if (far > 8) yaw = towards(yaw, want, TURNS_BY * quick() * dt);
    if (far > stop && fabsf(off) < 50) { flags = WALKS; pos = ways_step(pos, vadd(pos, vmul(ahead(yaw), fminf(SPEED * quick() * dt, far - stop)))); }
    else if (fabsf(off) > 12 && far > 8) flags = TURNS;
}
static int can[16], cans;
static void may(int what, int chance) { if (what == last_act) chance = (chance + 1) / 2; for (; chance > 0 && cans < 16; chance--) can[cans++] = what; }
static void hunts(double t, float dt)
{
    V3 h = { 0, 0, 0 };
    int have = head_of(target, &h) && hunting;
    float far = have ? flat(h, pos) : 1e9f, high = have ? h.y - pos.y : 0, to = have ? angle_to(yaw, yaw_of(vsub(h, pos))) : 0, at = act_time();
    flags = 0;
    if (act >= 0) {                                          // she still turns a little while she lifts her arm
        if (have && ((act >= REACHL && act <= PALM && at < 1) || (act == SPEARS && at < THROW_AT - .4f))) yaw = towards(yaw, yaw + to, TURNS_BY * dt);
        return;
    }
    if (!have) {
        if (t > next_way) { next_way = t + 25; roam = vadd(home, (V3){ rnd(-70, 70), 0, rnd(-70, 70) }); }
        goes(roam, flat(roam, pos), 9, dt);
        return;
    }
    if (t > next_scream && climbs > 1.6f) { climbs = 0; next_scream = t + pick(13, 22) / quick(); doit(SCREAM); return; }
    if (t > next_harden && plate01 <= 0 && part01 < .92f && (climbs > .4f || t < last_hurt + 3)) { next_harden = t + pick(45, 75); doit(HARDEN); announce("A plate of bone grows over her nape! Break it, or cut her ankles"); return; }
    if (t > next_attack) {
        int front = fabsf(to) < 40;                          // to: + = to her right
        cans = 0;
        if (far < 24 && high < 30) { may(STOMP, 4); may(SPIKES, t > next_spikes ? 3 : 0); may(to > 0 ? SWEEPR : SWEEPL, 1); }
        else if (far < 60 && high < 28 && fabsf(to) < 75) {
            if (to > -20) may(SWEEPR, 2);
            if (to < 20) may(SWEEPL, 2);
            if (front) may(PALM, 4);
            may(SPIKES, t > next_spikes ? 4 : 0);
        } else if (far < 60 && high >= 28 && high < 96 && fabsf(to) < 60) { may(REACHL, to < 12 ? 3 : 0); may(REACHR, to > -12 ? 3 : 0); may(SCREAM, t > next_scream ? 2 : 0); }
        if (far > 40 && far < 150 && high < 40 && t > next_spikes) may(SPIKES, 3);
        if (far > 55 && far < 320 && front && t > next_spears) may(SPEARS, far > 95 ? 6 : 3);
        if (cans) {
            int b = can[rolls(cans)];
            if (b == SPEARS) next_spears = t + wait_(7, 11);
            if (b == SPIKES) next_spikes = t + wait_(9, 14);
            if (b == SCREAM) next_scream = t + wait_(14, 20);
            last_act = b; doit(b); next_attack = t + lasts[b] / rate + (mad() && hard_() && rolls(5) < 3 ? .1f : wait_(.4f, 1.3f) * pick(1, 1.7f));
            if (!rolls(4)) say_voice(V_SIGH);
            return;
        }
    }
    goes(h, far, 40, dt);
}
static void breaks(int broken) { plate01 = 0; soon = 1; if (broken) announce("The bone over her nape is broken!"); }      // everyone sees it break when the next message says so
static void lead(float dt)
{
    double t = now_s();
    ways_who = 8; pos = kit_apart(5, pos, dt);
    if (!leads) { leads = 1; health = part01 * most_; home = pos; next_attack = t + 3; next_scream = t + 10; next_harden = t + 20; plate_until = t + PLATE_FOR; safe_from = 0; climbs = 0; ways_who = 8; ways_clear(); }
    if (act >= 0 && t - act_at > (act == DOWN ? lasts[DOWN] + HELD : lasts[act] / rate)) {
        int done = act;
        act = -1; soon = 1;
        if (done == DOWN) { safe_from = t + SAFE; next_attack = t + 1; }
    }
    if (phase == COMING) { if (act < 0) next(BATTLE); }
    else if (phase == BATTLE) { find(t); hunts(t, dt); }
    if (plate01 > 0 && t > plate_until) breaks(0);
    pos.y += clampf(floor_here(pos, pos.y) - pos.y, -8 * dt, 8 * dt);
    if (t > next_full) { next_full = t + 3; send_state(1); } else if (t > next_send || soon) send_state(soon);
}

static void won(void);
/// Somebody hit her. limb: 0 1 legs, 2 nape, 3 4 arms, -1 the rest.
static void damage(int limb, float amount, int who)
{
    double t = now_s();
    if (phase != BATTLE || !(amount > 0) || limb > 4) return;
    last_hurt = t; angry_at = who; angry_until = t + 5; soon = 1;
    if (limb == 2) {
        if (!nape_open()) return;
        if (plate01 > 0) { plate01 = fmaxf(0, plate01 - amount / (most_ * PLATE_PART)); if (plate01 <= 0) breaks(1); return; }      // first the plate has to go
        int calm = !mad();
        if (!down()) amount *= STANDING;
        health -= amount; part01 = fmaxf(0, health / most_);
        if (health > 0) { if (calm && mad()) { say_voice(V_SCREAM); announce("The Ymir Founding Titan moves faster now, and the bones come twice!"); } else if (t > next_grunt) { next_grunt = t + rnd(8, 14); say_voice(V_HURT); } return; }
        next(ENDED); doit(KILLED); send_state(1);
        announce("The Ymir Founding Titan is beaten!");
        won();
        return;
    }
    if ((limb != 0 && limb != 1) || down() || t < safe_from) return;
    worn += amount / ankles();
    if (worn >= 1) { worn = 0; if (plate01 > 0) breaks(1); doit(DOWN); say_voice(V_HURT); announce("Her ankles give way! Cut her nape!"); send_state(1); return; }
    if (t > next_grunt) { next_grunt = t + rnd(9, 15); say_voice(V_HURT); }
}

// ---- messages ----

int ymir_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    static double spikes_at, spears_at;
    if (!il2_text_is(d[0], "ymir")) return 0;
    if (!IS(1, "Int32") || n < 3) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == OP_STATE) {
        if (!host || am_host || t < quiet || kit_going(&passage) || !IS(2, "Single[]") || il2_count(d[2]) < NUMBERS || !ok) return 1;
        float f[NUMBERS];
        memcpy(f, il2_items(d[2]), sizeof f);
        for (int i = 0; i < NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int p = (int)f[1], a = (int)f[6];
        if (p <= OFF || p > ENDED || a < -1 || a >= MOVES || (p == ENDED && !phase)) return 1;
        int dies = p == ENDED && phase != ENDED;
        if (!unpack()) return 1;
        if (!phase) { clear(); shown = (V3){ f[2], f[3], f[4] }; syaw = fmodf(f[5], 360); }
        pos = (V3){ f[2], f[3], f[4] }; yaw = fmodf(f[5], 360);
        double at = t - fmaxf(0, f[7]);
        if (a != act || (a >= 0 && fabs(at - act_at) > .5)) { if (a != act || at > act_at + 1) cues = 0; act = a; act_at = at; }
        part01 = clamp01(f[8]); flags = (int)f[9]; target = (int)f[10]; hunting = target >= 0;
        worn = f[11]; rate = clampf(f[12], .5f, 1.5f); plate01 = clamp01(f[13]); phase_at = t - f[14]; most_ = fmaxf(1, f[15]);
        phase = p; heard = t; leads = 0;
        if (dies) won();
    } else if (op == OP_HIT) {
        if (am_host && IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && net_few(from, NET_HITS, 6, .3)) damage(UNBOX(d[2], int32_t), UNBOX(d[3], float), from);
    } else if (op == OP_GONE) { if (host && !am_host && phase) escapes(); }
    else if (op == OP_VOICE) { if (IS(2, "Int32") && phase) { int v = UNBOX(d[2], int32_t); if (v >= 0 && v < VOICES && (v == V_KILL || host)) speaks(v); } }
    else if (op == OP_SPIKES || op == OP_SPEARS) {
        int spikes = op == OP_SPIKES;
        if (host && !am_host && phase == BATTLE && IS(2, "Int32") && IS(3, "Vector3") && IS(4, "Vector3") && IS(5, "Int32") && (!spikes || IS(6, "Single")) && t > (spikes ? spikes_at : spears_at)) {
            V3 a = UNBOX(d[3], V3), b = UNBOX(d[4], V3);
            int many = UNBOX(d[5], int32_t);
            float warn = spikes ? UNBOX(d[6], float) : 0;
            if (!isfinite(a.x + a.y + a.z + b.x + b.y + b.z + warn) || vlen(a) > 1e4f || vlen(b) > 1e4f || warn > 5) return 1;
            if (spikes) { spikes_at = t + .5; grows(UNBOX(d[2], int32_t), a, b, many < 1 ? 1 : many > 18 ? 18 : many, fmaxf(.8f, warn)); }
            else { spears_at = t + .5; hurls(UNBOX(d[2], int32_t), a, b, many < 1 ? 1 : many > 8 ? 8 : many); }
        }
    }
    return 1;
}

// ---- what everyone sees and hears ----

static void speaks(int what) { kit_say(SAYS, what, playing >= 0 ? key_at(HEAD) : vup(shown, 70), what == V_SCREAM ? 320 : 150); }
static void dust(V3 p, float wide, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(vadd(p, vmul(ahead(i * 360.f / n), wide * .3f)), .5f), vup(vmul(ahead(i * 360.f / n), wide), 1), 1.4f, 2, wide * .4f, 0); }
static void debris(V3 p, int n, float how) { for (n = quality_much(n); n > 0; n--) beast_bit(M_BROCK, vup(vadd(p, vmul(rball(), 3)), 1), vup(vmul(rball(), how), how), 2.2f, rnd(.3f, 1.2f), .05f, 1); }
static int cue(int n, double when) { double t = now_s() - act_at; if (t < when || cues >> n & 1) return 0; cues |= 1 << n; return t < when + 1; }
static void won(void) { phase_at = now_s(); sfx("death", shown, 1, 200, .8f); extra_boss_nape(nape(), shown.y); pr_won_boss("ymir", "Ymir Founding Titan"); loose(); }
#define WHITE_ 0xF4F0E6C8u
#define SAND_ 0xD8CCAEC4u
#define DARK_ 0x8E826CB4u
static unsigned lit(float a) { return 0xFFF2C800u | (unsigned)clampf(a * 255, 0, 255); }
/// Fine sand that runs off her.
static void sandy(int n)
{
    if (playing < 0) return;
    n = quality_much(n);
    for (int i = 0; i < n; i++) {
        const Cap *c = &caps[rolls(caps_n)];
        V3 p = bone_point(c->bone, vlerp(c->a, c->b, rnd(0, 1))), away = vunit(rball());
        away.y *= .3f;
        air_smoke(vadd(p, vmul(away, c->r)), vup(vmul(away, rnd(2, 6)), -4), rnd(7, 13), rnd(1.6f, 2.8f), i % 3 ? SAND_ : WHITE_);
    }
}
static void glow(V3 at, float life, float from, float to, unsigned colour) { air_add(&(Air){ AIR_GLOW, 1, at, (V3){ 0, 0, 0 }, life, from, to, 0, 0, 0, colour }); }
/// A ring of light and sand that runs away from her.
static void ring(V3 p, float how)
{
    glow(vup(p, 30), 1.6f, 60 * how, 130 * how, lit(.6f));
    wave(p, 0, 95 * how, 1);
    int n = quality_much(20);
    for (int i = 0; i < n; i++) {
        V3 d = ahead(i * 360.f / n + rnd(-8, 8));
        air_smoke(vup(vadd(p, vmul(d, 12)), 2), vup(vmul(d, 38 * how), 2), 18 * how, 2.8f, i % 2 ? WHITE_ : SAND_);
        air_smoke(vup(vadd(p, vmul(d, 9)), rnd(6, 60)), vup(vmul(d, 5), 5), 24 * how, 3.6f, i % 2 ? SAND_ : WHITE_);
    }
}

static void sample(int m, float time, Q4 *to, V3 *hip)
{
    const Move *o = &moves[m];
    float f = clampf(time * fps, 0, o->n - 1.001f), k;
    int a = (int)f, size = 20 + bones * 8;
    k = f - a;
    const float *ha = (const float *)(o->f + a * size), *hb = (const float *)(o->f + (a + 1) * size);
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
        if (p < 0) { w_[i].at = vadd(shown, qrot(r, hip_now)); w_[i].q = qmul(r, q_now[i]); }
        else { w_[i].at = vadd(w_[p].at, qrot(w_[p].q, rest[i].at)); w_[i].q = qmul(w_[p].q, q_now[i]); }
    }
}
/// Which move she makes now, and where in it (-1 = by its own clock).
static int now_move(float *at)
{
    *at = -1;
    if (act >= 0) { *at = clock_of(act, act_time()); return act; }
    return flags & WALKS ? WALK : flags & TURNS ? TURN : IDLE;
}
static void pose(float dt)
{
    float at;
    int m = now_move(&at), skips = m == playing && at >= 0 && fabsf(fminf(at, moves[m].ends) - move_time) > .5f + dt;
    double t = now_s();
    if (m != playing || skips) {
        if (playing < 0) { before = -1; blend_at = -9; blend_for = .01f; }
        else {
            int still = t - blend_at < blend_for;
            memcpy(q_was, q_now, sizeof q_was); hip_was = hip_now;
            before = still || skips || !moves[playing].loop ? -1 : playing; old_time = move_time;
            blend_for = act < 0 ? .9f : .5f; blend_at = t;
        }
        if (m != playing) move_time = 0;
        playing = m;
    }
    float ends = moves[m].ends, mix = clamp01((float)(t - blend_at) / fmaxf(.01f, blend_for));
    mix = mix * mix * (3 - 2 * mix);
    move_time = at >= 0 ? fminf(at, ends) : move_time + dt * (m == WALK ? quick() * PACE : m == IDLE && mad() ? 1.3f : 1);
    move_time = moves[m].loop ? fmodf(move_time, ends) : fminf(move_time, ends);
    if (mix < 1 && before >= 0) { old_time = fmodf(old_time + dt, moves[before].ends); sample(before, old_time, q_was, &hip_was); }
    sample(m, move_time, q_now, &hip_now);
    if (mix < 1) { hip_now = vlerp(hip_was, hip_now, mix); for (int i = 0; i < bones; i++) q_now[i] = mixed(q_was[i], q_now[i], mix); }
    place_bones(0);
}

// ---- the skin, the way the game does it itself ----

static void *k_mesh, *k_v3, *k_v2, *k_v4, *k_bw, *k_m4, *k_int, *k_tr, *k_mat, *m_new, *m_sv, *m_sn, *m_su, *m_stg, *m_sbw, *m_sbp, *m_sub, *m_tri, *m_bounds, *m_smesh, *m_sbones, *m_sroot, *m_smats, *t_smr;
static int skin_init(void)
{
    void *smr = il2_class("UnityEngine", "SkinnedMeshRenderer"), *re = il2_class("UnityEngine", "Renderer"), *me = k_mesh = il2_class("UnityEngine", "Mesh");
    k_v3 = il2_class("UnityEngine", "Vector3"); k_v2 = il2_class("UnityEngine", "Vector2"); k_v4 = il2_class("UnityEngine", "Vector4"); k_bw = il2_class("UnityEngine", "BoneWeight"); k_m4 = il2_class("UnityEngine", "Matrix4x4");
    k_int = il2_class("System", "Int32"); k_tr = il2_class("UnityEngine", "Transform"); k_mat = il2_class("UnityEngine", "Material");
    m_new = il2_method(me, ".ctor", 0, 0); m_sv = il2_method(me, "set_vertices", 1, 0); m_sn = il2_method(me, "set_normals", 1, 0); m_su = il2_method(me, "set_uv", 1, 0); m_stg = il2_method(me, "set_tangents", 1, 0);
    m_sbw = il2_method(me, "set_boneWeights", 1, 0); m_sbp = il2_method(me, "set_bindposes", 1, 0); m_sub = il2_method(me, "set_subMeshCount", 1, 0); m_tri = il2_method(me, "SetTriangles", 2, "Int32[],Int32"); m_bounds = il2_method(me, "set_bounds", 1, 0);
    m_smesh = il2_method(smr, "set_sharedMesh", 1, 0); m_sbones = il2_method(smr, "set_bones", 1, 0); m_sroot = il2_method(smr, "set_rootBone", 1, 0); m_smats = il2_method(re, "set_sharedMaterials", 1, 0);
    t_smr = smr ? il2_held(il2_hold(il2_type(smr))) : 0;
    used_n = 0;
    used[used_n++] = key[HIPS];                              // only the bones that hold some skin
    for (int i = 0; i < verts_n; i++) for (int k = 0; k < 4 && verts[i].w[k]; k++) { int j = 0; while (j < used_n && used[j] != verts[i].b[k]) j++; if (j == used_n) used[used_n++] = verts[i].b[k]; }
    return k_mesh && k_v3 && k_v2 && k_v4 && k_bw && k_m4 && k_int && k_tr && k_mat && m_new && m_sv && m_sn && m_su && m_stg && m_sbw && m_sbp && m_sub && m_tri && m_bounds && m_smesh && m_sbones && m_sroot && m_smats && t_smr;
}
static int bone_no(int b) { for (int i = 0; i < used_n; i++) if (used[i] == b) return i; return 0; }
static void give(void *mesh, void *method, void *array) { void *a[] = { array }; if (array) il2_call(method, mesh, a); }

static void *skin_mesh(const Vert *verts, int verts_n, int parts, const uint16_t *own, int own_n)
{
    void *m = il2_new(k_mesh), *arr;
    if (!m) return 0;
    uint32_t h = il2_hold(m);
    int n = verts_n;
    il2_call(m_new, m, 0);
    if ((arr = il2_array(k_v3, n))) { V3 *v = (V3 *)il2_items(arr); for (int i = 0; i < n; i++) v[i] = verts[i].v; give(m, m_sv, arr); }
    if ((arr = il2_array(k_v3, n))) { V3 *v = (V3 *)il2_items(arr); for (int i = 0; i < n; i++) v[i] = verts[i].n; give(m, m_sn, arr); }
    if ((arr = il2_array(k_v2, n))) { float *v = (float *)il2_items(arr); for (int i = 0; i < n; i++) memcpy(v + i * 2, verts[i].uv, 8); give(m, m_su, arr); }
    if ((arr = il2_array(k_v4, n))) { float *v = (float *)il2_items(arr); for (int i = 0; i < n; i++) memcpy(v + i * 4, verts[i].t, 16); give(m, m_stg, arr); }
    if ((arr = il2_array(k_bw, n))) {
        struct { float w[4]; int b[4]; } *v = (void *)il2_items(arr);
        for (int i = 0; i < n; i++) for (int k = 0; k < 4; k++) { v[i].w[k] = verts[i].w[k] / 255.f; v[i].b[k] = verts[i].w[k] ? bone_no(verts[i].b[k]) : 0; }
        bw_sort(il2_items(arr), n); give(m, m_sbw, arr);
    }
    if ((arr = il2_array(k_m4, used_n))) {
        float *f = (float *)il2_items(arr);                  // column after column
        for (int i = 0; i < used_n; i++, f += 16) for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) f[c * 4 + r] = r == 3 ? c == 3 : binds[used[i]].m[r][c];
        give(m, m_sbp, arr);
    }
    void *a[] = { &parts };
    il2_call(m_sub, m, a);
    for (int k = 0; k < parts; k++) if ((arr = il2_array(k_int, own ? own_n : tris[k].n))) { int *t = (int *)il2_items(arr); if (!own) for (int i = 0; i < tris[k].n; i++) t[i] = tris[k].t[i]; void *b[] = { arr, &k }; il2_call(m_tri, m, b); }
    float box[6] = { 0, 0, 0, 135, 135, 135 };                  // around her hips, however she moves
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}

static void *texture_of(int i)
{
    const unsigned char *p = ymirtex_bin;
    for (int k = 0; k < i; k++) p += 16 + ((const int *)p)[3];
    const int *h = (const int *)p;
    int w = h[0], hi = h[1], bytes = h[3];
    p += 16;
    if (quality() == 0 && w > 512) { bytes -= w * hi / 2; p += w * hi / 2; w /= 2; hi /= 2; }
    void *t = texture_small(p, bytes, w, hi, h[2]);
    if (t) texture_slant(t, 4);
    return t;
}
static void *picture_of(int i)
{
    void *m = il2_held(look_mat[i]), *t = il2_held(look_tex[i]), *base;
    if (il2_alive(m)) return m;
    if (!il2_alive(t)) { if (!(t = texture_of(i))) return 0; il2_drop(look_tex[i]); look_tex[i] = il2_hold(t); }
    int lit = (m = shader_material("Standard")) != 0;
    if (!m && (!(base = paint_of(M_BSPARK)) || !(m = material_like(base)))) return 0;
    uint32_t h = il2_hold(m);
    material_picture(m, t, 0, 1);
    if (lit) {
        static void *m_float, *m_key, *m_tex2;
        if (!m_float) { void *k = il2_class("UnityEngine", "Material"); m_float = il2_method(k, "SetFloat", 2, "String,Single"); m_key = il2_method(k, "EnableKeyword", 1, 0); m_tex2 = il2_method(k, "SetTexture", 2, "String,Texture"); }
        float shine = i == 0 ? .4f : i == 1 ? .3f : .22f;
        void *a[] = { il2_str("_Glossiness"), &shine };
        if (m_float) il2_call(m_float, m, a);
        if (i < 2 && quality() > 1 && m_key && m_tex2) {
            void *b = il2_held(bump_tex[i]);
            if (!il2_alive(b) && (b = texture_of(3 + i))) { il2_drop(bump_tex[i]); bump_tex[i] = il2_hold(b); }
            void *c[] = { il2_str("_BumpMap"), b }, *d[] = { il2_str("_NORMALMAP") };
            if (il2_alive(b)) { il2_call(m_tex2, m, c); il2_call(m_key, m, d); }
        }
    }
    il2_drop(look_mat[i]);
    look_mat[i] = h;
    return m;
}
// ---- her bones: two simple shapes made here, the same as on PC ----

#define THICK .085f                                          // half as wide as this part of its length
static void strip_(Vert *v, float across, float along) { v->uv[0] = (904 + across * 112) / 1024; v->uv[1] = 1 - (606 + along * 408) / 1024; }      // where the picture has plain bone
static void *plain_mesh(Vert *v, int n, const uint16_t *t, int tn)
{
    for (int i = 0; i < n; i++) v[i].n = (V3){ 0, 0, 0 };
    for (int i = 0; i < tn; i += 3) { V3 a = v[t[i]].v, x = vsub(v[t[i + 1]].v, a), y = vsub(v[t[i + 2]].v, a), c = { x.y * y.z - x.z * y.y, x.z * y.x - x.x * y.z, x.x * y.y - x.y * y.x }; for (int k = 0; k < 3; k++) v[t[i + k]].n = vadd(v[t[i + k]].n, c); }
    void *m = il2_new(k_mesh), *arr;
    if (!m) return 0;
    uint32_t h = il2_hold(m);
    il2_call(m_new, m, 0);
    if ((arr = il2_array(k_v3, n))) { V3 *p = (V3 *)il2_items(arr); for (int i = 0; i < n; i++) p[i] = v[i].v; give(m, m_sv, arr); }
    if ((arr = il2_array(k_v3, n))) { V3 *p = (V3 *)il2_items(arr); for (int i = 0; i < n; i++) p[i] = vunit(v[i].n); give(m, m_sn, arr); }
    if ((arr = il2_array(k_v2, n))) { float *p = (float *)il2_items(arr); for (int i = 0; i < n; i++) memcpy(p + i * 2, v[i].uv, 8); give(m, m_su, arr); }
    if ((arr = il2_array(k_v4, n))) { float *p = (float *)il2_items(arr); for (int i = 0; i < n; i++) { p[i * 4] = 0; p[i * 4 + 1] = 1; p[i * 4 + 2] = 0; p[i * 4 + 3] = -1; } give(m, m_stg, arr); }
    if ((arr = il2_array(k_int, tn))) { int *p = (int *)il2_items(arr), zero = 0; for (int i = 0; i < tn; i++) p[i] = t[i]; void *b[] = { arr, &zero }; il2_call(m_tri, m, b); }
    float box[6] = { 0, 0, 0, 6, 6, 6 };
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}
/// A bent spike of bone, one metre long, that stands on its thick end.
static void *shard_make(void)
{
    enum { SIDES = 7, RINGS = 6, N = (SIDES + 1) * RINGS + 1 };
    Vert v[N];
    uint16_t t[SIDES * (RINGS - 1) * 6 + SIDES * 3];
    int k = 0, n = 0;
    memset(v, 0, sizeof v);
    for (int r = 0; r < RINGS; r++) {
        float h = r / (float)RINGS, w = THICK * (1 - .8f * h) * (r == 1 ? 1.12f : r == 3 ? .92f : 1), bend = .075f * h * h;
        for (int s = 0; s <= SIDES; s++, k++) {
            float a = s * 6.2832f / SIDES, rough = 1 + .16f * sinf((s % SIDES) * 2.7f + r * 1.9f);
            v[k].v = (V3){ cosf(a) * w * rough, h * 1.12f - .12f, sinf(a) * w * rough + bend }; strip_(&v[k], fabsf(s * 2.f / SIDES - 1), 1 - h * .95f);
        }
    }
    v[k].v = (V3){ 0, 1, .085f }; strip_(&v[k], .5f, .02f);
    for (int r = 0; r < RINGS - 1; r++) for (int s = 0; s < SIDES; s++) { int a = r * (SIDES + 1) + s, b = a + SIDES + 1; t[n++] = a; t[n++] = b; t[n++] = a + 1; t[n++] = a + 1; t[n++] = b; t[n++] = b + 1; }
    for (int s = 0; s < SIDES; s++) { int a = (RINGS - 1) * (SIDES + 1) + s; t[n++] = a; t[n++] = k; t[n++] = a + 1; }
    return plain_mesh(v, N, t, n);
}
/// The plate that covers her nape.
static void *plate_make(void)
{
    enum { W = 9, H = 7 };
    Vert v[W * H];
    uint16_t t[(W - 1) * (H - 1) * 6];
    int n = 0;
    memset(v, 0, sizeof v);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float a = x * 2.f / (W - 1) - 1, b = y * 2.f / (H - 1) - 1, edge = fmaxf(fabsf(a), fabsf(b)), ridge = (1 - fabsf(a)) * .55f + (y % 2 ? 0 : .22f) * (1 - edge);
        v[y * W + x].v = (V3){ a * 4.6f * (1 - .28f * b * b), b * 4.1f + .35f * fabsf(a), -1.15f - ridge + 1.5f * a * a + .7f * b * b + (edge > .99f ? 1.6f : 0) };
        strip_(&v[y * W + x], fabsf(a), .1f + .8f * (b * .5f + .5f));
    }
    for (int y = 0; y < H - 1; y++) for (int x = 0; x < W - 1; x++) { int a = y * W + x, b = a + W; t[n++] = a; t[n++] = b; t[n++] = a + 1; t[n++] = a + 1; t[n++] = b; t[n++] = b + 1; }
    return plain_mesh(v, W * H, t, n);
}
#define AWAY ((V3){ 0, -5000, 0 })                           // where the bones wait that nobody sees
static void hide(uint32_t h) { void *tr = go_transform(il2_held(h)); if (tr) game_place(tr, AWAY, qturn(0, 0, 0)); }
/// All the bones she will ever need, hidden: nothing new is made while she fights.
static void bones_make(void)
{
    void *a = shard_make(), *b;
    if (!a) return;
    drop(&shard_mesh); shard_mesh = il2_hold(a);
    b = plate_make();
    if (b) { drop(&plate_mesh); plate_mesh = il2_hold(b); }
    int layer = hook_layer();
    for (int i = 0; i < MOST; i++) {
        void *o = thing("DoggoLeveling_YmirBone", 0, AWAY, il2_held(shard_mesh), picture_of(1)), *tr = go_transform(o);
        drop(&shards[i].go); memset(&shards[i], 0, sizeof shards[i]);
        if (!tr) continue;
        shards[i].go = il2_hold(o);
        boss_bar(tr, (V3){ 0, .02f, 0 }, (V3){ 0, .55f, .02f }, THICK * .80f, layer);      // your hooks hold on it
        boss_bar(tr, (V3){ 0, .55f, .025f }, (V3){ 0, .93f, .07f }, THICK * .38f, layer);
    }
    void *o = thing("DoggoLeveling_YmirSpear", 0, AWAY, il2_held(shard_mesh), picture_of(1));
    drop(&held); held = o ? il2_hold(o) : 0;
    o = b ? thing("DoggoLeveling_YmirPlate", 0, AWAY, il2_held(plate_mesh), picture_of(1)) : 0;
    drop(&plate); plate = o ? il2_hold(o) : 0;
}
static int build(void)
{
    if (il2_alive(il2_held(root))) return 1;
    for (int i = 0; i < PARTS; i++) if (!picture_of(i)) return 0;
    void *m = il2_held(mesh_);
    if (!il2_alive(m)) { if (!skin_init() || !(m = skin_mesh(verts, verts_n, PARTS, 0, 0))) return 0; il2_drop(mesh_); mesh_ = il2_hold(m); }
    ape_borrow();
    il2_drop(root); root = 0;
    void *go = thing("DoggoLeveling_YmirTitan", 0, shown, 0, 0), *tr = go_transform(go);
    if (!go) return 0;
    root = il2_hold(go);
    game_place(tr, shown, qturn(0, syaw, 0));
    uint32_t trs[BONES] = { 0 };
    for (int i = 0; i < used_n; i++) {
        void *o = thing("bone", tr, (V3){ 0, 0, 0 }, 0, 0), *bt = go_transform(o);
        il2_drop(bone_go[i]);
        bone_go[i] = bt ? il2_hold(bt) : 0;
        if (bt) { game_place(bt, w_[used[i]].at, w_[used[i]].q); trs[i] = il2_hold(bt); }
    }
    void *o = thing("skin", tr, (V3){ 0, 0, 0 }, 0, 0), *r = o ? game_add(o, t_smr) : 0, *l = il2_alive(r) ? il2_array(k_mat, PARTS) : 0, *b = l ? il2_array(k_tr, used_n) : 0;
    if (b) {
        for (int k = 0; k < PARTS; k++) il2_items(l)[k] = picture_of(k);
        for (int i = 0; i < used_n; i++) il2_items(b)[i] = il2_held(trs[i]);
        void *a[] = { l }, *c[] = { b }, *d[] = { il2_held(trs[0]) }, *e[] = { il2_held(mesh_) };
        il2_call(m_smats, r, a); il2_call(m_sbones, r, c); il2_call(m_sroot, r, d); il2_call(m_smesh, r, e);
        il2_drop(skin_r);
        skin_r = il2_hold(r);
    }
    for (int i = 0; i < used_n; i++) il2_drop(trs[i]);
    int layer = hook_layer();
    for (int i = 0; i < caps_n; i++) {
        void *t = thing("touch", 0, w_[caps[i].bone].at, 0, 0);
        il2_drop(joint[i]);
        joint[i] = t ? il2_hold(go_transform(t)) : 0;
        if (!t) continue;
        tr_under(go_transform(t), tr);
        boss_bar(go_transform(t), caps[i].a, caps[i].b, caps[i].r, layer);
    }
    bones_make();
    say("the Ymir Founding Titan is built: %d bones, %d corners", used_n, verts_n);
    return 1;
}
/// Beaten, she goes down into her own sand: so deep she is.
static float sinks_(float over) { return over < 4.6f ? 0 : 56 * powf(clamp01((over - 4.6f) / (OVER_FOR - 5.4f)), 1.25f); }
static void draw(void)
{
    void *tr = go_transform(il2_held(root));
    if (!tr) return;
    float over = phase == ENDED && !kit_going(&passage) ? (float)(now_s() - phase_at) : -1, big = over >= 0 ? 1 : kit_size(&passage, -1, OVER_FOR), was_big = drawn_big;
    float rise = clamp01(act_time() / 3.4f), low = over >= 0 ? sinks_(over) : act == ARISE ? 34 * (1 - rise * rise * (3 - 2 * rise)) : kit_sinks(5, -1, OVER_FOR);
    V3 foot = vup(shown, -low);
    drawn_big = big;
    game_place(tr, foot, qturn(0, syaw, 0));
    if (big != was_big) game_scale(tr, (V3){ big, big, big });
#define DRAWN(p) (big == 1 && low == 0 ? (p) : vadd(foot, vmul(vsub(p, shown), big)))
    for (int i = 0; i < caps_n; i++) { void *j = il2_held(joint[i]); if (il2_alive(j)) game_place(j, DRAWN(w_[caps[i].bone].at), w_[caps[i].bone].q); }
    for (int i = 0; i < used_n; i++) { void *b = il2_held(bone_go[i]); if (il2_alive(b)) game_place(b, DRAWN(w_[used[i]].at), w_[used[i]].q); }
#undef DRAWN
}

// ---- me ----

static void got_me(void)
{
    if (dead_or_grabbed() || inside() || now_s() < safe_until || !ymir_here()) return;
    safe_until = now_s() + 8;
    say_voice(V_KILL);
    kit_kills("The Ymir Founding Titan got you", B_YMIR);
}
/// How far this line is from one of her touch shapes. 0 = it touches.
static float from_cap(int c, V3 a, V3 b, V3 *at)
{
    float best = 1e9f;
    V3 p = bone_point(caps[c].bone, caps[c].a), l = vsub(bone_point(caps[c].bone, caps[c].b), p);
    for (int i = 0; i <= 4; i++) {
        V3 s = vlerp(a, b, i * .25f), on = vadd(p, vmul(l, clamp01(vdot(vsub(s, p), l) / fmaxf(1e-6f, vdot(l, l)))));
        float d = vdist(s, on) - caps[c].r;
        if (d < best) { best = d; if (at) *at = vadd(on, vmul(vunit(vsub(s, on)), caps[c].r)); }
    }
    return best;
}
static void throw_back(V3 me, V3 from, float how) { V3 away = vsub(me, from); away.y = 0; shoved = vadd(vmul(vunit(away), how), (V3){ 0, how * .3f, 0 }); }
static float to_line(V3 p, V3 a, V3 b) { V3 l = vsub(b, a); return vdist(p, vadd(a, vmul(l, clamp01(vdot(vsub(p, a), l) / fmaxf(1e-6f, vdot(l, l)))))); }
static float mixf(float a, float b, float k) { return a + (b - a) * clamp01(k); }
/// How far I am from this hand or foot of her.
static int under(int b, int k) { while (b > k) b = rest[b].parent; return b == k; }      // the fingers belong to the hand
static float from_part(int part, V3 me, V3 feet)
{
    float best = 1e9f;
    for (int c = 0; c < caps_n; c++) if (under(caps[c].bone, key[part])) best = fminf(best, from_cap(c, me, feet, 0));
    return best < 1e8f ? best : to_line(key_at(part), me, feet) - 4;
}
static void catches(V3 me)
{
    V3 feet = vup(me, -1.4f);
    float t = act_time(), far = flat(me, shown), up = me.y - shown.y;
    double now = now_s();
    if (phase == COMING) {
        if (act == ARISE && t < .6f) { if (far < pick(28, 20) && up < 90) got_me(); else if (far < pick(180, 120) && now > flung_) { flung_ = now + 2; safe_until = fmax(safe_until, now + 1.5); kit_fling(me, shown, mixf(60, 14, (far - 20) / pick(160, 100))); } }
        return;
    }
    if (phase != BATTLE) return;
    if (act < 0) {                                           // under her feet while she walks
        if ((playing == WALK || playing == TURN) && up < 14 && (from_part(LFOOT, me, feet) < .2f || from_part(RFOOT, me, feet) < .2f)) got_me();
        return;
    }
    if (act == SCREAM) {                                     // it throws you off her and away, but it does not kill
        float r = (t - SCREAM_AT) * 95;
        if (t > SCREAM_AT && r < SCREAM_FAR + 20 && far < fminf(r + 6, SCREAM_FAR) && far > r - 40 && up < 130 && now > flung_) { flung_ = now + 3; safe_until = fmax(safe_until, now + 1.2); kit_fling(me, shown, pick(1.35f, 1) * mixf(62, 20, far / SCREAM_FAR)); tell("Her scream throws you away!"); }
        return;
    }
    EACH_BLOW {
        if (t < blows[i].from || t > blows[i].to + .3f) continue;
        if (t < blows[i].to && (from_part(blows[i].with - 2, me, feet) < (blows[i].with == LFOOT ? .8f : 1) || ((act == REACHL || act == REACHR) && from_part(blows[i].with, me, feet) < 3.2f))) { got_me(); return; }      // from the elbow or the knee down
        if (blows[i].down > 0 && t > blows[i].down && up < 11) {        // where it comes down nobody lives, and around it you fly
            V3 p = key_at(blows[i].with);
            float d = flat(me, p);
            if (d < CRUSH && t < blows[i].down + .2f) { got_me(); return; }
            if (d < 36 && now > shove_) { shove_ = now + .8; throw_back(me, p, mixf(32, 14, d / 36)); }
        }
    }
}
static int closest(V3 a, V3 b, float *away, V3 *at)
{
    int found = -1;
    *away = 1e9f; *at = a;
    if (playing < 0) return -1;
    for (int c = 0; c < caps_n; c++) { V3 p; float d = from_cap(c, a, b, &p); if (d < *away) { *away = d; found = caps[c].limb; *at = p; } }
    if (*away < 1) { V3 e = nape(); for (int i = 0; i <= 4; i++) if (vdist(vlerp(a, b, i * .25f), e) < 3.8f) { *away = 0; *at = vlerp(a, b, i * .25f); return 2; } }
    return found;
}
/// This part of her can be hurt just now. 0 1 her ankles, 2 her nape.
static int counts(int limb) { return limb == 2 ? nape_open() : (limb == 0 || limb == 1) && phase == BATTLE && !down(); }
static const char *where_(void) { return down() ? "Only her nape counts now" : "Only her nape and her ankles count"; }
static void hurt(int limb, float amount, V3 at, int blade)
{
    if (limb == 2 && plate01 > 0) { kit_dull(at); debris(at, 2, 6); tell("The bone over her nape: %.0f%% left", 100 * plate01); buzz(0, .7f, .1f); buzz(1, .7f, .1f); if (am_host) damage(limb, amount, my_actor); else net_msg(1, 0, "ymir", "iifv", OP_HIT, limb, (double)amount, at); return; }
    kit_cut(at, amount);
    if (limb == 2) { kit_struck(&life, syaw, shown, at, 5); tell("Her nape! %.0f", down() ? amount : amount * STANDING); buzz(0, 1, .2f); buzz(1, 1, .2f); }
    else if (!blade && !kit_spear_now) tell("%.0f", amount);
    if (am_host) damage(limb, amount, my_actor); else net_msg(1, 0, "ymir", "iifv", OP_HIT, limb, (double)amount, at);
}
/// What of her this line cuts, of all that can be hurt just now. -1: nothing. past: it goes into another part of her, and that does nothing.
static int hits(V3 a, V3 b, float reach, V3 *at, int *past)
{
    int found = -1;
    float best = reach;
    *at = a; *past = 0;
    if (playing < 0) return -1;
    for (int c = 0; c < caps_n; c++) {
        V3 p;
        float d = from_cap(c, a, b, &p);
        if (d < .05f) { if (!*past) *at = p; *past = 1; }
        if (caps[c].limb != 2 && counts(caps[c].limb) && d < best) { best = d; found = caps[c].limb; *at = p; }
    }
    if (counts(2)) { V3 e = nape(); for (int i = 0; i <= 4; i++) { V3 s = vlerp(a, b, i * .25f); float d = vdist(s, e) - NAPE_WIDE; if (d < (found == 2 || d <= 0 ? best : fminf(best, reach))) { best = d; found = 2; *at = s; } } }
    if (found >= 0) *past = 0;
    return found;
}
static void past_(V3 at) { static double again; kit_dull(at); if (now_s() < again) return; again = now_s() + 5; tell("%s", where_()); }
static void blades(void)
{
    for (int h = 0; h < 2 && phase == BATTLE; h++) {
        V3 e[5], at;
        int past;
        if (!blade_edge(h, e)) continue;
        int limb = hits(e[0], e[4], .2f, &at, &past);
        if (limb < 0) { if (past && blade_in(CUT_PAST, h)) past_(at); continue; }
        if (!blade_in(CUT_YMIR, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, limb == 2 && plate01 <= 0 ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(limb, force, at, 1);
    }
}
/// A thunder spear went off here: only close to her nape it does something.
void ymir_speared(V3 p, int amount)
{
    if (!(ymir_here() && phase == BATTLE) || vdist(p, nape()) > NAPE_WIDE + 3) return;
    if (counts(2)) hurt(2, amount, p, 0); else past_(p);
}
float ymir_bone(V3 p, int *bone)
{
    float best = 1e9f;
    for (int i = 0; i < bones; i++) { float d = vdist(p, w_[i].at); if (d < best) { best = d; *bone = i; } }
    return best;
}
int ymir_bone_at(int b, V3 *at, Q4 *turn) { if (b < 0 || b >= bones) return 0; *at = w_[b].at; *turn = w_[b].q; return 1; }

void ymir_thrown(V3 p, float reach, int amount)
{
    float away;
    V3 at;
    int past;
    if (!(phase == BATTLE) || now_s() < next_thrown) return;
    int limb = hits(p, p, fminf(reach, 6.f), &at, &past);
    if (limb < 0) { if (!past) closest(p, p, &away, &at); if (past || away <= reach) { next_thrown = now_s() + .4; past_(at); } return; }
    next_thrown = now_s() + .4;
    hurt(limb, amount, at, 0);
}
int ymir_touches(V3 p) { float away; V3 at; if (!ymir_here()) return 0; closest(p, p, &away, &at); return away < .5f; }
int ymir_aim(V3 from, V3 dir, float far, V3 *out)
{
    static const signed char spots[] = { NECK, LFORE, RFORE, LFOOT, RFOOT };
    float least = .8f;
    int found = 0;
    if (phase != BATTLE || playing < 0) return 0;
    for (int i = 0; i < 5; i++) {
        V3 p = i ? key_at(spots[i]) : nape(), w = vsub(p, from);
        if (vlen(w) > far || vdot(vunit(w), dir) < least) continue;
        least = vdot(vunit(w), dir); *out = p; found = 1;
    }
    return found;
}

// ---- spikes and spears ----

static unsigned seed_;
static float roll01(void) { seed_ = seed_ * 1664525u + 1013904223u; return (seed_ >> 16) / 65535.f; }
/// So turned that its long side points there.
static Q4 points(V3 way) { return qmul(qlook(way), qturn(90, 0, 0)); }
static int next_shard(void) { for (int i = 0; i < MOST; i++) if (shards[i].is == FREE && shards[i].go) return i; return -1; }
static void put(int i, int what, float lasts_) { shards[i].is = what; shards[i].born = now_s(); shards[i].lasts = lasts_; shards[i].next = 0; }
static void free_(int i) { shards[i].is = FREE; hide(shards[i].go); }
static void size_(int i) { void *tr = go_transform(il2_held(shards[i].go)); float w = shards[i].wide; if (tr) game_scale(tr, (V3){ w, w, w }); }
/// A standing one begins to crumble. to: where its thick end is.
static void crumble(int i) { shards[i].to = shards[i].spear ? vsub(shards[i].to, vmul(shards[i].way, shards[i].wide * .62f)) : shards[i].at; put(i, FALLS, CRUMBLES); }
/// All that stands crumbles now.
static void loose(void) { for (int i = 0; i < MOST; i++) { if (shards[i].is == WAITS || shards[i].is == FLIES) free_(i); else if (shards[i].is == STANDS) crumble(i); } }
/// Spikes out of the ground, the same on every screen: the numbers come from the seed. An even seed: a ring around her. Odd: three rows towards the goal. PC shows up to 18, here only the first twelve.
static void grows(int seed, V3 from, V3 goal, int many, float warn)
{
    int ring_ = seed % 2 == 0;
    float way = yaw_of(vsub(goal, from)), far = clampf(flat(goal, from), 30, 150);
    seed_ = (unsigned)seed * 2654435761u + 12345u;
    for (int i = 0; i < many && i < 12; i++) {
        float r1 = roll01(), r2 = roll01(), r3 = roll01(), r4 = roll01(), y, later;
        V3 p;
        if (ring_) { y = way + i * 30 + (r1 - .5f) * 14; float o = (i % 2 ? 44 : 30) + (r2 - .5f) * 6; p = vadd(from, vmul(ahead(y), o)); later = (o - 27) * .012f; }
        else { int row = i % 3 - 1, k = i / 3; y = way + row * 11; float o = far - 20 + k * 14 + (r1 - .5f) * 5; p = vadd(vadd(from, vmul(ahead(y), o)), vmul(ahead(y + 90), (r2 - .5f) * 7)); later = k * .13f; }
        int b = next_shard();
        if (b < 0) return;
        p.y = floor_here(p, shown.y);
        put(b, WAITS, warn + later);
        shards[b].spear = 0; shards[b].at = p; shards[b].wide = (ring_ ? 26 : 22) + r3 * 12; shards[b].turn = i; shards[b].way = vunit(vup(vmul(ahead(y + (r4 - .5f) * 80), .10f + .16f * r2), 1));
    }
    sfx("ymirglow", from, 1, 190, 1);
}
/// Spears of bone, thrown at somebody far away. The first one goes where she stood.
static void hurls(int seed, V3 from, V3 goal, int many)
{
    float far = vdist(from, goal);
    seed_ = (unsigned)seed * 2654435761u + 12345u;
    for (int i = 0; i < many; i++) {
        float a = roll01() * 6.2832f, wide = i ? 6 + roll01() * 17 : 0, time = clampf(far / 78, 1.2f, 3.4f) + i * .11f, size = 15 + roll01() * 4;
        int b = next_shard();
        if (b < 0) return;
        V3 to = vadd(goal, (V3){ cosf(a) * wide, 0, sinf(a) * wide });
        to.y = floor_here(to, goal.y);
        put(b, FLIES, time);
        shards[b].spear = 1; shards[b].at = from; shards[b].to = to; shards[b].way = vup(vmul(vsub(to, from), 1 / time), 7 * time); shards[b].wide = size;
        size_(b);
    }
    sfx("coloswing", from, 1, 200, 1.25f);
}
static void shards_tick(V3 me, int have, float dt)
{
    double now = now_s();
    for (int i = 0; i < MOST; i++) {
        if (shards[i].is == FREE) continue;
        float t = (float)(now - shards[i].born), l = shards[i].lasts, wide = shards[i].wide;
        V3 at = shards[i].at, way = shards[i].way;
        void *tr = go_transform(il2_held(shards[i].go));
        if (!tr) { shards[i].is = FREE; continue; }
        if (shards[i].is == WAITS) {                         // the ground glows where it will come
            if (now > shards[i].next) {
                float k = clamp01(t / l);
                shards[i].next = now + .2;
                glow(vup(at, 1.2f), .4f, 9 + 5 * k, 12 + 6 * k, lit(.35f + .6f * k));
                if (quality() > 0) air_smoke(vup(at, .5f), (V3){ 0, 3 + 8 * k, 0 }, 4 + 3 * k, .8f, SAND_);
            }
            if (t < l) continue;
            put(i, STANDS, 5.5f); size_(i); shards[i].q = qmul(points(way), qturn(0, shards[i].turn * 67.f, 0)); t = 0; l = 5.5f;
            dust(at, 12, 4); debris(at, 2, 13); if (shards[i].turn % 3 == 0) sfx("ymirspike", at, 1, 130, rnd(.85f, 1.15f));
            if (am_host) ruins_smash(vup(at, 3), 5, 3);
        }
        if (shards[i].is == STANDS) {
            if (!shards[i].spear) {
                float k = clamp01(t / RISES);
                k = 1 - (1 - k) * (1 - k);
                if (t < RISES + .2f) game_place(tr, vsub(at, vmul(way, wide * (1 - k))), shards[i].q);
                if (have && t < RISES && to_line(vup(me, -.7f), at, vadd(at, vmul(way, wide * k))) < wide * THICK + 1.1f) { got_me(); if (!phase) return; }
            }
            if (t > l) { crumble(i); sfx("crash", at, .5f, 60, rnd(1.1f, 1.4f)); }
            continue;
        }
        if (shards[i].is == FALLS) {                         // it breaks down into sand
            V3 g = shards[i].spear ? vadd(shards[i].to, vmul(way, wide * .62f)) : at;
            if (now > shards[i].next) { shards[i].next = now + .16; air_smoke(vup(vadd(g, vmul(rball(), 2)), 2), vmul(rball(), 4), 7, 1.3f, SAND_); debris(vadd(g, vmul(way, shards[i].spear ? 0 : wide * .3f * (1 - t / l))), 1, 4); }
            game_place(tr, vup(shards[i].to, -wide * 1.25f * t / l), shards[i].q);
            if (t > l) free_(i);
            continue;
        }
        float u = fminf(t, l);                               // a spear in the air
        V3 p = vup(vadd(at, vmul(way, u)), -7 * u * u), v = vup(way, -14 * u), n = vunit(v), half = vmul(n, wide * .5f);
        shards[i].q = points(n);
        game_place(tr, vsub(p, half), shards[i].q);
        if (now > shards[i].next) { shards[i].next = now + .1; air_smoke(vsub(p, half), vmul(v, .06f), 3.6f, .9f, WHITE_); }
        if (have && t < l && fminf(to_line(me, vsub(p, half), vadd(p, half)), to_line(vup(me, -1.3f), vsub(p, half), vadd(p, half))) < 2.1f) { got_me(); if (!phase) return; }
        if (t < l) continue;
        V3 to = shards[i].to;                                // it sticks in the ground
        put(i, STANDS, 4.5f); shards[i].way = n; game_place(tr, vsub(to, vmul(n, wide * .62f)), shards[i].q);
        if (have) { float d = vdist(me, to); if (d < 3.5f) { got_me(); if (!phase) return; } else if (d < 11 && now > shove_) { shove_ = now + .5; throw_back(me, to, 14); } }
        dust(to, 11, 4); debris(to, 3, 9); ape_torn(to, .7f); sfx("ymirspike", to, .9f, 90, rnd(1.1f, 1.4f));
        if (am_host) ruins_smash(to, 5, 3);
    }
    (void)dt;
}
/// The spear in her hand before she throws, and the plate over her nape.
static void holds(float dt)
{
    static int held_shown;
    void *tr = go_transform(il2_held(held));
    float at = act_time();
    int has = act == SPEARS && at > .7f && at < THROW_AT;
    if (tr && has) {
        float k = clamp01((at - .7f) / .9f), s;
        k = k * k * (3 - 2 * k); s = 17 * fmaxf(.05f, k);
        V3 tip = vunit(vup(ahead(syaw), .12f)), h = bone_point(key[RHAND], (V3){ 3, 0, 0 });
        game_scale(tr, (V3){ s, s, s }); game_place(tr, vsub(h, vmul(tip, 8.5f * k)), points(tip));
    } else if (held_shown) hide(held);
    held_shown = has;
    float want = plate01 > 0 ? 1 : 0, was = plate_shown;
    if (want < plate_shown) {                                // it breaks
        V3 p = nape();
        plate_shown = 0; debris(p, 12, 16); for (int i = quality_much(8); i > 0; i--) air_smoke(p, vmul(rball(), 9), 8, 1.4f, SAND_);
        sfx("crash", p, 1, 140, .8f);
    } else plate_shown = fminf(want, plate_shown + dt * 1.4f);
    if (!(tr = go_transform(il2_held(plate)))) return;
    if (plate_shown > 0) { float k = plate_shown * plate_shown * (3 - 2 * plate_shown), s = .1f + .9f * k; game_scale(tr, (V3){ s, s, s }); game_place(tr, nape(), w_[key[NECK]].q); }
    else if (was > 0) hide(plate);
}
/// The wave from where she stamped: dust that runs over the ground. Who stands in its way is thrown over.
static void waves_tick(V3 me, int have)
{
    double now = now_s();
    for (int i = 0; i < WAVES; i++) {
        if (!waves[i].on) continue;
        float t = (float)(now - waves[i].born), r = 8 + t * 46;
        if (t < 0) continue;
        if (r > waves[i].far) { waves[i].on = 0; continue; }
        if (now > waves[i].next) {
            waves[i].next = now + .12;
            int n = quality_much((int)clampf(r * .28f, 7, 16));
            float off = rnd(0, 360);
            for (int k = 0; k < n; k++) { V3 d = ahead(off + k * 360.f / n); air_smoke(vup(vadd(waves[i].at, vmul(d, r)), 1.2f), vup(vmul(d, 22), 3), 8 + r * .09f, .95f, k % 3 ? SAND_ : DARK_); }
            if (quality() > 1) beast_bit(M_BROCK, vup(vadd(waves[i].at, vmul(ahead(off), r)), 1), vup(vmul(ahead(off), 9), 8), 1.2f, rnd(.4f, 1.3f), .05f, 1);
        }
        if (waves[i].hit || !have) continue;
        float d = flat(me, waves[i].at), up = me.y - 1.6f - waves[i].at.y;
        if (d > r + 3 || d < r - 6 || up > 3.2f || up < -6) continue;
        waves[i].hit = 1;
        if (now > shove_) { shove_ = now + .6; throw_back(me, waves[i].at, mixf(30, 14, r / waves[i].far)); shoved.y += 9; buzz(0, .9f, .2f); buzz(1, .9f, .2f); }
    }
}
void ymir_files(void) { if (!ok) ymir_init(); }     // Doggo Bosses came while the game runs
void ymir_init(void)
{
    if (!files()) return;
    ok = unpack();
    if (!ok) { say("the Ymir Founding Titan's packs are broken"); return; }
    if (!(ok = skin_init())) say("the Ymir Founding Titan: this game has no skin on bones");
}

// ---- every frame ----

/// For the host: every house around her.
static void razes(float far) { if (am_host) for (int i = 0; i < 9; i++) ruins_smash(vup(shown, 4), far * (i + 1) / 9, 8); }
/// For the host: where they come out and at whom.
static void calls(void)
{
    V3 h, goal = head_of(target, &h) ? h : vadd(shown, vmul(ahead(yaw), 60));
    int seed = rolls(1 << 19) * 2 + (flat(goal, shown) < 52 ? 0 : 1);
    net_msg(1, 0, "ymir", "iivvif", OP_SPIKES, seed, shown, goal, spikes_now(), (double)warning());
    grows(seed, shown, goal, spikes_now(), warning());
}
static void looks(void)
{
    double t = now_s();
    float at = act_time();
    if (act == ARISE && cue(0, 0)) { ring(shown, phase == COMING ? 1.8f : 1); if (phase == COMING) razes(pick(60, 40)); }
    if (act == ARISE && cue(1, 2.6)) speaks(V_SIGH);
    if (act == ARISE && at < 4 && t > glow_next) { V3 d = ahead(rnd(0, 360)); glow_next = t + .13; air_add(&(Air){ AIR_GLOW, 1, vup(shown, rnd(2, 40)), (V3){ 0, 6, 0 }, .7f, 26, 14, 0, 0, 0, lit(.35f) }); air_smoke(vup(vadd(shown, vmul(d, rnd(8, 20))), 2), vup(vmul(d, 9), 5), 15, 2.2f, SAND_); }
    if (act == SPIKES) {
        V3 p = key_at(RHAND);
        p.y = shown.y + .4f;
        if (cue(0, TOUCH_AT)) { sfx("coloslam2", p, .7f, 160, .8f); dust(p, 15, 8); if (am_host) calls(); }
        if (mad() && cue(1, SECOND_AT) && am_host) calls();  // at half her health they come twice
        if (at > TOUCH_AT - .3f && at < 4.5f && t > glow_next) { glow_next = t + .13; glow(vup(p, 1), .32f, 16, 22, lit(.6f)); }
    }
    if (act == SPEARS) {
        if (at > .7f && at < THROW_AT && t > glow_next) { glow_next = t + .13; glow(key_at(RHAND), .32f, 12, 17, lit(.5f)); }
        if (cue(0, .7)) sfx("ymirglow", key_at(RHAND), .8f, 220, 1.3f);
        if (am_host && cue(1, THROW_AT)) {
            V3 h, goal = head_of(target, &h) ? vup(h, -1.4f) : vadd(shown, vmul(ahead(yaw), 90)), from = vadd(key_at(RHAND), vmul(ahead(syaw), 5));
            goal.y = floor_here(goal, goal.y);
            int seed = rolls(1 << 20);
            net_msg(1, 0, "ymir", "iivvi", OP_SPEARS, seed, from, goal, spears_now());
            hurls(seed, from, goal, spears_now());
        }
    }
    if (act == HARDEN) {
        if (at > .5f && at < 2.1f && t > glow_next) { glow_next = t + .13; glow(nape(), .32f, 12, 18, lit(.6f)); }
        if (cue(0, 1)) sfx("ymirglow", nape(), 1, 200, .8f);
        if (am_host && cue(1, 1.6)) { plate01 = 1; plate_until = t + PLATE_FOR; soon = 1; }
    }
    if (act == SCREAM && cue(0, SCREAM_AT - .1f)) {
        V3 h = key_at(HEAD);
        int n = quality_much(24);
        speaks(V_SCREAM);
        for (int i = 0; i < n; i++) { V3 d = ahead(i * 360.f / n); air_smoke(vup(vadd(shown, vmul(d, 10)), rnd(1, 5)), vmul(d, 80), 15, 1.5f, i % 2 ? SAND_ : WHITE_); if (i % 2 == 0) air_smoke(vadd(h, vmul(d, 4)), vadd(vmul(d, 62), vmul(rball(), 14)), 13, 1.2f, WHITE_); }
        glow(h, .7f, 20, 90, lit(.5f));
        wave(shown, 0, SCREAM_FAR, 1);
        if (am_host) ruins_smash(vup(shown, 4), 45, 8);
    }
    if ((act == DOWN && cue(2, 1.6)) || (act == KILLED && cue(2, 2.6))) { V3 p = vadd(shown, vmul(ahead(syaw), 14)); sfx("coloslam1", p, .9f, 240, .95f); dust(p, 24, 14); debris(p, 8, 12); }
    EACH_BLOW {
        int n = 4 + (int)i % 12;
        V3 p = key_at(blows[i].with);
        if (cue(n, fmaxf(0, blows[i].from - .2f))) sfx("coloswing", p, .8f, 170, rnd(.75f, .95f));
        if (blows[i].down > 0) { if (cue(n + 12, blows[i].down)) { p.y = shown.y + .5f; ape_torn(p, 1.4f); sfx(rolls(2) ? "coloslam1" : "coloslam2", p, 1, 210, rnd(.95f, 1.15f)); dust(p, 24, 10); debris(p, 8, 15); if (am_host) ruins_smash(vup(p, 2), 13, 8);
            wave(p, 0, act == STOMP ? 80 : 70, 0); } }       // a wave over the ground
        else if (am_host && at > blows[i].from && at < blows[i].to && p.y < shown.y + 25 && !rolls(5)) ruins_smash(p, 9, 5);
    }
    if (phase == ENDED && !kit_going(&passage)) {            // the edge where she turns into sand climbs up her, because she sinks into it
        float over = (float)(t - phase_at);
        if (over > 3.4f && over < OVER_FOR - .6f && t > next_puff) {
            V3 mid = vadd(shown, vmul(ahead(syaw), 12));
            next_puff = t + .12;
            if (cue(3, 4.4)) sfx("ymirkill1", shown, .8f, 220, .6f);
            for (int i = quality_much(4); i > 0; i--) { V3 d = ahead(rnd(0, 360)); air_smoke(vup(vadd(mid, vmul(d, rnd(3, 17))), rnd(0, 4)), vup(vmul(d, 5), 2), 13, 2.4f, i % 2 ? DARK_ : SAND_); }
            if (!rolls(2)) debris(vadd(mid, vmul(rball(), 9)), 1, 6);
            sandy(2);
        }
    } else if (t > next_puff) { next_puff = t + .8; sandy(1); }      // a little sand always runs off her
    if (playing == WALK || playing == TURN) {                // her steps
        int foot = key_at(LFOOT).y < key_at(RFOOT).y ? 0 : 1;
        if (foot != foot_was) {
            if (foot_was >= 0) { V3 p = key_at(foot ? RFOOT : LFOOT); p.y = shown.y + .3f; sfx(foot ? "colostep2" : "colostep1", p, playing == WALK ? .8f : .5f, 150, rnd(1, 1.12f)); dust(p, 10, 7); if (am_host) ruins_smash(vup(p, 3), 8, 5); }
            foot_was = foot;
        }
    }
}
void ymir_tick(float dt)
{
    if (phase > OFF && phase < ENDED) kit_left[KIT_YMIR] = phase == COMING ? 1 : part01;
    double t = now_s();
    V3 me = { 0, 0, 0 };
    if (!in_room) { if (phase) remove_him(); return; }
    if (!phase || dt <= 0) return;
    if (!game_player()) { clear(); return; }                 // a new level
    if (am_host && ymir_here()) lead(dt); else if (ymir_here() && t - heard > 12) { remove_him(); return; }
    if (phase == ENDED && (kit_going(&passage) ? kit_gone(&passage) : t - phase_at > OVER_FOR)) { remove_him(); return; }
    int have = my_head(&me, 0);
    if (vdist(shown, pos) > 60) shown = pos;
    shown = vlerp(shown, pos, 1 - expf(-6 * dt));
    syaw += angle_to(syaw, yaw) * (1 - expf(-5 * dt));
    if (playing < 0) pose(0);
    if (!build()) return;
    pose(dt);
    V3 seen;
    float at = act_time();
    if (!(hunting && target >= 0 && head_of(target, &seen))) seen = vadd((V3){ shown.x, key_at(HEAD).y, shown.z }, vmul(ahead(syaw), 60));
    kit_life(&life, (KitBone *)w_, rest, bones, shown, syaw, key[CHEST], key[NECK], key[HEAD], seen, act < 0 || (act >= REACHL && act <= PALM && at < .9f) || (act == SPEARS && at < THROW_AT) ? .75f : 0, act < 0 ? 1 : .2f, 3.6f, dt);
    if (phase == COMING && kit_new(&passage) && t - phase_at < 1.5) kit_come(&passage, 5, shown);
    draw();
    if (phase != ENDED || kit_going(&passage)) kit_steam(&passage, 5, (KitBone *)w_, bones, shown, -1, OVER_FOR);
    looks();
    holds(dt);
    shards_tick(me, have && !inside(), dt);
    if (!phase) return;
    waves_tick(me, have && !inside());
    if (vlen(shoved) > .5f && have && !inside()) { push_me(vmul(shoved, dt)); shoved = vmul(shoved, expf(-2.4f * dt)); } else shoved = (V3){ 0, 0, 0 };
    kit_follow(SAYS, key_at(HEAD));
    if (!ymir_here()) return;
    if (have && !inside()) { catches(me); if (!ymir_here()) return; blades(); }
}
