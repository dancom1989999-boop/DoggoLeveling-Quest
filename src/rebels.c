// Captain Rusk and her soldiers. The host moves everyone and counts; what a sword or a bullet does to you, your own game decides, like with the other bosses.
// The bell rings and they gather, speech, then up to 48 soldiers, each with a health bar: two or three hits, or one strong one. Then she herself: she can only be hurt while
// she staggers, after a lunge that missed or when the three buckles are shot off her coat. While it lasts, your flare gun is a pistol. The same messages as Rebels.cs of the PC mod.
#include "records.h"
#include "rebels.h"
#include "arena.h"
#include "beasts.h"
#include "forest.h"
#include "frost.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>
void extra_boss_nape(V3 nape, float feet);                   // extra.c

enum { STAND, RUN, UP, STRIKE, CIRCLE, SPEAK, POINT, STAGGER, AIM, SHOOT, LUNGE, FALL, ACTS, WALK = ACTS, LEAP, LAND };      // the last three only while they gather: everyone works that out from the clock, they are never sent
enum { OFF, SPEECH, SOLDIERS, RUSK, OVER };
enum { OP_START, OP_STATE, OP_SHOT, OP_HIT, OP_DEAD, OP_OVER, OP_LINE, OP_HURT };
#define MOST 60                                              // 48 soldiers and the twelve she calls. Number 0 is Captain Rusk
#define EACH 6                                               // numbers for each one in the message: id, x, z, yaw, act, how long already
#define SPEECH_TIME 13.8
#define GATHER 22.f                                          // so long they have to come before the speech: until then the clock of that part is below zero
#define SOLDIER_HEALTH 1000.f
#define AT_ONCE 4                                            // so many go for one player
#define FLINCH .45
#define HEALTH 9000
#define DECK .72f
#define NUMBERS "bhufvg1324eK567"                            // the parts of the shapes, in this order everywhere here
#define PARTS 15
#define SOLDIER_PARTS 11
static const struct { float at; const char *text; } lines[] = { { .6f, "Backs straight! Chins up!" }, { 3, "Somebody has been sleeping in the hay again." }, { 5.6f, "And somebody ate my plum cake. The WHOLE cake." },
    { 8.4f, "I asked nicely. Nobody said a word." }, { 10.8f, "..." }, { 12.4f, "YOU! Crumbs on your collar! GET THEM!" } };
#define LINES 6

// What the host knows.
typedef struct { int id, act, target, near_; float x, z, yaw, gx, gz, vx, vz, lost; double at, until, next, pick; } Man;
static Man man[MOST + 1];
static int leads, phase, layout, seed, players, health, most, buckles, calls, next_id, shots_left, shots_done, missed, wins;
static double phase_at, next_send, next_start, next_near, call_at, wait_from, stood, coat_back, began;
static float line_to[3];
// What everyone sees.
typedef struct { int id, act, struck, frame, whole_of, waits; float x, z, yaw, sx, sy, sz, syaw, legs, turn[PARTS][3], up, high, left, pale; double seen, act_at, dead, told, hit_at, cut_at[2], thrown_at; V3 way; uint32_t go, whole, part[PARTS]; } View;
static View view[MOST + 1];
static int seen_phase, seen_layout, seen_seed, seen_left, seen_buckles = 7, said, warned, got_me, brought, rung;
static float seen_health = 1;
static double seen_at, heard, got_at, next_cut[2], next_told, next_thrown, quiet;
static uint32_t words, bar, fill, line_go, lane_go, bars_go, bars_mesh, bars_mat, bars_v, bars_c;
static struct { int actor; V3 to; double ends, from; } line_;
typedef struct { uint32_t go; V3 at, way; int who; float left; double from; } Bullet;      // who: my own, somebody else's, hers
enum { MINE = 1, THEIRS, HERS };
static Bullet bullets[24];
static struct { uint32_t go; double ends; } flash[4];

static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 middle(void) { return (seen_phase || phase ? (leads ? layout : seen_layout) : camp_shown()) == 1 ? (V3){ -186, 0, 62 } : (V3){ -160, 0, 58 }; }
static float floor_of(float x, float z) { V3 p = middle(); return fabsf(x - p.x) < 4.2f && fabsf(z - p.z) < 2.6f ? DECK : 0; }
static int training(void) { return strstr(map_name(), "Training") != 0; }
static int is_leading(void) { return am_host && leads; }
static float quick(void) { return hard_of(12) ? 1.15f : 1; }
int rebels_here(void) { return seen_phase > OFF && seen_phase < OVER; }
V3 rebels_at(void) { V3 p = middle(); return (V3){ p.x, 0, p.z + 5.6f }; }
static V3 ahead(float yaw) { return qrot(qturn(0, yaw, 0), (V3){ 0, 0, 1 }); }
static int model_of(int id) { return id ? M_SOLD0 + (id - 1) % 6 : M_RUSK; }
static int gathering(void) { return seen_phase == SPEECH && now_s() < seen_at; }
static float tall_of(int id) { return id ? 1.78f : 2; }

const char *rebels_status(void)
{
    static char s[160];
    if (wait_from) return "Captain Rusk: her camp is being built. One moment.";
    if (gathering()) return "The bell rings! Captain Rusk and her soldiers come to the parade ground.";
    if (seen_phase == SPEECH) return "Captain Rusk gives a speech. Listen well!";
    if (seen_phase == SOLDIERS) { snprintf(s, sizeof s, "Captain Rusk: %d soldier%s left. Two or three hits for each. Your flare gun is a pistol now.", seen_left, seen_left == 1 ? "" : "s"); return s; }
    snprintf(s, sizeof s, "Captain Rusk: %d%% health left. Dodge her lunge, or shoot the three buckles off her coat.", (int)ceilf(seen_health * 100));
    return s;
}

// ---- how they stand and move: the same numbers as on PC (rebels_look.py) ----

static const signed char parent[PARTS] = { -1, 0, 0, 2, 0, 4, -1, 6, -1, 8, 3, 5, 0, 0, 0 };
enum { B, H, U, F, V, G, L1, L3, L2, L4, E, K, K5, K6, K7 };

static void pose(int act, float t, float ph, float a[PARTS][3], float *up)
{
    static const float still[PARTS][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 3, 0, 5 }, { -10, 0, 0 }, { 3, 0, -5 }, { -10, 0, 0 }, { -2, 0, 2 }, { 4, 0, 0 }, { 2, 0, -2 }, { 4, 0, 0 }, { 12, 0, 0 }, { 12, 0, 0 } };
#define P(i, x, y, z) (a[i][0] = (x), a[i][1] = (y), a[i][2] = (z))
    memcpy(a, still, sizeof still);
    *up = 0;
    if (act == WALK) {
        float s = sinf(ph), c = cosf(ph);
        P(L1, -4 - 25 * s, 0, 2); P(L3, 7 + 40 * fmaxf(0, c), 0, 0); P(L2, -4 + 25 * s, 0, -2); P(L4, 7 + 40 * fmaxf(0, -c), 0, 0);
        P(B, 3, 5 * s, 0); P(H, -2, -4 * s, 0); P(U, 20 * s - 4, 0, 6); P(F, -20, 0, 0); P(E, 14, 0, 0); P(V, -22 * s - 4, 0, -6); P(G, -22, 0, 0);
        *up = .03f * fabsf(c) - .025f;
    } else if (act == LEAP) {                                // up with the arms, the knees to the chest, and the legs down again before she lands
        float k = smooth(t / .22f) * (1 - .75f * smooth((t - 1.05f) / .4f));
        P(L1, -78 * k, 0, 5); P(L3, 20 + 82 * k, 0, 0); P(L2, -52 * k, 0, -5); P(L4, 20 + 74 * k, 0, 0); P(B, 16 * k, 0, 0); P(H, -10 * k, 0, 0);
        P(U, 34 * k, 0, 58 * k + 8); P(F, -34, 0, 0); P(E, 30, 0, 0); P(V, 34 * k, 0, -58 * k - 8); P(G, -34, 0, 0);
    } else if (act == LAND) {                                // deep in the knees
        *up = -.34f;
        P(L1, -64, 0, 6); P(L3, 98, 0, 0); P(L2, -40, 0, -6); P(L4, 92, 0, 0); P(B, 26, 0, 0); P(H, -16, 0, 0); P(U, 26, 0, 26); P(F, -40, 0, 0); P(E, 30, 0, 0); P(V, 26, 0, -26); P(G, -40, 0, 0);
    } else
    if (act == RUN || act == CIRCLE) {
        float k = act == RUN ? 1 : .45f, s = sinf(ph), c = cosf(ph);
        P(L1, -10 * k - 40 * k * s, 0, 2); P(L3, 12 + 62 * k * fmaxf(0, c), 0, 0); P(L2, -10 * k + 40 * k * s, 0, -2); P(L4, 12 + 62 * k * fmaxf(0, -c), 0, 0);
        P(B, 11 * k, 7 * k * s, 0); P(H, -8 * k, -5 * k * s, 0);
        *up = .05f * k * fabsf(c) - .03f * k;
        if (act == RUN) { P(U, 36 * s - 8, 0, 8); P(F, -78, 0, 0); P(E, 25, 0, 0); P(V, -36 * s - 8, 0, -8); P(G, -78, 0, 0); }
        else { P(U, -42 + 6 * s, 0, 10); P(F, -55, 0, 0); P(E, 40, 0, 0); P(V, -30 - 6 * s, 0, -14); P(G, -70, 0, 0); }
    } else if (act == UP || act == STRIKE || act == LUNGE) {
        float k = act == UP ? smooth(t / .3f) : act == STRIKE ? 1 - smooth(t / .12f) : 0;
        P(L1, 16, 0, 4); P(L3, 16, 0, 0); P(L2, -26, 0, -4); P(L4, 20, 0, 0);
        *up = -.05f;
        P(U, -55 - 105 * k, 0, 12 * k); P(F, -18 - 34 * k, 0, 0); P(E, 75 - 10 * k, 0, 0); P(V, -38, 0, -16); P(G, -62, 0, 0); P(B, 12 - 20 * k, -14 * k + 10 * (1 - k), 0); P(H, -6 + 10 * k, 8 * k, 0);
        if (act == LUNGE) { P(B, 26, 12, 0); P(H, -22, -8, 0); P(U, -100, 0, 4); P(F, -4, 0, 0); P(E, 94, 0, 0); P(V, 48, 0, -20); P(G, -20, 0, 0); P(L1, 42, 0, 3); P(L3, 8, 0, 0); P(L2, -62, 0, -3); P(L4, 48, 0, 0); *up = -.16f; }
    } else if (act == SPEAK) { P(U, -48 + 16 * sinf(2.1f * t), 0, 14 + 8 * sinf(1.3f * t)); P(F, -62 + 24 * sinf(3.3f * t), 0, 0); P(V, 22, 0, -34); P(G, -78, 0, 62); P(K, 60, 0, 0); P(B, 2 * sinf(1.7f * t), 6 * sinf(.9f * t), 0); P(H, 4 * sinf(3.1f * t), 10 * sinf(.8f * t), 0); }
    else if (act == POINT) { float k = smooth(t / .25f); P(U, -94 * k, 0, 2); P(F, -4, 0, 0); P(E, 94, 0, 0); P(B, 9 * k, -8 * k, 0); P(H, -6 * k, 6 * k, 0); P(L2, -20 * k, 0, -3); P(L4, 16 * k, 0, 0); P(V, 26, 0, -24); P(G, -66, 0, 30); }
    else if (act == STAGGER) { P(B, 26 + 5 * sinf(3 * t), 6 * sinf(2.2f * t), 5 * sinf(2.6f * t)); P(H, 22 + 8 * sinf(2.6f * t), 0, 8 * sinf(2 * t)); P(U, -34 + 8 * sinf(2.4f * t), 0, 10); P(F, -20, 0, 0); P(V, -30 - 8 * sinf(2.4f * t), 0, -12); P(G, -26, 0, 0); P(L1, -34, 0, 8); P(L3, 40, 0, 0); P(L2, -26, 0, -8); P(L4, 38, 0, 0); *up = -.1f; }
    else if (act == AIM || act == SHOOT) { float k = act == SHOOT ? 26 * (1 - smooth(t / .25f)) : 0; P(V, -90 - k, 0, 4); P(G, -3, 0, 0); P(K, 93, 0, 0); P(U, 20, 0, 22); P(F, -40, 0, 0); P(B, 2, 16, 0); P(H, 0, -14, 0); P(L1, 12, 0, 6); P(L2, -14, 0, -4); }
    else if (act == FALL) { P(U, -120, 0, 20); P(V, -120, 0, -20); P(L3, 25, 0, 0); P(L4, 25, 0, 0); }
