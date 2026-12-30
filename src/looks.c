// Better bosses: the Armoured, the Female and the Warhammer Titan and the Beast Titan with rounder and richer bodies, new pictures and new weapons.
// Only how they look: bones, moves, hits and speed stay the game's own. The host switches it for everyone with the mod, and you can switch it on for yourself.
// Made from the models of Attack on Quest, with the permission of its makers. The same as BossLooks.cs of the PC mod; the bodies here are lighter for the headset.
#include "looks.h"
#include "ahead.h"
#include "air.h"
#include "ape.h"
#include "beasts.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef SRC
#define SRC "src"
#endif
#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.global " #name "_end\n.hidden " #name "_end\n" #name "_end:\n.balign 4\n.previous\n"); extern const unsigned char name[], name##_end[]
DATA(boss_pak, "boss.pak");
DATA(bosstex_bin, "bosstex.bin");

enum { PARTS = 15, PAINTS = 12, SPIKES = 32, SHAPES = 5, MANY = 72, BEAST_FIRST = 6 };
typedef struct { float v[3], n[3], uv[2], t[4]; unsigned char b[4], w[4]; } Vert;
typedef struct { const char *name; int points, bones, kind, beast,      // kind: 0 a body or weapon, 1 the Beast Titan, 2 a thing without bones: his spikes, the egg and its cord
     subs, n, shapes, paint[4], tn[4], sn[SHAPES]; const float *bind; const Vert *v; const uint16_t *t[4]; const char *shape[SHAPES]; const unsigned char *s[SHAPES]; } Piece;
static Piece parts[PARTS];
static uint32_t body[PARTS], tex[PAINTS * 2], mat[PAINTS];
static struct { uint32_t r, mesh, mats, draw; } was[MANY];     // draw: only for a thing without bones, there r is what holds the shape
static struct { uint32_t t; float size; } spike[SPIKES];
static int spike_n;
static int ready, was_on, made, stuck;
static double next, next_say;

static void *k_mesh, *k_v3, *k_v2, *k_v4, *k_bw, *k_m4, *k_int, *k_mat, *t_smr, *m_all, *m_new, *m_sv, *m_sn, *m_su, *m_stg, *m_sbw, *m_sbp, *m_sub, *m_tri, *m_shape, *m_count, *m_name, *m_get, *m_set, *m_bones, *m_gmats, *m_smats, *m_off, *m_bounds, *m_fget, *m_fset, *m_kids, *m_comp, *m_go, *m_parent, *m_child, *m_children, *m_scale, *t_war, *t_filter, *t_render, *f_spikes;

static int unpack(void)
{
    const unsigned char *p = boss_pak;
#define INT4() (p += 4, *(const int *)(p - 4))
    if (memcmp(p, "BOS2", 4)) return 0;
    p += 4;
    if (INT4() != PARTS) return 0;
    for (int i = 0; i < PARTS; i++) {
        Piece *o = &parts[i];
        o->name = (const char *)p; p += 24;
        o->points = INT4(); o->bones = INT4(); o->kind = INT4(); o->beast = o->kind == 1; o->subs = INT4(); o->n = INT4(); o->shapes = INT4();
        for (int k = 0; k < 4; k++) o->paint[k] = INT4();
        if (o->subs > 4 || o->shapes > SHAPES) return 0;
        if (!o->beast) { o->bind = (const float *)p; p += o->bones * 48; }
        o->v = (const Vert *)p; p += o->n * sizeof(Vert);
        for (int k = 0; k < o->subs; k++) { o->tn[k] = INT4(); o->t[k] = (const uint16_t *)p; p += (o->tn[k] + o->tn[k] % 2) * 2; }
        for (int k = 0; k < o->shapes; k++) { o->shape[k] = (const char *)p; p += 16; o->sn[k] = INT4(); o->s[k] = p; p += o->sn[k] * 16; }
    }
    return 1;
}

