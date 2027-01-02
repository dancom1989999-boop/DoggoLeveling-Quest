#include "air.h"
#include "beasts.h"
#include "game.h"
#include "models.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "vec.h"
#include "world.h"
#include <stdlib.h>
#include <string.h>

#define MOST 440
typedef struct { Air a; float age, spin; int strip; } Bit;
static Bit bits[2][MOST];                                    // 0: soft ones, 1: those that shine
static int many[2], tried, in_forest, dusts, seen[2];
static uint32_t tex, mat[2], mesh[2], go[2], arr_v, arr_c;
static void *k_mesh, *m_ctor, *m_verts, *m_uv, *m_col, *m_tris, *m_bounds;

void air_forest(int on) { in_forest = on; }
static int room(void) { static const int n[] = { 50, 80, 120, 170, 220, 260 }; return n[quality()]; }

void air_add(const Air *a)
{
    int k = a->bright != 0, i = 0;
    static const float less[] = { .5f, .3f, .15f, 0, 0, 0 };
    if (!vfine(a->at) || a->life <= 0 || (a->pic < AIR_GLOW && rnd(0, 1) < less[quality()])) return;
    if (many[k] < room()) i = many[k]++;
    else for (int j = 1; j < many[k]; j++) if (bits[k][j].a.life - bits[k][j].age < bits[k][i].a.life - bits[k][i].age) i = j;      // full: the one that was nearly gone
    bits[k][i] = (Bit){ *a, 0, rnd(0, 6.28f) };
    if (a->pic == AIR_FLAME || a->pic == AIR_FLAME + 1 || a->pic == AIR_SLIME) bits[k][i].spin = 0;      // these stand upright
}

/// A straight piece of light from a to b, soft at its sides: lightning is made of them. It stays where it is.
void air_strip(V3 a, V3 b, float wide, float life, unsigned colour)
{
    if (many[1] >= MOST || !vfine(a) || !vfine(b) || life <= 0) return;
    bits[1][many[1]++] = (Bit){ { AIR_GLOW, 1, a, b, life, wide, wide, 0, 0, 0, colour }, 0, 0, 1 };
}

static unsigned earth(float light)                           // the colour of the ground here
{
    float f = (in_forest ? .5f : .85f) * light;
    int r = (int)(168 * f), g = (int)(146 * f), b = (int)(118 * f);
    return (unsigned)r << 24 | (unsigned)g << 16 | (unsigned)b << 8;
}

void air_smoke(V3 at, V3 way, float size, float life, unsigned colour)
{
    air_add(&(Air){ AIR_CLOUD + rand() % 6, 0, at, way, life, size * .45f, size, rnd(-.5f, .5f), 1.2f, -.3f, colour });
}
void air_flame(V3 at, V3 way, float size, float life)
{
    air_add(&(Air){ AIR_FLAME + rand() % 2, 1, at, way, life, size, size * .55f, 0, 1.5f, -2.5f, 0xFFD9A0FF });
    air_add(&(Air){ AIR_GLOW, 1, at, way, life * .7f, size * 2.4f, size * 1.6f, 0, 1.5f, -2, 0xFF6A1E80 });
    if (rand() % 4 == 0) air_add(&(Air){ AIR_CLOUD + rand() % 6, 0, vup(at, size * .5f), vup(way, 1.7f), life * 1.7f, size * .5f, size * 1.5f, rnd(-.6f, .6f), 1, -.8f, 0x3A363260 });
    if (rand() % 2) air_add(&(Air){ AIR_STAR, 1, at, vup(vadd(vmul(way, .6f), vmul(rball(), 2.2f)), 1.5f), life * 1.8f, .09f + size * .05f, .01f, 6, .8f, 1.5f, 0xFFB050FF });
}

