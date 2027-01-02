// The Rod Reiss Titan: 130 metres of him, far too heavy to stand. The body is made from "Rod Reiss Titan" by Lightning McQueen productions (Sketchfab, licence CC BY 4.0), with fewer and
// evener triangles, new pictures, a new skeleton and moves made for this mod.
// How he fights, the numbers and the messages: the same as RodTitan.cs of the PC mod, change them only in both. The host moves him and counts. Every player's own game says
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
#include "rod.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "rebels.h"
#include "rip.h"
#include "breach.h"
#include "menu.h"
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
static const unsigned char *rod_pak, *rod_pak_end, *rodtex_bin, *rodtex_bin_end;
static int files(void) { rod_pak = bosspak_file("rod.pak", &rod_pak_end); rodtex_bin = bosspak_file("rodtex.bin", &rodtex_bin_end); return rod_pak && rodtex_bin; }

enum { IDLE, WALK, TURN, SWEEPL, SWEEPR, SLAML, SLAMR, ROLL, STEAM, ROAR, RISE, UP, FALLS, DOWN, KILLED, ARISE, MOVES, ACTS = MOVES };
enum { OFF, COMING, BATTLE, ENDED };
enum { OP_STATE, OP_HIT, OP_GONE, OP_VOICE, OP_RAIN = 5, OP_BARRELS, OP_GRAB, OP_TOSS, OP_BANG };
enum { HIPS, HEAD, LARM, RARM, LFORE, RFORE, LHAND, RHAND, LUPLEG, RUPLEG, LLEG, RLEG, LFOOT, RFOOT, CHEST, NECK };
enum { V_ROAR, V_HURT, V_KILL, V_GROWL, VOICES };
enum { WALKS = 1, TURNS = 2, HOLDS = 4, WEAK = 8, RAGES = 16, OUTER = 32, INNER = 64 };      // he hangs on the wall, a barrel has made him weak, every home is gone (older versions), he is still outside, he has broken the wall
#define HEALTH 20000                                         // his nape on hard, for every place in the server
#define HELD 6.f                                             // so much longer he lies there: 14 seconds between the fall and getting up
#define STANDING .4f                                         // his nape while he is well
#define NAPE_WIDE 5.2f
#define CRUSH 13.f                                           // so close to where his hand comes down
#define PACE 1.f
#define WORN 4000                                            // his open front on hard: alone,
#define WORN_MORE 2000                                       // and for every place more. The normal one has half of both
#define FORGETS 520
#define SPEED 12.3f
#define TURNS_BY 17.f
#define UP_FOR 8.f                                           // so long he shows his front
#define STEAM_FROM 1.2f
#define STEAM_TO 3.9f
#define STEAM_WIDE 34                                        // from the middle of his body
#define HOT_FOR .9f
#define FALLS_AT 1.62f
#define BENEATH 27.f                                         // so close to the middle of his body nobody lives when he comes down
#define FALL_THROWS 95.f
#define HOT_AT 27.f                                          // so close to the middle of his body the air is hot
#define FACE_HOT 17.f
#define BURNS 2.4f                                           // so many seconds before his face and under him
#define BURNS_UP 5.f                                         // and while he shows his front
#define WARM 0.5f                                            // on his back it never gets worse than this
#define BURST_AT 5.6f
#define BURST_KILLS 62.f
#define BURST_THROWS 240.f
#define GONE_AT 10.5f
// ---- the town (Shiganshina): the wall he holds on to, the homes he is after, the barrels on the wall. The same numbers as in RodTitan.cs ----
// he comes from outside, hangs on the wall, breaks it and destroys the homes
#define TOWN_BASE 20000.f                                    // all of his health there: this,
#define TOWN_MORE 10000.f                                    // and so much for every place in the server. The same on normal and hard
#define OUTER_SHARE .25f                                     // so much of it he loses at the wall, then he breaks it
#define OUTER_TAKES .1f                                      // at the wall everything but a barrel does only this much
#define FALLEN_TAKES 1.5f                                    // in the town, while he lies there or is weak. Else everything counts in full
#define BARRELS_ALONE 8.f                                    // so many barrels for that share: alone,
#define BARRELS_MORE 2.f                                     // and for every place more
#define INNER_BARREL .5f                                     // in the town a barrel does this much of it
#define OUTER_FOR 180.f                                      // so long he hangs there if nobody stops him
#define HEAL_AFTER 8.f
#define HEAL_BY .002f                                        // of all his health, every second, when nobody has hurt him for so long
#define RAZE_ALL 390.f                                       // seconds for the whole town, when nobody disturbs him
#define LOST_AT .05f                                         // when only this much of the homes is left, the town has fallen
#define FURY 1.2f
#define HANDS_AT 3.f                                         // so far outside the middle of the wall his hands lie
#define THROUGH -95.f                                        // so far inside he is through the hole
#define WALL_TOP 91.f
#define ARM_LONG 95.19f                                      // from his hips to his hands
#define ARM_OFF 3.61f
#define HIP_HIGH 12.f
#define HIP_BACK 33.f
#define WEAK_FOR 12.f                                        // for every barrel
#define WEAK_MOST 36.f
#define WEAK_TAKES 1.5f
#define WEAK_SLOW .75f
#define RAGE_KNOCKS 1.3f
#define RAZE_WIDE 80.f                                       // so far around his arm the houses fall:
#define RAZE_MOST 150.f                                      // more when he is late
#define HURRY 1.18f                                          // his blows are that much faster than they were drawn
#define WILD 1.1f
#define BASH_LASTS 1.5f
#define BASH_HITS .95f
#define BASH_BACK 9.f                                        // degrees he pulls back before he throws himself against the wall
#define BARREL_EVERY 5.f                                     // at the wall, for one player. Faster for more
#define ROOF_EVERY 14.f                                      // in the town they lie on roofs
#define ROOF_FAR 190.f
#define ROOF_MOST 3
#define BARREL_FALLS 14.f
#define BARREL_BIG 1.6f
#define BARREL_NEAR 9.f                                      // in Shiganshina it is enough when it goes off so close to him
#define BARREL_KILLS 4.f
#define BARREL_THROWS 14.f
#define THROW_BY 4.f                                         // times as fast as your hand
#define THROW_MOST 55.f
#define THROW_LEAST 3.f
#define GRAB_AT 1.7f
#define HELD_MOST 25.f
#define FLIES_MOST 7.f
#define BARRELS 8
#define STATE_OLD 5                                          // what versions before 2 January 2027 send after the sixteen numbers
#define STATE_MORE 8                                         // after the sixteen numbers: weak for so long, homes left, homes, his blow against the wall, 1, how far he can heal, how long he still hangs there, how long he has been at the homes
static const float barrel_at[] = { -84, -72, -60, -36, 36, 60, 72, 84 };      // along the wall, from where his head is
#define DARK_ 0x4A403AA0u
static const float lasts[ACTS] = { 0, 0, 0, 5, 5, 5, 5, 4.2f, 5, 4, 3, UP_FOR, 5, 10, 1e9f, 5 };
// when a blow gets you: what of him, from when to when, and when it hits the ground (0 = never)
static const struct { int move, with; float from, to, down; } blows[] = {
    { SWEEPL, LHAND, 1.25f, 2.2f, 0 }, { SWEEPR, RHAND, 1.25f, 2.2f, 0 }, { SLAML, LHAND, 1.48f, 1.77f, 1.72f }, { SLAMR, RHAND, 1.48f, 1.77f, 1.72f },
};
#define EACH_BLOW for (unsigned i = 0; i < sizeof blows / sizeof *blows; i++) if (blows[i].move == act)

// ---- what is in the packs ----

#define BONES 60
#define NUMBERS 16
#define PARTS 3                                              // skin, the open front, head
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
    if (!rod_pak) return 0;                                   // Doggo Bosses is not here
    if (had == kind) return 1;
    const unsigned char *b = rod_pak, *p = b + 4, *end = rod_pak_end;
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
static double phase_at, act_at, heard, next_send, next_full, quiet, next_attack, next_target, next_steam, next_way, last_hurt, next_grunt, angry_until, next_rise, next_roll, next_roar, next_path;
static float health, most_, part01, worn, yaw, since_steam, climbs;
static V3 pos, home, roam;
// what I see
static uint32_t root, joint[CAPS], bone_go[BONES] /* their Transforms */, look_mat[PARTS], look_tex[PARTS], bump_tex[2], skin_r, mesh_;
static V3 shown, hip_now, hip_was, shoved;
static float syaw, move_time, blend_for, old_time, hot, burnt;
static double blend_at, safe_until, next_thrown, shove_, flung_, next_puff, hiss_at, warned, next_fire;
static int playing = -1, before = -1, was_up[2], burst;
static Q4 q_now[BONES], q_was[BONES];
static int used[BONES], used_n;
static struct { V3 at; Q4 q; } w_[BONES];
#define STONES 46
static struct { uint32_t go; V3 from, way, to, spin; Q4 q; double born, next; float lasts, wide; int piece, burns; } stones[STONES];
static int stones_n;
// the town. plan: 0 none yet, 1 to the wall, 2 he holds on to it, 3 to the houses, 4 he smashes them, 7 he breaks the wall and comes through
static int town, outer, inner, barrels_new, fell, razed, cracked, seen_hold, tinted, plan, homes_left, homes_all, bash_cue, barrel_seq;
static double weak_until, bash_at = -100, next_bash, next_town_hit, plan_at, raze_at, next_count, next_barrel, next_barrels, next_jit, next_kick, told_rubble, told_grab, told_shake, told_barrel, rested, next_burn, next_roof, next_lost;
static float outer_left, heal_most = 1, raze_clock;
static float stuck, jit = 1, lean, shake, shake_t;
static V3 goal;
static Q4 tilt_q = { 0, 0, 0, 1 }; static float tilt;
typedef struct { int id, state, who, hand, seen; V3 p, v, home, last; double t0, sent, next; uint32_t go; } Barrel;      // state: 0 it stands, 1 somebody holds it, 2 it flies
static Barrel barrels[BARRELS];
static int barrels_n;
static V3 hand_was[2], hand_goes[2];
static void drop(uint32_t *h);
static void barrel_gone(int i) { drop(&barrels[i].go); barrels[i] = barrels[--barrels_n]; }
#define WAVES 8
static struct { V3 at; double born, next; float far; int hit, on; } waves[WAVES];      // they run over the ground from where he stamped
static void wave(V3 at, float later, float far, int hit) { for (int i = 0; i < WAVES; i++) if (!waves[i].on) { waves[i].at = at; waves[i].born = now_s() + later; waves[i].next = 0; waves[i].far = far; waves[i].hit = hit; waves[i].on = 1; return; } }
static Voice says = { { { "rodrroar" }, { "rodrhurt1", "rodrhurt2" }, { "rodrkill1" }, { "rodrgrowl1" } }, { 1, .95f, 1, 1 }, .last = { 0 } };
#define SAYS (&says)
static Life life;
static Passage passage;
static float drawn_big;

