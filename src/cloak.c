#include "cloak.h"
#include "game.h"
#include "models.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "wear.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The game's cloak is cloth that moves, tied to its 171 corners. Every shape in cloaks.bin (tools/cloaks.py) has the same corners in the same order, only somewhere else.
const Cloak cloaks[] = {
#include "cloaks.inc"
};
const int cloak_count = sizeof cloaks / sizeof *cloaks;
static uint32_t cloth_[sizeof cloaks / sizeof *cloaks], extra_[sizeof cloaks / sizeof *cloaks];
static struct { uint32_t rend, copy, seen[2]; int now; } on[24];
static void *k_mat, *t_smr, *t_mr, *m_comp, *m_clone, *m_mesh, *m_on, *m_is, *m_active, *m_mats, *m_set, *m_parent, *m_layer, *m_set_layer;
#ifndef SRC
#define SRC "."
#endif
__asm__(".section .rodata\n.balign 4\n.global cloaks_bin\n.hidden cloaks_bin\ncloaks_bin:\n.incbin \"" SRC "/cloaks.bin\"\n.balign 4\n.previous\n"); extern const unsigned char cloaks_bin[];

void cloak_init(void)
{
    void *smr = il2_class("UnityEngine", "SkinnedMeshRenderer"), *re = il2_class("UnityEngine", "Renderer"), *go = il2_class("UnityEngine", "GameObject"), *tr = il2_class("UnityEngine", "Transform");
    k_mat = il2_class("UnityEngine", "Material");
    t_smr = il2_held(il2_hold(il2_type(smr)));
    t_mr = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    m_comp = il2_method(go, "GetComponent", 1, "Type");
    m_clone = il2_method(il2_class("UnityEngine", "Object"), "Instantiate", 1, "Object");
    m_mesh = il2_method(smr, "set_sharedMesh", 1, 0);
    m_on = il2_method(re, "set_enabled", 1, 0);
    m_is = il2_method(re, "get_enabled", 0, 0);
    m_mats = il2_method(re, "get_sharedMaterials", 0, 0);
    m_set = il2_method(re, "set_sharedMaterials", 1, 0);
    m_active = il2_method(go, "get_activeSelf", 0, 0);
    m_layer = il2_method(go, "get_layer", 0, 0);
    m_set_layer = il2_method(go, "set_layer", 1, 0);
    m_parent = il2_method(tr, "get_parent", 0, 0);
}

// ---- shop ----

const char *cloak_key(int i) { static char k[40]; snprintf(k, sizeof k, "own_cloak_%s", cloaks[i].id); return k; }
int cloak_have(int i) { return pr_get(cloak_key(i)) == 1; }
int cloak_worn(void) { int i = pr_get("wear_cloak"); return i > 0 && i <= cloak_count && cloak_have(i - 1) ? i : 0; }
void cloak_use(int i)
{
    wear_soon();
    if (i < 0 || cloak_worn() == i + 1) { pr_put("wear_cloak", 0); note("Your cloak has the game's own shape again"); return; }
    if (!cloak_have(i)) {
        if (!pr_spend(cloaks[i].price)) return;
        pr_put(cloak_key(i), 1);
        sfx_me("buy", .6f);
        pr_check();
    }
    pr_put("wear_cloak", i + 1);
    note("New shape: %s. Every design fits on it", cloaks[i].name);
}

// ---- putting it on ----

static V3 *corners(const unsigned char *p, int n, V3 **normals)
{
    V3 *v = malloc(n * sizeof(V3) * 2);
    if (!v) return 0;
    *normals = v + n;
    for (int i = 0; i < n; i++) {
        int16_t a[3];
        const signed char *q = (const signed char *)p + n * 6 + i * 3;
        memcpy(a, p + i * 6, 6);
        v[i] = (V3){ a[0] * (1.25f / 32767), a[1] * (1.25f / 32767), a[2] * (1.25f / 32767) };
        v[n + i] = (V3){ q[0] / 127.f, q[1] / 127.f, q[2] / 127.f };
    }
    return v;
}
static void *solid(const unsigned char *p, int vn, const unsigned char *uv, const unsigned char *tri, int tn)
{
    V3 *n = 0, *v = corners(p, vn, &n);
    float *u = malloc(vn * 8);
    int *t = malloc(tn * sizeof(int));
    void *m = 0;
    if (v && u && t) {
        for (int i = 0; i < vn * 2; i++) { uint16_t q; memcpy(&q, uv + i * 2, 2); u[i] = q / 65535.f; }
        for (int i = 0; i < tn; i++) { uint16_t q; memcpy(&q, tri + i * 2, 2); t[i] = q; }
        m = mesh_raw(v, n, u, vn, t, tn);
    }
    free(v); free(u); free(t);
    return m;
}
/// extra: what does not move. 0 when a shape has none.
static void *shape(int which, int extra)
{
    uint32_t *keep = extra ? &extra_[which] : &cloth_[which];
    void *m = il2_held(*keep);
    if (il2_alive(m)) return m;
    il2_drop(*keep);
    *keep = 0;
    int h[3], e[2];
    memcpy(h, cloaks_bin, 12);
    const unsigned char *uv = cloaks_bin + 12, *tri = uv + h[1] * 4, *p = tri + h[2] * 2;
    for (int i = 0;; i++) {
        memcpy(e, p + h[1] * 9, 8);
        if (i == which) break;
        p += h[1] * 9 + 8 + e[0] * 13 + e[1] * 2;
    }
    if (extra) { p += h[1] * 9 + 8; m = e[0] ? solid(p, e[0], p + e[0] * 9, p + e[0] * 13, e[1]) : 0; }
    else m = solid(p, h[1], uv, tri, h[2]);
    *keep = m ? il2_hold(m) : 0;
    return m;
}

