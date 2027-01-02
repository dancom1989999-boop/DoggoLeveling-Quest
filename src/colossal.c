// The Colossal Titan, Bertholdt: 107 metres tall. The body is made from "Colossal Titan" by Falah3D (Sketchfab, licence CC BY 4.0), with a new mesh, skeleton, pictures and moves made for
// this mod.
// How he fights, the numbers and the messages: the same as ColossalTitan.cs of the PC mod, change them only in both. The host moves him and counts. Every player's own game says
// whether he got that player, and what that player's blades hit.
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
#include "colossal.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "ruins.h"
#include "sfx.h"
#include "spears.h"
#include "shigan.h"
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
static const unsigned char *bert_pak, *bert_pak_end, *colotex_bin, *colotex_bin_end;
static int files(void) { bert_pak = bosspak_file("bert.pak", &bert_pak_end); colotex_bin = bosspak_file("colotex.bin", &colotex_bin_end); return bert_pak && colotex_bin; }

enum { IDLE, WALK, TURN, SLAML, SLAMR, SWEEPL, SWEEPR, KICK, STOMP, SWAT, STEAMIN, STEAM, STEAMOUT, ROAR, THROW, DOWN, KILLED, ARISE, SPECIAL, REACH, DOUBLE, STOMPS, CLAP, MOVES, BLAST = MOVES, FINAL, GUST, ACTS };       // BLAST: he explodes; FINAL: his last explosion; GUST: a short gust of steam. The moves of the steam
enum { OFF, COMING, BATTLE, ENDED };
enum { OP_STATE, OP_HIT, OP_GONE, OP_VOICE, OP_ROCKS, OP_RAIN, OP_GRAB, OP_HOUSE };
enum { HIPS, HEAD, LARM, RARM, LFORE, RFORE, LHAND, RHAND, LUPLEG, RUPLEG, LLEG, RLEG, LFOOT, RFOOT, CHEST, NECK };
enum { V_ROAR, V_HURT, V_KILL, V_GROWL, VOICES };
enum { WALKS = 1, TURNS = 2, HOUSES = 4 };
// He takes a house of Shiganshina and throws it. It has no move of its own: his right fist comes down (SLAMR), goes back up the same way with the house in it, and comes down again without it.
// In the messages it is THROW with the flag HOUSES, so that a version that doesn't know it shows something harmless. The same numbers as ColossalTitan.cs.
enum { HOUSE = ACTS, ALL_ACTS };
#define HOUSE_GRAB 1.9f                                      // his hand is on it
#define HOUSE_LIFT 2.4f
#define HOUSE_UP 3.7f                                        // it is over his head
#define HOUSE_SWING .35f
#define HOUSE_AT 4.f                                         // he lets go
#define HOUSE_LAND 4.38f                                     // his empty fist is on the ground
#define HOUSE_SIDE 13.5f                                     // where his fist comes down: so far to his right,
#define HOUSE_FAR 42.8f                                      // and so far away
#define MARCH_PACE .4f                                       // so slow he walks in the game Fight for Shiganshina, against his usual walk
#define HEALTH 20000                                         // his nape on hard, for every place in the server
#define HELD 7.f                                             // so much longer he stays on his knees: 15 seconds between the fall and getting up
#define STANDING .4f                                         // his nape while he stands
#define NAPE_WIDE 5.2f
#define CRUSH 16.5f                                             // so close to where his hand or his foot comes down
#define PACE .93f                                            // his walk against how it was made
#define WORN 5000                                            // his ankles on hard: alone,
#define WORN_MORE 2500                                       // and for every place more. The normal one has half of both
#define SAFE 12
#define FORGETS 520
#define BLAST_AT 5.f
#define KILLS 60.f                                           // so close his explosion kills
#define THROWS 260.f                                         // and so far it throws you
#define STEAM_WIDE 23
#define STEAM_TOP 122
#define HOT_FOR .9f
#define SPEED 20.f
#define TURNS_BY 31.f
#define ROCKS 11
#define STEAM_FOR 6
#define EVERY 7
#define THROW_AT 3.55f
#define FINAL_ORANGE 10.f
#define FINAL_AT 20.f
#define FINAL_KILLS 125.f
#define FINAL_THROWS 340.f
#define SMOKE 105.f                                          // so wide his smoke is
#define GUST_AT .8f
static const float lasts[ALL_ACTS] = { 0, 0, 0, 5.5f, 5.5f, 5, 5, 4, 3.5f, 4, 1.6f, 0, 1.4f, 4, 6, 12, 1e9f, 5, 4, 4.5f, 6, 6, 4.6f, 6.6f, 21.5f, 2.6f, 6 };
// when a blow gets you: what of him, from when to when, and when it hits the ground (0 = never)
static const struct { int move, with; float from, to, down; } blows[] = {
    { SLAML, LHAND, 1.6f, 1.95f, 1.9f }, { SLAMR, RHAND, 1.6f, 1.95f, 1.9f }, { SWEEPL, LHAND, 1.3f, 2.25f, 0 }, { SWEEPR, RHAND, 1.3f, 2.25f, 0 }, { KICK, RFOOT, 1.1f, 1.55f, 0 },
    { STOMP, LFOOT, 1.15f, 1.45f, 1.38f }, { SWAT, RHAND, 1.2f, 2.15f, 0 }, { SPECIAL, RHAND, 1.05f, 1.7f, 0 }, { REACH, LHAND, 1.5f, 2.2f, 0 },
    { DOUBLE, LHAND, 1.72f, 2.08f, 2.02f }, { DOUBLE, RHAND, 1.72f, 2.08f, 0 }, { STOMPS, LFOOT, .95f, 1.32f, 1.25f }, { STOMPS, RFOOT, 2.3f, 2.67f, 2.6f }, { STOMPS, LFOOT, 3.65f, 4.02f, 3.95f },
    { CLAP, LHAND, 1.3f, 1.75f, 0 }, { CLAP, RHAND, 1.3f, 1.75f, 0 }, { HOUSE, RHAND, 4.05f, 4.4f, HOUSE_LAND },
};
#define EACH_BLOW for (unsigned i = 0; i < sizeof blows / sizeof *blows; i++) if (blows[i].move == act)

// ---- what is in the packs ----

#define BONES 60
#define NUMBERS 16
#define PARTS 3                                              // body, head, hands and feet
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


static int kind, had = -1;
static int unpack(void)
{
    if (!bert_pak) return 0;                                   // Doggo Bosses is not here
    if (had == kind) return 1;
    const unsigned char *b = bert_pak, *p = b + 4, *end = bert_pak_end;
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
    had = kind;
    return 1;
}

// ---- how it stands ----

static int phase, act = -1, flags, target = -1, cues, hunting, leads, soon, ok, thin, blasts, last_act, angry_at;
static double phase_at, act_at, heard, next_send, next_full, quiet, next_attack, next_target, next_steam, next_way, last_hurt, safe_from, next_grunt, next_throw, angry_until, next_gust, next_close, next_house;
static float health, most_, part01, worn, yaw, since_steam, climbs;
static V3 pos, home, roam;
// what I see
static uint32_t root, joint[CAPS], bone_go[BONES] /* their Transforms */, look_mat[PARTS], look_tex[PARTS], bump_tex[2], skin_r, mesh_;
static V3 shown, hip_now, hip_was, shoved;
static float syaw, move_time, blend_for, old_time, hot;
static double blend_at, safe_until, next_thrown, shove_, flung_, next_puff, hiss_at;
static int playing = -1, before = -1, foot_was = -1;
static Q4 q_now[BONES], q_was[BONES];
static int used[BONES], used_n;
static struct { V3 at; Q4 q; } w_[BONES];
#define STONES 46
static struct { uint32_t go; V3 from, way, to, spin; Q4 q; double born, next; float lasts, wide; int piece, home; V3 arm; } stones[STONES];      // home: a house. arm: from where it is held to its middle
static int stones_n;
#define WAVES 8
static struct { V3 at; double born, next; float far; int hit, on; } waves[WAVES];      // they run over the ground from where he stamped
static void wave(V3 at, float later, float far, int hit) { for (int i = 0; i < WAVES; i++) if (!waves[i].on) { waves[i].at = at; waves[i].born = now_s() + later; waves[i].next = 0; waves[i].far = far; waves[i].hit = hit; waves[i].on = 1; return; } }
static uint32_t block;                                       // the one between his hands
static uint32_t held;                                        // the house in his right hand
static V3 grab_at, held_from, held_now, held_arm;
static Q4 held_turn, held_q, hand_turn;
static int grabs;
static float held_wide = 15;
static Voice says = { { { "coloroar" }, { "colohurt1", "colohurt2", "colohurt3" }, { "colokill1", "colokill2" }, { "cologrowl1", "cologrowl2" } }, { 1, .95f, 1, 1 } };
#define SAYS (&says)
static Life life;
static Passage passage;
static float drawn_big;