void air_dust(V3 p, float size)
{
    if (++dusts > 3) size = fminf(size, 4.9f);               // many at once: the first ones have the stones
    int n = size > 20 ? 7 : size > 9 ? 5 : size > 5 ? 3 : 2;
    if (quality() < 2) n = (n + 1) / 2;
    for (int i = 0; i < n; i++) {                            // rolls out over the ground, fast first, and then hangs there
        float a = rnd(0, 6.28f), out = rnd(.25f, 1) * size;
        V3 way = { cosf(a) * out * 1.3f, rnd(.12f, .5f) * size * .55f + .5f, sinf(a) * out * 1.3f }, at = { p.x + cosf(a) * size * .22f, p.y + size * rnd(.05f, .22f), p.z + sinf(a) * size * .22f };
        air_add(&(Air){ AIR_CLOUD + rand() % 6, 0, at, way, rnd(1.1f, 1.9f) + size * .035f, size * rnd(.35f, .5f), size * rnd(1, 1.45f), rnd(-.5f, .5f), 2.4f, .25f, earth(rnd(.75f, 1.05f)) | (unsigned)rnd(150, 215) });
    }
    if (size < 5) return;
    int bitsn = (int)fminf(4 + size * .7f, 22);             // earth and small stones fly out of it
    for (int i = 0; i < bitsn; i++) {
        V3 way = vup(vmul(rball(), 4 + size * .45f), 4 + size * .3f);
        if (i % 4 == 0 && size > 7) beast_bit(rand() % 3 ? M_BROCK : M_LUMP, vup(p, .6f), way, rnd(1.4f, 2.2f), rnd(.12f, .3f) * fminf(2.6f, size * .13f), .04f, 1);
        else air_add(&(Air){ AIR_CLOUD + rand() % 6, 0, vup(p, .4f), way, rnd(.7f, 1.3f), rnd(.4f, 1.1f) + size * .025f, .5f, 3, .5f, 15, earth(.32f) | 250 });
    }
    if (in_forest) for (int i = 0; i < bitsn / 2; i++) air_add(&(Air){ rand() % 3 ? AIR_BROWNLEAF : AIR_LEAF, 0, vadd(vup(p, 1), vmul(rball(), size * .3f)), vup(vmul(rball(), 3 + size * .3f), 3 + size * .2f), rnd(2.2f, 4), rnd(.35f, .65f), .3f, rnd(-5, 5), 1.6f, 3.2f, 0x80786AFF });
}

int air_bit(int model, V3 at, V3 way, float life, float from, float to)
{
    if (tried > 6) return 0;                                 // they can't be drawn here: the old shapes then
    float big = fmaxf(from, to);
    float fast = vlen(way);
    if (model == M_BDUST && fast < 6) { air_dust(at, big); return 1; }
    if (model == M_BDUST || model == M_DUST) {               // a wave of it, over the ground
        air_smoke(at, way, fmaxf(big, 1) * 1.7f, life * 1.25f, earth(rnd(.75f, 1)) | 150);
        if (rand() % 3 == 0) air_add(&(Air){ AIR_CLOUD + rand() % 6, 0, at, vup(vmul(way, .8f), rnd(3, 7)), 1.1f, rnd(.2f, .5f), .1f, 3, .5f, 14, earth(.45f) | 235 });
        return 1;
    }
    if (model == M_BURST) { air_flame(at, way, fmaxf(big, .5f) * 1.15f, life); return 1; }
    if (model == M_BFLUFF) { air_smoke(at, way, fmaxf(big, .6f) * 1.5f, life * 1.2f, in_forest ? 0x6C727896 : 0xE4EAF096); return 1; }
    if (model == M_FOG && big < 3 && to < from) { air_smoke(at, way, from * 1.6f, life * 1.6f, 0xD8EAF490); return 1; }
    if (model == M_FOG) { air_smoke(at, way, fmaxf(big, 1) * 1.4f, life * 1.3f, 0xCFE4F2A0); return 1; }
    if (model == M_BSPARK) {
        air_add(&(Air){ AIR_STAR, 1, at, way, life, fmaxf(from, .25f) * 1.7f, .04f, 5, .6f, 9, 0xFFD070FF });
        air_add(&(Air){ AIR_GLOW, 1, at, way, life * .6f, fmaxf(from, .25f) * 1.6f, .05f, 0, .6f, 9, 0xFF9A3070 });
        return 1;
    }
    if (model == M_BLEAF) { air_add(&(Air){ rand() % 2 ? AIR_LEAF : AIR_BROWNLEAF, 0, at, way, life * 1.8f, fmaxf(big, .3f) * 1.3f, fmaxf(big, .3f), rnd(-5, 5), 1.5f, 3.4f, in_forest ? 0x7A7A6EFF : 0xFFFFFFFF }); return 1; }
    return 0;
}