int rod_here(void) { return phase > OFF && phase < ENDED; }
V3  rod_at(void) { return shown; }
// the hard one has twice the health, waits less and burns faster
static int hard_(void) { return hard_of(B_ROD); }
static int in_town(void) { return town || flags & (OUTER | INNER); }
static float whole_(void) { return in_town() ? TOWN_BASE + TOWN_MORE * frost_slots() : HEALTH * frost_slots() * (hard_() ? 1 : .5f); }
static float barrel_hurts(void) { return whole_() * OUTER_SHARE / (BARRELS_ALONE + BARRELS_MORE * (frost_slots() - 1)); }
static int is_outer(void) { return flags & OUTER; }          // he is still outside the wall of Shiganshina
static int is_inner(void) { return flags & INNER; }          // he has broken the wall and is after the homes
static float front_(void) { return (WORN + WORN_MORE * (frost_slots() - 1)) * (hard_() ? 1 : .5f); }
static float knocks(void) { return (hard_() ? 1.6f : 1) * (flags & RAGES ? RAGE_KNOCKS : 1); }     // how much further they throw you
static float pick(float hard, float normal) { return hard_() ? hard : normal; }
static float clock_of(int m, float t) { return m != DOWN || t < 4.9f ? t : t > 4.9f + HELD ? t - HELD : 4.9f; }      // he lies there
static int down(void) { return act == DOWN; }
static int mad(void) { return part01 < .6f || is_inner(); }
static float rate(int a) { return (a >= SWEEPL && a <= ROLL) || a == ROAR ? HURRY : 1; }
static float act_time(void) { return (float)(now_s() - act_at) * rate(act); }
/// He hangs on the wall with both hands.
static int grips(void) { return flags & HOLDS && phase == BATTLE; }
static int weak_(void) { return flags & WEAK && phase == BATTLE; }
static int raging(void) { return flags & RAGES; }
/// How much of a hit on his nape or his front counts just now.
static float takes(int limb) { return is_outer() ? OUTER_TAKES : is_inner() ? down() || weak_() ? FALLEN_TAKES : 1 : (limb == 5 || down() ? 1 : STANDING) * (weak_() ? WEAK_TAKES : 1); }
/// How far he has to lean back so that his hands reach the top of the wall, and how far before him they are then.
static float lean_for(float y) { return asinf(clampf((WALL_TOP - y - HIP_HIGH) / ARM_LONG, 0, .95f)) * 180 / PI + ARM_OFF; }
static float reach(float y) { return ARM_LONG * cosf((lean_for(y) - ARM_OFF) * PI / 180) - HIP_BACK; }
static float bash_lean(float u) { return u < 0 || u > BASH_LASTS ? 0 : u < .7f ? -BASH_BACK * smooth(u / .7f) : u < BASH_HITS ? -BASH_BACK + (2 + BASH_BACK) * (u - .7f) / (BASH_HITS - .7f) : 2 - 2 * (u - BASH_HITS) / (BASH_LASTS - BASH_HITS); }
/// Hot steam comes out of him: nobody can stay on him.
static int steams(void) { float t = act_time(); return act == STEAM && t > STEAM_FROM && t < STEAM_TO; }
static int nape_open(void) { return phase == BATTLE && !steams(); }
/// He is up on his arms and shows his front.
static int shows(void) { float t = act_time(); return phase == BATTLE && (act == UP || (act == RISE && t > 2) || (act == FALLS && t < .9f)); }
static float quick(void) { return (mad() ? 1.18f : 1.04f) * (hard_() ? 1.08f : .94f) * WILD * (is_inner() ? FURY : 1) * (weak_() ? WEAK_SLOW : 1) * jit; }
static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static float towards(float a, float b, float step) { float d = angle_to(a, b); return a + clampf(d, -step, step); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 bone_point(int b, V3 p) { return vadd(w_[b].at, qrot(w_[b].q, p)); }
static V3 key_at(int k) { return w_[key[k]].at; }
static V3 nape(void) { return bone_point(key[NECK], nape_); }
static int rolls(int n) { return rand() % n; }
static void announce(const char *how, ...) { char b[160]; va_list v; va_start(v, how); vsnprintf(b, sizeof b, how, v); va_end(v); frost_announce(b); }

void rod_again(void)
{
    drawn_big = 0;
    for (int i = 0; i < CAPS; i++) { il2_drop(joint[i]); joint[i] = 0; }
    for (int i = 0; i < BONES; i++) { il2_drop(bone_go[i]); bone_go[i] = 0; }
    drop(&root); drop(&mesh_);
    il2_drop(skin_r); skin_r = 0;
    tinted = 0;
    for (int i = 0; i < PARTS; i++) { drop(&look_mat[i]); drop(&look_tex[i]); if (i < 2) drop(&bump_tex[i]); }
}
static void clear(void)
{
    rod_again();
    kit_hush(SAYS);
    memset(&life, 0, sizeof life); memset(&passage, 0, sizeof passage); drawn_big = 0;
    phase = OFF; act = playing = -1; was_up[0] = was_up[1] = burst = 0; flags = leads = hunting = 0;
    while (stones_n) drop(&stones[--stones_n].go);
    shoved = (V3){ 0, 0, 0 }; hot = burnt = 0;
    memset(waves, 0, sizeof waves);
    while (barrels_n) barrel_gone(0);
    town = outer = inner = fell = cracked = seen_hold = tinted = plan = homes_left = homes_all = 0; outer_left = raze_clock = 0; heal_most = 1; breach_close(BREACH_SIDE); lean = shake = tilt = 0; tilt_q = (Q4){ 0, 0, 0, 1 }; weak_until = 0; bash_at = -100; jit = 1;
}
static void remove_him(void) { clear(); quiet = now_s() + 2; }

const char *rod_status(void)
{
    static char s[400];
    if (phase == COMING) return "The Rod Reiss Titan is coming!";
    if (phase != BATTLE) return "He is not here.";
    if (is_outer()) {
        int n = snprintf(s, sizeof s, "Rod Reiss Titan: %d%% of %.0f. %s", (int)ceilf(part01 * 100), most_, grips() ? "He hangs on the wall. Grab the barrels on the wall and throw them at him!" : "He crawls to the wall from outside, right of the gate. Get up there!");
        if (grips()) snprintf(s + n, sizeof s - n, " He breaks through in %d s, or when he is down to %.0f%%.", (int)ceilf(fmaxf(0, outer_left)), 100 * (1 - OUTER_SHARE));
        return s;
    }
    int n = is_inner() ? snprintf(s, sizeof s, "Rod Reiss Titan: %d%% of %.0f. ", (int)ceilf(part01 * 100), most_) : snprintf(s, sizeof s, "Rod Reiss Titan: his nape %d%%. ", (int)ceilf(part01 * 100));
    if (shows() && act != FALLS && act != STEAM && !down()) n += snprintf(s + n, sizeof s - n, "His front is open! Hit what glows: %d%% done.", (int)(100 * worn));
    else n += snprintf(s + n, sizeof s - n, "%s", act == STEAM ? "Steam! Stay away until it stops." : down() ? "He has fallen! Cut his nape!" : act == FALLS ? "He comes down! Get out from under him!" :
        is_inner() ? "He destroys the town! Cut his nape before every home is gone. He heals when nobody hits him." : "Come over his back and cut his nape. Keep away from his face: the air burns.");
    if (weak_() && n < (int)sizeof s) n += snprintf(s + n, sizeof s - n, " Weakened for %d s: he takes more damage.", (int)ceil(fmax(0, weak_until - now_s())));
    if (homes_all > 0 && n < (int)sizeof s) snprintf(s + n, sizeof s - n, " Houses left: %d of %d.", homes_left, homes_all);
    return s;
}

// ---- the host ----

static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }
static void doit(int what) { act = what; act_at = now_s(); cues = 0; soon = 1; }
static void speaks(int what);
static void cloud(int n);
static void rains(int seed, V3 from, V3 around, float wide, int many, float big);
static void rain(V3 from, V3 around, float wide, int many, float big);
static void dust(V3 p, float wide, int n);
static void debris(V3 p, int n, float how);
static void splits(V3 at, V3 way, float wide);
static void got_me(void);
static void throw_back(V3 me, V3 from, float how);
static float from_cap(int c, V3 a, V3 b, V3 *at);
static int loses(float amount);
static void fallen(void);
static void broke(void);
static void boom(V3 p, float how);
static void mends(double t, float dt);
static void razed_(void);
static int town_(double t, float dt, int have, float far, float high, float to);
static void counted(double t);
static void barrels_lead(double t);
static void barrels_heard(const float *f, int n);
static void grab(int id, int actor);
static void toss(int id, int actor, V3 from, V3 way);
static void bang(V3 p, int hit);
static void at_wall(int have, V3 me);
static void barrels_shown(void);
static void hands(float dt);
static void glow(V3 at, float life, float from, float to, unsigned colour);
static void say_voice(int what) { net_msg(1, 0, "rod", "ii", OP_VOICE, what); speaks(what); }
static void send_state(int sure)
{
    double t = now_s();
    soon = 0; next_send = t + .125; heard = t;
    float f[NUMBERS + STATE_MORE] = { kind, phase, pos.x, pos.y, pos.z, yaw, act, act >= 0 ? (float)(t - act_at) : 0, part01, flags, hunting ? target : -1, worn, thin, blasts, (float)(t - phase_at), most_,
        (float)fmax(0, weak_until - t), homes_left, homes_all, t - bash_at < BASH_LASTS ? (float)(t - bash_at) : -1, 1, heal_most, outer_left, raze_clock };      // from here on: newer versions only
    net_msg(sure, 0, "rod", "iF", OP_STATE, f, NUMBERS + STATE_MORE);
}
static float floor_here(V3 p, float near);
void rod_summon(V3 where)
{
    if (!ok || now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    remove_him();
    kind = 0;
    if (!unpack()) { note("Not now. Try again in a moment"); return; }
    quiet = 0; leads = 1;
    home = pos = shown = where;
    yaw = syaw = boss_facing();
    ways_who = 7; ways_clear();
    town = outer = breach_map(); flags = town ? OUTER : 0;
    if (town) { home = pos = shown = breach_outside(); home.y = pos.y = shown.y = floor_here(pos, 0); yaw = syaw = yaw_of(vmul(breach_out(BREACH_SIDE), -1)); outer_left = OUTER_FOR; heal_most = 1; raze_clock = 0; breach_ready(); }
    most_ = health = whole_();
    part01 = 1; worn = since_steam = climbs = 0; target = -1; last_hurt = -100; next_way = next_roll = next_roar = next_path = 0; thin = blasts = 0; angry_until = 0; last_act = -1;
    next_attack = now_s() + 5.5; next_steam = now_s() + 20; next_rise = now_s() + 22;
    barrel_seq = 0; next_town_hit = next_barrel = 0; if (town) { ruins_homes(&homes_left, &homes_all); }
    next(COMING);
    doit(ARISE);
    send_state(1);
    announce("%s", town ? "The Rod Reiss Titan comes from outside, right of the gate! Get on the wall: barrels stand there" : "The Rod Reiss Titan is here! He is so hot that the air burns before his face");
}
/// He goes. lost: he has destroyed the town, and nobody gets anything for it.
static void escapes(int lost) { if (!rod_here() || !root) { if (lost) tell("Shiganshina has fallen!"); remove_him(); return; } if (lost) sfx("rodrroar", shown, 1, 500, .8f); tell("%s", lost ? "Shiganshina has fallen! The Rod Reiss Titan has destroyed the town" : "The Rod Reiss Titan disappears in his steam!"); cloud(24); phase = ENDED; phase_at = now_s(); act = -1; flags &= INNER; leads = 0; kit_go(&passage, KIT_ROD, shown); }
void rod_dismiss(void) { if (!am_host || !phase) return; net_msg(1, 0, "rod", "ii", OP_GONE, 0); escapes(0); }
void rod_weaken(int percent)
{
    if (!am_host || phase != BATTLE) { note("Not now: he can't be hurt"); return; }
    health = fmaxf(1, health * (100 - percent) / 100);
    part01 = health / most_; soon = 1;
    note("The Rod Reiss Titan lost %d%% of his health", percent);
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
    V3 d = vsub(gone(act, clock_of(act, b)), gone(act, clock_of(act, fmaxf(0, b - dt * rate(act)))));
    if (vlen(d) > 1e-4f) pos = ways_step(pos, vadd(pos, qrot(qturn(0, yaw, 0), d)));
}
static float wait_(float a, float b) { return rnd(a, b) / quick(); }
static float to_line(V3 p, V3 a, V3 b);
// the middle of his body: the line from his hips to his head
static V3 axis(V3 p) { V3 a = key_at(HIPS), l = vsub(key_at(HEAD), a); return vadd(a, vmul(l, clamp01(vdot(vsub(p, a), l) / fmaxf(1e-6f, vdot(l, l))))); }
static float to_axis(V3 p) { return vdist(p, axis(p)); }
static float to_axis_flat(V3 p) { V3 a = key_at(HIPS), b = key_at(HEAD); a.y = b.y = p.y; return to_line(p, a, b); }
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
        if (playing >= 0 && up > 14 && to_axis(h) < 34 && h.y > axis(h).y + 6) on = 1;
        if (d < near) { near = d; target = people[i].actor; }
    }
    climbs = on ? climbs + .5f : fmaxf(0, climbs - .25f);    // how long somebody has been up there
    hunting = target >= 0 && (near < FORGETS || t < last_hurt + 10);
}
static void goes(V3 there, float far, float stop, float dt)
{
    float want = yaw_of(vsub(there, pos)), off = angle_to(yaw, want);
    if (far > 8) yaw = towards(yaw, want, TURNS_BY * quick() * dt);
    if (far > stop + 20 && now_s() > next_kick) { next_kick = now_s() + rnd(.9f, 2.4f); yaw += rnd(-8, 8); }      // he throws himself about
    if (far > stop && fabsf(off) < 50) { flags |= WALKS; pos = ways_step(pos, vadd(pos, vmul(ahead(yaw), fminf(SPEED * quick() * dt, far - stop)))); }
    else if (fabsf(off) > 12 && far > 8) flags |= TURNS;
}
static int can[12], cans;
static void may(int what, int chance) { if (what == last_act) chance = (chance + 1) / 2; for (; chance > 0 && cans < 12; chance--) can[cans++] = what; }
static void hunts(double t, float dt)
{
    V3 h = { 0, 0, 0 };
    int have = head_of(target, &h) && hunting;
    float far = have ? flat(h, pos) : 1e9f, high = have ? h.y - pos.y : 0, to = have ? angle_to(yaw, yaw_of(vsub(h, pos))) : 0, at = act_time();
    flags = (plan == 2 ? HOLDS : 0) | (t < weak_until ? WEAK : 0) | (outer ? OUTER : 0) | (inner ? INNER : 0);
    if (t > next_jit) { next_jit = t + rnd(1.1f, 2.8f); jit = rnd(.88f, 1.24f); }      // never the same pace for long
    if (inner) mends(t, dt);
    if (act >= 0) {                                          // he still turns a little while he lifts his arm
        float aim = act == SLAML ? 15 : act == SLAMR ? -15 : 0;      // his hand comes down that much beside his middle
        if (plan == 2 || plan == 4 || plan == 7) return;
        if (have && ((act >= SWEEPL && act <= SLAMR && at < 1) || (act == RISE && at < 1.4f))) yaw = towards(yaw, yaw + to + aim, TURNS_BY * dt);
        return;
    }
    if (town && town_(t, dt, have, far, high, to)) return;
    if (!have) {
        if (t > next_way) { next_way = t + rnd(9, 20); roam = vadd(home, (V3){ rnd(-70, 70), 0, rnd(-70, 70) }); }
        goes(roam, flat(roam, pos), 9, dt);
        return;
    }
    if (t > next_rise && far < 150 && fabsf(to) < 60) { doit(RISE); say_voice(V_GROWL); announce("He pushes himself up. Hit his glowing front!"); return; }
    if (t > next_steam && (climbs > 2.5f || since_steam > .06f)) { since_steam = climbs = 0; thin++; doit(STEAM); announce("Steam! Get off him!"); return; }
    if (t > next_roll && climbs > 1.4f) { climbs = 0; next_roll = t + wait_(9, 14) * pick(1, 1.7f); doit(ROLL); say_voice(V_GROWL); return; }
    if (t > next_attack) {
        cans = 0;
        if (far < 108 && high < 34 && fabsf(to) < 70) {
            if (to > -25) { may(SLAMR, 3); may(SWEEPR, 2); }
            if (to < 25) { may(SLAML, 3); may(SWEEPL, 2); }
        }
        if (far < 130 && fabsf(to) < 45 && t > next_roar) may(ROAR, 2);
        if (cans) {
            int b = can[rolls(cans)];
            if (b == ROAR) next_roar = t + wait_(13, 20);
            last_act = b; doit(b); next_attack = t + lasts[b] / rate(b) + (rolls(5) < (mad() ? 3 : 1) ? .1f : wait_(.2f, 1) * pick(1, 1.6f));      // furious: the next one follows at once
            if (b == ROAR) say_voice(V_ROAR); else if (!rolls(3)) say_voice(V_GROWL);
            return;
        }
    }
    goes(h, far, 72, dt);
}
static void lead(float dt)
{
    double t = now_s();
    ways_who = 7; pos = kit_apart(KIT_ROD, pos, dt);
    if (!leads) { leads = 1; health = part01 * most_; home = pos; next_attack = t + 3; next_steam = t + 14; next_rise = t + 16; climbs = 0; ways_who = 7; ways_clear(); town = in_town() != 0; outer = is_outer() != 0; inner = is_inner() != 0; plan = 0; rested = 0; next_barrel = t + 4; for (int i = 0; i < barrels_n; i++) if (barrels[i].id > barrel_seq) barrel_seq = barrels[i].id; if (town) { int was = homes_all; ruins_homes(&homes_left, &homes_all); if (was > homes_all) homes_all = was; } }
    if (act >= 0 && act_time() > (act == DOWN ? lasts[DOWN] + HELD : lasts[act])) {
        int done = act;
        act = -1; soon = 1;
        if (done == RISE) doit(UP);
        if (done == UP) { doit(FALLS); say_voice(V_ROAR); announce("He comes down! Get out from under him!"); }
        if (done == FALLS || done == DOWN) { next_rise = t + wait_(20, 27) * pick(1, 1.3f); next_attack = t + 1; }
        if (done == STEAM) { next_steam = t + wait_(15, 21) * pick(1, 1.8f); next_attack = t + 1.2; }
    }
    if (phase == COMING) { if (act < 0) { next(BATTLE); next_barrel = 0; } }
    else if (phase == BATTLE) { find(t); hunts(t, dt); counted(t); }
    if (raze_at > 0 && t > raze_at) { raze_at = 0; if (town) razed_(); }      // what his arm takes along
    barrels_lead(t);
    if (act >= 0 && act < MOVES) carry(dt);
    pos.y += clampf(floor_here(pos, pos.y) - pos.y, -8 * dt, 8 * dt);
    if (t > next_full) { next_full = t + 3; send_state(1); } else if (t > next_send || soon) send_state(soon);
}

