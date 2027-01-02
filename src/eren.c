// The Attack Titan: the model out of the menu of Attack on Quest 0.3.1, with the moves the game's own titans had in that version. They were made by the makers of Attack on
// Quest and are used here with their permission ("Mini, Attack on Quest", 29 December 2026) and with credit to them. They are not ours.
// All of it is inside the mod (eren.pak, erentex.bin and two sounds in sounds.pak, made by tools/attack.py), so the version of the game does not matter.
// His own blows, the way he falls and how he burns were made for this mod (tools/erenmoves.py, tools/erenskin.py).
// Three fights in one, as the maker of the mod wrote them down (31 December): 1. A few cuts in his legs, and he falls. 2. He gets up with crystal on his legs and his nape. Three
// hits of 1,100 or more break the crystal of a leg, then that leg takes 5 to 10 cuts, quickly, or it grows back. Then the other leg, he falls, and 1,100 damage break the crystal
// on his nape. 3. He goes berserk and burns: 5,000 damage to his legs, and 1,500 more for each other player, brings him down, and only his glowing back counts, and only then.
// Nobody hurt him for a minute: he gets slow, until somebody has hit him again.
// The same numbers and messages as AttackTitan.cs of the PC mod: change them only in both. The host moves him and counts. Every player's own game says whether he got
// that player, and what that player's blades hit.
#include "records.h"
#include "bosspak.h"
#include "ape.h"
#include "arena.h"
#include "beasts.h"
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
#include "sfx.h"
#include "titans.h"
#include "vec.h"
#include "air.h"
#include "ruins.h"
#include "kit.h"
#include "ways.h"
#include "world.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
void extra_boss_nape(V3 nape, float feet);                   // extra.c

// out of doggobosses.pak: see files() and bosspak.inc. 0 as long as Doggo Bosses is not here
static const unsigned char *eren_pak, *eren_pak_end, *erentex_bin, *erentex_bin_end, *erencrystal_pak, *erencrystal_pak_end;
static int files(void) { eren_pak = bosspak_file("eren.pak", &eren_pak_end); erentex_bin = bosspak_file("erentex.bin", &erentex_bin_end); erencrystal_pak = bosspak_file("erencrystal.pak", &erencrystal_pak_end); return eren_pak && erentex_bin && erencrystal_pak; }

