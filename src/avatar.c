// More to choose in the game's own customize menu (the mirror in the single player forest): hairs, eyes, accessories, and two new pages,
// HEAD (what is painted on the face, and the skin) and BODY (clothes). The first ones in every list are the game's own.
// The game only ever gets one of its own numbers: a player without the mod sees the last of the game's you had, never something broken.
// Players with the mod see all of it (dgAvatar). Made by quest/tools/avatar, on the head and the body of Attack on Quest, with the permission
// of its makers. The same as Avatar.cs of the PC mod; the shapes and pictures here are lighter for the headset.
//
// A button of ours is a copy of one of the game's: it calls the same function with a number from 1000 on, and the hook on that function knows
// what it means.
#include "avatar.h"
#include "ahead.h"
#include "board.h"
#include "cloak.h"
#include "sfx.h"
#include "wear.h"
#include "game.h"
#include "hooks.h"
#include "il2.h"
#include "lists.h"
#include "mirror.h"
#include "models.h"
#include "players.h"
#include "progress.h"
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
DATA(avatar_pak, "avatar.pak");
DATA(avatartex_bin, "avatartex.bin");

enum { HAIR, EYES, EXTRA, FACE, SKIN, BODY, KINDS };
enum { NHAIR = 16, NEXTRA = 21, NBODY = 14, NEYES = 20, NFACE = 16, NSKIN = 10, MESHES = NHAIR + NEXTRA + NBODY + 1, PICS = NEXTRA + NBODY + 1 + NFACE + 1, MANY = 24 };      // the last shape is the face; after it the frame and the feet of the mirror. Pictures: accessories, clothes, the mirror, faces, the small ones for the buttons
/// Accessories: as many as you like. One bit for each of ours, from THEIRS on one for each of the game's, and TOLD: this is such a list. Of those the
/// older versions see one (EXTRA in dgAvatar), and a player without the mod one of the game's.
enum { THEIRS = 24, TOLD = 1 << 30, OURS = (1 << NEXTRA) - 1, LIST = OURS | 7 << THEIRS };
static const int most[KINDS] = { NHAIR, NEYES - 4, NEXTRA, NFACE, NSKIN, NBODY };
static const char *const save_[KINDS] = { "av_hair", "av_eyes", "av_extra", "av_face", "av_skin", "av_body" };
static const char *const names[KINDS][NEXTRA] = {
    { "SPIKY", "SWEPT BACK", "PONYTAIL", "BUN", "LONG", "BRAIDS", "SIDE PART", "CURLS", "MOHAWK", "BOB", "TWIN TAILS", "LOW TAIL", "MESSY", "BUZZ CUT", "AFRO", "TOPKNOT" }, { "ROUND", "SHARP", "SLEEPY", "CAT", "BRIGHT", "STAR", "SMILE", "HOLLOW", "FIERCE", "HEART", "SPIRAL", "TEARY", "SMALL", "RINGS", "CROSS", "TIRED" },
    { "GLASSES", "HEADBAND", "BANDAGE", "MASK", "DOG EARS", "HORNS", "FLOWERS", "HALO", "CROWN", "TOP HAT", "BEANIE", "CAT EARS", "BUNNY", "SHADES", "MONOCLE", "EARRINGS", "HEADSET", "STRAW HAT", "ANTLERS", "MOUSTACHE", "TASH" }, { "SCAR", "SCRATCHES", "FRECKLES", "MARKS", "WAR PAINT", "PLASTERS", "STUBBLE", "BATTLE", "BLUSH", "WHISKERS", "CRACKS", "EYE BLACK", "SKULL", "STAR", "MOLE", "GOATEE" },
    { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" }, { "SOLDIER", "LONG COAT", "HOODIE", "SUIT", "ARMOUR", "SCARF", "FUR COAT", "T-SHIRT", "LEATHER", "SWEATER", "OVERALLS", "TRACKSUIT", "KIMONO", "PUFFER" } };
static const unsigned char skins[NSKIN + 1][3] = { { 218, 186, 152 }, { 244, 220, 200 }, { 226, 178, 138 }, { 190, 140, 100 }, { 142, 96, 66 }, { 94, 62, 46 }, { 196, 160, 116 }, { 62, 42, 34 }, { 188, 78, 66 }, { 116, 158, 96 }, { 112, 142, 192 } };      // 0 is the game's own

static int mine[KINDS], ready, was_read, worn, opening;                     // mine: what the mirror shows; on the others' screens only after CONFIRM
static const unsigned char *mesh_at[MESHES + 2], *mouth_at, *pal_at[NEYES], *eye_at[NEYES][2], *pic_at[PICS];
static int eye_size;
static uint32_t meshes[MESHES + 2], pics[PICS], mats[PICS], eye_pic[NEYES][NSKIN + 1], eye_glow[NEYES];
typedef struct { uint32_t key, hair_was, body_was, cloth_was, eye_was, glow_was, none, face, face_r, head, head_m, hair_r, extra[NEXTRA]; int face_now, eye_now, own_was, own_now, ruled, seen; float w; } Doll;
static Doll dolls[MANY];
static double next;
static uint32_t menu;
static void *k_av, *k_mat, *k_v3, *t_net, *t_menu, *t_filter, *t_rend, *t_smr, *t_tmp, *t_raw, *t_rect, *t_grid, *t_image, *m_gcol, *m_int,
    *m_fget, *m_fset, *m_mget, *m_mset, *m_gmat, *m_gettex, *m_name, *m_on, *m_put, *m_active, *m_goof, *m_part, *m_up, *m_shape, *m_sset, *m_sw, *m_view, *m_owner, *m_setf, *m_clone, *m_now, *m_kids, *m_kid, *m_findt, *m_inkids, *m_last, *m_setname,
    *m_text, *m_size, *m_wrap, *m_align, *m_inter, *m_rtex, *m_ruv, *m_ray, *m_rcol, *m_amin, *m_amax, *m_omin, *m_omax, *m_sdel, *m_cell, *m_cons, *m_ccnt, *m_laysr, *m_glay, *m_trpos, *m_click;
static void *f_n[4], *f_a[4], *f_c, *f_btn[3], *f_now[3], *f_calls, *f_list, *f_items, *f_args, *f_int, *f_dirty;      // hair mesh, head, accessories, cloak
static float (*get_weight)(void *, int);

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
static void *klass_type(const char *ns, const char *name) { void *k = il2_class(ns, name); return k ? il2_held(il2_hold(il2_type(k))) : 0; }

// ---- the files ----

static int unpack(const unsigned char *in, int n, unsigned char *out, int room)      // LZ4, one block
{
    int i = 0, o = 0;
    while (i < n) {
        int token = in[i++], lit = token >> 4, len = token & 15, b;
        if (lit == 15) do { b = in[i++]; lit += b; } while (b == 255);
        if (i + lit > n || o + lit > room) return -1;
        memcpy(out + o, in + i, lit); i += lit; o += lit;
        if (i >= n) break;
        int back = in[i] | in[i + 1] << 8; i += 2;
        if (len == 15) do { b = in[i++]; len += b; } while (b == 255);
        len += 4;
        if (!back || back > o || o + len > room) return -1;
        for (; len--; o++) out[o] = out[o - back];
    }
    return o;
}
static int files(void)
{
    const int *h = (const int *)avatar_pak;
    if (memcmp(avatar_pak, "DGA1", 4) || h[1] != NHAIR || h[2] != NEXTRA || h[3] != NBODY || h[4] != NEYES) return 0;
    eye_size = h[5];
    const unsigned char *p = avatar_pak + 24;
    int vn = 0;
    for (int i = 0; i < MESHES; i++) { const int *c = (const int *)p; mesh_at[i] = p; vn = c[0]; p += 8 + c[0] * 24 + (c[1] + c[1] % 2) * 2; }
    mouth_at = p; p += vn * 12;
    for (int i = 0; i < NEYES; i++) { pal_at[i] = p; p += 768; for (int k = 0; k < 2; k++) { eye_at[i][k] = p; p += 4 + ((*(const int *)p + 3) & ~3); } }
    for (int i = MESHES; i < MESHES + 2; i++) { const int *c = (const int *)p; mesh_at[i] = p; p += 8 + c[0] * 24 + (c[1] + c[1] % 2) * 2; }
    if (p != avatar_pak_end) return 0;
    p = avatartex_bin;
    for (int i = 0; i < PICS; i++) { pic_at[i] = p; p += 16 + ((const int *)p)[3]; }
    return p == avatartex_bin_end;
}
static void call_it(void *o, const char *what, int i) { char s[48]; snprintf(s, sizeof s, "DoggoLeveling_%s%d", what, i); void *a[] = { il2_str(s) }; if (m_setname && il2_alive(o)) il2_call(m_setname, o, a); }
static void *shape(int i)
{
    if (il2_alive(il2_held(meshes[i]))) return il2_held(meshes[i]);
    const int *c = (const int *)mesh_at[i];
    const unsigned char *p = mesh_at[i] + 8;
    int vn = c[0], tn = c[1];
    const uint16_t *tr = (const uint16_t *)(p + vn * 24);
    V3 *v = malloc(vn * sizeof(V3) * 2), *n = v + vn;
    float *uv = malloc(vn * 8);
    int *t = malloc(tn * 4);
    void *m = 0;
    if (v && uv && t) {
        for (int k = 0; k < vn; k++, p += 24) { memcpy(&v[k], p, 12); const signed char *q = (const signed char *)p + 12; n[k] = (V3){ q[0] / 127.f, q[1] / 127.f, q[2] / 127.f }; memcpy(uv + k * 2, p + 16, 8); }
        for (int k = 0; k < tn; k++) t[k] = tr[k];
        m = mesh_raw(v, n, uv, vn, t, tn);
    }
    free(v); free(uv); free(t);
    if (!m) return 0;
    il2_drop(meshes[i]); meshes[i] = il2_hold(m);
    call_it(m, i < NHAIR ? "Hair" : i < NHAIR + NEXTRA ? "Extra" : i < MESHES - 1 ? "Body" : i < MESHES ? "Face" : "Mirror", i < NHAIR ? i : i < NHAIR + NEXTRA ? i - NHAIR : i - NHAIR - NEXTRA);
    if (i == MESHES - 1) {                                   // the mouth opens with the one under it
        void *d = il2_array(k_v3, vn);
        float full = 100;
        if (d) { memcpy(il2_items(d), mouth_at, vn * 12); void *a[] = { il2_str("MouthOpen"), &full, d, 0, 0 }; il2_call(m_shape, il2_held(meshes[i]), a); }
    }
    return il2_held(meshes[i]);
}
static void *pic(int i)
{
    if (il2_alive(il2_held(pics[i]))) return il2_held(pics[i]);
    const int *h = (const int *)pic_at[i];
    void *t = texture_small(pic_at[i] + 16, h[3], h[0], h[0], h[2]);
    if (!t) return 0;
    texture_slant(t, 2);
    il2_drop(pics[i]); pics[i] = il2_hold(t);
    call_it(t, "pic", i);
    return t;
}
static void *cloth(int i, float shine)
{
    void *m = il2_held(mats[i]), *t;
    if (il2_alive(m)) return m;
    if (!(t = pic(i)) || !(m = shader_material("Standard"))) return 0;
    il2_drop(mats[i]); mats[i] = il2_hold(m);
    material_picture(m, t, 0, 1);
    void *a[] = { il2_str("_Glossiness"), &shine };
    if (m_setf) il2_call(m_setf, m, a);
    return m;
}
static int named(void *o, const char *start) { char s[48] = ""; void *n = il2_alive(o) ? il2_call(m_name, o, 0) : 0; if (n) text_plain(n, s, sizeof s); return !strncmp(s, start, strlen(start)); }
/// Like the glass of the game's goggles, because that is drawn see-through in every version of the game.
static void *painted(int i, void *own)
{
    void *m = il2_held(mats[i]), *glass = 0;
    if (il2_alive(m)) return m;
    for (int k = 0; k < il2_count(own); k++) {
        void *g = il2_items(own)[k], *r = il2_alive(g) ? game_part(g, t_rend) : 0, *all = il2_alive(r) ? il2_call(m_mget, r, 0) : 0;
        for (int j = 0; j < il2_count(all); j++) if (named(il2_items(all)[j], "Glass")) glass = il2_items(all)[j];
    }
    void *t = glass ? pic(i) : 0;
    if (!t || !(m = material_like(glass))) return 0;
    il2_drop(mats[i]); mats[i] = il2_hold(m);
    material_picture(m, t, 0, 1);
    material_tint(m, 1, 1, 1, 1);
    return m;
}

/// What is skin in the picture gets the colour of the chosen one; lines, whites and the iris stay.
static void tone(const unsigned char *c, int skin, unsigned char *out)
{
    float x[3], hi = 0, lo = 9;
    for (int k = 0; k < 3; k++) { x[k] = c[k] / (float)skins[0][k]; hi = fmaxf(hi, x[k]); lo = fminf(lo, x[k]); }
    float w = !skin || hi < .02f ? 0 : 1 - clampf(((hi - lo) / hi - .08f) / .14f, 0, 1);
    for (int k = 0; k < 3; k++) out[k] = (unsigned char)clampf(c[k] + (x[k] * skins[skin][k] - c[k]) * w, 0, 255);
}
static void *eye(int e, int skin, int glow)
{
    uint32_t *keep = glow ? &eye_glow[e] : &eye_pic[e][skin];
    if (il2_alive(il2_held(*keep))) return il2_held(*keep);
    int n = eye_size * eye_size, all = 0;
    for (int s = eye_size; s; s /= 2) all += s * s * 4;
    unsigned char *ix = malloc(n), *px = malloc(all), pal[256][4];
    void *t = 0;
    const unsigned char *src = eye_at[e][glow ? 1 : 0];
    if (ix && px && unpack(src + 4, *(const int *)src, ix, n) == n) {
        for (int i = 0; i < 256; i++) { if (glow) pal[i][0] = pal[i][1] = pal[i][2] = (unsigned char)i; else tone(pal_at[e] + i * 3, skin, pal[i]); pal[i][3] = 255; }
        for (int i = 0; i < n; i++) memcpy(px + i * 4, pal[ix[i]], 4);
        unsigned char *from = px, *to = px + n * 4;
        for (int s = eye_size / 2; s; s /= 2) { for (int y = 0; y < s; y++) for (int x = 0; x < s; x++) for (int k = 0; k < 4; k++) { const unsigned char *q = from + (y * 2 * s * 2 + x * 2) * 4 + k; to[(y * s + x) * 4 + k] = (unsigned char)((q[0] + q[4] + q[s * 8] + q[s * 8 + 4] + 2) / 4); } from = to; to += s * s * 4; }
        t = texture_small(px, all, eye_size, eye_size, 4);   // RGBA32, with its smaller copies
        if (t) texture_slant(t, 2);
    }
    free(ix); free(px);
    if (t) { il2_drop(*keep); *keep = il2_hold(t); call_it(t, "eye", e * 32 + skin * 2 + glow); }
    return t;
}

// ---- on a player ----

static int is_one(void *o, const uint32_t *list, int n) { for (int i = 0; i < n; i++) if (o && list[i] && il2_held(list[i]) == o) return 1; return 0; }
static void set1(void *m, void *self, void *v) { void *a[] = { v }; if (m && self) il2_call(m, self, a); }
static void kill_now(void *o) { void *a[] = { o }; if (il2_alive(o)) il2_call(m_now, 0, a); }
static void forget_(uint32_t *h) { il2_drop(*h); *h = 0; }
static void remember(uint32_t *h, void *o) { if (il2_held(*h) == o && *h) return; il2_drop(*h); *h = o ? il2_hold(o) : 0; }
static void doll_gone(Doll *d) { uint32_t *h = &d->key; for (int i = 0; i < 12 + NEXTRA; i++) il2_drop(h[i]); memset(d, 0, sizeof *d); }
static void *own_texture(void *mat, const char *what) { void *a[] = { il2_str(what) }; return il2_call(m_gettex, mat, a); }

static float shine(int i) { return i == 7 || i == 8 ? .6f : i == 13 ? .75f : i == 14 || i == 15 ? .5f : i == 9 || i == 16 ? .35f : .15f; }
/// extras: -1 = nobody told us, then the game's own ones stay as they are. layer: where what we put on the head goes, -1 = as it is.
static void dress(void *key, const int *l, int extras, int layer, void *hair, void *head, void *own, void *torso)
{
    Doll *d = 0;
    int any = extras > 0;
    for (int i = 0; i < KINDS; i++) any |= l[i] > 0;
    for (int i = 0; i < MANY && !d; i++) if (dolls[i].key && il2_held(dolls[i].key) == key) d = &dolls[i];
    if (!d) {
        if (!any) return;
        for (int i = 0; i < MANY && !d; i++) if (!dolls[i].key) d = &dolls[i];
        if (!d) return;
        d->key = il2_hold(key); d->eye_now = -1; d->seen = 1;
    }
    if (il2_alive(hair)) {
        if (!il2_alive(il2_held(d->hair_r))) { void *a[] = { t_rend }; remember(&d->hair_r, il2_call(m_part, hair, a)); }
        void *now = il2_call(m_fget, hair, 0);
        int ours = is_one(now, meshes, NHAIR);
        if (!ours) remember(&d->hair_was, now);
        if (l[HAIR]) { void *m = shape(l[HAIR] - 1); if (m && m != now) set1(m_fset, hair, m); }
        else if (ours) set1(m_fset, hair, il2_held(d->hair_was));
    }
    if (il2_alive(head)) {
        remember(&d->head, head);
        int want = l[EYES] || l[SKIN] ? (l[EYES] ? l[EYES] + 3 : -1) * 16 + l[SKIN] : -1;
        if (want != -1 || d->eye_now != -1) {
            if (!il2_alive(il2_held(d->head_m))) remember(&d->head_m, il2_call(m_gmat, head, 0));
            void *m = il2_held(d->head_m), *now = il2_alive(m) ? own_texture(m, "_MainTex") : 0;
            int ours = is_one(now, &eye_pic[0][0], NEYES * (NSKIN + 1));
            if (!ours && m) { remember(&d->eye_was, now); remember(&d->glow_was, own_texture(m, "_EmissionMap")); }
            if (want == -1) { if (ours) { material_map(m, "_MainTex", il2_held(d->eye_was)); material_map(m, "_EmissionMap", il2_held(d->glow_was)); } d->eye_now = -1; }
            else if (m && (want != d->eye_now || !ours)) {
                int e = l[EYES] ? l[EYES] + 3 : 0;
                if (!e) { char s[48] = ""; void *w = il2_held(d->eye_was), *n = il2_alive(w) ? il2_call(m_name, w, 0) : 0; if (n) text_plain(n, s, sizeof s); int q = strlen(s) ? s[strlen(s) - 1] - '0' : 0; e = q >= 0 && q < 4 ? q : 0; }      // "AnimeHead_Diffuse 2"
                void *t = eye(e, l[SKIN], 0);
                if (t) {
                    uint32_t h = il2_hold(t);
                    void *g = l[EYES] ? eye(e, 0, 1) : il2_held(d->glow_was);
                    material_map(il2_held(d->head_m), "_MainTex", il2_held(h)); material_map(il2_held(d->head_m), "_EmissionMap", g);
                    il2_drop(h);
                    d->eye_now = want;
                }
            }
        }
        void *tr = game_transform(head);
        if (l[FACE] != d->face_now || (l[FACE] && !il2_alive(il2_held(d->face)))) {
            if (il2_alive(il2_held(d->face))) game_destroy(il2_held(d->face));
            forget_(&d->face); forget_(&d->face_r);
            d->face_now = l[FACE]; d->w = -1;
            void *m = l[FACE] ? painted(NEXTRA + NBODY + l[FACE], own) : 0, *s = m ? shape(MESHES - 1) : 0, *go = s ? thing("DoggoLeveling_Face", tr, (V3){ 0, 0, 0 }, 0, 0) : 0, *r = go ? game_add(go, t_smr) : 0;
            if (r) {
                d->face = il2_hold(go); d->face_r = il2_hold(r);
                if (layer >= 0) set1(m_laysr, go, &layer);
                set1(m_sset, r, s);
                void *all = il2_array(k_mat, 1);
                if (all) { il2_items(all)[0] = m; set1(m_mset, r, all); }
            }
        }
        int want_ = extras < 0 ? l[EXTRA] ? 1 << (l[EXTRA] - 1) : 0 : extras & OURS;      // who has an older version has one
        for (int i = 0; i < NEXTRA; i++) {
            void *was = il2_held(d->extra[i]);
            int there = d->extra[i] && il2_alive(was), put = want_ >> i & 1;
            if (put == there) continue;
            if (there) game_destroy(was);
            forget_(&d->extra[i]);
            if (!put) continue;
            void *m = cloth(i, shine(i)), *s = m ? shape(NHAIR + i) : 0, *go = s ? thing("DoggoLeveling_Extra", tr, (V3){ 0, 0, 0 }, s, m) : 0;
            if (!go) continue;
            d->extra[i] = il2_hold(go); d->seen = 1;
            if (layer >= 0) set1(m_laysr, go, &layer);
        }
        // the game's own: by the list, or none next to one of an older version; what was there before comes back after it
        int rule = (extras >= 0 && (any || d->ruled)) || want_;
        if (rule || d->ruled) {
            int want3 = rule ? extras >= 0 ? extras >> THEIRS & 7 : 0 : d->own_was;
            for (int i = 0; i < il2_count(own) && i < 3; i++) {
                void *g = il2_items(own)[i];
                if (!il2_alive(g)) continue;
                int is = yes(il2_call(m_active, g, 0));
                if (!d->ruled || is != (d->own_now >> i & 1)) d->own_was = (d->own_was & ~(1 << i)) | is << i;      // the game has changed it since
                if (is != (want3 >> i & 1)) go_show(g, !is);
            }
            d->own_now = want3; d->ruled = rule;
        }
    }
    void *go = il2_alive(torso) ? il2_call(m_goof, torso, 0) : 0, *f = go ? game_part(go, t_filter) : 0, *r = il2_alive(f) ? game_part(go, t_rend) : 0;
    if (!il2_alive(r)) return;
    void *now = il2_call(m_fget, f, 0);
    int ours = is_one(now, meshes + NHAIR + NEXTRA, NBODY);
    if (!ours) { remember(&d->body_was, now); remember(&d->cloth_was, il2_call(m_mget, r, 0)); }
    if (l[BODY]) {
        void *m = cloth(NEXTRA + l[BODY] - 1, l[BODY] == 5 ? .45f : .05f), *s = m ? shape(NHAIR + NEXTRA + l[BODY] - 1) : 0, *was = s ? il2_call(m_mget, r, 0) : 0;
        if (s && (now != s || !il2_count(was) || il2_items(was)[0] != m)) { set1(m_fset, f, s); void *all = il2_array(k_mat, 1); if (all) { il2_items(all)[0] = m; set1(m_mset, r, all); } }
    } else if (ours) { set1(m_fset, f, il2_held(d->body_was)); set1(m_mset, r, il2_held(d->cloth_was)); }
}

/// What is on the head goes with it: the mouth when he speaks, and whether you see him at all.
static void follow(Doll *d)
{
    void *head = il2_held(d->head), *r = il2_held(d->face_r), *hair = il2_held(d->hair_r);
    if (!il2_alive(head)) return;
    if (il2_alive(r)) {
        if (!get_weight) get_weight = (float (*)(void *, int))il2_engine("UnityEngine.SkinnedMeshRenderer::GetBlendShapeWeight");      // at the start it is not there yet
        float w = get_weight ? get_weight(head, 0) : 0;
        int none = 0;
        if (w != d->w) { void *a[] = { &none, &w }; d->w = w; il2_call(m_sw, r, a); }
    }
    int see = !il2_alive(hair) || yes(il2_call(m_on, hair, 0));
    if (see != d->seen) { for (int i = 0; i < NEXTRA; i++) if (d->extra[i] && il2_alive(il2_held(d->extra[i]))) go_show(il2_held(d->extra[i]), see); if (il2_alive(r)) { unsigned char v = see; void *a[] = { &v }; il2_call(m_put, r, a); } d->seen = see; }
}

// ---- the game's menu ----

enum { DOT = 97 };
static uint32_t buttons[KINDS][NEXTRA + 1], pages[4];
enum { PAGES = 4 };                                          // head, body, capes, shapes
static const int first_icon[KINDS] = { 4, 24, 44, 65, DOT, 82 };
static float small_ = 6, plain[4] = { 1, 1, 1, 1 };         // the names: as big as the smallest buttons allow; the colour of a button of the game
static int lowest(int m, int from, int n) { for (int i = 0; i < n; i++) if (m >> (from + i) & 1) return i + 1; return 0; }

static void can(void *b, int on) { unsigned char v = on; void *a[] = { &v }; if (il2_alive(b)) il2_call(m_inter, b, a); }
/// An accessory is green while you wear it, and can be pressed again.
static void green(void *b, int on)
{
    static float now[4] = { .35f, .85f, .4f, 1 };
    void *im = il2_alive(b) ? game_part(il2_call(m_goof, b, 0), t_image) : 0;
    if (!il2_alive(im)) return;
    can(b, 1);
    set1(m_rcol, im, on ? now : plain);
}
static void marks(void)
{
    void *m = il2_held(menu);
    if (!il2_alive(m)) return;
    for (int k = 0; k < KINDS; k++) {
        if (k == EXTRA) {
            void *g = f_btn[k] ? il2_ref(m, f_btn[k]) : 0;
            for (int i = 1; i < il2_count(g) && i < 4; i++) green(il2_items(g)[i], worn >> (THEIRS + i - 1) & 1);
            if (il2_count(g)) can(il2_items(g)[0], worn != 0);
            for (int i = 0; i < NEXTRA; i++) if (buttons[k][i]) green(il2_held(buttons[k][i]), worn >> i & 1);
            continue;
        }
        for (int i = 0; i <= NEXTRA; i++) if (buttons[k][i]) can(il2_held(buttons[k][i]), (k < 3 ? i + 1 : i) != mine[k]);
        if (k > 2 || !f_btn[k] || !f_now[k]) continue;
        void *g = il2_ref(m, f_btn[k]);
        int now = il2_int(m, f_now[k]);
        if (now >= 0 && now < il2_count(g)) can(il2_items(g)[now], mine[k] > 0);
    }
}
static int pref(const char *k) { int none = 0; void *a[] = { il2_str(k), &none }, *r = m_int ? il2_call(m_int, 0, a) : 0; return r ? UNBOX(r, int32_t) : 0; }
static int saved_list(void)
{
    int m = pr_get("av_extras");
    if (m & TOLD) return m & LIST;
    int o = pr_get(save_[EXTRA]), g = pref("Accessory");     // from before there could be more
    return o > 0 && o <= NEXTRA ? 1 << (o - 1) : g > 0 && g < 4 ? 1 << (THEIRS + g - 1) : 0;
}
static void saved(void) { for (int i = 0; i < KINDS; i++) { int v = pr_get(save_[i]); mine[i] = v > 0 && v <= most[i] ? v : 0; } worn = saved_list(); mine[EXTRA] = lowest(worn, 0, NEXTRA); was_read = 1; }

static void *child(void *tr, const char *name) { void *a[] = { il2_str(name) }, *c = il2_alive(tr) ? il2_call(m_findt, tr, a) : 0; return il2_alive(c) ? c : 0; }
static void *kid(void *tr, int i) { void *a[] = { &i }; return il2_call(m_kid, tr, a); }
static int kids(void *tr) { void *v = il2_call(m_kids, tr, 0); return v ? UNBOX(v, int32_t) : 0; }
static void *part_in(void *go, void *type) { unsigned char v = 1; void *a[] = { type, &v }, *o = il2_call(m_inkids, go, a); return il2_alive(o) ? o : 0; }
static void v2(void *m, void *rect, float x, float y) { float v[2] = { x, y }; void *a[] = { v }; il2_call(m, rect, a); }

/// The picture on a button, with its name small at the bottom.
static void icon(void *go, int i, const unsigned char *c)
{
    void *t = pic(PICS - 1), *old = child(go_transform(go), "DoggoLeveling_Icon"), *tx;
    if (old) kill_now(il2_call(m_goof, old, 0));      // it is a copy of one that has its picture already
    if (!t) return;
    void *o = game_make("DoggoLeveling_Icon");
    if (!o || !game_add(o, t_rect)) return;
    void *im = game_add(o, t_raw), *r = go_transform(o);
    if (!im) return;
    tr_into(r, go_transform(go));
    void *ly = il2_call(m_glay, go, 0);
    if (ly) { int layer = UNBOX(ly, int32_t); void *a[] = { &layer }; il2_call(m_laysr, o, a); }
    int dot = i == DOT;
    float uv[4] = { i % 10 / 10.f, 1 - (i / 10 + 1) / 10.f, .1f, .1f }, col[4] = { c ? c[0] / 255.f : 1, c ? c[1] / 255.f : 1, c ? c[2] / 255.f : 1, 1 }, one[3] = { 1, 1, 1 }, zero[3] = { 0, 0, 0 };
    unsigned char no = 0;
    set1(m_rtex, im, pic(PICS - 1)); set1(m_ruv, im, uv); set1(m_rcol, im, col); set1(m_ray, im, &no);
    (void)one;
    set1(m_trpos, r, zero);
    v2(m_amin, r, dot ? .08f : .12f, dot ? .08f : .22f); v2(m_amax, r, dot ? .92f : .88f, dot ? .92f : .98f); v2(m_omin, r, 0, 0); v2(m_omax, r, 0, 0);
    if (!(tx = part_in(go, t_tmp))) return;
    if (dot) { set1(m_text, tx, il2_str(" ")); return; }
    float size = small_;
    int low = 1026;                                          // in the middle, at the bottom
    set1(m_size, tx, &size); set1(m_wrap, tx, &no); set1(m_align, tx, &low);
    void *tr = game_transform(tx);
    if (m_last) il2_call(m_last, tr, 0);
    v2(m_amin, tr, 0, 0); v2(m_amax, tr, 1, 1); v2(m_omin, tr, 0, 2); v2(m_omax, tr, 0, 0);
}
/// A copy of this button that calls the game's function with this number.
static void *copy(void *from, void *to, const char *text, int number)
{
    void *a[] = { from }, *b = il2_call(m_clone, 0, a);
    if (!il2_alive(b)) return 0;
    uint32_t h = il2_hold(b);
    void *go = il2_call(m_goof, b, 0);
    char s[48];
    tr_into(go_transform(go), to);
    snprintf(s, sizeof s, "DoggoLeveling_%s", *text ? text : "Skin");
    set1(m_setname, go, il2_str(s));
    void *click = il2_call(m_click, b, 0), *group = il2_ref(click, f_calls), *list = group ? il2_ref(group, f_list) : 0, *items = list ? il2_ref(list, f_items) : 0, *call = il2_count(items) ? il2_items(items)[0] : 0, *args = call ? il2_ref(call, f_args) : 0;
    if (args) { il2_set(args, f_int, &number); if (f_dirty) il2_set_bool(click, f_dirty, 1); }
    void *tx = part_in(go, t_tmp);
    if (tx) set1(m_text, tx, il2_str(*text ? text : " "));
    can(b, 1);
    b = il2_held(h);
    il2_drop(h);
    return args ? b : 0;
}
static void grid(void *tr, float cell, int across)
{
    void *g = game_part(il2_call(m_goof, tr, 0), t_grid);
    int fixed = 1;
    if (!il2_alive(g)) return;
    v2(m_cell, g, cell, cell); set1(m_cons, g, &fixed); set1(m_ccnt, g, &across);
}
/// A copy of a page with nothing in its list. Its list is its first child.
static void *page(void *like, const char *name)
{
    void *a[] = { il2_call(m_goof, like, 0) }, *go = il2_call(m_clone, 0, a);
    if (!il2_alive(go)) return 0;
    tr_into(go_transform(go), il2_call(m_up, like, 0));
    set1(m_setname, go, il2_str(name));
    go_show(go, 0);
    void *g = kid(go_transform(go), 0);
    for (int i = kids(g) - 1; i >= 0; i--) kill_now(il2_call(m_goof, kid(g, i), 0));
    return go;
}

// ---- the capes and their shapes, from the shop of the mod: a press puts one on, two presses buy it ----

enum { CAPE0 = 3000, SHAPE0 = 4000, CAPEMOST = 64, SHAPEMOST = 24 };      // the numbers of their buttons: 0 = none, then from 1 on
static uint32_t cape_btn[CAPEMOST], shape_btn[SHAPEMOST];
static int buying; static double buy_until;
static void *m_rear, *m_front;
static int sure(int what) { if (buying == what && now_s() < buy_until) { buying = 0; return 1; } buying = what; buy_until = now_s() + 6; sfx_me("beep", .4f); return 0; }
static void cut_of(void *go, int p)
{
    float uv[4];
    void *t = board_cut(p, uv), *ic = child(go_transform(go), "DoggoLeveling_Icon"), *im = ic ? game_part(il2_call(m_goof, ic, 0), t_raw) : 0;
    if (!t || !il2_alive(im)) return;
    set1(m_rtex, im, t); set1(m_ruv, im, uv);
    v2(m_amin, ic, .14f, .22f); v2(m_amax, ic, .86f, .96f); v2(m_omin, ic, 0, 0); v2(m_omax, ic, 0, 0);
}
static void label(uint32_t h, const char *name, int price, int on, int have, int what)
{
    void *b = il2_held(h), *go, *tx, *ic, *im;
    char s[64];
    if (!il2_alive(b)) return;
    green(b, on);
    go = il2_call(m_goof, b, 0);
    if (have) { int i = 0, n = strlen(name) > 5 && !strcmp(name + strlen(name) - 5, " cape") && what < SHAPE0 ? strlen(name) - 5 : strlen(name); for (; i < n && i < 40; i++) s[i] = name[i] >= 'a' && name[i] <= 'z' ? name[i] - 32 : name[i]; s[i] = 0; }
    else if (buying == what && now_s() < buy_until) strcpy(s, "<color=#FFC83C>BUY IT?</color>"); else snprintf(s, sizeof s, "<color=#FFC83C>%s</color>", num(price));
    if ((tx = part_in(go, t_tmp))) set1(m_text, tx, il2_str(s));
    float c[4] = { .55f, .55f, .6f, 1 }, w[4] = { 1, 1, 1, 1 };
    if ((ic = child(go_transform(go), "DoggoLeveling_Icon")) && il2_alive(im = game_part(il2_call(m_goof, ic, 0), t_raw))) set1(m_rcol, im, have ? w : c);
}
static void cape_marks(void)
{
    int worn_ = 0;
    for (int i = 0; i < wear_count && i < CAPEMOST - 1; i++) { if (!wears[i].cape) continue; int on = wear_worn(i); worn_ |= on; if (cape_btn[i + 1]) label(cape_btn[i + 1], wears[i].name, wears[i].price, on, wear_have(i), CAPE0 + i + 1); }
    if (cape_btn[0]) label(cape_btn[0], "None", 0, !worn_, 1, CAPE0);
    for (int i = 0; i <= cloak_count && i < SHAPEMOST; i++) if (shape_btn[i]) label(shape_btn[i], i ? cloaks[i - 1].name : "Normal", i ? cloaks[i - 1].price : 0, cloak_worn() == i, !i || cloak_have(i - 1), SHAPE0 + i);
}
static void cape_press(int n)
{
    int i = n - 1;
    if (!n) { for (int k = 0; k < wear_count; k++) if (wears[k].cape && wear_worn(k)) { wear_use(k); break; } }
    else if (i < wear_count && wears[i].cape && (wear_have(i) || sure(CAPE0 + n))) wear_use(i);
    wear_soon(); cape_marks();
}
static void shape_press(int n)
{
    if (!n || cloak_worn() == n) cloak_use(-1);
    else if (n <= cloak_count && (cloak_have(n - 1) || sure(SHAPE0 + n))) cloak_use(n - 1);
    wear_soon(); cape_marks();
}
static void cape_pages(void *like, void *pg)
{
    void *cp = page(pg, "DoggoLeveling_Capes"), *sp = page(pg, "DoggoLeveling_Shapes");
    memset(cape_btn, 0, sizeof cape_btn); memset(shape_btn, 0, sizeof shape_btn);
    if (!cp || !sp) return;
    pages[2] = il2_hold(cp); pages[3] = il2_hold(sp);
    void *cg = kid(go_transform(cp), 0), *sg = kid(go_transform(sp), 0);
    small_ = 31.5f * .125f;
    for (int i = 0; i <= wear_count && i < CAPEMOST; i++) {
        if (i && (!wears[i - 1].cape || !wear_shown(i - 1))) continue;
        void *b = copy(like, cg, i ? wears[i - 1].name : "NONE", CAPE0 + i), *go;
        if (!b) continue;
        cape_btn[i] = il2_hold(b); go = il2_call(m_goof, b, 0); icon(go, first_icon[BODY], 0);
        if (i) cut_of(go, board_named("cape_", wears[i - 1].id));
    }
    small_ = 48 * .135f;
    for (int i = 0; i <= cloak_count && i < SHAPEMOST; i++) {
        void *b = copy(like, sg, i ? cloaks[i - 1].name : "NORMAL", SHAPE0 + i), *go;
        if (!b) continue;
        shape_btn[i] = il2_hold(b); go = il2_call(m_goof, b, 0); icon(go, first_icon[BODY], 0);
        if (i) cut_of(go, board_named("cloak_", cloaks[i - 1].id));
    }
    grid(cg, 31.5f, 6); grid(sg, 48, 4);
}

static void build(void *m)
{
    static const int icon0[3] = { 0, 20, 40 };
    static const float cells[3] = { 33, 38, 38 };
    void *like = 0, *list = 0;
    memset(buttons, 0, sizeof buttons); memset(pages, 0, sizeof pages);
    for (int k = 0; k < 3; k++) {
        void *g = il2_ref(m, f_btn[k]);
        if (!il2_count(g) || !il2_alive(il2_items(g)[0])) return;
        small_ = cells[k] * .145f;
        if (k == EXTRA && il2_count(g) > 1 && m_gcol) { void *im = game_part(il2_call(m_goof, il2_items(g)[1], 0), t_image), *c = il2_alive(im) ? il2_call(m_gcol, im, 0) : 0; if (c) memcpy(plain, &UNBOX(c, float), sizeof plain); }
        for (int i = 0; i < il2_count(g) && i < 4; i++) if (il2_alive(il2_items(g)[i])) icon(il2_call(m_goof, il2_items(g)[i], 0), icon0[k] + i, 0);
        if (!k) like = il2_items(g)[0];
        list = il2_call(m_up, game_transform(il2_items(g)[0]), 0);
        for (int i = 0; i < most[k]; i++) { void *b = copy(like, list, names[k][i], 1000 + k * 100 + i + 1); if (b) { buttons[k][i] = il2_hold(b); icon(il2_call(m_goof, b, 0), first_icon[k] + i, 0); } }
        grid(list, cells[k], 5);
    }
    void *pg = il2_call(m_up, list, 0), *canvas = il2_call(m_up, pg, 0), *bar = child(canvas, "TopBar");
    if (!bar || kids(bar) < 4) return;
    void *hp = page(pg, "DoggoLeveling_Head"), *bp = page(pg, "DoggoLeveling_Body");
    if (!hp || !bp) return;
    pages[0] = il2_hold(hp); pages[1] = il2_hold(bp);
    void *hg = kid(go_transform(hp), 0), *bg = kid(go_transform(bp), 0), *c[] = { il2_call(m_goof, hg, 0) }, *sg = il2_call(m_clone, 0, c), *st = il2_alive(sg) ? go_transform(sg) : 0;
    small_ = 31.5f * .145f;
    for (int i = 0; i <= NFACE; i++) { void *b = copy(like, hg, i ? names[FACE][i - 1] : "NONE", 1000 + FACE * 100 + i); if (b) { buttons[FACE][i] = il2_hold(b); icon(il2_call(m_goof, b, 0), first_icon[FACE] + i, 0); } }
    small_ = 48 * .145f;
    for (int i = 0; i <= NBODY; i++) { void *b = copy(like, bg, i ? names[BODY][i - 1] : "JACKET", 1000 + BODY * 100 + i); if (b) { buttons[BODY][i] = il2_hold(b); icon(il2_call(m_goof, b, 0), first_icon[BODY] + i, 0); } }
    grid(hg, 31.5f, 6); grid(bg, 48, 4);
    if (st) {
        tr_into(st, go_transform(hp));
        void *at = il2_call(il2_method(il2_class("UnityEngine", "Transform"), "get_localPosition", 0, 0), hg, 0);
        V3 p = at ? UNBOX(at, V3) : (V3){ 0, 0, 0 };
        p.y -= 112;
        set1(m_trpos, st, &p);
        for (int i = 0; i <= NSKIN; i++) { void *b = copy(like, st, "", 1000 + SKIN * 100 + i); if (b) { buttons[SKIN][i] = il2_hold(b); icon(il2_call(m_goof, b, 0), DOT, skins[i]); } }
        grid(st, 31.5f, 6);
    }
    cape_pages(like, pg);
    copy(like, bar, "HEAD", 2000); copy(like, bar, "BODY", 2001); copy(like, bar, "SHAPES", 2003); copy(like, bar, "CAPES", 2002);
    int n = kids(bar);
    for (int i = 0; i < n; i++) {
        void *t = kid(bar, i), *go = il2_call(m_goof, t, 0), *tx = part_in(go, t_tmp), *ic = child(t, "DoggoLeveling_Icon");
        if (ic) kill_now(il2_call(m_goof, ic, 0));
        v2(m_sdel, t, 400.f / n, 30);
        float size = 6.5f;
        unsigned char no = 0;
        int mid = 514;
        if (!tx) continue;
        set1(m_size, tx, &size); set1(m_wrap, tx, &no); set1(m_align, tx, &mid);
        v2(m_omin, game_transform(tx), 0, 0);
    }
    mirror_grow(m, shape(MESHES), shape(MESHES + 1), cloth(NEXTRA + NBODY, .35f));
    marks(); cape_marks();
}
/// One of the game's pages is open again: ours goes.
static void one_page(void)
{
    static const char *const own[] = { "Hair", "Eyes", "Accessories", "Cloak" };
    for (int p = 0; p < PAGES; p++) {
        void *g = il2_held(pages[p]), *canvas;
        if (!il2_alive(g) || !yes(il2_call(m_active, g, 0))) continue;
        canvas = il2_call(m_up, go_transform(g), 0);
        for (int i = 0; i < 4; i++) { void *t = child(canvas, own[i]); if (t && yes(il2_call(m_active, il2_call(m_goof, t, 0), 0))) { go_show(g, 0); break; } }
    }
}
static void show(int which)
{
    static const char *const own[] = { "Hair", "Eyes", "Accessories", "Cloak" };
    void *g = il2_held(pages[which]), *canvas = il2_alive(g) ? il2_call(m_up, go_transform(g), 0) : 0;
    if (!canvas) return;
    for (int i = 0; i < 4; i++) { void *t = child(canvas, own[i]); if (t) go_show(il2_call(m_goof, t, 0), 0); }
    for (int p = 0; p < PAGES; p++) if (il2_alive(il2_held(pages[p]))) go_show(il2_held(pages[p]), p == which);
    void *m = il2_held(menu), *cam = which >= 2 ? m_rear : m_front;      // a cape is on your back: the mirror shows you from behind while you choose one
    if (il2_alive(m) && cam) il2_call(cam, m, 0);
    if (which >= 2) cape_marks();
}

static void (*old_hair)(void *, int, void *), (*old_eyes)(void *, int, void *), (*old_extra)(void *, int, void *), (*old_open)(void *, void *), (*old_commit)(void *, void *);
static void game_own(int kind) { mine[kind] = 0; next = 0; marks(); }
static void on_hair(void *self, int id, void *m)
{
    if (id >= SHAPE0) { shape_press(id - SHAPE0); return; }
    if (id >= CAPE0) { cape_press(id - CAPE0); return; }
    if (id >= 2000) { show(id - 2000 < PAGES ? id - 2000 : 0); return; }
    if (id >= 1000) { int k = (id - 1000) / 100, n = (id - 1000) % 100; if (k == EXTRA && n > 0 && n <= NEXTRA) { worn ^= 1 << (n - 1); mine[k] = lowest(worn, 0, NEXTRA); next = 0; marks(); } else if (k < KINDS && n <= most[k]) { mine[k] = n; next = 0; marks(); } return; }
    old_hair(self, id, m); game_own(HAIR);
}
static void on_eyes(void *self, int id, void *m) { old_eyes(self, id, m); game_own(EYES); }
/// Theirs go on and off too. The game keeps the last one that is on, for who has no mod.
static void on_extra(void *self, int id, void *m)
{
    if (!opening) {
        if (id <= 0) worn = 0;
        else if (id < 4) { worn ^= 1 << (THEIRS + id - 1); if (!(worn >> (THEIRS + id - 1) & 1)) id = lowest(worn, THEIRS, 3); }
    }
    old_extra(self, id, m);
    if (!opening) { mine[EXTRA] = lowest(worn, 0, NEXTRA); next = 0; marks(); }
}
void avatar_undo(void) { saved(); next = 0; marks(); }
static void on_open(void *self, void *m) { opening = 1; old_open(self, m); opening = 0; saved(); next = 0; marks(); }
static void on_commit(void *self, void *m) { old_commit(self, m); for (int i = 0; i < KINDS; i++) if (pr_get(save_[i]) != mine[i]) pr_put(save_[i], mine[i]); if (pr_get("av_extras") != (worn | TOLD)) pr_put("av_extras", worn | TOLD); next = 0; mirror_tell(); }

// ---- start and tick ----

void avatar_init(void)
{
    void *ob = il2_class("UnityEngine", "Object"), *go = il2_class("UnityEngine", "GameObject"), *co = il2_class("UnityEngine", "Component"), *tr = il2_class("UnityEngine", "Transform"), *re = il2_class("UnityEngine", "Renderer"), *smr = il2_class("UnityEngine", "SkinnedMeshRenderer"), *mf = il2_class("UnityEngine", "MeshFilter");
    void *net = il2_class("", "NetworkCosmetics"), *tmp = il2_class("TMPro", "TMP_Text"), *raw = il2_class("UnityEngine.UI", "RawImage"), *gr = il2_class("UnityEngine.UI", "Graphic"), *rt = il2_class("UnityEngine", "RectTransform"), *gl = il2_class("UnityEngine.UI", "GridLayoutGroup"), *bt = il2_class("UnityEngine.UI", "Button"), *sel = il2_class("UnityEngine.UI", "Selectable");
    k_av = il2_class("", "AvatarCustomization"); k_mat = il2_class("UnityEngine", "Material"); k_v3 = il2_class("UnityEngine", "Vector3");
    t_net = klass_type("", "NetworkCosmetics"); t_menu = klass_type("", "AvatarCustomization"); t_filter = klass_type("UnityEngine", "MeshFilter"); t_rend = klass_type("UnityEngine", "MeshRenderer"); t_smr = klass_type("UnityEngine", "SkinnedMeshRenderer"); t_tmp = klass_type("TMPro", "TextMeshProUGUI"); t_raw = klass_type("UnityEngine.UI", "RawImage"); t_rect = klass_type("UnityEngine", "RectTransform"); t_grid = klass_type("UnityEngine.UI", "GridLayoutGroup"); t_image = klass_type("UnityEngine.UI", "Image");
    m_gcol = il2_method(gr, "get_color", 0, 0); m_int = il2_method(il2_class("UnityEngine", "PlayerPrefs"), "GetInt", 2, 0);
    m_fget = il2_method(mf, "get_sharedMesh", 0, 0); m_fset = il2_method(mf, "set_sharedMesh", 1, 0); m_mget = il2_method(re, "get_sharedMaterials", 0, 0); m_mset = il2_method(re, "set_sharedMaterials", 1, 0); m_gmat = il2_method(re, "get_material", 0, 0);
    m_gettex = il2_method(k_mat, "GetTexture", 1, "String"); m_setf = il2_method(k_mat, "SetFloat", 2, "String,Single"); m_name = il2_method(ob, "get_name", 0, 0); m_setname = il2_method(ob, "set_name", 1, 0); m_on = il2_method(re, "get_enabled", 0, 0); m_put = il2_method(re, "set_enabled", 1, 0);
    m_active = il2_method(go, "get_activeSelf", 0, 0); m_goof = il2_method(co, "get_gameObject", 0, 0); m_part = il2_method(co, "GetComponent", 1, "Type"); m_up = il2_method(tr, "get_parent", 0, 0); m_shape = il2_method(il2_class("UnityEngine", "Mesh"), "AddBlendShapeFrame", 5, 0);
    m_sset = il2_method(smr, "set_sharedMesh", 1, 0); m_sw = il2_method(smr, "SetBlendShapeWeight", 2, 0); m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0); m_owner = il2_method(il2_class("Photon.Pun", "PhotonView"), "get_OwnerActorNr", 0, 0);
    m_clone = il2_method(ob, "Instantiate", 1, "Object"); m_now = il2_method(ob, "DestroyImmediate", 1, 0); m_kids = il2_method(tr, "get_childCount", 0, 0); m_kid = il2_method(tr, "GetChild", 1, 0); m_findt = il2_method(tr, "Find", 1, 0); m_last = il2_method(tr, "SetAsLastSibling", 0, 0); m_trpos = il2_method(tr, "set_localPosition", 1, 0);
    m_inkids = il2_method(go, "GetComponentInChildren", 2, "Type,Boolean"); m_glay = il2_method(go, "get_layer", 0, 0); m_laysr = il2_method(go, "set_layer", 1, 0);
    m_text = il2_method(tmp, "set_text", 1, 0); m_size = il2_method(tmp, "set_fontSize", 1, 0); m_wrap = il2_method(tmp, "set_enableWordWrapping", 1, 0); m_align = il2_method(tmp, "set_alignment", 1, 0); m_inter = il2_method(sel, "set_interactable", 1, 0); m_click = il2_method(bt, "get_onClick", 0, 0);
    m_rtex = il2_method(raw, "set_texture", 1, 0); m_ruv = il2_method(raw, "set_uvRect", 1, 0); m_ray = il2_method(gr, "set_raycastTarget", 1, 0); m_rcol = il2_method(gr, "set_color", 1, 0);
    m_amin = il2_method(rt, "set_anchorMin", 1, 0); m_amax = il2_method(rt, "set_anchorMax", 1, 0); m_omin = il2_method(rt, "set_offsetMin", 1, 0); m_omax = il2_method(rt, "set_offsetMax", 1, 0); m_sdel = il2_method(rt, "set_sizeDelta", 1, 0);
    m_cell = il2_method(gl, "set_cellSize", 1, 0); m_cons = il2_method(gl, "set_constraint", 1, 0); m_ccnt = il2_method(gl, "set_constraintCount", 1, 0);
    static const char *const parts[] = { "_hairMesh", "_animeHead", "_accessories" }, *const btn[] = { "_hairStyleButtons", "_eyeStyleButtons", "_accessoryButtons" }, *const now[] = { "_hairStyle", "_eyeStyle", "_accessory" };
    for (int i = 0; i < 3; i++) { f_n[i] = il2_field(net, parts[i]); f_a[i] = il2_field(k_av, parts[i]); f_btn[i] = il2_field(k_av, btn[i]); f_now[i] = il2_field(k_av, now[i]); }
    f_n[3] = il2_field(net, "cloak"); f_c = il2_field(il2_class("", "Cosmetics"), "cloak");
    void *ev = il2_class("UnityEngine.Events", "UnityEventBase"), *pg = il2_class("UnityEngine.Events", "PersistentCallGroup"), *pc = il2_class("UnityEngine.Events", "PersistentCall"), *ac = il2_class("UnityEngine.Events", "ArgumentCache");
    f_calls = il2_field(ev, "m_PersistentCalls"); f_dirty = il2_field(ev, "m_CallsDirty"); f_list = il2_field(pg, "m_Calls"); f_args = il2_field(pc, "m_Arguments"); f_int = il2_field(ac, "m_IntArgument");
    get_weight = (float (*)(void *, int))il2_engine("UnityEngine.SkinnedMeshRenderer::GetBlendShapeWeight");
    ready = files() && m_fget && m_fset && m_mget && m_mset && m_gmat && m_gettex && m_name && m_on && m_put && m_active && m_goof && m_part && m_up && m_shape && m_sset && m_sw && m_view && m_owner && f_n[0] && f_n[1] && f_n[3] && t_filter && t_rend && t_smr;
    int men = k_av && m_clone && m_now && m_kids && m_kid && m_findt && m_inkids && m_text && m_size && m_wrap && m_align && m_inter && m_click && m_rtex && m_ruv && m_ray && m_rcol && m_amin && m_amax && m_omin && m_omax && m_sdel && m_cell && m_cons && m_ccnt && m_glay && m_laysr && m_trpos && m_setname && t_tmp && t_raw && t_rect && t_grid && f_calls && f_list && f_args && f_int && f_btn[0] && f_btn[1] && f_btn[2] && f_a[0] && f_a[1];
    if (!men) k_av = 0;
    say("more avatars: %s", !ready ? "not in this version of the game" : men ? "ready" : "only on others, the customize menu is another one");
    if (k_av) { m_rear = il2_method(k_av, "OnPress_RearCam", 0, 0); m_front = il2_method(k_av, "OnPress_FrontCam", 0, 0); }
    if (ready && k_av) mirror_init();
    ahead_file(avatar_pak, avatar_pak_end - avatar_pak);
}
int avatar_start(void)
{
    if (!ready || !k_av) return 0;
    return mirror_start() + hook(k_av, "OnPress_ChangeHair", 1, on_hair, &old_hair) + hook(k_av, "OnPress_ChangeEyes", 1, on_eyes, &old_eyes) + hook(k_av, "OnPress_ChangeAccessory", 1, on_extra, &old_extra) + hook(k_av, "OnPress_CustomizeAvatar", 0, on_open, &old_open) + hook(k_av, "OnPress_CommitChanges", 0, on_commit, &old_commit);
}
void avatar_tick(void)
{
    if (!ready) return;
    for (int i = 0; i < MANY; i++) if (dolls[i].key) { if (!il2_alive(il2_held(dolls[i].key))) doll_gone(&dolls[i]); else follow(&dolls[i]); }
    if (buying && now_s() > buy_until) { buying = 0; cape_marks(); }
    if (now_s() < next) return;
    next = now_s() + 1;
    if (!was_read) saved();
    void *rig = cosmetics(), *m = il2_held(menu);
    if (!il2_alive(m)) {
        forget_(&menu);
        void *arr = k_av ? all_of(t_menu, 4) : 0;
        m = il2_count(arr) && il2_alive(il2_items(arr)[0]) ? il2_items(arr)[0] : 0;
        if (m) {
            if (!f_items) { void *b = il2_count(il2_ref(m, f_btn[0])) ? il2_items(il2_ref(m, f_btn[0]))[0] : 0, *c = il2_alive(b) ? il2_call(m_click, b, 0) : 0, *g = c ? il2_ref(c, f_calls) : 0, *l = g ? il2_ref(g, f_list) : 0; if (l) f_items = il2_field(il2_class_of(l), "_items"); }
            menu = il2_hold(m);
            mirror_keep(m);
            if (f_items) build(m);
            m = il2_held(menu);
        }
    } else one_page();
    mirror_tick(rig, il2_held(menu));
    void *cl = rig && f_c ? il2_ref(rig, f_c) : 0;
    if (rig || m) dress(rig ? rig : m, mine, worn, 7, m ? il2_ref(m, f_a[0]) : 0, m ? il2_ref(m, f_a[1]) : 0, m ? il2_ref(m, f_a[2]) : 0, il2_alive(cl) ? il2_call(m_up, go_transform(cl), 0) : 0);
    if (!in_room) return;
    int sv[KINDS];
    for (int i = 0; i < KINDS; i++) { int v = pr_get(save_[i]); sv[i] = v > 0 && v <= most[i] ? v : 0; }
    int list = saved_list();
    sv[EXTRA] = lowest(list, 0, NEXTRA);
    publish_int("dgAvX", list | TOLD);
    publish_int("dgAvatar", sv[0] | sv[1] << 5 | sv[2] << 10 | sv[3] << 15 | sv[4] << 20 | sv[5] << 24);
    void *arr = all_of(t_net, 2);
    for (int i = 0; i < il2_count(arr); i++) {
        void *nc = il2_items(arr)[i], *view = il2_alive(nc) ? il2_call(m_view, nc, 0) : 0, *who = il2_alive(view) ? il2_call(m_owner, view, 0) : 0, *c;
        int k = who ? person_of(UNBOX(who, int32_t)) : -1, l[KINDS];
        if (k < 0) continue;
        unsigned v = people[k].avatar;
        for (int j = 0; j < KINDS; j++) { static const int at[KINDS] = { 0, 5, 10, 15, 20, 24 }; int n = v >> at[j] & (j == SKIN ? 15 : 31); l[j] = people[k].mine ? mirror_near() ? mine[j] : sv[j] : n <= most[j] ? n : 0; }
        c = il2_ref(nc, f_n[3]);
        dress(nc, l, people[k].mine ? mirror_near() ? worn : list : people[k].extras & TOLD ? people[k].extras & LIST : -1, -1, il2_ref(nc, f_n[0]), il2_ref(nc, f_n[1]), f_n[2] ? il2_ref(nc, f_n[2]) : 0, il2_alive(c) ? il2_call(m_up, go_transform(c), 0) : 0);
    }
}
