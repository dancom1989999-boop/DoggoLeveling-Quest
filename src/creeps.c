// The monsters of Deep Caverns, from 70 metres below the old halls on. The same as Creeps.cs of the PC version, with the same messages. The Pale One crawls after you on the way you
// came, and stands still while you look at it. The Angler hangs from the ceiling with a lantern that is none. Made by tools/cave/creeps.py (shapes) and cavesounds.py (sounds).
#include "creeps.h"
#include "air.h"
#include "forest.h"
#include "frost.h"
#include "game.h"
#include "kit.h"
#include "menu.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

__asm__(".section .rodata\n.balign 4\n.global creeps_bin\n.hidden creeps_bin\ncreeps_bin:\n.incbin \"" SRC "/creeps.bin\"\n.balign 4\n.previous\n"); extern const unsigned char creeps_bin[];
#define TOP -70.f                                            // below this they live
#define S 1.45f                                              // how much bigger than in the file
#define HIGH (.92f * S)                                      // how high its back is
enum { BODY, HEAD, JAW, ARM, FORE, THIGH, SHIN, SAC, LIP, LAMP, TONGUE, SHAPES };
enum { CREEPING, FROZEN, RISING, CHARGING, FLEEING, DYING };
typedef struct {
    V3 pos, up, fwd, want, want_up, want_fwd, look, foot[4], from[4], to[4];
    int act, actor, is, mine, stands;
    double since, heard, dead, next_twitch;
    float jaws, rise, hp, twitch, tilt, t[4];
    uint32_t go[12];
} Pale;
static Pale mine, others[12];
static V3 trail[160];
static int trail_n, step;
static double comes = -1, next_send, next_sound, next_glow, breathed, quiet_until;
static float stare, leap = -1;
static V3 leap_from;
static uint32_t shape[SHAPES * 2], skin;                     // the second half: the same in a mirror
static int bad;
static const V3 home[4] = { { .66f, 0, 1.12f }, { -.66f, 0, 1.12f }, { .62f, 0, -.82f }, { -.62f, 0, -.82f } };
static const float spots[][4] = { { -189.7f, -314.2f, 10.6f, 12.0f }, { -138.3f, -162.0f, 124.2f, 11.4f }, { 99.5f, -323.4f, -134.8f, 11.3f }, { 326.0f, -328.8f, 168.6f, 11.4f }, { -245.9f, -162.9f, 362.7f, 9.8f }, { 47.1f, -403.1f, 412.4f, 11.3f }, { 197.3f, -325.1f, -26.2f, 11.7f }, { 327.3f, -337.8f, 54.7f, 11.4f }, { -331.2f, -331.7f, -287.7f, 10.9f }, { 116.4f, -240.5f, -80.7f, 11.5f }, { 384.3f, -338.5f, 471.4f, 10.7f }, { 138.2f, -434.0f, 378.8f, 11.7f }, { -251.0f, -391.0f, 300.0f, 9.7f }, { 130.9f, -230.1f, 76.6f, 12.0f }, { -22.0f, -417.5f, 117.0f, 9.9f }, { 293.0f, -336.6f, -65.7f, 12.0f }, { -223.0f, -317.5f, -133.6f, 11.5f }, { -25.6f, -321.9f, -166.4f, 11.7f }, { -92.5f, -415.4f, 416.0f, 11.4f }, { 181.7f, -551.6f, 276.2f, 11.8f }, { -144.5f, -317.3f, -192.3f, 11.8f }, { 211.4f, -176.0f, 115.8f, 10.2f }, { 15.0f, -137.6f, 34.9f, 11.6f }, { -153.0f, -309.3f, 123.7f, 11.2f }, { -244.7f, -431.4f, 158.6f, 11.6f }, { -166.4f, -164.3f, 231.1f, 10.5f }, { -180.0f, -425.7f, 243.7f, 12.0f }, { -236.7f, -224.7f, -54.2f, 11.8f } };                 // x, y, z of the ceiling, and how deep its lantern hangs
static const V3 safe[] = { { -256, -94, 99 }, { -62, -94, 95 }, { 287, -101, 27 }, { 170, -89, 551 }, { 129, -89, 685 }, { -388, -179, 503 }, { 375, -197, 412 }, { 363, -197, 254 }, { -169, -177, -181 }, { 45, -177, -170 }, { -486, -271, 130 }, { 225, -263, 183 }, { 43, -261, 791 }, { 160, -261, 670 }, { -185, -363, 446 }, { -4, -363, 312 }, { 375, -351, -121 }, { 476, -347, 683 }, { 77, -449, 404 }, { 271, -449, 563 }, { -344, -445, 215 }, { -75, -441, -187 }, { 73, -351, 190 }, { 262, -334, 6 }, { 152, -343, -95 }, { -175, -332, -221 }, { 160, -191, 60 }, { -311, -238, 41 }, { -57, -253, -97 }, { 44, -438, 67 }, { -67, -69, 645 }, { -271, -180, 400 }, { 288, -69, 219 }, { -240, -64, 258 }, { -144, -330, 194 }, { -189, -329, -71 }, { 181, -99, 316 }, { 389, -350, 515 }, { 285, -347, 301 }, { -279, -442, -27 }, { 116, -264, 342 }, { 92, -264, 535 }, { -31, -91, -63 }, { -211, -91, -49 }, { -309, -194, -243 }, { -416, -264, -87 }, { -319, -339, -177 }, { 248, -251, -220 }, { -425, -441, -129 }, { 34, -589, 312 }, { -407, -585, -17 }, { 289, -571, -98 }, { -38, -591, 584 }, { -351, -585, 190 }, { -399, -346, -264 }, { 423, -572, 22 }, { 520, -349, 568 } };                         // stations and secret rooms: nothing comes there
#define SPOTS (int)(sizeof spots / sizeof *spots)
#define SAFE (int)(sizeof safe / sizeof *safe)
static char dead[sizeof spots / sizeof *spots];
static int hangs = -1, state;                                // state: 0 it waits, 1 it draws in, 2 it strikes, 3 it goes up again, 4 its lantern is cut off
static double state_at;
static float hang_, drop, lips;
static V3 lamp_at, mouth_at;
static uint32_t ang[9];                                      // the sac, what it hangs on, five lips, tongue, lamp

