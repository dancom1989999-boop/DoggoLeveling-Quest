#include "models.h"
#include "game.h"
#include "quality.h"
#include "vec.h"
#include <stdio.h>
#include <string.h>

#include "models.inc"

// The two data files, put in as they are.
#ifndef SRC
#define SRC "."
#endif
#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.balign 4\n.previous\n"); extern const unsigned char name[]
DATA(frost_bin, "frost.bin");
DATA(pictures_bin, "pictures.bin");

#define MODELS ((int)(sizeof models / sizeof *models))
static const char all_groups[] = "blrt12huvfg34ABCDEFGNKe5678xs";      // a part whose letter is not in here is never made: that is how the lumberjack lost his axe (x) and his saw (s)
#define GROUPS 29

static void *k_mesh, *k_tex, *k_mat, *k_v3, *k_v2, *k_int, *m_mesh, *m_verts, *m_norms, *m_uv, *m_tris, *m_bounds, *m_keep;
static void *m_tex, *m_raw, *m_apply, *m_apply2, *m_wrap, *m_mat, *m_settex, *m_setscale, *m_setoff, *m_setcol, *m_has, *t_cos, *f_mats, *m_find;
static void *t_filter, *t_renderer, *m_setmesh, *m_setmat, *m_goactive, *m_gotr, *m_parent, *m_lpos, *m_lrot, *m_point, *m_ray;
static uint32_t meshes[MODELS][GROUPS], paints[MODELS], pics[PICTURES], h_cos, h_flesh[GROUPS], h_fleshmat;
int models_ok;

void models_init(void)
{
    void *go = il2_class("UnityEngine", "GameObject"), *tr = il2_class("UnityEngine", "Transform"), *obj = il2_class("UnityEngine", "Object"), *rend = il2_class("UnityEngine", "Renderer");
    void *filter = il2_class("UnityEngine", "MeshFilter"), *cos = il2_class("", "Cosmetics");
    k_mesh = il2_class("UnityEngine", "Mesh"); k_tex = il2_class("UnityEngine", "Texture2D"); k_mat = il2_class("UnityEngine", "Material");
    k_v3 = il2_class("UnityEngine", "Vector3"); k_v2 = il2_class("UnityEngine", "Vector2"); k_int = il2_class("System", "Int32");
    m_mesh = il2_method(k_mesh, ".ctor", 0, 0);
    m_verts = il2_method(k_mesh, "set_vertices", 1, 0);
    m_norms = il2_method(k_mesh, "set_normals", 1, 0);
    m_uv = il2_method(k_mesh, "set_uv", 1, 0);
    m_tris = il2_method(k_mesh, "set_triangles", 1, 0);
    m_bounds = il2_method(k_mesh, "RecalculateBounds", 0, 0);
    m_keep = il2_method(obj, "set_hideFlags", 1, 0);
    m_tex = il2_method(k_tex, ".ctor", 4, "Int32,Int32,TextureFormat,Boolean");
    m_raw = il2_method(k_tex, "LoadRawTextureData", 2, "IntPtr");
    m_apply = il2_method(k_tex, "Apply", 0, 0);
    m_apply2 = il2_method(k_tex, "Apply", 2, 0);
    m_wrap = il2_method(k_tex, "set_wrapMode", 1, 0);
    m_mat = il2_method(k_mat, ".ctor", 1, "Material");
    m_settex = il2_method(k_mat, "SetTexture", 2, "String,Texture");
    m_setscale = il2_method(k_mat, "SetTextureScale", 2, "String");
    m_setoff = il2_method(k_mat, "SetTextureOffset", 2, "String");
    m_setcol = il2_method(k_mat, "SetColor", 2, "String");
    m_has = il2_method(k_mat, "HasProperty", 1, "String");
    t_cos = il2_held(il2_hold(il2_type(cos)));
    f_mats = il2_field(cos, "handleMat");
    m_find = il2_method(obj, "FindObjectsOfType", 1, "Type");
    t_filter = il2_held(il2_hold(il2_type(filter)));
    t_renderer = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    m_setmesh = il2_method(filter, "set_sharedMesh", 1, 0);
    m_setmat = il2_method(rend, "set_sharedMaterial", 1, 0);
    m_goactive = il2_method(go, "SetActive", 1, "Boolean");
    m_gotr = il2_method(go, "get_transform", 0, 0);
    m_parent = il2_method(tr, "SetParent", 2, "Transform");
    m_lpos = il2_method(tr, "set_localPosition", 1, 0);
    m_lrot = il2_method(tr, "set_localRotation", 1, 0);
    m_point = il2_method(tr, "TransformPoint", 1, "Vector3");
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32");
    models_ok = m_mesh && m_verts && m_norms && m_uv && m_tris && m_tex && m_raw && m_apply && m_mat && m_settex && f_mats && m_setmesh && m_setmat && m_lpos && m_lrot && m_point;
    if (!models_ok) say("3D models can't be made: something of the game is missing, see above");
}

void *cosmetics(void)
{
    void *c = il2_held(h_cos);
    if (il2_alive(c)) return c;
    il2_drop(h_cos);
    h_cos = 0;
    void *a[] = { t_cos }, *arr = t_cos ? il2_call(m_find, 0, a) : 0;
    if (!il2_count(arr)) return 0;
    c = il2_items(arr)[0];
    h_cos = il2_hold(c);
    return c;
}

static void keep(void *o) { int f = 61; void *a[] = { &f }; if (m_keep && o) il2_call(m_keep, o, a); }     // HideAndDontSave

// ---- pictures ----