/// So that an emblem is never pulled, squeezed or cut off: the same as fit() in tools/cloaks.py. The back is a piece of its own with the emblem on it, and for each shape
/// cloaks.bin says where the corners of the back lie on a flat emblem that is as big as there is room for.
float *cloak_fit(int which, int w, int h)
{
    int head[3], e[2], back[2];
    memcpy(head, cloaks_bin, 12);
    const unsigned char *uv = cloaks_bin + 12, *p = uv + head[1] * 4 + head[2] * 2;
    for (int i = 0; i < head[0]; i++) { memcpy(e, p + head[1] * 9, 8); p += head[1] * 9 + 8 + e[0] * 13 + e[1] * 2; }
    memcpy(back, p, 8);
    p += 8;
    const unsigned char *corner = p, *tri = p + back[0] * 2, *flat_ = tri + back[1] * 2 + which * back[0] * 8;
    float *o = malloc(w * h * 2 * sizeof(float));
    if (!o) return 0;
    for (int i = 0; i < w * h; i++) o[i * 2] = -1;
    for (int t = 0; t + 2 < back[1]; t += 3) {
        float x[3], y[3], f[3][2];
        for (int k = 0; k < 3; k++) {
            uint16_t c, v, q[2];
            memcpy(&c, tri + (t + k) * 2, 2);
            memcpy(&v, corner + c * 2, 2);
            memcpy(q, uv + v * 4, 4);
            x[k] = q[0] / 65535.f * w; y[k] = q[1] / 65535.f * h;
            memcpy(f[k], flat_ + c * 8, 8);
        }
        float d = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2]);
        if (fabsf(d) < 1e-6f) continue;
        int x0 = (int)fmaxf(0, fminf(x[0], fminf(x[1], x[2])) - 2), x1 = (int)fminf(w - 1, fmaxf(x[0], fmaxf(x[1], x[2])) + 2), y0 = (int)fmaxf(0, fminf(y[0], fminf(y[1], y[2])) - 2), y1 = (int)fminf(h - 1, fmaxf(y[0], fmaxf(y[1], y[2])) + 2);
        for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
            float X = i + .5f, Y = j + .5f, a = ((y[1] - y[2]) * (X - x[2]) + (x[2] - x[1]) * (Y - y[2])) / d, b = ((y[2] - y[0]) * (X - x[2]) + (x[0] - x[2]) * (Y - y[2])) / d, c = 1 - a - b;
            if (a < -.02f || b < -.02f || c < -.02f) continue;
            float fx = f[0][0] * a + f[1][0] * b + f[2][0] * c, fy = f[0][1] * a + f[1][1] * b + f[2][1] * c, r = sqrtf(fx * fx / (.36f * .36f) + fy * fy / (.265f * .265f));
            if (r >= 2) continue;
            float s = fmaxf(0, fminf(1, r - 1)), k = 1 - s * s * (3 - 2 * s), u = X / w, v = Y / h;
            u += (fmaxf(.01f, fminf(.99f, .499f + fx)) - u) * k;      // the emblem in the middle, and at the edges the cloth as it always was
            v += (fmaxf(.02f, fminf(.77f, .492f + fy)) - v) * k;
            o[(j * w + i) * 2] = u; o[(j * w + i) * 2 + 1] = v;
        }
    }
    return o;
}

