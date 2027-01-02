#include "skins.h"
#include "game.h"
#include "models.h"
#include "players.h"
#include "progress.h"
#include "vec.h"
#include <stdio.h>
#include <string.h>

typedef struct { float x, y; } P2;
typedef struct { float x, y, z; } P3;
#define C3(r, g, b) ((Col){ r, g, b })
#define mSin sinf
#define mCos cosf
#define mAtan2 atan2f
#define mSqrt sqrtf
#define mFloor floorf
#define mRound rintf
#define mAbs fabsf
#define mMin fminf
#define mMax fmaxf
#define mClamp01 clamp01
#define mLerp lerpf
#define mRoundToInt(v) ((int)rintf(v))
#define mFloorToInt(v) ((int)floorf(v))
static float mRepeat(float v, float n) { return clampf(v - floorf(v / n) * n, 0, n); }
static Col Rgb(int c) { return C3((c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f); }
static Col Lerp(Col a, Col b, float t) { return C3(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t)); }
static Col Dim(Col a) { return C3(a.r * .5f, a.g * .5f, a.b * .5f); }
static float Len(P2 p) { return sqrtf(p.x * p.x + p.y * p.y); }
static P2 Times(P2 p, float k) { return (P2){ p.x * k, p.y * k }; }
static Col Hsv(float h, float s, float v)
{
    float f = h * 6, k = f - floorf(f), p = v * (1 - s), q = v * (1 - s * k), t = v * (1 - s * (1 - k));
    switch ((int)f % 6) { case 0: return C3(v, t, p); case 1: return C3(q, v, p); case 2: return C3(p, v, t); case 3: return C3(p, q, v); case 4: return C3(t, p, v); }
    return C3(v, p, q);
}
static float fade(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
static float slope(int x, int y, float dx, float dy)
{
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h = (h ^ (h >> 16)) & 7;
    float u = h < 4 ? dx : dy, v = h < 4 ? dy : dx;
    return (h & 1 ? -u : u) + (h & 2 ? -v : v) * .5f;
}
static float mPerlinNoise(float x, float y)
{
    int a = (int)floorf(x), b = (int)floorf(y);
    float dx = x - a, dy = y - b, u = fade(dx), v = fade(dy);
    float n = lerpf(lerpf(slope(a, b, dx, dy), slope(a + 1, b, dx - 1, dy), u), lerpf(slope(a, b + 1, dx, dy - 1), slope(a + 1, b + 1, dx - 1, dy - 1), u), v);
    return clamp01(.5f + n * .7f);
}
static Col Wrap2(float x, float y, int dark, int light)
{
    float band = mRepeat((x + y) * 4, 1);
    return Lerp(Dim(Rgb(dark)), Lerp(Rgb(dark), Rgb(light), sinf(band * PI)), fminf(band, 1 - band) * 10);
}

#include "skins.inc"
const int skin_count = sizeof skins / sizeof *skins;

#define PLAIN_GRIP 8
#define PIXELS 128
static void *k_mat, *t_net, *f_left, *f_right, *f_nmats, *f_nleft, *f_nright, *f_mats, *f_ach, *f_list, *f_unlocked, *f_named, *t_custom;
static void *m_get, *m_set, *m_colour, *m_find, *m_int, *m_float, *m_view, *m_owner, *m_mine, *m_rpc, *k_obj, *k_int, *k_float, *m_custom;
static uint32_t made[128][2], coloured[8], my_avatar;
static double next, avatar_since;
static int ours;
static unsigned earned[4];
static char sent[96];

void skins_init(void)
{
    void *cos = il2_class("", "Cosmetics"), *net = il2_class("", "NetworkCosmetics"), *rend = il2_class("UnityEngine", "Renderer"), *view = il2_class("Photon.Pun", "PhotonView");
    void *ch = il2_class("", "CustomHandles"), *prefs = il2_class("UnityEngine", "PlayerPrefs"), *al = il2_class("", "AchievementsList");
    k_mat = il2_class("UnityEngine", "Material");
    k_obj = il2_class("System", "Object"); k_int = il2_class("System", "Int32"); k_float = il2_class("System", "Single");
    t_net = il2_held(il2_hold(il2_type(net)));
    t_custom = il2_held(il2_hold(il2_type(ch)));
    f_left = il2_field(cos, "leftHandle"); f_right = il2_field(cos, "rightHandle"); f_mats = il2_field(cos, "handleMat"); f_ach = il2_field(cos, "achievements");
    f_nleft = il2_field(net, "leftHandle"); f_nright = il2_field(net, "rightHandle"); f_nmats = il2_field(net, "handleMat");
    f_list = il2_field(il2_class("", "Achievements"), "achievementsList");
    f_unlocked = il2_field(al, "unlocked");
    f_named = il2_field(ch, "customHandles");
    m_custom = il2_method(ch, "CustomHandle", 0, 0);
    m_get = il2_method(rend, "get_sharedMaterials", 0, 0);
    m_set = il2_method(rend, "set_sharedMaterials", 1, 0);
    m_colour = il2_method(k_mat, "set_color", 1, 0);
    m_find = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    m_int = il2_method(prefs, "GetInt", 2, 0);
    m_float = il2_method(prefs, "GetFloat", 2, 0);
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0);
    m_owner = il2_method(view, "get_OwnerActorNr", 0, 0);
    m_mine = il2_method(view, "get_IsMine", 0, 0);
    m_rpc = il2_method(view, "RPC", 3, "String,RpcTarget");
}