int creeps_on(void) { return pr_get("off_creeps") != 1; }
void creeps_switch(void) { pr_put("off_creeps", creeps_on()); if (!creeps_on()) creeps_clear(); note("Cave monsters: %s", creeps_on() ? "on" : "off"); }

// ---- shapes ----

static int ready(void)
{
    if (bad || !models_ready()) return 0;
    if (il2_alive(il2_held(skin)) && il2_alive(il2_held(shape[0]))) return 1;
    const unsigned char *p = creeps_bin;
    int parts, cn;
    if (memcmp(p, "DGC1", 4)) { bad = 1; return 0; }
    memcpy(&parts, p + 4, 4); memcpy(&cn, p + 8, 4); p += 12;
    if (parts != SHAPES || cn < 1 || cn > 64) { bad = 1; return 0; }
    uint32_t colours[64];
    static unsigned char px[64 * 4 * 4];
    for (int i = 0; i < cn; i++, p += 3) {
        colours[i] = (uint32_t)p[0] << 16 | p[1] << 8 | p[2];
        for (int k = 0; k < 4; k++) { unsigned char *o = &px[(i * 4 + k) * 4]; memcpy(o, p, 3); o[3] = i == 46 ? 255 : 51; }
    }
    if (!il2_alive(il2_held(skin))) {
        void *m = material_of(colours, cn, 0);
        if (!m) return 0;
        material_picture(m, 0, texture_raw(px, cn * 4, 1, 0), 1);      // down there is no light: a little of its own, so that you just see it
        il2_drop(skin); skin = il2_hold(m);
    }
    for (int k = 0; k < parts; k++) {
        float scale; int vn, tn;
        memcpy(&scale, p, 4); memcpy(&vn, p + 4, 4); memcpy(&tn, p + 8, 4); p += 12;
        const unsigned char *pn = p + 6 * vn, *pc = pn + 3 * vn, *pt = pc + vn;
        V3 *v = malloc(vn * sizeof(V3)), *n = malloc(vn * sizeof(V3));
        float *uv = malloc(vn * 8);
        int *t = malloc(tn * sizeof(int));
        for (int side = 0; side < 2 && v && n && uv && t; side++) {
            float s = side ? -1 : 1;
            for (int i = 0; i < vn; i++) {
                int16_t c[3];
                memcpy(c, p + 6 * i, 6);
                v[i] = (V3){ s * c[0] / 32767.f * scale, c[1] / 32767.f * scale, c[2] / 32767.f * scale };
                n[i] = (V3){ s * (signed char)pn[3 * i] / 127.f, (signed char)pn[3 * i + 1] / 127.f, (signed char)pn[3 * i + 2] / 127.f };
                uv[2 * i] = (pc[i] + .5f) / cn; uv[2 * i + 1] = .75f;
            }
            for (int i = 0; i < tn; i++) { uint16_t x; memcpy(&x, pt + 2 * i, 2); t[i] = x; }
            if (side) for (int i = 0; i + 2 < tn; i += 3) { int x = t[i]; t[i] = t[i + 1]; t[i + 1] = x; }
            void *m = mesh_raw(v, n, uv, vn, t, tn);
            il2_drop(shape[k + side * SHAPES]); shape[k + side * SHAPES] = m ? il2_hold(m) : 0;
            if (!m) bad = 1;
        }
        free(v); free(n); free(uv); free(t);
        p = pt + 2 * tn;
    }
    return !bad;
}
static uint32_t piece(int which, int mirror, float size)
{
    void *o = thing("DoggoLeveling_creep", 0, (V3){ 0, 0, 0 }, il2_held(shape[which + (mirror ? SHAPES : 0)]), il2_held(skin));
    if (!o) return 0;
    game_scale(go_transform(o), (V3){ size, size, size });
    return il2_hold(o);
}
static void put(uint32_t h, V3 at, Q4 q) { void *o = il2_held(h); if (il2_alive(o)) game_place(go_transform(o), at, q); }
static void stretch(uint32_t h, V3 s) { void *o = il2_held(h); if (il2_alive(o)) game_scale(go_transform(o), s); }
static void drop_all(uint32_t *h, int n) { for (int i = 0; i < n; i++) { void *o = il2_held(h[i]); if (il2_alive(o)) game_destroy(o); il2_drop(h[i]); h[i] = 0; } }

