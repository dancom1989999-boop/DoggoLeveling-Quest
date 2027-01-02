// The Jaw Titan: one boss, two titans. The host picks in the menu who comes: Porco or Falco. The models are by HiGuys920 (Sketchfab, licence CC BY 4.0, "AoT 4 - Porco Galliard
// Jaw Titan" and "AoT 4 - Falco Jaw Titan"), with a new skeleton, mouth, pictures and moves made for this mod.
// How they fight, the numbers and the messages: the same as JawTitan.cs of the PC mod, change them only in both. The host moves him and counts. Every player's own game says
// whether he got that player, and what that player's blades hit.
#include "records.h"
#include "bosspak.h"
#include "ape.h"
#include "arena.h"
#include "beasts.h"
#include "config.h"
#include "forest.h"
#include "frost.h"
#include "game.h"
#include "games.h"
#include "jaw.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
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
static const unsigned char *porco_pak, *porco_pak_end, *falco_pak, *falco_pak_end, *jawtex_bin, *jawtex_bin_end;
static int files(void) { porco_pak = bosspak_file("porco.pak", &porco_pak_end); falco_pak = bosspak_file("falco.pak", &falco_pak_end); jawtex_bin = bosspak_file("jawtex.bin", &jawtex_bin_end); return porco_pak && falco_pak && jawtex_bin; }

enum { PORCO, FALCO };
enum { REST, GUARD, WALK, RUN, CLING, CLIMB, LEAP, AIR, LAND, BITE, CLAWL, CLAWR, FLURRY, POUNCE, ROAR, DOWN, KILLED, SHIELD, SWINGL, SWINGR /* that hand holds on to what he goes around */, AIRBITE, MOVES };
#define FALCOS 18                                            // moves of the other one
enum { FLY = 3, GLIDE, HOVER, TAKEOFF, FLAND, DIVE, TALONS, SCREECH, GUST, CLAW, FBITE, FALLING };
enum { OFF, COMING, BATTLE, ENDED };
enum { GROUND, PATH, HANGS, FLIES };                         // where he is
enum { PLEAP, PATTACK, PFALL, PUP, PLAND, PTHROUGH };        // what kind of way through the air. The last: Porco, he bites in the middle of it
enum { OP_STATE, OP_HIT, OP_GONE, OP_VOICE };
enum { HIPS, HEAD, LARM, RARM, LFORE, RFORE, LHAND, RHAND, LUPLEG, RUPLEG, LLEG, RLEG, LFOOT, RFOOT, CHEST, NECK };
enum { V_ROAR, V_HURT, V_KILL, V_GROWL, VOICES };
enum { WALKS = 1, RUNS = 2, WILD = 4, HOVERS = 8 };
#define HEALTH 4000
#define WORN_PORCO 2500
#define WORN_FALCO 2200
#define KNOCK 300                                            // such a cut takes Porco out of the air
#define NAPE_FROM 1.5f
#define NAPE_TO 8.f
#define SAFE 5
#define FORGETS 260
#define HANGS_OFF 1.2f
#define HIT .34f                                             // in POUNCE his feet are down and his teeth shut, in AIRBITE they shut
static const char *const who_[2] = { "Porco", "Falco" };
static const float lasts[2][MOVES] = { { 0, 0, 0, 0, 0, 0, .7f, 0, .6f, 1.1f, 1, 1, 2.6f, 1.25f, 3, 10, 1e9f, 0 }, { 0, 0, 0, 0, 0, 0, 1.2f, 1.2f, 0, 1.2f, 2.5f, 2.4f, 1.6f, 1.1f, 0, 10, 1e9f, 0 } };
// when a blow gets you: what of him, from when to when, how close
static const struct { int kind, move, with; float from, to, wide; } blows[] = {
    { 0, BITE, HEAD, .34f, .5f, 1.8f }, { 0, CLAWL, LHAND, .36f, .54f, 1.8f }, { 0, CLAWR, RHAND, .36f, .54f, 1.8f }, { 0, FLURRY, RHAND, .42f, .58f, 1.8f }, { 0, FLURRY, LHAND, .7f, .86f, 1.8f }, { 0, FLURRY, RHAND, .98f, 1.14f, 1.8f }, { 0, FLURRY, LHAND, 1.26f, 1.42f, 1.8f },
    { 0, FLURRY, HEAD, 1.76f, 1.92f, 1.8f }, { 0, POUNCE, LHAND, .14f, .44f, 1.8f }, { 0, POUNCE, RHAND, .14f, .44f, 1.8f }, { 0, POUNCE, HEAD, .28f, .5f, 2.3f }, { 0, POUNCE, HEAD, .7f, .86f, 1.9f },
    { 1, CLAW, RHAND, .37f, .55f, 1.8f }, { 1, CLAW, LHAND, .86f, 1.04f, 1.8f }, { 1, FBITE, HEAD, .36f, .56f, 2.2f },
};
static const float gust_at[3] = { .45f, 1.07f, 1.7f };

// ---- what is in the packs ----

#define BONES 60
#define NUMBERS 27
#define PARTS 3                                              // body, face, hair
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


static int kind, had = -1;
static int unpack(void)
{
    if (!porco_pak) return 0;                                   // Doggo Bosses is not here
    if (had == kind) return 1;
    const unsigned char *b = kind ? falco_pak : porco_pak, *p = b + 4, *end = kind ? falco_pak_end : porco_pak_end;
#define INT4() (p += 4, *(const int *)(p - 4))
    if (memcmp(b, "ERN1", 4)) return 0;
    bones = INT4(); rest = (const Rest *)p; p += bones * sizeof(Rest);
    key = (const int *)p; p += 64;
    caps_n = INT4(); caps = (const Cap *)p; p += caps_n * sizeof(Cap);
    nape_ = *(const V3 *)p; p += 12;
    int n = INT4(); fps = INT4();
    if (bones > BONES || n < (kind == PORCO ? MOVES : FALCOS) || caps_n > CAPS) return 0;
    for (int i = 0; i < n; i++) { Move m; m.n = INT4(); m.ends = *(const float *)p; p += 4; m.loop = INT4(); m.f = p; p += m.n * (20 + bones * 8); if (i < MOVES) moves[i] = m; }
    verts_n = INT4(); verts = (const Vert *)p; p += verts_n * sizeof(Vert);
    binds = (const Mat *)p; p += bones * sizeof(Mat);
    for (int i = 0; i < PARTS; i++) { tris[i].n = INT4(); tris[i].t = (const uint16_t *)p; p += (tris[i].n + tris[i].n % 2) * 2; }
    if (p != end) return 0;
    had = kind;
    return 1;
}

