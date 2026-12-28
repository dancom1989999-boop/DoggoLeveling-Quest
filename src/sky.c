#include "sky.h"
#include "air.h"
#include "forest.h"
#include "game.h"
#include "menu.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdlib.h>
#include <string.h>

// ---- the time ----
// A day takes 14 minutes. The host tells the room once a minute where it is, so everybody has the same time, also who comes later.
#define DAY 840.f
static float when = .1f, dark_now;                           // 0 .5 day, .5 .6 evening, .6 .9 night, .9 1 morning
static int mode, had_word;                                   // 0 goes round, 1 always day, 2 always night
static double next_word, heard_at;
static int heard_word;
static uint32_t veil, veil_mat, veil_mesh;
static int veil_tried;
static float burn, burn_want;
void sky_burn(float much) { burn_want = much; }

static float dark_at(float w) { return w < .48f ? 0 : w < .62f ? smooth((w - .48f) / .14f) : w < .88f ? 1 : 1 - smooth((w - .88f) / .12f); }
float sky_dark(void) { return dark_now; }
const char *sky_status(void)
{
    static char s[60];
    int m = in_room ? mode : pr_get("set_forest_day");
    if (m) return m == 1 ? "Always day" : "Always night";
    snprintf(s, sizeof s, "They go round (now %s)", when < .48f ? "day" : when < .62f ? "evening" : when < .88f ? "night" : "morning");
    return s;
}
static void say_time(void) { next_word = now_s() + 60; if (in_room && am_host) room_put("dgDay", net_int(mode * 100000 + (int)(when * 10000)), 0, 0); }
void sky_next(void)
{
    if (in_room && !am_host) { note("The host decides about day and night"); return; }
    int m = (pr_get("set_forest_day") + 1) % 3;
    pr_put("set_forest_day", m);
    mode = m;
    say_time();
}

static void time_tick(float dt)
{
    if (!in_room || am_host) {
        mode = pr_get("set_forest_day");
        if (in_room && !had_word) {                          // the last host may have had another time
            void *v = room_prop("dgDay");
            if (il2_is(v, "Int32")) when = (UNBOX(v, int32_t) % 100000) / 10000.f;
            had_word = 1;
        }
        if (in_room && now_s() > next_word) say_time();
    } else if (now_s() > heard_at) {
        heard_at = now_s() + 1;
        void *v = room_prop("dgDay");
        int w = il2_is(v, "Int32") ? UNBOX(v, int32_t) : -1;
        if (w >= 0 && w != heard_word) { heard_word = w; mode = w / 100000 % 3; when = (w % 100000) / 10000.f; }
        had_word = 1;
    }
    when += dt / DAY;
    if (when >= 1) when -= 1;
    float want = mode == 1 ? 0 : mode == 2 ? 1 : dark_at(when);
    dark_now += clampf(want - dark_now, -dt * .12f, dt * .12f);
}

/// The game lets a mod change neither the light nor the fog on the Quest. So the night is a thin dark blue veil around your eyes, and lamps are drawn after it.
static void veil_tick(void)
{
    static void *f_eye;
    void *go = il2_held(veil), *m = il2_held(veil_mat);
    if (dark_now < .01f && burn < .01f) { if (il2_alive(go)) go_show(go, 0); return; }
    if (!il2_alive(go)) {
        if (veil_tried > 5) return;
        if (!f_eye) f_eye = il2_field(il2_class("", "PlayerManager"), "centerEyeAnchor");
        void *eye = il2_ref(game_player(), f_eye), *tr = il2_is(eye, "Transform") ? eye : go_transform(eye);
        V3 v[8], n[8];
        float uv[16] = { 0 };
        int t[36], q = 0;
        static const char side[6][4] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 }, { 0, 4, 5, 1 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 5, 7, 3 } };
        for (int i = 0; i < 8; i++) { v[i] = (V3){ i & 1 ? .3f : -.3f, i & 2 ? .3f : -.3f, i & 4 ? .2f : -.2f }; n[i] = (V3){ 0, 1, 0 }; uv[i * 2] = uv[i * 2 + 1] = .5f; }
        for (int i = 0; i < 6; i++) { const char *s = side[i]; int f[6] = { s[0], s[1], s[2], s[0], s[2], s[3] }; memcpy(t + q, f, sizeof f); q += 6; }
        void *mesh = tr ? mesh_raw(v, n, uv, 8, t, 36) : 0;
        if (!il2_alive(m)) {
            static const unsigned char white[16] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
            m = shader_material("Sprites/Default");
            if (m) { material_picture_only(m, texture_raw(white, 2, 2, 1)); material_queue(m, 3600); }
            il2_drop(veil_mat); veil_mat = m ? il2_hold(m) : 0;
        }
        go = mesh && m ? thing("DoggoLeveling_Night", tr, (V3){ 0, 0, 0 }, mesh, m) : 0;
        if (!go) { veil_tried++; return; }
        il2_drop(veil); veil = il2_hold(go);
        il2_drop(veil_mesh); veil_mesh = il2_hold(mesh);
    }
    go_show(go, 1);
    float d = dark_now, red = when > .48f && when < .62f || when > .88f ? sinf(clamp01(d) * PI) : 0;       // the light of a low sun
    material_tint(m, .02f + .16f * red, .035f + .045f * red, .10f - .06f * red, (menu_open() ? .35f : .58f) * d);
    if (burn >= .01f) {                                      // everything glows, and it flickers
        float f = burn * (.85f + .15f * sinf((float)fmod(now_s(), 100) * 9) * sinf((float)fmod(now_s(), 100) * 3.7f)), a = (menu_open() ? .35f : .58f) * d;
        material_tint(m, lerpf(.02f, .62f, f), lerpf(.035f, .17f, f), lerpf(.1f, .02f, f), a + (.30f - a * .4f) * f);
    }      // less while you read the menu
}

