// The mirror of the customize menu: bigger, in a frame, and also in the servers, near where you start. The game has it only alone in the forest.
// So a copy of it, and of the head that you see in it, is kept from there; on a map for more players that copy is put up on a free piece of ground.
// Everybody has his own: nobody else sees it, and it stops nobody. The same as Mirror.cs of the PC mod.
#include "mirror.h"
#include "game.h"
#include "hooks.h"
#include "il2.h"
#include "lists.h"
#include "models.h"
#include "players.h"
#include "progress.h"
#include "vec.h"
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define BIG 1.7f
#define HIGH 1.45f
enum { UNSEEN = 7 };                                         // a layer that your own eyes do not draw, but the mirror does
// In the game's own numbers, under "Cutomizer": the middle of the whole, the way it looks, and the middle of the glass.
static const V3 middle = { -32.549f, 3.484f, -.377f }, front = { .743f, 0, -.669f }, glass = { -32.892f, 3.484f, -.753f };
/// Where he put it himself, in Blender (Mirror places): the floor under its middle, and the way it looks in degrees. In the forest one for the lodge of the better
/// maps and one for the small cabin; these two also for who plays alone.
static const struct { const char *map; V3 at; float yaw; } spots[] = {
    { "TitanForest", { -24.896f, 1.268f, 3.407f }, 180 }, { "TitanForest", { -33.363f, .049f, -.108f }, -47.42f }, { "Training", { 75.012f, 0, -68.05f }, -.83f },
    { "Shiganshina", { -16.03f, 91.15f, 453.31f }, 91.77f }, { "UtgardKeep", { 38.212f, 65.056f, 182.31f }, 180 }, { "CrystalCaves", { 31.894f, 21.027f, 862.42f }, 177.55f } };
static const struct { const char *field, *where, *type; } links[] = {
    { "_leftHook", "GrappleHook Left/Hook", "GrappleHook" }, { "_rightHook", "GrappleHook Right/Hook", "GrappleHook" }, { "_laserPointer", "UIHelpers/LaserPointer", 0 },
    { "_reticle", "OVRCameraRig/TrackingSpace/CenterEyeAnchor/VRCameraUI/Reticle", 0 }, { "_nonInteractMenu", "OVRCameraRig/TrackingSpace/LeftHandAnchor/NonInteractMenu", 0 }, { "_player", "DeathTrigger", "Collider" },
    // the game of the store (v0.5.0) has these in place of the hooks, the reticle and the menu
    { "_reticleLeft", "OVRCameraRig/TrackingSpace/CenterEyeAnchor/VRCameraUI/Reticle/LeftWhiteReticle", "Image" }, { "_reticleRight", "OVRCameraRig/TrackingSpace/CenterEyeAnchor/VRCameraUI/Reticle/RightWhiteReticle", "Image" } };
enum { LINKS = sizeof links / sizeof *links, LASER = 2, PLAYER = 5, DOTS = 6 };