#undef P
}

/// Where each part is, and how it is turned, inside the whole figure.
static void joints(int id, float a[PARTS][3], float up, V3 *at, Q4 *turn)
{
    int m = model_of(id), n = id ? SOLDIER_PARTS : PARTS;
    V3 hip = { 0, id ? .95f : 1.03f, 0 }, piv[PARTS];
    for (int i = 0; i < n; i++) {
        Q4 own = qturn(a[i][0], a[i][1], a[i][2]);
        piv[i] = pivot_of(m, NUMBERS[i]);
        if (i == B) { turn[i] = own; at[i] = vsub(vup(hip, up), qrot(own, hip)); }       // its shape begins at the feet, but it turns around the hips
        else if (parent[i] < 0) { turn[i] = own; at[i] = vup(piv[i], up); }
        else { int p = parent[i]; turn[i] = qmul(turn[p], own); at[i] = vadd(at[p], qrot(turn[p], vsub(piv[i], piv[p]))); }
    }
}

// Soldiers far away are one shape each, out of a few poses that are made once: one thing to draw instead of eleven.
#define FRAMES 30                                            // 0 still, 1-10 running, 11-14 going around you, 15 sword up, 16 17 the strike, 18 falling, 19 hit, 20-29 walking
#define WALKING 20
static uint32_t whole[6][FRAMES];
static int baked;                                            // in this frame
static int frame_of(int act, float t, float ph)
{
    float turn = fmodf(ph / (2 * PI), 1);
    if (turn < 0) turn += 1;
    return act == RUN ? 1 + (int)(turn * 10) % 10 : act == CIRCLE ? 11 + (int)(turn * 4) % 4 : act == UP ? 15 : act == STRIKE ? t < .07f ? 16 : 17 : act == FALL ? 18 : act == STAGGER ? 19 : act == WALK ? WALKING + (int)(turn * 10) % 10 : 0;
}
static void *whole_of(int kind, int f)
{
    void *m = il2_held(whole[kind][f]);
    if (il2_alive(m)) return m;
    if (baked >= 1) return 0;                                // one new one in a frame is enough
    baked++;
    float a[PARTS][3], up;
    V3 at[PARTS];
    Q4 turn[PARTS];
    pose(f == 0 ? STAND : f < 11 ? RUN : f < 15 ? CIRCLE : f == 15 ? UP : f == 18 ? FALL : f == 19 ? STAGGER : f >= WALKING ? WALK : STRIKE, f == 15 ? 1 : f == 16 ? .05f : f == 19 ? .3f : 1, f < 11 ? (f - .5f) / 10 * 2 * PI : f >= WALKING ? (f - WALKING + .5f) / 10 * 2 * PI : (f - 10.5f) / 4 * 2 * PI, a, &up);
    joints(kind + 1, a, up, at, turn);
    char only[SOLDIER_PARTS + 1] = { 0 };
    memcpy(only, NUMBERS, SOLDIER_PARTS);
    il2_drop(whole[kind][f]);
    m = mesh_posed(M_SOLD0 + kind, only, at, turn);
    whole[kind][f] = m ? il2_hold(m) : 0;
    return m;
}
static void bake(void) { for (int n = 0; n < FRAMES && !baked; n++) for (int k = 0; k < 6 && !baked; k++) whole_of(k, (n + WALKING) % FRAMES); }       // while they gather and during the speech: the walking ones first
static void walked(void) { for (int k = 0; k < 6; k++) for (int f = WALKING; f < FRAMES; f++) if (whole[k][f]) drop(&whole[k][f]); }                    // nobody walks any more

static void unpart(View *v) { for (int i = 0; i < PARTS; i++) drop(&v->part[i]); }
static void gone(View *v) { unpart(v); drop(&v->whole); drop(&v->go); memset(v, 0, sizeof *v); v->id = -1; }
static void nothing(void)                                    // everything of it is gone
{
    for (int i = 0; i <= MOST; i++) if (view[i].go || view[i].id >= 0) gone(&view[i]);
    for (int i = 0; i < 24; i++) { drop(&bullets[i].go); bullets[i].who = 0; }
    for (int i = 0; i < 4; i++) drop(&flash[i].go);
    if (words) sign_gone(words);
    words = 0;
    il2_drop(fill); fill = 0;
    drop(&bar); drop(&line_go); drop(&lane_go);
    drop(&bars_go); drop(&bars_mesh); drop(&bars_mat);
    line_.ends = 0;
    seen_phase = phase = leads = got_me = 0;
    wait_from = 0;
    memset(man, 0, sizeof man);
    for (int k = 0; k < 6; k++) for (int f = 0; f < FRAMES; f++) drop(&whole[k][f]);         // four megabytes: made again during the next speech
}
void rebels_again(void)
{
    for (int i = 0; i <= MOST; i++) { unpart(&view[i]); drop(&view[i].whole); drop(&view[i].go); }
    for (int k = 0; k < 6; k++) for (int f = 0; f < FRAMES; f++) drop(&whole[k][f]);
}

// ---- the pistol ----

static void *f_flare[2], *f_end[2], *f_can[2], *t_flare[2], *m_objects, *m_shown, *m_rends, *m_rend_on, *t_rend, *m_ray, *s_gas[2], *s_blade[2];
typedef struct { uint32_t gun, mouth, script, pistol, rend[8]; int hidden, net; } Gun;
static Gun guns[12];
static double next_guns, next_shot, down_from, reload_ends;
static int gun_n, ammo = 8, pulled, took;
static float gas_was[2];

void rebels_init(void)
{
    static const char *const names[] = { "FireFlare", "NetworkFlareGun" };
    void *go = il2_class("UnityEngine", "GameObject"), *v = il2_class("", "StaticVariables");
    for (int i = 0; i < 2; i++) {
        void *k = il2_class("", names[i]);
        t_flare[i] = k ? il2_held(il2_hold(il2_type(k))) : 0;
        f_flare[i] = il2_field(k, "flareGun"); f_end[i] = il2_field(k, "barrelEnd"); f_can[i] = il2_field(k, "canFire");
    }
    m_objects = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    m_shown = il2_method(go, "get_activeInHierarchy", 0, 0);
    m_rends = il2_method(go, "GetComponentsInChildren", 2, "Type");
    m_rend_on = il2_method(il2_class("UnityEngine", "Renderer"), "set_enabled", 1, 0);
    t_rend = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32");
    s_gas[0] = il2_field(v, "leftGas"); s_gas[1] = il2_field(v, "rightGas");
    s_blade[0] = il2_field(v, "leftBladeHealth"); s_blade[1] = il2_field(v, "rightBladeHealth");
    for (int i = 0; i <= MOST; i++) view[i].id = -1;
}

/// How far until something solid.
float clear_way(V3 from, V3 way, float far)
{
    float hit[16] = { 0 };                                   // a RaycastHit: place, direction, face, distance...
    int layers = -5, no_triggers = 1;
    void *a[] = { &from, &way, hit, &far, &layers, &no_triggers }, *r = m_ray ? il2_call(m_ray, 0, a) : 0;
    return r && UNBOX(r, unsigned char) ? hypotf(hypotf(hit[0] - from.x, hit[1] - from.y), hit[2] - from.z) : far;
}

static void may_fire(Gun *g, int yes) { unsigned char b = yes != 0; void *o = il2_held(g->script); if (il2_alive(o) && f_can[g->net]) il2_set(o, f_can[g->net], &b); }
static void look(Gun *g, int on)                             // the game's own flare gun is seen or not
{
    unsigned char b = on != 0, yes = 1;
    void *a[] = { &b }, *all[] = { t_rend, &yes }, *go = il2_held(g->gun);
    if (g->hidden == !on) return;
    if (!on && il2_alive(go)) {
        void *arr = il2_call(m_rends, go, all);
        for (int i = 0; i < il2_count(arr) && i < 8; i++) if (!g->rend[i]) g->rend[i] = il2_hold(il2_items(arr)[i]);
    }
    for (int i = 0; i < 8; i++) { void *r = il2_held(g->rend[i]); if (il2_alive(r)) il2_call(m_rend_on, r, a); }
    g->hidden = !on;
}
static void gun_back(Gun *g) { look(g, 1); may_fire(g, 1); drop(&g->pistol); il2_drop(g->gun); il2_drop(g->mouth); il2_drop(g->script); for (int i = 0; i < 8; i++) il2_drop(g->rend[i]); memset(g, 0, sizeof *g); }
static void guns_back(void) { for (int i = 0; i < gun_n; i++) gun_back(&guns[i]); gun_n = 0; next_guns = 0; ammo = 8; reload_ends = down_from = 0; took = 0; }

static void find_guns(void)
{
    for (int k = 0; k < 2; k++) {
        void *a[] = { t_flare[k] }, *arr = t_flare[k] && f_flare[k] && f_end[k] && m_objects ? il2_call(m_objects, 0, a) : 0;
        for (int i = 0; i < il2_count(arr) && gun_n < 12; i++) {
            void *o = il2_items(arr)[i], *g = il2_alive(o) ? il2_ref(o, f_flare[k]) : 0, *e = il2_alive(o) ? il2_ref(o, f_end[k]) : 0;
            int known = !il2_alive(g) || !il2_alive(e);
            for (int j = 0; j < gun_n; j++) known |= il2_held(guns[j].script) == o;
            if (known) continue;
            guns[gun_n++] = (Gun){ .gun = il2_hold(g), .mouth = il2_hold(e), .script = il2_hold(o), .net = k };
        }
    }
}

static void shoot(int who, V3 from, V3 way, float speed)
{
    for (int i = 0; i < 24; i++) {
        if (bullets[i].who) continue;
        void *go = simple_thing(M_RK_BULLET);
        bullets[i] = (Bullet){ go ? il2_hold(go) : 0, from, vmul(way, speed), who, fminf(clear_way(from, way, 120) + (who == HERS ? .6f : 0), 120), now_s() };      // hers a bit further: my own body is solid too
        if (go) game_place(go_transform(go), from, qlook(way));
        break;
    }
    for (int i = 0; i < 4; i++) {
        if (flash[i].go) continue;
        void *go = simple_thing(M_RK_FLASH);
        if (!go) break;
        flash[i].go = il2_hold(go);
        flash[i].ends = now_s() + .06;
        game_place(go_transform(go), from, qlook(way));
        break;
    }
    sfx("gunshot", from, who == HERS ? 1 : .85f, who == HERS ? 14 : 6, rnd(.94f, 1.06f) * (who == HERS ? .85f : 1));
}