void looks_init(void)
{
    void *smr = il2_class("UnityEngine", "SkinnedMeshRenderer"), *re = il2_class("UnityEngine", "Renderer"), *me = k_mesh = il2_class("UnityEngine", "Mesh"), *ob = il2_class("UnityEngine", "Object");
    k_v3 = il2_class("UnityEngine", "Vector3"); k_v2 = il2_class("UnityEngine", "Vector2"); k_v4 = il2_class("UnityEngine", "Vector4"); k_bw = il2_class("UnityEngine", "BoneWeight"); k_m4 = il2_class("UnityEngine", "Matrix4x4");
    k_int = il2_class("System", "Int32"); k_mat = il2_class("UnityEngine", "Material");
    m_new = il2_method(me, ".ctor", 0, 0); m_sv = il2_method(me, "set_vertices", 1, 0); m_sn = il2_method(me, "set_normals", 1, 0); m_su = il2_method(me, "set_uv", 1, 0); m_stg = il2_method(me, "set_tangents", 1, 0);
    m_sbw = il2_method(me, "set_boneWeights", 1, 0); m_sbp = il2_method(me, "set_bindposes", 1, 0); m_sub = il2_method(me, "set_subMeshCount", 1, 0); m_tri = il2_method(me, "SetTriangles", 2, "Int32[],Int32");
    m_shape = il2_method(me, "AddBlendShapeFrame", 5, 0); m_bounds = il2_method(me, "set_bounds", 1, 0); m_count = il2_method(me, "get_vertexCount", 0, 0); m_name = il2_method(ob, "get_name", 0, 0);
    m_get = il2_method(smr, "get_sharedMesh", 0, 0); m_set = il2_method(smr, "set_sharedMesh", 1, 0); m_bones = il2_method(smr, "get_bones", 0, 0); m_off = il2_method(smr, "set_updateWhenOffscreen", 1, 0);
    m_gmats = il2_method(re, "get_sharedMaterials", 0, 0); m_smats = il2_method(re, "set_sharedMaterials", 1, 0);
    void *mf = il2_class("UnityEngine", "MeshFilter"), *mr = il2_class("UnityEngine", "MeshRenderer"), *go = il2_class("UnityEngine", "GameObject"), *war = il2_class("Prefabs.WarhammerTitan.Scripts", "WarhammerController"), *tr = il2_class("UnityEngine", "Transform");
    m_fget = il2_method(mf, "get_sharedMesh", 0, 0); m_fset = il2_method(mf, "set_sharedMesh", 1, 0); m_kids = il2_method(go, "GetComponentsInChildren", 2, "Type"); m_comp = il2_method(go, "GetComponent", 1, "Type");
    m_go = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0); m_parent = il2_method(tr, "get_parent", 0, 0); m_child = il2_method(tr, "GetChild", 1, 0); m_children = il2_method(tr, "get_childCount", 0, 0); m_scale = il2_method(tr, "get_localScale", 0, 0);
    t_filter = mf ? il2_held(il2_hold(il2_type(mf))) : 0; t_render = mr ? il2_held(il2_hold(il2_type(mr))) : 0; t_war = war ? il2_held(il2_hold(il2_type(war))) : 0; f_spikes = il2_field(war, "_damageSpikes");
    m_all = il2_method(ob, "FindObjectsOfType", 1, "Type");
    t_smr = smr ? il2_held(il2_hold(il2_type(smr))) : 0;
    ahead_file(boss_pak, boss_pak_end - boss_pak);
    ahead_file(bosstex_bin, bosstex_bin_end - bosstex_bin);
    ready = unpack() && k_mesh && k_v3 && k_v2 && k_v4 && k_bw && k_m4 && k_int && k_mat && m_new && m_sv && m_sn && m_su && m_stg && m_sbw && m_sbp && m_sub && m_tri && m_shape && m_count && m_name && m_get && m_set && m_bones && m_gmats && m_smats && m_all && t_smr;
    if (!ready) say("better bosses: something is missing in this version of the game, they stay as they are");
}

// ---- the switches: 0 and 1 are saved the other way round for the host's one, because it is on from the start ----