static void won(void);
static int counts(int limb);
/// So much less health. 1: that was the end of him.
static int loses(float amount)
{
    health -= amount; part01 = fmaxf(0, health / most_); soon = 1;
    if (health > 0) return 0;
    next(ENDED); doit(KILLED); send_state(1);
    announce("The Rod Reiss Titan is beaten! He is going to burst: get far away!");
    won();
    return 1;
}
/// Somebody hit him. limb: 0 1 legs, 2 nape, 3 4 arms, 5 his open front, -1 the rest.
static void damage(int limb, float amount, int who)
{
    double t = now_s();
    if (phase != BATTLE || !(amount > 0)) return;
    if (limb != 2 && limb != 5) return;
    last_hurt = t; angry_at = who; angry_until = t + 5; soon = 1;
    if (!counts(limb)) return;
    int calm = !mad();
    float raw = amount;
    amount *= takes(limb);
    if (limb == 2) since_steam += (town ? amount : raw) / most_;
    if (loses(amount)) return;
    if (limb == 5 && !outer && (worn += amount / front_()) >= 1) { worn = 0; doit(DOWN); say_voice(V_HURT); announce("His arms give way! Cut his nape!"); send_state(1); return; }
    if (town) { if (t > next_grunt) { next_grunt = t + rnd(7, 12); say_voice(V_HURT); } return; }
    if (calm && mad()) { say_voice(V_ROAR); announce("The Rod Reiss Titan is furious!"); }
    else if (t > next_grunt) { next_grunt = t + rnd(7, 12); say_voice(V_HURT); }
}

// ---- the town: the wall, the homes, the barrels ----