// ---- how it stands ----

static int phase, act = -1, flags, target = -1, cues, hunting, leads, soon, ok, mode, way, attacks, angry_at;
static double phase_at, act_at, heard, next_send, next_full, quiet, next_attack, next_target, next_trick, next_way, last_hurt, safe_from, next_grunt, way_at, lands_at, hangs_to, angry_until;
static float health, most_, part01, worn, yaw, way_for, turn_around = 1, turn_to;
static V3 pos, home, roam, wa, wc, wb;                       // wa wc wb: the curve he flies along. Everyone goes along it by his own clock
// what I see
static uint32_t root, joint[CAPS], bone_go[BONES] /* their Transforms */, look_mat[PARTS], look_tex[PARTS], bump_tex[2], skin_r, mesh_;
static V3 shown, hip_now, hip_was, shoved;
static float syaw, goes, move_time, blend_for, old_time;
static double blend_at, safe_until, next_thrown, shove_, next_step, next_wind;
static int playing = -1, before = -1;
static Q4 q_now[BONES], q_was[BONES];
static int used[BONES], used_n;
static struct { V3 at; Q4 q; } w_[BONES];
static Voice says_[2] = { { { { "porroar" }, { "porhurt1", "porhurt2", "porhurt3" }, { "porkill" }, { "porgrowl1", "porgrowl2" } }, { 1, .85f, .95f, 1 } }, { { { "falroar" }, { "falhurt1", "falhurt2", "falhurt3" }, { "falkill" }, { "falcall1", "falcall2" } }, { 1, .85f, .95f, .9f } } };
#define SAYS (&says_[kind])
static Life life;
static Passage passage;
static float drawn_big;

int jaw_here(void) { return phase > OFF && phase < ENDED; }
V3  jaw_at(void) { return shown; }
int jaw_picked(void) { return pr_get("set_jaw") == 1; }
const char *jaw_who(void) { return who_[jaw_picked()]; }
void jaw_next(void) { pr_put("set_jaw", !jaw_picked()); }
static int down(void) { return act == DOWN; }
static int mad(void) { return part01 < .5f; }
static float act_time(void) { return (float)(now_s() - act_at); }
static int nape_open(void) { return phase == BATTLE && down() && act_time() > NAPE_FROM && act_time() < NAPE_TO; }
static int hard_(void) { return hard_of(15); }                // the normal one is slower, waits longer, growls before he leaps and leaps to where you are, not to where you will be
static float quick(void) { return (hard_() ? 1 : .85f) * (mad() ? 1.25f : 1); }
static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static float towards(float a, float b, float step) { float d = angle_to(a, b); return a + clampf(d, -step, step); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 bone_point(int b, V3 p) { return vadd(w_[b].at, qrot(w_[b].q, p)); }
static V3 key_at(int k) { return w_[key[k]].at; }
static V3 nape(void) { return bone_point(key[NECK], nape_); }
static V3 curve(float u) { return vlerp(vlerp(wa, wc, u), vlerp(wc, wb, u), u); }
static float along(void) { return clamp01((float)(now_s() - way_at) / fmaxf(.05f, way_for)); }
static int rolls(int n) { return rand() % n; }
static void announce(const char *how, ...) { char b[160]; va_list v; va_start(v, how); vsnprintf(b, sizeof b, how, v); va_end(v); frost_announce(b); }

void jaw_again(void)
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
    jaw_again();
    kit_hush(SAYS);
    memset(&life, 0, sizeof life); memset(&passage, 0, sizeof passage); drawn_big = 0;
    phase = OFF; act = playing = -1; flags = leads = hunting = mode = 0;
    shoved = (V3){ 0, 0, 0 };
}
static void remove_him(void) { clear(); quiet = now_s() + 2; }

const char *jaw_status(void)
{
    static char s[200];
    if (phase == COMING) snprintf(s, sizeof s, "The Jaw Titan (%s) is coming!", who_[kind]);
    else if (phase != BATTLE) return "He is not here.";
    else snprintf(s, sizeof s, "Jaw Titan (%s): his nape %d%%. %s", who_[kind], (int)ceilf(part01 * 100), down() ? "He is down! Cut his nape!" : kind == PORCO ? mode == GROUND ? "Cut his arms and legs. His mask is too hard." : "Cut him now, and he falls!" : mode == GROUND ? "He is on the ground. Cut his wings and legs!" : "Cut his wings, and he crashes.");
    return s;
}

// ---- the host ----