// ---- shop ----

int skin_reward(int i) { return skins[i].painted >= 3; }          // can't be bought: the maker of the mod gives it, like some capes
const char *skin_reward_name(const char *key) { for (int i = 0; i < skin_count; i++) if (skin_reward(i) && !strncmp(key, "own_", 4) && !strcmp(key + 4, skins[i].id)) return skins[i].name; return 0; }
static const char *own(int i) { static char k[48]; snprintf(k, sizeof k, "own_%s", skins[i].id); return k; }
int skin_have(int i) { return pr_get(own(i)) == 1 || (earned[i / 32] >> (i % 32) & 1); }
static int worn(int grip) { int i = pr_get(grip ? "wear_grip" : "wear_handle") - 1; return i >= 0 && i < skin_count && skins[i].grip == grip && skin_have(i) ? i : -1; }
int skin_worn(int i) { return worn(skins[i].grip) == i; }
/// The game's own, named ones, wraps and braids 500; our patterns 750; those with a whole picture 1,500.
int skin_price(int i) { const Skin *s = &skins[i]; return skin_reward(i) ? 0 : s->painted ? 1500 : !s->paint || !strncmp(s->id, "wrap_", 5) || !strncmp(s->id, "braid_", 6) ? 500 : 750; }

void skin_use(int i)
{
    next = 0;
    if (skin_worn(i)) { pr_put(skins[i].grip ? "wear_grip" : "wear_handle", 0); note("Back to your own"); return; }
    if (!skin_have(i)) {
        if (skin_reward(i) || !pr_spend(skin_price(i))) return;
        pr_put(own(i), 1);
        pr_check();
    }
    pr_put(skins[i].grip ? "wear_grip" : "wear_handle", i + 1);
    note("You now use: %s", skins[i].name);
}

// ---- looks ----

static int custom(int i) { return i >= 0 && (skins[i].paint || skins[i].painted); }

void skin_pixels(int i, unsigned char *px)
{
    for (int y = 0; y < PIXELS; y++)
        for (int x = 0; x < PIXELS; x++) {
            Col c = skins[i].paint(x / (float)PIXELS, y / (float)PIXELS);
            unsigned char *o = px + (y * PIXELS + x) * 4;
            o[0] = clamp01(c.r) * 255; o[1] = clamp01(c.g) * 255; o[2] = clamp01(c.b) * 255; o[3] = 255;
        }
}

/// Its material. The painted one has a second one, for the grip.
static void *look_of(int i, void *mats, int grip_part)
{
    uint32_t *h = &made[i][grip_part];
    void *m = il2_held(*h), *tex;
    if (il2_alive(m)) return m;
    il2_drop(*h);
    *h = 0;
    int base = skins[i].grip || grip_part ? PLAIN_GRIP : 1;
    if (il2_count(mats) <= base) return 0;
    if (skins[i].painted) tex = picture(skins[i].painted == 4 ? grip_part ? T_CATGRIP : T_CATHANDLE : skins[i].painted == 3 ? grip_part ? T_MILLIONGRIP : T_MILLIONHANDLE : skins[i].painted == 2 ? grip_part ? T_PHILGRIP : T_PHILHANDLE : grip_part ? T_FOXGRIP : T_FOXHANDLE);
    else {
        unsigned char *px = malloc(PIXELS * PIXELS * 4);
        if (!px) return 0;
        skin_pixels(i, px);
        tex = texture_raw(px, PIXELS, PIXELS, 1);
        free(px);
    }
    m = tex ? material_like(il2_items(mats)[base]) : 0;
    if (m) material_picture(m, tex, 0, skins[i].painted ? 1 : 12);
    *h = il2_hold(m);
    return m;
}