static uint32_t kept, stand, on, eye, menu_part, open_part, head_copy;
static int old_game;                                          // v0.5.0: it keeps your hooks in with the gas, and it puts the pointer out even when your menu is open
static V3 begin_at, at, look, was_at;
static int kind, home_kind;                                   // 1: on free ground, from 2 on: one of his spots
static float size_ = 1;
static unsigned char gas[2];                                 // as it was before I came to the mirror
static int near_, started_call, started, woken, has_start, ready;
static double began, next_look, last_move;
static char level[64];
static void *k_av, *t_av, *t_canvas, *t_cam, *t_btn, *t_col, *f_mirror, *f_head, *f_player, *f_link[LINKS], *t_link[LINKS], *f_nogas[2], *f_canvas, *f_eye, *f_rigmenu, *m_enter, *m_leave, *m_clone, *m_keep, *m_up, *m_rot, *m_root, *m_find, *m_parent, *m_goof, *m_inkids, *m_allkids, *m_layer, *m_world, *m_put, *m_ray, *m_active, *m_click, *m_view, *m_mine, *m_rpc, *m_int, *m_setname, *t_net, *k_obj, *k_int, *k_float, *f_calls, *f_list, *f_target, *f_method, *f_dirty, *m_kid, *m_kids;

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
static void set1(void *m, void *self, void *v) { void *a[] = { v }; if (m && self) il2_call(m, self, a); }
static void *up(void *tr) { void *o = il2_alive(tr) ? il2_call(m_up, tr, 0) : 0; return il2_alive(o) ? o : 0; }
static void *child(void *tr, const char *name) { void *a[] = { il2_str(name) }, *c = il2_alive(tr) ? il2_call(m_find, tr, a) : 0; return il2_alive(c) ? c : 0; }
static void *go_of(void *c) { return il2_alive(c) ? il2_call(m_goof, c, 0) : 0; }
static void under(void *tr, void *parent) { unsigned char no = 0; void *a[] = { parent, &no }; il2_call(m_parent, tr, a); }
static void drop(uint32_t *h) { il2_drop(*h); *h = 0; }
static int is_on(uint32_t h) { void *o = il2_held(h); return il2_alive(o) && yes(il2_call(m_active, o, 0)); }
static int server(void) { return in_room && !strncmp(map_name(), "Multi_", 6); }
/// The menu on my hand is open: it needs the pointer.
static int hand_menu(void) { void *t = il2_alive(il2_held(eye)) ? child(il2_call(m_root, il2_held(eye), 0), links[4].where) : 0, *g = t ? go_of(t) : 0; return il2_alive(g) && yes(il2_call(m_active, g, 0)); }
static int find_eye(void)
{
    if (il2_alive(il2_held(eye))) return 1;
    void *pm = game_player(), *e = pm && f_eye ? il2_ref(pm, f_eye) : 0;
    if (!il2_alive(e)) return 0;
    drop(&eye); eye = il2_hold(go_transform(e));
    return 1;
}
static void clear(void) { if (started_call) { started_call = 0; for (int i = 0; i < 2; i++) if (f_nogas[i]) il2_sset(f_nogas[i], &gas[i]); } drop(&stand); drop(&on); drop(&eye); drop(&menu_part); drop(&open_part); drop(&head_copy); near_ = started = woken = has_start = kind = home_kind = 0; began = now_s(); }

void mirror_keep(void *m)
{
    if (!ready || il2_alive(il2_held(kept)) || m == il2_held(on)) return;
    void *root = up(game_transform(m)), *head = il2_ref(m, f_head), *h = il2_alive(head) ? up(game_transform(head)) : 0, *was = up(h);
    if (!root || up(root) || !h || !was || il2_call(m_root, h, 0) == root) return;
    void *both = game_make("DoggoLeveling_Mirror"), *tr = both ? go_transform(both) : 0;
    if (!tr) return;
    under(root, tr); under(h, tr);                           // together under one: then the copy of the menu knows the copy of the head
    V3 p0 = game_pos(root); void *r0 = il2_call(m_rot, root, 0); Q4 q0 = r0 ? UNBOX(r0, Q4) : qturn(0, 90, 0);
    game_place(root, (V3){ -28.73f, 0, -30.92f }, qturn(0, 90, 0));      // where the game has it, whatever moved it
    void *a[] = { both }, *c = il2_call(m_clone, 0, a);
    game_place(root, p0, q0);
    if (il2_alive(c)) { go_show(c, 0); drop(&kept); kept = il2_hold(c); set1(m_keep, 0, c); set1(m_setname, c, il2_str("DoggoLeveling_MirrorKept")); say("the mirror: kept for the servers"); }
    under(h, was); under(root, 0);
    game_destroy(both);
}