void *texture_raw(const unsigned char *rgba, int w, int h, int repeat)
{
    void *t = il2_new(k_tex);
    int format = 4, bytes = w * h * 4, clamp = !repeat;      // RGBA32
    unsigned char no = 0;
    void *a[] = { &w, &h, &format, &no }, *b[] = { &rgba, &bytes }, *c[] = { &clamp };
    if (!t) return 0;
    il2_call(m_tex, t, a);
    if (!il2_alive(t)) return 0;
    if (m_wrap) il2_call(m_wrap, t, c);
    il2_call(m_raw, t, b);
    il2_call(m_apply, t, 0);
    keep(t);
    return t;
}

/// A picture from bytes that are already packed the way the headset wants them (what the game's own files hold). No smaller copies.
void *texture_packed(const unsigned char *data, int bytes, int w, int h, int format)
{
    void *t = models_ok ? il2_new(k_tex) : 0;
    unsigned char no = 0;
    void *a[] = { &w, &h, &format, &no }, *b[] = { &data, &bytes };
    if (!t) return 0;
    il2_call(m_tex, t, a);
    if (!il2_alive(t)) return 0;
    il2_call(m_raw, t, b);
    il2_call(m_apply, t, 0);
    keep(t);
    return t;
}

/// The same with all the smaller copies behind it, so it does not flicker from far away.
void *texture_small(const unsigned char *data, int bytes, int w, int h, int format)
{
    void *t = models_ok ? il2_new(k_tex) : 0;
    unsigned char yes = 1;
    void *a[] = { &w, &h, &format, &yes }, *b[] = { &data, &bytes };
    if (!t) return 0;
    il2_call(m_tex, t, a);
    if (!il2_alive(t)) return 0;
    il2_call(m_raw, t, b);
    if (m_apply2) { unsigned char no = 0; void *c[] = { &no, &yes }; il2_call(m_apply2, t, c); } else il2_call(m_apply, t, 0);       // not made again from the first one, and only the headset's own memory keeps it
    keep(t);
    return t;
}

/// The same with only so many smaller copies as are there: levels = 1 is the full size alone.
void *texture_levels(const unsigned char *data, int bytes, int w, int h, int format, int levels)
{
    static void *make;
    if (!make) make = il2_method(k_tex, ".ctor", 6, "Int32,Int32,TextureFormat,Int32,Boolean,IntPtr");
    void *t = models_ok && make ? il2_new(k_tex) : 0, *none = 0;
    unsigned char no = 0, yes = 1;
    void *a[] = { &w, &h, &format, &levels, &no, &none }, *b[] = { &data, &bytes }, *c[] = { &no, &yes };
    if (!t) return 0;
    il2_call(make, t, a);
    if (!il2_alive(t)) return 0;
    il2_call(m_raw, t, b);
    if (m_apply2) il2_call(m_apply2, t, c); else il2_call(m_apply, t, 0);
    keep(t);
    return t;
}

void *picture(int id)
{
    if (id < 0 || id >= PICTURES) return 0;
    void *t = il2_held(pics[id]);
    if (il2_alive(t)) return t;
    il2_drop(pics[id]);
    pics[id] = 0;
    const unsigned char *p = pictures_bin;
    int head[3];
    for (int i = 0;; i++) { memcpy(head, p, 12); if (i == id) break; p += 12 + 768 + head[0] * head[1]; }
    int n = head[0] * head[1];
    unsigned char *px = malloc(n * 4);
    if (!px) return 0;
    for (int i = 0; i < n; i++) {
        int k = p[12 + 768 + i];
        if (head[2] == 2) { px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = 255; px[i * 4 + 3] = k; }
        else { memcpy(px + i * 4, p + 12 + k * 3, 3); px[i * 4 + 3] = 255; }
    }
    t = texture_raw(px, head[0], head[1], 0);
    free(px);
    pics[id] = il2_hold(t);
    return t;
}

void *material_like(void *from)
{
    void *m = il2_alive(from) ? il2_new(k_mat) : 0, *a[] = { from };
    if (!m) return 0;
    il2_call(m_mat, m, a);
    keep(m);
    return il2_alive(m) ? m : 0;
}

static int has(void *mat, const char *what)
{
    void *a[] = { il2_str(what) }, *r = il2_call(m_has, mat, a);
    return r && UNBOX(r, unsigned char);
}

static void one_picture(void *mat, const char *where, void *tex, float repeat)
{
    struct { float x, y; } off = { 0, 0 }, scale = { repeat, repeat };
    void *a[] = { il2_str(where), tex };
    il2_call(m_settex, mat, a);
    void *b[] = { il2_str(where), &off };
    if (m_setoff) il2_call(m_setoff, mat, b);
    void *c[] = { il2_str(where), &scale };
    if (m_setscale) il2_call(m_setscale, mat, c);
}

void material_picture(void *mat, void *tex, void *glow, float repeat)
{
    struct { float r, g, b, a; } white = { 1, 1, 1, 1 };
    if (tex) one_picture(mat, "_MainTex", tex, repeat);
    void *a[] = { il2_str("_Color"), &white };
    if (m_setcol && has(mat, "_Color")) il2_call(m_setcol, mat, a);
    if (glow && has(mat, "_Illum")) one_picture(mat, "_Illum", glow, 1);
}

