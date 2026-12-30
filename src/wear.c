#include "wear.h"
#include "game.h"
#include "models.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include <stdio.h>
#include <string.h>

const Wear wears[] = {
#include "wear.inc"
};
const int wear_count = sizeof wears / sizeof *wears;

static void *k_mat, *t_mesh, *t_net, *t_own, *m_all, *m_get, *m_set, *m_find, *m_view, *m_owner, *m_active;
static void *f_left, *f_right, *f_mats, *f_nleft, *f_nright, *f_nmats, *f_cloak, *f_cmesh, *f_cloaks, *f_spare[8];
static uint32_t made[sizeof wears / sizeof *wears];
static struct { uint32_t rend, old; int look; } on[200];     // what I changed, and how it looked before
static struct { uint32_t cloak; int look; } hidden[24];
static double next;

void wear_init(void)
{
    void *cos = il2_class("", "Cosmetics"), *net = il2_class("", "NetworkCosmetics"), *own = il2_class("", "Blades"), *rend = il2_class("UnityEngine", "Renderer"), *go = il2_class("UnityEngine", "GameObject");
    static const char *const spare[] = { "bladeL1", "bladeL2", "bladeL3", "bladeL4", "bladeR1", "bladeR2", "bladeR3", "bladeR4" };
    k_mat = il2_class("UnityEngine", "Material");
    t_mesh = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    t_net = il2_held(il2_hold(il2_type(net)));
    t_own = il2_held(il2_hold(il2_type(own)));
    m_all = il2_method(go, "GetComponentsInChildren", 2, "Type");
    m_active = il2_method(go, "get_activeSelf", 0, 0);
    m_get = il2_method(rend, "get_sharedMaterials", 0, 0);
    m_set = il2_method(rend, "set_sharedMaterials", 1, 0);
    m_find = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0);
    m_owner = il2_method(il2_class("Photon.Pun", "PhotonView"), "get_OwnerActorNr", 0, 0);
    f_left = il2_field(cos, "leftBlade"); f_right = il2_field(cos, "rightBlade"); f_mats = il2_field(cos, "handleMat");
    f_nleft = il2_field(net, "leftBlade"); f_nright = il2_field(net, "rightBlade"); f_nmats = il2_field(net, "handleMat");
    f_cloak = il2_field(net, "cloak"); f_cmesh = il2_field(net, "cloakMesh"); f_cloaks = il2_field(net, "cloaks");
    for (int i = 0; i < 8; i++) f_spare[i] = il2_field(own, spare[i]);
}

// ---- shop ----

const char *wear_key(int i) { static char k[40]; snprintf(k, sizeof k, "own_%s_%s", wears[i].cape ? "cape" : "blade", wears[i].id); return k; }
int wear_have(int i) { return pr_get(wear_key(i)) == 1; }
static const char *slot(int cape) { return cape ? "wear_cape" : "wear_blade"; }
static int nth(int cape, int k) { for (int i = 0; i < wear_count; i++) if (wears[i].cape == cape && !k--) return i; return -1; }      // numbers count for blades and capes apart
static int number(int i) { int n = 0; for (int k = 0; k <= i; k++) n += wears[k].cape == wears[i].cape; return n; }
static int worn(int cape) { int i = nth(cape, pr_get(slot(cape)) - 1); return pr_get(slot(cape)) > 0 && i >= 0 && wear_have(i) ? i : -1; }
int wear_shown(int i) { return wears[i].price > 0 || wear_have(i); }                                // rewards only when you have them
const char *wear_reward(const char *key) { for (int i = 0; i < wear_count; i++) if (!wears[i].price && !strcmp(wear_key(i), key)) return wears[i].name; return 0; }
int wear_worn(int i) { return worn(wears[i].cape) == i; }

void wear_use(int i)
{
    next = 0;
    if (wear_worn(i)) { pr_put(slot(wears[i].cape), 0); note("Back to your own"); return; }
    if (!wear_have(i)) {
        if (wears[i].price <= 0 || !pr_spend(wears[i].price)) return;
        pr_put(wear_key(i), 1);
        sfx_me("buy", .6f);
        pr_check();
    }
    pr_put(slot(wears[i].cape), number(i));
    if (wears[i].cape) note("You wear the %s. Others with this mod see it on you", wears[i].name); else note("You now use: %s", wears[i].name);
}

// ---- putting it on ----

static void *look_of(int i, void *from)
{
    void *m = il2_held(made[i]);
    if (il2_alive(m)) return m;
    il2_drop(made[i]);
    made[i] = 0;
    void *tex = glow_picture(wears[i].pic, wears[i].glow, wears[i].from);
    m = tex ? material_like(from) : 0;
    if (m) material_picture(m, tex, wears[i].cape ? 0 : tex, 1);
    made[i] = il2_hold(m);
    return m;
}

static int is_mine(void *mat) { for (int i = 0; i < wear_count; i++) if (made[i] && il2_held(made[i]) == mat) return 1; return 0; }