enum { REST, GUARD, WALK, RUN, LIMP, HOOK, HEEL, SPIN, JUMP, STOMP, SWEEP, ROAR, DOWNED, KILLED, COMBO, UPPER, CHARGE, HAMMER, OVERHEAT, RAPID, BACK, SIDEL, SIDER, POUND, LEAP, BITE, BACKFIST, HURL, MOVES };
enum { OFF, COMING, ONE, HARDENS, FIRM, ANGRY, TWO, OVER };
enum { CRYSTAL, BARE, LAME, HEALS };                     // how a leg is in the second part
enum { OP_STATE, OP_HIT, OP_GONE, OP_VOICE, OP_ROCK };
enum { HIPS, HEAD, LARM, RARM, LFORE, RFORE, LHAND, RHAND, LUPLEG, RUPLEG, LLEG, RLEG, LFOOT, RFOOT, CHEST, NECK };
enum { V_ROAR, V_HURT, V_KILL, V_BREAK, VOICES };
enum { RUNS = 2 };                                // what else the host says about how he goes
#define NORMAL_HEALTH 5000                                   // normal: what his bare nape can take
#define REST_COMBO 6                                         // so long he walks around you after a combo, and after one blow 2 to 3
#define FIRE_HEALTH 12000                                    // the last part: what his back can take
#define STRONG 1100                                          // a weaker hit does nothing to crystal
#define NAPE_BREAKS 1100
#define CRACKS 3
#define AGAIN 3                                              // cuts in a leg that heals, and he falls again
#define BLAST_WIDE 70.f                                      // when his nape breaks: so close it throws you, and so far
#define BLAST_FAR 55.f
#define QUICKLY 25                                           // seconds for the cuts, then the crystal is back
#define HOLD 6.8f                                            // so much longer he lies in the second part
#define NAPE_FROM 2.3f                                       // while he lies there
#define NAPE_TO 9.f
#define BACK_FROM 1.f                                        // while he is too hot
#define BACK_TO 7.2f
#define GETS_UP 8.6f                                         // here in the move he starts to get up
#define HEAT 1.f
#define LEGS_TAKE 5000.f                                     // berserk: this much damage to his legs brings him down
#define LEGS_MORE 1500.f                                     // and this for each other player
#define BORED 60                                             // nobody hurt him for so long: he gets slow
#define COOLDOWN 2.6
#define COOLDOWN_FIRE .8                                     // berserk: hardly a rest between his combos
#define FAST 1.35f                                           // and every blow is that much faster
#define THROW_AT 1.78f
#define LIFT_AT .78f
#define ROCK_WIDE 5.5f
#define SEES 120
#define FORGETS 250
#define NEAR_STOP 9
#define SHOCK_AT 1.
#define SHOCK_WIDE 9
#define HAMMER_AT 1.12
#define HAMMER_WIDE 5.5f
#define WAVE_WIDE 17                                         // the wave of his great blow into the ground throws you back
#define WAVE_FIRE 28
#define IGNITES 1.05
#define BLOW_WIDE .9f                                        // how much wider than his fist or foot a blow is
static const V3 back_ = { .1f, .26f, -2 };                   // between his shoulder blades
static const float lasts[MOVES] = { 0, 0, 0, 0, 0, 1.75f, 1.9f, 1.7f, 3, 2.2f, 3.6f, 4, 11.4f, 1e9f, 2.25f, 1.75f, 2.2f, 2.6f, 8.4f, 3.7f, .95f, .95f, .95f, 3.2f, 2.35f, 1.85f, 1.95f, 2.75f };
static const float into[MOVES] = { .45f, .35f, .4f, .35f, .5f, .18f, .18f, .18f, .2f, .22f, .18f, .35f, .2f, .3f, .15f, .18f, .2f, .22f, .2f, .15f, .12f, .12f, .12f, .16f, .16f, .14f, .14f, .18f };
static const float speed[MOVES] = { 0, 0, 9.85f, 28, 8.5f };
static const float rate[MOVES] = { 1, 1, 1, .757f, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
// what of him hits you in each blow (numbers of the touch shapes), from when to when
static const struct { int move, a, b; float from, to; } blows[] = {
    { HOOK, 10, 11, .55f, 1 }, { COMBO, 7, 8, .26f, .46f }, { COMBO, 10, 11, .74f, 1 }, { COMBO, 7, 8, 1.22f, 1.52f }, { UPPER, 10, 11, .54f, .92f }, { CHARGE, 9, 13, .55f, 1.45f }, { CHARGE, 12, 4, .55f, 1.45f },
    { HAMMER, 8, 11, .98f, 1.25f }, { RAPID, 7, 8, .32f, .5f }, { RAPID, 10, 11, .62f, .78f }, { RAPID, 7, 8, .9f, 1.06f }, { RAPID, 10, 11, 1.18f, 1.34f }, { RAPID, 7, 8, 1.46f, 1.62f }, { RAPID, 10, 11, 2.3f, 2.78f },
    { HEEL, 3, 4, .75f, 1.25f }, { SPIN, 3, 4, .5f, 1.1f }, { JUMP, 3, 4, 1.45f, 2.05f }, { JUMP, 0, 1, 1.45f, 2.05f }, { STOMP, 3, 4, .8f, 1.1f }, { SWEEP, 0, 1, .35f, 1.85f },
    { POUND, 10, 11, .5f, .72f }, { POUND, 7, 8, .84f, 1.02f }, { POUND, 10, 11, 1.14f, 1.32f }, { POUND, 7, 8, 1.42f, 1.58f }, { POUND, 10, 11, 1.68f, 1.84f }, { POUND, 8, 11, 2.28f, 2.5f },
    { LEAP, 10, 11, 1, 1.32f }, { LEAP, 3, 13, .9f, 1.25f }, { BITE, 12, 12, .42f, .76f }, { BITE, 8, 11, .42f, .66f }, { BACKFIST, 10, 11, .4f, .88f }, { BACKFIST, 7, 8, 1.1f, 1.38f },
};
// where a fist goes into the ground: the move, 0 left 1 right 2 both, when, so close it gets you, and so far the wave throws you
static const struct { int move, with; float when, kill, wide; } slams[] = { { POUND, 1, .62f, 4.5f, 13 }, { POUND, 0, .94f, 4.5f, 13 }, { POUND, 1, 1.24f, 4.5f, 13 }, { POUND, 0, 1.52f, 4.5f, 13 }, { POUND, 1, 1.78f, 4.5f, 14 }, { POUND, 2, 2.42f, 7.5f, 28 }, { LEAP, 1, 1.26f, 7.5f, 30 } };
#define SLAMS ((int)(sizeof slams / sizeof *slams))

// ---- what is in the pack ----

#define BONES 60
#define NUMBERS 23
#define PARTS 3                                              // his body, his face, his hair
#define CAPS 24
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

static int unpack(void)
{
    if (!eren_pak) return 0;                                   // Doggo Bosses is not here
    const unsigned char *p = eren_pak + 4;
#define INT4() (p += 4, *(const int *)(p - 4))
    if (memcmp(eren_pak, "ERN1", 4)) return 0;
    bones = INT4(); rest = (const Rest *)p; p += bones * sizeof(Rest);
    key = (const int *)p; p += 64;
    caps_n = INT4(); caps = (const Cap *)p; p += caps_n * sizeof(Cap);
    nape_ = *(const V3 *)p; p += 12;
    int n = INT4(); fps = INT4();
    if (bones > BONES || n != MOVES || caps_n > CAPS) return 0;
    for (int i = 0; i < MOVES; i++) { moves[i].n = INT4(); moves[i].ends = *(const float *)p; p += 4; moves[i].loop = INT4(); moves[i].f = p; p += moves[i].n * (20 + bones * 8); }
    verts_n = INT4(); verts = (const Vert *)p; p += verts_n * sizeof(Vert);
    binds = (const Mat *)p; p += bones * sizeof(Mat);
    for (int i = 0; i < PARTS; i++) { tris[i].n = INT4(); tris[i].t = (const uint16_t *)p; p += (tris[i].n + tris[i].n % 2) * 2; }
    return p == eren_pak_end;
}

// ---- how it stands ----

static int phase, act = -1, flags, target = -1, cues, walking, hunting, leads, soon, ok;
static double phase_at, act_at, heard, next_send, next_full, quiet, next_attack, next_target, next_way, last_hurt, next_grunt, next_dodge, angry_until;
static float health, most_, part01, yaw, heat, nape_done;
static int cuts, need = 5;                                   // the cuts in his legs, and how many it takes now
static struct { int is, count; double at; } legs[2], saw_leg[2];
static int saw = -1, saw_cuts;
static int last_blow, chain, roared, angry_at;                // whom he is after because that one hurt him
static V3 pos, home, way_;                                   // what the host says
// what I see
static uint32_t root, joint[CAPS], bone_go[BONES] /* their Transforms */, look_mat[PARTS + 2], look_tex[PARTS + 2], bump_tex[2], glow_tex[2], skin_r, mesh_, speaker;
static V3 shown, hip_now, hip_was;
static float syaw, move_time, blend_for, old_time, head_w;
static double blend_at, safe_until, next_thrown, next_steam;
static float burn;
static double shove_, next_rage;
static V3 shoved;
static double next_flame, next_hot;
static int burning;                                          // he wears his burning skin
static int playing = -1, before = -1, stepped;
static Q4 q_now[BONES], q_was[BONES];
static int used[BONES], used_n;
static struct { V3 at; Q4 q; } w_[BONES];                    // each bone in the world
static Voice says = { { { "erenroar" }, { "erenhurt1", "erenhurt2", "erenhurt3" }, { "erenkill1", "erenkill2" }, { "erenbreak" } }, { 1, .8f, .9f, 1 }, { 0 }, 0, 0, 0 };
#define SAYS (&says)
static Life life;
static Passage passage;
static float drawn_big;
static uint32_t rock;
static int rock_flies, said = -1, links;
static double said_at;

int eren_here(void) { return phase > OFF && phase < OVER; }
V3  eren_at(void) { return shown; }
static int fights(void) { return phase == ONE || phase == FIRM || phase == TWO; }
/// A leg of his is cut open: he does not limp, it makes him angry.
static int wild(void) { return phase == FIRM && (legs[0].is >= LAME || legs[1].is >= LAME); }
/// His nape was not broken. He stands again and his legs heal: now both his legs and his nape can be hurt.
static int mends(void) { return phase == FIRM && (legs[0].is == HEALS || legs[1].is == HEALS); }
/// The hard one goes berserk when the crystal on his nape breaks. The normal one does not: his nape is bare then and can be cut.
static int hard_(void) { return hard_of(14); }
static int bare_(void) { return !hard_() && phase == FIRM && nape_done >= NAPE_BREAKS; }
static float heals_for(void) { return hard_() ? 22 : 32; }
static float healed(int k) { return clamp01((float)(now_s() - legs[k].at) / heals_for()); }
static const char *leg_name(int k) { return k ? "right" : "left"; }
static int down(void) { return act == DOWNED || act == OVERHEAT; }
/// Berserk his blows are faster. What he says and how he lies there are not.
static int slug;
static double tired_until;
static int tired(void) { return now_s() < tired_until; }
/// So many seconds until he gets slow, if nobody hurts him.
static float awake(void) { return (float)(BORED - (now_s() - fmax(last_hurt, phase_at))); }
static float legs_need(void) { return LEGS_TAKE + LEGS_MORE * (in_room && people_n > 1 ? people_n - 1 : 0); }
static float tempo_of(int m) { int blow = m >= HOOK && m != ROAR && m != DOWNED && m != KILLED && m != OVERHEAT; return (phase == TWO && blow ? FAST : 1) * (slug && blow ? .65f : 1); }
static float act_time(void) { return (float)(now_s() - act_at) * tempo_of(act); }
static int nape_open(void) { return mends() || (phase == FIRM && act == DOWNED && act_time() > NAPE_FROM && act_time() < NAPE_TO + HOLD); }
static int back_open(void) { return phase == TWO && act == OVERHEAT && act_time() > BACK_FROM && act_time() < BACK_TO; }
static float quick(void) { return (phase == TWO ? 2 : wild() && hard_() ? 1.35f : 1) * (tired() ? .5f : 1); }
static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static float towards(float a, float b, float step) { float d = angle_to(a, b); return a + clampf(d, -step, step); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 bone_point(int b, V3 p) { return vadd(w_[b].at, qrot(w_[b].q, p)); }
static V3 key_at(int k) { return w_[key[k]].at; }
static V3 nape(void) { return bone_point(key[NECK], nape_); }
static V3 back_point(void) { return bone_point(key[CHEST], back_); }
static float clock_of(int m, float t)
{
    if (m == DOWNED && phase == FIRM && t > 6.3f) t = t > 6.3f + HOLD ? t - HOLD : 2.9f + fabsf(t - 6.3f - HOLD / 2);      // he lies there and breathes
    return t * rate[m];
}
/// A few cuts in the first part, 5 to 10 in the second: more with more players and on hard.
static int needs(void)
{
    float n = frost_crowd(14);
    int hard = hard_(), a = (int)lroundf(phase == ONE ? 5 * n * (hard ? .7f : 1) : 4 + n * (hard ? 1.5f : 1));
    return phase == ONE ? a < 2 ? 2 : a > 20 ? 20 : a : a < 5 ? 5 : a > 10 ? 10 : a;
}
static void stone_again(void);

void eren_again(void)                                        // the shapes go, he himself stays
{
    drawn_big = 0;
    for (int i = 0; i < CAPS; i++) { il2_drop(joint[i]); joint[i] = 0; }
    for (int i = 0; i < BONES; i++) { il2_drop(bone_go[i]); bone_go[i] = 0; }
    il2_drop(speaker); speaker = 0;
    stone_again();
    drop(&root); drop(&mesh_);
    il2_drop(skin_r); skin_r = 0; burning = 0;
    for (int i = 0; i < PARTS + 2; i++) { drop(&look_mat[i]); drop(&look_tex[i]); if (i < 2) { drop(&bump_tex[i]); drop(&glow_tex[i]); } }
}
static void clear(void)
{
    eren_again();
    kit_hush(SAYS);
    memset(&life, 0, sizeof life); memset(&passage, 0, sizeof passage); drawn_big = 0;
    phase = OFF; act = playing = -1; flags = leads = hunting = walking = 0;
    burn = 0; shoved = (V3){ 0, 0, 0 };
    cuts = 0; nape_done = 0; memset(legs, 0, sizeof legs); saw = -1;
    drop(&rock); rock_flies = 0; said = -1; links = 0;
}
static void remove_him(void) { clear(); quiet = now_s() + 2; }      // late messages must not bring him back

const char *eren_status(void)
{
    static char s[360];
    char l[2][70];
    if (phase == COMING) return "The Attack Titan is coming!";
    if (phase == HARDENS) return "The Attack Titan's legs and nape turn into crystal!";
    if (phase == ANGRY) return "The Attack Titan goes berserk!";
    if (!fights()) return "He is not here.";
    if (phase == ONE) snprintf(s, sizeof s, "Attack Titan: cut his legs, %d of %d.", cuts, need);
    else if (bare_()) snprintf(s, sizeof s, "Attack Titan: his nape is bare, %d%% health left. %s", (int)ceilf(part01 * 100), nape_open() ? "Cut it!" : "Bring him down again: open both legs.");
    else if (phase == FIRM && down() && !mends()) return "He is down! One hit of 1,100 or more breaks the crystal on his nape.";
    else if (phase == FIRM && mends()) snprintf(s, sizeof s, "He stands again, but his legs still heal. Hit his nape with 1,100 or more, or cut one leg %d times: left %d, right %d. Hard again in %.0f seconds.", AGAIN, legs[0].count, legs[1].count, fmaxf(0, heals_for() * (1 - healed(0))));
    else if (phase == FIRM) {
        for (int k = 0; k < 2; k++)
            if (legs[k].is == CRYSTAL) snprintf(l[k], sizeof l[k], "crystal, %d of %d hits with 1,100 or more", legs[k].count, CRACKS);
            else if (legs[k].is == BARE) snprintf(l[k], sizeof l[k], "bare, %d of %d cuts, %.0f seconds left", legs[k].count, need, fmax(0, QUICKLY - now_s() + legs[k].at));
            else strcpy(l[k], "done");
        snprintf(s, sizeof s, "Attack Titan. Left leg: %s. Right leg: %s.", l[0], l[1]);
    } else snprintf(s, sizeof s, "Attack Titan, berserk: %d%% health left. %s", (int)ceilf(part01 * 100), back_open() ? "He is down! Cut his glowing back!" : "");
    if (phase == TWO && !back_open()) { size_t n = strlen(s); snprintf(s + n, sizeof s - n, "Cut his legs to bring him down: %d of %d damage.", (int)(fminf(heat, 1) * legs_need()), (int)legs_need()); }
    size_t n = strlen(s);
    if (tired()) snprintf(s + n, sizeof s - n, " <b>He is slow now</b>, until somebody has hit him."); else if (awake() < 45) snprintf(s + n, sizeof s - n, " Slow in %.0f seconds if nobody hits him.", fmaxf(0, awake()));
    return s;
}

// ---- the host ----

static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }
static void doit(int what)
{
    slug = tired();                                          // this blow is a slow one, from its beginning to its end
    act = what; act_at = now_s(); cues = 0; soon = 1;
}
static void speaks(int what);
static void say_voice(int what) { net_msg(1, 0, "eren2", "ii", OP_VOICE, what); speaks(what); }

static void send_state(int sure)
{
    double t = now_s();
    soon = 0;
    next_send = t + .125;
    heard = t;
    float f[NUMBERS + 1] = { phase, pos.x, pos.y, pos.z, yaw, act, act >= 0 ? (float)(t - act_at) : 0, part01, flags | (tired() ? 4 : 0) | (slug ? 8 : 0), hunting ? target : -1, walking, clamp01(heat / HEAT), (float)(t - phase_at), most_, cuts, need, nape_done, legs[0].is, legs[0].count, (float)(t - legs[0].at), legs[1].is, legs[1].count, (float)(t - legs[1].at), clampf(awake(), 0, 99) };
    net_msg(sure, 0, "eren2", "iF", OP_STATE, f, NUMBERS + 1);
}

void eren_summon(V3 where)
{
    if (!ok || now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    remove_him();
    quiet = 0;
    leads = 1;
    home = pos = shown = where;
    yaw = syaw = boss_facing();                              // the way the game's own bosses face here, whoever called him
    ways_who = 4; ways_clear();
    most_ = health = FIRE_HEALTH * frost_crowd(14);
    part01 = 1; target = -1; last_hurt = -100; next_way = 0;
    heat = 0; last_blow = chain = -1; roared = slug = 0; angry_until = tired_until = 0;
    next_attack = now_s() + 6;
    next(COMING);
    doit(ROAR);
    send_state(1);
    frost_announce("Lightning! The Attack Titan is here!");
}
static void escapes(void) { if (!eren_here() || !root) { remove_him(); return; } tell("The Attack Titan is leaving!"); walking = 0; phase = OVER; phase_at = now_s(); act = -1; flags = leads = 0; kit_go(&passage, 1, shown); }
void eren_dismiss(void) { if (!am_host || !phase) return; net_msg(1, 0, "eren2", "ii", OP_GONE, 0); escapes(); }
static void falls(void);
static void leg_done(int k);
static void nape_goes(void);
void eren_weaken(int percent)
{
    if (!am_host || !fights()) { note("Not now: he can't be hurt"); return; }
    if (phase != TWO && !bare_()) {                          // no health yet: one step further
        if (down() || mends()) nape_goes(); else if (phase == ONE) falls(); else leg_done(legs[0].is == LAME);
        note("The Attack Titan: on to the next step of the fight");
        return;
    }
    health = fmaxf(1, health * (100 - percent) / 100);
    part01 = health / most_;
    soon = 1;
    note("The Attack Titan lost %d%% of his health", percent);
}
void eren_order(int what)
{
    if (!am_host || !fights() || down()) { note("Not now: he can't do that"); return; }
    target = my_actor; hunting = 1; next_target = now_s() + 15;
    if (what < 0) { say_voice(V_ROAR); note("He is coming for you"); soon = 1; return; }
    if (act >= 0) { note("Wait until he is done"); return; }
    next_attack = now_s() + COOLDOWN + 2;
    chain = -1;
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
static int gait(void) { return !walking ? hunting ? GUARD : REST : flags & RUNS ? RUN : WALK; }

/// How far this move has carried him by now: x to his side, z ahead.
static V3 gone(int m, float time)
{
    const Move *o = &moves[m];
    float f = clampf(time * fps, 0, o->n - 1.001f);
    int a = (int)f, size = 20 + bones * 8;
    const float *x = (const float *)(o->f + a * size), *y = (const float *)(o->f + (a + 1) * size);
    return (V3){ x[3] + (y[3] - x[3]) * (f - a), 0, x[4] + (y[4] - x[4]) * (f - a) };
}
/// A blow or a step takes him along.
static void carry(float dt)
{
    float b = act_time(), a = fmaxf(0, b - dt * tempo_of(act));
    V3 d = vsub(gone(act, clock_of(act, b)), gone(act, clock_of(act, a)));
    if (vlen(d) > 1e-4f) pos = ways_step(pos, vadd(pos, qrot(qturn(0, yaw, 0), d)));
}
static int rolls(int n) { return rand() % n; }

#define GOES 99                                              // the next blow follows at once, and which one he sees then
static double next_hurl;
/// Which blow is right for somebody there. -1 = none, he has to come closer. Not the same one twice in a row, if he has a choice.
static int blow_for(float far, float high, float side)
{
    int l[32], n = 0;
#define MAY(m, times) for (int k_ = 0; k_ < (times); k_++) l[n++] = m
    int hot = phase == TWO;
    if (fabsf(side) > 45) { if (hot && far < 15) MAY(BACKFIST, 3); if (far < 11 && high < 7) { MAY(SWEEP, 2); MAY(fabsf(side) > 100 ? BACK : side > 0 ? SIDEL : SIDER, 1); } }
    else if (high < 6) {
        if (far < 8) { MAY(STOMP, 2); MAY(SWEEP, 1); MAY(BACK, !hot); if (hot) MAY(POUND, 3); }
        else if (far < 17) { MAY(HAMMER, 2); MAY(SWEEP, 1); MAY(STOMP, 1); if (hot) MAY(POUND, 4); }
        else if (far < 40) { if (far < 36) { MAY(CHARGE, hot ? 2 : 1); MAY(JUMP, 1); } if (hot) { MAY(LEAP, far > 22 ? 4 : 1); if (far < 24) MAY(HAMMER, 2); } }
    } else if (high < 28) {
        if (far < 17) { MAY(COMBO, hot ? 1 : 2); MAY(HOOK, 1); if (high > 13) MAY(UPPER, 2); MAY(HEEL, 1); MAY(SPIN, 1); if (hot) { MAY(RAPID, 3); MAY(BACKFIST, 3); if (high > 8) MAY(BITE, 2); } }
        else if (far < 25) { if (far < 23) { MAY(HOOK, 1); MAY(HEEL, 1); MAY(COMBO, 1); } if (hot) { MAY(RAPID, 2); MAY(BITE, 4); } }
        else if (far < 36) { MAY(CHARGE, hot ? 3 : 1); MAY(JUMP, 2); }
    }
    if (hot && !n && far > 34 && far < 120 && fabsf(side) < 45 && now_s() > next_hurl) { next_hurl = now_s() + rnd(6, 10); MAY(HURL, 1); }
    if (!n) return -1;
    int b = l[rolls(n)];
    for (int i = 0; i < 5 && b == last_blow; i++) b = l[rolls(n)];
    return b;
}
/// What he likes to do right after a blow that he has just done. -1 = nothing. Berserk he strings three to six of them together.
static int follow_up(int b, float far, float high)
{
    if (phase == TWO) return links-- > 0 ? GOES : -1;
    if (rolls(100) >= (wild() && hard_() ? 80 : 35)) return -1;
    if (b == HOOK && high > 6 && far < 17) return rolls(2) ? UPPER : COMBO;
    if (b == CHARGE && far < 22) return high < 6 ? HAMMER : HOOK;
    if (b == STOMP && far < 17) return high < 6 ? SWEEP : UPPER;
    if (b == UPPER && far < 18 && high > 6) return SPIN;
    if ((b == SIDEL || b == SIDER) && far < 20) return high < 6 ? HAMMER : HOOK;
    if (b == BACK && far < 36) return CHARGE;
    return -1;
}

static void hunt(double t, float dt)
{
    V3 head = { 0, 0, 0 }, to;
    walking = 0;
    if (t > next_target) {
        next_target = t + 1;
        float whole = (hard_() ? FIRE_HEALTH : NORMAL_HEALTH) * frost_crowd(14);
        if (health > 0 && fabsf(whole - most_) > 1) { health = fmaxf(1, health * whole / most_); most_ = whole; soon = 1; }      // someone came or left
        target = -1;
        float near = 1e9f;                                   // the nearest one, but whoever hurts him counts as close
        for (int i = 0; i < people_n; i++) {
            V3 h;
            if (!(people[i].mine || people[i].has_mod) || !head_of(people[i].actor, &h) || in_arena(h) || (people[i].mine && dead_or_grabbed())) continue;
            float d = flat(h, pos) - (people[i].actor == angry_at && t < angry_until ? 45 : 0);
            if (d < near) { near = d; target = people[i].actor; }
        }
    }
    int have = target >= 0 && head_of(target, &head), around = 0, was = flags;
    float far = have ? flat(head, pos) : 1e9f, turn = boss_turn(0) * (phase == TWO ? 2.2f : 1.35f), side = have ? angle_to(yaw, yaw_of(vsub(head, pos))) : 0;
    if (hunting) { if (far > FORGETS && t > last_hurt + 10) hunting = 0; }
    else if (have && ((far < SEES && (t - phase_at < 6 || fabsf(side) < 90)) || t < last_hurt + 3)) { hunting = 1; next_attack = fmax(next_attack, t + 1.5); }
    if (down()) return;
    flags = 0;
    if (hunting && have) {
        to = head;
        int rests = act < 0 && chain < 0 && far < 45 && t < next_attack - .7 && t > phase_at + 1;
        if (rests) {                                         // between two attacks: around you, not at you
            static int left;
            if (t > next_way) { next_way = t + 7; left = rolls(2); }
            V3 off = vsub(pos, head);
            off.y = 0; off = vlen(off) < 1 ? vmul(ahead(yaw), -1) : vunit(off);
            to = vadd(head, vmul(qrot(qturn(0, left ? 40 : -40, 0), off), 21)); far = flat(to, pos) + NEAR_STOP;
            yaw = towards(yaw, ways_steer(pos, to, &around), turn * dt);
        }
        float at_ = act_time();
        int aims = act < 0 || ((act == HOOK || act == HEEL || act == SPIN || act == COMBO || act == UPPER || act == CHARGE || act == BITE) && at_ < .42f) || (act == RAPID && at_ < 2.1f) || ((act == HAMMER || act == BACKFIST) && at_ < .8f) || (act == JUMP && at_ < 1.2f) || (act == STOMP && at_ < .5f) || (act == POUND && at_ < 2) || (act == LEAP && at_ < .7f) || (act == HURL && at_ < 1.7f);
        if (aims && !rests && far > 3) yaw = towards(yaw, act < 0 && far > 34 ? ways_steer(pos, ways_corner(4, pos, head), &around) : yaw_of(vsub(head, pos)), turn * dt);
        if (act < 0 && t > next_attack) {
            int b = chain >= 0 && chain != GOES ? chain : blow_for(far, head.y - 1.6f - pos.y, side), linked = chain >= 0;
            chain = -1;
            if (b < 0 && linked) next_attack = t + .25;
            if (b >= 0) {
                last_blow = b; slug = tired();
                if (!linked) links = phase == TWO && rolls(100) < 60 ? 2 + rolls(4) : 0;
                next_attack = t + lasts[b] / tempo_of(b) + (linked ? REST_COMBO : rnd(2, 3) * (tired() ? 2 : 1));      // then he walks around you for a while
                if ((!linked || phase == TWO) && (chain = follow_up(b, far, head.y - 1.6f - pos.y)) >= 0) next_attack = t;
                doit(b);
                if ((phase == TWO || (wild() && hard_())) && !linked && t > next_rage) { next_rage = t + rnd(7, 11); say_voice(V_ROAR); }      // he can't keep quiet any more
                return;
            }
        }
        if (!rests && (far > (phase == TWO ? 20 : 40) || (was & RUNS && far > (phase == TWO ? 13 : 24)))) flags |= RUNS;
    } else {
        if (t > next_way) { next_way = t + 20; way_ = vadd(home, (V3){ rnd(-100, 100), 0, rnd(-100, 100) }); }
        to = way_;
        far = flat(to, pos);
        if (act < 0 && far > NEAR_STOP) yaw = towards(yaw, ways_steer(pos, ways_corner(4, pos, to), &around), turn * dt);
    }
    if (act >= 0 || far < NEAR_STOP || fabsf(angle_to(yaw, ways_steer(pos, ways_corner(4, pos, to), &around))) > (around ? 30 : 60)) return;      // first he turns around
    walking = 1;
    float step = fminf(speed[gait()] * quick(), far - NEAR_STOP + 2) * dt;
    pos = forest_around(ways_step(pos, vadd(pos, vmul(ahead(yaw), step))), to, 3.5f, step);      // not through walls, and around the new trees and houses
}

static void grows(int k) { legs[k].is = CRYSTAL; legs[k].count = !hard_(); legs[k].at = now_s(); soon = 1; }      // thinner than the first time, if it is not hard
static void stands(const char *why);
static void announce(const char *how, ...) { char b[160]; va_list v; va_start(v, how); vsnprintf(b, sizeof b, how, v); va_end(v); frost_announce(b); }
static void lead(float dt)
{
    double t = now_s();
    ways_who = 4; pos = kit_apart(1, pos, dt);
    if (!leads) { leads = 1; health = part01 * most_; home = pos; next_attack = t + 3; }      // the old host has left: I go on from what I have seen
    if (act >= 0) carry(dt);
    if (act >= 0 && act_time() > lasts[act] - (chain == GOES ? .4f : 0) + (act == DOWNED && phase == FIRM ? HOLD : 0)) {
        int done = act;
        act = -1; soon = 1;
        if (done == DOWNED || done == OVERHEAT) { heat = 0; next_attack = t + 1.2; }
    }
    if (phase == TWO && heat >= HEAT && act < 0) { heat = 0; chain = -1; walking = 0; doit(OVERHEAT); say_voice(V_BREAK); frost_announce("His legs give way! Cut his glowing back!"); }
    if (fights() && !down() && awake() <= 0) {
        if (!tired()) { frost_announce("Nobody hit him for a minute: he gets slow!"); soon = 1; }
        tired_until = t + 6;                                 // and for a few seconds after the next hit
    }
    if (phase == COMING) { if (t - phase_at > 4.2) { cuts = 0; next(ONE); need = needs(); announce("Cut his legs until he falls!"); } }
    else if (phase == HARDENS) {                             // he lies there, gets up, and roars: then his legs are crystal
        walking = 0;
        if (act == DOWNED && t - act_at > 4.6 && t - act_at < GETS_UP - .5) { act_at = t - GETS_UP; soon = 1; }
        if (act < 0 && !roared) { roared = 1; doit(ROAR); }
        else if (act < 0) { memset(legs, 0, sizeof legs); legs[0].at = legs[1].at = t; nape_done = 0; next(FIRM); need = needs(); next_attack = t + .8; announce("Crystal! Hit one leg 3 times with 1,100 or more"); }
    }
    else if (phase == ANGRY) {                               // he gets up, roars, and burns
        walking = 0;
        if (act < 0 && !roared) { roared = 1; doit(ROAR); }
        else if (act < 0) { most_ = health = FIRE_HEALTH * frost_crowd(14); part01 = 1; heat = 0; next(TWO); next_attack = t + .6; }
    }
    else if (fights()) {
        need = needs();
        if (phase == FIRM && act == DOWNED && !mends() && t - act_at > NAPE_TO + HOLD) stands("Nobody broke his nape!");
        if (mends() && healed(0) >= 1 && act < 0) { for (int k = 0; k < 2; k++) { legs[k].is = CRYSTAL; legs[k].count = 0; legs[k].at = t; } doit(ROAR); next_attack = t + lasts[ROAR]; announce("His legs are healed and hard again!"); }
        for (int k = 0; k < 2 && phase == FIRM && !down(); k++) if (legs[k].is == BARE && t - legs[k].at > QUICKLY) { grows(k); announce("Too slow! His %s leg is hard again", leg_name(k)); }
        hunt(t, dt);
    }
    if (walking || act >= 0) { float y = floor_here(pos, pos.y); pos.y += clampf(y - pos.y, -12 * dt, 12 * dt); }
    if (t > next_full) { next_full = t + 3; send_state(1); } else if (t > next_send || soon) send_state(soon);
}

static void won(void);
/// The first part is over: he falls, and gets up with crystal.
static void falls(void)
{
    cuts = need; chain = -1; walking = roared = 0;
    next(HARDENS); doit(DOWNED); say_voice(V_BREAK); send_state(1);
    announce("He falls! But something happens to his legs...");
}
/// His nape held: he stands up, and his legs heal slowly.
static void stands(const char *why)
{
    double t = now_s();
    for (int k = 0; k < 2; k++) { legs[k].is = HEALS; legs[k].count = 0; legs[k].at = t; }
    chain = -1; if (!bare_()) nape_done = 0;
    if (act == DOWNED && t - act_at < GETS_UP + HOLD) { act_at = t - GETS_UP - HOLD; cues |= 0xffff; }      // at once, not when he has rested
    send_state(1); say_voice(V_HURT);
    announce("%s He stands up and his legs heal. Cut a leg %d times, or %s!", why, AGAIN, bare_() ? "cut his bare nape" : "hit his nape with 1,100");
}
/// The crystal on his nape is broken: a blast, and he gets up and burns.
static void nape_goes(void)
{
    nape_done = NAPE_BREAKS;
    if (!hard_()) {
        most_ = health = NORMAL_HEALTH * frost_crowd(14); part01 = 1;
        send_state(1); say_voice(V_BREAK);
        frost_announce("The crystal on his nape breaks! Cut his nape!");
        return;
    }
    next(ANGRY);
    roared = 0; chain = -1; walking = 0;
    if (act == DOWNED) act_at = now_s() - GETS_UP; else act = -1;
    cues |= 0xffff;
    send_state(1);
    say_voice(V_HURT);
    frost_announce("The crystal on his nape breaks! He goes berserk!");
}
static void dies(void) { next(OVER); doit(KILLED); send_state(1); frost_announce("The Attack Titan is beaten!"); won(); }
static void leg_done(int k)
{
    legs[k].is = LAME; legs[k].count = need; legs[k].at = now_s();
    say_voice(V_BREAK);
    if (legs[!k].is != LAME) { send_state(1); announce("His %s leg is done! Now the %s one", leg_name(k), leg_name(!k)); return; }
    chain = -1; walking = 0; if (!bare_()) nape_done = 0;
    doit(DOWNED); send_state(1);
    announce(bare_() ? "He falls! Cut his nape!" : "He falls! One hit of 1,100 or more breaks the crystal on his nape!");
}
/// Somebody hit him. limb: 0 1 his legs, 2 his nape, 3 his back, -1 the rest. As much as you can do: there is no limit.
static void damage(int limb, float amount, int who)
{
    double t = now_s();
    if (!fights() || !(amount > 0) || limb > 3) return;
    last_hurt = t;
    angry_at = who; angry_until = t + 6;
    soon = 1;
    if (phase == TWO && limb == 3 && back_open()) {
        health -= amount;
        part01 = fmaxf(0, health / most_);
        if (health > 0) { return; }
        dies();
        return;
    }
    if (nape_open() && limb == 2) {
        if (bare_()) { health -= amount; part01 = fmaxf(0, health / most_); if (health <= 0) dies(); }
        else if (amount >= NAPE_BREAKS) nape_goes(); else if (act == DOWNED && !mends()) stands("That was not enough!");
        return;
    }
    if (down()) return;                                      // nothing else counts now
    if (limb != 0 && limb != 1) return;                      // only his legs
    if (phase == TWO) { heat += amount / legs_need(); if (heat >= HEAT) chain = -1; }      // after the blow he is in
    else if (phase == ONE) { if (++cuts >= need) { falls(); return; } }
    else if (legs[limb].is == CRYSTAL) {
        if (amount < STRONG) return;
        if (++legs[limb].count < CRACKS) { send_state(1); return; }
        legs[limb].is = BARE; legs[limb].count = 0; legs[limb].at = t;
        send_state(1);
        announce("His %s leg is bare! Cut it %d times, quickly!", leg_name(limb), need);
        return;
    }
    else if (legs[limb].is == BARE) { if (++legs[limb].count >= need) { leg_done(limb); return; } }
    else if (legs[limb].is == HEALS) { if (++legs[limb].count >= AGAIN) { legs[!limb].is = LAME; legs[!limb].count = need; legs[!limb].at = t; leg_done(limb); return; } }
    else return;
    if (act < 0 && t > next_dodge && hunting && chain < 0) {              // sometimes he steps out of the way
        next_dodge = t + 7;
        if (rolls(100) < (phase == TWO ? 60 : 40)) { int b = rolls(3); doit(b == 0 ? BACK : b == 1 ? SIDEL : SIDER); last_blow = act; chain = rolls(2) ? follow_up(act, 15, 12) : -1; next_attack = t + 1; if (phase == TWO) links = 2; }
    }
}

// ---- messages ----

static void throws(V3 from, V3 to);
int eren_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (!il2_text_is(d[0], "eren2")) return 0;                 // another name than before 1.91: the old fight and this one do not understand each other
    if (!IS(1, "Int32") || n < 3) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == OP_STATE) {
        if (!host || am_host || t < quiet || kit_going(&passage) || !IS(2, "Single[]") || il2_count(d[2]) < NUMBERS || !ok) return 1;
        const float *f = (const float *)il2_items(d[2]);
        for (int i = 0; i < NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int p = (int)f[0], a = (int)f[5];
        if (p <= OFF || p > OVER || a < -1 || (a >= 0 && a < HOOK) || a >= MOVES || (p == OVER && !phase)) return 1;
        int dies = p == OVER && phase != OVER;
        if (!phase) { clear(); shown = (V3){ f[1], f[2], f[3] }; syaw = fmodf(f[4], 360); }
        pos = (V3){ f[1], f[2], f[3] }; yaw = fmodf(f[4], 360);
        double at = t - fmaxf(0, f[6]);
        if (a != act || (a >= 0 && fabs(at - act_at) > .6)) { act = a; act_at = at; cues = 0; }
        part01 = clamp01(f[7]); flags = (int)f[8] & 3; slug = ((int)f[8] & 8) != 0; tired_until = (int)f[8] & 4 ? t + 4 : 0; if (il2_count(d[2]) > NUMBERS) last_hurt = t - BORED + clampf(f[NUMBERS], 0, 99); heat = clamp01(f[11]) * HEAT; cuts = (int)clampf(f[14], 0, 99); need = (int)clampf(f[15], 1, 99); nape_done = clampf(f[16], 0, NAPE_BREAKS);
        for (int k = 0; k < 2; k++) { legs[k].is = (int)clampf(f[17 + k * 3], 0, 3); legs[k].count = (int)clampf(f[18 + k * 3], 0, 99); legs[k].at = t - f[19 + k * 3]; }
        target = (int)f[9]; hunting = target >= 0; walking = f[10] > 0; phase_at = t - f[12]; most_ = fmaxf(1, f[13]);
        phase = p; heard = t; leads = 0;
        if (dies) won();
    } else if (op == OP_HIT) {
        if (am_host && IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && net_few(from, NET_HITS, 6, .3)) damage(UNBOX(d[2], int32_t), UNBOX(d[3], float), from);
    } else if (op == OP_GONE) { if (host && !am_host && phase) escapes(); }
    else if (op == OP_VOICE) { if (IS(2, "Int32") && phase) { int v = UNBOX(d[2], int32_t); if (v >= 0 && v < VOICES && (v == V_KILL || host)) speaks(v); } }
    else if (op == OP_ROCK) {
        if (host && !am_host && eren_here() && playing >= 0 && IS(2, "Vector3") && IS(3, "Vector3")) { V3 a = UNBOX(d[2], V3), b = UNBOX(d[3], V3); if (isfinite(a.x + a.y + a.z + b.x + b.y + b.z) && vlen(a) < 1e4f && vlen(b) < 1e4f && !rock_flies) throws(a, b); }
    }
    return 1;
}

// ---- what everyone sees and hears ----

static void speaks(int what) { if (what != V_BREAK) { said = what; said_at = now_s(); } kit_say(SAYS, what, playing >= 0 ? key_at(what == V_BREAK ? LLEG : HEAD) : vup(shown, 20), what == V_ROAR ? 130 : 45); }
static void bolt(V3 p) { beast_bit(M_BOLT, p, (V3){ 0, 0, 0 }, .4f, 3.5f, .1f, 0); }
static void dust(V3 p, float wide, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(vadd(p, vmul(ahead(i * 360.f / n), wide * .3f)), .5f), vup(vmul(ahead(i * 360.f / n), wide), 1), 1.2f, 1.5f, wide * .35f, 0); }
static void big_dust(V3 p) { p.y = shown.y; if (!ape_effect(E_DUST, p, 1.5f, 12)) dust(p, 12, 14); }
static void steam(V3 p, float wide) { beast_bit(M_BFLUFF, vadd(p, vmul(rball(), wide)), (V3){ 0, 5, 0 }, 2, 1.6f, 3.5f, 0); }
static int cue(int n, double when) { double t = act_time(); if (t < when || cues >> n & 1) return 0; cues |= 1 << n; return t < when + 1; }

static void *m_shot, *m_space, *m_near, *m_far, *t_source;
/// One of the game's sounds, from him. If this version does not have it, one of ours.
static void sound(int which, const char *ours, float volume, float pitch)
{
    (void)which;
    volume *= config_loud();
    if (volume <= .01f) return;
    sfx(ours, vup(shown, 5), volume, 60, pitch);            // our own sounds: those of the game belong to the Armoured Titan
}
static void near_(float metres) { void *src = il2_held(speaker), *a[] = { &metres }; if (il2_alive(src) && m_near) il2_call(m_near, src, a); }

static void won(void)
{
    phase_at = now_s();
    sound(S_DEAD, "death", 1, .8f);
    extra_boss_nape(nape(), shown.y); pr_won_boss("eren", "Attack Titan");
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

// his mouth goes with what he says: how far it is open, in degrees, and when. The scream: as long as the sound (tools/moresounds.py)
static void mouth(void)
{
    static const float says_[3][4][2] = { { { 0, 0 }, { .13f, 18 }, { 1.95f, 17 }, { 2.55f, 0 } }, { { 0, 0 }, { .07f, 12 }, { .6f, 8 }, { 1.05f, 0 } }, { { 0, 0 }, { .1f, 10 }, { 1.2f, 8 }, { 1.6f, 0 } } };
    if (said < 0 || said > 2) return;
    float t = (float)(now_s() - said_at), open = 0;
    if (t < 0 || t > says_[said][3][0]) { said = -1; return; }
    for (int i = 1; i < 4; i++) if (t <= says_[said][i][0]) { float k = (t - says_[said][i - 1][0]) / (says_[said][i][0] - says_[said][i - 1][0]); open = lerpf(says_[said][i - 1][1], says_[said][i][1], k * k * (3 - 2 * k)); break; }
    if (said == V_ROAR && t > .13f && t < 1.95f) open += 1.6f * sinf(t * 47) + sinf(t * 31);
    float x = sinf(open * PI / 360);
    Q4 *jaw = &q_now[bones - 1];                             // the last bone (tools/erenjaw.py)
    if (x > jaw->x) *jaw = (Q4){ x, 0, 0, sqrtf(1 - x * x) };
}

static void pose(float dt)
{
    int m = act >= 0 ? act : gait();
    double t = now_s();
    if (act >= 0 && m == playing && fabsf(fminf(clock_of(m, act_time()), moves[m].ends) - move_time) > .6f + dt) { memcpy(q_was, q_now, sizeof q_was); hip_was = hip_now; before = -1; blend_for = .4f; blend_at = t; }      // he skips a part of it
    if (m != playing) {                                      // the old move goes on while the new one takes over
        if (playing < 0) { before = -1; blend_at = -9; blend_for = .01f; }
        else {
            int still = t - blend_at < blend_for;            // it had not taken over yet: from how he stands right now
            memcpy(q_was, q_now, sizeof q_was); hip_was = hip_now;
            before = still || playing >= HOOK ? -1 : playing; old_time = move_time;
            blend_for = (playing == DOWNED || playing == OVERHEAT || playing == ROAR) && m < HOOK ? .6f : into[m];
            blend_at = t;
        }
        playing = m;
        move_time = 0; stepped = 0;
    }
    float last = move_time, ends = moves[m].ends, mix = clamp01((float)(t - blend_at) / fmaxf(.01f, blend_for));
    mix = mix * mix * (3 - 2 * mix);
    move_time = act >= 0 ? fminf(clock_of(m, act_time()), ends) : move_time + dt * rate[m] * (walking ? quick() : 1);
    if (moves[m].loop) { move_time = fmodf(move_time, ends); if (move_time < last) stepped = 0; }
    if (mix < 1 && before >= 0) { old_time = fmodf(old_time + dt * rate[before], moves[before].ends); sample(before, old_time, q_was, &hip_was); }
    sample(m, move_time, q_now, &hip_now);
    if (mix < 1) { hip_now = vlerp(hip_was, hip_now, mix); for (int i = 0; i < bones; i++) q_now[i] = mixed(q_was[i], q_now[i], mix); }
    mouth();
    place_bones(0);
    static const float lands[2][5] = { { 0, 0, .03f, .3f, 1.2f }, { 0, 0, .72f, .83f, .83f } };
    if (act < 0 && walking) for (int i = 0; i < 2; i++) if (!(stepped >> i & 1) && move_time > lands[i][m]) {
        stepped |= 1 << i;
        V3 p = key_at(i ? RFOOT : LFOOT);
        p.y = shown.y;
        sound(S_STEP, "step", 1, .8f);
        if (!ape_effect(E_FOOT, p, 1, 8)) dust(p, 4, 4);
    }
    V3 head = { 0, 0, 0 };
    int have = fights() && target >= 0 && act < 0 && head_of(target, &head);      // his head follows the one he is after
    head_w += ((have ? .85f : 0) - head_w) * fminf(1, 3 * dt);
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
    float box[6] = { 0, 0, 0, 17, 17, 17 };                  // around his hips, however he moves
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}

static void *texture_of(int i)
{
    const unsigned char *p = erentex_bin;
    for (int k = 0; k < i; k++) p += 16 + ((const int *)p)[3];
    const int *h = (const int *)p;
    int w = h[0], hi = h[1], bytes = h[3];
    p += 16;
    if (quality() == 0 && w > 512) { bytes -= w * hi / 2; p += w * hi / 2; w /= 2; hi /= 2; }
    void *t = texture_small(p, bytes, w, hi, h[2]);
    if (t) texture_slant(t, 4);
    return t;
}
/// 0 his body, 1 his face, 2 his hair, 3 and 4 his body and face while he burns: the game's lit shader with his picture and its bumps, so the light of the map falls on him like on the other titans.
static void *picture_of(int i)
{
    void *m = il2_held(look_mat[i]), *t = il2_held(look_tex[i]), *base;
    static void *m_float, *m_key, *m_tex2;
    if (il2_alive(m)) return m;
    if (!il2_alive(t)) { if (!(t = texture_of(i > 2 ? i + 2 : i))) return 0; il2_drop(look_tex[i]); look_tex[i] = il2_hold(t); }
    int lit = (m = shader_material("Standard")) != 0;
    if (!m && (!(base = paint_of(M_BSPARK)) || !(m = material_like(base)))) return 0;
    material_picture(m, t, 0, 1);
    if (lit) {
        if (!m_float) { void *k = il2_class("UnityEngine", "Material"); m_float = il2_method(k, "SetFloat", 2, "String,Single"); m_key = il2_method(k, "EnableKeyword", 1, 0); m_tex2 = il2_method(k, "SetTexture", 2, "String,Texture"); }
        float shine = i == 2 ? .15f : i > 2 ? .3f : .42f;
        void *a[] = { il2_str("_Glossiness"), &shine };
        if (m_float) il2_call(m_float, m, a);
        int n = i > 2 ? i - 3 : i;
        if (n < 2 && quality() > 1 && m_key && m_tex2) {
            void *b = il2_held(bump_tex[n]);
            if (!il2_alive(b) && (b = texture_of(3 + n))) { il2_drop(bump_tex[n]); bump_tex[n] = il2_hold(b); }
            void *c[] = { il2_str("_BumpMap"), b }, *d[] = { il2_str("_NORMALMAP") };
            if (il2_alive(b)) { il2_call(m_tex2, m, c); il2_call(m_key, m, d); }
        }
        if (i > 2 && m_key && m_tex2) {                      // the fire in his skin shines by itself, if this game can do that
            void *g = il2_held(glow_tex[n]);
            if (!il2_alive(g) && (g = texture_of(7 + n))) { il2_drop(glow_tex[n]); glow_tex[n] = il2_hold(g); }
            void *c[] = { il2_str("_EmissionMap"), g }, *d[] = { il2_str("_EMISSION") };
            if (il2_alive(g)) { il2_call(m_tex2, m, c); il2_call(m_key, m, d); }
        }
    }
    il2_drop(look_mat[i]);
    look_mat[i] = il2_hold(m);
    return m;
}

static void *m_setcolor;
/// His skin, or the burning one. It glows like coals, more and less.
static void dress(void)
{
    int want = burn > .5f;
    void *r = il2_held(skin_r);
    if (!il2_alive(r)) return;
    if (want != burning) {
        void *l = il2_array(k_mat, PARTS);
        if (!l || (want && (!picture_of(3) || !picture_of(4)))) return;
        burning = want;
        for (int k = 0; k < PARTS; k++) il2_items(l)[k] = picture_of(want && k < 2 ? 3 + k : k);
        void *a[] = { l };
        il2_call(m_smats, r, a);
        material_tint(picture_of(2), want ? 1.15f : 1, want ? .95f : 1, want ? .88f : 1, 1);
    }
    if (!burning || now_s() < next_hot) return;
    next_hot = now_s() + .05;
    float g = 1.25f + .25f * sinf((float)fmod(now_s() * 5, 2 * PI)) + (act == OVERHEAT ? .45f : 0) + (act == ROAR ? .4f : 0);
    if (!m_setcolor) m_setcolor = il2_method(il2_class("UnityEngine", "Material"), "SetColor", 2, "String,Color");
    for (int i = 3; i < 5; i++) {
        void *m = il2_held(look_mat[i]);
        float c[4] = { 1.7f * g, 1.2f * g, .85f * g, 1 };
        void *a[] = { il2_str("_EmissionColor"), c };
        if (!il2_alive(m)) continue;
        material_tint(m, g, g, g, 1);
        if (m_setcolor) il2_call(m_setcolor, m, a);
    }
}

// ---- his crystal (erencrystal.pak and the tenth picture in erentex.bin, made by tools/erencrystal.py and erenhard.py) ----

typedef struct { int where, bone; V3 mid; float grows; int hit, first, n; } Piece;
static const Vert *stone_v;
static const uint16_t *stone_t;
static const Piece *pieces;
static int stone_vn, stone_n, pieces_n, gone_[3], stone_on;
static float grown[3], flash;                                // left leg, right leg, nape: how far it has grown
static uint32_t stone_r, stone_go, stone_mesh, stone_mat, stone_tex, stone_idx;
static void stone_again(void)
{
    il2_drop(stone_r); il2_drop(stone_go); il2_drop(stone_idx); stone_r = stone_go = stone_idx = 0;
    drop(&stone_mesh); drop(&stone_mat); drop(&stone_tex);
    memset(grown, 0, sizeof grown); memset(gone_, 0, sizeof gone_); stone_on = 0; flash = 0;
}
static int stone_unpack(void)
{
    if (!erencrystal_pak) return 0;                                   // Doggo Bosses is not here
    const unsigned char *p = erencrystal_pak + 4;
    if (memcmp(erencrystal_pak, "ERC1", 4)) return 0;
    stone_vn = INT4(); stone_v = (const Vert *)p; p += stone_vn * sizeof(Vert);
    stone_n = INT4(); stone_t = (const uint16_t *)p; p += (stone_n + stone_n % 2) * 2;
    pieces_n = INT4(); pieces = (const Piece *)p; p += pieces_n * sizeof(Piece);
    return p == erencrystal_pak_end;
}
static void stone_glow(float k)
{
    static void *m_col;
    void *m = il2_held(stone_mat);
    float c[4] = { k, k, k, 1 };
    void *a[] = { il2_str("_EmissionColor"), c };
    if (!m_col) m_col = il2_method(k_mat, "SetColor", 2, "String,Color");
    if (m_col && il2_alive(m)) il2_call(m_col, m, a);
}
static void stone_build(void *under, uint32_t *trs)
{
    if (!stone_v && !stone_unpack()) { say("the Attack Titan's crystal is broken"); return; }
    void *t = texture_of(9), *base, *m = 0, *mesh;
    if (!t) return;
    il2_drop(stone_tex); stone_tex = il2_hold(t);
    int lit = (m = shader_material("Standard")) != 0;
    if (!m && (!(base = paint_of(M_BSPARK)) || !(m = material_like(base)))) return;
    il2_drop(stone_mat); stone_mat = il2_hold(m);
    material_picture(m, il2_held(stone_tex), 0, 1);
    if (lit) {
        void *m_float = il2_method(k_mat, "SetFloat", 2, "String,Single"), *m_key = il2_method(k_mat, "EnableKeyword", 1, 0), *m_t = il2_method(k_mat, "SetTexture", 2, "String,Texture");
        float shine = .68f;
        void *a[] = { il2_str("_Glossiness"), &shine }, *b[] = { il2_str("_EmissionMap"), il2_held(stone_tex) }, *c[] = { il2_str("_EMISSION") };
        if (m_float) il2_call(m_float, m, a);
        if (m_t && m_key) { il2_call(m_t, m, b); il2_call(m_key, m, c); stone_glow(.14f); }
    }
    if (!(mesh = skin_mesh(stone_v, stone_vn, 1, stone_t, stone_n))) return;
    il2_drop(stone_mesh); stone_mesh = il2_hold(mesh);
    void *o = thing("crystal", under, (V3){ 0, 0, 0 }, 0, 0), *r = o ? game_add(o, t_smr) : 0, *b = il2_alive(r) ? il2_array(k_tr, used_n) : 0, *idx;
    if (!b) return;
    for (int i = 0; i < used_n; i++) il2_items(b)[i] = il2_held(trs[i]);
    void *l = il2_array(k_mat, 1);
    if (!l) return;
    il2_items(l)[0] = il2_held(stone_mat);
    void *a[] = { l }, *c[] = { b }, *d[] = { il2_held(trs[0]) }, *e[] = { il2_held(stone_mesh) };
    il2_call(m_smats, r, a); il2_call(m_sbones, r, c); il2_call(m_sroot, r, d); il2_call(m_smesh, r, e);
    il2_drop(stone_r); stone_r = il2_hold(r);
    il2_drop(stone_go); stone_go = il2_hold(o);
    if ((idx = il2_array(k_int, stone_n))) { il2_drop(stone_idx); stone_idx = il2_hold(idx); }
    memset(grown, 0, sizeof grown); memset(gone_, 0, sizeof gone_);
    stone_on = 0;
    go_show(o, 0);
}
static void bursts(int k, int from, int to)
{
    V3 c = key_at(k == 0 ? LLEG : k == 1 ? RLEG : NECK);
    flash = 1;
    sfx("break", c, 1, 70, to > 2 ? .7f : 1);
    if (to > 2) sfx("crash", c, .8f, 70, 1.4f);
    for (int i = 0; i < pieces_n; i++) {
        if (pieces[i].where != k || pieces[i].hit < from || pieces[i].hit >= to || rolls(100) > 25 + quality_much(20)) continue;
        V3 at = bone_point(pieces[i].bone, pieces[i].mid);
        beast_bit(M_ICESHARD, at, vup(vadd(vmul(vunit(vsub(at, c)), 7), vmul(rball(), 6)), 5), rnd(1, 1.8f), rnd(.9f, 2.2f), .03f, 1);
    }
}
/// His crystal grows from his feet up, and breaks off in big parts.
static void stones(float dt)
{
    void *idx = il2_held(stone_idx), *mesh = il2_held(stone_mesh);
    int change = 0, any = 0;
    if (!stone_idx || !il2_alive(mesh)) return;
    for (int k = 0; k < 3; k++) {
        int want = (phase == HARDENS && act == ROAR && act_time() > .6f) || (phase == FIRM && (k == 2 || legs[k].is == CRYSTAL || legs[k].is == HEALS)), slow = want && k < 2 && phase == FIRM && legs[k].is == HEALS /* it comes back bit by bit */, broken = want && !slow && k < 2 && phase == FIRM ? legs[k].count : 0;
        float most01 = slow ? healed(k) * .9f : 1;
        if (!want && grown[k] > 0) { bursts(k, gone_[k], 3); grown[k] = 0; gone_[k] = 0; change = 1; }
        if (want && broken != gone_[k]) { if (broken > gone_[k] && grown[k] > .5f) bursts(k, gone_[k], broken); gone_[k] = broken; change = 1; }
        if (want && grown[k] < most01) {
            if (grown[k] == 0) sfx("spikes", key_at(k == 0 ? LLEG : k == 1 ? RLEG : NECK), 1, 90, k == 2 ? 1 : .7f);
            float was = grown[k];
            grown[k] = fminf(most01, grown[k] + dt / .9f);
            change |= (int)(was * 10) != (int)(grown[k] * 10) || grown[k] >= 1;
        }
        any |= grown[k] > 0;
    }
    if (flash > 0) { flash = fmaxf(0, flash - dt * 2.5f); stone_glow(.14f + .6f * flash); }
    if (change) {
        int *t = (int *)il2_items(idx), zero = 0;
        for (int i = 0; i < pieces_n; i++) {
            const Piece *p = &pieces[i];
            int on = grown[p->where] > 0 && p->grows <= grown[p->where] && p->hit >= gone_[p->where];
            for (int j = p->first; j < p->first + p->n; j++) t[j] = on ? stone_t[j] : 0;
        }
        void *a[] = { idx, &zero };
        il2_call(m_tri, mesh, a);
    }
    if (any != stone_on) { void *o = il2_held(stone_go); if (il2_alive(o)) go_show(o, any); stone_on = any; }
}
static void flame(V3 p, V3 way, float size, float heat);
static void big_dust(V3 at);
/// His nape breaks: everybody around him is blasted away. Nobody dies of it.
static void bangs(void)
{
    V3 n = nape(), me;
    kit_burst(KIT_EREN, shown, 1.1f);
    sfx("blast", n, 1, 260, .7f); sfx("bossarrive", shown, 1, 260, 1.1f); big_dust(shown);
    for (int i = quality_much(40); i > 0; i--) flame(vadd(n, vmul(rball(), 1.5f)), vup(vmul(rball(), 26), 10), rnd(1.6f, 3.4f), rnd(0, 1));
    if (!my_head(&me, 0)) return;
    float d = vdist(me, shown);
    if (d > BLAST_WIDE) return;
    safe_until = fmax(safe_until, now_s() + 2);
    kit_fling(me, shown, BLAST_FAR + (18 - BLAST_FAR) * d / BLAST_WIDE);
}
/// What has changed since I last looked, in words.
static void news(void)
{
    if (saw == phase) {
        if (phase == ONE && cuts > saw_cuts && cuts < need) tell("His legs: %d of %d", cuts, need);
        for (int k = 0; k < 2 && phase == FIRM; k++)
            if (legs[k].is == saw_leg[k].is && legs[k].count > saw_leg[k].count) { if (legs[k].is == CRYSTAL) tell("The crystal cracks! %d of %d", legs[k].count, CRACKS); else tell("His %s leg: %d of %d", leg_name(k), legs[k].count, legs[k].is == HEALS ? AGAIN : need); }
    }
    if (saw == FIRM && phase == ANGRY) bangs();
    saw = phase; saw_cuts = cuts; memcpy(saw_leg, legs, sizeof legs);
}

static int build(void)
{
    if (il2_alive(il2_held(root))) return 1;
    for (int i = 0; i < PARTS; i++) if (!picture_of(i)) return 0;
    void *m = il2_held(mesh_);
    if (!il2_alive(m)) { if (!(m = skin_mesh(verts, verts_n, PARTS, 0, 0))) return 0; il2_drop(mesh_); mesh_ = il2_hold(m); }
    ape_borrow();
    il2_drop(root);
    root = 0;
    void *go = thing("DoggoLeveling_AttackTitan", 0, shown, 0, 0), *tr = go_transform(go);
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
        stone_build(tr, trs);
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
    void *src = t_source ? game_add(go, t_source) : 0;
    il2_drop(speaker);
    speaker = il2_alive(src) ? il2_hold(src) : 0;
    if (speaker) { float one = 1, far = 600; void *a[] = { &one }, *c[] = { &far }; if (m_space) il2_call(m_space, src, a); if (m_far) il2_call(m_far, src, c); near_(10); }
    say("the Attack Titan is built: %d bones, %d corners", used_n, verts_n);
    return 1;
}
static void draw(void)
{
    void *tr = go_transform(il2_held(root));
    if (!tr) return;
    float over = phase == OVER && !kit_going(&passage) ? (float)(now_s() - phase_at) : -1, big = kit_size(&passage, over, 10), was_big = drawn_big;
    V3 foot = vup(shown, -kit_sinks(1, over, 10));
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
    if (dead_or_grabbed() || inside() || now_s() < safe_until || !eren_here()) return;
    safe_until = now_s() + 8;
    say_voice(V_KILL);
    kit_kills("The Attack Titan got you", B_EREN);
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
/// The wind of a blow, or the wave in the ground: it throws you back.
static void throw_back(V3 me, V3 from, float how)
{
    V3 away = vsub(me, from);
    away.y = 0;
    shoved = vadd(vmul(vunit(away), how), (V3){ 0, how * .28f, 0 });
}
static V3 fist(int with) { return with == 2 ? vlerp(key_at(LHAND), key_at(RHAND), .5f) : key_at(with ? RHAND : LHAND); }
// the rock he tears out of the ground
static V3 rock_from, rock_way, rock_to;
static double rock_at;
static float rock_time;
static void throws(V3 from, V3 to)
{
    if (!rock) { void *o = ape_stone(0, from, ROCK_WIDE); rock = o ? il2_hold(o) : 0; }
    rock_time = clampf(vdist(from, to) / 62, .45f, 2.4f);
    rock_from = from; rock_to = to; rock_way = vup(vmul(vsub(to, from), 1 / rock_time), 7 * rock_time); rock_at = now_s(); rock_flies = 1;
    sfx("throw", from, 1, 90, .45f);
}
static void rock_tick(V3 me, int have)
{
    if (!rock_flies) {
        float at = act_time();
        if (!(act == HURL && at > LIFT_AT && at < THROW_AT + .15f)) { if (rock) drop(&rock); return; }
        V3 h = vup(fist(2), .6f);
        if (!rock) {
            void *o = ape_stone(0, h, ROCK_WIDE);
            if (!o) return;
            rock = il2_hold(o);
            V3 g = { h.x, shown.y, h.z };
            ape_torn(g, .8f); big_dust(g); sfx("slabrip", g, 1, 110, .9f);
        }
        void *tr = go_transform(il2_held(rock));
        if (tr) game_place(tr, h, qturn(at * 40, syaw, 15));
        return;
    }
    float t = (float)(now_s() - rock_at), u = fminf(t, rock_time);
    V3 p = vup(vadd(rock_from, vmul(rock_way, u)), -7 * u * u);
    void *tr = go_transform(il2_held(rock));
    if (tr) game_place(tr, p, qturn(u * 210, u * 130, 15));
    if (!rolls(2)) air_smoke(p, vmul(rock_way, .05f), 3.5f, .8f, 0x867868A0u);
    if (have && vdist(p, vup(me, -.7f)) < ROCK_WIDE * .5f + .9f) got_me();
    if (t < rock_time) return;
    rock_flies = 0; drop(&rock);
    sfx("crash", rock_to, 1, 90, .95f); big_dust(rock_to); ape_torn(rock_to, .8f);
    for (int i = quality_much(12); i > 0; i--) beast_bit(M_BROCK, vup(rock_to, 1), vup(vmul(rball(), 9), 8), 1.6f, rnd(.4f, 1.4f), .05f, 1);
    if (am_host) ruins_smash(rock_to, 6, 2);
    if (have) { float d = vdist(me, rock_to); if (d < 4) got_me(); else if (d < 12) throw_back(me, rock_to, 16); }
}
static void catches(V3 me)
{
    double t = act_time();
    V3 feet = vup(me, -1.4f);
    if (phase == COMING && now_s() - phase_at < 3 && flat(me, shown) < 8 && me.y < shown.y + 24) { got_me(); return; }      // the lightning he comes with
    if (fights() && act < 0 && walking && me.y < shown.y + 5 && (from_cap(0, me, feet, 0) < .1f || from_cap(3, me, feet, 0) < .1f)) { got_me(); return; }      // under his feet while he walks
    if (!fights() || act < HOOK) return;
    for (unsigned i = 0; i < sizeof blows / sizeof *blows; i++)
        if (blows[i].move == act && t > blows[i].from && t < blows[i].to) {
            float d = fminf(from_cap(blows[i].a, me, feet, 0), from_cap(blows[i].b, me, feet, 0));
            if (d < BLOW_WIDE + (phase == TWO ? .3f : 0)) { got_me(); return; }
            if (d < 3.6f && now_s() > shove_) { shove_ = now_s() + .6f; throw_back(me, vlerp(shown, key_at(act == HEEL || act == SPIN || act == SWEEP ? RFOOT : RHAND), .5f), phase == TWO ? 20 : 14); }      // that was close
        }
    if (act == STOMP && t > SHOCK_AT && t < SHOCK_AT + .25 && flat(me, key_at(RFOOT)) < SHOCK_WIDE && feet.y < shown.y + 3) got_me();      // the ground shakes
    for (int i = 0; i < SLAMS; i++) {
        if (slams[i].move != act || t < slams[i].when || t > slams[i].when + .2 || feet.y > shown.y + 4) continue;
        V3 p = fist(slams[i].with);
        if (flat(me, p) < slams[i].kill) { got_me(); return; }
        if (flat(me, p) < slams[i].wide && now_s() > shove_) { shove_ = now_s() + .35; throw_back(me, p, slams[i].wide > 20 ? 30 : 16); }
    }
    if (act == HAMMER && t > HAMMER_AT && t < HAMMER_AT + .22 && feet.y < shown.y + 4) {
        V3 p = vlerp(key_at(LHAND), key_at(RHAND), .5f);
        if (flat(me, p) < HAMMER_WIDE) { got_me(); return; }
        if (flat(me, p) < (phase == TWO ? WAVE_FIRE : WAVE_WIDE) && now_s() > shove_) { shove_ = now_s() + 1; throw_back(me, p, phase == TWO ? 30 : 20); tell("The ground shakes!"); }
    }
}

/// What of him is closest to this line: which limb (2 = his nape), how far away (0 = it touches) and where.
static int closest(V3 a, V3 b, float *away, V3 *at)
{
    int found = -1;
    *away = 1e9f;
    *at = a;
    if (playing < 0) return -1;
    for (int c = 0; c < caps_n; c++) { V3 p; float d = from_cap(c, a, b, &p) - (caps[c].limb >= 0 ? .25f : 0); if (d < *away) { *away = d; found = caps[c].limb; *at = p; } }
    if (*away < 1.2f) { V3 e = nape(); for (int i = 0; i <= 4; i++) if (vdist(vlerp(a, b, i * .25f), e) < 1.4f) { *away = 0; *at = e; return 2; } }
    if (phase == TWO && *away < 1.6f) { V3 e = back_point(); for (int i = 0; i <= 4; i++) if (vdist(vlerp(a, b, i * .25f), e) < 2.4f) { *away = 0; *at = e; return 3; } }
    return found;
}
/// This part of him can be hurt just now. 0 1 his legs, 2 his nape, 3 his back.
static int counts(int limb) { return limb == 2 ? nape_open() : limb == 3 ? back_open() : (limb == 0 || limb == 1) && !down() && (phase == ONE || phase == TWO || (phase == FIRM && legs[limb].is != LAME)); }
static const char *where_(void)
{
    if (phase == ONE || phase == HARDENS) return "Cut his legs!";
    if (phase == FIRM) return down() && !mends() ? "Only the crystal on his nape counts now" : mends() ? "Only his legs and his nape count now" : legs[0].is == LAME ? "Only his right leg counts now" : legs[1].is == LAME ? "Only his left leg counts now" : "Only his legs count now";
    return back_open() ? "Only his glowing back counts now" : "Cut his legs until he goes down, then his back";
}
static void flame(V3 p, V3 way, float size, float heat);
static void hurt(int limb, float amount, V3 at, int blade)
{
    static double again;
    int leg = limb < 2, hard = phase == FIRM && !(limb == 2 && bare_()) && (!leg || legs[limb].is == CRYSTAL);
    if (hard) { sfx(amount >= STRONG ? "swordclang" : "tink", at, 1, 12, (amount >= STRONG ? .8f : 1) * rnd(.85f, 1.15f)); for (int i = 0; i < 4; i++) beast_bit(M_BSPARK, at, vup(vmul(rball(), 6), 2), .5f, .25f, .02f, 1); }
    else kit_cut(at, amount);
    kit_struck(&life, syaw, shown, at, leg ? 12 : 22);
    if (limb == 2 && bare_()) tell("His nape! %.0f", amount);
    else if (limb == 2) { tell(amount >= NAPE_BREAKS ? "%.0f! The crystal on his nape breaks!" : "%.0f is not enough. It takes one hit of 1,100 or more", amount); buzz(0, 1, .2f); buzz(1, 1, .2f); }
    else if (hard && amount < STRONG) { if (now_s() > again) { again = now_s() + 2; tell("%.0f is too weak. His crystal needs 1,100 or more", amount); } }
    else if (limb == 3) { tell("His back! %.0f", amount); for (int i = 0; i < 5; i++) flame(at, vup(vmul(rball(), 5), 5), 1.6f, rnd(0, 1)); }
    else if (!blade && !kit_spear_now) tell("%.0f", amount);
    if (am_host) damage(limb, amount, my_actor); else net_msg(1, 0, "eren2", "iifv", OP_HIT, limb, (double)amount, at);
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
        if (phase == FIRM && (caps[c].bone == key[LUPLEG] || caps[c].bone == key[RUPLEG])) continue;       // the ice is only below his knees
        if (caps[c].limb != 2 && counts(caps[c].limb) && d < best) { best = d; found = caps[c].limb; *at = p; }
    }
    if (counts(2)) { V3 e = nape(); for (int i = 0; i <= 4; i++) { V3 s = vlerp(a, b, i * .25f); float d = vdist(s, e) - 1.5f; if (d < (found == 2 || d <= 0 ? best : fminf(best, reach))) { best = d; found = 2; *at = s; } } }
    if (counts(3)) { V3 e = back_point(); for (int i = 0; i <= 4; i++) { V3 s = vlerp(a, b, i * .25f); float d = vdist(s, e) - 2.4f; if (d < (found == 3 || d <= 0 ? best : fminf(best, reach))) { best = d; found = 3; *at = s; } } }
    if (found >= 0) *past = 0;
    return found;
}
static void past_(V3 at) { static double again; kit_dull(at); if (now_s() < again) return; again = now_s() + 5; tell("%s", where_()); }
static void blades(void)
{
    for (int h = 0; h < 2 && fights(); h++) {
        V3 e[5], at;
        int past;
        if (!blade_edge(h, e)) continue;
        int limb = hits(e[0], e[4], .2f, &at, &past);
        if (limb < 0) { if (past && blade_in(CUT_PAST, h)) past_(at); continue; }
        if (!blade_in(CUT_EREN, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, limb >= 2 ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(limb, force, at, 1);
    }
}
/// His crystal takes two spears, and the one on his nape only one while he is down. The host counts strong hits, so for him one spear is half of those it needs.
static void speared_crystal(int limb, V3 at)
{
    static double nape_cracked;
    blade_done(1, 1000, 0);                                  // the game's own number
    sfx("swordclang", at, 1, 20, .7f);
    for (int i = 0; i < 8; i++) beast_bit(M_BSPARK, at, vup(vmul(rball(), 8), 3), .6f, .3f, .02f, 1);
    kit_struck(&life, syaw, shown, at, limb < 2 ? 12 : 22);
    int n = 1;
    if (limb < 2) n = (int)clampf(CRACKS - legs[limb].count, 1, (CRACKS + 1) / 2);
    else if (phase == FIRM && down() && !mends()) { nape_cracked = 0; tell("1000! He is down: one spear breaks the crystal on his nape!"); }
    else if (now_s() > nape_cracked) { nape_cracked = now_s() + 15; tell("1000! The crystal on his nape cracks. One more spear!"); return; }
    else { nape_cracked = 0; tell("1000! The crystal on his nape breaks!"); }
    for (int i = 0; i < n; i++) if (am_host) damage(limb, limb < 2 ? STRONG : NAPE_BREAKS, my_actor); else net_msg(1, 0, "eren2", "iifv", OP_HIT, limb, (double)(limb < 2 ? STRONG : NAPE_BREAKS), at);
}
/// A thunder spear went off here: close to his nape it does something, and close to a leg with crystal on it. 1,000 each time.
void eren_speared(V3 p, int amount)
{
    float best = 3.4f;
    int leg = -1;
    if (!(eren_here() && fights()) || playing < 0) return;
    if (vdist(p, nape()) <= best) {
        if (counts(2)) speared_crystal(2, p);
        else if (counts(3)) { blade_done(1, amount, 0); hurt(3, amount, p, 1); }       // too hot: his back is right below it
        else past_(p);
        return;
    }
    for (int k = 0; k < 2; k++) {
        if (phase != FIRM || legs[k].is != CRYSTAL || !counts(k)) continue;
        V3 knee = key_at(k ? RLEG : LLEG), way = vsub(key_at(k ? RFOOT : LFOOT), knee);
        float d = vdist(p, vadd(knee, vmul(way, clamp01(vdot(vsub(p, knee), way) / fmaxf(.01f, vdot(way, way))))));
        if (d < best) { best = d; leg = k; }
    }
    if (leg >= 0) speared_crystal(leg, p);
}
float eren_bone(V3 p, int *bone)
{
    float best = 1e9f;
    for (int i = 0; i < bones; i++) { float d = vdist(p, w_[i].at); if (d < best) { best = d; *bone = i; } }
    return best;
}
int eren_bone_at(int b, V3 *at, Q4 *turn) { if (b < 0 || b >= bones) return 0; *at = w_[b].at; *turn = w_[b].q; return 1; }

void eren_thrown(V3 p, float reach, int amount)
{
    float away;
    V3 at;
    int past;
    if (!(fights()) || now_s() < next_thrown) return;
    int limb = hits(p, p, fminf(reach, 2.5f), &at, &past);
    if (limb < 0) { if (!past) closest(p, p, &away, &at); if (past || away <= reach) { next_thrown = now_s() + .4; past_(at); } return; }
    next_thrown = now_s() + .4;
    hurt(limb, amount, at, 0);
}
int eren_touches(V3 p) { float away; V3 at; if (!eren_here()) return 0; closest(p, p, &away, &at); return away < .5f; }
int eren_aim(V3 from, V3 dir, float far, V3 *out)
{
    static const signed char spots[] = { NECK, CHEST, LLEG, RLEG };
    float least = .8f;
    int found = 0;
    if (!fights() || playing < 0) return 0;
    for (int i = 0; i < 4; i++) {
        V3 p = i ? spots[i] == CHEST && phase == TWO ? back_point() : key_at(spots[i]) : nape(), w = vsub(p, from);
        if (vlen(w) > far || vdot(vunit(w), dir) < least) continue;
        least = vdot(vunit(w), dir);
        *out = p;
        found = 1;
    }
    return found;
}

void eren_files(void) { if (!ok) eren_init(); }     // Doggo Bosses came while the game runs
void eren_init(void)
{
    if (!files()) return;
    ok = unpack();
    if (!ok) { say("the Attack Titan's pack is broken"); return; }
    if (!(ok = skin_init())) say("the Attack Titan: this game has no skin on bones");
    void *src = il2_class("UnityEngine", "AudioSource");
    t_source = src ? il2_held(il2_hold(il2_type(src))) : 0;
    m_shot = il2_method(src, "PlayOneShot", 2, 0); m_space = il2_method(src, "set_spatialBlend", 1, 0); m_near = il2_method(src, "set_minDistance", 1, 0); m_far = il2_method(src, "set_maxDistance", 1, 0);
}

// ---- every frame ----

/// One tongue of a real fire: bright and small where it starts, then orange, thinner and redder as it climbs, and smoke and sparks out of its top.
static void flame(V3 p, V3 way, float size, float heat)
{
    float live = rnd(.32f, .6f);
    air_add(&(Air){ AIR_FLAME + rolls(2), 1, p, way, live, size, size * .3f, 0, .9f, -5, heat > .66f ? 0xFFD080F0u : heat > .33f ? 0xFF983AE8u : 0xF85418C8u });
    if (!rolls(3)) air_add(&(Air){ AIR_GLOW, 1, p, vmul(way, .6f), live * .8f, size * 2.6f, size * 1.2f, 0, 1, -5, 0xFF5A1448u });
    if (!rolls(6)) air_add(&(Air){ AIR_STAR, 1, p, vup(vadd(way, vmul(rball(), 3.5f)), 3), rnd(.8f, 1.7f), .2f, .03f, 6, .7f, -1.5f, 0xFFB048FFu });
    if (!rolls(7)) air_smoke(vup(p, size * 1.6f), vup(vmul(way, .7f), 2.5f), size * 2.2f, 1.5f, 0x2C282670u);
}
/// The fire out of his nape and over his shoulders, on his fists and forearms, and a great one out of his back when that is open. It bends behind him when he moves.
static void flames(double t, float dt)
{
    static const signed char from[] = { LHAND, RHAND, CHEST, RHAND, LHAND, HEAD, LFORE, RFORE, LUPLEG, RUPLEG };
    static int turn;
    static float curl;
    static V3 was;
    if (burn < .5f || t < next_flame) return;
    float much = fmaxf(.3f, quality_much(10) / 10.f);
    next_flame = t + .034 / much;
    curl += .034f;
    V3 neck = nape(), behind = vmul((V3){ sinf(syaw * PI / 180), 0, cosf(syaw * PI / 180) }, -1), across = vcross((V3){ 0, 1, 0 }, behind), wind = vmul(vsub(neck, was), 1 / fmaxf(.03f, dt));
    was = neck;
    if (vlen(wind) > 30) wind = vmul(vunit(wind), 30);
    wind = vmul(wind, .62f);                                 // it goes with him, a little late: that bends it
    float breath = .85f + .25f * sinf(curl * 2.1f) + .12f * sinf(curl * 7.3f);
    for (int i = 0; i < 3; i++) {                            // a line of fire from shoulder to shoulder, highest over his nape
        float x = rnd(-1, 1), mid;
        x *= fabsf(x); mid = 1 - fabsf(x);
        float h = rnd(0, 1); h *= h;                         // most of it starts low; what starts higher is thinner and redder
        V3 p = vadd(vadd(vup(vadd(neck, vmul(across, x * 2.3f)), h * 4 * mid * breath - fabsf(x) * .9f), vsub(vmul(behind, h * 1.2f), vmul(wind, h * .12f))), vmul(rball(), .25f)), way_ = vadd(vadd(vup(vmul(behind, 1.6f + mid), (2.2f + 3 * mid) * breath), vmul(across, sinf(curl * 3.7f + x * 4) * 1.3f)), wind);
        flame(p, way_, (2.4f + 3.4f * mid) * (1 - .5f * h) * breath * rnd(.75f, 1.2f), 1 - h * 1.1f - .3f * fabsf(x) + rnd(-.3f, .1f));
    }
    air_add(&(Air){ AIR_GLOW, 1, vup(vadd(neck, vmul(behind, .5f)), 1.1f), vmul(wind, .4f), .16f, 5.4f * breath, 4.4f, 0, 0, 0, 0xFF621638u });      // the light in the middle of it
    int w = from[turn++ % 10], fist = w == LHAND || w == RHAND;
    if (fist && !rolls(4)) flame(vadd(key_at(w), vmul(rball(), fist ? .7f : 1.3f)), vadd(vup(vmul(rball(), .8f), rnd(2.5f, 5)), wind), fist ? rnd(1.4f, 2.2f) : rnd(.8f, 1.4f), rnd(.1f, .8f));
    if (!back_open()) return;
    V3 b = back_point();
    for (int i = 0; i < 2; i++) flame(vadd(b, vmul(rball(), .6f)), vup(vmul(rball(), 1.6f), rnd(6, 10)), rnd(2.4f, 3.8f), rnd(.3f, 1));
    air_add(&(Air){ AIR_GLOW, 1, b, (V3){ 0, 0, 0 }, .14f, 4.2f + .7f * sinf((float)fmod(t * 9, 6.283)), 3.6f, 0, 0, 0, 0xFFC87890u });
}
static int loud;
void eren_tick(float dt)
{
    if (phase > COMING && phase < OVER) { // over the whole fight
        float d = 0;
        for (int k = 0; k < 2; k++) d += legs[k].is == CRYSTAL ? .5f * legs[k].count / CRACKS : legs[k].is == BARE ? .5f + .5f * legs[k].count / need : legs[k].is == HEALS ? 1 - healed(k) : 1;
        kit_left[1] = phase == ONE ? 1 - .15f * cuts / need : phase == HARDENS ? .85f : bare_() ? .5f * part01 : phase == FIRM ? .85f - .175f * d : phase == TWO ? .5f * part01 : .5f;
    }
    double t = now_s();
    V3 me = { 0, 0, 0 };
    if (!in_room) { if (phase) remove_him(); return; }
    if (!phase || dt <= 0) return;
    if (!game_player()) { clear(); return; }                 // a new level
    if (am_host && eren_here()) lead(dt); else if (eren_here() && t - heard > 12) { remove_him(); return; }
    if (phase == OVER && (kit_going(&passage) ? kit_gone(&passage) : t - phase_at > 10)) { remove_him(); return; }
    int have = my_head(&me, 0);
    float k = 1 - expf(-10 * dt);
    if (vdist(shown, pos) > 60) shown = pos;
    shown = vlerp(shown, pos, k);
    syaw += angle_to(syaw, yaw) * k;
    if (playing < 0) pose(0);
    if (!build()) return;
    pose(dt);
    V3 seen;
    if (!(hunting && target >= 0 && head_of(target, &seen))) seen = (V3){ shown.x + sinf(syaw * PI / 180) * 60, key_at(HEAD).y, shown.z + cosf(syaw * PI / 180) * 60 };
    kit_life(&life, (KitBone *)w_, rest, bones, shown, syaw, key[CHEST], key[NECK], key[HEAD], seen, act < 0 || (act >= HOOK && act <= STOMP && t - act_at < .6) || (act == CHARGE && t - act_at < .5) ? 1 : 0, act < 0 ? phase == TWO ? 2 : 1 : .25f, phase == TWO ? .7f : 1.1f, dt);
    if (phase == COMING && kit_new(&passage) && t - phase_at < 1.5) kit_come(&passage, 1, shown);
    draw();
    kit_steam(&passage, 1, (KitBone *)w_, bones, shown, phase == OVER && !kit_going(&passage) ? (float)(t - phase_at) : -1, 10);
    if (!kit_going(&passage)) burn += clampf((phase == TWO || phase == OVER || (phase == ANGRY && act == ROAR && t - act_at > IGNITES) ? 1 : 0) - burn, -dt * 3, dt * 3);
    dress();
    if (vlen(shoved) > .5f && have && !inside()) { push_me(vmul(shoved, dt)); shoved = vmul(shoved, expf(-3.2f * dt)); } else shoved = (V3){ 0, 0, 0 };
    if (act == ROAR && phase != HARDENS && cue(0, 0)) {                          // he comes with lightning around him, and gets angry with it
        near_(100);
        sound(S_THUNDER, "rumble", 1, .7f);
        sound(S_BOLTS, "blast", 1, .6f);
        if (phase != COMING && !ape_effect(E_LIGHTNING, vup(shown, .03f), 4, 8)) bolt(shown);
        loud = 1;
    }
    if (act == ROAR && cue(1, .95)) speaks(V_ROAR);           // his head goes back and his mouth opens with it
    stones(dt);
    news();
    if (act == ROAR && phase == ANGRY && cue(4, IGNITES)) {  // he catches fire
        sfx("ignite", key_at(CHEST), 1, 200, .6f); sfx("flame", key_at(CHEST), 1, 200, .6f); sfx("blast", shown, 1, 200, .8f);
        big_dust(shown);
        for (int i = quality_much(46); i > 0; i--) flame(vadd(key_at(CHEST), vmul(rball(), 3)), vup(vmul(rball(), 18), 9), rnd(1.2f, 2.8f), rnd(0, 1));
        if (have && flat(me, shown) < 30) kit_fling(me, shown, 26);
    }
    if (act != ROAR && loud) { loud = 0; near_(10); }
    if (act == STOMP && cue(2, SHOCK_AT)) { sound(S_FALL, "slam", 1, .9f); big_dust(key_at(RFOOT)); }
    if (act == JUMP && cue(2, 2.15)) { sound(S_FALL, "slam", 1, .8f); big_dust(shown); }
    static const struct { int move, bit; float when; int at, great; } swings[] = { { HOOK, 2, .5f, RHAND, 1 }, { HEEL, 2, .75f, RFOOT, 0 }, { SPIN, 2, .5f, RFOOT, 0 }, { SWEEP, 2, .35f, LFOOT, 0 }, { JUMP, 3, 1.4f, RFOOT, 1 },
        { COMBO, 2, .25f, LHAND, 0 }, { COMBO, 3, .74f, RHAND, 0 }, { COMBO, 5, 1.2f, LHAND, 1 }, { UPPER, 2, .5f, RHAND, 1 }, { CHARGE, 2, .5f, CHEST, 1 }, { HAMMER, 2, .95f, RHAND, 1 },
        { RAPID, 2, .3f, LHAND, 0 }, { RAPID, 3, .6f, RHAND, 0 }, { RAPID, 5, .88f, LHAND, 0 }, { RAPID, 6, 1.16f, RHAND, 0 }, { RAPID, 7, 1.44f, LHAND, 0 }, { RAPID, 8, 2.3f, RHAND, 1 },
        { POUND, 2, .48f, RHAND, 0 }, { POUND, 3, .84f, LHAND, 0 }, { POUND, 5, 1.14f, RHAND, 0 }, { POUND, 6, 1.42f, LHAND, 0 }, { POUND, 7, 1.68f, RHAND, 0 }, { POUND, 8, 2.26f, RHAND, 1 }, { LEAP, 2, .45f, CHEST, 1 }, { LEAP, 3, 1.08f, RHAND, 1 }, { BITE, 2, .3f, CHEST, 1 }, { BACKFIST, 2, .34f, RHAND, 0 }, { BACKFIST, 3, 1.1f, LHAND, 1 } };
    for (unsigned i = 0; i < sizeof swings / sizeof *swings; i++) if (act == swings[i].move && cue(swings[i].bit, swings[i].when)) { sfx("throw", key_at(swings[i].at), 1, 50, swings[i].great ? .5f : .7f); if (phase == TWO) sfx("flame", key_at(swings[i].at), .7f, 50, 1.3f); }
    for (int i = 0; i < SLAMS; i++) {
        if (slams[i].move != act || !cue(10 + i % 7, slams[i].when)) continue;
        int great = slams[i].wide > 20;
        V3 p = fist(slams[i].with);
        p.y = shown.y;
        sound(S_FALL, "slam", great ? 1 : .8f, great ? .75f : 1); if (great) sfx("quake", p, 1, 90, .9f); big_dust(p); ape_torn(p, great ? 1.1f : .6f);
        for (int k_ = quality_much(great ? 14 : 5); k_ > 0; k_--) beast_bit(M_BROCK, vup(p, .4f), vup(vmul(rball(), 9), great ? 11 : 7), 1.6f, rnd(.3f, .9f), .05f, 1);
        if (am_host) ruins_smash(vup(p, 2), great ? 7 : 4, 2);
    }
    if (act == BITE && cue(9, .64)) sfx("bite", key_at(HEAD), 1, 50, .8f);
    if (act == HURL && am_host && cue(9, THROW_AT)) {
        V3 h, to = head_of(target, &h) ? vup(h, -.7f) : vadd(shown, vmul(ahead(yaw), 60)), from_ = fist(2);
        net_msg(1, 0, "eren2", "ivv", OP_ROCK, from_, to);
        throws(from_, to);
    }
    if (act == HAMMER && cue(9, HAMMER_AT)) {
        V3 p = vlerp(key_at(LHAND), key_at(RHAND), .5f);
        p.y = shown.y;
        sound(S_FALL, "slam", 1, .75f); sfx("quake", p, 1, 90, .9f); big_dust(p); ape_torn(p, .9f);
        for (int i = quality_much(14); i > 0; i--) beast_bit(M_BROCK, vup(p, .4f), vup(vmul(rball(), 9), 10), 1.6f, rnd(.3f, .9f), .05f, 1);
        if (phase == TWO) for (int i = quality_much(26); i > 0; i--) { V3 d = ahead(rnd(0, 360)); flame(vup(vadd(p, vmul(d, 2)), .6f), vup(vmul(d, rnd(14, 26)), 1.5f), rnd(1.4f, 2.6f), rnd(0, 1)); }
    }
    if ((act == RAPID && cue(9, 2.6)) || (act == CHARGE && cue(9, 1.45))) { V3 p = key_at(act == RAPID ? RHAND : RFOOT); sound(S_FALL, "slam", .9f, .95f); big_dust(p); }
    if (act == OVERHEAT && cue(9, 1.15)) { sound(S_FALL, "slam", .9f, .8f); big_dust(shown); sfx("sizzle", back_point(), 1, 120, .5f); }
    if (act == DOWNED && cue(3, 1.6)) { sound(S_FALL, "slam", .7f, 1); big_dust(shown); }
    flames(t, dt);
    if (act == DOWNED && cue(2, 2.4)) { sound(S_FALL, "slam", 1, .7f); big_dust(shown); }
    if (act == KILLED && cue(2, 2.5)) { sound(S_FALL, "slam", 1, .6f); big_dust(key_at(HIPS)); }
    if (t > next_steam && (phase == OVER || down() || act == ROAR || phase == TWO)) {      // steam: all over him when he is beaten, out of his nape when it is open
        next_steam = t + (phase == OVER ? .12 : down() ? .15 : act == ROAR ? .1 : .5) / fmaxf(.3f, quality_much(10) / 10.f);
        steam(act == OVERHEAT ? back_point() : down() ? key_at(rolls(2) ? LLEG : RLEG) : key_at(phase == OVER ? rolls(2) ? CHEST : HIPS : CHEST), down() ? .6f : 4);
    }
    rock_tick(me, have && !inside());
    if (!phase) return;
    if (playing >= 0) kit_follow(SAYS, key_at(HEAD));
    if (!eren_here() || !phase) return;
    if (have && !inside()) { catches(me); if (!eren_here()) return; blades(); }
}