static int host(void) { return !in_room || am_host; }
int looks_all(void)
{
    if (host()) return !pr_get("set_plain_bosses");
    void *v = room_prop("dgLooks");
    return il2_is(v, "Int32") && UNBOX(v, int32_t) == 1;
}
int looks_mine(void) { return pr_get("set_looks_me") == 1; }
int looks_on(void) { return ready && (looks_all() || looks_mine()); }
void looks_switch_all(void)
{
    if (!host()) { note("Only the host can switch this for everyone. You can use \"Only for me\""); return; }
    int on = !looks_all();
    pr_put("set_plain_bosses", !on);
    if (in_room) room_put("dgLooks", net_int(on), 0, 0);
    next = 0;
    note(on ? "Better bosses: ON for everyone with the mod" : looks_mine() ? "Better bosses: only for you now" : "Better bosses: off");
}
void looks_switch_mine(void)
{
    int on = !looks_mine();
    pr_put("set_looks_me", on);
    next = 0;
    note(on ? "Better bosses: ON for you" : looks_all() ? "The host has them on, so you still see them" : "Better bosses: off");
}
const char *looks_status(void) { return !ready ? "not in this version of the game" : !looks_on() ? "You see the game's own bosses." : looks_all() ? "On for everyone with the mod." : "On, only for you."; }

// ---- bodies ----

static void *fill(void *mesh, void *method, void *klass, const void *data, int n, int size)
{
    void *arr = il2_array(klass, n), *a[] = { arr };
    if (!arr) return 0;
    memcpy(il2_items(arr), data, (size_t)n * size);
    il2_call(method, mesh, a);
    return arr;
}
/// bone: which bone of the renderer each bone of the file is, or 0 when they are the same
static void *make(const Piece *o, const int *bone, int bones, const float *bind)
{
    void *m = il2_new(k_mesh);
    if (!m) return 0;
    uint32_t h = il2_hold(m);
    il2_call(m_new, m, 0);
    int n = o->n;
    float *f = malloc((size_t)n * 16);
    struct { float w[4]; int b[4]; } *bw = malloc((size_t)n * 32);
    if (!f || !bw) { free(f); free(bw); il2_drop(h); return 0; }
#define COLUMN(count, field) for (int i = 0; i < n; i++) memcpy(f + i * count, o->v[i].field, count * 4)
    COLUMN(3, v); fill(m, m_sv, k_v3, f, n, 12);
    COLUMN(3, n); fill(m, m_sn, k_v3, f, n, 12);
    COLUMN(2, uv); fill(m, m_su, k_v2, f, n, 8);
    COLUMN(4, t); fill(m, m_stg, k_v4, f, n, 16);
    if (bones) {
        for (int i = 0; i < n; i++) for (int k = 0; k < 4; k++) {
            int b = o->v[i].b[k], to = 0;
            if (!bone) to = b; else if (o->v[i].w[k]) for (int j = 0; j < bones; j++) if (bone[j] == b) { to = j; break; }
            bw[i].w[k] = o->v[i].w[k] / 255.f; bw[i].b[k] = o->v[i].w[k] ? to : 0;
        }
        fill(m, m_sbw, k_bw, bw, n, 32);
        void *arr = il2_array(k_m4, bones), *a[] = { arr };
        if (arr) {
            float *x = (float *)il2_items(arr);              // column after column
            for (int i = 0; i < bones; i++, x += 16) for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) x[c * 4 + r] = r == 3 ? c == 3 : bind[(bone ? bone[i] : i) * 12 + r * 4 + c];
            il2_call(m_sbp, m, a);
        }
    }
    free(f); free(bw);
    int subs = o->subs;
    void *a[] = { &subs };
    il2_call(m_sub, m, a);
    for (int k = 0; k < subs; k++) {
        void *arr = il2_array(k_int, o->tn[k]), *b[] = { arr, &k };
        if (!arr) continue;
        int *t = (int *)il2_items(arr);
        for (int i = 0; i < o->tn[k]; i++) t[i] = o->t[k][i];
        il2_call(m_tri, m, b);
    }
    if (bone && m_bounds) { float box[6] = { 0, 0, 0, 17, 17, 17 }; void *b[] = { box }; il2_call(m_bounds, m, b); }      // the Beast Titan: around his hips, however he moves
    for (int k = 0; k < o->shapes; k++) {
        void *arr = il2_array(k_v3, n);
        if (!arr) continue;
        float *d = (float *)il2_items(arr), full = 100;
        memset(d, 0, (size_t)n * 12);
        for (int i = 0; i < o->sn[k]; i++) memcpy(d + 3 * *(const int *)(o->s[k] + i * 16), o->s[k] + i * 16 + 4, 12);
        void *c[] = { il2_str(o->shape[k]), &full, arr, 0, 0 };
        il2_call(m_shape, m, c);
    }
    m = il2_held(h);
    il2_drop(h);
    return il2_alive(m) ? m : 0;
}
void *looks_beast(int part, const int *bone, int bones, const void *binds, int *paint, int *paints)
{
    if (!ready || part < 0 || part > 4) return 0;
    const Piece *o = &parts[BEAST_FIRST + part];
    *paints = o->subs;
    for (int k = 0; k < o->subs; k++) paint[k] = o->paint[k] - 6;
    return make(o, bone, bones, binds);
}