enum { GRIP_L = 0x4000, GRIP_R = 0x400000 };                 // OVRInput.Button: the grips
static void counted(double t)
{
    if (!town || t < next_count) return;
    next_count = t + 1;
    int n, all;
    ruins_homes(&n, &all);
    if (all > homes_all) homes_all = all;
    if (n != homes_left) { homes_left = n; soon = 1; }
    if (inner && homes_all > 0 && n <= homes_all * LOST_AT) fallen();
}
/// Host: he has destroyed the town. Nobody gets anything, and he goes.
static void fallen(void)
{
    announce("Shiganshina has fallen! The Rod Reiss Titan has destroyed the town");
    net_msg(1, 0, "rod", "ii", OP_GONE, 1); escapes(1);
}
static int next_home(void)
{
    Ruin r;
    if (!ruins_near(pos, 4000, R_HOUSE, 0, &r)) return 0;
    goal = (V3){ r.at.x, pos.y, r.at.z };
    return 1;
}
/// So many homes should be down by now. He is never much slower than that, however far they stand apart.
static int late_(void) { return (int)ceilf(homes_all * fminf(1, raze_clock / RAZE_ALL)) - (homes_all - homes_left); }
/// Host: what his arm takes along. The later he is, the more.
static void razed_(void)
{
    V3 p = vup(vadd(pos, vmul(ahead(yaw), 62)), 4);
    int want = late_(), was, left, all;
    want = want < 8 ? 8 : want > 64 ? 64 : want;
    ruins_homes(&was, &all); left = was;
    for (int i = 1; i <= 15 && was - left < want; i++) { ruins_smash(p, i <= 8 ? RAZE_WIDE * i / 8 : RAZE_WIDE + (RAZE_MOST - RAZE_WIDE) * (i - 8) / 7, 8); ruins_homes(&left, &all); }
    next_count = 0;
}
/// Straight there, whatever the game thinks about the ground: outside the wall and through the hole its titans never walk.
static void drags(V3 there, float stop, float fast, float dt)
{
    float d = flat(there, pos), want = d > 4 ? yaw_of(vsub(there, pos)) : yaw;
    if (d <= stop) return;
    yaw = towards(yaw, want, TURNS_BY * 1.5f * quick() * dt);
    if (fabsf(angle_to(yaw, want)) > 50) { flags |= TURNS; return; }
    flags |= WALKS;
    float step = fminf(fminf(SPEED * quick() * fast * dt, d - stop + .01f), d);
    pos.x += (there.x - pos.x) / d * step; pos.z += (there.z - pos.z) / d * step;
}
/// Host: he has had enough. The wall breaks, and from now on he can heal, but never above what he has now.
static void had_enough(double t, int hurt_)
{
    plan = 7; plan_at = t; cracked = 0; heal_most = part01; rested = 0; soon = 1;
    say_voice(V_ROAR);
    announce("%s", hurt_ ? "He is furious! He is going to break the wall: get away from it!" : "He breaks through the wall! Get away from it!");
}
/// Host, in the town: he heals when nobody has hurt him for a while, and the clock of the town runs.
static void mends(double t, float dt)
{
    if (plan != 7 && !down() && !shows() && act != FALLS && act != STEAM && act != ROLL) raze_clock += weak_() ? dt * .5f : dt;      // his clock stands while you keep him busy
    if (t < last_hurt + HEAL_AFTER || part01 >= heal_most) return;
    health = fminf(heal_most * most_, health + HEAL_BY * most_ * dt); part01 = health / most_;
    if (t > rested) { rested = t + 30; announce("Nobody hurts him: he heals!"); }
}
static void travel(V3 there, float far, float stop, float dt)
{
    V3 was = pos;
    goes(there, far, stop, dt);
    int walks = flags & WALKS;
    stuck = walks && flat(was, pos) < .3f * SPEED * dt ? stuck + dt : fmaxf(0, stuck - dt * .5f);
    if (stuck > 2.5f && walks) { V3 d = vsub(there, pos); d.y = 0; float l = vlen(d); if (l > 1e-4f) pos = vadd(pos, vmul(d, fminf(SPEED * quick() * dt, l) / l)); }      // something is in his way: he drags himself through it
}
/// Host, in Shiganshina: to the wall, up on it, through it, and to the homes. 0: for now he fights as he does everywhere.
static int town_(double t, float dt, int have, float far, float high, float to)
{
    V3 mid = breach_at(BREACH_SIDE), way = breach_out(BREACH_SIDE);
    float in_yaw = yaw_of(vmul(way, -1));
    if (plan == 0) { plan = outer ? 1 : 3; plan_at = t; stuck = 0; goal = pos; if (inner && vdot(vsub(pos, mid), way) > THROUGH + 15) { plan = 7; cracked = 1; } else if (inner) next_home(); }
    if (plan == 1) {
        goal = vadd(mid, vmul(way, HANDS_AT + reach(pos.y))); goal.y = pos.y;
        if (flat(goal, pos) > .5f) { drags(goal, .4f, 1.3f, dt); return 1; }
        yaw = towards(yaw, in_yaw, TURNS_BY * 2 * quick() * dt);
        if (fabsf(angle_to(yaw, in_yaw)) > 2) { flags |= TURNS; return 1; }
        plan = 2; plan_at = t; next_bash = t + 2.6; next_attack = t + 7; next_barrel = 0; flags |= HOLDS; soon = 1;
        say_voice(V_ROAR);
        announce("He rears up and grips the wall! Grab the barrels on the wall with the grip and throw them at him");
        return 1;
    }
    if (plan == 2) {
        outer_left = fmaxf(0, outer_left - dt);
        yaw = in_yaw + 5 * sinf((float)fmod(t, 1000) * 1.3f) * sinf((float)fmod(t, 1000) * .37f + 1);
        if (t < bash_at + BASH_LASTS) return 1;
        if (part01 <= 1 - OUTER_SHARE || outer_left <= 0) { had_enough(t, part01 <= 1 - OUTER_SHARE); return 1; }
        if (t > next_bash) { bash_at = t; bash_cue = 0; soon = 1; next_bash = t + (!rolls(3) ? BASH_LASTS + .1f : wait_(4, 7)); if (!rolls(4)) say_voice(V_GROWL); return 1; }
        if (t > next_attack && next_bash - t > 2) {
            int b = rolls(5) < 2 && t > next_roar ? ROAR : rolls(2) ? SWEEPR : SWEEPL;
            if (b == ROAR) { next_roar = t + wait_(13, 20); say_voice(V_ROAR); } else if (!rolls(3)) say_voice(V_GROWL);
            last_act = b; doit(b); next_attack = t + lasts[b] / rate(b) + wait_(4, 8) * pick(.7f, 1); next_bash = fmax(next_bash, t + lasts[b] / rate(b) + .3);
        }
        return 1;
    }
    if (plan == 7) {                                         // he roars, throws himself against the wall, it breaks, and he crawls through
        if (!cracked) {
            flags |= HOLDS;
            if (t < plan_at + 2.4) { yaw = towards(yaw, in_yaw, 10 * dt); return 1; }
            if (bash_at < plan_at) { bash_at = t; bash_cue = 0; soon = 1; return 1; }
            if (t < bash_at + BASH_HITS) return 1;
            cracked = 1; outer = 0; inner = 1; flags = (flags & ~(HOLDS | OUTER)) | INNER; plan_at = t; health = fminf(health, heal_most * most_);
            send_state(1);
            announce("The wall is broken! Kill him before he destroys every home in Shiganshina");
            for (int i = 1; i <= 4; i++) ruins_smash(vup(vsub(mid, vmul(way, 45)), 5), 14 * i, 8);
            return 1;
        }
        if (t < plan_at + 1.6) return 1;                     // his front comes down first
        goal = vadd(mid, vmul(way, THROUGH - 5)); goal.y = pos.y;
        if (vdot(vsub(pos, mid), way) > THROUGH) { drags(goal, 1, 1.25f, dt); return 1; }
        plan = 3; plan_at = t; stuck = 0; next_steam = t + 12; next_rise = t + wait_(14, 20); next_roof = t + 3; next_home();
        return 1;
    }
    if (have && t > next_steam && (climbs > 2.5f || since_steam > .06f)) { since_steam = climbs = 0; thin++; doit(STEAM); announce("Steam! Get off him!"); return 1; }      // his steam, as everywhere
    if (have && t > next_roll && climbs > 1.4f) { climbs = 0; next_roll = t + wait_(9, 14) * pick(1, 1.7f); doit(ROLL); say_voice(V_GROWL); return 1; }
    int hits_ = have && t > next_town_hit && t - plan_at < 45 && far < 108 && high < 34 && fabsf(to) < 70;      // on his way he still goes for those before him, but not all the time
    if (have && far < 200 && t > next_rise) { doit(RISE); say_voice(V_GROWL); announce("He pushes himself up. Hit his glowing front!"); return 1; }      // he still shows his front now and then
    if (plan == 3) {
        float d = flat(goal, pos);
        if (d > 48 && t - plan_at < 40) {
            if (hits_) { next_town_hit = t + wait_(11, 16); next_attack = 0; return 0; }
            travel(goal, d, 44, dt);
            return 1;
        }
        plan = 4; plan_at = t; razed = 0;
        return 1;
    }
    if (plan == 4) {
        if (razed) { if (!next_home()) return 0; plan = 3; plan_at = t; stuck = 0; return 1; }      // on to the next houses
        float want = yaw_of(vsub(goal, pos)), off = angle_to(yaw, want);
        if (fabsf(off) > 25 && t - plan_at < 6 && flat(goal, pos) > 8) { yaw = towards(yaw, want, TURNS_BY * 2 * quick() * dt); flags |= TURNS; return 1; }
        static const int with[] = { SWEEPL, SWEEPR, SLAML, SLAMR };
        int b = with[rolls(4)];
        razed = 1; last_act = b; doit(b); raze_at = t + 1.7 / HURRY; plan_at = t + lasts[b] / HURRY; if (!rolls(2)) say_voice(V_GROWL);
        return 1;
    }
    return 0;
}

/// Where the wall is that he hangs on: the place between his hands on its top, and its foot on the side of the town.
static void wall_at(V3 *top, V3 *foot, V3 *along)
{
    V3 to = ahead(syaw);
    float r = reach(shown.y);
    *top = vadd(shown, vmul(to, r)); top->y = WALL_TOP; *foot = vadd(shown, vmul(to, r + HANDS_AT + 24)); *along = ahead(syaw + 90);
}
/// He throws himself against the wall, and he comes down from it: what everyone sees, hears and feels.
static void at_wall(int have, V3 me)
{
    double t = now_s();
    V3 fw = ahead(syaw);
    if (lean > 30) fell = 1;
    else if (fell && lean < 4) {                             // all of him comes down from the wall
        fell = 0;
        V3 p = vadd(shown, vmul(fw, 55));
        p.y = shown.y + .5f;
        sfx("coloslam1", p, 1, 320, .7f); sfx("rumble", p, 1, 320, .7f);
        for (int i = -1; i <= 1; i++) { V3 q = vadd(p, vmul(ahead(syaw + 90), i * 36)); dust(q, 30, 12); debris(q, 8, 18); if (am_host) ruins_smash(vup(q, 3), 26, 8); }
        wave(p, 0, 110, 0);
    }
    if (!grips() || lean < 20) return;
    float u = (float)(t - bash_at);
    if (u < 0 || u > BASH_LASTS) return;
    V3 top, foot, along;
    wall_at(&top, &foot, &along);
    if (!(bash_cue & 1)) {
        bash_cue |= 1;
        sfx("coloswing", top, 1, 220, rnd(.7f, .85f));
        if (have && flat(me, foot) < 80 && me.y < WALL_TOP - 20 && t > told_rubble) { told_rubble = t + 5; tell("Rubble falls from the wall! Get away from under it"); sfx("rumble", me, .7f, 12, 1.2f); }
    }
    if (bash_cue & 2 || u < BASH_HITS) return;
    bash_cue |= 2;
    sfx(rolls(2) ? "coloslam2" : "coloslam1", top, 1, 320, rnd(.7f, .85f)); sfx("rumble", top, 1, 320, .8f);
    for (int i = -1; i <= 1; i++) { dust(vadd(top, vmul(along, i * 36)), 22, 8); dust(vadd(foot, vmul(along, i * 30)), 20, 6); }
    debris(vadd(top, vmul(fw, 6)), 12, 14);
    for (int i = quality_much(5); i > 0; i--) splits(vup(vadd(vadd(top, vmul(fw, 13)), vmul(along, rnd(-45, 45))), -rnd(2, 20)), vup(vmul(fw, rnd(3, 9)), 2), rnd(1, 2.4f));
    if (am_host) rain(vup(vadd(top, vmul(fw, 14)), -6), vadd(foot, vmul(along, rnd(-45, 45))), 26, raging() || mad() ? 9 : 6, 4.5f);      // rubble for everyone: it kills where it lands
    if (have && flat(me, top) < 75 && me.y > WALL_TOP - 12) {      // on the wall it throws you about
        buzz(0, .9f, .25f); buzz(1, .9f, .25f);
        if (t > shove_) { shove_ = t + .8; throw_back(me, vsub(top, vmul(fw, 12)), 4); }
        if (t > told_shake) { told_shake = t + 8; tell("He throws himself against the wall: it shakes!"); }
    }
}