/// A new material of one of the game's own shaders, 0 if this build does not have it.
void *shader_material(const char *shader)
{
    static void *m_find_shader, *m_with;
    if (!m_find_shader) { m_find_shader = il2_method(il2_class("UnityEngine", "Shader"), "Find", 1, "String"); m_with = il2_method(k_mat, ".ctor", 1, "Shader"); }
    void *a[] = { il2_str(shader) }, *s = m_find_shader && m_with ? il2_call(m_find_shader, 0, a) : 0, *m = il2_alive(s) ? il2_new(k_mat) : 0, *b[] = { s };
    if (!m) return 0;
    il2_call(m_with, m, b);
    keep(m);
    return il2_alive(m) ? m : 0;
}
void material_tint(void *mat, float r, float g, float b, float alpha) { float c[4] = { r, g, b, alpha }; void *a[] = { il2_str("_Color"), c }; if (m_setcol && il2_alive(mat) && has(mat, "_Color")) il2_call(m_setcol, mat, a); }
int  material_colour(void *mat, float *c) { static void *m; if (!m) m = il2_method(k_mat, "get_color", 0, 0); void *v = m && il2_alive(mat) && has(mat, "_Color") ? il2_call(m, mat, 0) : 0; if (v) memcpy(c, &UNBOX(v, Q4), 16); return v != 0; }
/// A colour (red, green, blue, how solid) for every corner of a shape.
void mesh_colours(void *mesh, const float *rgba, int n)
{
    void *k_c = il2_class("UnityEngine", "Color"), *m = il2_method(il2_class("UnityEngine", "Mesh"), "set_colors", 1, 0), *all = k_c ? il2_array(k_c, n) : 0;
    if (!all || !m || !il2_alive(mesh)) return;
    memcpy(il2_items(all), rgba, n * 16);
    void *a[] = { all };
    il2_call(m, mesh, a);
}
/// How sharp a picture stays when you look along it: 1 .. 16.
void texture_slant(void *t, int n) { static void *m; if (!m) m = il2_method(il2_class("UnityEngine", "Texture"), "set_anisoLevel", 1, 0); void *a[] = { &n }; if (m && il2_alive(t)) il2_call(m, t, a); }
/// When it is drawn: 2000 normal things, 3000 glass, more = later.
void material_queue(void *mat, int q) { static void *m; if (!m) m = il2_method(k_mat, "set_renderQueue", 1, 0); void *a[] = { &q }; if (m && il2_alive(mat)) il2_call(m, mat, a); }
/// Only the picture: how it repeats and its colour stay.
void material_picture_only(void *mat, void *tex) { void *a[] = { il2_str("_MainTex"), tex }; if (il2_alive(mat) && il2_alive(tex)) il2_call(m_settex, mat, a); }

static void *plain(void)
{
    void *mats = il2_ref(cosmetics(), f_mats);
    return il2_count(mats) > 1 && il2_alive(il2_items(mats)[1]) ? il2_items(mats)[1] : 0;
}

void *paint_of(int id)
{
    void *m = il2_held(paints[id]), *base;
    if (il2_alive(m)) return m;
    if (!models_ok || !(base = plain())) return 0;
    il2_drop(paints[id]);
    paints[id] = 0;
    const Model *p = &models[id];
    if (!(m = material_like(base))) return 0;
    if (p->skin >= 0) material_picture(m, picture(p->skin), picture(p->skin + 1), 1);
    else {                                                   // a stripe for each colour, a bit darker at the bottom
        int w = p->colour_count * 8;
        static unsigned char px[16 * 64 * 8 * 4];
        if (w > 512) return 0;
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < w; x++) {
                uint32_t c = p->colours[x / 8];
                float k = .72f + .28f * y / 15;
                unsigned char *o = &px[(y * w + x) * 4];
                o[0] = (c >> 16 & 255) * k; o[1] = (c >> 8 & 255) * k; o[2] = (c & 255) * k; o[3] = 255;
            }
        void *t = texture_raw(px, w, 16, 0);
        if (!t) return 0;
        material_picture(m, t, 0, 1);
    }
    paints[id] = il2_hold(m);
    return m;
}

// ---- shapes ----

typedef struct { float x, y; } V2;
static struct { V3 *v, *n; V2 *uv; int *t; int vn, tn, vmax, tmax; } mk;

/// Triangles without any surface go away: the tips of cones, the ends of balls. Nobody sees them, but the headset would work on them.
static int full_triangles(const V3 *v, int *t, int tn)
{
    int n = 0;
    for (int i = 0; i + 2 < tn; i += 3) {
        V3 a = vsub(v[t[i + 1]], v[t[i]]), b = vsub(v[t[i + 2]], v[t[i]]), c = vsub(b, a), x = vcross(a, b);
        float l = fmaxf(vdot(a, a), fmaxf(vdot(b, b), vdot(c, c)));
        if (vdot(x, x) <= l * l * 1e-10f) continue;
        t[n] = t[i]; t[n + 1] = t[i + 1]; t[n + 2] = t[i + 2];
        n += 3;
    }
    return n;
}

static void *build_mesh(void)
{
    mk.tn = full_triangles(mk.v, mk.t, mk.tn);
    if (!mk.vn || !mk.tn) return 0;
    void *m = il2_new(k_mesh), *v = il2_array(k_v3, mk.vn), *n = il2_array(k_v3, mk.vn), *uv = il2_array(k_v2, mk.vn), *t = il2_array(k_int, mk.tn);
    if (!m || !v || !n || !uv || !t) return 0;
    memcpy(il2_items(v), mk.v, mk.vn * sizeof(V3));
    memcpy(il2_items(n), mk.n, mk.vn * sizeof(V3));
    memcpy(il2_items(uv), mk.uv, mk.vn * sizeof(V2));
    memcpy(il2_items(t), mk.t, mk.tn * sizeof(int));
    il2_call(m_mesh, m, 0);
    if (!il2_alive(m)) return 0;
    void *a1[] = { v }, *a2[] = { n }, *a3[] = { uv }, *a4[] = { t };
    il2_call(m_verts, m, a1);
    if (n) il2_call(m_norms, m, a2);
    il2_call(m_uv, m, a3);
    il2_call(m_tris, m, a4);
    if (m_bounds) il2_call(m_bounds, m, 0);
    keep(m);
    return m;
}

