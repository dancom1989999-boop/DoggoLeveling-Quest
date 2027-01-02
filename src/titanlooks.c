// Better titans: the normal and abnormal titans and the crawlers with a rounder body, drawn skin, hair and faces of their own. Only how they look. The game's own body stays where it is, unseen: the game
// makes what you can hit and hook out of it, so nobody has an advantage or a disadvantage, and players with and without this can play together.
// The host switches it for everyone with the mod, and you can switch it on for yourself, like the better bosses. Made from the model of Attack on Quest, with the permission of its makers
// (tools/titans). The same as TitanLooks.cs of the PC mod; the bodies and pictures here are lighter for the headset.
#include "titanlooks.h"
#include "ahead.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "titans.h"
#include "vec.h"
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef SRC
#define SRC "src"
#endif
#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.global " #name "_end\n.hidden " #name "_end\n" #name "_end:\n.balign 4\n.previous\n"); extern const unsigned char name[], name##_end[]
DATA(titan_pak, "titan.pak");
DATA(titantex_bin, "titantex.bin");

#define KEY "dgTitanLooks"
enum { BONES = 63, CORNERS = 3894, LODS = 2, PICS = 12, MANY = 64 };
typedef struct { float v[3], n[3], uv[2], t[4]; unsigned char b[4], w[4]; } Vert;
typedef struct { uint32_t t, old, go, now, hair; int lod, face, seen, fat, shown; float w[3], col[3]; double next; } Body;
static Body bodies[MANY];
static uint32_t lod_mesh[LODS], tex[PICS], mat[8];           // mat: body, hair, five faces, the body of a fat one
static int ready, bad, was_on;
static double next, next_say;
static void *k_mesh, *k_v3, *k_v2, *k_v4, *k_bw, *k_m4, *k_int, *k_mat, *k_tr, *t_smr, *m_new, *m_sv, *m_sn, *m_su, *m_stg, *m_sbw, *m_sbp, *m_sub, *m_tri, *m_shape, *m_count, *m_name, *m_get, *m_set, *m_bones, *m_sbones, *m_sroot, *m_gmats, *m_smats,
    *m_on, *m_put, *m_sw, *m_go, *m_active, *m_tex, *m_layer, *m_slayer, *f_mesh[4], *kind[4];
static void *m_bounds;
static float (*get_weight)(void *, int);                      // the game's own code has no method for it any more: see engine.c