static Barrel *barrel_of(int id) { for (int i = 0; i < barrels_n; i++) if (barrels[i].id == id) return &barrels[i]; return 0; }
static V3 flies(const Barrel *b, float u) { return vup(vadd(b->p, vmul(b->v, u)), -.5f * BARREL_FALLS * u * u); }
/// All barrels, for everyone: how many, then nine numbers each (which, state, place, way, and who holds it or for how long it has been flying).
static void tell_barrels(void)
{
    float f[1 + 9 * BARRELS];
    double t = now_s();
    f[0] = barrels_n;
    for (int i = 0; i < barrels_n; i++) {
        const Barrel *b = &barrels[i];
        float *o = f + 1 + 9 * i;
        o[0] = b->id; o[1] = b->state; o[2] = b->p.x; o[3] = b->p.y; o[4] = b->p.z; o[5] = b->v.x; o[6] = b->v.y; o[7] = b->v.z;
        o[8] = b->state == 1 ? b->who : b->state == 2 ? (float)(t - b->t0) : 0;
    }
    net_msg(1, 0, "rod", "iF", OP_BARRELS, f, 1 + 9 * barrels_n);
}
static void blast(int i, V3 p, int hit);
/// Host: a new barrel here, if there is none yet.
static int stands(V3 p, double t)
{
    float y;
    if (barrels_n >= BARRELS) return 0;
    for (int j = 0; j < barrels_n; j++) if (flat(barrels[j].home, p) < 4) return 0;
    if (ground(vup(p, 12), 110, p.y, &y)) p.y = y;
    Barrel *b = &barrels[barrels_n++];
    memset(b, 0, sizeof *b);
    b->id = ++barrel_seq; b->p = b->home = b->last = p; b->t0 = t; b->sent = -100; barrels_new = 1;
    return 1;
}
/// Host: new barrels on the wall, those that are held too long, and where the flying ones go off.
static void barrels_lead(double t)
{
    int stand = 0;
    for (int i = 0; i < barrels_n; i++) if (barrels[i].state == 0) stand++;
    if (outer && phase == BATTLE && plan > 0 && plan < 7 && t > next_barrel) {
        int many = 0;
        for (int i = 0; i < people_n; i++) { V3 h; if (head_of(people[i].actor, &h)) many++; }
        float each = BARREL_EVERY / (many > 1 ? many : 1);
        next_barrel = t + (stand < 2 ? fminf(2.5f, each) : fmaxf(1, each));
        for (int i = 0, k = rolls(8); i < 8; i++, k = (k + 1) % 8) if (stands(breach_top(BREACH_SIDE, barrel_at[k]), t)) break;
    }
    if (inner && phase == BATTLE && plan != 7 && t > next_roof) {      // in the town they lie on roofs, not far from him
        next_roof = t + (stand < 1 ? 4 : ROOF_EVERY);
        for (int i = barrels_n - 1; i >= 0; i--) if (barrels[i].state == 0 && flat(barrels[i].home, pos) > ROOF_FAR) { barrel_gone(i); barrels_new = 1; stand--; }
        Ruin on;
        if (stand < ROOF_MOST && ruins_near(vadd(pos, vmul(ahead(rnd(0, 360)), rnd(85, 130))), 50, R_HOUSE, 6, &on) && flat(on.at, pos) > 70) stands((V3){ on.at.x, on.at.y + on.half.y, on.at.z }, t);
    }
    if (inner && t > next_lost) {                            // the house under it has fallen: it goes off down there
        next_lost = t + 1;
        for (int i = barrels_n - 1; i >= 0; i--) {
            V3 p = barrels[i].home;
            float y;
            if (barrels[i].state == 0 && ground(vup(p, 3), 90, p.y, &y) && p.y - y > 3) { p.y = y + 1; blast(i, p, 0); }
        }
    }
    for (int i = barrels_n - 1; i >= 0; i--) {
        Barrel *b = &barrels[i];
        V3 h;
        if (b->state == 1 && (t - b->t0 > HELD_MOST || (b->who != my_actor && !head_of(b->who, &h)))) { b->state = 0; b->who = 0; b->p = b->home; b->t0 = t; barrels_new = 1; }      // back where it stood
        if (b->state != 2) continue;
        float u = (float)(t - b->t0);
        V3 p = flies(b, u), was = b->last;
        b->last = p;
        int hit = 0, ends = u > FLIES_MOST || p.y < pos.y - 40;
        if (u > .15f && playing >= 0 && phase == BATTLE) for (int c = 0; c < caps_n && !hit; c++) if (from_cap(c, was, p, 0) < BARREL_BIG * .5f) hit = 1;
        if (!hit && !ends && u > .3f) {                      // not the edge of the wall it is thrown from
            V3 way = vsub(p, was);
            float l = vlen(way), d = l > 1e-4f ? clear_way(was, vmul(way, 1 / l), l) : l;
            if (d < l) { ends = 1; p = vadd(was, vmul(way, d / l)); }
        }
        if (!hit && ends && (outer || inner) && playing >= 0 && phase == BATTLE) for (int c = 0; c < caps_n && !hit; c++) if (from_cap(c, p, p, 0) < BARREL_NEAR) hit = 1;
        if (hit || ends) blast(i, p, hit);
    }
    if (barrels_new || (t > next_barrels && (barrels_n > 0 || town))) { barrels_new = 0; next_barrels = t + 3; tell_barrels(); }
}
static void barrels_heard(const float *f, int count)
{
    double t = now_s();
    int n = isfinite(f[0]) ? (int)f[0] : -1;
    if (n < 0 || n > BARRELS || count < 1 + 9 * n) return;
    for (int i = 0; i < 1 + 9 * n; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e7f) return;
    for (int i = 0; i < barrels_n; i++) barrels[i].seen = 0;
    for (int i = 0; i < n; i++) {
        const float *o = f + 1 + 9 * i;
        int id = (int)o[0], st = (int)o[1];
        if (st < 0 || st > 2) continue;
        V3 p = { o[2], o[3], o[4] }, v = { o[5], o[6], o[7] };
        Barrel *b = barrel_of(id);
        if (!b) { if (barrels_n >= BARRELS) continue; b = &barrels[barrels_n++]; memset(b, 0, sizeof *b); b->id = id; b->home = b->last = p; b->t0 = t; b->sent = -100; }
        b->seen = 1;
        if (st == 1 && (int)o[8] == my_actor && t < b->sent + 1.5) continue;      // I have just thrown it: the host knows in a moment
        if (st == 2) { double t0 = t - fmaxf(0, o[8]); if (b->state != 2 || fabs(t0 - b->t0) > .6) b->t0 = t0; }
        else { if (b->state != st) b->t0 = t; b->who = st == 1 ? (int)o[8] : 0; }
        b->p = p; b->v = v; b->state = st;
    }
    for (int i = barrels_n - 1; i >= 0; i--) if (!barrels[i].seen) barrel_gone(i);
}
/// Host: this player takes a barrel that stands there.
static void grab(int id, int actor)
{
    Barrel *b = barrel_of(id);
    V3 head;
    if (!b || b->state != 0 || phase != BATTLE) return;
    for (int i = 0; i < barrels_n; i++) if (barrels[i].state == 1 && barrels[i].who == actor) return;      // one at a time
    if (actor != my_actor && (!head_of(actor, &head) || vdist(head, b->p) > 12)) return;
    b->state = 1; b->who = actor; b->t0 = now_s(); barrels_new = 1;
}
/// Host: he lets it go. Slowly: it stands where it stood. Fast: it flies.
static void toss(int id, int actor, V3 from, V3 way)
{
    Barrel *b = barrel_of(id);
    V3 head;
    if (!b || b->state != 1 || b->who != actor) return;
    if (actor != my_actor && head_of(actor, &head) && vdist(head, from) > 15) from = head;
    float l = vlen(way);
    if (l > THROW_MOST) { way = vmul(way, THROW_MOST / l); l = THROW_MOST; }
    if (l < THROW_LEAST) { b->state = 0; b->who = 0; b->p = b->home; b->v = (V3){ 0, 0, 0 }; }
    else { b->state = 2; b->p = b->last = from; b->v = way; }
    b->t0 = now_s(); barrels_new = 1;
}
/// What everyone sees of it. Who is close is thrown away, who is very close dies.
static void bang(V3 p, int hit)
{
    V3 me;
    sfx("blast", p, 1, 170, .8f);
    glow(p, .5f, 14, 36, 0xFFC870FFu);
    int n = quality_much(10);
    for (int i = 0; i < n; i++) { V3 d = vunit(rball()); air_flame(vadd(p, vmul(d, 2)), vup(vmul(d, 13), 5), 6, .9f); if (i % 2 == 0) air_smoke(vadd(p, vmul(d, 3)), vup(vmul(d, 9), 4), 11, 2.2f, DARK_); }
    debris(p, 8, 15);
    if (hit) { cloud(8); sfx("flame", p, 1, 200, .7f); }
    if (!my_head(&me, 0) || inside()) return;
    float far = vdist(me, p);
    if (far < BARREL_KILLS) got_me();
    else if (far < BARREL_THROWS) { throw_back(me, p, 22 + (8 - 22) * far / BARREL_THROWS); buzz(0, 1, .3f); buzz(1, 1, .3f); }
}
/// Host: it goes off. On him: he is weak for a while, and longer with every one.
static void blast(int i, V3 p, int hit)
{
    int id = barrels[i].id, who = barrels[i].who;
    double t = now_s();
    barrel_gone(i); barrels_new = 1;
    net_msg(1, 0, "rod", "iivi", OP_BANG, id, p, hit ? 1 : 0); bang(p, hit);
    if (!hit || phase != BATTLE) return;
    weak_until = fmin(fmax(weak_until, t) + WEAK_FOR, t + WEAK_MOST); soon = 1; last_hurt = t; if (who > 0) { angry_at = who; angry_until = t + 5; }
    say_voice(V_HURT);
    if (loses(barrel_hurts() * (inner ? INNER_BARREL : 1))) return;
    if (inner) announce("A barrel hits him! He is weak: for a moment you do more damage");
    else if (t > told_barrel) { told_barrel = t + 20; announce("A barrel hits him! %d%% left: at %.0f%% he has had enough", (int)ceilf(100 * part01), 100 * (1 - OUTER_SHARE)); }
}
/// I take this barrel into this hand: the host says whether I got it.
static void take(int id, int hand)
{
    Barrel *b = barrel_of(id);
    if (!b || b->state != 0) return;
    b->hand = hand;
    if (am_host) grab(id, my_actor); else net_msg(1, 0, "rod", "ii", OP_GRAB, id);
}
/// I let my barrel go, from here and this fast.
static void throw_(int id, V3 from, V3 way)
{
    Barrel *b = barrel_of(id);
    if (!b || b->state != 1 || b->who != my_actor) return;
    if (am_host) { toss(id, my_actor, from, way); return; }
    net_msg(1, 0, "rod", "iivv", OP_TOSS, id, from, way);
    b->sent = b->t0 = now_s();                               // what the host will say in a moment
    if (vlen(way) < THROW_LEAST) { b->state = 0; b->p = b->home; b->v = (V3){ 0, 0, 0 }; } else { b->state = 2; b->p = b->last = from; b->v = way; }
}
/// My hands: the grip takes a barrel that stands there, letting go throws it.
static void hands(float dt)
{
    static int was_down[2];
    static const int grip[2] = { GRIP_L, GRIP_R };
    int can = phase == BATTLE && !dead_or_grabbed() && !menu_open();
    double t = now_s();
    for (int k = 0; k < 2; k++) {
        V3 p;
        Q4 q;
        if (!hand_at(k, &p, &q)) continue;
        if (dt > .001f) hand_goes[k] = vadd(hand_goes[k], vmul(vsub(vmul(vsub(p, hand_was[k]), 1 / dt), hand_goes[k]), .4f));
        hand_was[k] = p;
        int down_ = game_button(grip[k]) != 0, press = down_ && !was_down[k], mine = -1, near = -1;
        float best = GRAB_AT;
        was_down[k] = down_;
        for (int i = 0; i < barrels_n; i++) {
            const Barrel *b = &barrels[i];
            if (b->state == 1 && b->who == my_actor && b->hand == k) mine = i;
            if (b->state != 0) continue;
            float off = vdist(p, vup(b->p, BARREL_BIG * .5f));
            if (off < best) { best = off; near = i; }
            if (off < 3.5f && t > told_grab) { told_grab = t + 25; tell("A barrel! Hold the grip to take it, let go to throw it at him"); }
        }
        if (mine >= 0) {
            if (can && down_) continue;
            V3 way = vmul(hand_goes[k], THROW_BY);
            float l = vlen(way);
            if (l > THROW_MOST) { way = vmul(way, THROW_MOST / l); l = THROW_MOST; }
            throw_(barrels[mine].id, p, way);
            if (l >= THROW_LEAST) { sfx("launch", p, .8f, 20, .9f); buzz(k, .8f, .12f); }
            continue;
        }
        if (!can || near < 0 || !press) continue;
        take(barrels[near].id, k);
        buzz(k, .6f, .1f);
    }
}
/// Where every barrel is on my screen.
static void barrels_shown(void)
{
    double t = now_s();
    for (int i = barrels_n - 1; i >= 0; i--) {
        Barrel *b = &barrels[i];
        if (b->state == 2 && !am_host && t - b->t0 > FLIES_MOST + 3) { barrel_gone(i); continue; }      // the host's word never came
        void *go = il2_held(b->go);
        if (!il2_alive(go)) { il2_drop(b->go); go = simple_thing(M_PROPBARREL); b->go = go ? il2_hold(go) : 0; if (!go) continue; }
        V3 p = b->p, h;
        Q4 turn = qturn(0, b->id * 50, 0), q;
        float size = BARREL_BIG;
        if (b->state == 1) {
            size = BARREL_BIG * .55f;
            if (b->who == my_actor && hand_at(b->hand, &h, &q)) { V3 fw = qrot(q, (V3){ 0, 0, 1 }); p = vup(vadd(h, vmul(fw, .55f)), -.3f); turn = qturn(0, yaw_of(fw), 0); }
            else if (head_of(b->who, &h)) p = vup(h, -.7f);
        } else if (b->state == 2) {
            p = flies(b, fmaxf(0, (float)(t - b->t0))); turn = qturn((float)fmod(t * 400, 360), b->id * 50, 0);
            if (t > b->next) { b->next = t + .06; air_smoke(p, (V3){ 0, 1, 0 }, 2.2f, .9f, DARK_); }
        } else if (t > b->next) { b->next = t + rnd(.3f, .7f); beast_bit(M_BSPARK, vup(p, BARREL_BIG * 1.1f), vup(rball(), 2), .6f, .35f, .02f, 0); }      // its fuse glows: you see where they stand
        void *tr = go_transform(go);
        game_place(tr, p, turn);
        game_scale(tr, (V3){ size, size, size });
    }
}