// ---- birds ----
#define BIRDS 22
typedef struct { uint32_t go; V3 at, way, off; float flap, speed, size; int flock, glide; } Bird;
static Bird birds[BIRDS];
static struct { V3 to; double until; } flock[5];
static uint32_t bird_mesh, bird_mat[3], cricket_mesh, cricket_mat;
static double next_song, next_loop;

static void *bird_shape(void)
{
    void *m = il2_held(bird_mesh);
    if (il2_alive(m)) return m;
    // a body, a tail, and wings that lie a little over it: when it is squeezed and turned over from top to bottom, they beat
    static const float p[][3] = { { 0, 0, .5f }, { .09f, .02f, .12f }, { -.09f, .02f, .12f }, { 0, .1f, .12f }, { 0, -.09f, .1f }, { 0, .02f, -.38f }, { .13f, .02f, -.62f }, { -.13f, .02f, -.62f },
        { .06f, .05f, .2f }, { .06f, .05f, -.14f }, { .5f, .3f, .16f }, { .5f, .3f, -.16f }, { 1.05f, .42f, -.12f }, { -.06f, .05f, .2f }, { -.06f, .05f, -.14f }, { -.5f, .3f, .16f }, { -.5f, .3f, -.16f }, { -1.05f, .42f, -.12f } };
    static const unsigned char f[][3] = { { 0, 1, 3 }, { 0, 3, 2 }, { 0, 4, 1 }, { 0, 2, 4 }, { 5, 3, 1 }, { 5, 2, 3 }, { 5, 1, 4 }, { 5, 4, 2 }, { 5, 6, 7 }, { 8, 9, 10 }, { 9, 11, 10 }, { 10, 11, 12 }, { 13, 15, 14 }, { 14, 15, 16 }, { 15, 17, 16 } };
    enum { P = sizeof p / sizeof *p, F = sizeof f / sizeof *f };
    V3 v[P * 2], n[P * 2];
    float uv[P * 4];
    int t[F * 6];
    for (int i = 0; i < P * 2; i++) { const float *q = p[i % P]; v[i] = (V3){ q[0], q[1], q[2] }; n[i] = (V3){ 0, i < P ? .75f : .25f, .66f }; uv[i * 2] = .375f + q[0] * .05f; uv[i * 2 + 1] = .625f + q[2] * .05f; }
    for (int i = 0; i < F; i++) for (int k = 0; k < 3; k++) { t[i * 6 + k] = f[i][k]; t[i * 6 + 3 + k] = f[i][2 - k] + P; }      // from both sides
    m = mesh_raw(v, n, uv, P * 2, t, F * 6);
    il2_drop(bird_mesh); bird_mesh = m ? il2_hold(m) : 0;
    return m;
}
static void *tinted(uint32_t *h, float r, float g, float b)
{
    void *m = il2_held(*h);
    if (il2_alive(m)) return m;
    m = material_like(forest_house_material());
    if (m) material_tint(m, r, g, b, 1);
    il2_drop(*h); *h = m ? il2_hold(m) : 0;
    return m;
}

static V3 near_me(V3 me, float from, float to, float low, float high) { float a = rnd(0, 6.28f), r = rnd(from, to); return (V3){ me.x + cosf(a) * r, rnd(low, high), me.z + sinf(a) * r }; }