/// y stays where it is, z as near as it can be to what was asked for.
static Q4 basis(V3 y, V3 z)
{
    y = vunit(y);
    z = vsub(z, vmul(y, vdot(y, z)));
    if (vdot(z, z) < 1e-6f) z = vcross(y, fabsf(y.x) < .9f ? (V3){ 1, 0, 0 } : (V3){ 0, 0, 1 });
    z = vunit(z);
    V3 x = vcross(y, z);
    float t = x.x + y.y + z.z, s;
    if (t > 0) { s = sqrtf(t + 1) * 2; return (Q4){ (y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, s / 4 }; }
    if (x.x > y.y && x.x > z.z) { s = sqrtf(1 + x.x - y.y - z.z) * 2; return (Q4){ s / 4, (y.x + x.y) / s, (z.x + x.z) / s, (y.z - z.y) / s }; }
    if (y.y > z.z) { s = sqrtf(1 + y.y - x.x - z.z) * 2; return (Q4){ (y.x + x.y) / s, s / 4, (z.y + y.z) / s, (z.x - x.z) / s }; }
    s = sqrtf(1 + z.z - x.x - y.y) * 2; return (Q4){ (z.x + x.z) / s, (z.y + y.z) / s, s / 4, (x.y - y.x) / s };
}
static V3 slerp(V3 a, V3 b, float k) { V3 v = vlerp(a, b, k); return vlen(v) < .01f ? b : vunit(v); }
/// The cave at this place: only rock and what we built, never players or titans.
static int ray(V3 from, V3 way, float far, V3 *at, V3 *normal)
{
    static void *m;
    if (!m) m = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32");
    float hit[16] = { 0 };
    int layers = 1, no_triggers = 1;
    void *a[] = { &from, &way, hit, &far, &layers, &no_triggers }, *r = m ? il2_call(m, 0, a) : 0;
    if (!r || !UNBOX(r, unsigned char)) return 0;
    if (at) *at = (V3){ hit[0], hit[1], hit[2] };
    if (normal) *normal = (V3){ hit[3], hit[4], hit[5] };
    return 1;
}
/// The closest thing to stand on: the floor if there is one, else a wall or the ceiling.
static int stand(V3 p, V3 up, V3 *at, V3 *normal)
{
    V3 h, n, d[] = { vmul(up, -1), { 0, -1, 0 }, { -1, 0, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { 0, 1, 0 } };
    if (ray(p, d[1], 9, &h, &n)) { *at = h; if (normal) *normal = n; return 1; }
    float best = 1e9f;
    for (int i = 0; i < 7; i++) if (ray(p, d[i], i == 1 ? 60 : 22, &h, &n) && vdist(h, p) < best) { best = vdist(h, p); *at = h; if (normal) *normal = n; }
    return best < 1e8f;
}
static V3 on_floor(V3 p, V3 up) { V3 at = p; stand(p, up, &at, 0); return at; }

// ---- the Pale One ----

static void forget_pale(Pale *p) { drop_all(p->go, 12); p->stands = 0; }
static void angler_away(void) { drop_all(ang, 9); hangs = -1; state = 0; drop = 0; }
void creeps_clear(void)
{
    forget_pale(&mine); mine.is = 0;
    for (int i = 0; i < 12; i++) { forget_pale(&others[i]); others[i].is = 0; }
    trail_n = step = 0; comes = -1; stare = 0; leap = -1;
    angler_away(); memset(dead, 0, sizeof dead);
}
static void limb(Pale *p, V3 a, V3 foot, float l1, float l2, V3 pole, V3 outward, int go)
{
    V3 d = vsub(foot, a);
    float l = fminf(vlen(d), (l1 + l2) * .995f);
    d = vunit(d);
    float c = clampf((l1 * l1 + l * l - l2 * l2) / (2 * fmaxf(l, .01f)), -l1, l1), h = sqrtf(fmaxf(0, l1 * l1 - c * c));
    pole = vunit(vsub(pole, vmul(d, vdot(pole, d))));
    V3 knee = vadd(vadd(a, vmul(d, c)), vmul(pole, h)), end = vadd(a, vmul(d, l));
    put(p->go[go], a, basis(vsub(a, knee), outward)); put(p->go[go + 1], knee, basis(vsub(knee, end), outward));
}
static float towards(float a, float b, float by) { return a < b ? fminf(a + by, b) : fmaxf(a - by, b); }
/// Puts every bone where it belongs. Its hands and feet stay where they stand until they have to take a step.
static void pose(Pale *p, float dt)
{
    double now = now_s();
    float s_ = (float)fmod(now, 1000);
    Q4 q = basis(p->up, p->fwd);
    if (!p->stands) {
        static const signed char w[12][2] = { { BODY, 0 }, { HEAD, 0 }, { JAW, 0 }, { JAW, 1 }, { ARM, 0 }, { FORE, 0 }, { ARM, 1 }, { FORE, 1 }, { THIGH, 0 }, { SHIN, 0 }, { THIGH, 1 }, { SHIN, 1 } };
        for (int i = 0; i < 12; i++) p->go[i] = piece(w[i][0], w[i][1], S);
        for (int i = 0; i < 4; i++) { p->foot[i] = p->from[i] = p->to[i] = vadd(p->pos, qrot(q, vmul(home[i], S))); p->t[i] = 1; }
        p->stands = 1;
    }
    int charge = p->act == RISING || p->act == CHARGING;
    p->rise = towards(p->rise, p->act == RISING ? 1 : p->act == CHARGING ? .35f : 0, dt * 4);
    p->jaws = towards(p->jaws, p->act == DYING ? .6f : charge ? 1 : p->act == FROZEN ? .30f + .08f * sinf(s_ * 3) : .10f + .08f * sinf(s_ * 2.1f), dt * 5);
    float sink = p->dead > 0 ? clamp01((float)(now - p->dead) * 2.2f) : 0;
    V3 body = vadd(p->pos, vmul(p->up, HIGH * (1 - .80f * sink) + p->rise * .55f * S + (p->act == FROZEN ? 0 : .03f * sinf(s_ * 5))));
    Q4 bq = qmul(q, qturn(-48 * p->rise + 6 * sink, 0, 70 * sink));
    put(p->go[0], body, bq);
    for (int i = 0; i < 4; i++) {                            // hands and feet: two across from each other at a time
        V3 want = vadd(p->pos, qrot(q, vmul(home[i], S)));
        if (p->t[i] >= 1) {
            float off = vdist(want, p->foot[i]);
            if (off > 4) { p->foot[i] = want; continue; }
            if (sink > 0 || off < .42f * S || p->t[i ^ 1] < .6f) continue;
            V3 aim = vadd(want, vmul(vunit(vsub(want, p->foot[i])), .34f * S)), h;
            p->from[i] = p->foot[i]; p->to[i] = ray(vadd(aim, vmul(p->up, 1.4f)), vmul(p->up, -1), 3.4f, &h, 0) ? h : aim; p->t[i] = 0;
        }
        p->t[i] = fminf(1, p->t[i] + dt / (charge || p->act == FLEEING ? .10f : .17f));
        p->foot[i] = vadd(vlerp(p->from[i], p->to[i], p->t[i]), vmul(p->up, sinf(p->t[i] * PI) * .34f * S));
        if (p->t[i] >= 1) { char n[12] = "creepstep1"; n[9] = '1' + rand() % 3; sfx(n, p->foot[i], .8f, 4.5f, rnd(.85f, 1.15f)); }
    }
    for (int k = 0; k < 2; k++) {
        float s = k ? -1 : 1;
        V3 hand = vadd(p->foot[k], vmul(qrot(bq, (V3){ s * .25f, .55f, .85f }), S * p->rise)), out = qrot(q, (V3){ s * .25f, 0, 1 });
        limb(p, vadd(body, vmul(qrot(bq, (V3){ s * .33f, .07f, .62f }), S)), hand, .95f * S, 1.f * S, vadd(p->up, qrot(q, (V3){ s * .55f, 0, -.35f })), out, 4 + k * 2);
        limb(p, vadd(body, vmul(qrot(bq, (V3){ s * .20f, -.01f, -.62f }), S)), p->foot[2 + k], .80f * S, .86f * S, vadd(p->up, qrot(q, (V3){ s * .55f, 0, .1f })), out, 8 + k * 2);
    }
    if (now > p->next_twitch) { p->next_twitch = now + (charge ? .05f : rnd(.15f, 1.6f)); p->tilt = charge ? rnd(-25, 25) : rnd(0, 1) < .3f ? rnd(-65, 65) : rnd(-12, 12); }      // the head turns to you, in jerks
    p->twitch = lerpf(p->twitch, p->tilt, 1 - expf(-28 * dt));
    V3 neck = vadd(body, vmul(qrot(bq, (V3){ 0, .13f, .90f }), S)), ahead = qrot(bq, (V3){ 0, 0, 1 }), to = vsub(p->look, neck);
    to = vlen(to) > .1f ? vunit(to) : ahead;
    float turn = acosf(clampf(vdot(ahead, to), -1, 1)) * 180 / PI, most = 78 * (1 - sink);
    if (turn > most) to = slerp(ahead, to, most / turn);
    Q4 hq = qmul(basis(vlerp(p->up, qrot(bq, (V3){ 0, 1, 0 }), .5f), to), qturn(0, 0, 0));
    { V3 up = vsub(p->up, vmul(to, vdot(p->up, to))); if (vlen(up) > .05f) hq = basis(vunit(up), to); }
    hq = qmul(hq, qturn(0, 0, p->twitch));
    put(p->go[1], neck, hq);
    for (int k = 0; k < 2; k++) { float s = k ? -1 : 1; put(p->go[2 + k], vadd(neck, vmul(qrot(hq, (V3){ s * .062f, -.03f, .10f }), S)), qmul(hq, qturn(0, s * p->jaws * 52, 0))); }
}

static int hidden(V3 eye, V3 to) { float l = vdist(to, eye); return l > 2 && ray(eye, vunit(vsub(to, eye)), l - 1.6f, 0, 0); }
static int at_rest(V3 p, float far) { for (int i = 0; i < SAFE; i++) if (vdist(safe[i], p) < far) return 1; return 0; }
static void act(Pale *p, int a) { p->act = a; p->since = now_s(); }
static void go_to(Pale *p, V3 to, float speed, float dt)
{
    V3 way = vsub(to, p->pos), h, n;
    float l = vlen(way);
    if (l < .2f) return;
    V3 next = vadd(p->pos, vmul(vunit(way), fminf(speed * dt, l)));
    if (ray(vadd(next, vmul(p->up, 1.6f)), vmul(p->up, -1), 4, &h, &n)) { next = vlerp(next, h, 1 - expf(-14 * dt)); p->up = slerp(p->up, n, 1 - expf(-6 * dt)); }
    p->pos = next;
    p->fwd = slerp(p->fwd, vunit(way), 1 - expf(-7 * dt));
}
/// Along the way I came; when it is close and sees me: straight to me.
static void walk(Pale *p, V3 me, float speed, float dt, int straight)
{
    V3 to = on_floor(me, p->up);
    if (!straight) {
        step = step < 0 ? 0 : step > trail_n - 1 ? trail_n - 1 : step;
        V3 there = on_floor(trail[step], p->up);
        while (step < trail_n - 1 && vdist(there, p->pos) < 2.2f) there = on_floor(trail[++step], p->up);
        if (step < trail_n - 1) to = there;
    }
    go_to(p, to, speed, dt);
}
static void screams(Pale *p) { act(p, RISING); sfx("creepscream", vadd(p->pos, vmul(p->up, HIGH)), 1, 16, rnd(.92f, 1.08f)); }

static void lead(V3 me, V3 ahead, float dt)
{
    double t = now_s();
    if (!trail_n || vdist(trail[trail_n - 1], me) > 2) {     // the way I came
        if (trail_n && vdist(trail[trail_n - 1], me) > 30) { trail_n = step = 0; if (mine.is) { forget_pale(&mine); mine.is = 0; comes = t + 30; } }      // I was put somewhere else
        if (trail_n == 160) { memmove(trail, trail + 40, 120 * sizeof *trail); trail_n = 120; step = step > 40 ? step - 40 : 0; }
        trail[trail_n++] = me;
    }
    int rest = at_rest(me, 15);
    if (comes < 0) comes = t + rnd(25, 55);
    if (t > next_sound && !rest) {                           // something is down here
        int first = !next_sound;
        next_sound = t + rnd(22, 50);
        V3 way = rball(); way.y *= .3f;
        if (!first) sfx(rand() & 1 ? "cavemoan" : "cavewhisper", vadd(me, vmul(vunit(way), rnd(14, 26))), .8f, 9, rnd(.85f, 1.1f));
    }
    Pale *p = &mine;
    if (!p->is) {
        if (rest) { if (comes < t + 12) comes = t + 12; return; }
        if (t < comes || trail_n < 14) return;
        for (int i = 0; i < 12; i++) if (others[i].is && vdist(others[i].pos, me) < 60) { comes = t + 15; return; }      // one is enough
        float back = 0;
        int i = trail_n - 1;
        while (i > 0 && back < 42) { back += vdist(trail[i], trail[i - 1]); i--; }
        V3 at, up;
        if (back < 26 || !stand(trail[i], (V3){ 0, 1, 0 }, &at, &up) || (vdot(vunit(vsub(at, me)), ahead) > .6f && !hidden(me, vadd(at, up)))) { comes = t + 4; return; }
        memset(p, 0, sizeof *p);
        p->is = p->mine = 1; p->pos = at; p->up = vunit(up); p->fwd = vunit(vsub(me, at)); p->look = me; p->hp = 1000; step = i; stare = 0; leap = -1; breathed = 0;
        act(p, CREEPING);
    }
    V3 mid = vadd(p->pos, vmul(p->up, HIGH));
    float far = vdist(mid, me), since = (float)(t - p->since);
    p->look = me;
    int seen = far < 60 && vdot(vunit(vsub(mid, me)), ahead) > (far < 10 ? .62f : .80f) && !hidden(me, mid);
    if (p->act == CREEPING || p->act == FROZEN) {
        if (rest || far > 110 || t < quiet_until) act(p, FLEEING);
        else if (seen) {
            if (p->act != FROZEN) act(p, FROZEN);
            stare += dt;
            if ((far < 11 && stare > 1.5f) || far < 6) screams(p);
            else if (stare > 7) act(p, FLEEING);
        } else {
            stare = fmaxf(0, stare - dt * .5f);
            if (p->act != CREEPING) act(p, CREEPING);
            if (far < 13 && t > breathed) { breathed = t + 7; sfx("creepbreath", mid, 1, 5, rnd(.9f, 1.05f)); }
            if (far < 5.5f) screams(p);
            else walk(p, me, far > 30 ? 11 : far > 15 ? 7.5f : 4.6f, dt, 0);
        }
    } else if (p->act == RISING) { if (since > .55f) { act(p, CHARGING); leap = -1; } }
    else if (p->act == CHARGING) {
        if (leap >= 0) {
            leap += dt / .42f;
            p->pos = vlerp(leap_from, vsub(me, vmul(p->up, HIGH * .8f)), leap * leap); p->fwd = slerp(p->fwd, vunit(vsub(me, p->pos)), .3f);
            if (leap >= 1) {
                if (vdist(vadd(p->pos, vmul(p->up, HIGH)), me) < 3 && !im_dead()) { sfx("anglersnap", me, 1, 9, 1.15f); frost_got("The Pale One got you. Look behind you down there"); }
                leap = -1; comes = t + rnd(70, 130); act(p, FLEEING);
            }
        } else if (far < 8.5f && !hidden(mid, me)) { leap = 0; leap_from = p->pos; }
        else if (since > 5 || rest) act(p, FLEEING);
        else walk(p, me, 15, dt, far < 20 && !hidden(mid, me));
    } else if (p->act == FLEEING) {
        if (step > trail_n - 1) step = trail_n - 1;
        V3 there = on_floor(trail[step], p->up);
        if (vdist(there, p->pos) < 2.5f && step > 0) step--;
        go_to(p, there, 17, dt);
        if (since > 6 || far > 48 || (!step && since > 1.5f)) { forget_pale(p); p->is = 0; if (comes < t + 45) comes = t + rnd(45, 100); return; }
    } else if (since > 4) { p->pos.y -= dt * .8f; if (since > 7) { forget_pale(p); p->is = 0; comes = t + rnd(120, 200); return; } }
    if (in_room && t > next_send) { next_send = t + .16; net_msg(0, 0, "creep", "vvvi", p->pos, p->up, p->fwd, p->act); }
}

// ---- blades, and what the others see ----

static float near_(V3 p, const Pale *c)
{
    V3 f = qrot(basis(c->up, c->fwd), (V3){ 0, 0, 1 }), b = vadd(c->pos, vmul(c->up, HIGH + c->rise * .6f)), a = vadd(b, vmul(f, -.9f)), ab = vmul(f, 2.8f);
    return vdist(p, vadd(a, vmul(ab, clamp01(vdot(vsub(p, a), ab) / vdot(ab, ab)))));
}
static void wound(int amount, const char *who)
{
    Pale *c = &mine;
    if (!c->is || c->act == DYING) return;
    c->hp -= amount < 0 ? 0 : amount > 3000 ? 3000 : amount;
    sfx("creephurt", vadd(c->pos, vmul(c->up, HIGH)), 1, 12, rnd(.9f, 1.1f));
    leap = -1;
    if (c->hp > 0) { act(c, FLEEING); comes = now_s() + rnd(18, 35); return; }
    c->dead = now_s(); act(c, DYING);
    if (who) tell("%s killed your Pale One", who); else { pr_found(150); tell("You killed a Pale One! +150 coins"); }
}
static void hurt(Pale *c, V3 at, int amount)
{
    kit_cut(at, amount);
    if (!c->mine) net_msg(1, c->actor, "creephit", "i", amount); else wound(amount, 0);
}
static void state_to(int s) { state = s; state_at = now_s(); }
static void lamp_cut(V3 at)
{
    kit_cut(at, 900); sfx("creephurt", mouth_at, 1, 12, .7f);
    for (int i = 0; i < 10; i++) { Air a = { AIR_STAR, 1, lamp_at, vmul(rball(), 5), .8f, .35f, .05f, 4, .5f, 7, 0xFFB050FF }; air_add(&a); }
    dead[hangs] = 1; state_to(4); pr_found(100); tell("The lantern was bait. You cut it off! +100 coins");
}
static void cut(void)
{
    for (int h = 0; h < 2; h++) {
        V3 e[5], at = { 0, 0, 0 };
        Pale *c = 0;
        int lamp = 0;
        if (!blade_edge(h, e)) continue;
        for (int i = 0; i < 5 && !c; i++) {
            if (mine.is && mine.act != DYING && near_(e[i], &mine) < .55f) { c = &mine; at = e[i]; }
            for (int k = 0; k < 12 && !c; k++) if (others[k].is && others[k].act != DYING && near_(e[i], &others[k]) < .55f) { c = &others[k]; at = e[i]; }
        }
        for (int i = 0; i < 5 && !c && !lamp && hangs >= 0 && state < 3; i++) if (vdist(e[i], lamp_at) < .75f || (state == 2 && vdist(e[i], mouth_at) < 1.6f)) { lamp = 1; at = e[i]; }
        if ((!c && !lamp) || !blade_in(CUT_CREEP, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, WEAR_WEAK);
        if (c) hurt(c, at, force); else lamp_cut(at);
    }
}
/// A boomerang came by here, or a thunder spear went off.
void creeps_thrown(V3 p, float reach, int amount)
{
    static double next;
    if (now_s() < next) return;
    Pale *c = mine.is && mine.act != DYING && near_(p, &mine) < reach ? &mine : 0;
    for (int k = 0; k < 12 && !c; k++) if (others[k].is && others[k].act != DYING && near_(p, &others[k]) < reach) c = &others[k];
    if (c) { next = now_s() + .4; hurt(c, p, amount); }
    if (hangs >= 0 && state < 3 && (vdist(p, lamp_at) < reach || vdist(p, mouth_at) < reach + 1)) lamp_cut(lamp_at);
}
int creeps_message(int from, void **d, int n)
{
    if (il2_text_is(d[0], "creep")) {
        if (n < 5 || !creeps_on() || !il2_is(d[1], "Vector3") || !il2_is(d[2], "Vector3") || !il2_is(d[3], "Vector3") || !il2_is(d[4], "Int32")) return 1;
        V3 at = UNBOX(d[1], V3), up = UNBOX(d[2], V3), fwd = UNBOX(d[3], V3);
        int a = UNBOX(d[4], int32_t), i = 0;
        if (a < 0 || a > DYING || !vfine(at) || !vfine(up) || !vfine(fwd) || vlen(up) < .3f || !net_few(from, NET_CREEP, 12, 1)) return 1;
        while (i < 12 && !(others[i].is && others[i].actor == from)) i++;
        if (i == 12) { for (i = 0; i < 12 && others[i].is; i++); if (i == 12) return 1; memset(&others[i], 0, sizeof others[i]); others[i].is = 1; others[i].actor = from; others[i].pos = at; others[i].up = vunit(up); others[i].fwd = vunit(fwd); }
        Pale *p = &others[i];
        p->want = at; p->want_up = vunit(up); p->want_fwd = vunit(fwd); p->heard = now_s();
        if (a != p->act) { if (a == RISING) sfx("creepscream", at, 1, 16, 1); if (a == DYING) p->dead = now_s(); act(p, a); }
        return 1;
    }
    if (il2_text_is(d[0], "creephit")) { int a = n > 1 && il2_is(d[1], "Int32") ? UNBOX(d[1], int32_t) : 0; if (a > 0 && net_few(from, NET_CREEPHIT, 4, 1)) wound(a, person_name(from)); return 1; }
    return 0;
}
static void theirs(V3 me, float dt)
{
    for (int i = 0; i < 12; i++) {
        Pale *p = &others[i];
        if (!p->is) continue;
        if (now_s() - p->heard > 1.5) { forget_pale(p); p->is = 0; continue; }
        float k = 1 - expf(-9 * dt);
        p->pos = vdist(p->pos, p->want) > 12 ? p->want : vlerp(p->pos, p->want, k); p->up = slerp(p->up, p->want_up, k); p->fwd = slerp(p->fwd, p->want_fwd, k);
        p->look = vadd(p->pos, vmul(p->fwd, 5));
        for (int j = 0; j < people_n; j++) if (people[j].actor == p->actor && people[j].seen) p->look = people[j].head;
        if (vdist(p->pos, me) > 90 || me.y > TOP) { forget_pale(p); continue; }
        if (ready()) pose(p, dt);
    }
}

// ---- the Angler ----

static V3 where(int i) { return (V3){ spots[i][0], spots[i][1] - 4, spots[i][2] }; }
static void glow(float from, float to, unsigned colour) { Air a = { AIR_GLOW, 1, lamp_at, { 0, 0, 0 }, .34f, from, to, 0, 0, 0, colour }; air_add(&a); }
static void anglers(V3 me, float dt)
{
    double now = now_s();
    float t = (float)fmod(now, 1000), since = (float)(now - state_at);
    if (hangs < 0 || (state == 0 && vdist(where(hangs), me) > 75) || (state == 4 && since > 3)) {
        int best = -1;
        float near = 70;
        for (int i = 0; i < SPOTS; i++) { float d = vdist(where(i), me); if (d < near && !dead[i]) { near = d; best = i; } }
        if (best != hangs) { angler_away(); hangs = best; state_to(0); lips = 0; since = 0; }
        if (best < 0) return;
        hang_ = spots[best][3];
    }
    if (!ang[0]) {
        ang[0] = piece(SAC, 0, 1.15f); ang[1] = piece(TONGUE, 0, 1); ang[7] = piece(TONGUE, 0, 1); ang[8] = piece(LAMP, 0, 1);
        for (int i = 2; i < 7; i++) ang[i] = piece(LIP, 0, 1.15f);
    }
    const float *s = spots[hangs];
    V3 top = { s[0], s[1] + .25f, s[2] }, one;
    float flat = hypotf(me.x - s[0], me.z - s[2]), below = top.y - me.y;
    if (state == 0) {
        hang_ = towards(hang_, s[3], dt * 1.5f); drop = towards(drop, 0, dt * 3); lips = towards(lips, 0, dt);
        if (flat < 4.2f && below > .5f && below < s[3] + 5 && since > 2 && !im_dead()) { state_to(1); sfx("anglerdraw", lamp_at, 1, 7, 1); }
    } else if (state == 1) { hang_ = lerpf(s[3], 2.6f, since / .8f); lips = clamp01(since / .5f); if (since > .85f) { state_to(2); sfx("creepscream", top, .8f, 12, .62f); } }
    else if (state == 2) {
        drop = lerpf(0, fminf(s[3] + .6f, fmaxf(3, below - 1.2f)), since / .20f);
        if (since > .22f && lips > 0) {
            lips = 0; sfx("anglersnap", mouth_at, 1, 12, 1);
            if (flat < 3.1f && fabsf(top.y - drop - 1.6f - me.y) < 3.2f && !im_dead()) frost_got("That was no lantern");
        }
        if (since > .9f) state_to(3);
    } else if (state == 3) { drop = towards(drop, 0, dt * 4); if (drop <= 0 && since > 5) state_to(0); }
    else { drop = towards(drop, 0, dt * 6); hang_ = towards(hang_, 1, dt * 8); lips = .5f + .5f * sinf(t * 30); top.y += fmaxf(0, since - .6f) * 2.2f; }
    float pulse = 1 + .03f * sinf(t * 1.9f);
    V3 at = vup(top, -drop);
    Q4 q = qturn(sinf(t * .8f) * 2, s[0] * 7, cosf(t * .7f) * 2);
    one = (V3){ 1.15f / pulse, 1.15f * pulse, 1.15f / pulse };
    put(ang[0], at, q); stretch(ang[0], one);
    put(ang[1], top, qturn(0, 0, 0)); stretch(ang[1], (V3){ 9, fmaxf(.05f, drop), 9 });
    for (int i = 0; i < 5; i++) { Q4 w = qmul(q, qturn(0, i * 72, 0)); put(ang[2 + i], vadd(at, qrot(w, (V3){ 0, -1.09f, .58f })), qmul(w, qturn(-14 - lips * 86, 0, 0))); }
    V3 root = vup(at, -.9f);
    Q4 sway = qturn(sinf(t * .9f + s[0]) * 3, 0, cosf(t * 1.1f) * 3);
    float len = fmaxf(.4f, hang_ - 1.3f - drop);
    put(ang[7], root, sway); stretch(ang[7], (V3){ .8f, len, .8f });
    lamp_at = vadd(root, qrot(sway, (V3){ 0, -len - .32f, 0 })); mouth_at = vup(at, -1.5f);
    put(ang[8], lamp_at, qmul(sway, qturn(0, 20, 0))); if (il2_alive(il2_held(ang[8]))) go_show(il2_held(ang[8]), state < 4);
    if (state < 4 && now > next_glow) {                      // it shines like the real ones
        int red = state == 1 || state == 2;
        next_glow = now + .12;
        glow(2.6f, 2.3f, red ? 0xFF281090 : 0xFFA04458); glow(.7f, .6f, red ? 0xFF5030FF : 0xFFD890E0);
    }
}

// ---- every frame ----

void creeps_tick(float dt)
{
    static char level[60];
    V3 me, ahead;
    Q4 turn;
    if (strncmp(level, map_name(), 59)) { snprintf(level, sizeof level, "%s", map_name()); creeps_clear(); }
    if (!strstr(level, "CrystalCaves") || !creeps_on() || !my_eyes(&me, &turn)) return;
    if (dt > .05f) dt = .05f;
    ahead = qrot(turn, (V3){ 0, 0, 1 });
    theirs(me, dt);
    if (me.y > TOP || inside() || !cave_deep() || !cave_deep_here()) { if (mine.is || hangs >= 0 || trail_n) { forget_pale(&mine); mine.is = 0; trail_n = step = 0; comes = -1; angler_away(); } return; }
    if (!ready()) return;
    if (im_dead()) quiet_until = now_s() + 25;
    lead(me, ahead, dt);
    if (mine.is) pose(&mine, dt);
    anglers(me, dt);
    if (!dead_or_grabbed() && !menu_open()) cut();
}