/// The left handle holds two materials: the grip and the handle.
static void put(void *renderer, void *grip, void *handle)
{
    void *old = il2_alive(renderer) ? il2_call(m_get, renderer, 0) : 0;
    int n = il2_count(old);
    if (n < 2 || ((!handle || il2_items(old)[1] == handle) && (!grip || il2_items(old)[0] == grip))) return;
    void *fresh = il2_array(k_mat, n), *a[] = { fresh };
    if (!fresh) return;
    for (int i = 0; i < n; i++) il2_items(fresh)[i] = il2_items(old)[i];
    if (grip) il2_items(fresh)[0] = grip;
    if (handle) il2_items(fresh)[1] = handle;
    il2_call(m_set, renderer, a);
}

static int pref(const char *k, int v) { void *a[] = { il2_str(k), &v }, *r = il2_call(m_int, 0, a); return r ? UNBOX(r, int32_t) : v; }
static float preff(const char *k, float v) { void *a[] = { il2_str(k), &v }, *r = il2_call(m_float, 0, a); return r ? UNBOX(r, float) : v; }

static void to_hsv(Col c, float *h, float *s, float *v)
{
    float hi = fmaxf(c.r, fmaxf(c.g, c.b)), lo = fminf(c.r, fminf(c.g, c.b)), d = hi - lo;
    *v = hi;
    *s = hi > 0 ? d / hi : 0;
    *h = d <= 0 ? 0 : hi == c.r ? mRepeat((c.g - c.b) / d / 6, 1) : hi == c.g ? ((c.b - c.r) / d + 2) / 6 : ((c.r - c.g) / d + 4) / 6;
}

static int named_left(int n) { return n * 2 - (n > 11 ? 0 : 1); }

static void mine(int grip, int handle, int g, int m, Col colour, int own_handle)
{
    void *rig = cosmetics(), *mats = il2_ref(rig, f_mats);
    int any = grip >= 0 || handle >= 0;
    void *list = il2_ref(il2_ref(rig, f_ach), f_list);
    for (int i = 0; i < skin_count; i++) {
        int a = skins[i].achievement;
        if (a >= 0 && a < il2_count(list) && f_unlocked && il2_bool(il2_items(list)[a], f_unlocked)) earned[i / 32] |= 1u << (i % 32);
    }
    if (!mats || (!any && !ours) || il2_count(mats) <= PLAIN_GRIP || g < 0 || g >= il2_count(mats) || m >= il2_count(mats)) return;
    void *left = il2_ref(rig, f_left), *right = il2_ref(rig, f_right);
    if ((!any && own_handle == 7) || (handle >= 0 && skins[handle].named)) {
        void *a[] = { t_custom }, *arr = t_custom ? il2_call(m_find, 0, a) : 0, *ch = il2_count(arr) ? il2_items(arr)[0] : 0;
        if (!any) { ours = 0; if (ch) il2_call(m_custom, ch, 0); return; }
        void *list_ = il2_ref(ch, f_named);
        int l = named_left(skins[handle].named);
        if (l + 1 >= il2_count(list_)) return;
        put(left, il2_items(list_)[l], il2_items(list_)[l]);
        put(right, il2_items(list_)[l + 1], il2_items(list_)[l + 1]);
        ours = 1;
        return;
    }
    void *hm, *gm = handle >= 0 && skins[handle].painted ? look_of(handle, mats, 1) : custom(grip) ? look_of(grip, mats, 0) : il2_items(mats)[g];
    if (custom(handle)) hm = look_of(handle, mats, 0);
    else {
        hm = il2_held(coloured[m]);
        if (!il2_alive(hm)) { il2_drop(coloured[m]); hm = material_like(il2_items(mats)[m]); coloured[m] = il2_hold(hm); }
        struct { float r, g, b, a; } c = { colour.r, colour.g, colour.b, 1 };
        void *a[] = { &c };
        if (hm) il2_call(m_colour, hm, a);
    }
    put(left, gm, hm);
    put(right, gm, hm);
    ours = any;
}