/// My pistol: one shot for each pull, eight in the drum. Pointed at the ground for two seconds, or at a refill, it is full again.
static void my_pistol(V3 mouth, V3 way)
{
    double now = now_s();
    int pull = trigger(1), fresh = pull && !pulled;
    pulled = pull;
    if (!took) { took = 1; tell("Your flare gun is a pistol! 8 shots. Point it at the ground to reload"); }
    if (way.y > -.7f) down_from = 0; else if (ammo < 8) {
        if (!down_from) { down_from = now; sfx_me("reload", .3f); }
        if (now - down_from >= 2) { ammo = 8; down_from = 0; sfx_me("reload", .6f); buzz(1, .6f, .1f); tell("Reloaded: 8 shots"); }
        return;
    }
    if (!fresh || now < next_shot || dead_or_grabbed()) return;
    if (ammo <= 0) { sfx_me("reload", .4f); tell("Empty! Point the pistol at the ground for 2 seconds"); return; }
    next_shot = now + .28;
    ammo--;
    shoot(MINE, mouth, way, 90);
    net_msg(1, 0, "rebel", "iivv", OP_SHOT, -1, mouth, way);
    buzz(1, .9f, .09f);
    if (!ammo) tell("Empty! Point the pistol at the ground for 2 seconds");
}

static void pistols(int on)
{
    if (!on) { if (gun_n) guns_back(); return; }
    double now = now_s();
    if (now > next_guns) { next_guns = now + 1; find_guns(); }
    for (int k = 0; k < 2; k++) {                            // more gas than before: I was at a refill
        float g = s_gas[k] ? il2_sfloat(s_gas[k]) : 0;
        if (g > gas_was[k] + .5f && ammo < 8 && gas_was[k] >= 0) { ammo = 8; sfx_me("reload", .6f); }
        gas_was[k] = g;
    }
    V3 hand, taken[12];
    int has_hand = hand_at(1, &hand, 0), n = 0, mine = 0;
    for (int i = 0; i < gun_n; i++) {
        Gun *g = &guns[i];
        void *go = il2_held(g->gun), *end = go_transform(il2_held(g->mouth));
        if (!il2_alive(il2_held(g->script)) || !il2_alive(go) || !end) { gun_back(g); guns[i] = guns[--gun_n]; memset(&guns[gun_n], 0, sizeof *g); i--; continue; }
        may_fire(g, 0);
        look(g, 0);
        void *is = il2_call(m_shown, go, 0);
        int shown = is && UNBOX(is, unsigned char);
        V3 e = game_pos(end), base = game_pos(go_transform(go)), way = vunit(vsub(e, base)), grip_ = vsub(e, vmul(way, 1.02f));      // the game shoots from a metre in front of the hand
        for (int k = 0; k < n; k++) if (vdist(taken[k], grip_) < .3f) shown = 0;       // the same one twice: alone, and as the others see it
        if (!shown) { drop(&g->pistol); continue; }
        taken[n++] = grip_;
        if (!il2_alive(il2_held(g->pistol))) { il2_drop(g->pistol); g->pistol = 0; void *p = simple_thing(M_RK_PISTOL); g->pistol = p ? il2_hold(p) : 0; }
        Q4 turn = qlook(way);
        int is_mine = has_hand && !mine && vdist(hand, grip_) < .5f;
        if (is_mine) { hand_at(1, &hand, &turn); way = qrot(turn, (V3){ 0, 0, 1 }); grip_ = hand; }
        void *tr = go_transform(il2_held(g->pistol));
        if (tr) game_place(tr, grip_, turn);
        if (is_mine) { mine = 1; my_pistol(vadd(grip_, qrot(turn, (V3){ 0, .055f, .34f })), way); }
    }
    if (!mine) { pulled = trigger(1); down_from = 0; }
}

// ---- how they come ----
// The bell on the office rings. The soldiers come out of the doors of the other houses, one after the other, and walk to their places. Captain Rusk comes out on the balcony,
// points at the yard, jumps over the rail and walks to the platform. All of it follows from the clock alone, so everyone sees the same, also who comes late.
// The ways were tried against everything solid in both camps, and so that nobody walks through another one. The same as in Rebels.cs.

#define LATE 2.2f                                            // the first one leaves, then one after the other
#define GAP .7f
#define THERE 20.6f                                          // now they stand
#define SLOW 2.2f                                            // metres a second
#define RUNS_FROM 3.6f
static const float bell_at[] = { .3f, 2.7f, 5.1f, 7.5f };
// from the middle of the platform: in the house, the door, outside, and past what stands in the way. The whole camp first, then the small one
static const float doors[2][5][4][2] = {
    { { { -25.6f, 62 }, { -28, 62 }, { -30.6f, 62 }, { -30.6f, 54.5f } }, { { 6, 60.6f }, { 6, 57.8f }, { 6, 54.5f }, { 6, 54.5f } }, { { 30.4f, 62 }, { 28, 62 }, { 25.4f, 62 }, { 25.4f, 54.5f } }, { { -53.4f, -2 }, { -51, -2 }, { -47, -2 }, { -29, 0 } }, { { 64, -18.5f }, { 61.5f, -18.5f }, { 58.4f, -18.5f }, { 33, 1 } } },
    { { { -23, 52.6f }, { -23, 49.8f }, { -23, 46.5f }, { -23, 46.5f } }, { { 13, 52.6f }, { 13, 49.8f }, { 13, 46.5f }, { 13, 46.5f } }, { { -42.4f, 4 }, { -40, 4 }, { -35.2f, 4 }, { -35.2f, 4 } }, { { 46, -12.5f }, { 43.5f, -12.5f }, { 40.2f, -12.5f }, { 30, 1 } }, { { 46.8f, 26 }, { 45, 26 }, { 41.5f, 26 }, { 41.5f, 26 } } }
};
static const char *const door_of[2] = { "124444112331003133000222030122130012331232300112", "220433220430241144003111021144022144200114202014" };      // which door each of them comes out of
static const char *const turn_of[2] = { "aaabcdcdbdcbcaeebaebdcdeffggfgfgihhiihihjjkkjkjk", "daabcdebccbbcaabdedeadecfffgfgggihhihihijkjkkjkj" };      // and as which one, a = first
static const float upstairs[2][2] = { { 0, -36.5f }, { 0, -31 } }, to_platform[5][2] = { { 0, -27.7f }, { 0, -4.6f }, { 0, -2.4f }, { -1.5f, -.6f }, { -1.5f, 1.6f } };
#define OUT_AT 2.f
#define OUT_TIME 3.3f
#define POINT_AT 5.7f
#define POINT_TIME 1.6f
#define LEAP_AT 7.9f
#define LEAP_TIME 1.58f
#define LAND_TIME .5f
#define UP_TO 21.2f
#define LEAP_UP 5.6f
#define BALCONY 3.4f
typedef struct { float x, z, yaw, high, since; int act, waits; } Comes;

/// So far along a way. Returns how long all of it is.
static float along(const float (*p)[2], int n, float far, Comes *c)
{
    float all = 0;
    c->x = p[0][0]; c->z = p[0][1]; c->yaw = 0;
    for (int i = 1; i < n; i++) {
        float x = p[i][0] - p[i - 1][0], z = p[i][1] - p[i - 1][1], l = hypotf(x, z);
        if (l < .01f) continue;
        if (far >= all) { float k = fminf(1, (far - all) / l); c->x = p[i - 1][0] + x * k; c->z = p[i - 1][1] + z * k; c->yaw = yaw_of((V3){ x, 0, z }); }
        all += l;
    }
    return all;
}
/// Where this one is so many seconds after the bell began, and what it does there.
static Comes comes(int id, float t)
{
    Comes c = { .act = STAND, .since = t };
    if (id) {
        int k = (id - 1) % 48, size = (leads ? layout : seen_layout) != 1;
        float way[5][2], leaves = LATE + GAP * (turn_of[size][k] - 'a');
        memcpy(way, doors[size][door_of[size][k] - '0'], sizeof doors[0][0]);
        way[4][0] = -8.75f + 3.5f * (k % 6); way[4][1] = 9 + 3 * (k / 6);
        float all = along(way, 5, 0, &c), pace = fmaxf(SLOW, all / (THERE - leaves)), far = (t - leaves) * pace;
        c.waits = far < 0;                                   // still in the house
        along(way, 5, fmaxf(0, far), &c);
        if (far < hypotf(way[1][0] - way[0][0], way[1][1] - way[0][1]) + .3f) c.high = .12f;      // the floor of the house
        if (far >= all) c.yaw = 180; else c.act = pace > RUNS_FROM ? RUN : WALK;
    } else if (t < LEAP_AT) {
        along(upstairs, 2, (t - OUT_AT) / OUT_TIME * 5.5f, &c);
        c.yaw = 0; c.high = BALCONY;
        if (t > OUT_AT && t < OUT_AT + OUT_TIME) c.act = WALK;
        else if (t > POINT_AT && t < POINT_AT + POINT_TIME) { c.act = POINT; c.since = t - POINT_AT; }
        else if (t > LEAP_AT - .3f) c.act = LAND;            // down on her knees, and up
    } else if (t < LEAP_AT + LEAP_TIME) {                    // over the rail, 1.1 metres high
        c.since = t - LEAP_AT; c.act = LEAP;
        c.z = lerpf(upstairs[1][1], to_platform[0][1], c.since / LEAP_TIME);
        c.high = fmaxf(0, BALCONY + LEAP_UP * c.since - 4.9f * c.since * c.since);
    } else {
        float walks = LEAP_AT + LEAP_TIME + LAND_TIME, all = along(to_platform, 5, 0, &c);
        along(to_platform, 5, fmaxf(0, t - walks) / (UP_TO - walks) * all, &c);
        c.act = t < walks ? LAND : t < UP_TO ? WALK : STAND;
        c.since = t < walks ? t - LEAP_AT - LEAP_TIME : t - walks;
        c.high = DECK * clamp01((c.z + 4.6f) / 2);
    }
    return c;
}
/// All of them. Who would walk through another one goes past at his side: that also follows from the clock alone.
static void all_come(float t)
{
    double now = now_s();
    V3 mid = middle();
    Comes c[MOST + 1];
    float shift[MOST + 1][2] = { { 0 } };
    for (int i = 0; i <= MOST; i++) if (view[i].id >= 0) c[i] = comes(view[i].id, t);
    for (int one = 0; one <= MOST && t < GATHER; one++) for (int two = one + 1; two <= MOST; two++) {
        int i = view[one].id < view[two].id ? one : two, k = one + two - i;        // the list has another order on every headset: the lower number first
        if (view[i].id <= 0 || view[k].id <= 0 || c[i].waits || c[k].waits || (c[i].act == STAND && c[k].act == STAND)) continue;
        float dx = c[i].x - c[k].x, dz = c[i].z - c[k].z;
        if (dx * dx + dz * dz > .72f) continue;
        V3 way = ahead(c[i].act == STAND ? c[k].yaw : c[i].yaw);
        float on = dx * way.x + dz * way.z, side = dx * way.z - dz * way.x, more = sqrtf(fmaxf(0, .72f - on * on)) - fabsf(side), mine = c[i].act == STAND ? 0 : c[k].act == STAND ? 1 : .5f;
        if (more <= 0) continue;
        if (side < 0) more = -more;
        shift[i][0] += way.z * more * mine; shift[i][1] -= way.x * more * mine;
        shift[k][0] -= way.z * more * (1 - mine); shift[k][1] += way.x * more * (1 - mine);
    }
    for (int i = 0; i <= MOST; i++) {
        View *v = &view[i];
        if (v->id < 0 || v->dead > 0 || (!v->id && t >= GATHER)) continue;
        if (v->act != c[i].act) { v->act = c[i].act; v->struck = 0; }
        v->act_at = now - c[i].since;
        v->x = mid.x + c[i].x + clampf(shift[i][0], -1, 1); v->z = mid.z + c[i].z + clampf(shift[i][1], -1, 1); v->yaw = c[i].yaw; v->high = c[i].high; v->waits = c[i].waits;
        if (v->waits) { v->sx = v->x; v->sz = v->z; v->syaw = v->yaw; v->sy = v->high; }
    }
}
/// The bell: everyone hears it by the same clock.
static void bell(float t)
{
    V3 p = middle();
    if (t < bell_at[0]) rung = 0;
    for (int i = rung; i < 4; i++) if (t >= bell_at[i]) { rung = i + 1; if (t < bell_at[i] + .8f) sfx("townbell", (V3){ p.x, 10.8f, p.z - 38 }, 1, 70, 1); }
}