/// Its buttons and the glass grow from the middle, and the glass gets its frame.
void mirror_grow(void *m, void *frame, void *feet, void *wood)
{
    void *root = ready ? up(game_transform(m)) : 0;
    if (!root) return;
    V3 to = vmul(middle, 1 - BIG), big = { BIG, BIG, BIG };
    static const char *const parts[] = { "CustomizeMenu", "AcitvateCanvas" };
    for (int i = 0; i < 2; i++) { void *t = child(root, parts[i]); if (t) { game_scale(t, big); tr_local(t, to); } }
    void *sign_ = child(root, "AcitvateCanvas/Canvas/TopBar");
    if (sign_) tr_local(sign_, vadd(glass, vmul(front, .02f)));
    for (int i = 0; i < 2; i++) {
        void *go = (i ? feet : frame) && wood ? thing(i ? "DoggoLeveling_Feet" : "DoggoLeveling_Frame", root, vadd(to, vmul(glass, BIG)), i ? feet : frame, wood) : 0, *t = go ? go_transform(go) : 0;
        if (t) { tr_turn(t, qturn(0, 132, 0)); game_scale(t, big); }
    }
}

// ---- a place for it ----

static int ray_on(int mask, V3 from, V3 way, float far, float *hit)      // hit: a RaycastHit: place, direction, face, distance...
{
    int no = 1;
    memset(hit, 0, 64);
    void *a[] = { &from, &way, hit, &far, &mask, &no };
    return yes(il2_call(m_ray, 0, a));
}
static int ray(V3 from, V3 way, float far, float *hit) { return ray_on(1 | 1 << 8, from, way, far, hit); }
static int shut(V3 a, V3 b) { float h[16]; V3 d = vsub(b, a), u = vunit(d); return ray(a, u, vlen(d), h) || ray(b, vmul(u, -1), vlen(d), h); }