/// A shape from plain numbers, for the wall of Shiganshina. Nothing keeps it: whoever asks for it holds it.
/// Another picture of a material: "_BumpMap", "_EmissionMap" .. No picture is allowed too.
void material_map(void *mat, const char *name, void *tex) { void *a[] = { il2_str(name), tex }; if (il2_alive(mat)) il2_call(m_settex, mat, a); }

void *mesh_raw(const V3 *v, const V3 *n, const float *uv, int vn, const int *t, int tn)
{
    if (vn < 3 || tn < 3 || vn > 65000 || !models_ok) return 0;
    void *m = il2_new(k_mesh), *av = il2_array(k_v3, vn), *an = n ? il2_array(k_v3, vn) : 0, *auv = il2_array(k_v2, vn), *at = il2_array(k_int, tn);      // n = 0: no light falls on it, so nobody needs to know where it looks
    if (!m || !av || (n && !an) || !auv || !at) return 0;
    memcpy(il2_items(av), v, vn * sizeof(V3));
    if (n) memcpy(il2_items(an), n, vn * sizeof(V3));
    memcpy(il2_items(auv), uv, vn * 2 * sizeof(float));
    memcpy(il2_items(at), t, tn * sizeof(int));
    il2_call(m_mesh, m, 0);
    if (!il2_alive(m)) return 0;
    void *a1[] = { av }, *a2[] = { an }, *a3[] = { auv }, *a4[] = { at };
    il2_call(m_verts, m, a1);
    il2_call(m_norms, m, a2);
    il2_call(m_uv, m, a3);
    il2_call(m_tris, m, a4);
    if (m_bounds) il2_call(m_bounds, m, 0);
    return m;
}

void mesh_move(void *m, uint32_t *va, uint32_t *na, const V3 *v, const V3 *n, int vn)
{
    void *av = il2_held(*va), *an = il2_held(*na);
    if (!il2_alive(m)) return;
    if (!av || il2_count(av) != vn) { il2_drop(*va); av = il2_array(k_v3, vn); *va = av ? il2_hold(av) : 0; }
    if (!an || il2_count(an) != vn) { il2_drop(*na); an = il2_array(k_v3, vn); *na = an ? il2_hold(an) : 0; }
    if (!av || !an) return;
    memcpy(il2_items(av), v, vn * sizeof(V3));
    memcpy(il2_items(an), n, vn * sizeof(V3));
    void *a1[] = { av }, *a2[] = { an };
    il2_call(m_verts, m, a1);
    il2_call(m_norms, m, a2);
    if (m_bounds) il2_call(m_bounds, m, 0);
}

static int room(int v, int t)
{
    if (mk.vn + v > 65000) return 0;                         // more does not fit in one shape
    if (mk.vn + v > mk.vmax) { mk.vmax = (mk.vn + v) * 2; mk.v = realloc(mk.v, mk.vmax * sizeof(V3)); mk.n = realloc(mk.n, mk.vmax * sizeof(V3)); mk.uv = realloc(mk.uv, mk.vmax * sizeof(V2)); }
    if (mk.tn + t > mk.tmax) { mk.tmax = (mk.tn + t) * 2; mk.t = realloc(mk.t, mk.tmax * sizeof(int)); }
    return mk.v && mk.n && mk.uv && mk.t;
}

static const Part *now;
static V3 now_pivot;
static Q4 now_turn;
static float now_u, now_one;
static int now_strips, now_down;

static void corner(V3 at, V3 normal, float s, float t)
{
    const float *p = now->v;
    V3 q = qrot(now_turn, (V3){ at.x * p[3], at.y * p[4], at.z * p[5] });
    V3 n = qrot(now_turn, vunit((V3){ normal.x / p[3], normal.y / p[4], normal.z / p[5] }));
    mk.v[mk.vn] = vsub(vadd(q, (V3){ p[0], p[1], p[2] }), now_pivot);
    mk.n[mk.vn] = n;
    mk.uv[mk.vn++] = now_strips ? (V2){ (now->colour + .03f + .94f * s) * now_one, .02f + .96f * (now_down ? 1 - t : t) } : (V2){ now_u, .5f + .4f * n.y };
}

static void triangle(int a, int b, int c)                   // every side has to face out, also on the mirrored ones
{
    V3 n = vadd(vadd(mk.n[a], mk.n[b]), mk.n[c]);
    int in = vdot(vcross(vsub(mk.v[b], mk.v[a]), vsub(mk.v[c], mk.v[a])), n) < 0;
    mk.t[mk.tn++] = a; mk.t[mk.tn++] = in ? c : b; mk.t[mk.tn++] = in ? b : c;
}