static int is_on(void *rend) { void *b = il2_alive(rend) && m_is ? il2_call(m_is, rend, 0) : 0; return b && UNBOX(b, unsigned char); }
static void put_on(void *rend, int yes) { unsigned char b = yes != 0; void *a[] = { &b }; if (il2_alive(rend) && m_on) il2_call(m_on, rend, a); }
static int there(void *go) { void *b = il2_alive(go) ? il2_call(m_active, go, 0) : 0; return b && UNBOX(b, unsigned char); }
static void *part(void *go, void *type) { void *a[] = { type }, *c = il2_alive(go) && m_comp && type ? il2_call(m_comp, go, a) : 0; return il2_alive(c) ? c : 0; }

static void forget(int k)
{
    void *copy = il2_held(on[k].copy);
    if (il2_alive(copy)) game_destroy(copy);
    il2_drop(on[k].rend); il2_drop(on[k].copy); il2_drop(on[k].seen[0]); il2_drop(on[k].seen[1]);
    memset(&on[k], 0, sizeof on[k]);
}

/// The cloth only reads its shape when it wakes up, so this is a copy of the cloak that got its shape before it ever woke.
static void make(int k, void *cloak, void *rend, int which)
{
    void *mesh = shape(which - 1, 0), *tr = go_transform(cloak), *up = il2_alive(tr) ? il2_call(m_parent, tr, 0) : 0;
    if (!mesh || !m_clone || !m_mesh || !il2_alive(up)) return;
    int was = there(cloak), seen = is_on(rend);
    if (was) go_show(cloak, 0);
    void *a[] = { cloak }, *copy = il2_call(m_clone, 0, a);
    if (was) go_show(cloak, 1);
    void *r = part(copy, t_smr), *s[] = { mesh };
    if (!r) { if (il2_alive(copy)) game_destroy(copy); return; }
    on[k].copy = il2_hold(copy);
    on[k].seen[0] = il2_hold(r);
    tr_into(go_transform(copy), up);
    il2_call(m_mesh, r, s);
    void *more = shape(which - 1, 1), *mats = il2_call(m_mats, rend, 0);
    if (more && il2_count(mats)) {
        void *g = thing("DoggoLeveling_CloakExtra", go_transform(copy), (V3){ 0, 0, 0 }, more, il2_items(mats)[0]), *e = part(g, t_mr), *l = m_layer ? il2_call(m_layer, cloak, 0) : 0;
        int32_t on_layer = l ? UNBOX(l, int32_t) : 0;
        void *b[] = { &on_layer };
        if (e && m_set_layer) il2_call(m_set_layer, g, b);       // what you don't see of your own cloak you don't see of this either
        if (e) on[k].seen[1] = il2_hold(e);
    }
    for (int i = 0; i < 2; i++) put_on(il2_held(on[k].seen[i]), seen);
    put_on(rend, 0);
    on[k].now = which;
    go_show(copy, was);
}

void cloak_dress(void *cloak, void *rend, int which, void *paint)
{
    int k = -1, free_ = -1;
    if (!il2_alive(cloak) || !il2_alive(rend)) return;
    if (which < 0 || which > cloak_count) which = 0;
    for (int i = 0; i < 24; i++) if (!on[i].rend) { if (free_ < 0) free_ = i; } else if (il2_held(on[i].rend) == rend) { k = i; break; }
    if (k >= 0 && (which != on[k].now || !il2_alive(il2_held(on[k].copy)))) {
        void *s = il2_held(on[k].seen[0]);
        put_on(rend, il2_alive(s) ? is_on(s) : 1);
        forget(k);
        free_ = k; k = -1;
    }
    if (!which) return;
    if (k < 0) {
        if (free_ < 0) return;
        k = free_;
        make(k, cloak, rend, which);
        if (!on[k].copy) return;
        on[k].rend = il2_hold(rend);
    }
    // Who hides a player hides everything on them, also the copy. Only the game's own cloak may never come back next to it.
    if (is_on(rend)) { put_on(rend, 0); for (int i = 0; i < 2; i++) put_on(il2_held(on[k].seen[i]), 1); }
    void *copy = il2_held(on[k].copy), *mats = il2_call(m_mats, rend, 0);
    if (il2_alive(paint) && k_mat && (mats = il2_array(k_mat, 1))) il2_items(mats)[0] = paint;
    if (there(copy) != there(cloak)) go_show(copy, there(cloak));
    for (int i = 0; i < 2 && il2_count(mats); i++) {
        void *s = il2_held(on[k].seen[i]), *own = il2_alive(s) ? il2_call(m_mats, s, 0) : 0, *a[] = { mats };
        if (il2_count(own) && il2_items(own)[0] != il2_items(mats)[0]) il2_call(m_set, s, a);
    }
}

void cloak_tick(void) { for (int i = 0; i < 24; i++) if (on[i].rend && !il2_alive(il2_held(on[i].rend))) forget(i); }
