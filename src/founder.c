// The Eren Founding Titan: a skeleton 267 metres long and 120 high, carried by 88 pairs of ribs. The body is made from "AoT 4 - Eren Founding Titan (F.V) (3D Model)" by HiGuys920 (Sketchfab, licence
// CC BY 4.0), with a new mesh, skeleton, pictures and moves made for this mod.
// How he fights, the numbers and the messages: the same as FounderTitan.cs of the PC mod, change them only in both. The host moves him and counts. Every player's own game says whether he got
// that player, and what that player's blades hit.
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
#include "founder.h"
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
static const unsigned char *founder_pak, *founder_pak_end, *foundertex_bin, *foundertex_bin_end;
static int files(void) { founder_pak = bosspak_file("founder.pak", &founder_pak_end); foundertex_bin = bosspak_file("foundertex.bin", &foundertex_bin_end); return founder_pak && foundertex_bin; }

enum { IDLE, WALK, TURN, STABL, STABR, SWEEPL, SWEEPR, SPIKES, SWING, RAIN, STEAM, SCREAM, DOWNL, DOWNR, KILLED, ARISE, MOVES, ACTS = MOVES };
enum { OFF, COMING, BATTLE, ENDED };
enum { OP_STATE, OP_HIT, OP_GONE, OP_VOICE, OP_RAIN };
enum { HIPS, HEAD, CHEST = 14, NECK };
enum { V_ROAR, V_HURT, V_KILL, V_CREAK, VOICES };
enum { WALKS = 1, TURNS = 2, LEFT_ = 4, BACK_ = 8 };
#define HEALTH 24000                                         // his nape on hard, for every place in the server
#define WORN 4500                                            // the ribs of one side on hard: alone,
#define WORN_MORE 2250                                       // and for every place more. The normal one has half of all
#define HELD 8.f                                             // so much longer he stays down
#define STEAM_FOR 4.f
#define STANDING .4f                                         // his nape while he stands
#define NAPE_WIDE 4.6f
#define SAFE 12
#define FORGETS 620
#define SPEED 7.5f                                           // as the moves were made: metres
#define TURNS_BY 7.f                                         // and degrees a second
#define HOT_FOR 1.5f
#define OVER_FOR 14.f
#define STAB_AT 1.76f
#define STEAM_AT 1.3f
#define SCREAM_AT 1.5f
#define RAIN_AT 1.6f
#define RAIN_AGAIN 2.1f
#define ROW 14.5f                                            // a group of ribs is so wide to both sides of its bone
#define GROUPS 7
#define F3_ 3
#define HAIR1 10
#define HAIR2 11
static const float lasts[ACTS] = { 0, 0, 0, 4.4f, 4.4f, 4.4f, 4.4f, 5.4f, 4.4f, 4.4f, 3.6f, 3.6f, 6.8f, 6.8f, 1e9f, 4.6f };
static const float spike_at[5] = { 3.3f, 2.8f, 2.3f, 1.8f, 1.3f };                 // when the spikes of each stretch close, the first one is the one behind his nape
static const float spike_end[5] = { 58.5f, 17, -23.5f, -64, -200 };                // and where each stretch ends
static const float drops[GROUPS] = { .9f, 1.32f, 1.74f, 2.16f, 2.58f, 3, 3.42f };  // when each group of ribs falls, when he is beaten
static const float probes[7][2] = { { 0, 0 }, { 0, 130 }, { 0, 60 }, { 0, -60 }, { 0, -120 }, { -45, 25 }, { 45, 25 } };      // x and z of the places that have to be inside the map

// ---- what is in the packs ----

#define BONES 60
#define NUMBERS 17
#define PARTS 3                                              // bone, head, hair with sinews and spine
#define CAPS 60
typedef struct { V3 v, n; float uv[2], t[4]; unsigned char b[4], w[4]; } Vert;
typedef struct { int bone; V3 a, b; float r; int limb; } Cap;                      // limb 0 and 1, the ribs, are planks: as thick as r, and ROW to both sides along the bone's own z
typedef struct { int n; float ends; int loop; const unsigned char *f; } Move;
typedef struct { float m[3][4]; } Mat;
typedef struct { int parent; V3 at; Q4 turn; } Rest;
static int bones, caps_n, verts_n, fps, had;
static const Rest *rest;
static const int *key;
static const Cap *caps;
static V3 nape_;
static Move moves[MOVES];
static const Vert *verts;
static const Mat *binds;
static struct { int n; const uint16_t *t; } tris[PARTS];
static V3 tip_at[GROUPS * 2];                                // where the ribs of a group touch the ground, in its lower bone
static int plank(int c) { return caps[c].limb == 0 || caps[c].limb == 1; }
static int low_(int i) { return (i < GROUPS ? 21 : 35 - 2 * GROUPS) + 2 * i; }      // the lower half of a group of ribs: 0 to 6 left, front to back, 7 to 13 right. The upper half is the bone before it

static int unpack(void)
{
    if (!founder_pak) return 0;                                   // Doggo Bosses is not here
    if (had) return 1;
    const unsigned char *b = founder_pak, *p = b + 4, *end = founder_pak_end;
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
    for (int c = 0; c < caps_n; c++) for (int i = 0; i < GROUPS * 2; i++) if (plank(c) && caps[c].bone == low_(i)) tip_at[i] = caps[c].b;      // the last one of the bone
    had = 1;
    return 1;
}

// ---- how it stands ----

static int phase, act = -1, flags, target = -1, cues, hunting, leads, soon, ok, last_act, angry_at, pick /* which ribs stab: -1 to 2, from the front to the back */;
static double phase_at, act_at, heard, next_send, next_full, quiet, next_attack, next_target, next_way, last_hurt, safe_from, next_grunt, angry_until, next_steam, next_scream;
static float health, most_, part01, worn[2], yaw, size = 1, rate = 1;
static V3 pos, home, roam;
// where he may go: looked at one after the other, ten times a second
enum { FORTH, BEHIND, TO_LEFT, TO_RIGHT };
static int free_[4], looks_at, inside_;
static double next_look, back_until;
// what I see
static uint32_t root, joint[CAPS], bone_go[BONES] /* their Transforms */, look_mat[PARTS], look_tex[PARTS], bump_tex[2], skin_r, mesh_, splinter;
static V3 shown, hip_now, hip_was, shoved;
static float syaw, move_time, blend_for, old_time, old_pace, hot;
static double blend_at, safe_until, next_thrown, shove_, flung_, next_puff, hiss_at, next_step, next_crush, landed[GROUPS * 2];
static int playing = -1, before = -1, crush, up_[GROUPS * 2], rides = -1;
static V3 rides_at, rode_at;                                 // the bone I stand on
static Q4 q_now[BONES], q_was[BONES];
static int used[BONES], used_n;
static struct { V3 at; Q4 q; } w_[BONES];
#define STONES 46
static struct { uint32_t go; V3 from, way, to, spin; Q4 q; double born, next; float lasts, wide; int piece; } stones[STONES];
static int stones_n;
#define WAVES 8
static struct { V3 at; double born, next; float far; int hit, on; } waves[WAVES];      // they run over the ground from where he stamped
static void wave(V3 at, float later, float far, int hit) { for (int i = 0; i < WAVES; i++) if (!waves[i].on) { waves[i].at = at; waves[i].born = now_s() + later; waves[i].next = 0; waves[i].far = far; waves[i].hit = hit; waves[i].on = 1; return; } }
static Voice says = { .file = { { "founroar" }, { "founhurt1", "founhurt2" }, { "founkill" }, { "founcreak1", "founcreak2" } }, .loud = { 1, 1, 1, .9f } };
#define SAYS (&says)
static Life life;
static Passage passage;
static float drawn_big;