static void part(char shape, int light, int coarse)
{
    int first = mk.vn;
    if (shape == 'b') {
        for (int axis = 0; axis < 3; axis++)
            for (int side = -1; side <= 1; side += 2) {
                int at = mk.vn;
                static const int k[4][2] = { { -1, -1 }, { -1, 1 }, { 1, 1 }, { 1, -1 } };
                for (int i = 0; i < 4; i++) {
                    float c[3], n[3] = { 0, 0, 0 };
                    n[axis] = c[axis] = side;
                    c[(axis + 1) % 3] = k[i][0];
                    c[(axis + 2) % 3] = k[i][1];
                    corner((V3){ c[0], c[1], c[2] }, (V3){ n[0], n[1], n[2] }, (axis == 0 ? c[2] : c[0]) * .5f + .5f, (axis == 1 ? c[2] : c[1]) * .5f + .5f);
                }
                triangle(at, at + 1, at + 2);
                triangle(at, at + 2, at + 3);
            }
        return;
    }
    if (shape == 'y') {                                      // a tube with flat ends, along its y
        int around = quality() < Q_GOOD || coarse ? 7 : quality() > Q_GOOD ? 16 : 10;
        for (int i = 0; i < 6; i++)
            for (int j = 0; j <= around; j++) {
                float a = PI * 2 * j / around, x = cosf(a), z = sinf(a), r = i == 0 || i == 5 ? 0 : 1, side = i == 2 || i == 3 ? 1 : 0;
                corner((V3){ r * x, i < 3 ? -1 : 1, r * z }, (V3){ side * x, i < 2 ? -1 : i > 3 ? 1 : 0, side * z }, j / (float)around, i < 3 ? 0 : 1);
            }
        for (int i = 0; i < 6; i += 2)
            for (int j = 0; j < around; j++) {
                int a = first + i * (around + 1) + j, b = a + around + 1;
                if (i > 0) triangle(a, b, a + 1);
                if (i < 4) triangle(a + 1, b, b + 1);
            }
        return;
    }
    int cone = shape == 'c', around = cone ? light ? 6 : 10 : light ? 8 : 12, rings = cone ? 4 : light ? 6 : 8;
    static const int balls[] = { 5, 6, 8, 0, 16, 22 }, cones[] = { 4, 5, 7, 0, 14, 18 }, high[] = { 4, 5, 6, 0, 11, 15 };
    int q = quality();
    if (coarse) { around = 4; rings = 4; }
    else if (q != Q_GOOD) { around = cone ? cones[q] : balls[q]; if (!cone) rings = high[q]; if (q < Q_GOOD && light && around > 7) around = 7; }
    for (int i = 0; i < rings; i++) {
        float r, y, nr, ny;
        if (cone) { r = i == 1 || i == 2; y = i == 3 ? 1 : -1; nr = i < 2 ? 0 : .9f; ny = i < 2 ? -1 : .45f; }
        else { float a = PI * i / (rings - 1); nr = r = sinf(a); ny = y = -cosf(a); }
        for (int j = 0; j <= around; j++) {
            float a = PI * 2 * j / around, x = cosf(a), z = sinf(a);
            corner((V3){ r * x, y, r * z }, (V3){ nr * x, ny, nr * z }, j / (float)around, cone ? i == 3 : i / (rings - 1.f));
        }
    }
    for (int i = 0; i < rings - 1; i++)
        for (int j = 0; j < around; j++) {
            int a = first + i * (around + 1) + j, b = a + around + 1;
            if (i < rings - 2) triangle(a, b, b + 1);
            else triangle(a, b, a + 1);                      // the last ring ends in one point, for a ball too: its top was open
            if (i > 0 && (i < rings - 2)) triangle(a, b + 1, a + 1);
        }
}

V3 pivot_of(int id, char group)
{
    for (const Pivot *p = models[id].pivots; p->g; p++) if (p->g == group) return p->at;
    return (V3){ 0, 0, 0 };
}

// ---- more or less of a model, for the graphics levels ----

static float widest(const float *v) { return fmaxf(v[3], fmaxf(v[4], v[5])); }
static int bright(uint32_t c) { int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255, x = r > g ? r : g, y = r < g ? r : g; if (b > x) x = b; if (b < y) y = b; return x - y > 110; }
static float size_of(const Model *p)
{
    float s = .01f;
    for (int i = 0; i < p->count; i++) for (int k = 0; k < 3; k++) s = fmaxf(s, fabsf(p->parts[i].v[k]) + p->parts[i].v[3 + k]);
    return s;
}
static uint32_t dice;
static float roll(void) { dice = dice * 1103515245u + 12345u; return (dice >> 16 & 0x7fff) / 32768.f; }

static const struct { int model; char skin; } skins_[] = { { M_MONKEY, 'f' }, { M_SPIDER, 'h' }, { M_JTREE, 'l' }, { M_TRUNK, 'l' }, { M_ROC, 'e' }, { M_GOBLIN, 'w' }, { M_CHIEF, 'w' }, { M_WYRMSEG, 's' }, { M_WYRMARM, 's' }, { M_WYRMTAIL, 's' }, { M_WYRMHEAD, 's' }, { M_SLIME, 'd' }, { M_DRAGON, 'c' }, { M_FERN, 'l' } };

static float area(const float *v) { return v[3] * v[4] + v[4] * v[5] + v[5] * v[3]; }
/// Too small, or not a part that has any.
static int bare(const Model *p, const Part *q, char skin, float size)
{
    uint32_t c = p->colours[q->colour];
    int green = (int)(c >> 8 & 255) > (int)(c >> 16 & 255) + 20;
    return q->shape != 's' || widest(q->v) < size * .07f || ((skin == 'l' || skin == 'w') && !green) || (skin == 'l' && q->v[4] > q->v[3]) || (skin == 'f' && (c >> 16 & 255) > 150) || (skin == 'c' && (c >> 8 & 255) > 90);
}