/// Flat ground and nothing in the way: for the mirror, which is 3.4 metres wide, and for who stands before it.
static int free_(V3 p, V3 f)
{
    V3 s = { f.z * size_, 0, -f.x * size_ }, q[] = { vsub(p, vmul(s, 1.7f)), p, vadd(p, vmul(s, 1.7f)), vsub(vadd(p, vmul(f, 1.3f)), s), vadd(vadd(p, vmul(f, 1.3f)), s), vadd(p, vmul(f, 2.6f)) };
    float high[] = { .5f, 1.4f, 2.6f * size_ };
    float g[16];
    for (int i = 0; i < 6; i++) { q[i].y += 2.2f; if (!ray(q[i], (V3){ 0, -1, 0 }, 3, g) || fabsf(g[1] - p.y) > .28f) return 0; }
    for (int i = 0; i < 3; i++) {
        V3 u = { p.x, p.y + high[i], p.z }, v = vadd(u, vmul(f, 1.3f));
        if (shut(vsub(u, vmul(s, 1.8f)), vadd(u, vmul(s, 1.8f)))) return 0;
        if (i < 2 && (shut(vsub(v, vmul(s, 1.2f)), vadd(v, vmul(s, 1.2f))) || shut(vadd(u, vmul(f, .1f)), vadd(u, vmul(f, 3))))) return 0;
    }
    return 1;
}
/// Not in the way, but where you see it: a wall behind it is good, and five or six metres from where you start.
static int find_place(V3 from, V3 *p, V3 *f)
{
    float best = 1e9f, me[16], g[16], h[16];
    float eye_y = game_pos(il2_held(eye)).y;
    int floor_ = 0;
    for (int i = 0; i < 4 && !floor_; i++) { if (!ray(from, (V3){ 0, -1, 0 }, 6, me)) return 0; floor_ = me[7] > .6f || (i && me[1] < eye_y - .9f); from = (V3){ me[0], me[1] - .05f, me[2] }; }      // not the top of my own body
    if (!floor_) return 0;
    for (int r = 0; r < 7; r++) for (int a = 0; a < 20; a++) for (int b = 0; b < 5; b++) {
        float dist = 4 + r * 1.5f, an = a * 18 * PI / 180, aside = b ? (b + 1) / 2 * .8f * (b % 2 ? -1 : 1) : 0, cost = fabsf(dist - 5.5f) + fabsf(aside) * .6f;
        if (cost >= best) continue;
        V3 d = { sinf(an), 0, cosf(an) }, high = { me[0] + d.x * dist + d.z * aside, me[1] + 2, me[2] + d.z * dist - d.x * aside }, eyes = { me[0], me[1] + 1.6f, me[2] };
        if (!ray(high, (V3){ 0, -1, 0 }, 4, g) || fabsf(g[1] - me[1]) > 1.5f) continue;
        V3 q = { g[0], g[1], g[2] }, mid = { g[0], g[1] + 1.5f, g[2] }, low = { g[0], g[1] + 1.4f, g[2] };
        if (!free_(q, vmul(d, -1)) || ray(eyes, vunit(vsub(mid, eyes)), dist - .2f, h)) continue;
        if (!ray(low, d, 1.6f, h)) cost += 3;
        if (cost < best) { best = cost; *p = q; *f = vmul(d, -1); }
    }
    return best < 1e9f;
}
static Q4 turn_(void) { return qturn(0, yaw_of(look) - yaw_of(front), 0); }
static V3 seat(Q4 q) { return vadd(at, vmul(vsub((V3){ 0, HIGH, 0 }, qrot(q, middle)), size_)); }      // the middle comes over that place, and it looks at where you stand
static void put(void)
{
    void *root = up(game_transform(il2_held(on)));
    if (!root) return;
    game_scale(root, (V3){ size_, size_, size_ });
    Q4 q = turn_();
    game_place(root, seat(q), q);
}
/// His spot for this map: 2 and more, 0 = there is none. The lodge is there when its back wall is.
static int spot(void)
{
    const char *map = map_name();
    float h[16];
    if (!strncmp(map, "Multi_", 6)) map += 6;
    for (int i = 0; i < (int)(sizeof spots / sizeof *spots); i++) {
        if (strcmp(spots[i].map, map)) continue;
        if (!i && !(ray((V3){ -25.5f, 2.9f, -9.4f }, (V3){ 0, 0, 1 }, 3, h) && fabsf(h[2] + 7.55f) < .1f)) return 3;
        return i + 2;
    }
    return 0;
}
static void stand_at(int which)
{
    float g[16];
    at = spots[which - 2].at; look = qrot(qturn(0, spots[which - 2].yaw, 0), (V3){ 0, 0, 1 }); size_ = 1;
    if (ray_on(1 | 1 << 2 | 1 << 8, (V3){ at.x, at.y + 1.2f, at.z }, (V3){ 0, -1, 0 }, 2.2f, g)) at.y = g[1];      // the floor of the game's own map can be a bit higher or lower
}
/// Alone in the forest it is the game's own, with the box that opens it: that is as big as the place before it now, so that you can use your gear beside it.
static void home(void *m)
{
    int k = spot();
    void *tr = game_transform(m), *root = up(tr);
    if (k < 2 || !root) return;
    stand_at(k);
    Q4 q = turn_(), e;
    V3 p = seat(q), me;
    if (k == home_kind && vdist(game_pos(root), p) < .01f) return;
    home_kind = k;
    game_place(root, p, q);
    game_scale(tr, (V3){ 3.6f, 5, 3.6f }); tr_local(tr, vadd(middle, vmul(front, 1.9f)));
    if (my_eyes(&me, &e)) { V3 d = vsub(me, vadd(at, vmul(look, 1.9f))); d.y = 0; if (vlen(d) < 1.8f) return; }
    if (!il2_alive(il2_ref(m, f_link[old_game ? LASER : 0])) || (old_game && find_eye() && hand_menu())) return;
    void *a[] = { il2_ref(m, f_player) };                    // I am not at it any more
    il2_call(m_leave, m, a);
}
static int place(V3 me)
{
    if ((kind = spot())) { stand_at(kind); return 1; }
    kind = 1;
    for (size_ = 1; size_ > .5f; size_ -= .3f) if (find_place(begin_at, &at, &look) || find_place(me, &at, &look)) return 1;
    size_ = 1; kind = 0;
    return 0;
}