// ---- messages ----

int rod_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (!il2_text_is(d[0], "rod")) return 0;
    if (!IS(1, "Int32") || n < 3) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == OP_STATE) {
        if (!host || am_host || t < quiet || kit_going(&passage) || !IS(2, "Single[]") || il2_count(d[2]) < NUMBERS || !ok) return 1;
        float f[NUMBERS + STATE_MORE] = { 0 };
        int got = il2_count(d[2]) >= NUMBERS + STATE_MORE ? NUMBERS + STATE_MORE : il2_count(d[2]) >= NUMBERS + STATE_OLD ? NUMBERS + STATE_OLD : NUMBERS;
        memcpy(f, il2_items(d[2]), got * sizeof *f);
        for (int i = 0; i < NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int k = (int)f[0], p = (int)f[1], a = (int)f[6];
        if (k || p <= OFF || p > ENDED || a < -1 || a >= ACTS || (p == ENDED && !phase)) return 1;
        if (phase && k != kind) clear();
        int dies = p == ENDED && phase != ENDED;
        kind = k;
        if (!unpack()) return 1;
        if (!phase) { clear(); shown = (V3){ f[2], f[3], f[4] }; syaw = fmodf(f[5], 360); }
        pos = (V3){ f[2], f[3], f[4] }; yaw = fmodf(f[5], 360);
        double at = t - fmaxf(0, f[7]);
        if (a != act || (a >= 0 && fabs(at - act_at) > .5)) { if (a != act || at > act_at + 1) cues = 0; act = a; act_at = at; }
        part01 = clamp01(f[8]); flags = (int)f[9]; target = (int)f[10]; hunting = target >= 0;
        worn = f[11]; thin = (int)f[12]; blasts = (int)f[13]; phase_at = t - f[14]; most_ = fmaxf(1, f[15]);
        phase = p; heard = t; leads = 0;
        if (got > NUMBERS && isfinite(f[16]) && isfinite(f[17]) && isfinite(f[18]) && isfinite(f[19])) {
            if (got > NUMBERS + STATE_OLD && isfinite(f[21]) && isfinite(f[22]) && isfinite(f[23])) { heal_most = clamp01(f[21]); outer_left = clampf(f[22], 0, 600); raze_clock = clampf(f[23], 0, 1e5f); }
            weak_until = t + clampf(f[16], 0, 60); homes_left = (int)f[17]; homes_all = (int)f[18];
            if (f[19] >= 0) { double began = t - f[19]; if (fabs(began - bash_at) > .5) { bash_at = began; bash_cue = 0; } }
        } else homes_all = 0;                                // an older host: no wall, no barrels
        if (dies) won();
    } else if (op == OP_HIT) {
        if (am_host && IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && net_few(from, NET_HITS, 6, .3)) damage(UNBOX(d[2], int32_t), UNBOX(d[3], float), from);
    } else if (op == OP_GONE) { if (host && !am_host && phase) escapes(IS(2, "Int32") && UNBOX(d[2], int32_t) == 1); }
    else if (op == OP_VOICE) { if (IS(2, "Int32") && phase) { int v = UNBOX(d[2], int32_t); if (v >= 0 && v < VOICES && (v == V_KILL || host)) speaks(v); } }
    else if (op == OP_RAIN) {
        static double rain_at;
        if (host && !am_host && phase == BATTLE && IS(2, "Int32") && IS(3, "Vector3") && IS(4, "Vector3") && IS(5, "Single") && IS(6, "Int32") && IS(7, "Single") && t > rain_at) {
            V3 a = UNBOX(d[3], V3), b = UNBOX(d[4], V3);
            float wide = UNBOX(d[5], float), big = UNBOX(d[7], float);
            int many = UNBOX(d[6], int32_t);
            if (isfinite(a.x + a.y + a.z + b.x + b.y + b.z) && vlen(a) < 1e4f && vlen(b) < 1e4f && wide > 0 && wide < 200 && big > 0 && big < 20) { rain_at = t + .25; rains(UNBOX(d[2], int32_t), a, b, wide, many < 1 ? 1 : many > 16 ? 16 : many, big); }
        }
    } else if (op == OP_BARRELS) {
        if (host && !am_host && phase && IS(2, "Single[]") && il2_count(d[2]) >= 1) barrels_heard((const float *)il2_items(d[2]), il2_count(d[2]));
    } else if (op == OP_GRAB) {
        if (am_host && phase == BATTLE && IS(2, "Int32") && net_few(from, NET_HITS + 1, 4, .3)) grab(UNBOX(d[2], int32_t), from);
    } else if (op == OP_TOSS) {
        if (am_host && phase == BATTLE && IS(2, "Int32") && IS(3, "Vector3") && IS(4, "Vector3") && net_few(from, NET_HITS + 2, 4, .3)) {
            V3 a = UNBOX(d[3], V3), w = UNBOX(d[4], V3);
            if (vfine(a) && vlen(a) < 1e4f && vfine(w) && vlen(w) < 1e3f) toss(UNBOX(d[2], int32_t), from, a, w);
        }
    } else if (op == OP_BANG) {
        if (host && !am_host && phase && IS(2, "Int32") && IS(3, "Vector3") && IS(4, "Int32")) {
            V3 a = UNBOX(d[3], V3);
            if (vfine(a) && vlen(a) < 1e4f) { int id = UNBOX(d[2], int32_t); for (int i = 0; i < barrels_n; i++) if (barrels[i].id == id) { barrel_gone(i); break; } bang(a, UNBOX(d[4], int32_t) != 0); }
        }
    }
    return 1;
}

// ---- what everyone sees and hears ----

static void speaks(int what) { kit_say(SAYS, what, playing >= 0 ? key_at(HEAD) : vup(shown, 32), what == V_ROAR ? 320 : 150); }
static void dust(V3 p, float wide, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(vadd(p, vmul(ahead(i * 360.f / n), wide * .3f)), .5f), vup(vmul(ahead(i * 360.f / n), wide), 1), 1.4f, 2, wide * .4f, 0); }
static void debris(V3 p, int n, float how) { for (n = quality_much(n); n > 0; n--) beast_bit(M_BROCK, vup(vadd(p, vmul(rball(), 3)), 1), vup(vmul(rball(), how), how), 2.2f, rnd(.3f, 1.2f), .05f, 1); }
static int cue(int n, double when) { double t = act_time(); if (t < when || cues >> n & 1) return 0; cues |= 1 << n; return t < when + 1; }
static void won(void) { phase_at = now_s(); sfx("death", shown, 1, 200, .8f); extra_boss_nape(nape(), shown.y); pr_won_boss("rod", "Rod Reiss Titan"); }
static V3 body(float up) { return vlerp(key_at(HIPS), key_at(NECK), up); }
#define WHITE_ 0xEEECE8D8u
#define WARM_ 0xF2D2B4CAu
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
        if (p < 0) { V3 hip = { 0, HIP_HIGH, -HIP_BACK }; w_[i].at = vadd(shown, qrot(r, vadd(hip, qrot(tilt_q, vsub(hip_now, hip))))); w_[i].q = qmul(r, qmul(tilt_q, q_now[i])); }      // all of him turns about his hips
        else { w_[i].at = vadd(w_[p].at, qrot(w_[p].q, rest[i].at)); w_[i].q = qmul(w_[p].q, q_now[i]); }
        if (tilt > .5f && (i == key[LUPLEG] || i == key[RUPLEG])) w_[i].q = qmul(qmul(r, qmul((Q4){ -tilt_q.x, -tilt_q.y, -tilt_q.z, tilt_q.w }, (Q4){ -r.x, -r.y, -r.z, r.w })), w_[i].q);      // his legs stay on the ground
    }
}
/// Which move he makes now, and where in it (-1 = by its own clock).
static int now_move(float *at)
{
    *at = -1;
    if (act == UP) return UP;                                // goes round while he holds himself up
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
    move_time = at >= 0 ? fminf(at, ends) : move_time + dt * (m == WALK ? quick() * PACE : 1);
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
    float box[6] = { 0, 0, 0, 165, 165, 165 };                  // around his hips, however he moves
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}