/// Fur, hairs, leaves, spikes... all over the big round parts of this group. The same ones each time.
static void grow(const Model *p, int id, char group, float size)
{
    char skin = 0;
    for (unsigned i = 0; i < sizeof skins_ / sizeof *skins_; i++) if (skins_[i].model == id) skin = skins_[i].skin;
    if (!skin) return;
    int best = quality() == 5, all = best ? skin == 'f' ? 1800 : p->count > 90 ? 900 : 200 : p->count > 90 ? 420 : 90;
    float total = 0;                                         // spread over everything, so it is as thick everywhere
    for (int i = 0; i < p->count; i++) if (!bare(p, &p->parts[i], skin, size)) total += area(p->parts[i].v);
    dice = (uint32_t)id * 7919u + (uint32_t)group;
    for (int i = 0; i < p->count; i++) {
        const Part *q = &p->parts[i];
        const float *v = q->v;
        if (q->group != group || bare(p, q, skin, size)) continue;
        Q4 turn = qturn(v[6], v[7], v[8]);
        int n = (int)ceilf(all * area(v) / total);
        for (int k = 0; k < n; k++) {
            float a = roll() * PI * 2, up = roll() * 1.7f - .7f, flat = sqrtf(fmaxf(0, 1 - up * up)), s = size * (.75f + roll() * .5f);
            V3 u = { cosf(a) * flat, up, sinf(a) * flat }, way = vunit(qrot(turn, (V3){ u.x / v[3], u.y / v[4], u.z / v[5] })), at = vadd((V3){ v[0], v[1], v[2] }, vmul(qrot(turn, (V3){ u.x * v[3], u.y * v[4], u.z * v[5] }), .98f));
            V3 z = { .014f, .002f, .03f };
            char shape = 'b';
            if (skin == 'f') { way = vunit(vadd(way, (V3){ 0, -1.1f, -.3f })); z = (V3){ .013f, .036f, .008f }; shape = 'c'; }
            else if (skin == 'h') { way = vunit(vadd(way, (V3){ 0, 0, -.3f })); z = (V3){ .004f, .028f, .004f }; shape = 'c'; }
            else if (skin == 's') { z = (V3){ .018f, .045f, .018f }; shape = 'c'; }
            else if (skin == 'c') { way = vunit(vadd(way, (V3){ 0, .1f, .25f })); z = (V3){ .024f, .006f, .032f }; shape = 's'; }
            else if (skin == 'w') { z = (V3){ .014f, .014f, .014f }; shape = 's'; }
            else if (skin == 'd') { z = (V3){ .05f, .05f, .05f }; shape = 's'; }
            else if (skin == 'l') { way = vunit(vadd(way, (V3){ 0, .6f, 0 })); z = (V3){ .022f, .002f, .034f }; }
            if (!room(140, 700)) return;
            Part one = { shape, group, { at.x, at.y, at.z, z.x * s, z.y * s, z.z * s, 0, 0, 0 }, q->colour };
            now = &one;
            // the turn that points up along way
            float w = 1 + way.y;
            now_turn = w < .001f ? (Q4){ 1, 0, 0, 0 } : (Q4){ way.z, 0, -way.x, w };
            float l = sqrtf(now_turn.x * now_turn.x + now_turn.z * now_turn.z + now_turn.w * now_turn.w);
            now_turn = (Q4){ now_turn.x / l, 0, now_turn.z / l, now_turn.w / l };
            now_u = (q->colour + .5f) * now_one;
            part(shape, 1, 1);
        }
    }
}

/// Fills mk with this part of a model. Also used by the test that draws it.
int shape_of(int id, char group)
{
    static const float least[] = { .035f, .022f, .012f };
    const Model *p = &models[id];
    int q = quality();
    mk.vn = mk.tn = 0;
    now_pivot = pivot_of(id, group);
    now_strips = p->skin >= 0;
    now_one = 1.f / p->colour_count;
    float size = q == Q_GOOD ? 1 : size_of(p);
    for (int pass = 0; pass < 2 && !mk.vn; pass++)           // the second time only if everything was too small
        for (int i = 0; i < p->count; i++) {
            if (p->parts[i].group != group || !room(400, 2400)) continue;
            now = &p->parts[i];
            if (q < Q_GOOD && !pass && widest(now->v) < size * least[q] * (bright(p->colours[now->colour]) ? .35f : 1)) continue;       // weak spots and eyes have bright colours and stay
            now_turn = qturn(now->v[6], now->v[7], now->v[8]);
            now_down = qrot(now_turn, (V3){ 0, 1, 0 }).y < 0;
            now_u = (now->colour + .5f) * now_one;
            part(now->shape, p->count > 200 || id >= M_SPIKE, 0);
        }
    if (q > Q_GOOD && mk.vn && p->skin < 0) grow(p, id, group, size);
    return mk.vn;
}

/// Other graphics: all shapes are made again.
void models_again(void)
{
    for (int i = 0; i < MODELS; i++)
        for (int g = 0; g < GROUPS; g++) {
            if (!meshes[i][g]) continue;                     // the old ones stay for what still uses them
            il2_drop(meshes[i][g]);
            meshes[i][g] = 0;
        }
}

void *mesh_of(int id, char group)
{
    const char *g = strchr(all_groups, group);
    if (!g || !group || !models_ok) return 0;
    uint32_t *h = &meshes[id][g - all_groups];
    void *m = il2_held(*h);
    if (il2_alive(m)) return m;
    il2_drop(*h);
    *h = 0;
    if (!shape_of(id, group)) return 0;
    m = build_mesh();
    *h = il2_hold(m);
    return m;
}

/// All these parts in one shape, each put and turned like this. Nothing keeps it: whoever asks for it holds it.
void *mesh_posed(int id, const char *groups, const V3 *at, const Q4 *turn)
{
    static V3 *v, *n;
    static V2 *uv;
    static int *t, vmax, tmax;
    int vn = 0, tn = 0;
    if (!models_ok) return 0;
    for (int k = 0; groups[k]; k++) {
        if (!shape_of(id, groups[k])) continue;
        if (vn + mk.vn > vmax) { vmax = (vn + mk.vn) * 2; v = realloc(v, vmax * sizeof *v); n = realloc(n, vmax * sizeof *n); uv = realloc(uv, vmax * sizeof *uv); }
        if (tn + mk.tn > tmax) { tmax = (tn + mk.tn) * 2; t = realloc(t, tmax * sizeof *t); }
        if (!v || !n || !uv || !t) { vmax = tmax = 0; return 0; }
        for (int i = 0; i < mk.vn; i++) { v[vn + i] = vadd(at[k], qrot(turn[k], mk.v[i])); n[vn + i] = qrot(turn[k], mk.n[i]); uv[vn + i] = mk.uv[i]; }
        for (int i = 0; i < mk.tn; i++) t[tn + i] = mk.t[i] + vn;
        vn += mk.vn; tn += mk.tn;
    }
    mk.vn = mk.tn = 0;
    if (!vn || !room(vn, tn)) return 0;
    memcpy(mk.v, v, vn * sizeof *v); memcpy(mk.n, n, vn * sizeof *n); memcpy(mk.uv, uv, vn * sizeof *uv); memcpy(mk.t, t, tn * sizeof *t);
    mk.vn = vn; mk.tn = tn;
    return build_mesh();
}