int founder_here(void) { return phase > OFF && phase < ENDED; }
V3  founder_at(void) { return shown; }
static int hard_(void) { return hard_of(B_FOUNDER); }
static float whole_(void) { return HEALTH * frost_slots() * (hard_() ? 1 : .5f); }
static float ribs_(void) { return (WORN + WORN_MORE * (frost_slots() - 1)) * (hard_() ? 1 : .5f); }
static int down(void) { return act == DOWNL || act == DOWNR; }
static int mad(void) { return part01 < .5f; }
static float quick(void) { return (hard_() ? 1.04f : .88f) * (mad() ? 1.2f : 1); }       // never more than 1.25: every warning stays at least a second long
static float act_time(void) { return (float)(now_s() - act_at) * rate; }                 // in the time of the moves
/// In some moves he stays for a while: he lies there and breathes, or steams.
static float clock_of(int m, float t)
{
    float from = m == DOWNL || m == DOWNR ? 3.6f : m == STEAM ? 1.9f : 1e9f, held = m == STEAM ? STEAM_FOR : HELD;
    return t < from ? t : t > from + held ? t - held : from - .25f * (1 - cosf((t - from) * 6.2832f / (held * .25f)));
}
static int steams(void) { float t = act_time(); return act == STEAM && t > STEAM_AT && t < 2.4f + STEAM_FOR; }
static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static float towards(float a, float b, float step) { float d = angle_to(a, b); return a + clampf(d, -step, step); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
/// p in real metres from the bone: what comes from the pack has to be made as big as he is first.
static V3 bone_point(int b, V3 p) { return vadd(w_[b].at, qrot(w_[b].q, p)); }
static V3 key_at(int k) { return w_[key[k]].at; }
static V3 nape(void) { return bone_point(key[NECK], vmul(nape_, size)); }
static V3 tip(int i) { return bone_point(low_(i), vmul(tip_at[i], size)); }
static V3 around_(V3 p, float y, float x, float z) { return vadd(p, qrot(qturn(0, y, 0), (V3){ x * size, 0, z * size })); }      // a place next to him: x to his right, z ahead, in the metres of the big one
static V3 local(V3 p, V3 at, float y) { return vmul(qrot(qturn(0, -y, 0), vsub(p, at)), 1 / size); }
static int rolls(int n) { return rand() % n; }
static void announce(const char *how, ...) { char b[160]; va_list v; va_start(v, how); vsnprintf(b, sizeof b, how, v); va_end(v); frost_announce(b); }

void founder_again(void)
{
    drawn_big = 0;
    for (int i = 0; i < CAPS; i++) { il2_drop(joint[i]); joint[i] = 0; }
    for (int i = 0; i < BONES; i++) { il2_drop(bone_go[i]); bone_go[i] = 0; }
    drop(&root); drop(&mesh_);
    drop(&splinter);
    il2_drop(skin_r); skin_r = 0;
    for (int i = 0; i < PARTS; i++) { drop(&look_mat[i]); drop(&look_tex[i]); if (i < 2) drop(&bump_tex[i]); }
}
static void clear(void)
{
    founder_again();
    kit_hush(SAYS);
    memset(&life, 0, sizeof life); memset(&passage, 0, sizeof passage); drawn_big = 0;
    phase = OFF; act = playing = rides = -1; flags = leads = hunting = 0;
    while (stones_n) drop(&stones[--stones_n].go);
    shoved = (V3){ 0, 0, 0 }; hot = 0;
    memset(waves, 0, sizeof waves); memset(up_, 0, sizeof up_); memset(landed, 0, sizeof landed);
}
static void remove_him(void) { clear(); quiet = now_s() + 2; }

const char *founder_status(void)
{
    static char s[240];
    if (phase == COMING) return "The Eren Founding Titan is coming!";
    if (phase != BATTLE) return "He is not here.";
    int n = snprintf(s, sizeof s, "Eren Founding Titan: his nape %d%%. ", (int)ceilf(part01 * 100));
    const char *how = act == STEAM ? "Steam! Away from his ribs, and out from under him." : act == SPIKES ? "The spikes on his back are closing! Jump off his spine." : down() ? "He has sunk down! Cut his nape!" : 0;
    if (how) snprintf(s + n, sizeof s - n, "%s", how); else snprintf(s + n, sizeof s - n, "Climb his spine and cut his nape, or cut the ribs of one side: left %d%%, right %d%% done.", (int)(100 * worn[0]), (int)(100 * worn[1]));
    return s;
}

/// The floor under him. It is looked for between his ribs, below his body.
static float floor_here(V3 p, float near) { float y; return ground((V3){ p.x, near + 6, p.z }, 80, near, &y) ? y : near; }

// ---- inside the map ----

/// Titans can walk here, or close by: a house on the way is no hole in the map.
static int inside_map(V3 p)
{
    static const signed char off[5][2] = { { 0, 0 }, { 13, 0 }, { -13, 0 }, { 0, 13 }, { 0, -13 } };
    p.y = floor_here(p, pos.y);
    for (int i = 0; i < 5; i++) if (ways_ground((V3){ p.x + off[i][0], p.y, p.z + off[i][1] })) return 1;
    return 0;
}
/// How many places of him are inside the map if he stands like this. 7 = all of him.
static int fits(V3 p, float y) { int n = 0; for (int i = 0; i < 7; i++) n += inside_map(around_(p, y, probes[i][0], probes[i][1])); return n; }
/// The great walls stop him: something solid at the height of 34 metres, in front of him or behind him.
static int walled(int behind) { float s = behind ? -1 : 1; V3 a = vup(around_(pos, yaw, 0, s * (behind ? 95 : 80)), 34); return titans_wall(a, vadd(a, vmul(ahead(yaw), s * 62 * size))); }
/// A step or a turn is allowed if no more of him is outside after it than now. So he always stays inside, or comes back in.
static void looks_around(double t)
{
    if (t < next_look) return;
    next_look = t + .1;
    int k = looks_at;
    looks_at = (looks_at + 1) % 5;
    if (k == 4) { inside_ = fits(pos, yaw); return; }
    free_[k] = (k > BEHIND || !walled(k == BEHIND)) && fits(k == FORTH ? around_(pos, yaw, 0, 10) : k == BEHIND ? around_(pos, yaw, 0, -10) : pos, k == TO_LEFT ? yaw - 7 : k == TO_RIGHT ? yaw + 7 : yaw) >= inside_;
}
/// How big he is on this map, and how he stands: the biggest of 100, 80 and 60 percent with which all of him is inside the map, whichever way he looks. If he never is, he has 60 percent and stands as well as he can.
static void settle(void)
{
    float facing = yaw, how = yaw;
    int best = -1;
    V3 at = pos, there = pos;
    for (int s = 0; s < 3; s++) {
        size = 1 - .2f * s;
        for (int k = 0; k < 8; k++) { float y = facing + 45 * k; int n = fits(at, y); if (n == 7) { yaw = y; return; } if (s == 2 && n > best) { best = n; how = y; there = at; } }
    }
    for (int d = 0; d < 4; d++) {                            // a bit to the side
        V3 p = vadd(at, vmul(ahead(facing + 90 * d), 35));
        if (!inside_map(p)) continue;
        for (int k = 0; k < 8; k++) { float y = facing + 45 * k; int n = fits(p, y); if (n > best) { best = n; how = y; there = p; } }
    }
    pos = there; yaw = how;
}

// ---- the host ----

static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }
static void doit(int what) { act = what; act_at = now_s(); rate = what >= STABL && what <= SCREAM ? quick() : 1; cues = 0; soon = 1; }
static void speaks(int what);
static void cloud(int n);
static void rains(int seed, V3 from, V3 around, float wide, int many);
static void say_voice(int what) { net_msg(1, 0, "found", "ii", OP_VOICE, what); speaks(what); }
static void send_state(int sure)
{
    double t = now_s();
    soon = 0; next_send = t + .125; heard = t;
    float f[NUMBERS] = { size, phase, pos.x, pos.y, pos.z, yaw, act, act >= 0 ? (float)(t - act_at) : 0, part01, flags, hunting ? target : -1, worn[0], worn[1], pick, (float)(t - phase_at), most_, rate };
    net_msg(sure, 0, "found", "iF", OP_STATE, f, NUMBERS);
}
void founder_summon(V3 where)
{
    if (!ok || now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    remove_him();
    if (!unpack()) { note("Not now. Try again in a moment"); return; }
    double t = now_s();
    quiet = 0; leads = 1;
    pos = where; yaw = boss_facing();
    ways_who = 9; ways_clear();
    settle();
    pos.y = floor_here(pos, where.y); home = shown = pos; syaw = yaw;
    most_ = health = whole_();
    part01 = 1; worn[0] = worn[1] = 0; target = -1; last_hurt = -100; next_way = safe_from = next_look = back_until = 0; angry_until = 0; last_act = -1; pick = 0; inside_ = 7; looks_at = 0;
    memset(free_, 0, sizeof free_);
    next_attack = t + 6; next_steam = t + 20; next_scream = t + 25;
    next(COMING);
    doit(ARISE);
    send_state(1);
    announce("The Eren Founding Titan is here!");
}
static void escapes(void) { if (!founder_here() || !root) { remove_him(); return; } tell("The Eren Founding Titan turns to dust!"); cloud(24); phase = ENDED; phase_at = now_s(); act = -1; flags = leads = 0; kit_go(&passage, KIT_FOUNDER, shown); }
void founder_dismiss(void) { if (!am_host || !phase) return; net_msg(1, 0, "found", "ii", OP_GONE, 0); escapes(); }
void founder_weaken(int percent)
{
    if (!am_host || phase != BATTLE) { note("Not now: he can't be hurt"); return; }
    health = fmaxf(1, health * (100 - percent) / 100);
    part01 = health / most_; soon = 1;
    note("The Eren Founding Titan lost %d%% of his health", percent);
}

static int head_of(int actor, V3 *head)
{
    int i = actor > 0 ? person_of(actor) : -1;
    if (i < 0) return 0;
    if (people[i].mine) return my_head(head, 0);
    *head = people[i].head;
    return people[i].seen;
}
static float wait_(float a, float b) { return rnd(a, b) * (hard_() ? 1 : 2.1f) / quick(); }
static void find(double t)
{
    if (t < next_target) return;
    next_target = t + .5;
    float whole = whole_(), near = 1e9f;
    if (health > 0 && fabsf(whole - most_) > 1) { health = fmaxf(1, health * whole / most_); most_ = whole; soon = 1; }
    target = -1;
    for (int i = 0; i < people_n; i++) {
        V3 h;
        if (!(people[i].mine || people[i].has_mod) || !head_of(people[i].actor, &h) || in_arena(h) || (people[i].mine && dead_or_grabbed())) continue;
        float d = flat(h, pos) - (people[i].actor == angry_at && t < angry_until ? 60 : 0);
        if (d < near) { near = d; target = people[i].actor; }
    }
    hunting = target >= 0 && (near < FORGETS || t < last_hurt + 10);
}
/// He walks to it, over everything in his way. Where the map ends he turns on the spot, or steps back to have room for it.
static void goes(V3 there, double t, float dt)
{
    float far = flat(there, pos), off = angle_to(yaw, yaw_of(vsub(there, pos))), fast = SPEED * quick() * size * dt, turn = TURNS_BY * quick() * dt;
    int left = off < 0, turns = free_[left ? TO_LEFT : TO_RIGHT];
    if (t < back_until && free_[BEHIND]) { flags = WALKS | BACK_; pos = vsub(pos, vmul(ahead(yaw), fast)); return; }
    if (far > 70 * size && fabsf(off) < 42 && free_[FORTH]) {
        if (turns && fabsf(off) > 3) yaw = towards(yaw, yaw + off, turn * .5f);
        flags = WALKS; pos = vadd(pos, vmul(ahead(yaw), fminf(fast, far - 70 * size))); return;
    }
    if (fabsf(off) > 9 && far > 30 * size) {
        if (turns) { flags = TURNS | (left ? LEFT_ : 0); yaw = towards(yaw, yaw + off, turn); return; }
        if (free_[BEHIND]) { back_until = t + 4; return; }
        if (free_[FORTH]) { flags = WALKS; pos = vadd(pos, vmul(ahead(yaw), fast)); return; }
        if (free_[left ? TO_RIGHT : TO_LEFT]) { flags = TURNS | (left ? 0 : LEFT_); yaw += left ? turn : -turn; }      // the other way round
    }
}
static int can[24], cans;
static void may(int what, int chance) { if (what == last_act) chance = (chance + 1) / 2; for (; chance > 0 && cans < 24; chance--) can[cans++] = what; }
static void hunts(double t, float dt)
{
    V3 h = { 0, 0, 0 };
    flags = 0;
    if (act >= 0) return;
    if (!(head_of(target, &h) && hunting)) {
        if (t > next_way) { next_way = t + 40; roam = vadd(home, (V3){ rnd(-120, 120), 0, rnd(-120, 120) }); }
        goes(roam, t, dt);
        return;
    }
    V3 l = local(h, pos, yaw);
    float side = fabsf(l.x), far = flat(h, pos) / size;
    int longs = l.z > -112 && l.z < 100, on = side < 13 && l.y > 36 && l.z > -118 && l.z < 128, beneath = side < 47 && longs && !on && l.y < 60, stab = l.x < 0 ? STABL : STABR;
    if (t > next_attack) {
        cans = 0;
        if (on) { may(SPIKES, 7); if (l.z > 60 && t > next_scream) may(SCREAM, 3); }
        else if (beneath) { if (t > next_steam) may(STEAM, 6); may(stab, 2); if (l.z > 90) may(SWING, 3); }
        else if (side < 88 && l.z > -75 && l.z < 82) { may(stab, 4); if (l.y < 40 && side < 82) may(l.x < 0 ? SWEEPL : SWEEPR, 3); if (t > next_steam && side < 62) may(STEAM, 3); }
        if (!on && l.z > 92 && l.z < 148 && side < 55) may(SWING, 6);
        if (!on && far > 55 && far < 420) may(RAIN, far > 110 ? 5 : 2);
        if (t > next_scream && far < 170) may(SCREAM, 1);
        if (cans) {
            int b = can[rolls(cans)];
            if (b == STABL || b == STABR) pick = l.z > 33 ? -1 : l.z > 4 ? 0 : l.z > -25 ? 1 : 2;
            if (b == SCREAM) next_scream = t + wait_(16, 26);
            if (b == STEAM) announce("Steam out of his ribs! Get away from them, and out from under him!");
            last_act = b; doit(b); next_attack = t + lasts[b] / rate + (b == STEAM ? STEAM_FOR / rate : 0) + (mad() ? wait_(.2f, .8f) : wait_(.7f, 1.8f));
            if (!rolls(3)) say_voice(V_CREAK);
            return;
        }
    }
    goes(h, t, dt);
}
static void lead(float dt)
{
    double t = now_s();
    if (!leads) { leads = 1; health = part01 * most_; home = pos; next_attack = t + 3; next_steam = t + 12; next_scream = t + 18; safe_from = 0; ways_who = 9; ways_clear(); }
    if (act >= 0 && act_time() > lasts[act] + (down() ? HELD : act == STEAM ? STEAM_FOR : 0)) {
        int done = act;
        act = -1; soon = 1;
        if (done == DOWNL || done == DOWNR) { safe_from = t + SAFE; next_attack = t + 1; }
        if (done == STEAM) next_steam = t + wait_(17, 24);
    }
    if (phase == COMING) { if (act < 0) next(BATTLE); }
    else if (phase == BATTLE) { looks_around(t); find(t); hunts(t, dt); }
    pos.y += clampf(floor_here(pos, pos.y) - pos.y, -6 * dt, 6 * dt);
    if (t > next_full) { next_full = t + 3; send_state(1); } else if (t > next_send || soon) send_state(soon);
}

static void won(void);
/// This part of him can be hurt just now. 0 the ribs on his left, 1 on his right, 2 his nape.
static int counts(int limb) { return phase == BATTLE && (limb == 2 || ((limb == 0 || limb == 1) && !down() && !steams())); }
/// Somebody hit him. limb: 0 the ribs on his left, 1 on his right, 2 nape, -1 the rest.
static void damage(int limb, float amount, int who)
{
    double t = now_s();
    if (phase != BATTLE || !(amount > 0) || limb < 0 || limb > 2) return;
    last_hurt = t; angry_at = who; angry_until = t + 5; soon = 1;
    if (limb == 2) {
        int calm = !mad();
        health -= amount * (down() ? 1 : STANDING);
        part01 = fmaxf(0, health / most_);
        if (health > 0) { if (calm && mad()) { say_voice(V_ROAR); next_scream = 0; announce("The Eren Founding Titan is furious! Everything goes faster now."); } else if (t > next_grunt) { next_grunt = t + rnd(7, 12); say_voice(V_HURT); } return; }
        next(ENDED); doit(KILLED); send_state(1);
        announce("The Eren Founding Titan is beaten!");
        won();
        return;
    }
    if (!counts(limb) || t < safe_from) return;
    worn[limb] += amount / ribs_();
    if (worn[limb] >= 1) { worn[0] = worn[1] = 0; doit(limb ? DOWNR : DOWNL); say_voice(V_HURT); announce("The ribs on his %s give way! Cut his nape!", limb ? "right" : "left"); send_state(1); return; }
    if (t > next_grunt) { next_grunt = t + rnd(9, 15); say_voice(V_HURT); }
}

// ---- messages ----

int founder_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (!il2_text_is(d[0], "found")) return 0;
    if (!IS(1, "Int32") || n < 3) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == OP_STATE) {
        if (!host || am_host || t < quiet || kit_going(&passage) || !IS(2, "Single[]") || il2_count(d[2]) < NUMBERS || !ok) return 1;
        float f[NUMBERS];
        memcpy(f, il2_items(d[2]), sizeof f);
        for (int i = 0; i < NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int p = (int)f[1], a = (int)f[6];
        if (f[0] < .5f || f[0] > 1.01f || f[16] < .5f || f[16] > 2 || p <= OFF || p > ENDED || a < -1 || a >= ACTS || (p == ENDED && !phase)) return 1;
        int dies = p == ENDED && phase != ENDED;
        if (!unpack()) return 1;
        if (!phase) { clear(); shown = (V3){ f[2], f[3], f[4] }; syaw = fmodf(f[5], 360); }
        pos = (V3){ f[2], f[3], f[4] }; yaw = fmodf(f[5], 360);
        size = f[0]; rate = f[16]; pick = (int)clampf(f[13], -1, 2);
        double at = t - fmaxf(0, f[7]);
        if (a != act || (a >= 0 && fabs(at - act_at) > .5)) { if (a != act || at > act_at + 1) cues = 0; act = a; act_at = at; }
        part01 = clamp01(f[8]); flags = (int)f[9]; target = (int)f[10]; hunting = target >= 0;
        worn[0] = f[11]; worn[1] = f[12]; phase_at = t - f[14]; most_ = fmaxf(1, f[15]);
        phase = p; heard = t; leads = 0;
        if (dies) won();
    } else if (op == OP_HIT) {
        if (am_host && IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && net_few(from, NET_HITS, 6, .3)) damage(UNBOX(d[2], int32_t), UNBOX(d[3], float), from);
    } else if (op == OP_GONE) { if (host && !am_host && phase) escapes(); }
    else if (op == OP_VOICE) { if (IS(2, "Int32") && phase) { int v = UNBOX(d[2], int32_t); if (v >= 0 && v < VOICES && (v == V_KILL || host)) speaks(v); } }
    else if (op == OP_RAIN) {
        static double rain_at;
        if (host && !am_host && phase == BATTLE && IS(2, "Int32") && IS(3, "Vector3") && IS(4, "Vector3") && IS(5, "Single") && IS(6, "Int32") && t > rain_at) {
            V3 a = UNBOX(d[3], V3), b = UNBOX(d[4], V3);
            float wide = UNBOX(d[5], float);
            int many = UNBOX(d[6], int32_t);
            if (isfinite(a.x + a.y + a.z + b.x + b.y + b.z) && vlen(a) < 1e4f && vlen(b) < 1e4f && wide > 0 && wide < 200) { rain_at = t + .25; rains(UNBOX(d[2], int32_t), a, b, wide, many < 1 ? 1 : many > 16 ? 16 : many); }
        }
    }
    return 1;
}