static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }
static void doit(int what) { act = what; act_at = now_s(); cues = 0; soon = 1; }
static void speaks(int what);
static void say_voice(int what) { net_msg(1, 0, "jaw", "ii", OP_VOICE, what); speaks(what); }
static void send_state(int sure)
{
    double t = now_s();
    soon = 0; next_send = t + .125; heard = t;
    float f[NUMBERS] = { kind, phase, pos.x, pos.y, pos.z, yaw, act, act >= 0 ? (float)(t - act_at) : 0, part01, flags, hunting ? target : -1, mode, way, wa.x, wa.y, wa.z, wc.x, wc.y, wc.z, wb.x, wb.y, wb.z, (float)clampf((float)(t - way_at), 0, 1e6f), way_for, worn, (float)(t - phase_at), most_ };
    net_msg(sure, 0, "jaw", "iF", OP_STATE, f, NUMBERS);
}
void jaw_summon(V3 where)
{
    if (!ok || now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    remove_him();
    kind = jaw_picked();
    if (!unpack()) { note("Not now. Try again in a moment"); return; }
    quiet = 0; leads = 1;
    home = pos = shown = where;
    yaw = syaw = boss_facing();
    ways_who = 5; ways_clear();
    most_ = health = HEALTH * frost_crowd(15);
    part01 = 1; worn = 0; target = -1; last_hurt = -100; next_way = safe_from = 0; attacks = 0; angry_until = 0;
    next_attack = next_trick = now_s() + 5;
    next(COMING); mode = GROUND;
    doit(kind == PORCO ? ROAR : SCREECH);
    send_state(1);
    announce("Lightning! The Jaw Titan is here: %s!", who_[kind]);
}
static void escapes(void) { if (!jaw_here() || !root) { remove_him(); return; } tell("The Jaw Titan is leaving!"); if (mode == PATH) { float y; mode = GROUND; pos = shown; if (ground(vup(pos, 2), 60, pos.y, &y)) pos.y = y; } phase = ENDED; phase_at = now_s(); act = -1; flags = leads = 0; kit_go(&passage, 2, shown); }
void jaw_dismiss(void) { if (!am_host || !phase) return; net_msg(1, 0, "jaw", "ii", OP_GONE, 0); escapes(); }
void jaw_weaken(int percent)
{
    if (!am_host || phase != BATTLE) { note("Not now: he can't be hurt"); return; }
    health = fmaxf(1, health * (100 - percent) / 100);
    part01 = health / most_; soon = 1;
    note("The Jaw Titan lost %d%% of his health", percent);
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
static void go(int what, V3 to, V3 bend, float seconds)
{
    mode = PATH; way = what; wa = pos; wc = bend; wb = to; way_at = now_s(); way_for = seconds; act = -1; cues = 0;
    if (flat(to, pos) > 1) yaw = yaw_of(vsub(to, pos));
    send_state(1);
}
/// A jump from here to there, over the middle.
static void jump(int what, V3 to, float speed) { float far = vdist(pos, to); go(what, to, vup(vlerp(pos, to, .5f), clampf(far * .35f, 4, 16)), clampf(far / speed, .6f, 2.2f)); }
/// He fits through on this curve: his middle and both his sides. until: how much of it, because at the end there may be the trunk he goes to.
static int fits(V3 a, V3 c, V3 b, float until)
{
    V3 side = { b.z - a.z, 0, a.x - b.x }, hit, n;
    side = vlen(side) < .1f ? (V3){ 1, 0, 0 } : vunit(side);
    float wide = kind == PORCO ? 1.3f : 3.2f;
    for (int s = -1; s <= 1; s++) {
        V3 was = vup(vadd(a, vmul(side, s * wide * .4f)), 2.6f);
        for (int i = 1; i <= 6; i++) {
            float u = until * i / 6;
            V3 p = vup(vadd(vlerp(vlerp(a, c, u), vlerp(c, b, u), u), vmul(side, s * wide)), 2.6f);
            if (titans_solid(was, p, &hit, &n)) return 0;
            was = p;
        }
    }
    return 1;
}
/// A free way from here to there: over the middle, higher, or around what stands there, on this side or on that.
static int free_way(V3 a, V3 b, float until, V3 *bend)
{
    float far = vdist(a, b), up = clampf(far * .3f, 3, 13);
    V3 m = vlerp(a, b, .5f), side = { b.z - a.z, 0, a.x - b.x };
    side = vlen(side) < .1f ? (V3){ 1, 0, 0 } : vunit(side);
    int s = rolls(2) * 2 - 1;
    *bend = vup(m, up);
    if (fits(a, *bend, b, until)) return 1;
    for (int i = 0; i < 4; i++) { *bend = vup(vadd(m, vmul(side, s * (i % 2 ? -1 : 1) * clampf(far * (i < 2 ? .45f : .85f), 7, 34))), up * .8f); if (fits(a, *bend, b, until)) return 1; }
    *bend = vup(m, up + 14);
    return fits(a, *bend, b, until);
}
// whom he looks at, and how that one moves: he leaps to where you will be
static int seen_ = -1, links;
static V3 seen_at, seen_goes;
static double seen_when;
static float pace_;
static void watch(V3 head)
{
    double t = now_s();
    float d = (float)(t - seen_when);
    if (seen_ != target || d > 1) { seen_ = target; seen_goes = (V3){ 0, 0, 0 }; seen_at = head; seen_when = t; return; }
    if (d < .1f) return;
    V3 v = vmul(vsub(head, seen_at), 1 / d);
    if (vlen(v) > 30) v = vmul(v, 30 / vlen(v));
    seen_goes = vlerp(seen_goes, v, .4f); seen_at = head; seen_when = t;
}
/// At somebody. Porco comes down right in front of him and bites as he lands, or bites on the way if he is up in the air. Falco goes through with his claws. 0: there is no free way.
static int attack(V3 head, float speed)
{
    float soon_ = clampf(vdist(pos, head) / speed, 0, 1.2f);
    V3 at = vup(vadd(head, vmul((V3){ seen_goes.x, seen_goes.y * .4f, seen_goes.z }, soon_ * (hard_() ? .6f : 0))), -.4f), dir = vsub(at, pos), end, mid, c;
    dir.y = 0;
    dir = vlen(dir) < 1 ? ahead(yaw) : vunit(dir);
    if (kind == PORCO) {
        V3 stands = vsub(at, vmul(dir, 3.75f));
        float fl = floor_here(stands, at.y - 1.2f);
        if (at.y - fl < 5) {
            stands.y = fl;
            if (!free_way(pos, stands, .95f, &c)) return 0;
            go(PATTACK, stands, c, clampf((vdist(pos, c) + vdist(c, stands) + vdist(pos, stands)) * .5f / speed, .5f, 2.2f));
            return 1;
        }
    }
    end = vadd(at, vmul(dir, kind == PORCO ? 8 : 26));
    float low = floor_here(end, at.y - 1.6f);
    end.y = kind == PORCO ? low : fmaxf(low + 14, at.y + 12);
    mid = vup(vsub(at, vmul(dir, kind == PORCO ? 4.4f : 0)), kind == PORCO ? -3.5f : -5);      // that is where his feet are when his mouth or his claws are at you
    c = vsub(vmul(mid, 2), vlerp(pos, end, .5f));
    if (!fits(pos, c, end, .95f)) return 0;
    go(kind == PORCO ? PTHROUGH : PATTACK, end, c, clampf((vdist(pos, mid) + vdist(mid, end)) / speed, .7f, 2.6f));
    return 1;
}
static void falls(void)
{
    worn = 0;
    say_voice(V_HURT);
    announce("He is down! Cut his nape!");
    if (mode == GROUND) { doit(DOWN); send_state(1); return; }
    V3 to = vadd(pos, vmul(ahead(yaw), 3));
    to.y = floor_here(to, pos.y - 10);
    go(PFALL, to, vup(vlerp(pos, to, .5f), 2), clampf(sqrtf(fmaxf(.5f, pos.y - to.y) / 12), .4f, 1.8f));
}
static float wait_(float a, float b) { return rnd(a, b) * (hard_() ? 1 : 1.9f) / quick(); }
/// A trunk or a wall to hold on to: all around, not too far, with a free way to it, and best with a free way from it to you. He ends up high on it, with his face to it.
static int perch(V3 near, V3 *at, float *turn, V3 *bend)
{
    int from = rolls(36), tries = 0, any = 0;
    float high = mode == HANGS ? rnd(-3, 6) : rnd(11, 19);
    for (int i = 0; i < 36 && tries < 7; i++) {
        V3 d = ahead((from + i * 7) % 36 * 10.f), a = vup(pos, high), hit, n, h2, n2;
        if (!titans_solid(a, vadd(a, vmul(d, 90)), &hit, &n) || vdist(a, hit) < 9 || fabsf(n.y) > .4f) continue;
        V3 b = vup(a, -5), p, w, w2;
        if (!titans_solid(b, vadd(b, vmul(d, vdist(a, hit) + 3)), &h2, &n2) || flat(hit, near) > 75 || flat(hit, near) < 8) continue;
        p = vup(vadd(hit, vmul(n, HANGS_OFF)), -5); tries++;
        if (!free_way(pos, p, .8f, &w)) continue;
        int good = free_way(p, vup(vadd(near, vmul(vunit(vsub(p, near)), 3)), -1.5f), .9f, &w2);
        if (any && !good) continue;
        any = 1; *at = p; *bend = w; *turn = yaw_of(vmul(n, -1));
        if (good) return 1;
    }
    return any;
}
/// Up something, and from there at you.
static int climbs(V3 head, double t)
{
    V3 at, bend;
    if (!perch(head, &at, &turn_to, &bend)) return 0;
    hangs_to = t + 60;
    go(PLEAP, at, bend, clampf((vdist(pos, bend) + vdist(bend, at) + vdist(pos, at)) * .5f / (31 * quick()), .5f, 2.2f));
    hangs_to = t + way_for + wait_(.35f, .8f);
    if (!hard_()) say_voice(V_ROAR);                         // you hear when he goes up, and he looks at you for a moment
    return 1;
}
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
    V3 d = vsub(gone(act, b), gone(act, fmaxf(0, b - dt)));
    if (vlen(d) > 1e-4f) pos = ways_step(pos, vadd(pos, qrot(qturn(0, yaw, 0), d)));
}
static void arrives(double t)
{
    int what = way;
    act = -1; soon = 1;
    if (what == PFALL) { mode = GROUND; doit(DOWN); return; }
    if (kind == PORCO) {
        if (what == PLEAP && hangs_to > t) { mode = HANGS; yaw = turn_to; say_voice(V_GROWL); return; }
        mode = GROUND;
        if (what == PATTACK) { doit(POUNCE); act_at = t - HIT; } else doit(LAND);      // his teeth are shut now: he began to bite in the air
        next_attack = t + (what == PATTACK ? 1 : .65); links = 0;
        if (rolls(100) < (!hard_() ? 0 : mad() ? 60 : 25)) next_trick = t + 1.1;
        return;
    }
    if (what == PLAND) { mode = GROUND; lands_at = t + 9; next_attack = t + .8; return; }
    mode = FLIES;
}
static void find(double t)
{
    if (t < next_target) return;
    next_target = t + 1;
    float whole = HEALTH * frost_crowd(15), near = 1e9f;
    if (health > 0 && fabsf(whole - most_) > 1) { health = fmaxf(1, health * whole / most_); most_ = whole; soon = 1; }
    target = -1;
    for (int i = 0; i < people_n; i++) {
        V3 h;
        if (!(people[i].mine || people[i].has_mod) || !head_of(people[i].actor, &h) || in_arena(h) || (people[i].mine && dead_or_grabbed())) continue;
        float d = flat(h, pos) - (people[i].actor == angry_at && t < angry_until ? 40 : 0);
        if (d < near) { near = d; target = people[i].actor; }
    }
    hunting = target >= 0 && (near < FORGETS || t < last_hurt + 10);
}
static void runs_(V3 to, float far, float speed, float stop, float dt)
{
    int around;
    float want = far > 25 ? ways_steer(pos, ways_corner(5, pos, to), &around) : yaw_of(vsub(to, pos));
    yaw = towards(yaw, want, 230 * dt);
    float off = fabsf(angle_to(yaw, want));
    if (far < stop || (kind == FALCO && off > 70)) { pace_ = 0; return; }
    int runs = speed > 12 && far > (pace_ > 12 ? 9 : 13);
    float most = (runs ? speed : kind == PORCO ? 8 : 6.5f) * quick() * (off > 70 ? .25f : off > 35 ? .6f : 1);      // he slows down for a sharp corner
    pace_ += clampf(most - pace_, -60 * dt, 34 * dt);
    flags |= WALKS | (runs && pace_ > 11 ? RUNS : 0);
    float step = fminf(pace_, far - stop + 2) * dt;
    pos = forest_around(ways_step(pos, vadd(pos, vmul(ahead(yaw), step))), to, 2.4f, step);
}
static void roams(double t, float dt, float speed)
{
    if (act >= 0) return;
    if (t > next_way) { next_way = t + 15; roam = vadd(home, (V3){ rnd(-90, 90), 0, rnd(-90, 90) }); }
    float far = flat(roam, pos);
    if (far > 8) runs_(roam, far, speed, 5, dt);
}
/// Porco: on all fours, up the trees, and down on you.
static void hunts(double t, float dt)
{
    V3 head = { 0, 0, 0 };
    int have = target >= 0 && head_of(target, &head) && hunting;
    if (have) watch(head);
    flags = mad() ? WILD : 0;
    if (mode == HANGS) {
        if (t < hangs_to) return;
        if (have) {
            if (attack(head, 36 * quick())) { say_voice(V_ROAR); next_trick = t + wait_(4, 7); return; }
            if (links < 3 && climbs(head, t)) { links++; return; }      // something is in the way: on to another one, and from there
        }
        V3 to = vadd(pos, vmul(ahead(yaw), -8));
        to.y = floor_here(to, pos.y - 12); hangs_to = 0; links = 0; jump(PLEAP, to, 22);
        return;
    }
    if (mode == PATH || down()) { pace_ = 0; return; }
    if (!have) { roams(t, dt, 9); return; }
    float far = flat(head, pos), high = head.y - 1.6f - pos.y;
    if (act >= 0) { if (act != LAND && t - act_at < .35 && far > 2) yaw = towards(yaw, yaw_of(vsub(head, pos)), 260 * dt); return; }
    if (t > next_trick) {                                    // up something, and from there at you. If there is nothing: straight from the ground
        next_trick = t + wait_(4, 7);
        if (far > 9 && far < 38 && rolls(100) < 45 && attack(head, 34 * quick())) return;
        if (climbs(head, t)) return;
        if (far > 8 && far < 60 && attack(head, 34 * quick())) return;
        V3 back = vsub(pos, vmul(ahead(yaw), 17)), hit, n;
        back.y = floor_here(back, pos.y);
        if (far <= 8 && fabsf(back.y - pos.y) < 6 && !titans_solid(vup(pos, 5), vup(vsub(pos, vmul(ahead(yaw), 19)), 5), &hit, &n)) { float y = yaw; hangs_to = 0; jump(PLEAP, back, 26); yaw = y; next_trick = t + way_for + .7; return; }
    }
    if (high > 9 && far < 30) next_trick = fmin(next_trick, t + .7);      // you are too high for him: he jumps soon
    if (t > next_attack && far < 8.5f && high < 9) {
        int r = rolls(mad() ? 5 : 4), b = r == 0 ? BITE : r == 1 ? CLAWL : r == 2 ? CLAWR : FLURRY;
        yaw = towards(yaw, yaw_of(vsub(head, pos)), 60);
        doit(b); next_attack = t + lasts[PORCO][b] + wait_(.3f, .8f);
        return;
    }
    runs_(head, far, 27, 5, dt);
}
/// Falco: around you in the air, then down with his claws first. After a few times he has to rest on the ground.
static void soars(double t, float dt)
{
    V3 head = { 0, 0, 0 };
    int have = target >= 0 && head_of(target, &head) && hunting;
    if (have) watch(head);
    flags = mad() ? WILD : 0;
    if (mode == PATH || down()) return;
    float far = have ? flat(head, pos) : 1e9f;
    if (mode == GROUND) {
        if (t > lands_at && act < 0) { attacks = 0; V3 up = vup(vadd(pos, vmul(ahead(yaw), 14)), 22); for (int i = 1; i < 8 && !fits(pos, vup(pos, 14), up, 1); i++) up = vup(vadd(pos, vmul(ahead(yaw + i * 45), i < 7 ? 14 : 1)), 22); go(PUP, up, vup(pos, 14), 1.5f); next_attack = t + wait_(3, 4.5f); return; }
        if (act >= 0) return;
        if (!have) { roams(t, dt, 9); return; }
        if (t > next_attack && far < 9 && head.y - pos.y < 11) { int b = rolls(2) ? FBITE : CLAW; yaw = towards(yaw, yaw_of(vsub(head, pos)), 60); doit(b); next_attack = t + lasts[FALCO][b] + wait_(.8f, 1.6f); return; }
        runs_(head, far, 10, 5, dt);
        return;
    }
    V3 c = have ? head : vup(home, 4);
    float fl = floor_here(pos, pos.y - 20);
    if (act >= 0) { flags |= HOVERS; if (have) yaw = towards(yaw, yaw_of(vsub(head, pos)), 160 * dt); return; }      // he stays where he is and beats his wings at you
    if (have && t > next_attack && far < 70) {
        next_attack = t + wait_(3, 5);
        if (attacks >= (mad() ? 5 : 3)) {
            V3 from = vmul(vunit(vsub(pos, head)), 14), to = pos, over = pos;
            for (int i = 0; i < 6; i++) {
                to = vadd(head, qrot(qturn(0, (i % 2 ? 1 : -1) * ((i + 1) / 2) * 50, 0), from));
                to.y = floor_here(to, head.y - 1.6f);
                over = (V3){ (pos.x + to.x) / 2, fmaxf(pos.y, to.y) + 3, (pos.z + to.z) / 2 };
                if (fits(pos, over, to, .95f)) break;
            }
            attacks = 0;
            go(PLAND, to, over, clampf(vdist(pos, to) / 18, 1.4f, 3.5f));
            return;
        }
        attacks++;
        if (rolls(100) < 28 && far < 45) { doit(GUST); return; }
        if (attack(head, 30 * quick())) { say_voice(V_ROAR); return; }
        attacks--; next_attack = t + .7;                     // something is in the way: once more from further round
    }
    V3 off = vsub(pos, c), nx, g, hit, n;                    // the circle
    off.y = 0;
    off = vlen(off) < 1 ? (V3){ 0, 0, 1 } : vunit(off);
    nx = vadd(c, vmul(qrot(qturn(0, turn_around * 35, 0), off), 34));
    nx.y = fmaxf(c.y + 15, fl + 16);
    g = vsub(nx, pos);
    float speed = 23 * quick(), l = vlen(g);
    V3 step = l > speed * dt ? vmul(g, speed * dt / l) : g;
    if (titans_solid(vup(pos, 5), vadd(vup(pos, 5), vmul(vunit(g), 9)), &hit, &n)) { turn_around = -turn_around; step = (V3){ 0, speed * dt, 0 }; }      // round the other way, and over it
    pos = vadd(pos, step);
    yaw = towards(yaw, yaw_of(g), 150 * dt);
}
static void lead(float dt)
{
    double t = now_s();
    ways_who = 5; if (mode == GROUND) pos = kit_apart(2, pos, dt);
    if (!leads) { leads = 1; health = part01 * most_; home = pos; next_attack = next_trick = t + 3; hangs_to = t + 1; lands_at = t + 8; safe_from = 0; ways_who = 5; ways_clear(); }
    if (act >= 0 && t - act_at > lasts[kind][act]) {
        int done = act;
        act = -1; soon = 1;
        if (done == DOWN) { safe_from = t + SAFE; next_attack = t + .8; next_trick = t + 1.5; if (kind == FALCO) lands_at = t + .5; }
    }
    if (phase == COMING) { if (act < 0) next(BATTLE); lands_at = t + 1; }
    else if (phase == BATTLE) { find(t); if (kind == PORCO) hunts(t, dt); else soars(t, dt); }
    if (mode == PATH) { pos = curve(along()); if (along() >= 1) arrives(t); }
    else if (mode == GROUND && act >= 0) carry(dt);
    if (mode == GROUND) pos.y += clampf(floor_here(pos, pos.y) - pos.y, -14 * dt, 14 * dt);
    if (t > next_full) { next_full = t + 3; send_state(1); } else if (t > next_send || soon) send_state(soon);
}

static void won(void);
/// Somebody hit him. limb: 0 1 legs, 2 nape, 3 4 arms or wings, 5 the mask, -1 the rest.
static void damage(int limb, float amount, int who)
{
    double t = now_s();
    if (phase != BATTLE || !(amount > 0) || limb > 5) return;
    last_hurt = t; angry_at = who; angry_until = t + 6; soon = 1;
    if (nape_open() && limb == 2) {
        int calm = !mad();
        health -= amount; part01 = fmaxf(0, health / most_);
        if (health > 0) { if (calm && mad()) { say_voice(V_ROAR); announce("The Jaw Titan is furious!"); } else if (t > next_grunt) { next_grunt = t + rnd(4, 7); say_voice(V_HURT); } return; }
        next(ENDED); doit(KILLED); send_state(1);
        announce("The Jaw Titan is beaten!");
        won();
        return;
    }
    if (down() || t < safe_from || limb == 2 || limb == 5 || limb < 0 || (mode == PATH && way == PFALL)) return;
    if (kind == PORCO && mode != GROUND && amount >= KNOCK) { falls(); return; }
    worn += amount * (kind == PORCO ? limb == 0 || limb == 1 ? 1.5f : 1 : limb == 3 || limb == 4 ? 1.5f : .8f) / ((kind == PORCO ? WORN_PORCO : WORN_FALCO) * frost_crowd(15));
    if (worn >= 1) { falls(); return; }
    if (t > next_grunt) { next_grunt = t + rnd(7, 12); say_voice(V_HURT); }
}

// ---- messages ----

int jaw_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (!il2_text_is(d[0], "jaw")) return 0;
    if (!IS(1, "Int32") || n < 3) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == OP_STATE) {
        if (!host || am_host || t < quiet || kit_going(&passage) || !IS(2, "Single[]") || il2_count(d[2]) < NUMBERS || !ok) return 1;
        float f[NUMBERS];
        memcpy(f, il2_items(d[2]), sizeof f);
        for (int i = 0; i < NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int k = (int)f[0], p = (int)f[1], a = (int)f[6], mo = (int)f[11];
        if (k < 0 || k > 1 || p <= OFF || p > ENDED || a < -1 || a >= (k == PORCO ? MOVES : FALCOS) || (p == ENDED && !phase) || mo < 0 || mo > FLIES) return 1;
        if (phase && k != kind) clear();
        int dies = p == ENDED && phase != ENDED;
        kind = k;
        if (!unpack()) return 1;
        if (!phase) { clear(); shown = (V3){ f[2], f[3], f[4] }; syaw = fmodf(f[5], 360); }
        pos = (V3){ f[2], f[3], f[4] }; yaw = fmodf(f[5], 360);
        double at = t - fmaxf(0, f[7]), began = t - f[22];
        if (a != act || (a >= 0 && fabs(at - act_at) > .5)) { act = a; act_at = at; cues = 0; }
        part01 = clamp01(f[8]); flags = (int)f[9]; target = (int)f[10]; hunting = target >= 0; way = (int)clampf(f[12], 0, 5);
        V3 w0 = { f[13], f[14], f[15] };
        if (mode != mo || (mo == PATH && (vdist(w0, wa) > .1f || fabs(began - way_at) > .4))) way_at = began;
        mode = mo; wa = w0; wc = (V3){ f[16], f[17], f[18] }; wb = (V3){ f[19], f[20], f[21] }; way_for = clampf(f[23], .05f, 10);
        worn = f[24]; phase_at = t - f[25]; most_ = fmaxf(1, f[26]);
        phase = p; heard = t; leads = 0;
        if (dies) won();
    } else if (op == OP_HIT) {
        if (am_host && IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && net_few(from, NET_HITS, 6, .3)) damage(UNBOX(d[2], int32_t), UNBOX(d[3], float), from);
    } else if (op == OP_GONE) { if (host && !am_host && phase) escapes(); }
    else if (op == OP_VOICE) { if (IS(2, "Int32") && phase) { int v = UNBOX(d[2], int32_t); if (v >= 0 && v < VOICES && (v == V_KILL || host)) speaks(v); } }
    return 1;
}