int colossal_here(void) { return phase > OFF && phase < ENDED; }
V3  colossal_at(void) { return shown; }
// the hard one: everything about his explosions is bigger
static int hard_(void) { return hard_of(16); }
static float whole_(void) { return HEALTH * frost_slots() * (hard_() ? 1 : .5f); }
static float ankles(void) { return (WORN + WORN_MORE * (frost_slots() - 1)) * (hard_() ? 1 : .5f); }
static float knocks(void) { return hard_() ? 1.6f : 1; }     // how much further they throw you
static float pick(float hard, float normal) { return hard_() ? hard : normal; }
static float clock_of(int m, float t) { return m != DOWN || t < 6 ? t : t > 6 + HELD ? t - HELD : 6 - .3f * (1 - cosf((t - 6) * 6.2832f / 3.5f)); }      // he kneels there and breathes
static int down(void) { return act == DOWN; }
static int mad(void) { return part01 < .6f; }
static float act_time(void) { return (float)(now_s() - act_at); }
/// Hot steam comes out of him: nobody can stay on him.
static int steams(void) { float t = act_time(); return (act == STEAMIN && t > .9f) || act == STEAM || (act == STEAMOUT && t < .5f) || (act == BLAST && t > BLAST_AT) || (act == FINAL && t > .9f); }
static int nape_open(void) { return phase == BATTLE && !steams() && act != BLAST && act != FINAL; }
static float quick(void) { return (mad() ? 1.22f : 1.06f); }
static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static float towards(float a, float b, float step) { float d = angle_to(a, b); return a + clampf(d, -step, step); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 bone_point(int b, V3 p) { return vadd(w_[b].at, qrot(w_[b].q, p)); }
static V3 key_at(int k) { return w_[key[k]].at; }
static V3 nape(void) { return bone_point(key[NECK], nape_); }
static int rolls(int n) { return rand() % n; }
static void announce(const char *how, ...) { char b[160]; va_list v; va_start(v, how); vsnprintf(b, sizeof b, how, v); va_end(v); frost_announce(b); }

void colossal_again(void)
{
    drawn_big = 0;
    for (int i = 0; i < CAPS; i++) { il2_drop(joint[i]); joint[i] = 0; }
    for (int i = 0; i < BONES; i++) { il2_drop(bone_go[i]); bone_go[i] = 0; }
    drop(&root); drop(&mesh_);
    il2_drop(skin_r); skin_r = 0;
    for (int i = 0; i < PARTS; i++) { drop(&look_mat[i]); drop(&look_tex[i]); if (i < 2) drop(&bump_tex[i]); }
}
static void clear(void)
{
    colossal_again();
    kit_hush(SAYS);
    memset(&life, 0, sizeof life); memset(&passage, 0, sizeof passage); drawn_big = 0;
    phase = OFF; act = playing = foot_was = -1; flags = leads = hunting = 0;
    while (stones_n) drop(&stones[--stones_n].go);
    drop(&block); drop(&held); grabs = 0;
    shoved = (V3){ 0, 0, 0 }; hot = 0;
    memset(waves, 0, sizeof waves);
}
static void remove_him(void) { clear(); quiet = now_s() + 2; }

const char *colossal_status(void)
{
    static char s[220];
    if (shigan_game()) return shigan_status();
    if (phase == COMING) snprintf(s, sizeof s, "The Colossal Titan is coming!");
    else if (phase != BATTLE) return "He is not here.";
    else {
        int n = snprintf(s, sizeof s, "Colossal Titan: his nape %d%%. ", (int)ceilf(part01 * 100));
        const char *how = act == BLAST ? "He is going to explode! Get away from him!" : act == FINAL ? "His last explosion, the biggest of all! Get far away from the smoke!" : steams() || act == STEAMIN ? "Steam! Stay away until it stops." : down() ? "He is on his knees! Cut his nape!" : 0;
        if (how) snprintf(s + n, sizeof s - n, "%s", how); else snprintf(s + n, sizeof s - n, "Climb him and cut his nape, or cut his ankles: %d%% done.", (int)(100 * worn));
    }
    return s;
}

// ---- the host ----

static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }
static void doit(int what) { act = what; act_at = now_s(); cues = 0; soon = 1; }
static void speaks(int what);
static void cloud(int n);
static void hurls(int seed, V3 from, V3 goal);
static void rains(int seed, V3 from, V3 around, float wide, int many, float big);
static void flings(int seed, V3 from, V3 goal, V3 house);
static int takes(void);
static void say_voice(int what) { net_msg(1, 0, "colo", "ii", OP_VOICE, what); speaks(what); }
static void send_state(int sure)
{
    double t = now_s();
    soon = 0; next_send = t + .125; heard = t;
    float f[NUMBERS] = { kind, phase, pos.x, pos.y, pos.z, yaw, act == HOUSE ? THROW : act, act >= 0 ? (float)(t - act_at) : 0, part01, flags | (act == HOUSE ? HOUSES : 0), hunting ? target : -1, worn, thin, blasts, (float)(t - phase_at), most_ };
    net_msg(sure, 0, "colo", "iF", OP_STATE, f, NUMBERS);
}
void colossal_summon(V3 where)
{
    if (!ok || now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    remove_him();
    kind = 0;
    if (!unpack()) { note("Not now. Try again in a moment"); return; }
    quiet = 0; leads = 1;
    home = pos = shown = where;
    yaw = syaw = boss_facing();
    ways_who = 6; ways_clear();
    most_ = health = whole_();
    part01 = 1; worn = since_steam = climbs = 0; target = -1; last_hurt = -100; next_way = safe_from = next_throw = next_gust = next_close = next_house = 0; thin = blasts = 0; angry_until = 0; last_act = -1;
    next_attack = now_s() + 5.5; next_steam = now_s() + 14;
    next(COMING);
    doit(ARISE);
    send_state(1);
    announce("The Colossal Titan is here!");
}
static double next_smash;
static float march_yaw;
void colossal_comes(V3 at, float way) { colossal_summon(at); if (phase != COMING) return; yaw = syaw = march_yaw = way; next_smash = now_s() + 16; send_state(1); }
void colossal_kicks(void) { if (am_host && colossal_here()) { next(BATTLE); doit(KICK); say_voice(V_ROAR); } }
static void escapes(void) { if (!colossal_here() || !root) { remove_him(); return; } tell("The Colossal Titan disappears in his steam!"); cloud(24); phase = ENDED; phase_at = now_s(); act = -1; flags = leads = 0; kit_go(&passage, 3, shown); }
void colossal_dismiss(void) { if (!am_host || !phase) return; net_msg(1, 0, "colo", "ii", OP_GONE, 0); escapes(); }
void colossal_weaken(int percent)
{
    if (!am_host || phase != BATTLE) { note("Not now: he can't be hurt"); return; }
    health = fmaxf(1, health * (100 - percent) / 100);
    part01 = health / most_; soon = 1;
    note("The Colossal Titan lost %d%% of his health", percent);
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
static V3 gone(int m, float time)
{
    const Move *o = &moves[m];
    float f = clampf(time * fps, 0, o->n - 1.001f);
    int a = (int)f, size = 20 + bones * 8;
    const float *x = (const float *)(o->f + a * size), *y = (const float *)(o->f + (a + 1) * size);
    return (V3){ x[3] + (y[3] - x[3]) * (f - a), 0, x[4] + (y[4] - x[4]) * (f - a) };
}
/// A blow takes him along.
static void carry(float dt)
{
    float b = act_time();
    V3 d = vsub(gone(act, clock_of(act, b)), gone(act, clock_of(act, fmaxf(0, b - dt))));
    if (shigan_game()) return;                                 // he stays where the game wants him
    if (vlen(d) > 1e-4f) pos = ways_step(pos, vadd(pos, qrot(qturn(0, yaw, 0), d)));
}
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
        if (far < 24 && up > (down() ? 25 : 43) && up < 120) on = 1;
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
static int can[12], cans;
static void may(int what, int chance) { if (what == last_act) chance = (chance + 1) / 2; for (; chance > 0 && cans < 12; chance--) can[cans++] = what; }
/// The game Fight for Shiganshina: he walks to the middle of the town. Nobody can hurt him, and he doesn't run after anybody.
static void marches(double t, float dt, int have, float far, float high, float to)
{
    if (t > next_steam && climbs > 2) { climbs = 0; next_steam = t + 20; doit(STEAMIN); return; }
    if (t > next_gust && climbs > 1.2f && !rolls(3)) { climbs = 0; next_gust = t + 12; doit(GUST); return; }
    if (have && t > next_attack && far < 74) {               // somebody is at his feet
        cans = 0;
        if (climbs > .9f && far < 23) may(SWAT, 6);
        else if (high < 28 && far < 24) { may(STOMPS, 3); may(STOMP, 3); }
        else if (high < 28 && fabsf(to) < 75) { may(to > 0 ? SLAMR : SLAML, 3); may(to > 0 ? SWEEPR : SWEEPL, 2); }
        if (cans) { int b = can[rolls(cans)]; last_act = b; doit(b); next_attack = t + lasts[b] + wait_(3, 6); return; }
    }
    V3 goal = shigan_goal();
    float left = flat(goal, pos);
    if (left > 3) {
        float want = yaw_of(vsub(goal, pos));
        yaw = towards(yaw, want, TURNS_BY * .6f * dt);
        if (fabsf(angle_to(yaw, want)) < 40) { flags = WALKS; pos = vadd(pos, vmul(ahead(yaw), fminf(SPEED * quick() * MARCH_PACE * dt, left))); } else flags = TURNS;      // straight on, through everything
        march_yaw = yaw;
        return;
    }
    if (t > next_smash) {                                    // he takes the houses around him apart
        int there = shigan_centre();
        march_yaw = there ? yaw + rnd(45, 110) : 180 + rnd(-50, 50);
        if (rolls(3) || !takes()) { cans = 0; may(SLAML, 2); may(SLAMR, 2); may(DOUBLE, 2); may(SWEEPL, 2); may(SWEEPR, 2); may(STOMPS, 3); may(KICK, 1); int b = can[rolls(cans)]; last_act = b; doit(b); }
        next_smash = t + lasts[act] + (there ? rnd(.6f, 1.8f) : rnd(4, 8));
        if (!rolls(3)) say_voice(V_GROWL);
        return;
    }
    if (fabsf(angle_to(yaw, march_yaw)) > 4) { yaw = towards(yaw, march_yaw, TURNS_BY * .6f * dt); flags = TURNS; }
}
static void hunts(double t, float dt)
{
    V3 h = { 0, 0, 0 };
    int have = head_of(target, &h) && hunting;
    float far = have ? flat(h, pos) : 1e9f, high = have ? h.y - pos.y : 0, to = have ? angle_to(yaw, yaw_of(vsub(h, pos))) : 0, at = act_time();
    flags = 0;
    if (act >= 0) {                                          // he still turns a little while he lifts his arm
        if (have && ((act >= SLAML && act <= STOMP && at < 1) || (act == THROW && at < THROW_AT - .6f) || (act >= SPECIAL && act <= CLAP && at < 1) || (act == HOUSE && at > HOUSE_LIFT && at < HOUSE_AT - .3f))) yaw = towards(yaw, yaw + to, TURNS_BY * dt);
        if (act == HOUSE && grabs && at < 1.5f) yaw = towards(yaw, yaw_of(vsub(grab_at, pos)) - HOUSE_SIDE, TURNS_BY * dt);      // his fist comes down on the house
        return;
    }
    if (shigan_game()) { marches(t, dt, have, far, high, to); return; }
    if (blasts < 2 && part01 < (blasts ? .334f : .667f)) { blasts++; doit(BLAST); say_voice(V_ROAR); announce("He is going to explode! Get away from him!"); return; }
    if (blasts == 2 && part01 < .15f) { blasts++; doit(FINAL); say_voice(V_ROAR); announce("Smoke! This is his last explosion, and the biggest. Get far away!"); return; }
    if (!have) {
        if (t > next_way) { next_way = t + 25; roam = vadd(home, (V3){ rnd(-70, 70), 0, rnd(-70, 70) }); }
        goes(roam, flat(roam, pos), 9, dt);
        return;
    }
    if (t > next_steam && (climbs > 2 || since_steam > .05f || (far < 50 && t > next_close))) { since_steam = climbs = 0; thin++; next_close = t + pick(26, 50); doit(STEAMIN); announce("Steam! Get off him!"); return; }
    if (t > next_gust && climbs > 1.2f && !rolls(3)) { climbs = 0; next_gust = t + wait_(7, 11) * pick(1, 2.2f); doit(GUST); return; }
    if (t > next_attack && t > next_house && far > 40 && far < 320 && fabsf(to) < 75 && rolls(100) < pick(34, 20) && takes()) {      // a house is in his reach, and somebody to throw it at
        next_house = t + wait_(9, 14) * pick(.7f, 1);
        last_act = HOUSE; next_attack = t + lasts[HOUSE] + (mad() && rolls(5) < 3 ? .05f : wait_(.2f, .9f));
        if (!rolls(3)) say_voice(V_GROWL);
        return;
    }
    if (t > next_attack) {
        int front = fabsf(to) < 40;
        cans = 0;
        if (climbs > .9f && far < 23) may(SWAT, 6);
        else if (far < 24 && high < 28) { may(STOMPS, 4); may(STOMP, 2); may(KICK, front); }
        else if (far < 74 && high < 28 && fabsf(to) < 75) {
            if (to > -20) { may(SLAMR, 2); may(SWEEPR, 2); }
            if (to < 20) { may(SLAML, 2); may(SWEEPL, 2); }
            if (front) { may(DOUBLE, 3); may(KICK, far < 50 ? 2 : 1); }
            may(STOMPS, 2);
        } else if (far < 84 && high >= 28 && front) { may(SPECIAL, 3); may(REACH, 2); may(CLAP, 3); }
        if (far > 58 && far < 300 && front && t > next_throw) may(THROW, far > 100 ? 5 : 2);
        if (far > 70 && far < 170 && high < 28 && front) may(KICK, 2);       // what he kicks up flies that far
        if (cans) {
            int b = can[rolls(cans)];
            if (b == THROW) next_throw = t + wait_(6, 9);
            last_act = b; doit(b); next_attack = t + lasts[b] + (mad() && rolls(5) < 3 ? .05f : wait_(.2f, .9f));      // furious: the next one follows at once
            if (!rolls(3)) say_voice(V_GROWL);
            return;
        }
    }
    goes(h, far, 43, dt);
}
static void lead(float dt)
{
    double t = now_s();
    ways_who = 6; pos = kit_apart(3, pos, dt);
    if (!leads) { leads = 1; health = part01 * most_; home = pos; next_attack = t + 3; next_steam = t + 12; safe_from = 0; climbs = 0; ways_who = 6; ways_clear(); }
    if (act >= 0 && t - act_at > (act == STEAM ? STEAM_FOR : act == DOWN ? lasts[DOWN] + HELD : lasts[act])) {
        int done = act;
        act = -1; soon = 1;
        if (done == DOWN) { safe_from = t + SAFE; next_attack = t + 1; }
        if (done == STEAMIN) doit(STEAM);
        if (done == STEAM || done == BLAST) doit(STEAMOUT);
        if (done == FINAL) { doit(DOWN); say_voice(V_HURT); announce("He has nothing left. Cut his nape!"); }
        if (done == STEAMOUT) { next_steam = t + EVERY * pick(1, 2.4f) / quick(); next_attack = t + 1.2; }
    }
    if (phase == COMING) { if (act < 0) next(BATTLE); }
    else if (phase == BATTLE) { find(t); hunts(t, dt); }
    if (act >= 0 && act < MOVES) carry(dt);
    pos.y += clampf(floor_here(pos, pos.y) - pos.y, -8 * dt, 8 * dt);
    if (t > next_full) { next_full = t + 3; send_state(1); } else if (t > next_send || soon) send_state(soon);
}

static void won(void);
/// Somebody hit him. limb: 0 1 legs, 2 nape, 3 4 arms, -1 the rest.
static void damage(int limb, float amount, int who)
{
    double t = now_s();
    if (phase != BATTLE || !(amount > 0) || limb > 4 || shigan_game()) return;
    last_hurt = t; angry_at = who; angry_until = t + 5; soon = 1;
    if (limb == 2) {
        if (!nape_open()) return;
        int calm = !mad();
        if (!down()) amount *= STANDING;
        health -= amount; if (blasts < 3) health = fmaxf(health, most_ * .03f);      // not before his last explosion
        part01 = fmaxf(0, health / most_); since_steam += amount / most_;
        if (health > 0) { if (calm && mad()) { say_voice(V_ROAR); announce("The Colossal Titan is furious!"); } else if (t > next_grunt) { next_grunt = t + rnd(7, 12); say_voice(V_HURT); } return; }
        next(ENDED); doit(KILLED); send_state(1);
        announce("The Colossal Titan is beaten!");
        won();
        return;
    }
    if ((limb != 0 && limb != 1) || down() || t < safe_from || steams() || (act >= BLAST && act <= GUST) || act == STEAMIN) return;
    worn += amount / ankles();
    if (worn >= 1) { worn = 0; doit(DOWN); say_voice(V_HURT); announce("His ankles give way! Cut his nape!"); send_state(1); return; }
    if (t > next_grunt) { next_grunt = t + rnd(9, 15); say_voice(V_HURT); }
}

// ---- messages ----

int colossal_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    static double rocks_at;
    if (!il2_text_is(d[0], "colo")) return 0;
    if (!IS(1, "Int32") || n < 3) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == OP_STATE) {
        if (!host || am_host || t < quiet || kit_going(&passage) || !IS(2, "Single[]") || il2_count(d[2]) < NUMBERS || !ok) return 1;
        float f[NUMBERS];
        memcpy(f, il2_items(d[2]), sizeof f);
        for (int i = 0; i < NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int k = (int)f[0], p = (int)f[1], a = (int)f[6];
        if (a == THROW && ((int)f[9] & HOUSES)) a = HOUSE;
        if (k || p <= OFF || p > ENDED || a < -1 || a > HOUSE || (p == ENDED && !phase)) return 1;
        if (phase && k != kind) clear();
        int dies = p == ENDED && phase != ENDED;
        kind = k;
        if (!unpack()) return 1;
        if (!phase) { clear(); shown = (V3){ f[2], f[3], f[4] }; syaw = fmodf(f[5], 360); }
        pos = (V3){ f[2], f[3], f[4] }; yaw = fmodf(f[5], 360);
        double at = t - fmaxf(0, f[7]);
        if (a != act || (a >= 0 && fabs(at - act_at) > .5)) { if (a != act || at > act_at + 1) cues = 0; act = a; act_at = at; }
        part01 = clamp01(f[8]); flags = (int)f[9] & (WALKS | TURNS); target = (int)f[10]; hunting = target >= 0;
        worn = f[11]; thin = (int)f[12]; blasts = (int)f[13]; phase_at = t - f[14]; most_ = fmaxf(1, f[15]);
        phase = p; heard = t; leads = 0;
        if (dies) won();
    } else if (op == OP_HIT) {
        if (am_host && IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && net_few(from, NET_HITS, 6, .3)) damage(UNBOX(d[2], int32_t), UNBOX(d[3], float), from);
    } else if (op == OP_GONE) { if (host && !am_host && phase) escapes(); }
    else if (op == OP_VOICE) { if (IS(2, "Int32") && phase) { int v = UNBOX(d[2], int32_t); if (v >= 0 && v < VOICES && (v == V_KILL || host)) speaks(v); } }
    else if (op == OP_ROCKS) {
        if (host && !am_host && phase == BATTLE && IS(2, "Int32") && IS(3, "Vector3") && IS(4, "Vector3") && t > rocks_at) {
            V3 a = UNBOX(d[3], V3), b = UNBOX(d[4], V3);
            if (isfinite(a.x + a.y + a.z + b.x + b.y + b.z) && vlen(a) < 1e4f && vlen(b) < 1e4f) { rocks_at = t + 1; hurls(UNBOX(d[2], int32_t), a, b); }
        }
    } else if (op == OP_RAIN) {
        static double rain_at;
        if (host && !am_host && phase == BATTLE && IS(2, "Int32") && IS(3, "Vector3") && IS(4, "Vector3") && IS(5, "Single") && IS(6, "Int32") && IS(7, "Single") && t > rain_at) {
            V3 a = UNBOX(d[3], V3), b = UNBOX(d[4], V3);
            float wide = UNBOX(d[5], float), big = UNBOX(d[7], float);
            int many = UNBOX(d[6], int32_t);
            if (isfinite(a.x + a.y + a.z + b.x + b.y + b.z) && vlen(a) < 1e4f && vlen(b) < 1e4f && wide > 0 && wide < 200 && big > 0 && big < 20) { rain_at = t + .25; rains(UNBOX(d[2], int32_t), a, b, wide, many < 1 ? 1 : many > 16 ? 16 : many, big); }
        }
    } else if (op == OP_GRAB) {
        static double grab_msg;
        if (host && !am_host && phase == BATTLE && IS(2, "Vector3") && t > grab_msg) {
            V3 a = UNBOX(d[2], V3);
            if (isfinite(a.x + a.y + a.z) && vlen(a) < 1e4f) { grab_msg = t + 1; grab_at = a; grabs = 1; }
        }
    } else if (op == OP_HOUSE) {
        static double house_msg;
        if (host && !am_host && phase == BATTLE && IS(2, "Int32") && IS(3, "Vector3") && IS(4, "Vector3") && IS(5, "Vector3") && t > house_msg) {
            V3 a = UNBOX(d[3], V3), b = UNBOX(d[4], V3), c = UNBOX(d[5], V3);
            if (isfinite(a.x + a.y + a.z + b.x + b.y + b.z + c.x + c.y + c.z) && vlen(a) < 1e4f && vlen(b) < 1e4f && vlen(c) < 1e4f) { house_msg = t + 1; flings(UNBOX(d[2], int32_t), a, b, c); }
        }
    }
    return 1;
}

// ---- what everyone sees and hears ----

static void speaks(int what) { kit_say(SAYS, what, playing >= 0 ? key_at(HEAD) : vup(shown, 70), what == V_ROAR ? 320 : 150); }
static void dust(V3 p, float wide, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(vadd(p, vmul(ahead(i * 360.f / n), wide * .3f)), .5f), vup(vmul(ahead(i * 360.f / n), wide), 1), 1.4f, 2, wide * .4f, 0); }
static void debris(V3 p, int n, float how) { for (n = quality_much(n); n > 0; n--) beast_bit(M_BROCK, vup(vadd(p, vmul(rball(), 3)), 1), vup(vmul(rball(), how), how), 2.2f, rnd(.3f, 1.2f), .05f, 1); }
static int cue(int n, double when) { double t = now_s() - act_at; if (t < when || cues >> n & 1) return 0; cues |= 1 << n; return t < when + 1; }
static void won(void) { phase_at = now_s(); sfx("death", shown, 1, 200, .8f); extra_boss_nape(nape(), shown.y); pr_won_boss("colossal", "Colossal Titan"); }
static V3 between(void) { return vlerp(key_at(RHAND), key_at(LHAND), .5f); }
static V3 body(float up) { return vlerp(key_at(HIPS), key_at(NECK), up); }
#define WHITE_ 0xEEECE8D8u
#define WARM_ 0xF2D2B4CAu
#define DARK_ 0x4A403AA0u
/// Steam all over him.
static void cloud(int n)
{
    if (playing < 0) return;
    n = quality_much(n);
    for (int i = 0; i < n; i++) {
        const Cap *c = &caps[rolls(caps_n)];
        V3 p = bone_point(c->bone, vlerp(c->a, c->b, rnd(0, 1))), away = vunit(rball());
        away.y *= .3f;
        air_smoke(vadd(p, vmul(away, c->r)), vup(vmul(away, rnd(8, 18)), 7), rnd(19, 35), rnd(1.9f, 3.1f), i % 3 ? WHITE_ : WARM_);
    }
}
static void glow(V3 at, float life, float from, float to, unsigned colour) { air_add(&(Air){ AIR_GLOW, 1, at, (V3){ 0, 0, 0 }, life, from, to, 0, 0, 0, colour }); }
/// The explosion: light, fire, a wave over the ground, and a mushroom of steam.
static void boom(V3 p, float how)
{
    for (int k = 0; k < 2; k++) wave(p, k * .35f, 95 * how, 1);
    glow(vup(p, 25), .9f, 90 * how, 220 * how, 0xFFE8B8FFu);
    glow(vup(p, 20), 2.4f, 60 * how, 120 * how, 0xFF8A30C0u);
    float puff = fminf(how, 7);                              // the clouds go further, but no single one fills the whole sky
    int n = quality_much(how > 6 ? 40 : 26);
    for (int i = 0; i < n; i++) {
        V3 d = ahead(i * 360.f / n + rnd(-8, 8));
        air_smoke(vup(vadd(p, vmul(d, 12)), 3), vup(vmul(d, 46 * how), 3), 22 * puff, 3 + how * .12f, i % 2 ? DARK_ : WARM_);
        air_smoke(vup(vadd(p, vmul(d, 8)), rnd(15, 60)), vup(vmul(d, 6 + 8 * how), 10 + 3 * how), 26 * puff, 4.2f + how * .12f, i % 2 ? WARM_ : WHITE_);
        if (i % 2 == 0) air_flame(vup(vadd(p, vmul(d, rnd(6, 24))), rnd(2, 30)), vup(vmul(d, 24 * fmaxf(1, how * .5f)), 9 + how * 3), 9 * puff, 1.3f + how * .07f);
    }
    debris(vup(p, 3), 22, 26);
    sfx("blast", p, 1, 400, .42f); sfx("rumble", p, 1, 400, .6f);
}
static void bolt(void) { if (!ape_effect(E_LIGHTNING, vup(shown, .03f), 9, 8)) beast_bit(M_BOLT, shown, (V3){ 0, 0, 0 }, .5f, 9, .1f, 0); }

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
/// Where his right fist is in its blow at this moment of the move: down on the house, back up with it, down again without it, and up.
static float house_clock(float t)
{
    if (t < HOUSE_LIFT) return t;
    if (t < HOUSE_UP) return HOUSE_GRAB + (1.3f - HOUSE_GRAB) * smooth((t - HOUSE_LIFT) / (HOUSE_UP - HOUSE_LIFT));
    if (t < HOUSE_UP + HOUSE_SWING) { float k = (t - HOUSE_UP) / HOUSE_SWING; return 1.3f + .32f * k * k; }
    float on = 1.62f + (t - HOUSE_UP - HOUSE_SWING);
    return on < 1.95f ? on : on + 1.9f;                      // the two seconds his fist would lie there are left out
}
/// Which move he makes now, and where in it (-1 = by its own clock).
static int now_move(float *at)
{
    *at = -1;
    if (act == BLAST || act == FINAL) { if (act_time() < lasts[STEAMIN]) { *at = act_time(); return STEAMIN; } return STEAM; }
    if (act == GUST) { if (act_time() < 1.25f) { *at = act_time() * 1.28f; return STEAMIN; } *at = act_time() - 1.25f; return STEAMOUT; }
    if (act == STEAM) return STEAM;
    if (act == HOUSE) { *at = house_clock(act_time()); return SLAMR; }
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
    move_time = at >= 0 ? fminf(at, ends) : move_time + dt * (m == WALK ? quick() * PACE * (shigan_game() ? MARCH_PACE : 1) : 1);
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
    float box[6] = { 0, 0, 0, 135, 135, 135 };                  // around his hips, however he moves
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}