static void birds_tick(V3 me, float dt)
{
    int n = (const int[]){ 4, 8, 12, 15, 19, BIRDS }[quality()];
    double now = now_s();
    if (dark_now > .75f) n = 0;                              // they sleep
    for (int i = 0; i < 5; i++) if (now > flock[i].until || vdist(flock[i].to, me) > 190) { flock[i].to = near_me(me, 25, 120, 16, 52); flock[i].until = now + rnd(7, 16); }
    for (int i = 0; i < BIRDS; i++) {
        Bird *b = &birds[i];
        void *go = il2_held(b->go);
        if (i >= n) { if (il2_alive(go)) go_show(go, 0); continue; }
        if (!il2_alive(go)) {
            int c = i % 5 == 4 ? 2 : i % 2;
            void *mesh = bird_shape(), *mat = tinted(&bird_mat[c], c == 0 ? .35f : c == 1 ? .8f : 2.1f, c == 0 ? .42f : c == 1 ? .8f : 2.3f, c == 0 ? .6f : c == 1 ? .85f : 3);
            go = mesh && mat ? thing("DoggoLeveling_Bird", 0, me, mesh, mat) : 0;
            if (!go) return;
            il2_drop(b->go);
            *b = (Bird){ il2_hold(go), near_me(me, 60, 140, 20, 60), { 0, 0, 1 }, vmul(rball(), 6), rnd(0, 6), rnd(9, 14), rnd(.42f, .62f) * (i % 5 == 0 ? 1.5f : 1), i % 5, 0 };
        }
        go_show(go, 1);
        if (vdist(b->at, me) > 260) b->at = near_me(me, 130, 190, 25, 60);
        V3 to = vsub(vadd(flock[b->flock].to, b->off), b->at), away = vsub(b->at, me);
        if (vlen(away) < 9) { to = vup(vmul(vunit(away), 30), 12); if (now > next_song - 2) sfx("wings", b->at, .5f, 4, rnd(.9f, 1.2f)); }      // you scared it
        b->way = vunit(vlerp(b->way, vunit(to), 1.9f * dt));
        V3 was = b->at, p = vadd(b->at, vmul(b->way, b->speed * dt)), q = forest_around(p, vadd(b->at, to), 1.5f, b->speed * dt);
        if (q.x != p.x || q.z != p.z) { V3 s = vsub(q, was); if (vlen(s) > .001f) b->way = vunit(vlerp(b->way, vunit(s), 6 * dt)); }      // around the trunks
        b->at = q;
        b->glide = b->way.y < -.12f;
        b->flap += dt * (b->glide ? 3 : 15 + b->way.y * 12);
        float beat = b->glide ? .45f : sinf(b->flap) * .95f + .12f;
        void *tr = go_transform(go);
        game_place(tr, b->at, qlook(b->way));
        game_scale(tr, (V3){ b->size, b->size * (fabsf(beat) < .06f ? .06f : beat), b->size });
    }
    if (now > next_song) {
        next_song = now + rnd(3, 9) * (dark_now > .3f ? 2.2f : 1);
        static const char *const songs[] = { "bird1", "bird2", "bird3", "bird1", "bird2", "crow" };
        if (dark_now < .6f) sfx(songs[rand() % 6], near_me(me, 12, 45, me.y + 6, me.y + 26), rnd(.35f, .8f), 7, rnd(.88f, 1.16f));
        else if (rand() % 3 == 0) sfx("owl", near_me(me, 25, 60, me.y + 8, me.y + 22), .75f, 12, rnd(.9f, 1.06f));
    }
}

// ---- crickets and fireflies ----
#define CRICKETS 9
static struct { uint32_t go; V3 at, way; double jump; float yaw; int air; } cricket[CRICKETS];