static void *texture_of(int i)
{
    const unsigned char *p = rodtex_bin;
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
        float shine = .4f;
        void *a[] = { il2_str("_Glossiness"), &shine };
        if (m_float) il2_call(m_float, m, a);
        if (i < 2 && quality() > 1 && m_key && m_tex2) {
            void *b = il2_held(bump_tex[i]);
            if (!il2_alive(b) && (b = texture_of(3 + i))) { il2_drop(bump_tex[i]); bump_tex[i] = il2_hold(b); }
            void *c[] = { il2_str("_BumpMap"), b }, *d[] = { il2_str("_NORMALMAP") };
            if (il2_alive(b)) { il2_call(m_tex2, m, c); il2_call(m_key, m, d); }
        }
        static void *m_col;
        if (!m_col) m_col = il2_method(il2_class("UnityEngine", "Material"), "SetColor", 2, "String,Color");
        if (i > 0 && m_col && m_key && m_tex2) {              // it glows by itself
            float g1[4] = { .75f, .62f, .5f, 1 }, g2[4] = { .3f, .22f, .18f, 1 };
            void *c[] = { il2_str("_EmissionMap"), il2_held(look_tex[i]) }, *e[] = { il2_str("_EmissionColor"), i == 1 ? g1 : g2 }, *d[] = { il2_str("_EMISSION") };
            il2_call(m_tex2, m, c); il2_call(m_col, m, e); il2_call(m_key, m, d);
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
    void *go = thing("DoggoLeveling_RodTitan", 0, shown, 0, 0), *tr = go_transform(go);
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
    say("the Rod Reiss Titan is built: %d bones, %d corners", used_n, verts_n);
    return 1;
}
/// Before he bursts he swells, faster and faster.
static float swells(void) { if (act != KILLED || phase != ENDED || kit_going(&passage)) return 1; float t = act_time(), k = clamp01((t - 1.6f) / (BURST_AT - 1.6f)); return 1 + .13f * k * k + .012f * k * sinf(t * 26); }
static void draw(void)
{
    void *tr = go_transform(il2_held(root));
    if (!tr) return;
    float big = burst ? .001f : kit_size(&passage, -1, GONE_AT) * swells(), was_big = drawn_big;
    V3 foot = shown;
    drawn_big = big;
    game_place(tr, foot, qturn(0, syaw, 0));
    if (big != was_big) game_scale(tr, (V3){ big, big, big });
#define DRAWN(p) (big == 1 ? (p) : vadd(foot, vmul(vsub(p, shown), big)))
    for (int i = 0; i < caps_n; i++) { void *j = il2_held(joint[i]); if (il2_alive(j)) game_place(j, DRAWN(w_[caps[i].bone].at), w_[caps[i].bone].q); }
    for (int i = 0; i < used_n; i++) { void *b = il2_held(bone_go[i]); if (il2_alive(b)) game_place(b, DRAWN(w_[used[i]].at), w_[used[i]].q); }
#undef DRAWN
}

// ---- me ----

static void got_me_(int dead)
{
    if (dead_or_grabbed() || inside() || now_s() < safe_until || !(rod_here() || dead)) return;
    safe_until = now_s() + 8; hot = 0;
    if (!dead) say_voice(V_KILL);
    kit_kills("The Rod Reiss Titan got you", B_ROD);
}
static void got_me(void) { got_me_(0); }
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
/// The hot air round him. Before his face and under him it kills, on his back it is only warm.
static void heat(V3 me, float dt)
{
    V3 on = axis(me), h = key_at(HEAD), fw = ahead(syaw);
    double now = now_s();
    int above = me.y > on.y + 5 && vdot(vsub(me, h), fw) < 3, near = !down() && (vdist(me, on) < HOT_AT || vdist(me, vadd(h, vmul(fw, 5))) < FACE_HOT);
    if (near && above) burnt = burnt > WARM ? fmaxf(WARM, burnt - dt * .4f) : fminf(WARM, burnt + dt / 14);
    else if (near) burnt += dt / ((shows() ? BURNS_UP : BURNS) * pick(.8f, 1.2f));
    else burnt = fmaxf(0, burnt - dt * .55f);
    if (burnt < .2f || !near) return;
    if (now > warned) { warned = now + (above ? 9 : 1.6); tell("%s", above ? "It is hot up here, but you can stay" : "The air burns! Get away from his face and his belly"); if (!above) sfx("flame", me, 1, 12, .8f); }
    if (above) return;
    buzz(0, .25f + .6f * burnt, .05f); buzz(1, .25f + .6f * burnt, .05f);
    if (now > next_fire) { next_fire = now + .2; air_flame(vadd(me, vmul(vunit(rball()), 2.2f)), (V3){ 0, 2.5f, 0 }, .5f + burnt, .5f); }
    if (burnt >= 1) { burnt = 0; got_me(); }
}
static void catches(V3 me, float dt)
{
    V3 feet = vup(me, -1.4f);
    float t = act_time(), up = me.y - shown.y, beside = to_axis_flat(me);
    double now = now_s();
    if (phase == ENDED) {                                    // he bursts
        if (act != KILLED || t < BURST_AT || t > BURST_AT + .4f || kit_going(&passage)) return;
        float d = to_axis(me);
        if (d < BURST_KILLS) got_me_(1); else if (d < BURST_THROWS && now > flung_) { flung_ = now + 2; safe_until = fmax(safe_until, now + 1.5); kit_fling(me, shown, knocks() * mixf(80, 20, (d - BURST_KILLS) / (BURST_THROWS - BURST_KILLS))); tell("The explosion throws you away!"); }
        return;
    }
    if (phase == COMING) {
        if (act == ARISE && t < .6f) { if (beside < 30 && up < 60) got_me(); else if (beside < 150 && !is_outer() && now > flung_) { flung_ = now + 2; safe_until = fmax(safe_until, now + 1.5); kit_fling(me, shown, knocks() * mixf(60, 14, (beside - 30) / 120)); } }
        return;
    }
    if (phase != BATTLE) return;
    if (steams() && to_axis(me) < STEAM_WIDE) {              // his steam: off him, and who stays in it burns
        hot += dt;
        if (now > shove_) { shove_ = now + .45; throw_back(me, axis(me), 32); if (hot < .6f) tell("Hot steam! Get away from him"); }
        buzz(0, .5f, .05f); buzz(1, .5f, .05f);
        if (hot > HOT_FOR) { got_me(); return; }
    } else hot = fmaxf(0, hot - dt * .7f);
    heat(me, dt);
    if (!rod_here() || dead_or_grabbed()) return;
    if (act < 0) {                                           // under his hands and under his belly while he crawls
        if (playing != WALK && playing != TURN) return;
        if (up < 12 && (from_part(LHAND, me, feet) < .2f || from_part(RHAND, me, feet) < .2f)) { got_me(); return; }
        if (playing == WALK && up < 7 && beside < 15) got_me();
        return;
    }
    if (act == ROLL && t > 1.1f && t < 3.1f && now > shove_ && to_axis(me) < 32 && me.y > axis(me).y + 6) { shove_ = now + 1.2; kit_fling(me, axis(me), 36); tell("He shakes you off!"); }
    if (act == ROAR && t > 1.25f && t < 2.8f && now > shove_) {      // his breath: a hot storm before him
        V3 to = vsub(me, key_at(HEAD));
        float d = vlen(to);
        to.y = 0;
        if (d < 95 && vdot(vunit(to), ahead(syaw)) > .788f) { shove_ = now + .5; throw_back(me, key_at(HEAD), mixf(38, 12, d / 95)); }
    }
    if (act == FALLS && t > FALLS_AT - .12f && t < FALLS_AT + .35f) {       // all of him comes down
        if (beside < BENEATH && up < 26 && me.y < axis(me).y + 9) { got_me(); return; }
        if (beside < FALL_THROWS && up < 22 && beside >= BENEATH && now > flung_) { flung_ = now + 2; shove_ = now + 1; kit_fling(me, axis(me), knocks() * mixf(58, 16, (beside - BENEATH) / (FALL_THROWS - BENEATH))); }
    }
    EACH_BLOW {
        if (t < blows[i].from || t > blows[i].to + .3f) continue;
        if (t < blows[i].to && from_part(blows[i].with - 2, me, feet) < 1) { got_me(); return; }      // from the elbow down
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
/// This part of him can be hurt just now. 2 his nape, 5 his open front.
static int counts(int limb) { return limb == 2 ? nape_open() : limb == 5 && shows(); }
static const char *where_(void) { return steams() ? "The steam is too hot" : is_outer() ? "Blades do next to nothing here. Throw the barrels on the wall at him!" : down() ? "Only his nape counts now" : shows() ? "Only his nape and what glows on his front count" : "Only his nape counts"; }
static void hurt(int limb, float amount, V3 at)
{
    kit_cut(at, amount);
    if (limb == 2) { kit_struck(&life, syaw, shown, at, 5); tell("His nape! %.0f", amount * takes(2)); buzz(0, 1, .2f); buzz(1, 1, .2f); }
    else tell("His open front! %.0f", amount * takes(5));
    if (am_host) damage(limb, amount, my_actor); else net_msg(1, 0, "rod", "iifv", OP_HIT, limb, (double)amount, at);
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
        if (!blade_in(CUT_ROD, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, WEAR_WEAK);
        hurt(limb, force, at);
    }
}
/// A thunder spear went off here: only close to his nape, or at his open front, it does something.
void rod_speared(V3 p, int amount)
{
    if (!(rod_here() && phase == BATTLE) || playing < 0) return;
    if (vdist(p, nape()) <= NAPE_WIDE + 3) { if (counts(2)) hurt(2, amount, p); else past_(p); return; }
    if (!counts(5)) return;
    for (int c = 0; c < caps_n; c++) if (caps[c].limb == 5 && from_cap(c, p, p, 0) < 5) { hurt(5, amount, p); return; }
}
float rod_bone(V3 p, int *bone)
{
    float best = 1e9f;
    for (int i = 0; i < bones; i++) { float d = vdist(p, w_[i].at); if (d < best) { best = d; *bone = i; } }
    return best;
}
int rod_bone_at(int b, V3 *at, Q4 *turn) { if (b < 0 || b >= bones) return 0; *at = w_[b].at; *turn = w_[b].q; return 1; }

void rod_thrown(V3 p, float reach, int amount)
{
    float away;
    V3 at;
    int past;
    if (!(phase == BATTLE) || now_s() < next_thrown) return;
    int limb = hits(p, p, fminf(reach, 6.f), &at, &past);
    if (limb < 0) { if (!past) closest(p, p, &away, &at); if (past || away <= reach) { next_thrown = now_s() + .4; past_(at); } return; }
    next_thrown = now_s() + .4;
    hurt(limb, amount, at);
}
int rod_touches(V3 p) { float away; V3 at; if (!rod_here()) return 0; closest(p, p, &away, &at); return away < .5f; }
/// The middle of his open front.
static V3 glows(void)
{
    V3 p = { 0, 0, 0 };
    int n = 0;
    for (int c = 0; c < caps_n; c++) if (caps[c].limb == 5) { p = vadd(p, bone_point(caps[c].bone, vlerp(caps[c].a, caps[c].b, .5f))); n++; }
    return n ? vmul(p, 1.f / n) : body(.7f);
}
int rod_aim(V3 from, V3 dir, float far, V3 *out)
{
    static const signed char spots[] = { NECK, LFORE, RFORE, -1 };
    float least = .8f;
    int found = 0;
    if (phase != BATTLE || playing < 0) return 0;
    for (int i = 0; i < (shows() ? 4 : 3); i++) {
        V3 p = !i ? nape() : i == 3 ? glows() : key_at(spots[i]), w = vsub(p, from);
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
static void splits_(V3 at, V3 way, float wide, int burns)
{
    int i = stones_n < STONES - 9 ? stone_new(1 + rolls(4), at, wide) : -1;
    if (i < 0) return;
    stones[i].way = way; stones[i].spin = vmul(rball(), 360); stones[i].lasts = rnd(2.2f, 3.4f); stones[i].piece = 1; stones[i].burns = burns;
}
static void splits(V3 at, V3 way, float wide) { splits_(at, way, wide, 0); }
/// What a hand throws up, and where it comes down again: the same on every screen.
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
    net_msg(1, 0, "rod", "iivvfif", OP_RAIN, seed, from, around, (double)wide, many, (double)big);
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
            if (stones[i].burns && now > stones[i].next && t < 1.8f) { stones[i].next = now + .13; air_flame(q, vmul(stones[i].way, .15f), wide * .55f, .5f); }
            if (tr) game_place(tr, vup(q, -fmaxf(0, (t - l + .5f) * 2 * wide)), stones[i].q);
            continue;
        }
        V3 to = stones[i].to, p = vup(vadd(stones[i].from, vmul(stones[i].way, u)), -7 * u * u), v = vup(stones[i].way, -14 * u), tail = vsub(p, vmul(vunit(v), wide * .4f));
        if (tr) game_place(tr, p, stones[i].q);
        if (have && t < l && to_line(p, me, vup(me, -1.4f)) < wide * .45f + .8f) { got_me(); if (!phase || i >= stones_n) return; }
        if (now > stones[i].next) {                          // hot smoke behind it, and embers
            stones[i].next = now + .06 / fmaxf(.3f, quality_much(10) / 10.f);
            air_smoke(tail, vmul(v, .12f), wide * 1.1f, 1.3f, ASH_);
            air_flame(vadd(tail, vmul(rball(), wide * .25f)), vmul(v, .45f), wide * .4f, .4f);
        }
        if (t < l) continue;
        stone_gone(i);
        if (have) { float d = vdist(me, to); if (d < wide * .6f + 2) got_me(); else if (d < wide + 9) throw_back(me, to, 16); }
        for (int k = quality_much(wide > 7 ? 7 : 4); k > 0; k--) splits(vup(vadd(to, vmul(rball(), wide * .3f)), 1.5f), vup(vadd((V3){ v.x * .25f, 0, v.z * .25f }, vmul(rball(), 11)), rnd(8, 15)), wide * rnd(.16f, .4f));
        dust(to, wide * 2.2f, 7); ape_torn(to, wide * .16f);
        for (int k = 0; k < 3; k++) air_flame(vadd(to, vmul(rball(), wide * .4f)), (V3){ 0, 3, 0 }, wide * .5f, .9f);
        sfx(i % 2 ? "coloslam2" : "crash", to, 1, 90, rnd(.75f, 1.05f));
        if (am_host) ruins_smash(to, 8, 4);
    }
}

void rod_files(void) { if (!ok) rod_init(); }     // Doggo Bosses came while the game runs
void rod_init(void)
{
    if (!files()) return;
    ok = unpack();
    if (!ok) { say("the Rod Reiss Titan's packs are broken"); return; }
    if (!(ok = skin_init())) say("the Rod Reiss Titan: this game has no skin on bones");
}

// ---- every frame ----

/// For the host: every house around him.
/// The wall, on this headset: whole while he is outside, open from then on, also for who comes later. And he looks as he feels.
static void broke(void)
{
    double t = now_s();
    if (is_outer()) { breach_ready(); if (grips()) seen_hold = 1; }
    if (!is_inner()) return;
    if (!tinted) { int all = 1; for (int i = 0; i < PARTS; i++) { void *m = il2_held(look_mat[i]); if (il2_alive(m)) material_tint(m, 1, .72f, .62f, 1); else all = 0; } tinted = all; }      // his skin is red and burnt
    if (!breach_is(BREACH_SIDE)) {
        breach_open(BREACH_SIDE, seen_hold);
        if (seen_hold) { boom(vup(breach_at(BREACH_SIDE), 10), 1.5f); wave(vsub(breach_at(BREACH_SIDE), vmul(breach_out(BREACH_SIDE), 30)), 0, 150, 0); buzz(0, 1, .6f); buzz(1, 1, .6f); }
    }
    if (phase != BATTLE || t < next_burn) return;
    next_burn = t + .18;                                     // open wounds that glow and smoke
    const Cap *c = &caps[rolls(caps_n)];
    V3 p = vadd(bone_point(c->bone, vlerp(c->a, c->b, rnd(0, 1))), vmul(vunit(rball()), c->r * .9f));
    glow(p, .5f, 9, 15, 0xFF6A2090u);
    if (rolls(2)) air_flame(p, (V3){ 0, 6, 0 }, rnd(2.5f, 5), .7f); else air_smoke(p, (V3){ 0, 9, 0 }, 13, 2, DARK_);
}
static void razes(float far) { if (am_host) for (int i = 0; i < 9; i++) ruins_smash(vup(shown, 4), far * (i + 1) / 9, 8); }
/// He is beaten: he shakes, glows brighter and brighter, and bursts into hot pieces.
static void bursts(void)
{
    float t = act_time(), k = clamp01((t - .6f) / (BURST_AT - .6f));
    double now = now_s();
    if (cue(0, .1)) sfx("ignite", body(.6f), 1, 320, .4f);
    if (cue(1, 3.4)) { sfx("ignite", body(.6f), 1, 400, .3f); speaks(V_ROAR); }
    if (t < BURST_AT && now > next_puff) {
        next_puff = now + .13;
        glow(body(rnd(0, 1.1f)), .45f, 16 + 62 * k, 12 + 54 * k, 0xFF002800u | (unsigned)(0x78 + 0x60 * k) << 16 | (unsigned)(50 + 175 * k));
        if (k > .3f) cloud(1);
        if (k > .5f) { buzz(0, .4f * k, .09f); buzz(1, .4f * k, .09f); }
    }
    if (burst || t < BURST_AT) return;
    burst = 1;
    if (t > BURST_AT + 1) return;                            // somebody who came later
    V3 at = body(.5f), fw = vmul(ahead(syaw), 32);
    at.y = shown.y;
    boom(at, pick(3.6f, 2.8f)); boom(vadd(at, fw), 1.6f); boom(vsub(at, fw), 1.4f);
    sfx("rodrburst", at, 1, 500, 1); razes(pick(150, 110));
    for (int i = quality_much(24); i > 0; i--) splits_(vadd(body(rnd(0, 1)), vmul(rball(), 9)), vup(vmul(rball(), 34), rnd(14, 36)), rnd(1.6f, 6), 1);
}
static void hits_ground(int hand, float loud)
{
    V3 p = key_at(hand);
    p.y = shown.y + .3f;
    sfx(hand == LHAND ? "colostep1" : "colostep2", p, loud, 190, rnd(.8f, .95f));
    if (playing == WALK) sfx("rodrdrag", body(.4f), loud, 150, rnd(.9f, 1.08f));
    dust(p, 15, 8);
    if (am_host) ruins_smash(vup(p, 3), 12, 6);
}
/// A hand comes down while he crawls.
static void lands(int side)
{
    float y = key_at(LHAND + side).y - shown.y;
    if (y > 7) was_up[side] = 1; else if (was_up[side] && y < 4.3f) { was_up[side] = 0; hits_ground(LHAND + side, playing == WALK ? 1 : .7f); }
}
static void looks(void)
{
    double t = now_s();
    float at = act_time();
    if (act == ARISE && cue(0, 0)) {
        boom(shown, phase == COMING ? 1.8f : .7f);
        if (phase == COMING) { razes(70); for (int i = quality_much(20); i > 0; i--) air_smoke(vup(vadd(shown, vadd(vmul(ahead(syaw), rnd(-50, 60)), vmul(ahead(syaw + 90), rnd(-34, 34)))), rnd(3, 34)), (V3){ 0, 5, 0 }, rnd(30, 48), 3.6f, i % 3 ? WHITE_ : DARK_); }
    }
    if (act == ARISE && cue(1, 3.3)) speaks(V_ROAR);
    if (act == KILLED) { bursts(); if (burst) return; }
    if (act == STEAM) { if (cue(0, .5)) sfx("ignite", body(.6f), 1, 240, .6f); if (cue(1, STEAM_FROM)) { cloud(20); sfx("bosssteam", body(.6f), 1, 260, .7f); } }
    if (act == ROAR && at > 1.25f && at < 2.8f && t > next_fire) {
        next_fire = t + .1;
        V3 d = vunit(vup(ahead(syaw + rnd(-30, 30)), rnd(-.25f, .25f))), p = vadd(key_at(HEAD), vmul(ahead(syaw), 6));
        air_smoke(p, vmul(d, 52), 14, 1.5f, WARM_);
        if (!rolls(3)) air_flame(p, vmul(d, 34), 6, .7f);
    }
    if (act == RISE) { if (cue(0, 1.27)) hits_ground(LHAND, .8f); if (cue(1, 1.77)) hits_ground(RHAND, .8f); }
    if (shows() && t > next_puff) { next_puff = t + .2; glow(glows(), .45f, 34, 27, 0xFF8C3066u); cloud(1); }      // this is where to hit
    if ((act == FALLS && cue(0, FALLS_AT)) || (act == DOWN && cue(0, 1.5))) {
        int all = act == FALLS;
        V3 p = body(.6f);
        p.y = shown.y + .5f;
        sfx("coloslam1", p, 1, 320, all ? .62f : .8f); sfx("rumble", p, 1, 320, .7f);
        for (int i = 0; i < 3; i++) {
            V3 q = vadd(p, vmul(ahead(syaw), i * 32 - 30));
            dust(q, all ? 40 : 24, 11);
            if (all) { ape_torn(q, 2.4f); debris(q, 8, 20); if (am_host) { ruins_smash(vup(q, 3), 32, 8); ruins_smash(vup(q, 3), 52, 8); } }
        }
        wave(p, 0, all ? 150 : 70, !all);
        if (all) rain(vup(p, 5), vadd(shown, vmul(ahead(syaw), 70)), 85, mad() ? 14 : 10, 7);
    }
    EACH_BLOW {
        int n = 8 + (int)i;
        V3 p = key_at(blows[i].with);
        if (cue(n, fmaxf(0, blows[i].from - .2f))) sfx("coloswing", p, 1, 170, rnd(.85f, 1.1f));
        if (blows[i].down > 0) { if (cue(n + 12, blows[i].down)) { p.y = shown.y + .5f; ape_torn(p, 1.6f); sfx(rolls(2) ? "coloslam1" : "coloslam2", p, 1, 220, rnd(.9f, 1.1f)); dust(p, 26, 12); debris(p, 12, 17); if (am_host) ruins_smash(vup(p, 2), 14, 8);
            wave(p, 0, 105, 0);          // a wave over the ground, and rocks that rain down
            V3 h, to = hunting && head_of(target, &h) && flat(h, p) < 90 ? vlerp(p, h, .75f) : p;
            rain(vup(p, 3), to, 46, mad() ? 9 : 6, 6); } }
        else if (am_host && at > blows[i].from && at < blows[i].to && p.y < shown.y + 25 && !rolls(5)) ruins_smash(p, 10, 5);
    }
    if ((act == SWEEPL || act == SWEEPR) && cue(29, 1.6)) rain(key_at(act == SWEEPL ? LHAND : RHAND), vadd(shown, vmul(ahead(syaw), 125)), 45, mad() ? 8 : 6, 7);      // half a street flies
    if (steams()) {
        if (t > next_puff) { next_puff = t + .07; cloud(5); }
        if (t > hiss_at) { hiss_at = t + 1.1; sfx("flame", body(.7f), 1, 220, .55f); }
    } else if (t > next_puff) { next_puff = t + (down() ? .8 : .35); cloud(1); }      // he always steams a little
    if (!down() && act != ROAR && t > next_fire) {           // what is before his face catches fire
        next_fire = t + .3;
        V3 f = vadd(key_at(HEAD), vadd(vmul(ahead(syaw), rnd(4, 17)), vmul(ahead(syaw + 90), rnd(-11, 11))));
        if (f.y < shown.y + 45) { f.y = shown.y + .6f; air_flame(f, (V3){ 0, 3, 0 }, rnd(2.5f, 5), .9f); }
    }
    if (am_host && rod_here() && act < 0 && flags & WALKS && t > next_path) { next_path = t + .7; for (int i = 0; i < 3; i++) ruins_smash(vup(vadd(shown, vmul(ahead(yaw), i * 30 - 25)), 4), 23, 6); }      // he crushes what he drags himself over
    if (playing == WALK || playing == TURN) { lands(0); lands(1); }
}
void rod_tick(float dt)
{
    if (phase > OFF && phase < ENDED) kit_left[KIT_ROD] = phase == COMING ? 1 : part01;
    double t = now_s();
    V3 me = { 0, 0, 0 };
    if (!in_room) { if (phase) remove_him(); return; }
    if (!phase || dt <= 0) return;
    if (!game_player()) { clear(); return; }                 // a new level
    if (am_host && rod_here()) lead(dt); else if (rod_here() && t - heard > 12) { remove_him(); return; }
    if (phase == ENDED && (kit_going(&passage) ? kit_gone(&passage) : t - phase_at > GONE_AT)) { remove_him(); return; }
    int have = my_head(&me, 0);
    if (vdist(shown, pos) > 60) shown = pos;
    shown = vlerp(shown, pos, 1 - expf(-6 * dt));
    syaw += angle_to(syaw, yaw) * (1 - expf(-5 * dt));
    {   // he rears up at the wall. And he never lies still: he throws himself about
        float want = grips() ? lean_for(pos.y) : 0, wild = phase != BATTLE || down() || act == UP || act == RISE || act == FALLS ? 0 : (raging() ? 2.6f : mad() ? 1.9f : 1.2f) * (grips() ? 1.5f : 1), since = (float)(t - phase_at), late = since - shake_t;
        float n = shake_t = fabsf(late) > 1 ? since : shake_t + dt + late * fminf(1, 2 * dt);      // the clock of the fight, the same for everyone: so he is thrown about the same way on every screen
        lean += clampf(want - lean, -70 * dt, 28 * dt); shake += clampf(wild - shake, -3 * dt, 3 * dt);
        tilt = lean + (lean > 20 ? bash_lean((float)(t - bash_at)) : 0);
        tilt_q = qturn(-tilt + shake * .5f * (sinf(n * 3.7f + .5f) + .5f * sinf(n * 7.9f)), 0, shake * (sinf(n * 2.9f) + .6f * sinf(n * 6.3f + 1.3f)));
    }
    if (playing < 0) pose(0);
    if (!build()) return;
    pose(dt);
    V3 seen;
    float at = act_time();
    if (!(hunting && target >= 0 && head_of(target, &seen))) seen = vadd((V3){ shown.x, key_at(HEAD).y, shown.z }, vmul(ahead(syaw), 60));
    kit_life(&life, (KitBone *)w_, rest, bones, shown, syaw, key[CHEST], key[NECK], key[HEAD], seen, act < 0 || (act >= SWEEPL && act <= SLAMR && at < 1) ? .7f : act == UP ? .4f : 0, act < 0 ? .35f : .08f, 4, dt);
    if (phase == COMING && kit_new(&passage) && t - phase_at < 1.5) kit_come(&passage, KIT_ROD, shown);
    draw();
    if (!burst) kit_steam(&passage, KIT_ROD, (KitBone *)w_, bones, shown, -1, GONE_AT);
    looks();
    broke();
    at_wall(have && !inside(), me);
    barrels_shown();
    stones_tick(me, have && !inside(), dt);
    if (!phase) return;
    waves_tick(me, have && !inside());
    if (vlen(shoved) > .5f && have && !inside()) { push_me(vmul(shoved, dt)); shoved = vmul(shoved, expf(-2.4f * dt)); } else shoved = (V3){ 0, 0, 0 };
    kit_follow(SAYS, key_at(HEAD));
    if (have && !inside()) { catches(me, dt); if (!rod_here()) return; hands(dt); blades(); }
}