// ---- in a server ----

/// The game's own way to open and close it: the pointer, and no hooks while you choose. Afterwards your gas is as it was.
static void call_it(void *m)
{
    void *o = il2_held(on), *a[] = { f_player ? il2_ref(o, f_player) : 0 };
    if (m == m_enter || !started_call) for (int i = 0; i < 2; i++) if (f_nogas[i]) il2_sget(f_nogas[i], &gas[i]);
    il2_call(m, o, a);
    started_call = m == m_enter;
    if (!started_call) for (int i = 0; i < 2; i++) if (f_nogas[i]) il2_sset(f_nogas[i], &gas[i]);
    void *laser = !started_call && old_game && hand_menu() ? il2_ref(o, f_link[LASER]) : 0;
    if (il2_alive(laser)) go_show(laser, 1);
}
static void come(int yes_)
{
    near_ = yes_;
    call_it(yes_ ? m_enter : m_leave);
    if (!yes_ && is_on(menu_part)) { go_show(il2_held(menu_part), 0); if (il2_alive(il2_held(open_part))) go_show(il2_held(open_part), 1); avatar_undo(); }
}
static void away(void)
{
    void *s = il2_held(stand);
    if (il2_alive(il2_held(head_copy))) game_destroy(il2_held(head_copy));
    if (il2_alive(s)) { if (near_) come(0); game_destroy(s); }
    drop(&stand); drop(&on); drop(&head_copy); near_ = started = woken = 0;
}
/// The buttons of the cloaks call the player of the forest: now the one of this level.
static void cloaks(void *root_go, void *rig)
{
    unsigned char all = 1;
    void *a[] = { t_btn, &all };
    uint32_t l = il2_hold(il2_call(m_allkids, root_go, a));
    for (int i = 0; i < il2_count(il2_held(l)); i++) {
        void *b = il2_items(il2_held(l))[i], *click = il2_alive(b) ? il2_call(m_click, b, 0) : 0, *g = click ? il2_ref(click, f_calls) : 0, *ls = g ? il2_ref(g, f_list) : 0, *fi = ls ? il2_field(il2_class_of(ls), "_items") : 0, *it = fi ? il2_ref(ls, fi) : 0;
        for (int k = 0; k < il2_count(it); k++) {
            void *c = il2_items(it)[k], *name = c ? il2_ref(c, f_method) : 0;
            if (name && il2_text_is(name, "OnPress_SelectCloak")) { il2_set(c, f_target, rig); if (f_dirty) il2_set_bool(click, f_dirty, 1); }
        }
    }
    il2_drop(l);
}
static void layer_all(void *tr)
{
    int l = UNSEEN;
    set1(m_layer, go_of(tr), &l);
    void *n = il2_call(m_kids, tr, 0);
    for (int i = 0; i < (n ? UNBOX(n, int32_t) : 0); i++) { void *a[] = { &i }; layer_all(il2_call(m_kid, tr, a)); }
}
static void make(void *rig)
{
    void *a[] = { il2_held(kept) }, *go = il2_call(m_clone, 0, a);
    if (!il2_alive(go)) return;
    drop(&stand); stand = il2_hold(go);
    woken = started = near_ = 0;
    set1(m_setname, go, il2_str("DoggoLeveling_Mirror"));
    unsigned char all = 1;
    void *b[] = { t_av, &all }, *m = il2_call(m_inkids, go, b), *head = il2_alive(m) ? il2_ref(m, f_head) : 0, *top = il2_call(m_root, il2_held(eye), 0);
    if (!il2_alive(head) || !il2_alive(top)) { game_destroy(go); drop(&stand); game_destroy(il2_held(kept)); drop(&kept); say("the mirror in a server: another version of the game"); return; }
    drop(&on); on = il2_hold(m);
    for (int i = 0; i < LINKS; i++) {
        void *t = f_link[i] ? child(top, links[i].where) : 0, *o = !t ? 0 : t_link[i] ? game_part(go_of(t), t_link[i]) : go_of(t);
        if (il2_alive(o)) il2_set(m, f_link[i], o);
    }
    unsigned char no = 0;
    for (int i = 0; i < 2 && old_game; i++) if (!il2_alive(il2_ref(m, f_link[DOTS + i]))) { say("the mirror in a server: no dot %d", i); }
    void *box = game_part(go_of(m), t_col);                  // the game's box for it would fill up your gas
    if (il2_alive(box)) set1(m_put, box, &no);
    void *root = up(game_transform(m)), *mp = child(root, "CustomizeMenu"), *op = child(root, "AcitvateCanvas"), *cam = game_part(go_of(il2_held(eye)), t_cam);
    if (mp) { drop(&menu_part); menu_part = il2_hold(go_of(mp)); go_show(go_of(mp), 0); }
    if (op) { drop(&open_part); open_part = il2_hold(go_of(op)); go_show(go_of(op), 1); }
    void *cv[] = { child(mp, "CustomizeCanvas"), child(op, "Canvas") };
    for (int i = 0; i < 2; i++) { void *c = cv[i] ? game_part(go_of(cv[i]), t_canvas) : 0; if (il2_alive(c) && il2_alive(cam)) set1(m_world, c, cam); }
    if (f_rigmenu) il2_set(rig, f_rigmenu, m);
    cloaks(go_of(root), rig);
    void *h = up(game_transform(head));
    under(h, il2_held(eye)); layer_all(h);
    drop(&head_copy); head_copy = il2_hold(go_of(h)); go_show(go_of(h), 0);
    go_show(go, 1);
    put();
    if (old_game) { void *c = f_canvas ? il2_ref(m, f_canvas) : 0; if (il2_alive(c)) go_show(go_of(c), 0); started = 1; }      // there is nothing to undo there: it only waits for you
    say("the mirror in a server: it stands at %.1f %.1f %.1f, %.0f metres from you", at.x, at.y, at.z, vdist(at, game_pos(il2_held(eye))));
}