static void crickets_tick(V3 me, float dt)
{
    double now = now_s();
    float loud = .22f + .5f * dark_now;                      // a few by day, many at night
    if (now > next_loop) {                                   // one song after the other, from another side each time, a little over each other
        next_loop = now + 2.7;
        V3 p = near_me(me, 4, 16, 0, .4f);
        if (me.y < 60) sfx("crickets", p, loud * (me.y < 12 ? 1 : 1 - (me.y - 12) / 60), 5, rnd(.93f, 1.07f));
    }
    int n = me.y > 7 ? 0 : (const int[]){ 0, 0, 4, 6, 8, CRICKETS }[quality()];
    for (int i = 0; i < CRICKETS; i++) {
        void *go = il2_held(cricket[i].go);
        if (i >= n) { if (il2_alive(go)) go_show(go, 0); continue; }
        if (!il2_alive(go)) {
            void *m = il2_held(cricket_mesh);
            if (!il2_alive(m)) {                             // a body, a head, two big back legs with their knees up
                static const float bx[][6] = { { 0, .03f, 0, .016f, .014f, .045f }, { 0, .034f, .05f, .014f, .014f, .014f }, { .03f, .05f, -.03f, .004f, .03f, .008f }, { -.03f, .05f, -.03f, .004f, .03f, .008f }, { .035f, .03f, -.055f, .003f, .036f, .004f }, { -.035f, .03f, -.055f, .003f, .036f, .004f } };
                V3 v[6 * 24], nn[6 * 24];
                float uv[6 * 48];
                int t[6 * 36], a = 0, b = 0;
                for (int k = 0; k < 6; k++) for (int f = 0; f < 6; f++) {
                    int ax = f / 2, u = (ax + 1) % 3, w = (ax + 2) % 3;
                    float s = f & 1 ? 1 : -1, c[3];
                    for (int j = 0; j < 4; j++) {
                        c[ax] = s; c[u] = j == 1 || j == 2 ? s : -s; c[w] = j > 1 ? 1 : -1;
                        v[a + j] = (V3){ bx[k][0] + c[0] * bx[k][3], bx[k][1] + c[1] * bx[k][4], bx[k][2] + c[2] * bx[k][5] };
                        nn[a + j] = (V3){ ax == 0 ? s * .7f : 0, ax == 1 ? s : .3f, ax == 2 ? s * .7f : 0 };
                        uv[(a + j) * 2] = .375f; uv[(a + j) * 2 + 1] = .625f;
                    }
                    int q[6] = { a, a + 1, a + 2, a, a + 2, a + 3 };
                    memcpy(t + b, q, sizeof q); a += 4; b += 6;
                }
                m = mesh_raw(v, nn, uv, a, t, b);
                il2_drop(cricket_mesh); cricket_mesh = m ? il2_hold(m) : 0;
            }
            void *mat = tinted(&cricket_mat, .9f, 1.5f, .6f);
            go = m && mat ? thing("DoggoLeveling_Cricket", 0, me, m, mat) : 0;
            if (!go) return;
            il2_drop(cricket[i].go);
            cricket[i].go = il2_hold(go);
            cricket[i].at = near_me(me, 2, 9, 0, 0);
            cricket[i].jump = now + rnd(0, 3);
            float z = rnd(1.1f, 1.7f);
            game_scale(go_transform(go), (V3){ z, z, z });
        }
        go_show(go, 1);
        if (hypotf(cricket[i].at.x - me.x, cricket[i].at.z - me.z) > 13) { cricket[i].at = near_me(me, 3, 10, 0, 0); cricket[i].air = 0; }
        int scared = hypotf(cricket[i].at.x - me.x, cricket[i].at.z - me.z) < 1.4f;
        if (!cricket[i].air && (now > cricket[i].jump || scared)) {
            float a = scared ? atan2f(cricket[i].at.z - me.z, cricket[i].at.x - me.x) + rnd(-.6f, .6f) : rnd(0, 6.28f), s = rnd(1, 2.2f);
            cricket[i].way = (V3){ cosf(a) * s, rnd(2, 3.4f), sinf(a) * s };
            cricket[i].yaw = yaw_of(cricket[i].way);
            cricket[i].air = 1;
        }
        if (cricket[i].air) {
            cricket[i].way.y -= 11 * dt;
            cricket[i].at = vadd(cricket[i].at, vmul(cricket[i].way, dt));
            if (cricket[i].at.y <= .05f) { cricket[i].at.y = .05f; cricket[i].air = 0; cricket[i].jump = now + rnd(.6f, 5); }
        }
        game_place(go_transform(go), cricket[i].at, qturn(cricket[i].air ? -cricket[i].way.y * 14 : 0, cricket[i].yaw, 0));
    }
    static double next_fly;
    if (dark_now > .55f && now > next_fly) {                 // fireflies: they light up, drift, and go out
        next_fly = now + (const double[]){ .8, .45, .25, .16, .1, .06 }[quality()];
        V3 p = near_me(me, 3, 26, fmaxf(.4f, me.y - 4), me.y + 5);
        air_add(&(Air){ AIR_GLOW, 1, p, vmul(rball(), .7f), rnd(2, 4), .05f, .16f, 0, .1f, 0, 0xC8FF50FF });
        air_add(&(Air){ AIR_GLOW, 1, p, (V3){ 0, .1f, 0 }, 1.6f, .3f, .7f, 0, .1f, 0, 0x7FC02038 });
    }
}

static void gone(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
void sky_clear(void)
{
    for (int i = 0; i < BIRDS; i++) gone(&birds[i].go);
    for (int i = 0; i < CRICKETS; i++) gone(&cricket[i].go);
    for (int i = 0; i < 3; i++) gone(&bird_mat[i]);
    gone(&cricket_mat); gone(&veil);
    veil_tried = had_word = 0; heard_word = -1; dark_now = 0; next_word = 0; burn = burn_want = 0;
}

void sky_tick(float dt, int on)
{
    V3 me;
    if (!on) return;
    if (dt > .1f) dt = .1f;
    time_tick(dt);
    burn += clampf(burn_want - burn, -dt * .5f, dt * .5f);
    veil_tick();
    if (!my_head(&me, 0) || me.y > 350) return;
    birds_tick(me, dt);
    crickets_tick(me, dt);
}