// ---- what everyone sees and hears ----

static void speaks(int what) { kit_say(SAYS, what, playing >= 0 ? key_at(HEAD) : vup(shown, 60), what == V_ROAR ? 340 : 180); }
static void dust(V3 p, float wide, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(vadd(p, vmul(ahead(i * 360.f / n), wide * .3f)), .5f), vup(vmul(ahead(i * 360.f / n), wide), 1), 1.4f, 2, wide * .4f, 0); }
static void debris(V3 p, int n, float how) { for (n = quality_much(n); n > 0; n--) beast_bit(M_BROCK, vup(vadd(p, vmul(rball(), 3)), 1), vup(vmul(rball(), how), how), 2.2f, rnd(.3f, 1.2f), .05f, 1); }
static int cue(int n, double when) { double t = now_s() - act_at; if (t < when || cues >> n & 1) return 0; cues |= 1 << n; return t < when + 1; }
static void won(void) { phase_at = now_s(); sfx("death", shown, 1, 200, .8f); extra_boss_nape(nape(), shown.y); pr_won_boss("founder", "Eren Founding Titan"); }
#define WHITE_ 0xEEECE8D8u
#define WARM_ 0xF2D2B4CAu
#define ASH_ 0x423C38B0u
#define EARTH_ 0x867868C0u
/// Steam out of his ribs.
static void cloud(int n)
{
    if (playing < 0) return;
    n = quality_much(n);
    for (int i = 0; i < n; i++) {
        const Cap *c = &caps[rolls(caps_n)];
        V3 at = vlerp(c->a, c->b, rnd(0, 1)), away = vunit(rball());
        if (c->limb == 0 || c->limb == 1) at.z += rnd(-ROW, ROW);
        away.y *= .3f;
        air_smoke(vadd(bone_point(c->bone, vmul(at, size)), vmul(away, c->r)), vup(vmul(away, rnd(6, 14)), 6), rnd(17, 30) * size, rnd(1.8f, 3), i % 3 ? WHITE_ : WARM_);
    }
}
static void glow(V3 at, float life, float from, float to, unsigned colour) { air_add(&(Air){ AIR_GLOW, 1, at, (V3){ 0, 0, 0 }, life, from, to, 0, 0, 0, colour }); }
static void bolt(V3 p) { if (!ape_effect(E_LIGHTNING, vup(p, .03f), 9, 8)) beast_bit(M_BOLT, p, (V3){ 0, 0, 0 }, .5f, 9, .1f, 0); }

