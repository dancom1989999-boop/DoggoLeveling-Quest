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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- the time ----
// A day takes 14 minutes. The host tells the room once a minute where it is, and once more when somebody comes in, so everybody has the same time.
#define DAY 840.f
static float when = .1f, dark_now;                           // 0 .5 day, .5 .6 evening, .6 .9 night, .9 1 morning
static int mode, had_word;                                   // 0 goes round, 1 always day, 2 always night
static double next_word, heard_at;
static int heard_word, people_were;
static uint32_t veil, veil_mat, veil_mesh;
static int veil_tried;
static void gone(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static float burn, burn_want;
void sky_burn(float much) { burn_want = much; }

// ---- where: each map has its own light, so each needs a night of its own ----
// 1 the forest: dark under its trees, with a roof of leaves. 2 Training: bright, open sky, light mist. 3 the keep: its own look is a night, so there the day is what is added.
static int place;
static const struct { float most, menu, r, g, b, red, green, blue, mist; } nights[4] = { { .62f, .38f, .012f, .020f, .065f, 0, 0, 0, 1 }, { .58f, .35f, .02f, .035f, .10f, .16f, .045f, -.06f, .6f }, { .66f, .35f, .02f, .035f, .10f, .16f, .045f, -.06f, .7f }, { 0 } };
int sky_where(void) { return place; }

// ---- the mist: the game's own code has no method for it any more, but the engine still has. As in Sky.cs ----
static void (*fog_get)(float *), (*fog_set)(const float *);
static float fog_was[4], fog_now[4];
static char fog_map[64];                                     // where it is ours
static int fog_ready(void)
{
    static int asked;
    if (!asked) { fog_get = (void (*)(float *))il2_engine("UnityEngine.RenderSettings::get_fogColor_Injected"); fog_set = (void (*)(const float *))il2_engine("UnityEngine.RenderSettings::set_fogColor_Injected"); asked = fog_get && fog_set; }
    return asked;
}
static void fog_back(void) { if (fog_map[0] && !strcmp(fog_map, map_name())) fog_set(fog_was); fog_map[0] = 0; }
/// much: how far it goes from the map's own mist to that of the night. Where is the fire, it is red.
static void fog_tick(float much, float fire)
{
    static const float night[3] = { .05f, .07f, .13f }, red[3] = { .42f, .13f, .04f };
    if (!fog_ready()) return;
    if (!fog_map[0] && much < .01f && fire < .01f) return;
    if (!fog_map[0] || strcmp(fog_map, map_name())) { fog_get(fog_was); memcpy(fog_now, fog_was, 16); snprintf(fog_map, sizeof fog_map, "%s", map_name()); }      // a new level brings its own
    float is[4];
    fog_get(is);
    if (fabsf(is[0] - fog_now[0]) + fabsf(is[1] - fog_now[1]) + fabsf(is[2] - fog_now[2]) > .004f) return;      // somebody else has changed it
    for (int k = 0; k < 3; k++) fog_now[k] = lerpf(lerpf(fog_was[k], night[k], much), red[k], fire * .6f);
    fog_set(fog_now);
}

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

static float sky_goal(void) { return mode == 1 ? 0 : mode == 2 ? 1 : dark_at(when); }
static float low_sun(void) { return !mode && ((when > .48f && when < .62f) || when > .88f) ? sinf(clamp01(dark_now) * PI) : 0; }

static void time_tick(float dt)
{
    if (!in_room || am_host) {
        mode = pr_get("set_forest_day");
        if (in_room && !had_word) {                          // the last host may have had another time
            void *v = room_prop("dgDay");
            if (il2_is(v, "Int32")) when = (UNBOX(v, int32_t) % 100000) / 10000.f;
            had_word = 1;
        }
        if (in_room && (now_s() > next_word || people_n > people_were)) say_time();
        people_were = in_room ? people_n : 0;
    } else if (now_s() > heard_at) {
        heard_at = now_s() + 1;
        void *v = room_prop("dgDay");
        int w = il2_is(v, "Int32") ? UNBOX(v, int32_t) : -1;
        if (w >= 0 && w != heard_word) { heard_word = w; mode = w / 100000 % 3; when = (w % 100000) / 10000.f; }
        had_word = 1;
    }
    when += dt / DAY;
    if (when >= 1) when -= 1;
    float want = sky_goal();
    dark_now += clampf(want - dark_now, -dt * .12f, dt * .12f);
}

/// The light of the maps is painted on and can't be turned down. So the night is a thin dark blue veil around your eyes, and lamps are drawn after it.
static float town_dark;                                      // night over Shiganshina: see rip.c
static void veil_tick(void)
{
    static void *f_eye;
    void *go = il2_held(veil), *m = il2_held(veil_mat);
    if (!place && town_dark < .01f) { if (il2_alive(go)) go_show(go, 0); return; }
    if (place && (place == 3 || dark_now < .01f) && burn < .01f) { if (il2_alive(go)) go_show(go, 0); return; }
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
    float d = !place ? town_dark : place == 3 ? 0 : dark_now, red = place ? low_sun() : 0, a = (menu_open() ? nights[place].menu : nights[place].most) * d;
    material_tint(m, nights[place].r + nights[place].red * red, nights[place].g + nights[place].green * red, nights[place].b + nights[place].blue * red, a);
    if (burn >= .01f) {                                      // everything glows, and it flickers
        float f = burn * (.85f + .15f * sinf((float)fmod(now_s(), 100) * 9) * sinf((float)fmod(now_s(), 100) * 3.7f));
        material_tint(m, lerpf(.02f, .62f, f), lerpf(.035f, .17f, f), lerpf(.1f, .02f, f), a + (.30f - a * .4f) * f);
    }      // less while you read the menu
}

// ---- the open sky: Training and the keep have no roof of leaves ----
#define FAR 945.f                                            // the game draws nothing further away than 1000
enum { S_DOME, S_SUN, S_DAY, S_STARS, S_MOON, S_LAMPS, SKIES };      // a sky of another colour, sun, the light of a day where the map has none, stars, moon, the light around lamps
static struct { uint32_t go, mesh, mat; } skies[SKIES];
static struct { uint32_t mat, hide; } fars[4];
static uint32_t dot_tex, lamp_v, lamp_c;
static int open_tried, far_n, far_ok;
static double next_dome;
#define ROWS 10
#define ROUND 32
static const float row_at[ROWS] = { -16, -5, 0, 4, 9, 16, 26, 40, 62, 90 };

static void number(void *mat, const char *what, float v)
{
    static void *m;
    if (!m) m = il2_method(il2_class("UnityEngine", "Material"), "SetFloat", 2, "String,Single");
    void *a[] = { il2_str(what), &v };
    if (m && il2_alive(mat)) il2_call(m, mat, a);
}
/// Mixes with what is behind it in its own way (numbers of UnityEngine.Rendering.BlendMode). Only this one shader of the game can. 0 = it can't be done.
static void *mixing(int mine, int behind, int depth, int queue)
{
    static void *pass, *num;
    void *k = il2_class("UnityEngine", "Material");
    if (!pass) { pass = il2_method(k, "SetShaderPassEnabled", 2, 0); num = il2_method(k, "SetFloat", 2, "String,Single"); }
    void *m = pass && num ? shader_material("Particles/Standard Unlit") : 0;
    if (!m) return 0;
    unsigned char no = 0;
    void *a[] = { il2_str("Always"), &no };                  // its first step copies the whole picture: only needed for hot air
    il2_call(pass, m, a);
    number(m, "_SrcBlend", mine); number(m, "_DstBlend", behind); number(m, "_ZWrite", depth); number(m, "_Cull", 0);
    material_queue(m, queue);
    return m;
}
/// The moon with its spots (left half), and a soft round dot (right half): made with maths.
static void *dots(void)
{
    void *t = il2_held(dot_tex);
    if (il2_alive(t)) return t;
    enum { N = 64 };
    unsigned char *px = malloc(N * 2 * N * 4);
    if (!px) return 0;
    for (int y = 0; y < N; y++) for (int x = 0; x < N * 2; x++) {
        float u = (x % N + .5f) / N * 2 - 1, v = (y + .5f) / N * 2 - 1, q = sqrtf(u * u + v * v), rim = clamp01((1 - q) * 4);
        unsigned char *o = px + (y * N * 2 + x) * 4;
        if (x < N) {
            float spots = .5f + .25f * sinf(u * 11.f + 1.3f + 1.7f * sinf(v * 8.7f)) + .25f * sinf(v * 14.3f - u * 6.9f + .6f), light = 1 - .24f * smooth(spots * 1.8f - .6f), disc = clamp01((.36f - q) * 24);
            o[0] = o[1] = (unsigned char)(247 * light); o[2] = (unsigned char)(255 * light); o[3] = (unsigned char)(255 * fmaxf(disc, rim * .3f * expf(-fmaxf(0, q - .36f) * 6)));
        } else { o[0] = o[1] = o[2] = 255; o[3] = (unsigned char)(255 * rim * clamp01(expf(-q * q * 40) + .35f * expf(-q * 5))); }
    }
    t = texture_raw(px, N * 2, N, 0);
    free(px);
    il2_drop(dot_tex); dot_tex = t ? il2_hold(t) : 0;
    return t;
}
static float dice(unsigned *s) { *s = *s * 1664525u + 1013904223u; return (*s >> 8) / 16777216.f; }      // the same stars for everybody
typedef struct { V3 v[2400], n[2400]; float uv[4800], c[9600]; int t[9600], vn, tn; } Paper;
static void corner_at(Paper *p, V3 at, float u, float v, float r, float g, float b, float a)
{
    int i = p->vn++;
    p->v[i] = at; p->n[i] = (V3){ 0, 1, 0 };
    p->uv[i * 2] = u; p->uv[i * 2 + 1] = v;
    float c[4] = { r, g, b, a };
    memcpy(p->c + i * 4, c, sizeof c);
}
static void face(Paper *p, int a, int b, int c, int d) { int f[6] = { a, b, c, a, c, d }; memcpy(p->t + p->tn, f, sizeof f); p->tn += 6; }
static V3 up_there(float side, float high) { side *= PI / 180; high *= PI / 180; return (V3){ sinf(side) * cosf(high), sinf(high), cosf(side) * cosf(high) }; }
/// From the east over the south to the west. t: 0 it comes up, 1 it is gone.
static V3 arc(float t, float high) { return up_there(90 + 180 * t, high * sinf(t * PI) - 3); }
static void flat_star(Paper *p, V3 way, float half, int moon, float r, float g, float b, float a)
{
    V3 x = vunit(vcross((V3){ 0, 1, 0 }, way)), y = vcross(way, x), at = vmul(way, FAR);
    int o = p->vn;
    for (int k = 0; k < 4; k++) { float i = k > 1 ? 1 : -1, j = k == 1 || k == 2 ? 1 : -1; corner_at(p, vadd(at, vadd(vmul(x, i * half), vmul(y, j * half))), (moon ? .25f : .75f) + i * .243f, .5f + j * .485f, r, g, b, a); }
    face(p, o, o + 1, o + 2, o + 3);
}
#define LAMPS 48
static int sky_part(int k)
{
    if (il2_alive(il2_held(skies[k].go))) return 1;
    Paper *p = calloc(1, sizeof *p);
    void *m = 0, *tex = k == S_DOME || k == S_DAY ? 0 : dots();
    if (!p) return 0;
    if (k == S_DOME) {
        for (int r = 0; r < ROWS; r++) for (int i = 0; i <= ROUND; i++) {
            corner_at(p, vmul(up_there(i * 360.f / ROUND, row_at[r]), FAR + 20), .5f, .5f, 0, 0, 0, 0);
            if (r && i) { int o = p->vn - 1, u = o - ROUND - 1; face(p, u - 1, o - 1, o, u); }
        }
    } else if (k == S_STARS) {
        unsigned s = 7;
        int n = (const int[]){ 200, 260, 380, 480, 560, 600 }[quality()];
        for (int i = 0; i < n; i++) {
            float y = dice(&s) * 2 - 1, a = dice(&s) * 2 * PI, q = sqrtf(1 - y * y), big = dice(&s), warm = dice(&s);
            big *= big * big;
            flat_star(p, (V3){ cosf(a) * q, y, sinf(a) * q }, 2.6f + 4.6f * big, 0, .8f + .2f * warm, .88f, 1 - .2f * warm, .35f + .65f * big);
        }
    } else if (k == S_MOON) flat_star(p, (V3){ 0, 0, 1 }, 58, 1, 1, 1, 1, 1);
    else if (k == S_SUN) flat_star(p, (V3){ 0, 0, 1 }, 140, 0, 1, 1, 1, 1);
    else if (k == S_LAMPS) for (int i = 0; i < LAMPS; i++) { for (int j = 0; j < 4; j++) corner_at(p, (V3){ 0, -50, 0 }, .75f + (j > 1 ? .243f : -.243f), .5f + (j == 1 || j == 2 ? .485f : -.485f), 0, 0, 0, 0); face(p, i * 4, i * 4 + 1, i * 4 + 2, i * 4 + 3); }
    else {                                                   // a box around your eyes, each side twice: what is behind it gets brighter two times
        static const char side[6][4] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 }, { 0, 4, 5, 1 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 5, 7, 3 } };
        for (int i = 0; i < 8; i++) corner_at(p, (V3){ i & 1 ? .32f : -.32f, i & 2 ? .32f : -.32f, i & 4 ? .22f : -.22f }, .5f, .5f, 1, 1, 1, 1);
        for (int i = 0; i < 12; i++) { const char *q = side[i % 6]; face(p, q[0], q[1], q[2], q[3]); }
    }
    static const int queue[SKIES] = { 2510, 2515, 2900, 3650, 3651, 3690 };      // sky and sun before the hills, the day before smoke and the menu, the rest after the dark of the night
    if (k == S_DAY) m = mixing(2, 1, 0, queue[k]);           // times (1 + its colour)
    if (k == S_LAMPS) m = shader_material("Mobile/Particles/Additive");
    if (!m) m = shader_material(k == S_DAY ? "Legacy Shaders/Particles/Additive (Soft)" : "Sprites/Default");
    void *mesh = m ? mesh_raw(p->v, p->n, p->uv, p->vn, p->t, p->tn) : 0, *go = 0, *eye = 0;
    if (mesh) {
        static void *f_eye;
        uint32_t keep = il2_hold(mesh), keep_m = il2_hold(m);
        mesh_colours(mesh, p->c, p->vn);
        if (tex) material_picture_only(m, tex);
        material_queue(m, queue[k]);
        if (k == S_DAY) {
            if (!f_eye) f_eye = il2_field(il2_class("", "PlayerManager"), "centerEyeAnchor");
            void *e = il2_ref(game_player(), f_eye);
            eye = il2_is(e, "Transform") ? e : go_transform(e);
        }
        if (k == S_LAMPS) {                                  // it is changed all the time and always in sight
            void *b = il2_method(il2_class("UnityEngine", "Mesh"), "set_bounds", 1, 0);
            float big[6] = { 0, 0, 0, 9000, 9000, 9000 };
            void *a[] = { big };
            if (b) il2_call(b, mesh, a);
        }
        go = k != S_DAY || eye ? thing(k == S_DAY ? "DoggoLeveling_Day" : "DoggoLeveling_Heaven", eye, (V3){ 0, 0, 0 }, mesh, m) : 0;
        if (go) { gone(&skies[k].mesh); gone(&skies[k].mat); il2_drop(skies[k].go); skies[k].go = il2_hold(go); skies[k].mesh = keep; skies[k].mat = keep_m; }
        else { il2_drop(keep); il2_drop(keep_m); }
    }
    free(p);
    return go != 0;
}
/// Shows one part this strong. It is only made when it is needed for the first time.
static void *sky_put(int k, float much, float r, float g, float b)
{
    void *go = il2_held(skies[k].go);
    if (much < .01f) { if (il2_alive(go)) go_show(go, 0); return 0; }
    if (!il2_alive(go)) { if (open_tried > 12) return 0; if (!sky_part(k)) { open_tried++; return 0; } go = il2_held(skies[k].go); if (k == S_DOME) next_dome = 0; }
    go_show(go, 1);
    material_tint(il2_held(skies[k].mat), r, g, b, much);
    return go_transform(go);
}
/// The far mountains of a map: no light reaches them, so they get darker at night here. A second one that nobody sees keeps the stars behind them.
void sky_far(void *go, void *mesh, void *mat)
{
    if (!il2_alive(go) || !il2_alive(mesh) || !il2_alive(mat) || far_n == 4) return;
    void *h = mixing(0, 1, 1, 2560);
    far_ok = h != 0;
    fars[far_n].mat = il2_hold(mat); fars[far_n].hide = h ? il2_hold(h) : 0;
    far_n++;
    if (h) thing("behind", go_transform(go), (V3){ 0, 0, 0 }, mesh, h);
}
static void dome_colours(float red, float light)
{
    static float c[ROWS * (ROUND + 1) * 4];
    static const float low[2][3] = { { .26f, .31f, .36f }, { .238f, .261f, .300f } }, top[2][3] = { { .07f, .10f, .215f }, { .145f, .222f, .362f } }, glow[3] = { 1, .47f, .2f }, gain[3] = { 2.35f, 2.30f, 2.10f };
    int day = place == 3, mist = !day && fog_map[0];
    float in_mist[3] = { fog_now[0] * 1.1f, fog_now[1] * 1.15f, fog_now[2] * 1.35f };
    static const float deep[3] = { .03f, .05f, .14f };
    const float *lo = mist ? in_mist : low[day], *hi = mist ? deep : top[day];
    float sink = when > .88f || when < .2f ? 90 : 270;       // where the sky is red
    for (int r = 0; r < ROWS; r++) for (int i = 0; i <= ROUND; i++) {
        float *o = c + (r * (ROUND + 1) + i) * 4, up = row_at[r], a = day ? light : clamp01(dark_now * 1.15f) * .97f, side = .5f + .5f * cosf((i * 360.f / ROUND - sink) * PI / 180);
        float g = red * expf(-up * up / 260) * (.3f + .7f * side * side);
        for (int q = 0; q < 3; q++) o[q] = lerpf(lerpf(lo[q], hi[q], smooth(up / 55)), glow[q] / (day ? 1 + (gain[q] - 1) * light : 1), g * .85f);
        o[3] = a + (1 - a) * g * .8f;
    }
    mesh_colours(il2_held(skies[S_DOME].mesh), c, ROWS * (ROUND + 1));
}
static void open_tick(V3 me)
{
    float red = low_sun(), night = place == 3 ? 0 : dark_now, light = place == 3 ? 1 - dark_now : 0;
    if (fog_map[0] && place != 3) for (int i = 0; i < far_n; i++) material_tint(il2_held(fars[i].mat), fog_now[0] / fmaxf(.02f, fog_was[0]), fog_now[1] / fmaxf(.02f, fog_was[1]), fog_now[2] / fmaxf(.02f, fog_was[2]), 1);      // they stand in the mist
    else for (int i = 0; i < far_n; i++) material_tint(il2_held(fars[i].mat), lerpf(1, .62f, night), lerpf(1, .65f, night), lerpf(1, .76f, night), 1);
    if (place == 3) {                                        // the light of day is drawn over them as well: without this they were white
        float k = lerpf(.36f, 1.15f, light), l = light * (menu_open() ? .45f : 1), r = 1 + .533f * l, g = 1 + .517f * l, b = 1 + .449f * l;
        for (int i = 0; i < far_n; i++) material_tint(il2_held(fars[i].mat), k / (r * r), k / (g * g), k * 1.04f / (b * b), 1);
    }
    if (place < 2) return;
    static const Q4 straight = { 0, 0, 0, 1 };
    void *t = sky_put(S_DOME, fmaxf(place == 3 ? light : dark_now, red) < .01f ? 0 : 1, 1, 1, 1);
    if (t) {
        game_place(t, me, straight);
        static float was[2];
        if (now_s() > next_dome && (!next_dome || fabsf(was[0] - dark_now) > .004f || fabsf(was[1] - red) > .004f)) { next_dome = now_s() + .2; was[0] = dark_now; was[1] = red; dome_colours(red, light); }
    }
    float day = mode == 1 ? .35f : mode == 2 ? 2 : fmodf(when + .07f, 1) / .62f, moon = mode == 2 ? .4f : mode == 1 ? 2 : fmodf(when + .5f, 1) / .46f;
    if (place == 3) {                                        // times 1.53, twice: its grey night mist becomes the mist of a bright grey day
        float l = light * (menu_open() ? .45f : 1);
        sky_put(S_DAY, l > .01f ? 1 : 0, .533f * l, .517f * l, .449f * l);
        t = sky_put(S_SUN, day <= 1 ? light : 0, .425f, .413f, .381f);
        if (t) game_place(t, me, qlook(arc(day, 52)));
        return;                                              // it has its own moon
    }
    int behind = !far_n || far_ok;
    t = sky_put(S_STARS, behind ? clamp01((night - .45f) * 1.8f) : 0, 1, 1, 1);
    float a = when * PI;
    if (t) game_place(t, me, (Q4){ 0, .6f * sinf(a), .8f * sinf(a), cosf(a) });
    t = sky_put(S_MOON, behind && moon <= 1 ? clamp01((night - .3f) * 1.6f) : 0, 1, 1, 1);
    if (t) game_place(t, me, qlook(arc(moon, 48)));
}