static unsigned hue(float h)                                 // a clear colour
{
    float c[3];
    for (int i = 0; i < 3; i++) { float q = fabsf(fmodf(h * 6 + (i == 0 ? 0 : i == 1 ? 4 : 2), 6) - 3) - 1; c[i] = .35f + .65f * clamp01(q); }
    return (unsigned)(c[0] * 255) << 24 | (unsigned)(c[1] * 255) << 16 | (unsigned)(c[2] * 255) << 8 | 255;
}
void air_trail(int which, V3 a, V3 b, unsigned *dice)
{
    V3 d = vsub(b, a);
    float l = vlen(d), step = quality() < 2 ? .7f : quality() == 2 ? .45f : quality() == 5 ? .24f : .34f;
    if (l < .05f || l > 30) return;
    int n = (int)(l / step) + 1;
    if (n > (quality() < 2 ? 7 : quality() == 5 ? 20 : 14)) n = quality() < 2 ? 7 : quality() == 5 ? 20 : 14;
    V3 drag = vmul(vunit(d), 1.2f), bolt = a;
    for (int i = 0; i < n; i++) {
        V3 p = vadd(vlerp(a, b, (i + .5f) / n), vmul(rball(), .07f));
        unsigned k = (*dice)++;
        switch (which) {
        case 1:                                              // sparks: a thin golden line of light that throws stars
            air_add(&(Air){ AIR_GLOW, 1, p, drag, 1.1f, 1.2f, .5f, 0, 1, .4f, 0xFFAE3CC0 });
            if (k % 2 == 0) air_add(&(Air){ AIR_STAR, 1, p, vadd(drag, vup(vmul(rball(), 2.4f), .8f)), rnd(.7f, 1.3f), rnd(.5f, 1), .3f, rnd(-6, 6), .8f, 4, 0xFFE9A8FF });
            break;
        case 2:                                              // leaves that tumble in the wind
            if (k % 2 == 0) air_add(&(Air){ k % 4 ? AIR_LEAF : AIR_BROWNLEAF, 0, p, vadd(drag, vmul(rball(), 1.3f)), rnd(1.4f, 2.4f), rnd(.16f, .3f), .14f, rnd(-6, 6), 1.5f, 1.6f, in_forest ? 0x8A8A7EFF : 0xFFFFFFFF });
            if (k % 3 == 0) air_add(&(Air){ AIR_GLOW, 0, p, drag, .6f, .4f, .8f, 0, 1.5f, 0, 0x7FB04A30 });
            break;
        case 3:                                              // clouds
            air_add(&(Air){ AIR_CLOUD + (int)(k % 6), 0, p, vadd(drag, vmul(rball(), .3f)), rnd(1, 1.6f), .35f, rnd(.9f, 1.3f), rnd(-.7f, .7f), 1.5f, -.25f, 0xF2F6FF78 });
            break;
        case 4:                                              // slime: drops that fall out of a green mist
            if (k % 2 == 0) air_add(&(Air){ AIR_SLIME, 0, p, vadd(drag, vmul(rball(), .8f)), rnd(.8f, 1.3f), rnd(.12f, .26f), .05f, 0, .4f, 6, 0xE8FFE0F0 });
            air_add(&(Air){ AIR_CLOUD + (int)(k % 6), 0, p, drag, .7f, .3f, .7f, rnd(-1, 1), 1.5f, .4f, 0x5FC23C5A });
            break;
        case 5: air_flame(p, vadd(drag, vmul(rball(), .5f)), rnd(.9f, 1.4f), rnd(.7f, 1.1f)); break;      // fire, with smoke and embers
        case 6:                                              // ice: cold mist and flakes
            air_add(&(Air){ AIR_CLOUD + (int)(k % 6), 0, p, drag, 1, .3f, .95f, rnd(-.5f, .5f), 1.5f, .3f, 0xBFE2FF50 });
            if (k % 2 == 0) air_add(&(Air){ AIR_FLAKE, 0, p, vadd(drag, vmul(rball(), .9f)), rnd(1.1f, 1.9f), rnd(.14f, .3f), .08f, rnd(-2, 2), 1.2f, .9f, 0xFFFFFFFF });
            if (k % 5 == 0) air_add(&(Air){ AIR_STAR, 1, p, drag, .6f, .6f, .04f, 2, 1, 0, 0x9ADCFFFF });
            break;
        case 7:                                              // jewels in every colour
            if (k % 3 == 0) { unsigned c = hue(k * .137f); air_add(&(Air){ AIR_GEM, 0, p, vadd(drag, vup(vmul(rball(), 1.4f), .8f)), rnd(1, 1.6f), rnd(.2f, .34f), .08f, rnd(-5, 5), .8f, 5, c }); air_add(&(Air){ AIR_GLOW, 1, p, drag, .6f, .4f, .05f, 0, 1, 1, (c & 0xFFFFFF00) | 0x70 }); }
            if (k % 4 == 1) air_add(&(Air){ AIR_STAR, 1, p, vmul(rball(), .6f), .5f, .65f, .04f, 3, 1, 0, 0xFFFFFFFF });
            break;
        case 8: {                                            // lightning: a bolt that jumps from side to side, with branches and flashes
            V3 next = vadd(vlerp(a, b, fminf((i + 1.5f) / n, 1)), vmul(rball(), .42f));
            if (!i) bolt = p;
            for (int q = 0; q < 3; q++) {
                V3 at = vadd(vlerp(bolt, next, q / 3.f), vmul(rball(), .03f));
                if (!q || (q == 1 && quality() > 1)) air_add(&(Air){ AIR_GLOW, 1, at, { 0, 0, 0 }, rnd(.22f, .4f), .46f, .2f, 0, 0, 0, 0x5C9CFFC0 });
                air_add(&(Air){ AIR_GLOW, 1, at, { 0, 0, 0 }, rnd(.16f, .3f), .18f, .06f, 0, 0, 0, 0xF4FAFFFF });
            }
            bolt = next;
            if (k % 6 == 0 && quality()) {                   // a branch
                V3 w = next, go_ = vup(vmul(rball(), .34f), -.12f);
                for (int q = 0, many_ = quality() < Q_GOOD ? 3 : 5; q < many_; q++) { w = vadd(w, vadd(go_, vmul(rball(), .13f))); air_add(&(Air){ AIR_GLOW, 1, w, { 0, 0, 0 }, rnd(.12f, .26f), .24f - q * .025f, .05f, 0, 0, 0, 0x9CC8FFE0 }); }
            }
            if (k % 9 == 0) air_add(&(Air){ AIR_GLOW, 1, next, { 0, 0, 0 }, .14f, 3.4f, 2.2f, 0, 0, 0, 0x4C86FF48 });
            if (k % 4 == 0) air_add(&(Air){ AIR_STAR, 1, next, vmul(rball(), 3.5f), rnd(.3f, .7f), .4f, .05f, rnd(-9, 9), .5f, 5, 0xC8E2FFFF });
            break;
        }
        }
    }
}