// ---- the host ----

static void act(Man *m, int what) { m->act = what; m->at = now_s(); }
static int soldiers(void) { int n = 0; for (int i = 1; i <= MOST; i++) n += man[i].id > 0; return n; }
static int wanted(int i) { return people[i].seen && (people[i].mine || people[i].has_mod) && !in_arena(people[i].head) && vdist(people[i].head, middle()) < 400; }

static void take(const float *f, int n);
static void send(int all)
{
    static int from;
    float f[EACH * 25];
    int n = EACH, tried = 0;
    double now = now_s();
    f[0] = -1; f[1] = most ? health / (float)most : 1; f[2] = buckles; f[3] = soldiers(); f[4] = 0; f[5] = 0;
    if (all) from = 0;
    do {
        for (; tried <= MOST && n < EACH * 25; tried++, from = (from + 1) % (MOST + 1)) {
            Man *m = &man[from];
            if (m->id < 0 || (from && !m->id)) continue;
            f[n++] = m->id; f[n++] = m->x; f[n++] = m->z; f[n++] = m->yaw; f[n++] = (m->act >= ACTS ? RUN : m->act) + .9f * m->lost; f[n++] = (float)(now - m->at);      // behind the point: what is missing of its health
        }
        net_msg(all, 0, "rebel", "iifF", OP_STATE, phase, (float)(now - phase_at), f, n);
        seen_phase = phase; seen_at = phase_at; heard = now;
        take(f, n);
        n = EACH;
    } while (all && tried <= MOST);
    next_send = now + (phase == SPEECH && now < phase_at ? .4 : .125);      // while they gather the clock says where they are
}
static void say_start(void) { next_start = now_s() + 4; net_msg(1, 0, "rebel", "iiii", OP_START, layout, seed, players); }
static void go_on(int p) { phase = p; phase_at = now_s(); send(1); }

static Man *add(int id, float x, float z, float yaw)
{
    for (int i = 1; i <= MOST; i++) if (!man[i].id) { man[i] = (Man){ .id = id, .x = x, .z = z, .yaw = yaw, .target = -1 }; act(&man[i], STAND); return &man[i]; }
    return 0;
}

static void begin(void)
{
    int n = 0, me = 0, i = 0;
    for (int k = 0; k < people_n; k++) n += people[k].mine || people[k].has_mod;
    if (n < 1) n = 1;
    wait_from = 0;
    began = now_s();
    memset(man, 0, sizeof man);
    leads = 1; layout = camp_shown() == 1 ? 1 : 2; players = n; seed = (rand() & 0xffffff) | 1; calls = missed = wins = 0; buckles = 7; coat_back = 0;
    most = health = (int)(HEALTH * frost_crowd(12));
    seen_layout = layout;
    V3 p = middle();
    man[0] = (Man){ .id = 0, .x = p.x - 1.5f, .z = p.z + 1.6f, .target = -1 };
    act(&man[0], STAND);
    int all = 24 + 8 * (n - 1);
    for (int k = 0; k < all && k < 48; k++) add(k + 1, p.x - 8.75f + 3.5f * (k % 6), p.z + 9 + 3 * (k / 6), 180);
    next_id = (all < 48 ? all : 48) + 1;
    said = 0; rung = 0;
    say_start();
    phase = SPEECH; phase_at = now_s() + GATHER;             // the speech is still to come
    send(1);
    for (int k = 0; k < people_n; k++) {
        if (people[k].mine) me = i;
        i += people[k].mine || people[k].has_mod;
    }
    teleport((V3){ p.x + (me - (n - 1) * .5f) * 1.4f, 0, p.z + 5.6f }, 1);
    frost_announce("The bell rings! Everyone to the parade ground. Captain Rusk comes out on the balcony");
}

void rebels_summon(void)
{
    if (!am_host) { not_host("summon it"); return; }
    if (rebels_here() || wait_from) { note("She is here already"); return; }
    if (!training()) { note("Captain Rusk only comes to the Training map"); return; }
    if (inside()) { note("Go to the normal map first"); return; }
    if (now_s() < quiet) { note("Not now. Try again in a moment"); return; }
    wait_from = now_s();
    stood = 0;
    if (camp_wanted()) { if (!camp_shown()) note("Captain Rusk comes as soon as the camp stands"); return; }
    room_put("dgCamp", net_int(2), 0, 0);
    note("The camp is built first, then Captain Rusk comes");
}
/// The camp has to stand still for a moment before she comes.
static void waiting(void)
{
    double now = now_s();
    if (!am_host || !training() || now - wait_from > 25) { wait_from = 0; tell("Captain Rusk does not come: her camp could not be built"); return; }
    if (!camp_shown()) { stood = 0; return; }
    if (!stood) stood = now;
    if (now - stood > 1.5) begin();
}

static void show_dead(int id, V3 way);
static void everyone_falls(void) { for (int i = 0; i <= MOST; i++) if (view[i].id >= 0 && !view[i].dead) show_dead(view[i].id, ahead(view[i].yaw + 180)); V3 p = rebels_at(); sfx("crowdyell", vup(p, 1.6f), .8f, 18, .8f); }
static void over(int won)
{
    net_msg(1, 0, "rebel", "iii", OP_OVER, won, (int)(now_s() - began));
    if (!won) { nothing(); guns_back(); quiet = now_s() + 2; return; }
    everyone_falls();
    frost_announce("Captain Rusk is beaten!");
    seen_phase = phase = OVER;
    seen_at = phase_at = now_s();
    leads = 0;
}
void rebels_dismiss(void) { if (!am_host) return; if (wait_from) { wait_from = 0; note("She stays away"); return; } if (rebels_here()) over(0); }
static void damage(int id, int part, float amount, V3 way);
static void fallen(int id, V3 way);
void rebels_weaken(int percent)
{
    if (!is_leading()) return;
    if (phase == SOLDIERS) { int left = soldiers() * (100 - percent) / 100; for (int i = MOST; i > 0 && soldiers() > left; i--) if (man[i].id) fallen(man[i].id, (V3){ 0, 0, 1 }); }
    if (phase == RUSK) { health = (int)(health * (100ll - percent) / 100); if (health < 1) health = 1; send(1); }
}

static void fallen(int id, V3 way)                           // host: this one is dead
{
    for (int i = 1; i <= MOST; i++) if (man[i].id == id && id > 0) { man[i].id = 0; net_msg(1, 0, "rebel", "iiv", OP_DEAD, id, way); show_dead(id, way); return; }
}
static void stagger(double time) { act(&man[0], STAGGER); man[0].until = now_s() + time; shots_left = 0; }

static void hurt(View *v, float left)                        // a soldier was hit and still stands
{
    v->left = clamp01(left);
    v->hit_at = now_s();
    sfx("soldhurt", (V3){ v->sx, v->sy + 1.5f, v->sz }, .55f, 4, 1.1f + v->id % 5 * .05f);
}
/// What the host says about the health of this one. For a moment what I have done myself counts more: the host has not heard of it yet. 1 = it is less than I thought.
static int heard_left(View *v, float left)
{
    left = clamp01(left);
    if (left > v->left && now_s() < v->hit_at + .6) return 0;
    if (left < v->left - .02f) return 1;
    v->left = left;
    return 0;
}

/// Somebody hit one of them. Who it was says so.
static void damage(int id, int part, float amount, V3 way)
{
    if (!is_leading() || (phase != SOLDIERS && phase != RUSK)) return;
    if (id > 0) {
        for (int i = 1; i <= MOST && amount > 0; i++) {
            Man *m = &man[i];
            if (m->id != id) continue;
            float left = 1 - m->lost - amount / SOLDIER_HEALTH;
            if (left < .005f) { fallen(id, way); return; }
            m->lost = 1 - left;
            net_msg(1, 0, "rebel", "iifv", OP_HURT, id, left, way);
            for (int k = 0; k <= MOST; k++) if (view[k].id == id) hurt(&view[k], left);
            act(m, STAGGER); m->until = now_s() + FLINCH;    // his strike is off
            next_send = 0;
            return;
        }
        return;
    }
    if (phase != RUSK || man[0].act == FALL) return;
    if (part == -1) { missed = 0; return; }                  // her lunge got someone
    if (part >= 1 && part <= 3) {
        if (!(buckles >> (part - 1) & 1) || man[0].act == STAGGER) return;
        buckles &= ~(1 << (part - 1));
        if (!buckles) { stagger(5); coat_back = now_s() + 6; frost_announce("Her coat is open! Now!"); }
        send(1);
        return;
    }
    if (man[0].act != STAGGER || !(amount > 0)) return;
    health = amount >= health ? 0 : health - (int)amount;
    if (health <= 0) { over(1); extra_boss_nape((V3){ man[0].x, floor_of(man[0].x, man[0].z) + 1.5f, man[0].z }, floor_of(man[0].x, man[0].z)); pr_won_boss("rusk", "Captain Rusk"); return; }      // the reward is for every player in the server, like with the other bosses
    if (health < most * (calls ? .33f : .66f) && calls < 2) { calls++; call_at = now_s(); }
    send(1);
}

/// One step towards a place: around the houses, over the platform.
static void step(Man *m, V3 to, float speed, float dt)
{
    V3 p = middle(), at = { m->x, 0, m->z }, way = { to.x - m->x, 0, to.z - m->z };
    float d = vlen(way), l = fminf(speed * dt, d);
    if (d < .02f) return;
    at = vadd(at, vmul(way, l / d));
    if (hypotf(at.x - p.x, at.z - p.z) > 6.5f) at = forest_around(at, to, .45f, l);
    way = vsub(at, p);
    way.y = 0;
    if (vlen(way) > 120) at = vadd(p, vmul(vunit(way), 120));
    m->x = at.x; m->z = at.z;
}
static void face(Man *m, float yaw, float much) { m->yaw += angle_to(m->yaw, yaw) * much; }

static void apart(void)                                      // not through each other
{
    for (int i = 0; i <= MOST; i++) for (int k = i + 1; k <= MOST; k++) {
        if ((i && !man[i].id) || !man[k].id) continue;
        float x = man[k].x - man[i].x, z = man[k].z - man[i].z, d2 = x * x + z * z, need = i ? .75f : 1.1f;
        if (d2 >= need * need || d2 < 1e-6f) continue;
        float d = sqrtf(d2), by = (need - d) / d * .5f;
        if (i) { man[i].x -= x * by; man[i].z -= z * by; }
        man[k].x += x * by; man[k].z += z * by;
    }
}

/// Everyone picks the player who is closest. For each player the four closest go for them, the rest circle.
static void choose(void)
{
    double now = now_s();
    if (now < next_near) return;
    next_near = now + .3;
    for (int i = 1; i <= MOST; i++) {
        Man *m = &man[i];
        if (!m->id) continue;
        int k = m->target >= 0 ? person_of(m->target) : -1;
        if (k < 0 || !wanted(k) || now > m->pick) {
            float least = 1e9f;
            k = -1;
            for (int j = 0; j < people_n; j++) { float d = hypotf(people[j].head.x - m->x, people[j].head.z - m->z); if (wanted(j) && d < least) { least = d; k = j; } }
            m->target = k < 0 ? -1 : people[k].actor;
            m->pick = now + 2;
        }
        m->near_ = 0;
    }
    for (int j = 0; j < people_n; j++) for (int c = 0; c < AT_ONCE; c++) {
        int best = 0;
        float least = 1e9f;
        for (int i = 1; i <= MOST; i++) {
            Man *m = &man[i];
            if (!m->id || m->near_ || m->target != people[j].actor) continue;
            float d = hypotf(people[j].head.x - m->x, people[j].head.z - m->z) - (m->act == UP || m->act == STRIKE ? 100 : 0);     // who has begun a strike ends it
            if (d < least) { least = d; best = i; }
        }
        if (!best) break;
        man[best].near_ = 1;
    }
}