void titanlooks_init(void)
{
    static const char *const names[4] = { "TitanAI_Multi", "CrawlerAIMulti", "TitanAI", "CrawlerAI" };
    void *smr = il2_class("UnityEngine", "SkinnedMeshRenderer"), *re = il2_class("UnityEngine", "Renderer"), *me = k_mesh = il2_class("UnityEngine", "Mesh"), *ob = il2_class("UnityEngine", "Object"), *go = il2_class("UnityEngine", "GameObject");
    k_v3 = il2_class("UnityEngine", "Vector3"); k_v2 = il2_class("UnityEngine", "Vector2"); k_v4 = il2_class("UnityEngine", "Vector4"); k_bw = il2_class("UnityEngine", "BoneWeight"); k_m4 = il2_class("UnityEngine", "Matrix4x4"); k_int = il2_class("System", "Int32"); k_mat = il2_class("UnityEngine", "Material"); k_tr = il2_class("UnityEngine", "Transform");
    m_new = il2_method(me, ".ctor", 0, 0); m_sv = il2_method(me, "set_vertices", 1, 0); m_sn = il2_method(me, "set_normals", 1, 0); m_su = il2_method(me, "set_uv", 1, 0); m_stg = il2_method(me, "set_tangents", 1, 0); m_sbw = il2_method(me, "set_boneWeights", 1, 0); m_sbp = il2_method(me, "set_bindposes", 1, 0);
    m_sub = il2_method(me, "set_subMeshCount", 1, 0); m_tri = il2_method(me, "SetTriangles", 2, "Int32[],Int32"); m_shape = il2_method(me, "AddBlendShapeFrame", 5, 0); m_count = il2_method(me, "get_vertexCount", 0, 0); m_name = il2_method(ob, "get_name", 0, 0);
    m_get = il2_method(smr, "get_sharedMesh", 0, 0); m_set = il2_method(smr, "set_sharedMesh", 1, 0); m_bones = il2_method(smr, "get_bones", 0, 0); m_sbones = il2_method(smr, "set_bones", 1, 0); m_sroot = il2_method(smr, "set_rootBone", 1, 0); m_sw = il2_method(smr, "SetBlendShapeWeight", 2, 0);
    m_gmats = il2_method(re, "get_sharedMaterials", 0, 0); m_smats = il2_method(re, "set_sharedMaterials", 1, 0); m_on = il2_method(re, "get_enabled", 0, 0); m_put = il2_method(re, "set_enabled", 1, 0);
    m_go = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0); m_active = il2_method(go, "get_activeInHierarchy", 0, 0); m_layer = il2_method(go, "get_layer", 0, 0); m_slayer = il2_method(go, "set_layer", 1, 0); m_tex = il2_method(k_mat, "get_mainTexture", 0, 0);
    t_smr = smr ? il2_held(il2_hold(il2_type(smr))) : 0;
    m_bounds = il2_method(me, "set_bounds", 1, 0);
    for (int i = 0; i < 4; i++) { kind[i] = il2_class("", names[i]); f_mesh[i] = kind[i] ? il2_field(kind[i], "titanMesh") : 0; }
    const int *h = (const int *)titan_pak;
    ready = m_sv && m_sn && m_su && m_stg && m_sbw && m_sbp && m_tri && m_shape && m_get && m_set && m_bones && m_sbones && m_sroot && m_sw && m_gmats && m_smats && m_on && m_put && m_go && m_active && t_smr && m_bounds && f_mesh[0] && !memcmp(titan_pak, "DGT1", 4) && h[1] == BONES && h[2] == LODS;
    say("better titans: %s", ready ? "ready" : "not in this version of the game");
    ahead_file(titan_pak, titan_pak_end - titan_pak);
    ahead_file(titantex_bin, titantex_bin_end - titantex_bin);
}

// ---- who sees them ----

static int host(void) { return !in_room || am_host; }
int titanlooks_all(void)
{
    if (host()) return !pr_get("set_plain_titans");
    void *v = room_prop(KEY);
    return il2_is(v, "Int32") && UNBOX(v, int32_t) == 1;
}
int titanlooks_mine(void) { return pr_get("set_tlooks_me") == 1; }
static int on(void) { return ready && !bad && (titanlooks_all() || titanlooks_mine()); }
void titanlooks_switch_all(void)
{
    if (!host()) { note("Only the host can switch this for everyone. You can use \"Only for me\""); return; }
    int o = !titanlooks_all();
    pr_put("set_plain_titans", !o);
    if (in_room) room_put(KEY, net_int(o), 0, 0);
    next = 0;
    note(o ? "Better titans: ON for everyone with the mod" : titanlooks_mine() ? "Better titans: only for you now" : "Better titans: off");
}
void titanlooks_switch_mine(void)
{
    int o = !titanlooks_mine();
    pr_put("set_tlooks_me", o);
    next = 0;
    note(o ? "Better titans: ON for you" : titanlooks_all() ? "The host has them on, so you still see them" : "Better titans: off");
}
const char *titanlooks_status(void) { return !ready || bad ? "not in this version of the game" : !on() ? "You see the game's own titans." : titanlooks_all() ? "On for everyone with the mod." : "On, only for you."; }

// ---- bodies and pictures ----