/// The stab is made for the groups 2 and 3: which group does what for the others.
static const signed char swaps[4][GROUPS] = { { 0, 2, 3, 1, 4, 5, 6 }, { 0, 1, 2, 3, 4, 5, 6 }, { 0, 1, 4, 2, 3, 5, 6 }, { 0, 1, 4, 5, 2, 3, 6 } };
static void sample(int m, float time, Q4 *to, V3 *hip)
{
    const Move *o = &moves[m];
    float f = clampf(time * fps, 0, o->n - 1.001f), k;
    int a = (int)f, step = 20 + bones * 8, first = m == STABL ? low_(0) - 1 : m == STABR ? low_(GROUPS) - 1 : 1000;
    k = f - a;
    const float *ha = (const float *)(o->f + a * step), *hb = (const float *)(o->f + (a + 1) * step);
    *hip = vlerp((V3){ ha[0], ha[1], ha[2] }, (V3){ hb[0], hb[1], hb[2] }, k);
    for (int i = 0; i < bones; i++) {
        int from = i >= first && i < first + GROUPS * 2 ? first + swaps[pick + 1][(i - first) / 2] * 2 + (i - first) % 2 : i;
        const int16_t *qa = (const int16_t *)(ha + 5) + from * 4, *qb = (const int16_t *)(hb + 5) + from * 4;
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
/// Every bone in the world, as big as he is: a bone always comes after the one it hangs on.
static void place_bones(void)
{
    Q4 r = qturn(0, syaw, 0);
    for (int i = 0; i < bones; i++) {
        int p = rest[i].parent;
        if (p < 0) { w_[i].at = vadd(shown, qrot(r, vmul(hip_now, size))); w_[i].q = qmul(r, q_now[i]); }
        else { w_[i].at = vadd(w_[p].at, qrot(w_[p].q, vmul(rest[i].at, size))); w_[i].q = qmul(w_[p].q, q_now[i]); }
    }
}
static float wrap(float t, float ends) { t = fmodf(t, ends); return t < 0 ? t + ends : t; }
static void pose(float dt)
{
    float at = act >= 0 ? clock_of(act, act_time()) : -1, pace = quick() * ((flags & TURNS && flags & LEFT_) || flags & BACK_ ? -1 : 1);      // backwards the turn to the right is one to the left
    int m = act >= 0 ? act : flags & WALKS ? WALK : flags & TURNS ? TURN : IDLE, skips = m == playing && at >= 0 && fabsf(fminf(at, moves[m].ends) - move_time) > .5f + dt * 2;
    double t = now_s();
    if (m == IDLE) pace = 1;
    if (m != playing || skips) {
        if (playing < 0) { before = -1; blend_at = -9; blend_for = .01f; }
        else {
            int still = t - blend_at < blend_for;
            memcpy(q_was, q_now, sizeof q_was); hip_was = hip_now;
            before = still || skips || !moves[playing].loop ? -1 : playing; old_time = move_time;
            blend_for = act < 0 ? 1.1f : act == KILLED || down() ? .35f : .6f; blend_at = t;
        }
        if (m != playing) move_time = 0;
        playing = m;
    }
    float ends = moves[m].ends, mix = clamp01((float)(t - blend_at) / fmaxf(.01f, blend_for));
    mix = mix * mix * (3 - 2 * mix);
    move_time = at >= 0 ? fminf(at, ends) : wrap(move_time + dt * pace, ends);
    if (mix < 1 && before >= 0) { old_time = wrap(old_time + dt * old_pace, moves[before].ends); sample(before, old_time, q_was, &hip_was); } else old_pace = pace;
    sample(m, move_time, q_now, &hip_now);
    if (mix < 1) { hip_now = vlerp(hip_was, hip_now, mix); for (int i = 0; i < bones; i++) q_now[i] = mixed(q_was[i], q_now[i], mix); }
    place_bones();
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
    if (!t_smr) t_smr = smr ? il2_held(il2_hold(il2_type(smr))) : 0;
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
    float box[6] = { 0, 0, 0, 210, 210, 210 };                  // around his hips, however he moves
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}

static void *texture_of(int i)
{
    const unsigned char *p = foundertex_bin;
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
        float shine = i == 2 ? .3f : .22f;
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
/// A piece of the wall of ribs: a box between two points, ROW to both sides.
static void rib_box(void *parent, V3 a, V3 b, float r, int layer)
{
    static void *t_box, *m_layer;
    if (!t_box) { t_box = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "BoxCollider")))); m_layer = il2_method(il2_class("UnityEngine", "GameObject"), "set_layer", 1, 0); }
    V3 y = vunit(vsub(b, a)), z = vunit(vsub((V3){ 0, 0, 1 }, vmul(y, y.z)));
    void *go = parent && t_box ? thing("body", parent, vmul(vadd(a, b), .5f), 0, 0) : 0, *c = go ? game_add(go, t_box) : 0, *l[] = { &layer };
    if (!il2_alive(c)) return;
    if (m_layer) il2_call(m_layer, go, l);
    Q4 look = qlook(z);                                      // z ahead, and then rolled until y is y
    V3 up = qrot(look, (V3){ 0, 1, 0 }), right = qrot(look, (V3){ 1, 0, 0 });
    tr_turn(go_transform(go), qmul(look, qturn(0, 0, atan2f(-vdot(y, right), vdot(y, up)) * 180 / PI)));
    game_scale(go_transform(go), (V3){ r * 2, vdist(a, b), ROW * 2 });
}
static int build(void)
{
    if (il2_alive(il2_held(root))) return 1;
    for (int i = 0; i < PARTS; i++) if (!picture_of(i)) return 0;
    void *m = il2_held(mesh_);
    if (!il2_alive(m)) { if (!skin_init() || !(m = skin_mesh(verts, verts_n, PARTS, 0, 0))) return 0; il2_drop(mesh_); mesh_ = il2_hold(m); }
    ape_borrow();
    il2_drop(root); root = 0;
    void *go = thing("DoggoLeveling_FounderTitan", 0, shown, 0, 0), *tr = go_transform(go);
    if (!go) return 0;
    drawn_big = 0;                                           // so that he gets his size in the next frame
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
        if (plank(i)) rib_box(go_transform(t), caps[i].a, caps[i].b, caps[i].r, layer); else boss_bar(go_transform(t), caps[i].a, caps[i].b, caps[i].r, layer);
    }
    say("the Eren Founding Titan is built: %d bones, %d corners", used_n, verts_n);
    return 1;
}
static void draw(void)
{
    void *tr = go_transform(il2_held(root));
    if (!tr) return;
    float over = phase == ENDED && !kit_going(&passage) ? (float)(now_s() - phase_at) : -1, big = kit_size(&passage, over, OVER_FOR), was_big = drawn_big;
    V3 foot = vup(shown, -kit_sinks(KIT_FOUNDER, over, OVER_FOR) * size);
    drawn_big = big;
    game_place(tr, foot, qturn(0, syaw, 0));
    if (big != was_big) game_scale(tr, (V3){ big * size, big * size, big * size });
#define DRAWN(p) (big == 1 && over < 0 ? (p) : vadd(foot, vmul(vsub(p, shown), big)))
    for (int i = 0; i < caps_n; i++) { void *j = il2_held(joint[i]); if (il2_alive(j)) game_place(j, DRAWN(w_[caps[i].bone].at), w_[caps[i].bone].q); }
    for (int i = 0; i < used_n; i++) { void *b = il2_held(bone_go[i]); if (il2_alive(b)) game_place(b, DRAWN(w_[used[i]].at), w_[used[i]].q); }
#undef DRAWN
}