static void lead_soldiers(float dt)
{
    double now = now_s();
    float fast = quick();
    choose();
    for (int i = 1; i <= MOST; i++) {
        Man *m = &man[i];
        int k = m->id && m->target >= 0 ? person_of(m->target) : -1;
        if (!m->id) continue;
        if (m->act == STAGGER) { if (now >= m->until) { act(m, STAND); m->next = now + rnd(.9f, 1.5f); } continue; }
        if (k < 0) { if (m->act != STAND) act(m, STAND); continue; }
        V3 h = people[k].head;
        float dx = h.x - m->x, dz = h.z - m->z, d = hypotf(dx, dz), yaw = yaw_of((V3){ dx, 0, dz }), high = h.y - 1.6f - floor_of(m->x, m->z);
        if (m->act == UP) {
            m->yaw += clampf(angle_to(m->yaw, yaw), -90 * dt, 90 * dt);
            if (now >= m->until) { act(m, STRIKE); m->until = now + .45; next_send = 0; }
            continue;
        }
        if (m->act == STRIKE) { if (now >= m->until) { act(m, STAND); m->next = now + rnd(1.5f, 2.4f); } continue; }
        if (m->near_ && d < 1.9f) {
            face(m, yaw, 1 - expf(-10 * dt));
            if (now > m->next && fabsf(high) < 1.6f && fabsf(angle_to(m->yaw, yaw)) < 40) { act(m, UP); m->until = now + (hard_of(12) ? .55 : .7); next_send = 0; }
            else if (m->act != STAND) act(m, STAND);
            continue;
        }
        float r = m->near_ ? 1.5f : 4.8f + .4f * (m->id % 5);
        V3 to = { h.x, 0, h.z };
        if (!m->near_ && d < r + 1.5f) {                     // around the player, half of them the other way
            float side = m->id & 1 ? 1 : -1, a = atan2f(-dz, -dx) + side * .5f;
            to = (V3){ h.x + cosf(a) * r, 0, h.z + sinf(a) * r };
            step(m, to, 2.4f, dt);
            face(m, yaw, 1 - expf(-8 * dt));
            if (m->act != CIRCLE) act(m, CIRCLE);
            continue;
        }
        float ox = m->x, oz = m->z;
        step(m, to, (4.7f + .15f * (m->id % 6)) * fast, dt);
        if (hypotf(m->x - ox, m->z - oz) > .001f) face(m, yaw_of((V3){ m->x - ox, 0, m->z - oz }), 1 - expf(-9 * dt));
        if (m->act != RUN) act(m, RUN);
    }
    apart();
}

static void line_now(int actor, V3 to, float left) { net_msg(1, 0, "rebel", "iivf", OP_LINE, actor, to, left); line_.actor = actor; line_.to = to; line_.from = now_s(); line_.ends = now_s() + left; }
static V3 chest(int k) { return vup(people[k].head, -.35f); }
static V3 her_gun(void) { return vadd((V3){ man[0].x, floor_of(man[0].x, man[0].z) + 1.55f, man[0].z }, qrot(qturn(0, man[0].yaw, 0), (V3){ -.3f, 0, .75f })); }

static void lead_rusk(float dt)
{
    Man *m = &man[0];
    double now = now_s();
    int k = m->target >= 0 ? person_of(m->target) : -1;
    if (k < 0 || !wanted(k) || (now > m->pick && (m->act == STAND || m->act == RUN))) {
        float least = 1e9f;
        k = -1;
        for (int j = 0; j < people_n; j++) { float d = hypotf(people[j].head.x - m->x, people[j].head.z - m->z) * rnd(.6f, 1); if (wanted(j) && d < least) { least = d; k = j; } }
        m->target = k < 0 ? -1 : people[k].actor;
        m->pick = now + 5;
    }
    if (!buckles && coat_back && now > coat_back && m->act != STAGGER) { buckles = 7; coat_back = 0; tell("She has closed her coat again"); send(1); }
    if (k < 0) { if (m->act != STAND && m->act != STAGGER) act(m, STAND); return; }
    V3 h = people[k].head, to = { h.x, 0, h.z };
    float dx = h.x - m->x, dz = h.z - m->z, d = hypotf(dx, dz), yaw = yaw_of((V3){ dx, 0, dz });
    if (call_at && m->act != STAGGER && m->act != UP && m->act != LUNGE) {                 // she calls for help
        call_at = 0;
        act(m, POINT);
        m->until = now + 1.2;
        next_send = 0;
        for (int i = 0; i < 6; i++) {
            float a = i * PI / 3 + calls;
            V3 p = middle(), q = forest_clear((V3){ p.x + cosf(a) * 24, 0, p.z + sinf(a) * 24 }, .5f);
            add(next_id++, q.x, q.z, yaw_of(vsub(p, q)));
        }
        frost_announce("She calls more soldiers!");
        return;
    }
    switch (m->act) {
    case STAGGER: if (now >= m->until) { act(m, STAND); m->next = now + .6; } return;
    case POINT: face(m, yaw, 1 - expf(-6 * dt)); if (now >= m->until) { act(m, STAND); m->next = now + .3; } return;
    case UP:                                                 // the way is fixed: get off it
        if (now >= m->until) { act(m, LUNGE); m->until = now + .45; missed = 1; next_send = 0; }
        return;
    case LUNGE:
        if (now < m->until) { V3 w = ahead(m->yaw); step(m, (V3){ m->x + w.x * 9, 0, m->z + w.z * 9 }, 8 / .45f, dt); return; }
        if (now < m->until + .35) return;                    // did anybody say it got them?
        if (missed) { stagger(2.8); tell("She missed! Hit her now!"); send(1); } else { act(m, STAND); m->next = now + .8; }
        shots_done = 0;
        return;
    case AIM: {
        float left = (float)(m->until - now);
        if (left > .35f) { face(m, yaw, 1 - expf(-10 * dt)); return; }
        if (!line_to[0] && !line_to[1] && !line_to[2]) { V3 c = chest(k); line_to[0] = c.x; line_to[1] = c.y; line_to[2] = c.z; line_now(0, c, left); }
        if (left > 0) return;
        V3 from = her_gun(), way = vunit(vsub((V3){ line_to[0], line_to[1], line_to[2] }, from));
        act(m, SHOOT);
        m->until = now + .3;
        shots_left--;
        next_send = 0;
        net_msg(1, 0, "rebel", "iivv", OP_SHOT, 0, from, way);
        shoot(HERS, from, way, 70);
        return;
    }
    case SHOOT:
        if (now < m->until) return;
        if (shots_left > 0) { act(m, AIM); m->until = now + .5; memset(line_to, 0, sizeof line_to); line_now(m->target, chest(k), .5f); return; }
        act(m, STAND);
        m->next = now + .7;
        shots_done++;
        return;
    }
    if (now > m->next && d < 9) { m->yaw = yaw; act(m, UP); m->until = now + (hard_of(12) ? .5 : .65); next_send = 0; return; }
    if (now > m->next && d >= 9 && d < 90 && shots_done < 2) {
        act(m, AIM);
        m->until = now + 1.2;
        shots_left = health * 2 < most ? 3 : 1;
        memset(line_to, 0, sizeof line_to);
        line_now(m->target, chest(k), 1.2f);
        next_send = 0;
        return;
    }
    if (d < 3) { face(m, yaw, 1 - expf(-8 * dt)); if (m->act != STAND) act(m, STAND); return; }
    float ox = m->x, oz = m->z;
    step(m, to, 5.2f * quick(), dt);
    face(m, hypotf(m->x - ox, m->z - oz) > .001f ? yaw_of((V3){ m->x - ox, 0, m->z - oz }) : yaw, 1 - expf(-9 * dt));
    if (m->act != RUN) act(m, RUN);
    if (h.y > 5 && d < 12 && now > m->next) shots_done = 0;  // high above her: she shoots again
}

static void lead(float dt)
{
    double now = now_s();
    float t = (float)(now - phase_at);
    if (now > next_start) say_start();
    if (phase == SPEECH) {
        Man *m = &man[0];
        V3 mid = middle();
        for (int i = 0; i <= MOST; i++) {                    // the same as everyone sees
            if ((i && !man[i].id) || (!i && t >= 0)) continue;
            Comes c = comes(man[i].id, t + GATHER);
            man[i].x = mid.x + c.x; man[i].z = mid.z + c.z; man[i].yaw = c.yaw; man[i].at = now - c.since; man[i].act = c.act;
        }
        if (t >= 0 && t < 10.8f && m->act != SPEAK) { m->x = mid.x - 1.5f; m->z = mid.z + 1.6f; m->yaw = 0; act(m, SPEAK); next_send = 0; }
        if (t > 10.8f && m->act == SPEAK) {                  // she has seen something: one of the players
            int all[24], n = 0;
            for (int i = 0; i < people_n; i++) if (wanted(i) && vdist(people[i].head, rebels_at()) < 40) all[n++] = i;
            for (int i = 0; i < people_n && !n; i++) if (wanted(i)) all[n++] = i;
            m->target = n ? people[all[rand() % n]].actor : -1;
            act(m, STAND);
        }
        int k = m->target >= 0 ? person_of(m->target) : -1;
        if (t > 10.8f && k >= 0) face(m, yaw_of((V3){ people[k].head.x - m->x, 0, people[k].head.z - m->z }), 1 - expf(-6 * dt));
        if (t > 12.2f && m->act == STAND) { act(m, POINT); next_send = 0; }
        if (t > SPEECH_TIME) { for (int i = 1; i <= MOST; i++) man[i].next = now + 2.5 + rnd(0, .8f); go_on(SOLDIERS); }      // a moment to get away first
    } else if (phase == SOLDIERS) {
        if (t > 2 && man[0].act == POINT) act(&man[0], STAND);
        lead_soldiers(dt);
        int left = soldiers();
        if (left) wins = 0;
        else if (!wins) { wins = 1; call_at = now; }
        else if (now - call_at > 2.2) {
            call_at = 0;
            V3 p = middle();
            man[0].z = p.z + 4;                              // down from the platform
            man[0].next = now + 1.2;
            shots_done = 0;
            go_on(RUSK);
            frost_announce("Now Captain Rusk herself! Dodge her lunge, or shoot the three buckles off her coat");
        }
    } else if (phase == RUSK) { lead_soldiers(dt); lead_rusk(dt); }
    if (now > next_send && leads) send(0);
}

/// The host has left and now it is me: I go on from what I see.
static void inherit(void)
{
    memset(man, 0, sizeof man);
    leads = 1;
    phase = seen_phase; phase_at = seen_at; layout = seen_layout; seed = seen_seed; buckles = seen_buckles ? seen_buckles : 7; coat_back = 0;
    for (int i = players = 0; i < people_n; i++) players += people[i].mine || people[i].has_mod;
    most = (int)(HEALTH * frost_crowd(12));
    health = (int)fmaxf(1, most * seen_health);
    calls = seen_health < .33f ? 2 : seen_health < .66f;
    began = now_s(); call_at = 0; wins = 0; next_id = 1; shots_left = shots_done = 0;
    for (int i = 0, k = 1; i <= MOST; i++) {
        View *v = &view[i];
        if (v->id < 0 || v->dead > 0) continue;
        Man *m = v->id ? &man[k++] : &man[0];
        *m = (Man){ .id = v->id, .x = v->x, .z = v->z, .yaw = v->yaw, .target = -1, .next = now_s() + 1, .lost = v->id ? 1 - v->left : 0 };
        act(m, phase == SPEECH && !v->id ? SPEAK : STAND);
        if (v->id >= next_id) next_id = v->id + 1;
    }
    say_start();
    send(1);
}