// ---- pictures ----

/// One at a time, so the game never stops for them. 0 = not yet.
static void *paint_pic(int k)
{
    void *t = il2_held(tex[k]);
    if (il2_alive(t)) return t;
    if (made) return 0;
    made = 1;
    const unsigned char *p = bosstex_bin;
    for (int i = 0; i < k; i++) p += 16 + ((const int *)p)[3];
    const int *h = (const int *)p;
    int w = h[0], hi = h[1], bytes = h[3], most = quality() == 0 ? 512 : quality() < 3 ? 1024 : 4096;
    p += 16;
    while (w > most || hi > most) { bytes -= w * hi / 2; p += w * hi / 2; w /= 2; hi /= 2; }      // the lower graphics levels start with a smaller copy
    if (!(t = texture_small(p, bytes, w, hi, h[2]))) return 0;
    texture_slant(t, 4);
    il2_drop(tex[k]);
    tex[k] = il2_hold(t);
    return t;
}
void *looks_paint(int i, void *like)
{
    static void *m_float, *m_key, *m_tex;
    static const float shine[PAINTS] = { .32f, .32f, .32f, .42f, .42f, .55f, .3f, .3f, .3f, .3f, .62f, .75f };
    void *m = il2_held(mat[i]), *t, *b = 0;
    if (il2_alive(m)) return m;
    int bumps = quality() > 0;
    if (!(t = paint_pic(i)) || (bumps && !(b = paint_pic(PAINTS + i)))) return 0;
    if (!(m = shader_material("Standard")) && !(m = il2_alive(like) ? material_like(like) : 0)) return 0;
    if (!m_float) { m_float = il2_method(k_mat, "SetFloat", 2, "String,Single"); m_key = il2_method(k_mat, "EnableKeyword", 1, 0); m_tex = il2_method(k_mat, "SetTexture", 2, "String,Texture"); }
    material_picture(m, t, 0, 1);
    float s = shine[i];
    void *a[] = { il2_str("_Glossiness"), &s }, *c[] = { il2_str("_BumpMap"), b }, *d[] = { il2_str("_NORMALMAP") };
    if (m_float) il2_call(m_float, m, a);
    if (b && m_tex && m_key) { il2_call(m_tex, m, c); il2_call(m_key, m, d); }
    il2_drop(mat[i]);
    mat[i] = il2_hold(m);
    return m;
}

// ---- the game's own bosses ----