static void *texture_of(int i)
{
    const unsigned char *p = colotex_bin;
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
        float shine = .42f;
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
static int build(void)
{
    if (il2_alive(il2_held(root))) return 1;
    for (int i = 0; i < PARTS; i++) if (!picture_of(i)) return 0;
    void *m = il2_held(mesh_);
    if (!il2_alive(m)) { if (!skin_init() || !(m = skin_mesh(verts, verts_n, PARTS, 0, 0))) return 0; il2_drop(mesh_); mesh_ = il2_hold(m); }
    ape_borrow();
    il2_drop(root); root = 0;
    void *go = thing("DoggoLeveling_ColossalTitan", 0, shown, 0, 0), *tr = go_transform(go);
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
    say("the Colossal Titan is built: %d bones, %d corners", used_n, verts_n);
    return 1;
}
static void draw(void)
{
    void *tr = go_transform(il2_held(root));
    if (!tr) return;
    float over = phase == ENDED && !kit_going(&passage) ? (float)(now_s() - phase_at) : -1, big = kit_size(&passage, over, 14), was_big = drawn_big;
    V3 foot = vup(shown, -kit_sinks(3, over, 14));
    drawn_big = big;
    game_place(tr, foot, qturn(0, syaw, 0));
    if (big != was_big) game_scale(tr, (V3){ big, big, big });
#define DRAWN(p) (big == 1 && over < 0 ? (p) : vadd(foot, vmul(vsub(p, shown), big)))
    for (int i = 0; i < caps_n; i++) { void *j = il2_held(joint[i]); if (il2_alive(j)) game_place(j, DRAWN(w_[caps[i].bone].at), w_[caps[i].bone].q); }
    for (int i = 0; i < used_n; i++) { void *b = il2_held(bone_go[i]); if (il2_alive(b)) game_place(b, DRAWN(w_[used[i]].at), w_[used[i]].q); }
#undef DRAWN
}

// ---- me ----

static void got_me(void)
{
    if (dead_or_grabbed() || inside() || now_s() < safe_until || !colossal_here() || shigan_fresh()) return;
    safe_until = now_s() + 8; hot = 0;
    say_voice(V_KILL);
    kit_kills("The Colossal Titan got you", B_COLOSSAL);
}
/// How far this line is from one of his touch shapes. 0 = it touches.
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
/// How far I am from this hand or foot of his.
static int under(int b, int k) { while (b > k) b = rest[b].parent; return b == k; }      // the fingers belong to the hand
static float from_part(int part, V3 me, V3 feet)
{
    float best = 1e9f;
    for (int c = 0; c < caps_n; c++) if (under(caps[c].bone, key[part])) best = fminf(best, from_cap(c, me, feet, 0));
    return best < 1e8f ? best : to_line(key_at(part), me, feet) - 4;
}
static void catches(V3 me, float dt)
{
    V3 feet = vup(me, -1.4f);
    float t = act_time(), far = flat(me, shown), up = me.y - shown.y;
    double now = now_s();
    if (phase == COMING) {
        if (shigan_game()) return;                             // behind the wall he hurts nobody
        if (act == ARISE && t < .6f) { if (far < pick(48, 32) && up < 112) got_me(); else if (far < pick(315, 210) && now > flung_) { flung_ = now + 2; safe_until = fmax(safe_until, now + 1.5); kit_fling(me, shown, knocks() * mixf(75, 14, (far - 32) / pick(283, 178))); } }
        return;
    }
    if (phase != BATTLE) return;
    if (steams() && far < STEAM_WIDE && up < STEAM_TOP && up > -4) {      // his steam: off him, and who stays in it burns
        hot += dt;
        if (now > shove_) { shove_ = now + .45; throw_back(me, shown, 30); if (hot < .6f) tell("Hot steam! Get away from him"); }
        buzz(0, .5f, .05f); buzz(1, .5f, .05f);
        if (hot > HOT_FOR) { got_me(); return; }
    } else hot = fmaxf(0, hot - dt * .7f);
    if (act == GUST) {                                       // only off him, it is over at once
        if (t > GUST_AT && t < GUST_AT + .4f && far < STEAM_WIDE + 3 && up < STEAM_TOP && up > -4 && now > shove_) { shove_ = now + 1.2; kit_fling(me, shown, 30); buzz(0, 1, .2f); buzz(1, 1, .2f); }
        return;
    }
    if (act == FINAL) {
        if (t > FINAL_AT && t < FINAL_AT + .4f) {
            float d = vdist(me, vup(shown, clampf(up, 0, 90)));
            float k_ = pick(260, FINAL_KILLS), w_ = pick(1200, FINAL_THROWS);
            if (d < k_) got_me(); else if (d < w_ && now > flung_) { flung_ = now + 2; safe_until = fmax(safe_until, now + 1.5); kit_fling(me, shown, knocks() * mixf(110, 30, (d - k_) / (w_ - k_))); tell("The explosion throws you away!"); }
        }
        return;
    }
    if (act < 0) {                                           // under his feet while he walks
        if ((playing == WALK || playing == TURN) && up < 15 && (from_part(LFOOT, me, feet) < .2f || from_part(RFOOT, me, feet) < .2f)) got_me();
        return;
    }
    if (act == BLAST && t > BLAST_AT && t < BLAST_AT + .35f) {
        float d = vdist(me, vup(shown, clampf(up, 0, 90)));
        float k_ = pick(100, KILLS), w_ = pick(520, THROWS);
        if (d < k_) got_me(); else if (d < w_ && now > flung_) { flung_ = now + 2; shove_ = now + 1; safe_until = fmax(safe_until, now + 1.5); kit_fling(me, shown, knocks() * mixf(85, 25, (d - k_) / (w_ - k_))); tell("The explosion throws you away!"); }
        return;
    }
    EACH_BLOW {
        if (t < blows[i].from || t > blows[i].to + .3f) continue;
        if (t < blows[i].to && from_part(blows[i].with - 2, me, feet) < 1) { got_me(); return; }      // from the elbow or the knee down
        if (blows[i].down > 0 && t > blows[i].down && up < 11) {        // where it comes down nobody lives, and around it you fly
            V3 p = key_at(blows[i].with);
            float d = flat(me, p);
            if (d < CRUSH && t < blows[i].down + .2f) { got_me(); return; }
            if (d < 40 && now > shove_) { shove_ = now + .8; throw_back(me, p, mixf(32, 14, d / 40)); }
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
/// This part of him can be hurt just now. 0 1 his ankles, 2 his nape.
static int counts(int limb) { return !shigan_game() && (limb == 2 ? nape_open() : (limb == 0 || limb == 1) && phase == BATTLE && !down() && !steams() && !(act >= BLAST && act <= GUST) && act != STEAMIN); }
static const char *where_(void) { return shigan_game() ? "Nothing hurts him now. Beat the Armoured Titan!" : steams() || act == STEAMIN ? "The steam is too hot" : down() ? "Only his nape counts now" : "Only his nape and his ankles count"; }
static void hurt(int limb, float amount, V3 at, int blade)
{
    kit_cut(at, amount);
    if (limb == 2) { kit_struck(&life, syaw, shown, at, 5); tell("His nape! %.0f", down() ? amount : amount * STANDING); buzz(0, 1, .2f); buzz(1, 1, .2f); }
    else if (!blade && !kit_spear_now) tell("%.0f", amount);
    if (am_host) damage(limb, amount, my_actor); else net_msg(1, 0, "colo", "iifv", OP_HIT, limb, (double)amount, at);
}
/// What of him this line cuts, of all that can be hurt just now. -1: nothing. past: it goes into another part of him, and that does nothing.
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
        if (!blade_in(CUT_COLOSSAL, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, limb == 2 ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(limb, force, at, 1);
    }
}
/// A thunder spear went off here: only close to his nape it does something.
void colossal_speared(V3 p, int amount)
{
    if (!(colossal_here() && phase == BATTLE) || vdist(p, nape()) > NAPE_WIDE + 3) return;
    if (counts(2)) hurt(2, amount, p, 0); else past_(p);
}
float colossal_bone(V3 p, int *bone)
{
    float best = 1e9f;
    for (int i = 0; i < bones; i++) { float d = vdist(p, w_[i].at); if (d < best) { best = d; *bone = i; } }
    return best;
}
int colossal_bone_at(int b, V3 *at, Q4 *turn) { if (b < 0 || b >= bones) return 0; *at = w_[b].at; *turn = w_[b].q; return 1; }

void colossal_thrown(V3 p, float reach, int amount)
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
int colossal_touches(V3 p) { float away; V3 at; if (!colossal_here()) return 0; closest(p, p, &away, &at); return away < .5f; }
int colossal_aim(V3 from, V3 dir, float far, V3 *out)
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

// ---- rubble ----

static unsigned seed_;
static float roll01(void) { seed_ = seed_ * 1664525u + 1013904223u; return (seed_ >> 16) / 65535.f; }
#define ASH_ 0x423C38B0u
#define EARTH_ 0x867868C0u
static Q4 spun(V3 spin, Q4 q, float dt) { float a = vlen(spin) * dt * PI / 360; V3 x = vmul(vunit(spin), sinf(a)); return qmul((Q4){ x.x, x.y, x.z, cosf(a) }, q); }
static int stone_new(int which, V3 at, float wide)
{
    if (stones_n >= STONES) return -1;
    void *o = ape_stone(which, at, wide);
    int i = stones_n++;
    memset(&stones[i], 0, sizeof stones[i]);
    stones[i].go = o ? il2_hold(o) : 0; stones[i].from = at; stones[i].wide = wide; stones[i].born = now_s();
    stones[i].q = qturn(rnd(0, 360), rnd(0, 360), rnd(0, 360));
    return i;
}
static void stone_gone(int i) { drop(&stones[i].go); stones[i] = stones[--stones_n]; }
/// A broken piece that flies off, lies there and is gone.
static void splits(V3 at, V3 way, float wide)
{
    int i = stones_n < STONES - 9 ? stone_new(1 + rolls(4), at, wide) : -1;
    if (i < 0) return;
    stones[i].way = way; stones[i].spin = vmul(rball(), 360); stones[i].lasts = rnd(2.2f, 3.4f); stones[i].piece = 1;
}
/// The same stones on every screen: the numbers come from the seed.
static void hurls(int seed, V3 from, V3 goal)
{
    float far = vdist(from, goal);
    seed_ = (unsigned)seed * 2654435761u + 12345u;
    for (int i = 0; i < ROCKS; i++) {
        float a = roll01() * 6.2832f, wide = i ? 7 + roll01() * 28 : 0, time = clampf(far / 60, 1.4f, 3.6f) + i * .06f, size = i ? 6 + roll01() * 6 : 15;
        V3 to = vadd(goal, (V3){ cosf(a) * wide, 0, sinf(a) * wide }), way = vup(vmul(vsub(to, from), 1 / time), 7 * time);
        int k = stone_new(i, from, size);
        if (k < 0) continue;
        stones[k].way = way; stones[k].to = to; stones[k].spin = vmul(vunit(rball()), 900 / size); stones[k].lasts = time;
    }
    drop(&block);
    sfx("slabrip", from, 1, 200, .6f);
    for (int i = quality_much(10); i > 0; i--) air_smoke(vadd(from, vmul(rball(), 5)), vmul(rball(), 9), 11, 1.6f, i % 2 ? ASH_ : EARTH_);
}
/// What a foot, a fist or a kick throws up, and where it comes down again: the same on every screen.
static void rains(int seed, V3 from, V3 around, float wide, int many, float big)
{
    seed_ = (unsigned)seed * 2654435761u + 12345u;
    for (int i = 0; i < many; i++) {
        float a = roll01() * 6.2832f, out = sqrtf(roll01()) * wide, time = 1.7f + roll01() * 1.5f, size = big * (.55f + .6f * roll01());
        V3 to = vadd(around, (V3){ cosf(a) * out, 0, sinf(a) * out }), way = vup(vmul(vsub(to, from), 1 / time), 7 * time);
        int k = stone_new(1 + i % 4, from, size);
        if (k < 0) continue;
        stones[k].way = way; stones[k].to = to; stones[k].spin = vmul(vunit(rball()), 900 / size); stones[k].lasts = time;
    }
}
/// For the host: rocks for everyone.
static void rain(V3 from, V3 around, float wide, int many, float big)
{
    if (!am_host || stones_n > 30) return;
    around.y = floor_here(around, shown.y);
    int seed = rolls(1 << 20);
    net_msg(1, 0, "colo", "iivvfif", OP_RAIN, seed, from, around, (double)wide, many, (double)big);
    rains(seed, from, around, wide, many, big);
}
/// The wave from where he stamped: dust that runs over the ground. Who stands in its way is thrown over.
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
            for (int k = 0; k < n; k++) { V3 d = ahead(off + k * 360.f / n); air_smoke(vup(vadd(waves[i].at, vmul(d, r)), 1.2f), vup(vmul(d, 22), 3), 8 + r * .09f, .95f, k % 3 ? EARTH_ : ASH_); }
            if (quality() > 1) beast_bit(M_BROCK, vup(vadd(waves[i].at, vmul(ahead(off), r)), 1), vup(vmul(ahead(off), 9), 8), 1.2f, rnd(.4f, 1.3f), .05f, 1);
        }
        if (waves[i].hit || !have) continue;
        float d = flat(me, waves[i].at), up = me.y - 1.6f - waves[i].at.y;
        if (d > r + 3 || d < r - 6 || up > 3.2f || up < -6) continue;
        waves[i].hit = 1;
        if (now > shove_) { shove_ = now + .6; throw_back(me, waves[i].at, mixf(30, 14, r / waves[i].far)); shoved.y += 9; buzz(0, .9f, .2f); buzz(1, .9f, .2f); }
    }
}
/// He tears a piece out of the ground and lifts it over his head with both hands.
static void lifts(void)
{
    float at = act_time();
    if (!(act == THROW && at > 1.75f && at < THROW_AT)) { if (block && (act != THROW || at > THROW_AT + .4f)) drop(&block); return; }
    V3 p = vadd(between(), vmul(ahead(syaw), 2));
    if (!block) {
        void *o = ape_stone(0, p, 19);
        if (!o) return;
        block = il2_hold(o);
        V3 g = { p.x, shown.y, p.z };
        ape_torn(g, 2.6f); dust(g, 26, 14); sfx("slabrip", p, 1, 260, .5f);
        for (int i = quality_much(12); i > 0; i--) splits(vadd(g, vmul(rball(), 5)), vup(vmul(rball(), 11), 13), rnd(.7f, 2));
    }
    void *tr = go_transform(il2_held(block));
    if (tr) game_place(tr, p, qturn(20 + at * 14, syaw + 40, 10));
    if (now_s() > next_puff) { next_puff = now_s() + .09; air_smoke(vadd(p, vmul(rball(), 5)), (V3){ 0, -6, 0 }, 5, 1.1f, EARTH_); }
}

// ---- a house of the town ----

static Q4 qback(Q4 q) { return (Q4){ -q.x, -q.y, -q.z, q.w }; }
/// For the host: the house his fist can reach. He begins.
static int takes(void)
{
    Ruin r;
    if (!am_host || !strstr(map_name(), "Shiganshina") || phase != BATTLE) return 0;
    if (!ruins_near(vadd(pos, vmul(ahead(yaw + HOUSE_SIDE), HOUSE_FAR)), 20, R_HOUSE, 3, &r) || r.half.x > 16 || r.half.z > 16) return 0;
    grab_at = r.at; grabs = 1;
    net_msg(1, 0, "colo", "iv", OP_GRAB, grab_at);
    doit(HOUSE);
    return 1;
}
/// The house as something of its own, or a piece of the street if it is not to be had. mid: where its middle is now.
static uint32_t house_new(V3 at, V3 or_here, float *wide, Q4 *turn, V3 *arm, V3 *mid)
{
    Ruin r;
    V3 place;
    void *o = ruins_copy(at, &r, &place, turn);
    if (o) { *wide = clampf(fmaxf(r.half.x, r.half.z) * 2, 10, 18); *arm = qrot(qback(*turn), vsub(r.at, place)); *mid = r.at; return il2_hold(o); }
    *wide = 15; *arm = (V3){ 0, 0, 0 }; *mid = or_here; *turn = qturn(rnd(0, 360), rnd(0, 360), rnd(0, 360));
    o = ape_stone(0, or_here, 15);
    return o ? il2_hold(o) : 0;
}
/// His hand closes around it, and it goes up with his hand. The host takes it out of the town for everyone.
static void carries(void)
{
    float t = act_time();
    if (act != HOUSE) { if (held) { dust(held_now, 14, 8); debris(held_now, 10, 12); drop(&held); } return; }      // he was stopped: it falls to pieces
    V3 hand = key_at(RHAND);
    Q4 hq = w_[key[RHAND]].q;
    if (cue(24, .9)) sfx("coloswing", hand, 1, 200, .8f);
    if (cue(25, HOUSE_GRAB) && grabs) {
        drop(&held);
        held = house_new(grab_at, grab_at, &held_wide, &held_turn, &held_arm, &held_from);
        if (am_host) ruins_fell(grab_at);
        hand_turn = hq; held_now = held_from; held_q = held_turn;
        V3 g = { grab_at.x, shown.y, grab_at.z };
        ape_torn(g, 1.8f); dust(g, 20, 12); debris(g, 10, 13);
        sfx("slabrip", g, 1, 240, .55f); sfx("coloslam2", g, 1, 220, .9f);
    }
    if (cue(26, HOUSE_LIFT)) sfx("coloswing", hand, 1, 220, .6f);
    if (cue(27, HOUSE_UP)) sfx("coloswing", hand, 1, 240, 1);
    if (held) {
        if (t > HOUSE_AT + .5f) { drop(&held); return; }     // the message that it flies never came
        void *tr = go_transform(il2_held(held));
        held_q = qmul(qmul(hq, qback(hand_turn)), held_turn);
        held_now = vlerp(held_from, vup(hand, held_wide * .25f), smooth((t - HOUSE_GRAB) / .4f));
        if (tr) game_place(tr, vsub(held_now, qrot(held_q, held_arm)), held_q);
        if (now_s() > next_puff) { next_puff = now_s() + .09; air_smoke(vadd(held_now, vmul(rball(), 5)), (V3){ 0, -6, 0 }, 5, 1.1f, EARTH_); }
    }
    if (am_host && cue(28, HOUSE_AT)) {
        V3 h, goal = head_of(target, &h) ? vup(h, -1.4f) : vadd(shown, vmul(ahead(yaw), 70)), from = held ? held_now : hand;
        goal.y = floor_here(goal, goal.y);
        int seed = rolls(1 << 20);
        net_msg(1, 0, "colo", "iivvv", OP_HOUSE, seed, from, goal, grab_at);
        flings(seed, from, goal, grab_at);
        say_voice(V_GROWL);
    }
}
/// It flies: the same on every screen. It lands where the one he aimed at was when he let go.
static void flings(int seed, V3 from, V3 goal, V3 house)
{
    uint32_t go = held;
    Q4 q = held_q;
    V3 arm = held_arm, mid;
    float wide = held_wide, time = clampf(vdist(from, goal) / 60, 1.6f, 3.6f);
    held = 0; grabs = 0;
    if (!go) go = house_new(house, from, &wide, &q, &arm, &mid);
    seed_ = (unsigned)seed * 2654435761u + 12345u;
    V3 axis;
    axis.x = roll01() - .5f; axis.y = roll01() - .5f; axis.z = roll01() - .5f;
    float turns = 70 + 50 * roll01();
    if (stones_n >= STONES) stone_gone(stones_n - 1);
    int i = stones_n++;
    memset(&stones[i], 0, sizeof stones[i]);
    stones[i].go = go; stones[i].from = from; stones[i].wide = wide; stones[i].born = now_s(); stones[i].q = q; stones[i].arm = arm; stones[i].home = 1;
    stones[i].way = vup(vmul(vsub(goal, from), 1 / time), 7 * time); stones[i].to = goal; stones[i].spin = vmul(vunit(axis), turns); stones[i].lasts = time;
    sfx("coloswing", from, 1, 260, .5f);
    for (int k = quality_much(8); k > 0; k--) air_smoke(vadd(from, vmul(rball(), 6)), vmul(rball(), 9), 11, 1.6f, EARTH_);
}
static void stones_tick(V3 me, int have, float dt)
{
    for (int i = stones_n - 1; i >= 0; i--) {
        if (i >= stones_n) continue;
        double now = now_s();
        float t = (float)(now - stones[i].born), l = stones[i].lasts, u = fminf(t, l), wide = stones[i].wide;
        void *tr = go_transform(il2_held(stones[i].go));
        stones[i].q = spun(stones[i].spin, stones[i].q, dt);
        if (stones[i].piece) {
            if (t > l) { stone_gone(i); continue; }
            stones[i].way.y -= 20 * dt;
            V3 q = vadd(stones[i].from, vmul(stones[i].way, dt));
            if (q.y < shown.y + wide * .3f && stones[i].way.y < 0) { q.y = shown.y + wide * .3f; stones[i].way = (V3){ stones[i].way.x * .45f, stones[i].way.y * -.28f, stones[i].way.z * .45f }; stones[i].spin = vmul(stones[i].spin, .4f); }
            stones[i].from = q;
            if (tr) game_place(tr, vup(q, -fmaxf(0, (t - l + .5f) * 2 * wide)), stones[i].q);
            continue;
        }
        V3 to = stones[i].to, p = vup(vadd(stones[i].from, vmul(stones[i].way, u)), -7 * u * u), v = vup(stones[i].way, -14 * u), tail = vsub(p, vmul(vunit(v), wide * .4f));
        int home = stones[i].home;
        if (tr) game_place(tr, vsub(p, qrot(stones[i].q, stones[i].arm)), stones[i].q);
        if (have && t < l && to_line(p, me, vup(me, -1.4f)) < wide * .45f + .8f) { got_me(); if (!phase || i >= stones_n) return; }
        if (home && now > stones[i].next) {                  // a house: dust behind it, and a circle on the ground where it comes down
            stones[i].next = now + .1;
            air_smoke(tail, vmul(v, .12f), wide * .8f, 1.1f, EARTH_);
            float r = wide * .6f + 2;
            for (int k = 0; k < 16; k++) glow(vup(vadd(to, vmul(ahead(k * 22.5f + t * 40), r)), .5f), .16f, 2.6f, 2.6f, 0xFF5A20E0u);
        } else if (now > stones[i].next) {                   // hot smoke behind it, and embers
            stones[i].next = now + .06 / fmaxf(.3f, quality_much(10) / 10.f);
            air_smoke(tail, vmul(v, .12f), wide * 1.1f, 1.3f, ASH_);
            air_flame(vadd(tail, vmul(rball(), wide * .25f)), vmul(v, .45f), wide * .4f, .4f);
        }
        if (t < l) continue;
        stone_gone(i);
        if (have) { float d = vdist(me, to); if (d < wide * .6f + 2) got_me(); else if (d < wide + 9) throw_back(me, to, 16); }
        for (int k = quality_much(wide > 7 ? 7 : 4); k > 0; k--) splits(vup(vadd(to, vmul(rball(), wide * .3f)), 1.5f), vup(vadd((V3){ v.x * .25f, 0, v.z * .25f }, vmul(rball(), 11)), rnd(8, 15)), wide * rnd(.16f, .4f));
        dust(to, wide * 2.2f, 7); ape_torn(to, wide * .16f);
        if (home) {                                          // it breaks into rubble, and what it lands on with it
            sfx("crash", to, 1, 160, .7f); sfx("break", to, 1, 160, .45f); sfx("rumble", to, .9f, 160, 1);
            debris(vup(to, 2), 16, 15);
            for (int k = 0; k < 6; k++) { if (k % 3) beast_bit(M_BDUST, vup(vadd(to, vmul(rball(), wide * .5f)), 2), (V3){ 0, 1.5f, 0 }, 1.8f, wide * .5f, wide * .6f, 0); else beast_bit(M_LUMP, vup(vadd(to, vmul(rball(), wide * .5f)), 2), vup(vmul(rball(), 12), 8), 1.8f, 1.3f, .1f, 1); }
            if (am_host) ruins_smash(vup(to, 2), wide * .6f + 4, 8);
            continue;
        }
        for (int k = 0; k < 3; k++) air_flame(vadd(to, vmul(rball(), wide * .4f)), (V3){ 0, 3, 0 }, wide * .5f, .9f);
        sfx(i % 2 ? "coloslam2" : "crash", to, 1, 90, rnd(.75f, 1.05f));
        if (am_host) ruins_smash(to, 8, 4);
    }
}

void colossal_files(void) { if (!ok) colossal_init(); }     // Doggo Bosses came while the game runs
void colossal_init(void)
{
    if (!files()) return;
    ok = unpack();
    if (!ok) { say("the Colossal Titan's packs are broken"); return; }
    if (!(ok = skin_init())) say("the Colossal Titan: this game has no skin on bones");
}

// ---- every frame ----

/// For the host: every house around him.
static void razes(float far) { if (am_host) for (int i = 0; i < 9; i++) ruins_smash(vup(shown, 4), far * (i + 1) / 9, 8); }
#define SMOKE_GREY 0xC6BEB4E0u
#define SMOKE_DARK 0x867C74D8u
/// His last explosion: a wave of smoke around him, after ten seconds something glows in it and goes out again, then it grows, and everything explodes.
static void smokes(void)
{
    static double glow_next;
    float t = act_time();
    double now = now_s();
    if (cue(0, .9)) {
        sfx("coloswing", body(.5f), 1, 320, .45f); sfx("rumble", shown, 1, 320, .8f);
        wave(shown, 0, SMOKE * pick(4, 2), 1);
        int n = quality_much((int)pick(56, 38));
        for (int i = 0; i < n; i++) { V3 d = ahead(i * 360.f / n); air_smoke(vup(vadd(shown, vmul(d, 14)), rnd(4, 34)), vup(vmul(d, rnd(40, 118) * pick(4, 2)), 2), rnd(44, 66) * pick(2.6f, 1.6f), 7.5f, i % 3 ? SMOKE_GREY : SMOKE_DARK); }
    }
    if (t > .9f && t < FINAL_AT - .1f && now > next_puff) {
        static int turn_;
        int near = turn_++ & 1;                              // by turns one around him, so high that he is gone in it, and one further out. Few and big ones: many would be too much for the headset
        next_puff = now + pick(.26f, .34f) / fmaxf(2, quality_much(4));
        V3 d = vmul(ahead(rnd(0, 360)), near ? rnd(14, 38) : sqrtf(rnd(0, 1)) * SMOKE * pick(4, 2));
        air_smoke(vup(vadd(shown, d), near ? rnd(6, 104) : rnd(4, 40)), vup(vmul(vunit(d), 2.5f), 1.5f), rnd(58, 88) * pick(2.6f, 1.6f), 6.5f, rolls(3) ? SMOKE_GREY : SMOKE_DARK);
        if (!rolls(3)) cloud(2);
    }
    if (now > hiss_at && t < FINAL_AT - .5f) { hiss_at = now + 1.1; sfx("flame", body(.7f), 1, 260, .45f); }
    float k = t < FINAL_ORANGE || t > FINAL_AT ? 0 : t < FINAL_ORANGE + 4.5f ? .45f * sinf((t - FINAL_ORANGE) / 4.5f * PI) : t < 16.5f ? 0 : powf((t - 16.5f) / (FINAL_AT - 16.5f), 1.6f);
    if (cue(1, FINAL_ORANGE)) sfx("ignite", body(.6f), 1, 320, .4f);
    if (cue(2, 16.5)) { sfx("ignite", body(.6f), 1, 400, .3f); speaks(V_ROAR); }
    if (k > .01f && now > glow_next) {
        glow_next = now + .09;
        glow(body(.55f), .32f, 40 + 190 * k, 44 + 200 * k, 0xFF822800u | (unsigned)(70 + 185 * k));
        glow(body(rnd(0, 1)), .35f, 14 + 70 * k, 10 + 60 * k, 0xFFC06000u | (unsigned)(60 + 170 * k));
        if (t > 16.5f) { buzz(0, .6f * k, .09f); buzz(1, .6f * k, .09f); }
    }
    if (cue(3, FINAL_AT)) { bolt(); boom(shown, pick(16.8f, 8.4f)); boom(vup(shown, 60), pick(9, 4.5f)); razes(pick(420, 200)); rain(vup(shown, 20), shown, 170, 16, 11); sfx("blast", vup(shown, 40), 1, 600, .3f); }
}
static void looks(void)
{
    double t = now_s();
    float at = act_time();
    if (act == ARISE && cue(0, 0)) { boom(shown, phase == COMING ? pick(4.8f, 3.6f) : 1); if (phase == COMING) { bolt(); if (!shigan_game()) razes(pick(128, 85)); } }
    if (act == ARISE && !shigan_game() && phase == COMING && cue(2, .35)) rain(vup(shown, 12), shown, 105, 14, 9);
    if (act == ARISE && cue(1, 2.2)) speaks(V_ROAR);
    if (act == BLAST) {
        if (cue(0, .1)) sfx("ignite", body(.6f), 1, 260, .5f);
        if (at < BLAST_AT) {                                 // he glows more and more
            if (t > next_puff) { next_puff = t + .12; float k = at / BLAST_AT; glow(body(rnd(0, 1)), .5f, 12 + 34 * k, 8 + 26 * k, 0xFF8C3800u | (unsigned)(60 + 150 * k)); }
        } else if (cue(1, BLAST_AT)) { bolt(); boom(shown, pick(4.5f, 3)); razes(pick(180, 120)); }
    }
    if (act == FINAL) smokes();
    if (act == GUST && cue(0, GUST_AT)) { cloud(22); sfx("flame", body(.7f), 1, 240, .9f); sfx("coloswing", body(.7f), 1, 240, .6f); }
    if ((act == DOWN && cue(2, 1.6)) || (act == KILLED && cue(2, 2))) { V3 p = vadd(shown, vmul(ahead(syaw), 10)); sfx("coloslam1", shown, 1, 260, .9f); dust(p, 26, 18); debris(p, 14, 14); }
    if (act == KILLED && cue(3, 4.05)) { V3 p = vadd(shown, vmul(ahead(syaw), 34)); sfx("coloslam1", p, 1, 300, .75f); dust(p, 34, 24); }
    EACH_BLOW {
        int n = 4 + (int)(blows[i].from * 4) % 12;
        V3 p = key_at(blows[i].with);
        if (cue(n, fmaxf(0, blows[i].from - .2f))) sfx("coloswing", p, 1, 170, rnd(.85f, 1.1f));
        if (blows[i].down > 0) { if (cue(n + 12, blows[i].down)) { p.y = shown.y + .5f; ape_torn(p, 1.6f); sfx(rolls(2) ? "coloslam1" : "coloslam2", p, 1, 220, rnd(.9f, 1.1f)); dust(p, 26, 12); debris(p, 12, 17); if (am_host) ruins_smash(vup(p, 2), 14, 8);
            wave(p, 0, act == STOMP || act == STOMPS ? 95 : 80, 0);          // a wave over the ground, and rocks that rain down
            V3 h, to = hunting && head_of(target, &h) && flat(h, p) < 90 ? vlerp(p, h, .75f) : p;
            rain(vup(p, 3), to, act == DOUBLE ? 62 : 48, (mad() ? 3 : 0) + (act == DOUBLE ? 10 : act == STOMPS ? 6 : 8), 6); } }
        else if (am_host && at > blows[i].from && at < blows[i].to && p.y < shown.y + 25 && !rolls(5)) ruins_smash(p, 10, 5);
    }
    if ((act == SWEEPL || act == SWEEPR) && cue(29, 1.75)) rain(key_at(act == SWEEPL ? LHAND : RHAND), vadd(shown, vmul(ahead(syaw), 105)), 45, mad() ? 9 : 7, 7);      // half a street flies
    if (act == KICK && cue(29, 1.3)) { V3 p = key_at(RFOOT); if (am_host) ruins_smash(vup(vadd(shown, vmul(ahead(yaw), 30)), 4), 24, 8); dust(p, 24, 10); rain(vup(p, 2), vadd(shown, vmul(ahead(syaw), 125)), 38, mad() ? 11 : 8, 9); }
    if (act == SWAT && cue(29, 1.7) && spears_wiped(nape(), NAPE_WIDE + 4) > 0) tell("He wiped your thunder spear off his nape!");      // his hand is on it
    if (act == CLAP && cue(29, 1.62)) { V3 p = between(); sfx("coloslam1", p, 1, 260, 1.15f); for (int i = quality_much(12); i > 0; i--) { V3 d = vunit(rball()); air_smoke(vadd(p, vmul(d, 4)), vmul(d, 30), 11, 1.1f, WHITE_); } }
    if (act == THROW && am_host && cue(28, THROW_AT)) {
        V3 h, goal = head_of(target, &h) ? vup(h, -1.4f) : vadd(shown, vmul(ahead(yaw), 70)), from = vadd(between(), vmul(ahead(syaw), 5));
        goal.y = floor_here(goal, goal.y);
        int seed = rolls(1 << 20);
        net_msg(1, 0, "colo", "iivv", OP_ROCKS, seed, from, goal);
        hurls(seed, from, goal);
    }
    if ((steams() || act == STEAMIN) && act != FINAL) {
        if (t > next_puff) { next_puff = t + .07; cloud(5); }
        if (t > hiss_at) { hiss_at = t + 1.1; sfx("flame", body(.7f), 1, 220, .55f); }
    } else if (t > next_puff && act != BLAST && act != FINAL) { next_puff = t + (phase == ENDED ? .06 : .45); cloud(phase == ENDED ? 5 : 1); }      // he always steams a little, and more when he is dead
    if (playing == WALK || playing == TURN) {                // his steps
        int foot = key_at(LFOOT).y < key_at(RFOOT).y ? 0 : 1;
        if (foot != foot_was) {
            if (foot_was >= 0) { V3 p = key_at(foot ? RFOOT : LFOOT); p.y = shown.y + .3f; sfx(foot ? "colostep2" : "colostep1", p, playing == WALK ? 1 : .7f, 170, rnd(.92f, 1.08f)); dust(p, 12, 8); if (am_host) ruins_smash(vup(p, 3), 9, 5); }
            foot_was = foot;
        }
    }
}
void colossal_tick(float dt)
{
    if (phase > OFF && phase < ENDED) kit_left[3] = phase == COMING ? 1 : part01;
    double t = now_s();
    V3 me = { 0, 0, 0 };
    if (!in_room) { if (phase) remove_him(); return; }
    if (!phase || dt <= 0) return;
    if (!game_player()) { clear(); return; }                 // a new level
    if (am_host && colossal_here()) lead(dt); else if (colossal_here() && t - heard > 12) { remove_him(); return; }
    if (phase == ENDED && (kit_going(&passage) ? kit_gone(&passage) : t - phase_at > 14)) { remove_him(); return; }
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
    kit_life(&life, (KitBone *)w_, rest, bones, shown, syaw, key[CHEST], key[NECK], key[HEAD], seen, act < 0 || (act >= SLAML && act <= STOMP && at < 1) || (act == THROW && at > 2.2f && at < THROW_AT) || (act == SPECIAL && at < 1) || (act == REACH && at < 1.4f) || (act >= DOUBLE && act <= CLAP && at < 1) ? .85f : 0, act < 0 ? 1 : .2f, 3.4f, dt);
    if (phase == COMING && kit_new(&passage) && t - phase_at < 1.5) kit_come(&passage, 3, shown);
    draw();
    kit_steam(&passage, 3, (KitBone *)w_, bones, shown, phase == ENDED && !kit_going(&passage) ? (float)(t - phase_at) : -1, 14);
    looks();
    lifts(); carries();
    stones_tick(me, have && !inside(), dt);
    if (!phase) return;
    waves_tick(me, have && !inside());
    if (vlen(shoved) > .5f && have && !inside()) { push_me(vmul(shoved, dt)); shoved = vmul(shoved, expf(-2.4f * dt)); } else shoved = (V3){ 0, 0, 0 };
    kit_follow(SAYS, key_at(HEAD));
    if (!colossal_here()) return;
    if (have && !inside()) { catches(me, dt); if (!colossal_here()) return; blades(); }
}