// ---- what comes in, and what the host sees of itself ----

static View *of(int id) { for (int i = 0; i <= MOST; i++) if (view[i].id == id) return &view[i]; return 0; }

static void take(const float *f, int n)
{
    double now = now_s();
    for (int k = 0; k + EACH <= n; k += EACH) {
        int fine = 1, id = (int)f[k];
        for (int i = 0; i < EACH; i++) fine &= isfinite(f[k + i]) != 0;
        if (!fine) continue;
        if (id == -1) { seen_health = clamp01(f[k + 1]); int b = (int)f[k + 2] & 7; if (b != seen_buckles) { seen_buckles = b; } seen_left = (int)clampf(f[k + 3], 0, MOST); continue; }
        int what = (int)f[k + 4];
        if (id < 0 || id > 500 || what < 0 || what >= ACTS || fabsf(f[k + 1]) > 900 || fabsf(f[k + 2]) > 900) continue;
        View *v = of(id);
        for (int i = 0; i <= MOST && !v; i++) if (view[i].id < 0) { v = &view[i]; memset(v, 0, sizeof *v); v->id = id; v->sx = f[k + 1]; v->sz = f[k + 2]; v->sy = floor_of(v->sx, v->sz); v->syaw = f[k + 3]; v->legs = id * 1.7f; v->act = -1; v->frame = -1; v->left = v->pale = 1; }
        if (!v) continue;
        if (v->dead > 0) { if (now - v->told < 1.2 || !v->told) continue; v->dead = v->told = 0; }        // I saw it fall, but the host still has it: up it comes
        if (id > 0) { float left = 1 - (f[k + 4] - what) / .9f; if (heard_left(v, left)) v->left = clamp01(left); }
        v->seen = now;
        if (gathering()) continue;                           // the clock says where they are
        if (hypotf(f[k + 1] - v->sx, f[k + 2] - v->sz) > 12) { v->sx = f[k + 1]; v->sz = f[k + 2]; }
        v->x = f[k + 1]; v->z = f[k + 2]; v->yaw = f[k + 3];
        double at = now - clampf(f[k + 5], 0, 3600);
        if (v->act != what || at > v->act_at + .3) { v->act = what; v->act_at = at; v->struck = 0; }
    }
}

static void show_dead(int id, V3 way)
{
    View *v = of(id);
    if (!v || (v->dead > 0 && id)) { if (v) v->told = 0; return; }
    v->dead = now_s();
    v->told = 0;
    v->act = FALL; v->act_at = v->dead;
    way.y = 0;
    v->way = vlen(way) > .1f ? vunit(way) : ahead(v->syaw + 180);
    sfx("soldhurt", (V3){ v->sx, v->sy + 1.5f, v->sz }, .9f, 4, rnd(.82f, 1.2f) * (id ? 1 : .8f));
}

int rebels_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
#define INT(i) UNBOX(d[i], int32_t)
    if (!il2_text_is(d[0], "rebel")) return 0;
    if (!IS(1, "Int32")) return 1;
    int op = INT(1);
    double now = now_s();
    if (op == OP_HIT) {
        if (!am_host || !IS(2, "Int32") || !IS(3, "Int32") || !IS(4, "Single") || !IS(5, "Vector3")) return 1;
        float much = UNBOX(d[4], float);
        if (isfinite(much) && vfine(UNBOX(d[5], V3)) && (INT(2) > 0 || INT(3) || net_allowed(from, NET_HIT, .1))) damage(INT(2), INT(3), much, UNBOX(d[5], V3));
        return 1;
    }
    if (op == OP_SHOT) {
        if (!IS(2, "Int32") || !IS(3, "Vector3") || !IS(4, "Vector3")) return 1;
        V3 at = UNBOX(d[3], V3), way = UNBOX(d[4], V3);
        int hers = INT(2) == 0;
        if (!rebels_here() || !vfine(at) || !vfine(way) || vlen(way) < .7f || (hers && (!host || am_host)) || (!hers && !net_allowed(from, NET_SHOT, .15))) return 1;
        shoot(hers ? HERS : THEIRS, at, vunit(way), hers ? 70 : 90);
        return 1;
    }
    if (!host || am_host) return 1;                          // the rest is only the host's to say
    if (op == OP_START) {
        if (!IS(2, "Int32") || !IS(3, "Int32") || !training() || now < quiet) return 1;
        if (INT(3) != seen_seed || !rebels_here()) {
            int new_ = INT(3) != seen_seed;
            if (new_) nothing();
            seen_layout = INT(2) == 1 ? 1 : 2; seen_seed = INT(3); seen_buckles = 7; seen_health = 1; heard = now;
            if (new_) { said = 0; brought = 0; rung = 0; }
        }
        return 1;
    }
    if (op == OP_STATE) {
        if (!IS(2, "Int32") || !IS(3, "Single") || !IS(4, "Single[]") || !seen_seed || now < quiet) return 1;
        int p = INT(2), c = il2_count(d[4]);
        float t = UNBOX(d[3], float);
        if (p < SPEECH || p > RUSK || !isfinite(t) || c % EACH || c > EACH * 25) return 1;
        if (p != seen_phase || seen_at < now - t - .5) { seen_phase = p; seen_at = now - clampf(t, -GATHER, 3600); }
        heard = now;
        take((const float *)il2_items(d[4]), c);
        if (p == SPEECH && !brought) {                       // to the front, side by side with the others
            brought = 1;
            int me = 0, i = 0;
            for (int k = 0; k < people_n; k++) { if (people[k].mine) me = i; i += people[k].mine || people[k].has_mod; }
            V3 m = middle();
            if (!inside()) teleport((V3){ m.x + (me - (i - 1) * .5f) * 1.4f, 0, m.z + 5.6f }, 1);
        }
        return 1;
    }
    if (op == OP_DEAD) { if (IS(2, "Int32") && IS(3, "Vector3") && vfine(UNBOX(d[3], V3))) show_dead(INT(2), UNBOX(d[3], V3)); return 1; }
    if (op == OP_HURT) {
        View *v = IS(2, "Int32") && IS(3, "Single") && isfinite(UNBOX(d[3], float)) && INT(2) > 0 ? of(INT(2)) : 0;
        if (v && !v->dead && heard_left(v, UNBOX(d[3], float))) hurt(v, UNBOX(d[3], float));
        return 1;
    }
    if (op == OP_LINE) {
        if (!IS(2, "Int32") || !IS(3, "Vector3") || !IS(4, "Single") || !vfine(UNBOX(d[3], V3))) return 1;
        line_.actor = INT(2); line_.to = UNBOX(d[3], V3); line_.from = now; line_.ends = now + clampf(UNBOX(d[4], float), 0, 3);
        return 1;
    }
    if (op == OP_OVER && IS(2, "Int32") && rebels_here()) {
        if (!INT(2)) { nothing(); guns_back(); quiet = now + 2; return 1; }
        seen_phase = OVER; seen_at = now;
        everyone_falls();
        if (net_allowed(from, NET_WIN, 4)) { extra_boss_nape((V3){ man[0].x, floor_of(man[0].x, man[0].z) + 1.5f, man[0].z }, floor_of(man[0].x, man[0].z)); pr_won_boss("rusk", "Captain Rusk"); }
    }
    return 1;
}

// ---- hitting them, and being hit ----

static void i_hit(View *v, int part, float amount, V3 way)
{
    double now = now_s();
    if (v->id > 0) {
        if (v->dead > 0) return;
        int id = v->id;
        if (am_host) { damage(id, 0, amount, way); return; }
        net_msg(1, 0, "rebel", "iiifv", OP_HIT, id, part, amount, way);
        float left = v->left - amount / SOLDIER_HEALTH;      // I see it at once
        if (left < .005f) { show_dead(id, way); v->told = now; } else hurt(v, left);
        return;
    }
    if (seen_phase != RUSK) return;
    V3 at = { v->sx, v->sy + 1.3f, v->sz };
    if (part >= 1) { sfx("tink", at, 1, 8, 1.3f); tell("A buckle is off!"); for (int i = 0; i < 4; i++) beast_bit(M_BSPARK, at, vup(vmul(rball(), 3), 2), .5f, .2f, .02f, 1); }
    else if (part == 0 && v->act != STAGGER) {
        sfx("swordclang", at, .9f, 8, rnd(.9f, 1.1f));
        if (now > next_told) { next_told = now + 6; tell("Dodge her lunge, or shoot the three buckles off her coat!"); }
        return;
    } else if (part == 0) { sfx("soldhurt", at, 1, 8, .75f); for (int i = 0; i < 4; i++) beast_bit(M_BDUST, at, vmul(rball(), 1.5f), .4f, .25f, .8f, 0); }
    if (am_host) damage(0, part, amount, way); else net_msg(1, 0, "rebel", "iiifv", OP_HIT, 0, part, amount, way);
}

static int can_be_hit(const View *v) { return v->id >= 0 && !v->dead && v->go && (seen_phase == RUSK || (seen_phase == SOLDIERS && v->id > 0)); }
/// How close a line comes to somebody's body, and where on the line that is.
static float close_to(const View *v, V3 a, V3 b, float *where)
{
    V3 way = vsub(b, a);
    float best = 1e9f, l2 = fmaxf(vdot(way, way), 1e-6f);
    for (float y = .2f; y < tall_of(v->id); y += .32f) {
        V3 p = { v->sx, v->sy + y, v->sz };
        float k = clamp01(vdot(vsub(p, a), way) / l2), d = vdist(p, vadd(a, vmul(way, k)));
        if (d < best) { best = d; *where = k; }
    }
    return best;
}
/// A place on one of her or their parts, in the level.
static V3 spot_of(View *v, int part)
{
    V3 at[PARTS];
    Q4 turn[PARTS];
    joints(v->id, v->turn, v->up, at, turn);
    return vadd((V3){ v->sx, v->sy, v->sz }, qrot(qturn(0, v->syaw, 0), vadd(at[part], qrot(turn[part], (V3){ 0, 0, part == K ? .34f : .02f }))));
}

static void cut(void)
{
    for (int h = 0; h < 2; h++) {
        V3 e[5];
        float k;
        double now = now_s();
        int force = blade_power(h);
        if (force < 40 || !blade_edge(h, e)) continue;
        V3 p = e[4], hand = e[0];
        V3 way = vsub(p, hand);
        for (int i = 0; i <= MOST; i++) {
            View *v = &view[i];
            if (!can_be_hit(v) || (!v->id && now < next_cut[h]) || close_to(v, hand, p, &k) > (v->id ? .62f : .72f)) continue;
            if (!v->id) next_cut[h] = now + .5;
            else { int fresh = now > v->cut_at[h] + .15; v->cut_at[h] = now; if (!fresh) continue; }      // a cut counts when the blade goes in, not while it stays there
            if (v->id || v->act == STAGGER) blade_done(h, force, v->id ? 1 : WEAR_WEAK);
            i_hit(v, 0, force, vlen(way) > .05f ? way : ahead(v->syaw + 180));
            sfx("tink", p, .7f, 4, rnd(.9f, 1.2f));
            buzz(h, .7f, .08f);
        }
    }
}
void rebels_thrown(V3 p, float reach, int amount)
{
    float k;
    if (!rebels_here()) return;
    for (int i = 0; i <= MOST; i++) {
        View *v = &view[i];
        if (!can_be_hit(v) || (!v->id && now_s() < next_thrown) || (v->id && amount < SOLDIER_HEALTH && now_s() < v->thrown_at) || close_to(v, p, p, &k) > reach + .3f) continue;
        if (!v->id) next_thrown = now_s() + .4; else v->thrown_at = now_s() + .4;
        i_hit(v, 0, amount, vsub((V3){ v->sx, v->sy, v->sz }, p));
    }
}
int rebels_touches(V3 p) { float k; for (int i = 0; i <= MOST; i++) if (can_be_hit(&view[i]) && close_to(&view[i], p, p, &k) < .5f) return 1; return 0; }
int rebels_aim(V3 from, V3 dir, float far, V3 *out)
{
    float least = .8f;
    int found = 0;
    for (int i = 0; i <= MOST; i++) {
        if (!can_be_hit(&view[i])) continue;
        V3 p = { view[i].sx, view[i].sy + 1.2f, view[i].sz }, way = vsub(p, from);
        if (vlen(way) > far || vdot(vunit(way), dir) < least) continue;
        least = vdot(vunit(way), dir);
        *out = p;
        found = 1;
    }
    return found;
}