void mirror_tick(void *rig, void *there)
{
    if (!ready) return;
    if (strcmp(level, map_name())) { snprintf(level, sizeof level, "%s", map_name()); clear(); }
    if (there && there != il2_held(on)) { home(there); return; }      // this level has the game's own
    void *st = il2_held(stand);
    if (stand && !il2_alive(st)) clear();
    if (!server() || !il2_alive(il2_held(kept)) || !rig) { if (il2_alive(st) && !server()) { away(); clear(); } return; }
    if (!find_eye()) return;
    double t = now_s();
    if (t - began < 4) return;
    V3 me = game_pos(il2_held(eye)), fw = game_forward(il2_held(eye));
    int still = vdist(me, was_at) < 1;
    was_at = me;
    if (!still) last_move = t;
    if (!il2_alive(il2_held(stand))) {
        if (t < next_look || !still) return;
        next_look = t + 3;
        if (!has_start) { begin_at = me; has_start = 1; }
        if (place(me)) make(rig);
        return;
    }
    if (!started) { if (!woken) { woken = 1; return; } started = 1; call_it(m_leave); }      // when it wakes it thinks you stand at it, like in the forest
    V3 d = { me.x - at.x, 0, me.z - at.z };
    float far = vlen(d);
    int side = vdot(d, look) > .2f && fabsf(me.y - at.y) < 3;
    if (!near_) {
        if (far < 3.2f && side && t - last_move > .9 && vdot(fw, look) < -.3f) come(1);      // not while you swing past it
        else if (t > next_look) { next_look = t + 5; if (far > 5 && (kind > 1 ? spot() != kind : !free_(at, look))) { away(); next_look = 0; } return; }      // the map has changed since
    } else if (far > 3.9f || !side) come(0);
    void *hc = il2_held(head_copy);
    if (il2_alive(hc) && is_on(head_copy) != (near_ && is_on(menu_part))) go_show(hc, !is_on(head_copy));
}