static void fill(void *mesh, void *method, void *klass, const void *data, int n, int size)
{
    void *arr = il2_array(klass, n), *a[] = { arr };
    if (!arr) return;
    memcpy(il2_items(arr), data, (size_t)n * size);
    il2_call(method, mesh, a);
}
static int make(int want)
{
    const unsigned char *p = titan_pak + 12;
    const float *bind = (const float *)p;
    p += BONES * 48;
    for (int l = 0; l < LODS; l++) {
        int n = *(const int *)p, tn[3];
        const Vert *v = (const Vert *)(p + 4);
        const uint16_t *t[3];
        p += 4 + n * sizeof(Vert);
        for (int k = 0; k < 3; k++) { tn[k] = *(const int *)p; t[k] = (const uint16_t *)(p + 4); p += 4 + (tn[k] + tn[k] % 2) * 2; }
        const float *s = (const float *)p;
        p += (size_t)n * 3 * 24;
        if (l != want) continue;
        void *m = il2_new(k_mesh);
        float *f = malloc((size_t)n * 16);
        struct { float w[4]; int b[4]; } *bw = malloc((size_t)n * 32);
        if (!m || !f || !bw) { free(f); free(bw); return 0; }
        uint32_t h = il2_hold(m);
        il2_call(m_new, m, 0);
#define COLUMN(count, field) for (int i = 0; i < n; i++) memcpy(f + i * count, v[i].field, count * 4)
        COLUMN(3, v); fill(m, m_sv, k_v3, f, n, 12);
        COLUMN(3, n); fill(m, m_sn, k_v3, f, n, 12);
        COLUMN(2, uv); fill(m, m_su, k_v2, f, n, 8);
        COLUMN(4, t); fill(m, m_stg, k_v4, f, n, 16);
        for (int i = 0; i < n; i++) for (int k = 0; k < 4; k++) { bw[i].w[k] = v[i].w[k] / 255.f; bw[i].b[k] = v[i].b[k]; }
        fill(m, m_sbw, k_bw, bw, n, 32);
        float x[BONES * 16];                                 // column after column
        for (int i = 0; i < BONES; i++) for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) x[i * 16 + c * 4 + r] = r == 3 ? c == 3 : bind[i * 12 + r * 4 + c];
        fill(m, m_sbp, k_m4, x, BONES, 64);
        int subs = 3;
        void *a[] = { &subs };
        il2_call(m_sub, m, a);
        for (int k = 0; k < 3; k++) {
            void *arr = il2_array(k_int, tn[k]), *b[] = { arr, &k };
            if (!arr) continue;
            int *q = (int *)il2_items(arr);
            for (int i = 0; i < tn[k]; i++) q[i] = t[k][i];
            il2_call(m_tri, m, b);
        }
        static const char *const names[3] = { "Body", "Hair", "Head" };
        for (int k = 0; k < 3; k++, s += n * 6) {
            void *d = il2_array(k_v3, n);
            uint32_t hd = d ? il2_hold(d) : 0;
            void *dn = il2_array(k_v3, n);
            if (!d || !dn) { il2_drop(hd); continue; }
            uint32_t hn = il2_hold(dn);
            float *o = (float *)il2_items(d), *on_ = (float *)il2_items(dn), full = 100;
            for (int i = 0; i < n; i++) { memcpy(o + i * 3, s + i * 6, 12); memcpy(on_ + i * 3, s + i * 6 + 3, 12); }
            void *c[] = { il2_str(names[k]), &full, d, dn, 0 };
            il2_call(m_shape, m, c);
            il2_drop(hd); il2_drop(hn);
        }
        float box[6] = { 0, 1.5f, 0, 8, 8, 8 };              // around all of him, wherever his arms are, counted from his feet and from his hips
        void *bx[] = { box };
        il2_call(m_bounds, m, bx);
        free(f); free(bw);
        if (!il2_alive(il2_held(h))) { il2_drop(h); return 0; }
        il2_drop(lod_mesh[l]); lod_mesh[l] = h;
        return 1;
    }
    return 0;
}
/// One more thing at a time, so the game never stops for them. 0 = not all of it is there yet.
static int things(void)
{
    static void *m_float, *m_key, *m_sett;
    for (int l = 0; l < LODS; l++) if (!il2_alive(il2_held(lod_mesh[l]))) { if (!make(l)) bad = 1; return 0; }
    int bumps = quality() > 0;
    const unsigned char *p = titantex_bin;
    for (int k = 0; k < PICS; k++) {
        const int *h = (const int *)p;
        int w = h[0], bytes = h[3], most = quality() == 0 ? 512 : 1024;
        const unsigned char *d = p + 16;
        p = d + bytes;
        if (il2_alive(il2_held(tex[k])) || (k >= 7 && k != 10 && !bumps)) continue;
        while (w > most) { bytes -= w * w / 2; d += w * w / 2; w /= 2; }
        void *t = texture_small(d, bytes, w, w, h[2]);
        if (!t) { bad = 1; return 0; }
        texture_slant(t, 4);
        il2_drop(tex[k]); tex[k] = il2_hold(t);
        return 0;
    }
    if (!m_float) { m_float = il2_method(k_mat, "SetFloat", 2, "String,Single"); m_key = il2_method(k_mat, "EnableKeyword", 1, 0); m_sett = il2_method(k_mat, "SetTexture", 2, "String,Texture"); }
    for (int i = 0; i < 8; i++) {
        if (il2_alive(il2_held(mat[i]))) continue;
        void *m = shader_material("Standard");
        if (!m) { bad = 1; return 0; }
        material_picture(m, il2_held(tex[i == 7 ? 10 : i]), 0, 1);
        float s = i == 1 ? .34f : .20f;
        void *b = bumps ? il2_held(tex[i == 7 ? 11 : 7 + (i < 2 ? i : 2)]) : 0, *a[] = { il2_str("_Glossiness"), &s }, *c[] = { il2_str("_BumpMap"), b }, *d[] = { il2_str("_NORMALMAP") };
        if (m_float) il2_call(m_float, m, a);
        if (b && m_sett && m_key) { il2_call(m_sett, m, c); il2_call(m_key, m, d); }
        il2_drop(mat[i]); mat[i] = il2_hold(m);
    }
    return 1;
}