static int got(const char *by)                               // 1 = it was a hit
{
    if (dead_or_grabbed() || inside() || now_s() < got_at + 8) return 0;
    got_at = now_s();
    got_me = 1;
    frost_hurt_by(by, B_RUSK);
    return 1;
}

/// One step of a bullet. 0 = it is gone.
static int fly(Bullet *b, float dt, V3 me)
{
    float go = fminf(vlen(b->way) * dt, b->left), where = 0;
    V3 dir = vunit(b->way), to = vadd(b->at, vmul(dir, go));
    if (b->who == HERS) {
        V3 line = vsub(to, b->at);
        for (int i = 0; i < 2; i++) { V3 p = vup(me, i * -.5f); float k = clamp01(vdot(vsub(p, b->at), line) / fmaxf(vdot(line, line), 1e-6f)); if (vdist(p, vadd(b->at, vmul(line, k))) < .45f) { got("Captain Rusk shot you"); return 0; } }
    } else {
        View *hit = 0;
        float best = 2;
        int part = 0;
        for (int i = 0; i <= MOST; i++) if (can_be_hit(&view[i]) && close_to(&view[i], b->at, to, &where) < (view[i].id ? .44f : .52f) && where < best) { best = where; hit = &view[i]; }
        if (hit) {
            V3 p = vadd(b->at, vmul(dir, go * best));
            if (!hit->id && hit->act != STAGGER && vdot(dir, ahead(hit->syaw)) < 0) {        // from the front: one of the buckles?
                float near_ = .17f;
                for (int i = 0; i < 3; i++) {
                    V3 q = spot_of(hit, K5 + i), w = vsub(q, b->at);
                    float off = vlen(vsub(w, vmul(dir, vdot(w, dir))));
                    if (seen_buckles >> i & 1 && off < near_) { near_ = off; part = i + 1; }
                }
            }
            if (b->who == MINE) i_hit(hit, part, hit->id ? 500 : 450, dir);
            beast_bit(M_BSPARK, p, vup(rball(), 1), .3f, .15f, .02f, 1);
            return 0;
        }
    }
    b->at = to;
    b->left -= go;
    if (b->left <= .01f) { if (now_s() - b->from < 1.2) beast_bit(M_BDUST, to, (V3){ 0, .8f, 0 }, .4f, .15f, .6f, 0); return 0; }
    void *tr = go_transform(il2_held(b->go));
    if (tr) game_place(tr, to, qlook(dir));
    return 1;
}

/// A sword comes down, or she runs past: is it me?
static void swords(View *v, V3 me, float ox, float oz)
{
    if (v->dead || v->struck) return;
    float since = (float)(now_s() - v->act_at), feet = me.y - 1.6f - v->sy;
    if (v->act == STRIKE) {
        v->struck = 1;
        V3 to = { me.x - v->sx, 0, me.z - v->sz };
        sfx("swordswing", (V3){ v->sx, v->sy + 1.4f, v->sz }, .8f, 4, rnd(.9f, 1.1f));
        if (since < .4f && vlen(to) < 2.1f && fabsf(feet) < 1.6f && fabsf(angle_to(v->syaw, yaw_of(to))) < 65) got("A soldier got you");
    } else if (v->act == LUNGE && !v->id) {
        V3 a = { ox, 0, oz }, b = { v->sx, 0, v->sz }, line = vsub(b, a), p = { me.x, 0, me.z };
        float k = clamp01(vdot(vsub(p, a), line) / fmaxf(vdot(line, line), 1e-6f));
        if (since > .6f || fabsf(feet) > 1.6f || vdist(p, vadd(a, vmul(line, k))) > 1.1f || dead_or_grabbed()) return;
        v->struck = 1;
        V3 way = ahead(v->syaw);
        if (am_host) damage(0, -1, 0, way); else net_msg(1, 0, "rebel", "iiifv", OP_HIT, 0, -1, 0., way);
        got("Captain Rusk got you");
    }
}

// ---- the bars over the soldiers: all of them in one shape, so they are one thing to draw ----

#define BARS 40
#define BAR_FAR 24.f
static void *m_bv, *m_bc;
static int bars_were, bars_shown;
static int make_bars(void)
{
    void *k_mesh = il2_class("UnityEngine", "Mesh"), *v = il2_array(il2_class("UnityEngine", "Vector3"), BARS * 12), *hv, *c, *mat;
    if (!v || !k_mesh) return 0;
    if (!m_bv) { m_bv = il2_method(k_mesh, "set_vertices", 1, 0); m_bc = il2_method(k_mesh, "set_colors32", 1, 0); }
    if (!m_bv || !m_bc) return 0;
    il2_drop(bars_v); bars_v = il2_hold(v);
    c = il2_array(il2_class("UnityEngine", "Color32"), BARS * 12);
    if (!c) return 0;
    il2_drop(bars_c); bars_c = il2_hold(c);
    static V3 at[BARS * 12], up[BARS * 12];
    static float uv[BARS * 24];
    static int t[BARS * 18];
    for (int i = 0; i < BARS * 3; i++) { int f[6] = { i * 4, i * 4 + 1, i * 4 + 2, i * 4, i * 4 + 2, i * 4 + 3 }; memcpy(t + i * 6, f, sizeof f); }
    for (int i = 0; i < BARS * 12; i++) { at[i] = (V3){ i & 1 ? 9000 : -9000, i & 2 ? 9000 : -9000, i & 4 ? 9000 : -9000 }; up[i] = (V3){ 0, 1, 0 }; }      // so wide for the box around it: always in sight
    drop(&bars_go); drop(&bars_mesh); drop(&bars_mat);
    hv = mesh_raw(at, up, uv, BARS * 12, t, BARS * 18);
    if (!hv) return 0;
    bars_mesh = il2_hold(hv);
    mat = shader_material("Sprites/Default");
    if (!mat) return 0;
    bars_mat = il2_hold(mat);
    material_queue(mat, 3001);
    void *o = thing("DoggoLeveling_RebelBars", 0, (V3){ 0, 0, 0 }, il2_held(bars_mesh), mat);
    bars_go = o ? il2_hold(o) : 0;
    bars_were = BARS; bars_shown = 1;
    return o != 0;
}
static void box(int k, V3 at, V3 x, V3 y, float from, float to, float h, unsigned colour, float seen)
{
    V3 *v = (V3 *)il2_items(il2_held(bars_v)) + k * 4, a = vadd(at, vmul(x, from)), b = vadd(at, vmul(x, to)), up = vmul(y, h);
    unsigned char *c = (unsigned char *)il2_items(il2_held(bars_c)) + k * 16, col[4] = { colour >> 24, colour >> 16, colour >> 8, (unsigned char)((colour & 255) * seen) };
    v[0] = vsub(a, up); v[1] = vadd(a, up); v[2] = vadd(b, up); v[3] = vsub(b, up);
    for (int i = 0; i < 4; i++) memcpy(c + i * 4, col, 4);
}
static void bars(V3 eye, float dt)
{
    static View *of_[MOST + 1];
    static float far[MOST + 1];
    static double tried;
    int n = 0;
    for (int i = 0; i <= MOST && (seen_phase == SOLDIERS || seen_phase == RUSK); i++) {
        View *v = &view[i];
        if (v->id <= 0 || v->dead > 0 || !v->go) continue;
        if (now_s() > v->hit_at + .3) v->pale += clampf(v->left - v->pale, -1.2f * dt, 1.2f * dt);      // the pale piece waits a moment, then it follows
        float d = vdist(eye, (V3){ v->sx, v->sy + 2.05f, v->sz });
        if (d > BAR_FAR) continue;
        int k = n++;                                         // the nearest first
        for (; k > 0 && far[k - 1] > d; k--) { far[k] = far[k - 1]; of_[k] = of_[k - 1]; }
        far[k] = d; of_[k] = v;
    }
    int there = bars_go && il2_alive(il2_held(bars_go)) && il2_alive(il2_held(bars_mesh));
    if (!n) { if (there && bars_shown) { go_show(il2_held(bars_go), 0); bars_shown = 0; } return; }
    if (!there) { if (now_s() < tried) return; tried = now_s() + 1; if (!models_ready() || !make_bars()) return; }
    if (!bars_shown) { go_show(il2_held(bars_go), 1); bars_shown = 1; }
    if (n > BARS) n = BARS;
    for (int i = 0; i < n; i++) {                            // the farthest first: the near ones are drawn over them
        View *v = of_[n - 1 - i];
        float d = far[n - 1 - i], big = clampf(d / 10, 1, 1.5f), w = .28f * big, h = .032f * big, edge = .012f * big, seen = clamp01((BAR_FAR - d) / 5);
        V3 at = { v->sx, v->sy + 2.05f + .05f * big, v->sz }, z = vunit(vsub(eye, at)), x = vunit(vcross(z, (V3){ 0, 1, 0 })), y = vcross(x, z);      // x goes to my right: the bar gets shorter towards the left
        box(i * 3, at, x, y, -w - edge, w + edge, h + edge, 0x121620D7u, seen);
        box(i * 3 + 1, at, x, y, -w, -w + 2 * w * v->pale, h, 0xFFF0D0EBu, seen);
        box(i * 3 + 2, at, x, y, -w, -w + 2 * w * v->left, h, v->left > .66f ? 0x6FC24AFFu : v->left > .33f ? 0xE8A838FFu : 0xDC462EFFu, seen);
    }
    V3 *all = (V3 *)il2_items(il2_held(bars_v));
    for (int i = n * 12; i < bars_were * 12; i++) all[i] = (V3){ 0, -50, 0 };
    bars_were = n;
    void *m = il2_held(bars_mesh), *a[] = { il2_held(bars_v) }, *b[] = { il2_held(bars_c) };
    il2_call(m_bv, m, a); il2_call(m_bc, m, b);
}

// ---- every frame ----