// ---- what everyone sees and hears ----

static void speaks(int what) { kit_say(SAYS, what, playing >= 0 ? key_at(HEAD) : vup(shown, 8), what == V_ROAR ? 70 : 35); }
static void dust(V3 p, float wide, int n) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(vadd(p, vmul(ahead(i * 360.f / n), wide * .3f)), .5f), vup(vmul(ahead(i * 360.f / n), wide), 1), 1.1f, 1.2f, wide * .3f, 0); }
static int cue(int n, double when) { double t = now_s() - act_at; if (t < when || cues >> n & 1) return 0; cues |= 1 << n; return t < when + 1; }
static void won(void) { phase_at = now_s(); sfx("death", shown, 1, 60, 1.2f); extra_boss_nape(nape(), shown.y); pr_won_boss("jaw", "Jaw Titan"); }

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
/// Which move he makes now, and where in it if his way says so (-1 = by its own clock).
static int now_move(float *at)
{
    *at = -1;
    if (act >= 0) { *at = act_time(); return act; }
    if (mode == PATH) {
        float u = along(), s = (float)(now_s() - way_at);
        if (kind == PORCO) {
            if (way == PFALL) return AIR;
            float left_ = way_for - s, bites = s - .5f * way_for + HIT;
            if (way == PATTACK && left_ < HIT) { *at = HIT - left_; return POUNCE; }      // his mouth opens in the air and shuts as he lands
            if (way == PTHROUGH && bites > 0 && bites < .8f) { *at = bites; return AIRBITE; }
            if (s < .3f) { *at = .4f + s; return LEAP; }
            V3 l = vsub(wb, wa);
            float aside = (l.x * (wc.z - wa.z) - l.z * (wc.x - wa.x)) / fmaxf(1, hypotf(l.x, l.z));      // how far to his left this way bends
            return u > .2f && u < .72f && fabsf(aside) > 5 ? aside > 0 ? SWINGR : SWINGL : AIR;
        }
        if (way == PFALL) return FALLING;
        if (way == PUP) { *at = s; return TAKEOFF; }
        if (way == PLAND) { float left = way_for - s; if (left < 1.2f) { *at = 1.2f - left; return FLAND; } return GLIDE; }
        float hit = .5f * way_for - .6f;                     // his claws close in the middle of the way
        if (s > hit && s < hit + 1.2f) { *at = s - hit; return TALONS; }
        return s < hit ? DIVE : FLY;
    }
    if (mode == HANGS) return CLING;
    if (mode == FLIES) return flags & HOVERS ? HOVER : fmod(now_s(), 7) < 3.2 ? GLIDE : FLY;
    return !(flags & WALKS) ? hunting ? kind == PORCO && mad() ? SHIELD : GUARD : REST : kind == PORCO && flags & RUNS ? RUN : WALK;
}
static const float pace[2][2] = { { 7.24f, 32.2f }, { 3.33f, 3.33f } };      // for how fast each move was made, metres a second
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
            blend_for = mode == PATH ? .14f : .25f; blend_at = t;
        }
        if (m != playing) move_time = 0;
        playing = m;
    }
    float ends = moves[m].ends, mix = clamp01((float)(t - blend_at) / fmaxf(.01f, blend_for));
    mix = mix * mix * (3 - 2 * mix);
    move_time = at >= 0 ? fminf(at, ends) : move_time + dt * (mode == GROUND && flags & WALKS && (m == WALK || (kind == PORCO && m == RUN)) ? clampf(goes / pace[kind][m == RUN], .45f, 2.6f) : 1);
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
    float box[6] = { 0, 0, 0, 17, 17, 17 };                  // around his hips, however he moves
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}