int mirror_near(void) { return near_ && il2_alive(il2_held(stand)); }
static int pref(const char *k, int v) { void *a[] = { il2_str(k), &v }, *r = il2_call(m_int, 0, a); return r ? UNBOX(r, int32_t) : v; }
/// What the game tells the others when you join, once more.
void mirror_tell(void)
{
    if (!ready || !server()) return;
    void *arr = all_of(t_net, 2);
    for (int i = 0; i < il2_count(arr); i++) {
        void *view = il2_alive(il2_items(arr)[i]) ? il2_call(m_view, il2_items(arr)[i], 0) : 0;
        if (!il2_alive(view) || !yes(il2_call(m_mine, view, 0))) continue;
        int target = 3, n[3] = { pref("HairStyle", 1), pref("EyeStyle", 0), pref("Accessory", 0) }, cloak = pref("Cloak", 2);      // AllBuffered
        float c[4] = { (float)pref("HairH", 20), (float)pref("HairS", 30), (float)pref("HairV", 30), (float)pref("EyeH", 130) };
        uint32_t v = il2_hold(view), w = il2_hold(il2_array(k_obj, 7));
        for (int k = 0; k < 7; k++) { void *b = k < 3 ? il2_box(k_int, &n[k]) : il2_box(k_float, &c[k - 3]); il2_items(il2_held(w))[k] = b; }
        void *a[] = { il2_str("EditAvatar_RPC"), &target, il2_held(w) };
        il2_call(m_rpc, il2_held(v), a);
        il2_drop(w);
        if (cloak > 0) { w = il2_hold(il2_array(k_obj, 1)); void *b = il2_box(k_int, &cloak); il2_items(il2_held(w))[0] = b; void *e[] = { il2_str("EditCloak_RPC"), &target, il2_held(w) }; il2_call(m_rpc, il2_held(v), e); il2_drop(w); }
        il2_drop(v);
        return;
    }
}

/// From behind: the camera stands four metres from you, not four times its size.
static void (*old_rear)(void *, void *);
static void on_rear(void *self, void *m)
{
    old_rear(self, m);
    void *mir = il2_ref(self, f_mirror);
    int first = 0;
    void *a[] = { &first }, *c = il2_alive(mir) ? il2_call(m_kid, mir, a) : 0;
    if (il2_alive(c)) tr_local(c, (V3){ 0, 0, -4 / BIG });
}