// ---- me ----

static void got_me(void)
{
    if (dead_or_grabbed() || inside() || now_s() < safe_until || !founder_here()) return;
    safe_until = now_s() + 8; hot = 0;
    say_voice(V_KILL);
    kit_kills("The Eren Founding Titan got you", B_FOUNDER);
}
/// How far this line is from one of his touch shapes. 0 = it touches.
static float from_cap(int c, V3 a, V3 b, V3 *at)
{
    float best = 1e9f, r = caps[c].r * size, wide = plank(c) ? ROW * size : 0;
    V3 p = bone_point(caps[c].bone, vmul(caps[c].a, size)), l = vsub(bone_point(caps[c].bone, vmul(caps[c].b, size)), p), z = qrot(w_[caps[c].bone].q, (V3){ 0, 0, 1 });
    for (int i = 0; i <= 4; i++) {
        V3 s = vlerp(a, b, i * .25f), w = vadd(p, vmul(z, clampf(vdot(vsub(s, p), z), -wide, wide))), on = vadd(w, vmul(l, clamp01(vdot(vsub(s, w), l) / fmaxf(1e-6f, vdot(l, l)))));
        float d = vdist(s, on) - r;
        if (d < best) { best = d; if (at) *at = vadd(on, vmul(vunit(vsub(s, on)), r)); }
    }
    return best;
}
static void throw_back(V3 me, V3 from, float how) { V3 away = vsub(me, from); away.y = 0; shoved = vadd(vmul(vunit(away), how), (V3){ 0, how * .3f, 0 }); }
static float to_line(V3 p, V3 a, V3 b) { V3 l = vsub(b, a); return vdist(p, vadd(a, vmul(l, clamp01(vdot(vsub(p, a), l) / fmaxf(1e-6f, vdot(l, l)))))); }
static float mixf(float a, float b, float k) { return a + (b - a) * clamp01(k); }
/// How far I am from this group of ribs: from its lower half, or from the ground its points stand on.
static float from_ribs(int i, V3 me, V3 feet) { float best = 1e9f; for (int c = 0; c < caps_n; c++) if (caps[c].bone == low_(i)) best = fminf(best, from_cap(c, me, feet, 0)); return best; }
static float from_row(int i, V3 me) { V3 p = tip(i), z = qrot(w_[low_(i)].q, (V3){ 0, 0, 1 }); z.y = 0; z = vmul(vunit(z), ROW * size); p.y = me.y; return to_line(me, vsub(p, z), vadd(p, z)); }
static float line_to_line(V3 a, V3 b, V3 me, V3 feet) { float d = 1e9f; for (int i = 0; i <= 2; i++) d = fminf(d, to_line(vlerp(me, feet, i * .5f), a, b)); return d; }
static void catches(V3 me, float dt)
{
    V3 feet = vup(me, -1.4f), l = local(me, shown, syaw);
    float t = act_time(), far = flat(me, shown), up = me.y - shown.y;
    double now = now_s();
    if (phase == COMING) {
        if (act == ARISE && t < .6f) { if (fabsf(l.x) < 40 && fabsf(l.z) < 100 && up < 100 * size) got_me(); else if (far < 240 * size && now > flung_) { flung_ = now + 2; safe_until = fmax(safe_until, now + 1.5); kit_fling(me, shown, mixf(70, 14, far / (240 * size))); } }
        return;
    }
    if (phase != BATTLE) return;
    if (steams()) {                                          // the steam: near his ribs you burn at once, in the cage under him a little later. His spine stays free
        float near = 1e9f;
        for (int c = 0; c < caps_n; c++) if (plank(c)) near = fminf(near, from_cap(c, me, feet, 0));
        int beneath = fabsf(l.x) < 48 && l.z > -112 && l.z < 100 && l.y < 42;
        if (near < 4 || beneath) {
            if (hot <= 0) tell(near < 4 ? "Hot steam! Get away from his ribs" : "Hot steam! Get out from under him");
            hot += dt * (near < 4 ? 1 : .5f);
            buzz(0, .5f, .05f); buzz(1, .5f, .05f);
            if (hot > HOT_FOR) got_me();
        } else hot = fmaxf(0, hot - dt * .7f);
        return;
    }
    hot = fmaxf(0, hot - dt * .7f);
    if (act < 0) {                                           // under his ribs when they come down
        if (up < 8) for (int i = 0; i < GROUPS * 2; i++) if (now - landed[i] < .25 && from_row(i, me) < 2.6f) { got_me(); return; }
        return;
    }
    if (act == STABL || act == STABR) {
        for (int k = 2; k < 4; k++) {
            int i = (act == STABL ? 0 : GROUPS) + k + pick;
            if (t > 1.55f && t < 1.9f && from_ribs(i, me, feet) < 1) { got_me(); return; }
            if (t < STAB_AT || t > STAB_AT + .4f || up > 12) continue;
            float d = from_row(i, me);
            if (d < 8 * size) { got_me(); return; }
            if (d < 36 * size && now > shove_) { shove_ = now + .8; throw_back(me, tip(i), mixf(32, 14, d / (36 * size))); }
        }
    } else if (act == SWEEPL || act == SWEEPR) { if (t > 1.6f && t < 2.4f) for (int k = 1; k < 6; k++) if (from_ribs((act == SWEEPL ? 0 : GROUPS) + k, me, feet) < 1) { got_me(); return; } }
    else if (act == SPIKES) {
        int k = 0;
        while (k < 4 && l.z < spike_end[k]) k++;
        if (l.z > 102 || l.z < -112 || t < spike_at[k] - .03f || t > spike_at[k] + .4f) return;
        for (int c = 0; c < caps_n; c++) if (caps[c].limb == -1 && caps[c].bone <= 6 && from_cap(c, feet, feet, 0) < 5 * size) { got_me(); return; }
    } else if (act == SWING) {
        if (t < 1.5f || t > 2.6f) return;
        for (int c = 0; c < caps_n; c++) if ((caps[c].bone == key[HEAD] || caps[c].bone == key[NECK]) && from_cap(c, me, feet, 0) < 1.2f) { got_me(); return; }
        V3 a = w_[HAIR1].at /* his hair, down to the ground */, b = w_[HAIR2].at, e = bone_point(HAIR2, (V3){ 0, -22 * size, 0 });
        if (up < 14 * size) a.y = b.y = e.y = me.y;          // it whips over the ground, and nobody on the ground gets under it
        if (fminf(line_to_line(a, b, me, feet), line_to_line(b, e, me, feet)) < 6 * size) got_me();
    } else if (act == SCREAM) { if (t > SCREAM_AT && t < SCREAM_AT + .4f && now > flung_ && vdist(me, key_at(HEAD)) < 75 * size) { flung_ = now + 2; kit_fling(me, key_at(HEAD), 45); tell("His scream throws you away!"); } }
    else if (down()) { if (t > 1.2f && t < 2 && up < 14) for (int c = 0; c < caps_n; c++) if ((caps[c].bone == key[HEAD] || caps[c].bone == key[CHEST]) && from_cap(c, me, feet, 0) < .4f) { got_me(); return; } }      // his head comes down on you
}
/// Who stands on his spine or on his ribs goes along with him.
static void rides_along(V3 *me)
{
    if (me->y < shown.y + 3 || !on_ground()) { rides = -1; return; }
    if (rides >= 0) { V3 d = vsub(bone_point(rides, rides_at), rode_at); float l = vlen(d); if (l > 1e-4f && l < 3) { push_me(d); *me = vadd(*me, d); } }
    V3 feet = vup(*me, -1.6f);
    float best = 1.6f;
    rides = -1;
    for (int c = 0; c < caps_n; c++) { float d = from_cap(c, feet, feet, 0); if (d < best) { best = d; rides = caps[c].bone; } }
    if (rides >= 0) { Q4 q = w_[rides].q; rides_at = qrot((Q4){ -q.x, -q.y, -q.z, q.w }, vsub(feet, w_[rides].at)); rode_at = feet; }
}
static int closest(V3 a, V3 b, float *away, V3 *at)
{
    int found = -1;
    *away = 1e9f; *at = a;
    if (playing < 0) return -1;
    for (int c = 0; c < caps_n; c++) { V3 p; float d = from_cap(c, a, b, &p); if (d < *away) { *away = d; found = caps[c].limb; *at = p; } }
    return found;
}
static const char *where_(void) { return steams() ? "The steam is too hot, only his nape counts" : down() ? "Only his nape counts now" : "Only his nape and his ribs count"; }
static void hurt(int limb, float amount, V3 at, int blade)
{
    kit_cut(at, amount);
    if (limb == 2) { tell("His nape! %.0f", down() ? amount : amount * STANDING); buzz(0, 1, .2f); buzz(1, 1, .2f); }
    else if (!blade && !kit_spear_now) tell("%.0f", amount);
    if (am_host) damage(limb, amount, my_actor); else net_msg(1, 0, "found", "iifv", OP_HIT, limb, (double)amount, at);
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
    if (counts(2)) { V3 e = nape(); for (int i = 0; i <= 4; i++) { V3 s = vlerp(a, b, i * .25f); float d = vdist(s, e) - NAPE_WIDE * size; if (d < (found == 2 || d <= 0 ? best : fminf(best, reach))) { best = d; found = 2; *at = s; } } }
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
        if (!blade_in(CUT_FOUNDER, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, limb == 2 ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(limb, force, at, 1);
    }
}
/// A thunder spear went off here: at his nape or at his ribs.
void founder_speared(V3 p, int amount)
{
    float away;
    V3 at;
    if (!(founder_here() && phase == BATTLE) || playing < 0) return;
    if (vdist(p, nape()) <= NAPE_WIDE * size + 3) { hurt(2, amount, p, 0); return; }
    int limb = closest(p, p, &away, &at);
    if (away > 4) return;
    if (limb >= 0 && counts(limb)) hurt(limb, amount, at, 0); else past_(at);
}
/// The bone a hook or a spear sticks in: of the ribs the one whose shape is closest, for their bones are far away from their ends.
float founder_bone(V3 p, int *bone)
{
    float best = 1e9f;
    for (int c = 0; c < caps_n; c++) { float d = fmaxf(0, from_cap(c, p, p, 0)); if (d < best) { best = d; *bone = caps[c].bone; } }
    return best / .3f;                                       // frost_bone() takes .3 of it for the great ones: this one is measured to his skin already
}
int founder_bone_at(int b, V3 *at, Q4 *turn) { if (b < 0 || b >= bones) return 0; *at = w_[b].at; *turn = w_[b].q; return 1; }

void founder_thrown(V3 p, float reach, int amount)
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
int founder_touches(V3 p) { float away; V3 at; if (!founder_here()) return 0; closest(p, p, &away, &at); return away < .5f; }
int founder_aim(V3 from, V3 dir, float far, V3 *out)
{
    float least = .8f;
    int found = 0;
    if (phase != BATTLE || playing < 0) return 0;
    for (int k = 0; k < 11; k++) {                           // his nape, and the ribs that stand on the ground
        int i = k ? (k - 1) / 5 * GROUPS + (k - 1) % 5 + 1 : 0;
        V3 p = k ? vlerp(w_[low_(i)].at, tip(i), .7f) : nape(), w = vsub(p, from);
        if (vlen(w) > far || vdot(vunit(w), dir) < least) continue;
        least = vdot(vunit(w), dir); *out = p; found = 1;
    }
    return found;
}

// ---- splinters of bone ----

static unsigned seed_;
static float roll01(void) { seed_ = seed_ * 1664525u + 1013904223u; return (seed_ >> 16) / 65535.f; }
static Q4 spun(V3 spin, Q4 q, float dt) { float a = vlen(spin) * dt * PI / 360; V3 x = vmul(vunit(spin), sinf(a)); return qmul((Q4){ x.x, x.y, x.z, cosf(a) }, q); }
/// A long pointed piece of bone, so many metres long.
static void *splinter_new(V3 at, float wide)
{
    void *m = il2_held(splinter);
    if (!il2_alive(m)) {
        V3 v[10], n[10];
        float uv[20];
        int t[48], k = 0;
        for (int i = 0; i < 4; i++) {
            float a = i * PI / 2, c = cosf(a), s = sinf(a);
            v[i] = (V3){ c * .075f, -.22f, s * .075f }; v[i + 4] = (V3){ c * .05f, .15f, s * .05f }; n[i] = n[i + 4] = (V3){ c, 0, s };
            uv[i * 2] = uv[i * 2 + 8] = i * .25f; uv[i * 2 + 1] = .1f; uv[i * 2 + 9] = .45f;
            int j = (i + 1) % 4, q[] = { i, i + 4, j, j, i + 4, j + 4, 8, i, j, i + 4, 9, j + 4 };
            memcpy(t + k, q, sizeof q); k += 12;
        }
        v[8] = (V3){ 0, -.5f, 0 }; v[9] = (V3){ 0, .5f, 0 }; n[8] = (V3){ 0, -1, 0 }; n[9] = (V3){ 0, 1, 0 };
        uv[16] = .5f; uv[17] = 0; uv[18] = .5f; uv[19] = .8f;
        if (!(m = mesh_raw(v, n, uv, 10, t, 48))) return 0;
        il2_drop(splinter); splinter = il2_hold(m);
    }
    void *o = thing("DoggoLeveling_Splinter", 0, at, m, picture_of(0));
    if (o) game_scale(go_transform(o), (V3){ wide, wide, wide });
    return o;
}
static int stone_new(V3 at, float wide)
{
    if (stones_n >= STONES) return -1;
    void *o = splinter_new(at, wide);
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
    int i = stones_n < STONES - 9 ? stone_new(at, wide) : -1;
    if (i < 0) return;
    stones[i].way = way; stones[i].spin = vmul(rball(), 360); stones[i].lasts = rnd(2.2f, 3.4f); stones[i].piece = 1;
}
/// The splinters he throws up, and where they come down: the same places on every screen, the numbers come from the seed. The ground glows there from the moment they fly.
static void rains(int seed, V3 from, V3 around, float wide, int many)
{
    seed_ = (unsigned)seed * 2654435761u + 12345u;
    for (int i = 0; i < many; i++) {
        float a = roll01() * 6.2832f, out = i ? sqrtf(roll01()) * wide : 0, time = 2.6f + roll01() * 1.5f, big = 9 + 6 * roll01(), along = (roll01() - .5f) * 130 * size;
        V3 to = vadd(around, (V3){ cosf(a) * out, 0, sinf(a) * out }), start = vadd(from, vmul(ahead(syaw), along));
        int k = stone_new(start, big);
        if (k < 0) continue;
        stones[k].way = vup(vmul(vsub(to, start), 1 / time), 9 * time); stones[k].to = to; stones[k].lasts = time;
    }
    sfx("founrain", from, 1, 260, 1);
}
/// For the host: splinters for everyone.
static void rain(V3 around, float wide, int many)
{
    if (!am_host || stones_n > 30) return;
    around.y = floor_here(around, shown.y);
    int seed = rolls(1 << 20);
    V3 from = vup(key_at(HIPS), 14 * size);
    net_msg(1, 0, "found", "iivvfi", OP_RAIN, seed, from, around, (double)wide, many);
    rains(seed, from, around, wide, many);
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
        if (stones[i].piece) {
            stones[i].q = spun(stones[i].spin, stones[i].q, dt);
            if (t > l) { stone_gone(i); continue; }
            stones[i].way.y -= 20 * dt;
            V3 q = vadd(stones[i].from, vmul(stones[i].way, dt));
            if (q.y < shown.y + wide * .08f && stones[i].way.y < 0) { q.y = shown.y + wide * .08f; stones[i].way = (V3){ stones[i].way.x * .45f, stones[i].way.y * -.28f, stones[i].way.z * .45f }; stones[i].spin = vmul(stones[i].spin, .4f); }
            stones[i].from = q;
            if (tr) game_place(tr, vup(q, -fmaxf(0, (t - l + .5f) * 2 * wide)), stones[i].q);
            continue;
        }
        V3 to = stones[i].to, p = vup(vadd(stones[i].from, vmul(stones[i].way, u)), -9 * u * u), v = vup(stones[i].way, -18 * u);
        if (tr) game_place(tr, p, qmul(qlook(v), qturn(90, 0, 0)));
        if (have && t < l && to_line(p, me, vup(me, -1.4f)) < wide * .12f + .7f) { got_me(); if (!phase || i >= stones_n) return; }
        if (now > stones[i].next) {                          // the place it falls on glows, more and more
            float k = u / l;
            stones[i].next = now + .17;
            glow(vup(to, .8f), .28f, 9 - 2 * k, 8 - 2 * k, 0xFF502000u | (unsigned)(70 + 170 * k));
            if (v.y < 0) air_smoke(vsub(p, vmul(vunit(v), wide * .4f)), vmul(v, .1f), wide * .35f, .8f, WHITE_);
        }
        if (t < l) continue;
        stone_gone(i);
        if (have) { float d = vdist(me, to); if (d < 5.5f) got_me(); else if (d < 14) throw_back(me, to, 13); }
        for (int k = quality_much(3); k > 0; k--) splits(vup(vadd(to, vmul(rball(), 1.5f)), 1.5f), vup(vmul(rball(), 10), rnd(8, 14)), wide * rnd(.16f, .35f));
        dust(to, 14, 6); ape_torn(to, 1);
        sfx(i % 2 ? "founstab" : "crash", to, 1, 80, rnd(1.15f, 1.5f));
        if (am_host) ruins_smash(to, 6, 3);
    }
}