// ---- the titans ----

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
static void *own(void *t) { void *c = il2_class_of(t); for (int i = 0; i < 4; i++) if (kind[i] == c && f_mesh[i]) { void *r = il2_ref(t, f_mesh[i]); return il2_alive(r) ? r : 0; } return 0; }
/// The game's own body, and not one that this mod gave him, like that of the Smiling or the Mountain Titan.
static int plain(void *r)
{
    void *m = r ? il2_call(m_get, r, 0) : 0, *c = il2_alive(m) ? il2_call(m_count, m, 0) : 0, *n;
    return c && UNBOX(c, int32_t) == CORNERS && (n = il2_call(m_name, m, 0)) && il2_text_is(n, "Titan");
}
/// How much of a shape the game gave him. Where that can't be asked, all are a bit of everything.
static float weight(void *r, int i)
{
    if (!get_weight) get_weight = (float (*)(void *, int))il2_engine("UnityEngine.SkinnedMeshRenderer::GetBlendShapeWeight");
    return get_weight ? get_weight(r, i) : 30;
}
/// The game's own body is switched off, and nothing can be hit differently because of that: the game makes what you can hit out of the body itself, seen or not.
static void old_hide(Body *b)
{
    void *o = il2_held(b->old);
    if (!yes(il2_call(m_on, o, 0))) return;
    unsigned char no = 0;
    void *a[] = { &no };
    b->shown = 1;                                            // the game, or the end of a boss fight, wants him to be seen
    il2_call(m_put, o, a);
}
/// For who wants to know whether the game shows this body: with us in front of it, its own switch says no.
int titanlooks_shown(void *skin)
{
    for (int i = 0; i < MANY; i++) if (bodies[i].t && il2_held(bodies[i].old) == skin) return bodies[i].shown || yes(il2_call(m_on, skin, 0));
    return m_on && skin && yes(il2_call(m_on, skin, 0));
}
static void weigh(void *r, int i, float w) { void *a[] = { &i, &w }; il2_call(m_sw, r, a); }
static void mesh_put(Body *b, int lod)
{
    void *r = il2_held(b->now), *a[] = { il2_held(lod_mesh[lod]) };
    il2_call(m_set, r, a);
    for (int i = 0; i < 3; i++) weigh(r, i, b->w[i]);
    b->lod = lod;
}
static void away(Body *b)
{
    void *g = il2_held(b->go), *o = il2_held(b->old), *h = il2_held(b->hair);
    if (il2_alive(g)) game_destroy(g);
    if (il2_alive(h)) game_destroy(h);
    if (il2_alive(o) && b->shown && m_put) { unsigned char yes_ = 1; void *a[] = { &yes_ }; il2_call(m_put, o, a); }
    il2_drop(b->t); il2_drop(b->old); il2_drop(b->go); il2_drop(b->now); il2_drop(b->hair);
    memset(b, 0, sizeof *b);
}
/// His shape, his hair and his face are those the game gave him.
static void dress(Body *b)
{
    void *o = il2_held(b->old), *r = il2_held(b->now), *was = il2_call(m_gmats, o, 0), *name;
    b->next = now_s() + .3 + rnd(0, .1f);
    for (int i = 0; i < 3; i++) { float w = weight(o, i); if (w != b->w[i]) { b->w[i] = w; weigh(r, i, w); } }
    if (il2_count(was) < 3) return;
    void *m0 = il2_items(was)[0], *m2 = il2_items(was)[2], *t = il2_alive(m2) && m_tex ? il2_call(m_tex, m2, 0) : 0;
    int face = 0;
    if (il2_alive(t) && (name = il2_call(m_name, t, 0))) { static const char *const f[5] = { "TitanFace1", "TitanFace2", "TitanFace3", "TitanFace4", "TitanFace5" }; for (int i = 0; i < 5; i++) if (il2_text_is(name, f[i])) face = i; }
    float c[4] = { .36f, .25f, .14f, 1 };
    if (il2_alive(m0)) material_colour(m0, c);
    int fat = b->w[0] >= 40;                                 // no abs on a fat one
    if (face == b->face - 1 && fat == b->fat && !memcmp(c, b->col, 12) && il2_alive(il2_held(b->hair))) return;
    void *h = il2_held(b->hair);
    if (!il2_alive(h)) { h = material_like(il2_held(mat[1])); if (!h) return; il2_drop(b->hair); b->hair = il2_hold(h); }
    b->face = face + 1; b->fat = fat; memcpy(b->col, c, 12);
    material_tint(h, fminf(1, c[0] * 1.3f + .02f), fminf(1, c[1] * 1.3f + .02f), fminf(1, c[2] * 1.3f + .02f), 1);
    void *l = il2_array(k_mat, 3), *a[] = { l };
    if (!l) return;
    il2_items(l)[0] = h; il2_items(l)[1] = il2_held(mat[fat ? 7 : 0]); il2_items(l)[2] = il2_held(mat[2 + face]);
    il2_call(m_smats, r, a);
}
static void add(void *t)
{
    Body *b = 0;
    for (int i = 0; i < MANY; i++) { if (bodies[i].t && il2_held(bodies[i].t) == t) return; if (!bodies[i].t && !b) b = &bodies[i]; }
    void *o = b ? own(t) : 0, *bones = o && plain(o) ? il2_call(m_bones, o, 0) : 0;
    if (il2_count(bones) != BONES) return;
    uint32_t hb = il2_hold(bones);
    // Not under the titan: the game looks there for bodies when it makes what you can hit
    void *g = game_make("DoggoLeveling_TitanBody"), *r = g ? game_add(g, t_smr) : 0;
    if (!il2_alive(r)) { if (il2_alive(g)) game_destroy(g); il2_drop(hb); return; }
    *b = (Body){ .t = il2_hold(t), .old = il2_hold(o), .go = il2_hold(g), .now = il2_hold(r) };
    bones = il2_held(hb);
    void *a[] = { bones }, *root[] = { il2_items(bones)[0] }, *go = il2_call(m_go, o, 0), *ly = go && m_layer ? il2_call(m_layer, go, 0) : 0;
    unsigned char no = 0;
    void *off[] = { &no };
    il2_call(m_put, r, off);
    il2_call(m_sbones, r, a); il2_call(m_sroot, r, root);
    if (ly && m_slayer) { int layer = UNBOX(ly, int32_t); void *s[] = { &layer }; il2_call(m_slayer, g, s); }
    il2_drop(hb);
    for (int i = 0; i < 3; i++) b->w[i] = weight(o, i);
    mesh_put(b, LODS - 1);
    dress(b);
}