static void *type_(const char *ns, const char *name) { void *k = il2_class(ns, name); return k ? il2_held(il2_hold(il2_type(k))) : 0; }
void mirror_init(void)
{
    void *ob = il2_class("UnityEngine", "Object"), *go = il2_class("UnityEngine", "GameObject"), *co = il2_class("UnityEngine", "Component"), *tr = il2_class("UnityEngine", "Transform"), *view = il2_class("Photon.Pun", "PhotonView"), *sv = il2_class("", "StaticVariables"), *col = il2_class("UnityEngine", "Collider");
    k_av = il2_class("", "AvatarCustomization"); k_obj = il2_class("System", "Object"); k_int = il2_class("System", "Int32"); k_float = il2_class("System", "Single");
    t_av = type_("", "AvatarCustomization"); t_canvas = type_("UnityEngine", "Canvas"); t_cam = type_("UnityEngine", "Camera"); t_btn = type_("UnityEngine.UI", "Button"); t_col = type_("UnityEngine", "BoxCollider"); t_net = type_("", "NetworkCosmetics");
    f_mirror = il2_field(k_av, "_mirror"); f_head = il2_field(k_av, "_animeHead"); f_player = il2_field(k_av, "_player"); f_nogas[0] = il2_field(sv, "outOfLeftGas"); f_nogas[1] = il2_field(sv, "outOfRightGas"); f_eye = il2_field(il2_class("", "PlayerManager"), "centerEyeAnchor"); f_rigmenu = il2_field(il2_class("", "Cosmetics"), "_avatarCustomization");
    for (int i = 0; i < LINKS; i++) { f_link[i] = il2_field(k_av, links[i].field); if (links[i].type) t_link[i] = type_(i == PLAYER ? "UnityEngine" : i >= DOTS ? "UnityEngine.UI" : "", links[i].type); }
    old_game = !f_link[0] && f_link[DOTS] && f_link[DOTS + 1]; f_canvas = il2_field(k_av, "_canvas");
    m_enter = il2_method(k_av, "OnTriggerEnter", 1, 0); m_leave = il2_method(k_av, "OnTriggerExit", 1, 0);
    m_clone = il2_method(ob, "Instantiate", 1, "Object"); m_keep = il2_method(ob, "DontDestroyOnLoad", 1, 0); m_setname = il2_method(ob, "set_name", 1, 0);
    m_up = il2_method(tr, "get_parent", 0, 0); m_root = il2_method(tr, "get_root", 0, 0); m_rot = il2_method(tr, "get_rotation", 0, 0); m_find = il2_method(tr, "Find", 1, 0); m_parent = il2_method(tr, "SetParent", 2, 0); m_kid = il2_method(tr, "GetChild", 1, 0); m_kids = il2_method(tr, "get_childCount", 0, 0);
    m_goof = il2_method(co, "get_gameObject", 0, 0); m_inkids = il2_method(go, "GetComponentInChildren", 2, "Type,Boolean"); m_allkids = il2_method(go, "GetComponentsInChildren", 2, "Type,Boolean"); m_layer = il2_method(go, "set_layer", 1, 0); m_active = il2_method(go, "get_activeSelf", 0, 0);
    m_world = il2_method(il2_class("UnityEngine", "Canvas"), "set_worldCamera", 1, 0); m_put = il2_method(col, "set_enabled", 1, 0);
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32"); m_click = il2_method(il2_class("UnityEngine.UI", "Button"), "get_onClick", 0, 0);
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0); m_mine = il2_method(view, "get_IsMine", 0, 0); m_rpc = il2_method(view, "RPC", 3, "String,RpcTarget"); m_int = il2_method(il2_class("UnityEngine", "PlayerPrefs"), "GetInt", 2, 0);
    void *pc = il2_class("UnityEngine.Events", "PersistentCall"), *ev = il2_class("UnityEngine.Events", "UnityEventBase");
    f_calls = il2_field(ev, "m_PersistentCalls"); f_dirty = il2_field(ev, "m_CallsDirty"); f_list = il2_field(il2_class("UnityEngine.Events", "PersistentCallGroup"), "m_Calls"); f_target = il2_field(pc, "m_Target"); f_method = il2_field(pc, "m_MethodName");
    ready = t_av && t_canvas && t_cam && t_btn && t_col && t_net && f_mirror && f_head && f_player && f_link[LASER] && (f_link[0] || (old_game && t_link[DOTS] && f_canvas)) && f_eye && m_enter && m_leave && m_clone && m_keep && m_up && m_rot && m_root && m_find && m_parent && m_goof && m_inkids && m_allkids && m_layer && m_active && m_world && m_put && m_ray && m_click && m_view && m_mine && m_rpc && m_int && m_setname && m_kid && m_kids && f_calls && f_list && f_target && f_method;
    say("the mirror: %s", ready ? old_game ? "ready, the way of v0.5.0" : "ready" : "as the game has it");
}
int mirror_start(void) { return ready ? hook(k_av, "OnPress_RearCam", 0, on_rear, &old_rear) : 0; }