/// The smooth body: only the right side is stored.
int flesh_shape(char group)
{
    const char *left = strchr("vg24", group);
    char want = left && group ? "uf13"[left - "vg24"] : group;
    const unsigned char *p = frost_bin;
    int n;
    memcpy(&n, p, 4);
    p += 4;
    for (; n > 0; n--) {
        int h[3];
        memcpy(h, p, 12);
        const unsigned char *v = p + 12, *no = v + h[1] * 6, *u = no + h[1] * 3, *t = u + h[1] * 4;
        p = t + h[2] * 6;
        if (h[0] != want) continue;
        mk.vn = mk.tn = 0;
        if (!room(h[1], h[2] * 3)) return 0;
        for (int i = 0; i < h[1]; i++) {
            int16_t a[3];
            uint16_t b[2];
            memcpy(a, v + i * 6, 6);
            memcpy(b, u + i * 4, 4);
            const signed char *c = (const signed char *)no + i * 3;
            float side = left && group ? -1 : 1;
            mk.v[i] = (V3){ a[0] * side * (16 / 32767.f), a[1] * (16 / 32767.f), a[2] * (16 / 32767.f) };
            mk.n[i] = (V3){ c[0] * side / 127.f, c[1] / 127.f, c[2] / 127.f };
            mk.uv[i] = (V2){ b[0] / 65535.f, b[1] / 65535.f };
        }
        mk.vn = h[1];
        for (int i = 0; i < h[2]; i++) { uint16_t a[3]; memcpy(a, t + i * 6, 6); triangle(a[0], a[1], a[2]); }
        return 1;
    }
    return 0;
}

int flesh_of(char group, void **mesh, void **material)
{
    const char *g = strchr(all_groups, group);
    if (!g) return 0;
    uint32_t *h = &h_flesh[g - all_groups];
    *mesh = il2_held(*h);
    if (!il2_alive(*mesh)) {
        il2_drop(*h);
        *h = 0;
        *mesh = flesh_shape(group) ? build_mesh() : 0;
        *h = il2_hold(*mesh);
    }
    *material = il2_held(h_fleshmat);
    if (*mesh && !il2_alive(*material)) {
        il2_drop(h_fleshmat);
        *material = material_like(plain());
        if (*material) material_picture(*material, picture(T_FLESH), picture(T_FLESHGLOW), 1);
        h_fleshmat = il2_hold(*material);
    }
    return *mesh && *material;
}

// ---- objects ----

/// Of an object, or of something on it, like what draws it or what you stand on. The two have different ways to say it, and the wrong one ends the game.
void *go_transform(void *go)
{
    static void *of_part;
    if (!il2_alive(go)) return 0;
    if (il2_is(go, "GameObject")) return il2_call(m_gotr, go, 0);
    if (!of_part) of_part = il2_method(il2_class("UnityEngine", "Component"), "get_transform", 0, 0);
    return il2_call(of_part, go, 0);
}
void go_show(void *go, int on) { unsigned char b = on != 0; void *a[] = { &b }; if (il2_alive(go)) il2_call(m_goactive, go, a); }
void tr_local(void *tr, V3 at) { void *a[] = { &at }; if (il2_alive(tr)) il2_call(m_lpos, tr, a); }
/// Below another one, without moving.
void tr_under(void *tr, void *parent) { unsigned char yes = 1; void *a[] = { parent, &yes }; if (il2_alive(tr) && il2_alive(parent)) il2_call(m_parent, tr, a); }
void tr_into(void *tr, void *parent) { unsigned char no = 0; void *a[] = { parent, &no }; if (il2_alive(tr) && il2_alive(parent)) il2_call(m_parent, tr, a); }
void tr_turn(void *tr, Q4 q) { void *a[] = { &q }; if (il2_alive(tr)) il2_call(m_lrot, tr, a); }
V3 tr_point(void *tr, V3 p) { void *a[] = { &p }, *r = il2_alive(tr) ? il2_call(m_point, tr, a) : 0; return r ? UNBOX(r, V3) : p; }

void *thing(const char *name, void *parent, V3 at, void *mesh, void *material)
{
    void *go = game_make(name), *tr = go_transform(go);
    if (!tr) return 0;
    if (parent) { unsigned char no = 0; void *a[] = { parent, &no }; il2_call(m_parent, tr, a); }
    tr_local(tr, at);
    if (!mesh || !material) return go;
    void *f = game_add(go, t_filter), *r = game_add(go, t_renderer), *a[] = { mesh }, *b[] = { material };
    if (il2_alive(f)) il2_call(m_setmesh, f, a);
    if (il2_alive(r)) il2_call(m_setmat, r, b);
    return go;
}

void go_mesh(void *go, void *mesh)
{
    static void *m_get;
    if (!m_get) m_get = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponent", 1, "Type");
    void *a[] = { t_filter }, *f = il2_alive(go) && il2_alive(mesh) ? il2_call(m_get, go, a) : 0, *b[] = { mesh };
    if (il2_alive(f)) il2_call(m_setmesh, f, b);
}

void *simple_thing(int id)
{
    void *mat = paint_of(id), *mesh = mat ? mesh_of(id, 'b') : 0;
    return mesh ? thing("DoggoLeveling_Thing", 0, (V3){ 0, 0, 0 }, mesh, mat) : 0;
}