static void put(void *r, void *mesh, void *mats)
{
    void *a[] = { mesh }, *b[] = { mats };
    il2_call(m_set, r, a);
    il2_call(m_smats, r, b);
}
static void forget(int i) { il2_drop(was[i].r); il2_drop(was[i].mesh); il2_drop(was[i].mats); il2_drop(was[i].draw); was[i].r = was[i].mesh = was[i].mats = was[i].draw = 0; }
static void back(void)
{
    for (int i = 0; i < MANY; i++) {
        if (!was[i].r) continue;
        void *r = il2_held(was[i].r), *m = il2_held(was[i].mesh), *l = il2_held(was[i].mats);
        void *d = il2_held(was[i].draw), *a[] = { m }, *b[] = { l };
        if (was[i].draw) { if (il2_alive(r) && il2_alive(m)) il2_call(m_fset, r, a); if (il2_alive(d) && l) il2_call(m_smats, d, b); }
        else if (il2_alive(r) && il2_alive(m) && l) put(r, m, l);
        forget(i);
    }
}
/// 0 = a picture is still missing
static int better(void *r)
{
    void *old = il2_call(m_get, r, 0), *c = il2_alive(old) ? il2_call(m_count, old, 0) : 0, *name;
    int n = c ? UNBOX(c, int32_t) : 0, i, slot = -1;
    for (i = 0; i < PARTS; i++) if (!parts[i].kind && parts[i].points == n) break;
    if (i == PARTS || !(name = il2_call(m_name, old, 0)) || !il2_text_is(name, parts[i].name)) return 1;
    const Piece *o = &parts[i];
    if (o->bones && il2_count(il2_call(m_bones, r, 0)) != o->bones) return 1;
    for (int k = 0; k < MANY; k++) if (!was[k].r) { slot = k; break; }
    void *mats = il2_call(m_gmats, r, 0);
    if (slot < 0 || !mats) return 1;
    was[slot].mats = il2_hold(mats); was[slot].mesh = il2_hold(old);
    void *like = il2_count(mats) ? il2_items(mats)[0] : 0, *m, *p = looks_paint(o->paint[0], like);
    int ok = p != 0, fine = 1;
    if (ok && !il2_alive(m = il2_held(body[i]))) { il2_drop(body[i]); m = make(o, 0, o->bones, o->bind); body[i] = m ? il2_hold(m) : 0; fine = m != 0; }
    void *l = ok && fine ? il2_array(k_mat, 1) : 0;
    if (!l) { il2_drop(was[slot].mats); il2_drop(was[slot].mesh); was[slot].mats = was[slot].mesh = 0; return ok; }
    il2_items(l)[0] = il2_held(mat[o->paint[0]]);
    was[slot].r = il2_hold(r);
    put(r, il2_held(body[i]), l);
    unsigned char yes = 1;
    void *a[] = { &yes };
    if (m_off) il2_call(m_off, r, a);                        // its size is measured from how he stands
    return 1;
}

/// The Warhammer Titan's spikes, his egg and its cord, also those that are not to be seen right now, so they are ready when he needs them. 0 = a picture is still missing.
static int things(void *go)
{
    unsigned char yes = 1;
    void *a[] = { t_filter, &yes }, *l = il2_call(m_kids, go, a);
    uint32_t keep = l ? il2_hold(l) : 0;
    int all = 1;
    for (int i = 0; i < il2_count(l) && all; i++) {
        void *f = il2_items(l)[i], *old = il2_alive(f) ? il2_call(m_fget, f, 0) : 0, *c = il2_alive(old) ? il2_call(m_count, old, 0) : 0, *name, *mats, *m;
        int n = c ? UNBOX(c, int32_t) : 0, k, slot = -1;
        for (k = 0; k < PARTS; k++) if (parts[k].kind == 2 && parts[k].points == n) break;
        if (k == PARTS || !(name = il2_call(m_name, old, 0)) || !il2_text_is(name, parts[k].name)) continue;
        const Piece *o = &parts[k];
        void *g = il2_call(m_go, f, 0), *b[] = { t_render }, *draw = g ? il2_call(m_comp, g, b) : 0;
        for (int j = 0; j < MANY; j++) if (!was[j].r) { slot = j; break; }
        if (slot < 0 || !il2_alive(draw) || !(mats = il2_call(m_gmats, draw, 0))) continue;
        uint32_t hm = il2_hold(mats), ho = il2_hold(old);
        for (int j = 0; j < o->subs && all; j++) all = looks_paint(o->paint[j], il2_count(mats) ? il2_items(mats)[0] : 0) != 0;
        if (all && !il2_alive(il2_held(body[k]))) { il2_drop(body[k]); m = make(o, 0, 0, 0); body[k] = m ? il2_hold(m) : 0; }
        void *paint = all && body[k] ? il2_array(k_mat, o->subs) : 0;
        if (!paint) { il2_drop(hm); il2_drop(ho); continue; }
        for (int j = 0; j < o->subs; j++) il2_items(paint)[j] = il2_held(mat[o->paint[j]]);
        was[slot].r = il2_hold(f); was[slot].mesh = ho; was[slot].mats = hm; was[slot].draw = il2_hold(draw);
        void *x[] = { il2_held(body[k]) }, *y[] = { paint };
        il2_call(m_smats, draw, y);
        il2_call(m_fset, f, x);
    }
    il2_drop(keep);
    return all;
}
static void find_spikes(void *w)
{
    void *all = il2_ref(w, f_spikes), *c = il2_alive(all) && m_children && m_child ? il2_call(m_children, all, 0) : 0;
    for (int i = 0, n = c ? UNBOX(c, int32_t) : 0; i < n && i < 15; i++) {
        void *a[] = { &i }, *t = il2_call(m_child, all, a);
        int had = 0;
        for (int k = 0; k < spike_n && !had; k++) had = il2_held(spike[k].t) == t;
        if (!had && il2_alive(t) && spike_n < SPIKES) { spike[spike_n].t = il2_hold(t); spike[spike_n++].size = 0; }
    }
}
static int warhammers(void)
{
    if (!t_war || !t_filter || !t_render || !m_kids || !m_comp || !m_fget || !m_fset || !m_go || !m_parent) return 1;
    void *a[] = { t_war }, *l = il2_call(m_all, 0, a);
    uint32_t keep = l ? il2_hold(l) : 0;
    int all = 1;
    for (int i = 0; i < il2_count(l) && all; i++) {
        void *w = il2_items(l)[i];
        if (!il2_alive(w)) continue;
        if (f_spikes) find_spikes(w);
        void *t = game_transform(w), *up;
        while ((up = il2_call(m_parent, t, 0)) && il2_alive(up)) t = up;
        void *g = il2_call(m_go, t, 0);
        if (il2_alive(g)) all = things(g);
    }
    il2_drop(keep);
    return all;
}
/// Dust where they come out of the ground, splinters when the cocoon breaks.
static void bursts(void)
{
    for (int i = 0; i < spike_n; i++) {
        void *t = il2_held(spike[i].t), *s = il2_alive(t) && m_scale ? il2_call(m_scale, t, 0) : 0;
        if (!s) { il2_drop(spike[i].t); spike[i--] = spike[--spike_n]; continue; }
        float size = UNBOX(s, V3).y, was_ = spike[i].size;
        spike[i].size = size;
        if (size > 1.2f && was_ <= 1.2f) air_dust(vup(game_pos(t), 2.5f), 5);
        else if (size < was_ - .05f && was_ > 8 && size <= 8) for (int k = 0; k < 2; k++) beast_bit(M_ICESHARD, vup(game_pos(t), 4 + (rand() % 100) * .1f), (V3){ rand() % 18 - 9.f, 3 + rand() % 8, rand() % 18 - 9.f }, 1.4f, .5f + (rand() % 80) * .01f, .05f, 1);
    }
}