/// Rusk and the soldiers close to me have all their joints, the others are one shape.
static void draw(View *v, int close_, float dt)
{
    double now = now_s();
    float t = (float)(now - v->act_at);
    int m = model_of(v->id), n = v->id ? SOLDIER_PARTS : PARTS;
    void *mat = paint_of(m), *go = il2_held(v->go);
    if (!mat) return;
    if (!il2_alive(go)) {
        go = thing("DoggoLeveling_Rebel", 0, (V3){ v->sx, v->sy, v->sz }, 0, 0);
        if (!go) return;
        il2_drop(v->go);
        v->go = il2_hold(go);
        for (int i = 0; i < PARTS; i++) { il2_drop(v->part[i]); v->part[i] = 0; }
        il2_drop(v->whole); v->whole = 0; v->frame = -1;
    }
    float a[PARTS][3], up, k = 1 - expf(-14 * dt), fall = 0, sink = 0, small = 1;
    pose(v->act, t, v->legs, a, &up);
    if (v->act == STRIKE || v->act == LUNGE) k = 1 - expf(-30 * dt);
    for (int i = 0; i < n; i++) for (int j = 0; j < 3; j++) v->turn[i][j] += (a[i][j] - v->turn[i][j]) * k;
    v->up += (up - v->up) * k;
    Q4 turn = qturn(0, v->syaw, 0);
    if (v->dead > 0) {
        float s = (float)(now - v->dead), f = clamp01(s / .55f);
        fall = 88 * f * f;
        if (s > 2.2f) { sink = .35f * clamp01((s - 2.2f) / .8f); small = clampf((3 - s) / .5f, .02f, 1); }
        if (s > .5f && !v->struck) { v->struck = 1; for (int i = 0; i < 3; i++) beast_bit(M_BDUST, vadd((V3){ v->sx, v->sy + .15f, v->sz }, vmul(v->way, .5f + i * .5f)), (V3){ 0, .5f, 0 }, .6f, .4f, 1.2f, 0); sfx("thud", (V3){ v->sx, v->sy, v->sz }, .5f, 3, 1.7f); }
        V3 axis = vcross((V3){ 0, 1, 0 }, v->way);
        float h = fall * PI / 360;
        turn = qmul((Q4){ axis.x * sinf(h), 0, axis.z * sinf(h), cosf(h) }, turn);
        close_ = close_ && v->part[0];
    }
    void *tr = go_transform(go);
    game_place(tr, (V3){ v->sx, v->sy + sink * -1 + (fall > 0 ? .12f * fall / 88 : 0), v->sz }, turn);
    if (small < 1) game_scale(tr, (V3){ small, small, small });
    if (close_ || !v->id) {
        if (!v->part[0]) {
            for (int i = 0; i < n; i++) { void *o = thing("part", tr, (V3){ 0, 0, 0 }, mesh_of(m, NUMBERS[i]), mat); v->part[i] = o ? il2_hold(o) : 0; }
            drop(&v->whole);
            v->frame = -1;
        }
        V3 at[PARTS];
        Q4 q[PARTS];
        joints(v->id, v->turn, v->up, at, q);
        for (int i = 0; i < n; i++) { void *p = go_transform(il2_held(v->part[i])); if (p) { tr_local(p, at[i]); tr_turn(p, q[i]); } }
        if (!v->id) for (int i = 0; i < 3; i++) { void *o = il2_held(v->part[K5 + i]); int on = seen_buckles >> i & 1; if (il2_alive(o) && ((v->whole_of >> i & 1) == on)) { go_show(o, on); v->whole_of = (v->whole_of & ~(1 << i)) | (!on << i); } }
        return;
    }
    int f = frame_of(v->act, t, v->legs);
    if (v->whole && f == v->frame) return;
    void *mesh = whole_of((v->id - 1) % 6, f);
    if (!mesh) return;
    if (v->part[0]) unpart(v);
    if (!v->whole) { void *o = thing("whole", tr, (V3){ 0, 0, 0 }, mesh, mat); v->whole = o ? il2_hold(o) : 0; } else go_mesh(il2_held(v->whole), mesh);
    v->frame = f;
}

static void speech(V3 me)
{
    float t = (float)(now_s() - seen_at);
    View *v = of(0);
    if (seen_phase != SPEECH || !v) { if (words && (seen_phase != SOLDIERS || t > 1.5f)) { sign_gone(words); words = 0; } if (!words) return; }
    V3 p = { v ? v->sx : 0, 2.85f + (v ? v->sy : 0), v ? v->sz : 0 };
    if (!words) words = sign("DoggoLeveling_Speech", p, 0, 2.2f);
    void *tr = game_transform(il2_held(words));
    if (tr) game_place(tr, p, qturn(0, yaw_of(vsub(p, me)), 0));
    if (seen_phase != SPEECH) return;
    int now = 0;
    while (now < LINES && t >= lines[now].at) now++;
    if (now == said || !now) return;
    said = now;
    char s[120];
    snprintf(s, sizeof s, "<b><color=#%s>%s</color></b>", now == LINES ? "FF7A5A" : "FFE9C8", lines[now - 1].text);
    sign_text(words, s);
    if (now == 5) return;                                    // she is silent
    sfx(now == LINES ? "rkyell" : "rkspeech", vup(p, -.6f), 1, now == LINES ? 25 : 9, now == LINES ? 1 : rnd(.92f, 1.08f));
}

static void her_line(V3 me)                                  // red: that is where she will shoot. And the way of her lunge on the ground
{
    double now = now_s();
    View *v = of(0);
    int k = line_.actor > 0 ? person_of(line_.actor) : -1;
    if (v && now < line_.ends && seen_phase == RUSK && (line_.actor <= 0 || k >= 0)) {
        if (!il2_alive(il2_held(line_go))) { il2_drop(line_go); void *o = simple_thing(M_RK_AIM); line_go = o ? il2_hold(o) : 0; }
        V3 from = spot_of(v, K), to = line_.actor > 0 ? people[k].mine ? vup(me, -.35f) : chest(k) : line_.to, way = vunit(vsub(to, from));
        float wide = line_.actor > 0 ? .012f : .035f, far = clear_way(from, way, 90);
        void *tr = go_transform(il2_held(line_go));
        if (tr) { game_place(tr, from, qlook(way)); game_scale(tr, (V3){ wide, wide, far }); }
    } else if (line_go) drop(&line_go);
    if (v && v->act == UP && !v->dead) {
        if (!il2_alive(il2_held(lane_go))) {
            il2_drop(lane_go);
            void *o = simple_thing(M_RK_LANE);
            lane_go = o ? il2_hold(o) : 0;
            if (o) { game_place(go_transform(o), (V3){ v->x, floor_of(v->x, v->z), v->z }, qturn(0, v->yaw, 0)); game_scale(go_transform(o), (V3){ 1.8f, 1, 8 }); sfx("rkspeech", (V3){ v->sx, 1.6f, v->sz }, .8f, 9, 1.35f); }
        }
    } else if (lane_go) drop(&lane_go);
}

/// The one they got comes back to the yard, away from all of them.
static void come_back(V3 me)
{
    static double alive;
    if (!got_me) return;
    double now = now_s();
    if (now - got_at > 25) { got_me = 0; return; }
    if (dead_or_grabbed() || now - got_at < 1) { alive = now; return; }
    if (now - alive < 1.5) return;
    got_me = 0;
    V3 p = middle(), best = rebels_at();
    if (inside() || hypotf(me.x - p.x, me.z - p.z) < 60) return;
    float most_ = -1;
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4, least = 1e9f;
        V3 q = forest_clear((V3){ p.x + cosf(a) * 20, 0, p.z + sinf(a) * 20 }, .6f);
        for (int k = 0; k <= MOST; k++) if (view[k].id >= 0 && !view[k].dead) least = fminf(least, hypotf(view[k].sx - q.x, view[k].sz - q.z));
        if (least > most_) { most_ = least; best = q; }
    }
    if (teleport(best, 1)) tell("Back to the fight!");
}

void rebels_tick(float dt)
{
    double now = now_s();
    V3 me;
    if (wait_from) waiting();
    baked = 0;
    if (!seen_phase) { if (gun_n) guns_back(); return; }
    if (!in_room || !training()) { nothing(); guns_back(); return; }
    if (am_host && !leads && rebels_here()) inherit();
    if (!am_host && leads) leads = 0;
    static double no_camp;                                   // other graphics build the camp again: that is only for a moment
    if (camp_shown()) no_camp = now;
    if (is_leading() && rebels_here() && (camp_wanted() != layout || now - no_camp > 15)) { over(0); tell("The camp is gone, and Captain Rusk with it"); return; }
    if (is_leading()) lead(dt);
    if (!seen_phase) return;
    if (!am_host && rebels_here() && now - heard > 12) { nothing(); guns_back(); return; }
    if (seen_phase == OVER && now - seen_at > 5) { nothing(); guns_back(); return; }
    if (!my_head(&me, 0)) return;
    pistols(seen_phase == SOLDIERS || seen_phase == RUSK);
    speech(me);
    if (seen_phase == SPEECH) { bake(); warned = 0; all_come((float)(now - seen_at) + GATHER); bell((float)(now - seen_at) + GATHER); }
    if (seen_phase == SOLDIERS) walked();
    if (!warned && (seen_phase == SOLDIERS || (seen_phase == SPEECH && now - seen_at > 13.2))) { warned = 1; V3 p = rebels_at(); sfx("crowdyell", vup((V3){ p.x, 0, p.z + 8 }, 1.6f), 1, 22, 1); }
    // who is close enough for all joints
    static const int all_joints[] = { 3, 4, 6, 8, 10, 12 };
    char close_[MOST + 1] = { 0 };
    for (int c = 0; c < all_joints[quality()]; c++) {
        int best = -1;
        float least = 14;
        for (int i = 0; i <= MOST; i++) { if (view[i].id <= 0 || close_[i]) continue; float d = hypotf(view[i].sx - me.x, view[i].sz - me.z) - (view[i].part[0] ? 1.5f : 0); if (d < least) { least = d; best = i; } }
        if (best < 0) break;
        close_[best] = 1;
    }
    for (int i = 0; i <= MOST; i++) {
        View *v = &view[i];
        if (v->id < 0) continue;
        if (v->dead > 0 ? now - v->dead > 3 && !(v->told > 0 && now - v->told < 1.2) : now - v->seen > 4) { gone(v); continue; }
        if (v->waits) { if (seen_phase == SPEECH) continue; v->waits = 0; }      // still in the house
        float ox = v->sx, oz = v->sz, k = 1 - expf(-(v->act == LUNGE ? 25 : 11) * dt);
        if (!v->dead) {
            v->sx += (v->x - v->sx) * k; v->sz += (v->z - v->sz) * k; v->syaw += angle_to(v->syaw, v->yaw) * k;
            v->legs += hypotf(v->sx - ox, v->sz - oz) * (v->act == WALK ? v->id ? 3.9f : 3.7f : v->id ? 2.9f : 2.5f);
        }
        int coming = gathering();
        v->sy += ((coming ? v->high : floor_of(v->sx, v->sz)) - v->sy) * (1 - expf(-(coming && !v->id ? 30 : 12) * dt));
        if (v->act == LEAP && !v->struck) { v->struck = 1; sfx("swordswing", (V3){ v->sx, v->sy + 1, v->sz }, .7f, 14, .6f); }
        if (v->act == LAND && !v->struck && v->high < 1) { v->struck = 1; sfx("thud", (V3){ v->sx, v->sy, v->sz }, .9f, 16, 1.1f); for (int q = 0; q < 4; q++) beast_bit(M_BDUST, vadd((V3){ v->sx, v->sy, v->sz }, vmul(ahead(q * 90), .5f)), vup(vmul(ahead(q * 90), 1.2f), .5f), .9f, .4f, 1.2f, 0); }
        draw(v, close_[i], dt);
        swords(v, me, ox, oz);
        if (!seen_phase) return;
    }
    if (rebels_here()) cut();
    bars(me, dt);
    for (int i = 0; i < 24; i++) if (bullets[i].who && !fly(&bullets[i], dt, me)) { drop(&bullets[i].go); bullets[i].who = 0; }
    for (int i = 0; i < 4; i++) if (flash[i].go && now > flash[i].ends) drop(&flash[i].go);
    her_line(me);
    come_back(me);
    View *r = of(0);
    if (seen_phase == RUSK && r && models_ready()) {         // her health, over her head
        if (!il2_alive(il2_held(bar))) { il2_drop(bar); il2_drop(fill); bar = frost_bar(&fill); void *b = go_transform(il2_held(bar)); if (b) game_scale(b, (V3){ .14f, .2f, .14f }); }
        void *b = go_transform(il2_held(bar)), *f = go_transform(il2_held(fill));
        V3 p = { r->sx, r->sy + 2.5f, r->sz };
        if (b) game_place(b, p, qlook(vsub(p, me)));
        boss_left = seen_health;
        if (f) game_scale(f, (V3){ clampf(seen_health, .001f, 1), 1, 1 });
    } else if (bar) { il2_drop(fill); fill = 0; drop(&bar); }
}