static void *texture_of(int i)
{
    const unsigned char *p = jawtex_bin;
    for (int k = 0; k < i + kind * 5; k++) p += 16 + ((const int *)p)[3];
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
        float shine = i == 2 ? .15f : .35f;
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
    void *go = thing("DoggoLeveling_JawTitan", 0, shown, 0, 0), *tr = go_transform(go);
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
    say("the Jaw Titan is built: %s, %d bones, %d corners", who_[kind], used_n, verts_n);
    return 1;
}
static void draw(void)
{
    void *tr = go_transform(il2_held(root));
    if (!tr) return;
    float over = phase == ENDED && !kit_going(&passage) ? (float)(now_s() - phase_at) : -1, big = kit_size(&passage, over, 8), was_big = drawn_big;
    V3 foot = vup(shown, -kit_sinks(2, over, 8));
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
    if (dead_or_grabbed() || inside() || now_s() < safe_until || !jaw_here()) return;
    safe_until = now_s() + 8;
    say_voice(V_KILL);
    kit_kills("The Jaw Titan got you", B_JAW);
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
static void throw_back(V3 me, V3 from, float how) { V3 away = vsub(me, from); away.y = 0; shoved = vadd(vmul(vunit(away), how), (V3){ 0, how * .25f, 0 }); }
static float to_line(V3 p, V3 a, V3 b) { V3 l = vsub(b, a); return vdist(p, vadd(a, vmul(l, clamp01(vdot(vsub(p, a), l) / fmaxf(1e-6f, vdot(l, l)))))); }
/// How far I am from his head, or from this arm of his below the elbow.
static float near_part(int part, V3 me, V3 feet)
{
    float d = to_line(key_at(part), me, feet);
    if (part == LHAND || part == RHAND) for (int c = 0; c < caps_n; c++) { int b = caps[c].bone; while (b > key[part - 2]) b = rest[b].parent; if (b == key[part - 2]) d = fminf(d, from_cap(c, me, feet, 0) + 1); }
    return d;
}
static void catches(V3 me)
{
    V3 feet = vup(me, -1.4f);
    float t = act_time();
    if (phase == COMING && now_s() - phase_at < 2 && flat(me, shown) < 6 && me.y < shown.y + 14) { got_me(); return; }
    if (phase != BATTLE) return;
    if (mode == PATH && (way == PATTACK || way == PTHROUGH) && along() > .12f && along() < (kind == PORCO && way == PATTACK ? 1 : .9f)) {
        float d = fminf(to_line(key_at(HEAD), me, feet), fminf(to_line(key_at(kind == PORCO ? LHAND : LFOOT), me, feet), to_line(key_at(kind == PORCO ? RHAND : RFOOT), me, feet)));
        if (d < 1.9f) { got_me(); return; }
        if (d < 5 && now_s() > shove_) { shove_ = now_s() + .8; throw_back(me, shown, 13); }
        return;
    }
    if (act < 0) return;
    for (unsigned i = 0; i < sizeof blows / sizeof *blows; i++) if (blows[i].kind == kind && blows[i].move == act && t > blows[i].from && t < blows[i].to && near_part(blows[i].with, me, feet) < blows[i].wide) { got_me(); return; }
    if (kind == FALCO && act == GUST && now_s() > shove_)
        for (int i = 0; i < 3; i++) if (t > gust_at[i] && t < gust_at[i] + .25f && vdist(me, shown) < 55 && fabsf(angle_to(syaw, yaw_of(vsub(me, shown)))) < 55) { shove_ = now_s() + .5; throw_back(me, shown, 26); tell("His wings blow you away!"); }
}
static int closest(V3 a, V3 b, float *away, V3 *at)
{
    int found = -1;
    *away = 1e9f; *at = a;
    if (playing < 0) return -1;
    for (int c = 0; c < caps_n; c++) { V3 p; float d = from_cap(c, a, b, &p); if (d < *away) { *away = d; found = caps[c].limb; *at = p; } }
    if (*away < 1) { V3 e = nape(); for (int i = 0; i <= 4; i++) if (vdist(vlerp(a, b, i * .25f), e) < 1.1f) { *away = 0; *at = e; return 2; } }
    return found;
}
/// This part of him can be hurt just now. 0 1 his legs, 2 his nape, 3 4 his arms or wings, 5 his mask.
static int counts(int limb) { return limb == 2 ? nape_open() : phase == BATTLE && !down() && !(mode == PATH && way == PFALL) && (limb == 3 || limb == 4 || ((limb == 0 || limb == 1) && (kind == PORCO || mode == GROUND))); }
static const char *where_(void) { return down() ? "Only his nape counts now" : kind == PORCO ? "Only his arms and legs count" : mode == GROUND ? "Only his wings and legs count" : "Only his wings count"; }
static void hurt(int limb, float amount, V3 at, int blade)
{
    kit_cut(at, amount);
    kit_struck(&life, syaw, shown, at, limb == 2 ? 26 : 16);
    if (limb == 2) { tell("His nape! %.0f", amount); buzz(0, 1, .2f); buzz(1, 1, .2f); }
    else if (!blade && !kit_spear_now) tell("%.0f", amount);
    if (am_host) damage(limb, amount, my_actor); else net_msg(1, 0, "jaw", "iifv", OP_HIT, limb, (double)amount, at);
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
    if (counts(2)) { V3 e = nape(); for (int i = 0; i <= 4; i++) { V3 s = vlerp(a, b, i * .25f); float d = vdist(s, e) - 1.1f; if (d < (found == 2 || d <= 0 ? best : fminf(best, reach))) { best = d; found = 2; *at = s; } } }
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
        if (!blade_in(CUT_JAW, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, limb == 2 ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(limb, force, at, 1);
    }
}
/// A thunder spear went off here: only close to his nape it does something.
void jaw_speared(V3 p, int amount)
{
    if (!(jaw_here() && phase == BATTLE) || vdist(p, nape()) > 2.4f) return;
    if (counts(2)) hurt(2, amount, p, 0); else past_(p);
}
float jaw_bone(V3 p, int *bone)
{
    float best = 1e9f;
    for (int i = 0; i < bones; i++) { float d = vdist(p, w_[i].at); if (d < best) { best = d; *bone = i; } }
    return best;
}
int jaw_bone_at(int b, V3 *at, Q4 *turn) { if (b < 0 || b >= bones) return 0; *at = w_[b].at; *turn = w_[b].q; return 1; }

void jaw_thrown(V3 p, float reach, int amount)
{
    float away;
    V3 at;
    int past;
    if (!(phase == BATTLE) || now_s() < next_thrown) return;
    int limb = hits(p, p, fminf(reach, 1.6f), &at, &past);
    if (limb < 0) { if (!past) closest(p, p, &away, &at); if (past || away <= reach) { next_thrown = now_s() + .4; past_(at); } return; }
    next_thrown = now_s() + .4;
    hurt(limb, amount, at, 0);
}
int jaw_touches(V3 p) { float away; V3 at; if (!jaw_here()) return 0; closest(p, p, &away, &at); return away < .5f; }
int jaw_aim(V3 from, V3 dir, float far, V3 *out)
{
    static const signed char spots[] = { NECK, LFORE, RFORE, LLEG, RLEG };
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

void jaw_files(void) { if (!ok) jaw_init(); }     // Doggo Bosses came while the game runs
void jaw_init(void)
{
    if (!files()) return;
    kind = 1; ok = unpack(); kind = 0; ok &= unpack();
    if (!ok) { say("the Jaw Titan's packs are broken"); return; }
    if (!(ok = skin_init())) say("the Jaw Titan: this game has no skin on bones");
}

// ---- every frame ----

void jaw_tick(float dt)
{
    if (phase > OFF && phase < ENDED) kit_left[2] = phase == COMING ? 1 : part01;
    double t = now_s();
    V3 me = { 0, 0, 0 };
    if (!in_room) { if (phase) remove_him(); return; }
    if (!phase || dt <= 0) return;
    if (!game_player()) { clear(); return; }                 // a new level
    if (am_host && jaw_here()) lead(dt); else if (jaw_here() && t - heard > 12) { remove_him(); return; }
    if (phase == ENDED && (kit_going(&passage) ? kit_gone(&passage) : t - phase_at > 8)) { remove_him(); return; }
    int have = my_head(&me, 0);
    V3 to = mode == PATH ? curve(along()) : pos;
    if (vdist(shown, to) > 60) shown = to;
    V3 stood = shown;
    shown = vlerp(shown, to, 1 - expf(-(mode == PATH ? 18 : 10) * dt));
    goes += (fminf(40, flat(shown, stood) / dt) - goes) * (1 - expf(-8 * dt));
    syaw += angle_to(syaw, yaw) * (1 - expf(-9 * dt));
    if (playing < 0) pose(0);
    if (!build()) return;
    pose(dt);
    V3 seen;
    if (!(hunting && target >= 0 && head_of(target, &seen))) seen = (V3){ shown.x + sinf(syaw * PI / 180) * 60, key_at(HEAD).y, shown.z + cosf(syaw * PI / 180) * 60 };
    kit_life(&life, (KitBone *)w_, rest, bones, shown, syaw, key[CHEST], key[NECK], key[HEAD], seen, mode == HANGS || (mode == FLIES && flags & HOVERS) || (mode == GROUND && act < 0) ? 1 : 0, mode == GROUND && act < 0 ? 1 : mode == FLIES ? .6f : 0, .6f, dt);
    if (phase == COMING && kit_new(&passage) && t - phase_at < 1.5) kit_come(&passage, 2, shown);
    draw();
    kit_steam(&passage, 2, (KitBone *)w_, bones, shown, phase == ENDED && !kit_going(&passage) ? (float)(t - phase_at) : -1, 8);
    if (vlen(shoved) > .5f && have && !inside()) { push_me(vmul(shoved, dt)); shoved = vmul(shoved, expf(-3.2f * dt)); } else shoved = (V3){ 0, 0, 0 };
    if (phase == COMING && cue(0, 0)) { sfx("rumble", shown, 1, 120, .9f); sfx("blast", shown, 1, 120, .8f); }
    if (phase == COMING && cue(1, .8)) speaks(V_ROAR);
    if ((act == DOWN && cue(2, kind == PORCO ? .9f : .3f)) || (act == KILLED && cue(2, kind == PORCO ? 1.8f : 2.05f))) { sfx("slam", shown, 1, 60, 1.1f); dust(shown, 8, 10); }
    if (kind == PORCO && act == POUNCE && cue(2, HIT - .02)) { sfx("thud", shown, 1, 45, .75f); dust(shown, 6, 8); }
    static double bitten;
    if (kind == PORCO && mode == PATH && way == PTHROUGH && bitten != way_at && now_s() - way_at > .5 * way_for - .04) { bitten = way_at; sfx("bite", key_at(HEAD), 1, 30, .7f); }
    if (kind == PORCO && act == LAND && cue(2, .02)) { sfx("thud", shown, 1, 40, .8f); dust(shown, 5, 7); }
    for (unsigned i = 0; i < sizeof blows / sizeof *blows; i++) if (blows[i].kind == kind && blows[i].move == act && cue(4 + (int)(blows[i].from * 6) % 20, fmaxf(0, blows[i].from - .1f))) sfx(blows[i].with == HEAD ? "bite" : "throw", key_at(blows[i].with), 1, 25, blows[i].with == HEAD ? .7f : 1.1f);
    if (kind == FALCO && act == GUST) for (int i = 0; i < 3; i++) if (cue(i, gust_at[i])) { sfx("wings", vup(shown, 6), 1, 60, .55f); dust(vadd(shown, vmul(ahead(syaw), 8)), 14, 9); }
    if (kind == FALCO && (mode == FLIES || (mode == PATH && way != PFALL)) && t > next_wind) { next_wind = t + (playing == FLY || playing == HOVER || playing == TAKEOFF ? .75 : 2.4); sfx("wings", vup(shown, 6), .7f, 30, .7f); }
    if (mode == GROUND && flags & WALKS && t > next_step) { next_step = t + (flags & RUNS ? .24 : .5); sfx("step", shown, .8f, 25, 1.15f); }
    if (down() && !rolls(8)) beast_bit(M_BFLUFF, vadd(nape(), vmul(rball(), .4f)), (V3){ 0, 4, 0 }, 1.4f, .9f, 2, 0);
    kit_follow(SAYS, key_at(HEAD));
    if (!jaw_here()) return;
    if (have && !inside()) { catches(me); if (!jaw_here()) return; blades(); }
}