void founder_files(void) { if (!ok) founder_init(); }     // Doggo Bosses came while the game runs
void founder_init(void)
{
    if (!files()) return;
    ok = unpack();
    if (!ok) { say("the Eren Founding Titan's packs are broken"); return; }
    if (!(ok = skin_init())) say("the Eren Founding Titan: this game has no skin on bones");
}

// ---- every frame ----

static void quake(V3 p, float far) { p.y = shown.y; wave(p, 0, far, 0); }
static const char *creak(void) { return rolls(2) ? "founcreak1" : "founcreak2"; }
/// His ribs come down one after another, and break what is under them.
static void steps(double t)
{
    for (int i = 0; i < GROUPS * 2; i++) {
        if (i % GROUPS == 0 || i % GROUPS == GROUPS - 1) continue;       // the first and the last ones hang in the air
        V3 p = tip(i);
        float high = (p.y - shown.y) / size;
        if (high > 3) up_[i] = 1;
        if (!up_[i] || high > .9f) continue;
        up_[i] = 0; landed[i] = t; p.y = shown.y + .4f;
        dust(p, 11 * size, 4);
        if (t > next_step) { next_step = t + .16; sfx("founstep", p, .9f, 170, rnd(.85f, 1.15f)); }
        if (am_host) ruins_smash(vup(p, 3), 17 * size, 5);
    }
    if (am_host && t > next_crush) { next_crush = t + .4; crush++; ruins_smash(vup(around_(shown, syaw, 0, (crush % 7 - 3) * 32), 3), 34 * size, 5); }      // and what his spine and his cage run over
}
static void looks(void)
{
    double now = now_s();
    float t = act_time();
    if (act == ARISE) {
        if (cue(0, 0) && phase == COMING) {
            sfx("blast", shown, 1, 400, .4f); sfx("rumble", shown, 1, 400, .5f);
            for (int k = -1; k < 2; k++) { V3 p = around_(shown, syaw, 0, 82 * k); bolt(p); dust(p, 60 * size, 18); debris(p, 10, 22); if (am_host) for (int i = 1; i < 4; i++) ruins_smash(vup(p, 4), 25 * i * size, 8); }
        }
        if (t < 3 && now > next_puff) { next_puff = now + .13; V3 p = around_(shown, syaw, rnd(-60, 60), rnd(-115, 115)); air_smoke(vup(p, 4), (V3){ 0, 9, 0 }, 38 * size, 2.6f, rolls(2) ? WHITE_ : EARTH_); if (!rolls(6)) bolt(p); }
        if (cue(1, 2.4)) speaks(V_ROAR);
    }
    if (act == STABL || act == STABR) {
        int i = (act == STABL ? 0 : GROUPS) + 2 + pick;
        if (cue(0, .05)) sfx(creak(), tip(i), 1, 160, 1.1f);
        if (t < STAB_AT && now > next_puff) {                // the ground glows where they will come down
            next_puff = now + .13;
            for (int k = 0; k < 2; k++) glow(vup(around_(shown, syaw, act == STABL ? -61 : 61, 47.5f - 29 * (pick + 1) + (k ? -14.5f : 14.5f) + rnd(-ROW, ROW)), 1), .32f, 12 * size, 10 * size, 0xFF502000u | (unsigned)(60 + 80 * t));
        }
        if (cue(1, 1.5)) sfx("coloswing", tip(i), 1, 190, .8f);
        if (cue(2, STAB_AT)) for (int k = 0; k < 2; k++) { V3 p = tip(i + k); p.y = shown.y + .5f; if (!k) sfx("founstab", p, 1, 260, rnd(.9f, 1.05f)); dust(p, 24 * size, 10); debris(p, 8, 16); ape_torn(p, 1.8f); quake(p, 75 * size); if (am_host) ruins_smash(vup(p, 2), 18 * size, 8); }
    }
    if (act == SWEEPL || act == SWEEPR) {
        int g = act == SWEEPL ? 0 : GROUPS;
        if (cue(0, .05)) sfx(creak(), tip(g + 3), 1, 180, .9f);
        if (t < 1.5f && now > next_puff) { next_puff = now + .13; V3 p = tip(g + 1 + rolls(5)); p.y = shown.y + 1; air_smoke(p, (V3){ 0, 3, 0 }, 9 * size, 1, EARTH_); }
        if (cue(1, 1.5)) sfx("coloswing", tip(g + 2), 1, 220, .65f);
        if (t > 1.6f && t < 2.4f && now > next_puff) { next_puff = now + .06; V3 p = tip(g + 1 + crush++ % 5); p.y = shown.y + 1; air_smoke(p, vup(vmul(ahead(syaw), -22), 4), 18 * size, 1.5f, rolls(3) ? EARTH_ : ASH_); if (am_host) ruins_smash(vup(p, 2), 16 * size, 5); }
    }
    if (act == SPIKES) {
        static const signed char near[5] = { 2, 1, 0, 4, 5 };        // the bone of the spine at each stretch
        if (cue(0, .05)) sfx("founcreak1", w_[4].at, 1, 200, 1.25f);
        for (int k = 0; k < 5; k++) {
            V3 p = around_(shown, syaw, 0, 80 - 41 * k);
            p.y = w_[near[k]].at.y + 3 * size;
            if (t > spike_at[k] - 1.25f && t < spike_at[k] && now > next_puff) { next_puff = now + .05; glow(vadd(p, vmul(ahead(syaw), rnd(-19, 19) * size)), .32f, 7, 6, 0xFF502000u | (unsigned)(60 + 150 * (1 - (spike_at[k] - t) / 1.25f))); }
            if (cue(4 + k, spike_at[k])) sfx("founspike", p, 1, 130, .9f + .06f * k);
        }
    }
    if (act == SWING) {
        if (cue(0, .05)) speaks(V_CREAK);
        if (cue(1, 1.45)) sfx("coloswing", key_at(HEAD), 1, 240, .9f);
        if (t > 1.6f && t < 2.5f && now > next_puff) { next_puff = now + .06; V3 p = bone_point(HAIR2, (V3){ 0, -18 * size, 0 }); p.y = shown.y + 1; air_smoke(p, (V3){ 0, 4, 0 }, 15 * size, 1.4f, EARTH_); if (am_host) ruins_smash(vup(p, 2), 15 * size, 5); }
    }
    if (act == RAIN) {
        V3 h, p = around_(shown, yaw, 0, 170);
        if (cue(0, .05)) sfx("founcreak2", key_at(HIPS), 1, 220, .85f);
        if (am_host && cue(1, RAIN_AT)) rain(head_of(target, &h) ? h : p, 42, mad() ? 16 : 12);
        if (am_host && cue(2, RAIN_AGAIN)) { for (int i = 0, n = 0; i < people_n; i++) if (head_of(people[i].actor, &h) && !in_arena(h) && flat(h, pos) < 420 && !rolls(++n)) p = h; rain(p, 55, mad() ? 14 : 9); }      // and at anybody
    }
    if (act == SCREAM) {
        if (cue(0, .05)) sfx("founcreak1", key_at(HEAD), 1, 200, .8f);
        if (cue(1, SCREAM_AT)) { V3 p = key_at(HEAD); speaks(V_ROAR); for (int i = quality_much(14); i > 0; i--) { V3 d = vunit(rball()); air_smoke(vadd(p, vmul(d, 6)), vmul(d, 42), 12, 1.2f, WHITE_); } quake(p, 150 * size); dust((V3){ p.x, shown.y, p.z }, 40, 12); }
    }
    if (down()) {                                            // he falls
        if (cue(0, .1)) sfx("founcreak2", shown, 1, 260, .7f);
        if (cue(1, 1.9)) { sfx("coloslam1", shown, 1, 300, .7f); for (int k = 0; k < 5; k++) { V3 p = tip((act == DOWNL ? 0 : GROUPS) + 1 + k); p.y = shown.y + .5f; dust(p, 34 * size, 7); debris(p, 4, 14); if (am_host) ruins_smash(vup(p, 2), 22 * size, 8); } }
    }
    if (act == KILLED) {
        for (int k = 0; k < GROUPS; k++) if (cue(2 + k, drops[k] + .7)) for (int s = 0; s < 2; s++) {      // one group of ribs after another
            int i = s * GROUPS + k;
            V3 p = tip(i);
            p.y = shown.y + 1;
            if (!s) sfx(k % 2 ? "coloslam2" : "founstab", p, 1, 260, .75f + .05f * k);
            dust(p, 32 * size, 8);
            for (int n = quality_much(3); n > 0; n--) splits(vlerp(w_[low_(i)].at, p, rnd(0, 1)), vup(vmul(rball(), 9), 7), rnd(5, 11) * size);
        }
        if (cue(10, 3.75)) { sfx("coloslam1", shown, 1, 340, .55f); sfx("rumble", shown, 1, 340, .6f); for (int k = -2; k < 3; k++) dust(around_(shown, syaw, 0, 45 * k), 50 * size, 10); }
    }
    if (steams() || (act == STEAM && t < STEAM_AT)) {
        if (now > next_puff) { next_puff = now + (steams() ? .08 : .2); cloud(steams() ? 6 : 3); }
        if (now > hiss_at) { hiss_at = now + 1.1; sfx("flame", vup(shown, 30), 1, 240, steams() ? .5f : .8f); }
    } else if (now > next_puff && (act < 0 || (act == KILLED && t > 4))) { next_puff = now + (phase == ENDED ? .08 : .5); cloud(phase == ENDED ? 5 : 1); }
    if (playing == WALK || playing == TURN) steps(now); else memset(up_, 0, sizeof up_);
}
void founder_tick(float dt)
{
    if (phase > OFF && phase < ENDED) kit_left[KIT_FOUNDER] = phase == COMING ? 1 : part01;
    double t = now_s();
    V3 me = { 0, 0, 0 };
    if (!in_room) { if (phase) remove_him(); return; }
    if (!phase || dt <= 0) return;
    if (!game_player()) { clear(); return; }                 // a new level
    if (am_host && founder_here()) lead(dt); else if (founder_here() && t - heard > 12) { remove_him(); return; }
    if (phase == ENDED && (kit_going(&passage) ? kit_gone(&passage) : t - phase_at > OVER_FOR)) { remove_him(); return; }
    int have = my_head(&me, 0);
    if (vdist(shown, pos) > 60) { shown = pos; syaw = yaw; }
    shown = vlerp(shown, pos, 1 - expf(-6 * dt));
    syaw += angle_to(syaw, yaw) * (1 - expf(-5 * dt));
    if (playing < 0) pose(0);
    if (!build()) return;
    pose(dt);
    V3 seen;
    if (!(hunting && target >= 0 && head_of(target, &seen))) seen = vadd((V3){ shown.x, key_at(HEAD).y, shown.z }, vmul(ahead(syaw), 260));
    kit_life(&life, (KitBone *)w_, rest, bones, shown, syaw, key[CHEST], key[NECK], key[HEAD], seen, act < 0 || (act >= STABL && act <= SWEEPR) ? .7f : 0, 0, 4.5f, dt);
    if (phase == COMING && kit_new(&passage) && t - phase_at < 1.5) kit_come(&passage, KIT_FOUNDER, shown);
    draw();
    kit_steam(&passage, KIT_FOUNDER, (KitBone *)w_, bones, shown, phase == ENDED && !kit_going(&passage) ? (float)(t - phase_at) : -1, OVER_FOR);
    looks();
    stones_tick(me, have && !inside(), dt);
    if (!phase) return;
    waves_tick(me, have && !inside());
    if (vlen(shoved) > .5f && have && !inside()) { push_me(vmul(shoved, dt)); shoved = vmul(shoved, expf(-2.4f * dt)); } else shoved = (V3){ 0, 0, 0 };
    kit_follow(SAYS, key_at(HEAD));
    if (!founder_here() || !have || inside()) { rides = -1; return; }
    catches(me, dt);
    if (!founder_here()) return;
    rides_along(&me);
    blades();
}