// ---- what draws them ----

static void init(void)
{
    void *k_v3 = il2_class("UnityEngine", "Vector3"), *k_c = il2_class("UnityEngine", "Color32");
    k_mesh = il2_class("UnityEngine", "Mesh");
    m_ctor = il2_method(k_mesh, ".ctor", 0, 0); m_verts = il2_method(k_mesh, "set_vertices", 1, 0); m_uv = il2_method(k_mesh, "set_uv", 1, 0); m_tris = il2_method(k_mesh, "set_triangles", 1, 0);
    m_col = il2_method(k_mesh, "set_colors32", 1, 0); m_bounds = il2_method(k_mesh, "set_bounds", 1, 0);
    void *v = il2_array(k_v3, MOST * 4);
    arr_v = v ? il2_hold(v) : 0;
    void *c = il2_array(k_c, MOST * 4);
    arr_c = c ? il2_hold(c) : 0;
}

static int make(int k)
{
    if (!tex) {
        int w, f, bytes;
        unsigned char *d = forest_picture(4, &w, &f, &bytes);
        void *t = d ? texture_small(d, bytes, w, w, f) : 0;
        free(d);
        tex = t ? il2_hold(t) : 0;
    }
    if (!il2_alive(il2_held(mat[k]))) {
        void *m = shader_material(k ? "Mobile/Particles/Additive" : "Sprites/Default");
        if (!m && k) m = shader_material("Sprites/Default");
        if (!m) return 0;
        material_picture_only(m, il2_held(tex));
        material_queue(m, k ? 3700 : 3000);                   // what shines is drawn after the dark of the night
        il2_drop(mat[k]); mat[k] = il2_hold(m);
    }
    void *m = il2_new(k_mesh), *uv = il2_array(il2_class("UnityEngine", "Vector2"), MOST * 4), *t = il2_array(il2_class("System", "Int32"), MOST * 6);
    if (!m || !uv || !t || !tex) return 0;
    uint32_t h1 = il2_hold(uv), h2 = il2_hold(t);
    il2_call(m_ctor, m, 0);
    int *q = (int *)il2_items(t);
    for (int i = 0; i < MOST; i++) { int f[6] = { i * 4, i * 4 + 1, i * 4 + 2, i * 4, i * 4 + 2, i * 4 + 3 }; memcpy(q + i * 6, f, sizeof f); }
    void *a[] = { il2_held(arr_v) }, *b[] = { t };
    il2_call(m_verts, m, a);
    il2_call(m_tris, m, b);
    float big[6] = { 0, 0, 0, 9000, 9000, 9000 };            // always in sight
    void *c[] = { big };
    if (m_bounds) il2_call(m_bounds, m, c);
    il2_drop(h1); il2_drop(h2);
    if (il2_alive(il2_held(mesh[k]))) game_destroy(il2_held(mesh[k]));
    il2_drop(mesh[k]); mesh[k] = il2_hold(m);
    void *o = thing(k ? "DoggoLeveling_Lights" : "DoggoLeveling_Air", 0, (V3){ 0, 0, 0 }, m, il2_held(mat[k]));
    il2_drop(go[k]); go[k] = o ? il2_hold(o) : 0;
    seen[k] = 1;
    return o != 0;
}