void looks_again(void)                                       // other graphics: new pictures
{
    if (!ready) return;
    back();
    for (int i = 0; i < PAINTS; i++) { void *m = il2_held(mat[i]); if (il2_alive(m)) game_destroy(m); il2_drop(mat[i]); mat[i] = 0; }
    for (int i = 0; i < PAINTS * 2; i++) { void *t = il2_held(tex[i]); if (il2_alive(t)) game_destroy(t); il2_drop(tex[i]); tex[i] = 0; }
    next = 0;
}

void looks_tick(void)
{
    made = 0;
    double t = now_s();
    static double next_burst;
    if (spike_n && was_on && t > next_burst) { next_burst = t + .05; bursts(); }
    if (!ready || t < next) return;
    next = t + .7;
    if (in_room && am_host && t > next_say) {
        void *v = room_prop("dgLooks");
        int on = looks_all();
        if (!il2_is(v, "Int32") || UNBOX(v, int32_t) != on) { room_put("dgLooks", net_int(on), 0, 0); next_say = t + 3; }
    }
    if (!looks_on()) { if (was_on) { back(); was_on = 0; } return; }
    was_on = 1;
    for (int i = 0; i < MANY; i++) if (was[i].r && !il2_alive(il2_held(was[i].r))) forget(i);
    if (!warhammers()) { if (++stuck < 60) next = t + .05; return; }
    void *a[] = { t_smr }, *all = il2_call(m_all, 0, a);
    uint32_t keep = all ? il2_hold(all) : 0;
    int waits = 0;
    for (int i = 0; i < il2_count(all) && !waits; i++) if (il2_alive(il2_items(all)[i])) waits = !better(il2_items(all)[i]);
    il2_drop(keep);
    if (!waits) stuck = 0; else if (++stuck < 60) next = t + .05;      // the next picture in the next moment
}