/// look -1: as it was.
static void dress(void *rend, int look, void *from)
{
    int k = -1, free_ = -1;
    if (!il2_alive(rend)) return;
    for (int i = 0; i < 200; i++) { if (!on[i].rend) { if (free_ < 0) free_ = i; } else if (il2_held(on[i].rend) == rend) { k = i; break; } }
    if (look < 0) {
        if (k < 0) return;
        void *old = il2_held(on[k].old), *a[] = { old };
        if (old) il2_call(m_set, rend, a);
        il2_drop(on[k].rend); il2_drop(on[k].old);
        on[k].rend = on[k].old = 0;
        return;
    }
    void *mat = look_of(look, from), *now = mat ? il2_call(m_get, rend, 0) : 0;
    int n = il2_count(now);
    if (!n || il2_items(now)[0] == mat || (k < 0 && free_ < 0)) return;
    if (k < 0) { k = free_; on[k].rend = il2_hold(rend); on[k].old = 0; }
    if (!is_mine(il2_items(now)[0])) { il2_drop(on[k].old); on[k].old = il2_hold(now); }       // also when they just picked another one of the game's
    on[k].look = look;
    void *fresh = il2_array(k_mat, n), *a[] = { fresh };
    if (!fresh) return;
    for (int i = 0; i < n; i++) il2_items(fresh)[i] = mat;
    il2_call(m_set, rend, a);
}

static void blade(void *go, int look, void *mats)
{
    if (!il2_alive(go) || !m_all || il2_count(mats) < 2) return;
    int any = look >= 0;
    for (int i = 0; i < 200 && !any; i++) any = on[i].rend != 0;
    if (!any) return;                                        // nobody has any: nothing to look at
    unsigned char yes = 1;
    void *a[] = { t_mesh, &yes }, *arr = il2_call(m_all, go, a);
    for (int i = 0; i < il2_count(arr); i++) dress(il2_items(arr)[i], look, il2_items(mats)[1]);
}

static void cape(void *nc, int look)
{
    void *cloak = il2_ref(nc, f_cloak), *mesh = il2_ref(nc, f_cmesh), *all = il2_ref(nc, f_cloaks), *from = 0;
    if (!il2_alive(mesh)) return;
    int k = -1, free_ = -1;
    for (int i = 0; i < 24; i++) { void *c = il2_held(hidden[i].cloak); if (c && !il2_alive(c)) { il2_drop(hidden[i].cloak); hidden[i].cloak = 0; } if (!hidden[i].cloak) free_ = i; else if (c == cloak) k = i; }
    if (look < 0) {
        dress(mesh, -1, 0);
        if (k >= 0) { go_show(cloak, 0); il2_drop(hidden[k].cloak); hidden[k].cloak = 0; }
        return;
    }
    for (int i = 0; i < il2_count(all) && !from; i++) if (il2_alive(il2_items(all)[i])) from = il2_items(all)[i];
    if (!from) return;
    void *is = il2_alive(cloak) ? il2_call(m_active, cloak, 0) : 0;
    if (is && !UNBOX(is, unsigned char)) { if (k < 0 && free_ >= 0) hidden[free_].cloak = il2_hold(cloak); go_show(cloak, 1); }      // someone without a cape
    dress(mesh, look, from);
}

void wear_tick(void)
{
    if (now_s() < next) return;
    next = now_s() + 1;
    for (int i = 0; i < 200; i++) if (on[i].rend && !il2_alive(il2_held(on[i].rend))) { il2_drop(on[i].rend); il2_drop(on[i].old); on[i].rend = on[i].old = 0; }
    int b = worn(0), c = worn(1);
    void *rig = cosmetics(), *mats = il2_ref(rig, f_mats);
    if (mats) {
        blade(il2_ref(rig, f_left), b, mats);
        blade(il2_ref(rig, f_right), b, mats);
        void *a[] = { t_own }, *arr = b >= 0 && t_own ? il2_call(m_find, 0, a) : 0, *own = il2_count(arr) ? il2_items(arr)[0] : 0;
        for (int i = 0; i < 8 && own; i++) blade(il2_ref(own, f_spare[i]), b, mats);                     // the spare ones at your hips
    }
    if (!in_room) return;
    publish_int("dgBlade", b >= 0 ? number(b) : 0);
    publish_int("dgCape", c >= 0 ? number(c) : 0);
    void *a[] = { t_net }, *arr = t_net ? il2_call(m_find, 0, a) : 0;
    for (int i = 0; i < il2_count(arr); i++) {
        void *nc = il2_items(arr)[i], *view = il2_alive(nc) ? il2_call(m_view, nc, 0) : 0, *who = il2_alive(view) ? il2_call(m_owner, view, 0) : 0;
        int k = who ? person_of(UNBOX(who, int32_t)) : -1;
        if (k < 0) continue;
        int tb = people[k].mine ? b : people[k].blade > 0 ? nth(0, people[k].blade - 1) : -1, tc = people[k].mine ? c : people[k].cape > 0 ? nth(1, people[k].cape - 1) : -1;
        void *m = il2_ref(nc, f_nmats);
        blade(il2_ref(nc, f_nleft), tb, m);
        blade(il2_ref(nc, f_nright), tb, m);
        cape(nc, tc);
    }
}