/// This one gets another body: ours goes at once, and the game's own renderer is back before it has the new one.
void titanlooks_leave(void *skin) { for (int i = 0; i < MANY; i++) if (bodies[i].t && il2_held(bodies[i].old) == skin) away(&bodies[i]); }

void titanlooks_again(void)
{
    for (int i = 0; i < MANY; i++) if (bodies[i].t) away(&bodies[i]);
    for (int i = 0; i < 8; i++) { void *m = il2_held(mat[i]); if (il2_alive(m)) game_destroy(m); il2_drop(mat[i]); mat[i] = 0; }
    for (int i = 0; i < PICS; i++) { void *t = il2_held(tex[i]); if (il2_alive(t)) game_destroy(t); il2_drop(tex[i]); tex[i] = 0; }
    next = 0;
}
void titanlooks_tick(void)
{
    if (!ready) return;
    double now = now_s();
    V3 eye = { 0, 0, 0 };
    Q4 q;
    int have = my_eyes(&eye, &q);
    static const float near[] = { 28, 45, 65, 90 };
    int ql = quality();
    float reach = near[ql < 0 ? 0 : ql > 3 ? 3 : ql];
    for (int i = 0; i < MANY; i++) {
        Body *b = &bodies[i];
        if (!b->t) continue;
        void *o = il2_held(b->old), *r = il2_held(b->now), *go;
        if (!il2_alive(il2_held(b->t)) || !il2_alive(o) || !il2_alive(r)) { away(b); continue; }
        old_hide(b);
        int see = b->shown && (go = il2_call(m_go, o, 0)) && yes(il2_call(m_active, go, 0)) && !titans_hidden();
        if (see != b->seen) { unsigned char v = see; void *a[] = { &v }; il2_call(m_put, r, a); b->seen = see; }
        if (now < b->next) continue;
        if (!plain(o)) { away(b); continue; }                // he became another one
        dress(b);
        if (!see || !have) continue;
        float far = vdist(eye, game_pos(game_transform(o)));
        int lod = far < (b->lod ? reach * .85f : reach) ? 0 : 1;
        if (lod != b->lod) mesh_put(b, lod);
    }
    if (now < next) return;
    next = now + .5;
    if (in_room && am_host && now > next_say) {
        void *v = room_prop(KEY);
        int o = titanlooks_all();
        if (!il2_is(v, "Int32") || UNBOX(v, int32_t) != o) { room_put(KEY, net_int(o), 0, 0); next_say = now + 3; }
    }
    if (!on()) { if (was_on) { for (int i = 0; i < MANY; i++) if (bodies[i].t) away(&bodies[i]); was_on = 0; } return; }
    was_on = 1;
    if (!things()) { next = now + .05; return; }
    void *all[MANY];
    for (int i = 0, n = game_titans(all, MANY); i < n; i++) add(all[i]);
}