void air_tick(float dt)
{
    static uint32_t arr_uv;
    static int was[2];
    V3 eye;
    dusts = 0;
    if (!many[0] && !many[1] && !was[0] && !was[1]) return;
    if (!models_ready() || !game_player() || !my_head(&eye, 0)) { many[0] = many[1] = 0; return; }
    if (!k_mesh) init();
    if (dt > .2f) dt = .02f;
    if (!m_col || !arr_c || !arr_v || !m_verts || !m_uv) { many[0] = many[1] = 0; return; }
    if (!arr_uv) { void *u = il2_array(il2_class("UnityEngine", "Vector2"), MOST * 4); if (!u) return; arr_uv = il2_hold(u); }
    for (int k = 0; k < 2; k++) {
        if (!many[k] && !was[k]) continue;
        if (!il2_alive(il2_held(go[k]))) { if (tried > 6) { many[k] = 0; continue; } if (!make(k)) { tried++; many[k] = 0; continue; } }
        V3 *v = (V3 *)il2_items(il2_held(arr_v));
        unsigned char *c = (unsigned char *)il2_items(il2_held(arr_c)); float *u = (float *)il2_items(il2_held(arr_uv));
        for (int i = 0; i < many[k];) {
            Bit *b = &bits[k][i];
            b->age += dt;
            if (b->age >= b->a.life) { *b = bits[k][--many[k]]; continue; }
            float stop = expf(-b->a.slow * dt), t = b->age / b->a.life;
            if (b->strip) {
                V3 p = b->a.at, q = b->a.way, side = vcross(vsub(q, p), vsub(eye, vlerp(p, q, .5f)));
                float l = vlen(side), u0 = (AIR_GLOW % 4) * .25f + .003f, mid = 1 - (AIR_GLOW / 4) * .25f - .003f - .122f, uv[8] = { u0, mid, u0, mid, u0 + .244f, mid, u0 + .244f, mid };      // straight through the middle of the soft light
                side = vmul(side, l > 1e-5f ? b->a.from * .5f / l : 0);
                v[i * 4] = vsub(p, side); v[i * 4 + 1] = vsub(q, side); v[i * 4 + 2] = vadd(q, side); v[i * 4 + 3] = vadd(p, side);
                unsigned char col[4] = { b->a.colour >> 24, b->a.colour >> 16, b->a.colour >> 8, (unsigned char)((b->a.colour & 255) * (1 - t * t)) };
                memcpy(u + i * 8, uv, sizeof uv);
                for (int j = 0; j < 4; j++) memcpy(c + (i * 4 + j) * 4, col, sizeof col);
                i++;
                continue;
            }
            b->a.way = vmul(b->a.way, stop);
            b->a.way.y -= b->a.falls * dt;
            b->a.at = vadd(b->a.at, vmul(b->a.way, dt));
            b->spin += b->a.turn * dt;
            V3 to = vsub(eye, b->a.at);
            float far = vlen(to), s = lerpf(b->a.from, b->a.to, 1 - (1 - t) * (1 - t)) * .5f, a = (b->a.colour & 255) / 255.f * (t < .12f ? t / .12f : 1 - smooth((t - .35f) / .65f));
            if (far < 1.6f) a *= clamp01((far - .5f) / 1.1f);       // never a wall of smoke in your face
            V3 z = far > .01f ? vmul(to, 1 / far) : (V3){ 0, 0, 1 }, x = vunit(vcross((V3){ 0, 1, 0 }, z)), y = vcross(z, x);
            float co = cosf(b->spin) * s, si = sinf(b->spin) * s;
            V3 X = vadd(vmul(x, co), vmul(y, si)), Y = vadd(vmul(x, -si), vmul(y, co)), p = b->a.at;
            v[i * 4] = vsub(vsub(p, X), Y); v[i * 4 + 1] = vadd(vsub(p, X), Y); v[i * 4 + 2] = vadd(vadd(p, X), Y); v[i * 4 + 3] = vsub(vadd(p, X), Y);
            float u0 = (b->a.pic % 4) * .25f + .003f, v1 = 1 - (b->a.pic / 4) * .25f - .003f, e = .244f, uv[8] = { u0, v1 - e, u0, v1, u0 + e, v1, u0 + e, v1 - e };
            unsigned char col[4] = { b->a.colour >> 24, b->a.colour >> 16, b->a.colour >> 8, (unsigned char)(clamp01(a) * 255) };
            memcpy(u + i * 8, uv, sizeof uv);
            for (int j = 0; j < 4; j++) memcpy(c + (i * 4 + j) * 4, col, sizeof col);
            i++;
        }
        for (int i = many[k]; i < was[k]; i++) for (int j = 0; j < 4; j++) v[i * 4 + j] = (V3){ 0, -50, 0 };
        void *m = il2_held(mesh[k]), *a1[] = { il2_held(arr_v) }, *a2[] = { il2_held(arr_uv) }, *a3[] = { il2_held(arr_c) };
        il2_call(m_verts, m, a1); il2_call(m_uv, m, a2); il2_call(m_col, m, a3);
        for (int i = 0; i < many[k]; i++) for (int j = 0; j < 4; j++) v[i * 4 + j] = (V3){ 0, -50, 0 };       // clean for the other shape
        was[k] = many[k];
        if (seen[k] != (many[k] > 0)) { seen[k] = many[k] > 0; go_show(il2_held(go[k]), seen[k]); }      // nothing in the air: nothing to draw
    }
}