// ---- lamps and windows get a soft light around them at night ----
#define ALL_LAMPS 1200
static struct { V3 at; float size; } lamp_all[ALL_LAMPS];
static int lamp_n, lit_n;
static struct { int i; float far; } lit[LAMPS];
static float lit_to;
static double next_lit;
void sky_lamp(V3 at, float size) { if (lamp_n < ALL_LAMPS && vfine(at)) { lamp_all[lamp_n].at = at; lamp_all[lamp_n++].size = size; } }

static void lamps_tick(V3 eye)
{
    static void *m_v, *m_c;
    float glow = eye.y > 350 ? 0 : clamp01((dark_now - .25f) * 1.5f);
    void *t = sky_put(S_LAMPS, lamp_n ? glow : 0, 1, 1, 1);
    if (!t) return;
    int most = (const int[]){ 12, 18, 26, 34, 42, LAMPS }[quality()];
    if (now_s() > next_lit) {                                // the nearest ones
        next_lit = now_s() + .3;
        lit_n = 0;
        for (int i = 0; i < lamp_n; i++) {
            float d = vdist(lamp_all[i].at, eye);
            if (d > 170 || (lit_n == most && d >= lit[most - 1].far)) continue;
            int k = lit_n < most ? lit_n++ : most - 1;
            for (; k > 0 && lit[k - 1].far > d; k--) lit[k] = lit[k - 1];
            lit[k].i = i; lit[k].far = d;
        }
        lit_to = lit_n == most ? lit[most - 1].far : 170;
    }
    if (!m_v) {
        void *k_mesh = il2_class("UnityEngine", "Mesh"), *v = il2_array(il2_class("UnityEngine", "Vector3"), LAMPS * 4);
        lamp_v = v ? il2_hold(v) : 0;
        void *c = il2_array(il2_class("UnityEngine", "Color"), LAMPS * 4);
        lamp_c = c ? il2_hold(c) : 0;
        m_v = il2_method(k_mesh, "set_vertices", 1, 0); m_c = il2_method(k_mesh, "set_colors", 1, 0);
    }
    if (!m_v || !m_c || !lamp_v || !lamp_c) return;
    V3 *v = (V3 *)il2_items(il2_held(lamp_v));
    float *c = (float *)il2_items(il2_held(lamp_c)), now = (float)fmod(now_s(), 1000);
    for (int i = 0; i < LAMPS; i++, v += 4, c += 16) {
        if (i >= lit_n) { for (int j = 0; j < 4; j++) v[j] = (V3){ 0, -50, 0 }; memset(c, 0, 64); continue; }
        V3 at = lamp_all[lit[i].i].at, to = vsub(eye, at);
        float d = vlen(to), s = lamp_all[lit[i].i].size * (1 + d * .006f), a = glow * clamp01((lit_to - d) / (.35f * lit_to)) * clamp01((d - .8f) / 3) * .41f * (.9f + .1f * sinf(now * 6 + at.x * 3) * sinf(now * 2.3f + at.z));
        V3 z = d > .01f ? vmul(to, 1 / d) : (V3){ 0, 0, 1 }, x = vunit(vcross((V3){ 0, 1, 0 }, z)), y = vmul(vcross(z, x), s), p = vadd(at, vmul(z, fminf(.35f, d * .3f)));      // a little in front of the wall it is on
        x = vmul(x, s);
        v[0] = vsub(vsub(p, x), y); v[1] = vadd(vsub(p, x), y); v[2] = vadd(vadd(p, x), y); v[3] = vsub(vadd(p, x), y);
        const float col[4] = { 1, .62f, .27f, a };
        for (int j = 0; j < 4; j++) memcpy(c + j * 4, col, sizeof col);
    }
    void *m = il2_held(skies[S_LAMPS].mesh), *a1[] = { il2_held(lamp_v) }, *a2[] = { il2_held(lamp_c) };
    il2_call(m_v, m, a1); il2_call(m_c, m, a2);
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
    int wanted = pr_get("off_birds") != 1;
    if (dark_now > .75f || !wanted) n = 0;                              // they sleep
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
    if (wanted && now > next_song) {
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
    int wanted = pr_get("off_hoppers") != 1;
    if (wanted && now > next_loop) {                                   // one song after the other, from another side each time, a little over each other
        next_loop = now + 2.7;
        V3 p = near_me(me, 4, 16, 0, .4f);
        if (me.y < 60) sfx("crickets", p, loud * (me.y < 12 ? 1 : 1 - (me.y - 12) / 60), 5, rnd(.93f, 1.07f));
    }
    int n = me.y > 7 || !wanted ? 0 : (const int[]){ 0, 0, 4, 6, 8, CRICKETS }[quality()];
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

void sky_clear(void)
{
    for (int i = 0; i < BIRDS; i++) gone(&birds[i].go);
    for (int i = 0; i < CRICKETS; i++) gone(&cricket[i].go);
    for (int i = 0; i < 3; i++) gone(&bird_mat[i]);
    gone(&cricket_mat); gone(&veil);
    fog_back();
    for (int i = 0; i < SKIES; i++) { gone(&skies[i].go); gone(&skies[i].mesh); gone(&skies[i].mat); }
    for (int i = 0; i < far_n; i++) { material_tint(il2_held(fars[i].mat), 1, 1, 1, 1); il2_drop(fars[i].mat); gone(&fars[i].hide); }
    far_n = lamp_n = lit_n = 0; next_lit = next_dome = 0;
    open_tried = veil_tried = had_word = 0; heard_word = -1; dark_now = 0; next_word = 0; burn = burn_want = 0;
}

/// Which map stands now: 0 none, 1 the forest, 2 Training, 3 the keep. With 0 everything of the sky is taken away again.
void sky_place(int p)
{
    if (p == place) return;
    if (place) sky_clear();
    place = p > 0 && p < 4 ? p : 0;
    dark_now = place == 3;                                   // each map begins with its own look and goes to its time of day from there
}
/// Night over a map that has no day and night of its own: 0 to 1. Call it in every frame while it is there.
void sky_town(float dark) { town_dark = clamp01(dark); }
float sky_town_veil(void) { return il2_alive(il2_held(veil)) && !place ? (menu_open() ? nights[0].menu : nights[0].most) * town_dark : 0; }
/// Other graphics: more or fewer stars.
void sky_again(void) { gone(&skies[S_STARS].go); open_tried = 0; }

void sky_tick(float dt)
{
    V3 me;
    if (!place) { if (town_dark > 0 || fog_map[0]) { veil_tick(); if (town_dark < .01f) fog_back(); else fog_tick(town_dark * nights[0].mist, 0); } return; }
    if (dt > .1f) dt = .1f;
    time_tick(dt);
    int seen = my_head(&me, 0);
    float time = dark_now, fire = burn;
    if (seen && me.y > 350) { dark_now = place == 3; burn = 0; }      // the rooms high above the map have their own light
    veil_tick();
    if (place != 3) fog_tick(dark_now * nights[place].mist, burn);
    if (seen) { open_tick(me); lamps_tick(me); }
    dark_now = time; burn = fire;
    burn += clampf(burn_want - burn, -dt * .5f, dt * .5f);
    if (!seen || me.y > 350) return;
    birds_tick(me, dt);
    crickets_tick(me, dt);
}