int ground(V3 from, float down, float near, float *y)
{
    int found = 0, layers = -1, no_triggers = 1;
    float best = 1e9f, left = down;
    V3 way = { 0, -1, 0 };
    for (int i = 0; i < 24 && left > .1f && m_ray; i++) {     // everything on the way down, a boss is many things himself: with five he stood on his own shoulders and climbed up into the sky
        float hit[16] = { 0 };                               // a RaycastHit: place, direction, face, distance...
        void *a[] = { &from, &way, hit, &left, &layers, &no_triggers }, *r = il2_call(m_ray, 0, a);
        if (!r || !UNBOX(r, unsigned char)) break;
        if (hit[4] > .3f && fabsf(hit[1] - near) < best) { best = fabsf(hit[1] - near); *y = hit[1]; found = 1; }
        left -= from.y - hit[1] + .3f;
        from.y = hit[1] - .3f;
    }
    return found;
}

// ---- many boxes in one, for the arenas ----

void mesh_start(void) { mk.vn = mk.tn = 0; }

/// stripe -1: a picture on every side, the right way up. Otherwise the plain colour with this number, of so many.
void mesh_box(V3 at, V3 half, Q4 turn, int stripe, int stripes)
{
    if (!room(24, 36)) return;
    for (int axis = 0; axis < 3; axis++)
        for (int side = -1; side <= 1; side += 2) {
            int first = mk.vn;
            static const int k[4][2] = { { -1, -1 }, { -1, 1 }, { 1, 1 }, { 1, -1 } };
            for (int i = 0; i < 4; i++) {
                float c[3], n[3] = { 0, 0, 0 };
                n[axis] = c[axis] = side;
                c[(axis + 1) % 3] = k[i][0];
                c[(axis + 2) % 3] = k[i][1];
                V3 normal = qrot(turn, (V3){ n[0], n[1], n[2] });
                mk.v[mk.vn] = vadd(at, qrot(turn, (V3){ c[0] * half.x, c[1] * half.y, c[2] * half.z }));
                mk.n[mk.vn] = normal;
                mk.uv[mk.vn++] = stripe < 0 ? (V2){ (axis == 0 ? c[2] : c[0]) * .5f + .5f, (axis == 1 ? c[2] : c[1]) * .5f + .5f } : (V2){ (stripe + .5f) / stripes, .5f + .4f * normal.y };
            }
            triangle(first, first + 1, first + 2);
            triangle(first, first + 2, first + 3);
        }
}

void *mesh_done(void) { return build_mesh(); }

/// One material with a stripe for each of these colours, or with a picture (then n is 0).
void *material_of(const uint32_t *colours, int n, int pic)
{
    void *base = models_ok ? plain() : 0, *m = base ? material_like(base) : 0;
    if (!m) return 0;
    if (!n) { material_picture(m, picture(pic), 0, 1); return m; }
    static unsigned char px[16 * 512 * 4];
    int w = n * 8;
    if (w > 512) w = 512;
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < w; x++) {
            uint32_t c = colours[x / 8];
            float k = .72f + .28f * y / 15;
            unsigned char *o = &px[(y * w + x) * 4];
            o[0] = (c >> 16 & 255) * k; o[1] = (c >> 8 & 255) * k; o[2] = (c & 255) * k; o[3] = 255;
        }
    material_picture(m, texture_raw(px, w, 16, 0), 0, 1);
    return m;
}

int models_ready(void) { return models_ok && plain() != 0; }

/// A picture that glows where it is bright: its transparency says how much.
void *glow_picture(int id, float glow, float from) { return glow_picture_by(id, glow, from, 0); }
/// by: for every dot of it, w x h of them, from where in the picture its colour comes (u, v), u < 0: from its own place. 0 = as it is.
void *glow_picture_by(int id, float glow, float from, float *(*by)(int w, int h))
{
    const unsigned char *p = pictures_bin;
    int head[3];
    for (int i = 0;; i++) { memcpy(head, p, 12); if (i == id) break; p += 12 + 768 + head[0] * head[1]; }
    int n = head[0] * head[1];
    unsigned char *px = malloc(n * 4), a[256];
    if (!px) return 0;
    for (int k = 0; k < 256; k++) {
        const unsigned char *c = p + 12 + k * 3;
        float bright = fmaxf(c[0], fmaxf(c[1], c[2])) / 255;
        a[k] = (unsigned char)(255 * glow * clamp01((bright - from) / fmaxf(.05f, 1 - from)));
    }
    for (int i = 0; i < n; i++) { int k = p[12 + 768 + i]; memcpy(px + i * 4, p + 12 + k * 3, 3); px[i * 4 + 3] = a[k]; }
    float *to = by ? by(head[0], head[1]) : 0;
    for (int i = 0; to && i < n; i++) {
        if (to[i * 2] < 0) continue;
        float x = fmaxf(0, fminf(to[i * 2] * head[0] - .5f, head[0] - 1.001f)), y = fmaxf(0, fminf(to[i * 2 + 1] * head[1] - .5f, head[1] - 1.001f));
        int ix = (int)x, iy = (int)y;
        const unsigned char *q = p + 12 + 768 + iy * head[0] + ix;
        float fx = x - ix, fy = y - iy, w[4] = { (1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy };
        int k[4] = { q[0], q[1], q[head[0]], q[head[0] + 1] };
        for (int c = 0; c < 4; c++) {
            float s = .5f;
            for (int j = 0; j < 4; j++) s += w[j] * (c < 3 ? p[12 + k[j] * 3 + c] : a[k[j]]);
            px[i * 4 + c] = (unsigned char)s;
        }
    }
    free(to);
    void *t = texture_raw(px, head[0], head[1], 1);
    free(px);
    return t;
}