/// The game's own message, so everyone sees grips and patterns, with or without a mod.
static void tell_all(void *avatar, void *view, int any, int named, int custom_grip, int g, int m, float h, float s, float v, int own_handle)
{
    if (il2_held(my_avatar) != avatar) {
        if (il2_alive(il2_held(my_avatar))) return;
        il2_drop(my_avatar);
        my_avatar = il2_hold(avatar);
        avatar_since = now_s();
        sent[0] = 0;
    }
    if (now_s() - avatar_since < 2) return;                  // after the game sent my normal look
    char now[96];
    if (named) snprintf(now, sizeof now, "named %d", named);
    else if (any) snprintf(now, sizeof now, "%d %d %d %.3f %.3f %.3f", custom_grip, g, m, h, s, v);
    else now[0] = 0;
    if (!strcmp(now, sent) || (!any && own_handle == 7)) return;
    strcpy(sent, now);
    int target = 3, l = named_left(named), r = l + 1;        // AllBuffered
    void *what = il2_array(k_obj, named ? 2 : 5);
    if (!what) return;
    void *b[5] = { il2_box(k_int, named ? &l : &g), il2_box(k_int, named ? &r : &m), il2_box(k_float, &h), il2_box(k_float, &s), il2_box(k_float, &v) };
    for (int i = 0; i < (named ? 2 : 5); i++) il2_items(what)[i] = b[i];
    void *a[] = { il2_str(named ? "CustomHandle" : "EditHandles"), &target, what };
    il2_call(m_rpc, view, a);
}

void skins_tick(void)
{
    if (now_s() < next) return;
    next = now_s() + 1;
    int grip = worn(1), handle = worn(0), any = grip >= 0 || handle >= 0;
    int named = handle >= 0 ? skins[handle].named : 0;
    if (named) grip = -1;                                    // it covers both
    int own_handle = pref("HandleMatActive", 1), g = grip >= 0 && !custom(grip) ? skins[grip].index : pref("WeaponGrip", PLAIN_GRIP);
    int m = handle >= 0 && !custom(handle) && !named ? skins[handle].index : own_handle >= 1 && own_handle <= 6 ? own_handle : 1;
    float h = preff("HandleH", 0), s = preff("HandleS", 0), v = preff("HandleV", .3f);
    if (custom(handle)) { m = 1; to_hsv(Rgb(skins[handle].colour), &h, &s, &v); }
    mine(grip, handle, g, m, Hsv(mRepeat(h, 1), s, v), own_handle);
    if (!in_room) return;
    publish_int("dgHandle", custom(handle) ? handle + 1 : 0);
    publish_int("dgGrip", custom(grip) ? grip + 1 : 0);
    void *arr = all_of(t_net, 2);
    for (int i = 0; i < il2_count(arr); i++) {
        void *nc = il2_items(arr)[i], *view = il2_alive(nc) ? il2_call(m_view, nc, 0) : 0, *number = il2_alive(view) ? il2_call(m_owner, view, 0) : 0;
        if (!number) continue;
        void *is = il2_call(m_mine, view, 0);
        if (is && UNBOX(is, unsigned char)) tell_all(nc, view, any, named, custom(grip) ? grip + 1 : 0, g, m, h, s, v, own_handle);
        int k = person_of(UNBOX(number, int32_t));
        if (k < 0) continue;
        int th = people[k].handle - 1, tg = people[k].grip - 1;
        if (th >= skin_count || !custom(th) || skins[th].grip) th = -1;
        if (tg >= skin_count || !custom(tg) || !skins[tg].grip) tg = -1;
        void *mats = il2_ref(nc, f_nmats);
        if ((th < 0 && tg < 0) || il2_count(mats) <= PLAIN_GRIP) continue;
        void *hm = th >= 0 ? look_of(th, mats, 0) : 0, *gm = th >= 0 && skins[th].painted ? look_of(th, mats, 1) : tg >= 0 ? look_of(tg, mats, 0) : 0;
        put(il2_ref(nc, f_nleft), gm, hm);
        put(il2_ref(nc, f_nright), gm, hm);
    }
}
