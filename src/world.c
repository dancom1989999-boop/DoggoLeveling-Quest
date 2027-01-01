#include "kit.h"
#include "world.h"
#include "game.h"
#include "menu.h"
#include "models.h"
#include "progress.h"
#include "vec.h"
#include <stdio.h>
#include <string.h>

static void *m_scene, *m_scene_name, *f_body, *f_hand[2], *m_rot, *t_cc, *t_hooks, *m_get, *m_bounds, *m_on, *m_enabled, *m_enable, *m_move, *m_ground, *m_detach, *m_buzz, *f_blade[2], *m_active, *t_rend, *m_child, *m_rbounds;
static void *t_walk, *f_jumping, *f_boost, *m_stop, *m_back[2], *f_drift, *f_speed;
static void *s_killed, *s_grabbed, *s_fall, *s_attached, *s_reel[2], *s_hooked[2], *s_fired[2], *s_force[2], *s_jumpdown, *s_worn[2], *s_empty[2], *m_getchild, *m_kids, *m_objname, *f_scorepopup, *m_score, *t_score;
static void *t_tmp, *m_text, *m_size, *m_align;
static double buzz_ends[2];
static int hooks_off;

void world_init(void)
{
    void *sm = il2_class("UnityEngine.SceneManagement", "SceneManager"), *sc = il2_class("UnityEngine.SceneManagement", "Scene"), *pm = il2_class("", "PlayerManager"), *v = il2_class("", "StaticVariables");
    void *cc = il2_class("UnityEngine", "CharacterController"), *col = il2_class("UnityEngine", "Collider"), *go = il2_class("UnityEngine", "GameObject"), *hk = il2_class("", "GrapplingHook"), *wk = il2_class("", "OVRPlayerController");
    void *beh = il2_class("UnityEngine", "Behaviour"), *tr = il2_class("UnityEngine", "Transform"), *tmp = il2_class("TMPro", "TextMeshPro");
    m_scene = il2_method(sm, "GetActiveScene", 0, 0);
    m_scene_name = il2_method(sc, "get_name", 0, 0);
    f_body = il2_field(pm, "player");
    f_hand[0] = il2_field(pm, "leftHandAnchor"); f_hand[1] = il2_field(pm, "rightHandAnchor");
    f_blade[0] = il2_field(pm, "leftBlade"); f_blade[1] = il2_field(pm, "rightBlade");
    m_rot = il2_method(tr, "get_rotation", 0, 0);
    m_detach = il2_method(tr, "SetParent", 2, "Transform");
    t_cc = il2_held(il2_hold(il2_type(cc)));
    t_hooks = il2_held(il2_hold(il2_type(hk)));
    t_walk = il2_held(il2_hold(il2_type(wk)));
    m_get = il2_method(go, "GetComponent", 1, "Type");
    m_child = il2_method(go, "GetComponentInChildren", 2, "Type");
    m_active = il2_method(go, "get_activeInHierarchy", 0, 0);
    t_rend = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    m_rbounds = il2_method(il2_class("UnityEngine", "Renderer"), "get_bounds", 0, 0);
    m_bounds = il2_method(col, "get_bounds", 0, 0);
    m_on = il2_method(col, "set_enabled", 1, 0);
    m_enabled = il2_method(beh, "get_enabled", 0, 0);
    m_enable = il2_method(beh, "set_enabled", 1, 0);
    m_move = il2_method(cc, "Move", 1, "Vector3");
    m_ground = il2_method(cc, "get_isGrounded", 0, 0);
    m_buzz = il2_method(il2_class("", "OVRInput"), "SetControllerVibration", 3, 0);
    m_stop = il2_method(wk, "Stop", 0, 0);
    m_back[0] = il2_method(hk, "ReturnLeftHook", 0, 0); m_back[1] = il2_method(hk, "ReturnRightHook", 0, 0);
    f_jumping = il2_field(wk, "jumping"); f_boost = il2_field(wk, "boostDirection");
    f_drift = il2_field(hk, "driftForwardAmount"); f_speed = il2_field(hk, "playerTravelSpeed");
    s_killed = il2_field(v, "killed"); s_grabbed = il2_field(v, "grabbed"); s_fall = il2_field(v, "fallSpeed"); s_attached = il2_field(v, "attached"); s_jumpdown = il2_field(v, "airJumpLerpDown");
    s_reel[0] = il2_field(v, "leftReel"); s_reel[1] = il2_field(v, "rightReel");
    s_hooked[0] = il2_field(v, "leftHooked"); s_hooked[1] = il2_field(v, "rightHooked");
    s_fired[0] = il2_field(v, "leftFired"); s_fired[1] = il2_field(v, "rightFired");
    s_worn[0] = il2_field(v, "leftBladeHealth"); s_worn[1] = il2_field(v, "rightBladeHealth"); s_empty[0] = il2_field(v, "leftBladeEmpty"); s_empty[1] = il2_field(v, "rightBladeEmpty");
    m_getchild = il2_method(tr, "GetChild", 1, 0); m_kids = il2_method(tr, "get_childCount", 0, 0); m_objname = il2_method(il2_class("UnityEngine", "Object"), "get_name", 0, 0);
    void *sp = il2_class("", "ScorePopup");
    f_scorepopup = il2_field(pm, "scorePopup"); m_score = il2_method(sp, "DisplayScore", 1, 0); t_score = sp ? il2_held(il2_hold(il2_type(sp))) : 0;
    s_force[0] = il2_field(v, "leftForce"); s_force[1] = il2_field(v, "rightForce");
    t_tmp = il2_held(il2_hold(il2_type(tmp)));
    m_text = il2_method(tmp, "set_text", 1, "String");
    m_size = il2_method(tmp, "set_fontSize", 1, 0);
    m_align = il2_method(tmp, "set_alignment", 1, 0);
}

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
static void *comp(void *go, void *type) { void *a[] = { type }, *c = il2_alive(go) && type ? il2_call(m_get, go, a) : 0; return il2_alive(c) ? c : 0; }
static void *me(void) { void *g = il2_ref(game_player(), f_body); return il2_alive(g) ? g : 0; }
static void set_yes(void *f, int v) { unsigned char b = v != 0; il2_sset(f, &b); }

// Many ask for the level's name in every frame, and the game makes a new String of it each time. While my own frame runs it stays the same.
static int name_known;
void map_frame(int begins) { name_known = 0; if (begins) { map_name(); name_known = 1; } }

const char *map_name(void)
{
    static char s[60];
    if (name_known) return s;
    void *scene = m_scene ? il2_call(m_scene, 0, 0) : 0, *t = scene && m_scene_name ? il2_call(m_scene_name, &UNBOX(scene, char), 0) : 0;      // a Scene is a plain number, not an object
    int n = 0;
    if (il2_is(t, "String")) { const uint16_t *c = (const uint16_t *)((char *)t + 2 * sizeof(void *) + 4); for (; n < UNBOX(t, int32_t) && n < 59; n++) s[n] = (char)c[n]; }
    s[n] = 0;
    return s;
}

void *game_part(void *go, void *type) { return comp(go, type); }
int on_ground(void) { void *cc = comp(me(), t_cc); return cc && yes(il2_call(m_ground, cc, 0)); }
int im_dead(void) { return il2_sbool(s_killed); }
int dead_or_grabbed(void) { return il2_sbool(s_killed) || il2_sbool(s_grabbed); }
int my_place(V3 *at) { void *tr = go_transform(me()); if (!tr) return 0; *at = game_pos(tr); return 1; }

/// How far my feet are below my body's own place.
static float feet(void *cc, V3 at)
{
    void *b = cc && m_bounds ? il2_call(m_bounds, cc, 0) : 0;
    if (!b) return 1;
    struct { V3 mid, half; } s = UNBOX(b, __typeof__(s));
    return clampf(at.y - (s.mid.y - s.half.y), .1f, 3);
}

int teleport(V3 to, int on_feet)
{
    void *go = me(), *tr = go_transform(go), *cc = comp(go, t_cc), *hk = comp(go, t_hooks), *wk = comp(go, t_walk);
    if (!tr || dead_or_grabbed() || !vfine(to)) return 0;
    if (on_feet) to.y += feet(cc, game_pos(tr)) + .05f;
    for (int i = 0; i < 2; i++) if (hk && m_back[i] && (il2_sbool(s_hooked[i]) || il2_sbool(s_fired[i]))) il2_call(m_back[i], hk, 0);          // the game's own way of letting go
    unsigned char no = 0, one = 1;
    void *off[] = { &no }, *on[] = { &one }, *a[] = { &to };
    static void *m_pos;
    if (!m_pos) m_pos = il2_method(il2_class("UnityEngine", "Transform"), "set_position", 1, 0);
    if (cc && m_on) il2_call(m_on, cc, off);                 // or it would put me back
    il2_call(m_pos, tr, a);
    if (cc && m_on) il2_call(m_on, cc, on);
    if (hk) { float z = 0, six = 6; if (f_drift) il2_set(hk, f_drift, &z); if (f_speed) il2_set(hk, f_speed, &six); }
    if (wk) { V3 z = { 0, 0, 0 }; if (m_stop) il2_call(m_stop, wk, 0); if (f_boost) il2_set(wk, f_boost, &z); }
    il2_ssetf(s_fall, 0);
    il2_ssetf(s_jumpdown, 0);
    return 1;
}

void push_me(V3 by)
{
    void *cc = comp(me(), t_cc), *a[] = { &by };
    if (cc && m_move) il2_call(m_move, cc, a);
}

void hooks_drop(void)                                        // the game's own way; new ones can be shot at once
{
    static void *m[2], *f[2];
    static int looked;
    if (!looked) { void *s = il2_class("", "StaticVariables"); f[0] = il2_field(s, "rightFired"); f[1] = il2_field(s, "leftFired"); void *k = il2_class("", "GrapplingHook"); looked = 1; m[0] = il2_method(k, "ReturnRightHook", 0, 0); m[1] = il2_method(k, "ReturnLeftHook", 0, 0); }
    void *hk = comp(me(), t_hooks);
    for (int i = 0; i < 2; i++) if (hk && m[i] && f[i] && il2_sbool(f[i])) il2_call(m[i], hk, 0);
}

void hooks_allowed(int allow)
{
    if (allow && !hooks_off) return;
    void *go = me(), *hk = comp(go, t_hooks);
    if (!hk) { if (allow) hooks_off = 0; return; }
    unsigned char b = allow != 0;
    void *a[] = { &b };
    if (!allow && yes(il2_call(m_enabled, hk, 0))) {
        il2_call(m_enable, hk, a);
        hooks_off = 1;
        if (il2_sbool(s_attached)) { void *p[] = { 0, &b }; b = 1; il2_call(m_detach, go_transform(go), p); }
        set_yes(s_attached, 0);
        set_yes(s_reel[0], 0);
        set_yes(s_reel[1], 0);
    } else if (allow) { il2_ssetf(s_fall, 0); il2_call(m_enable, hk, a); hooks_off = 0; }
}

/// The game's hook script is also what makes you fall. While it is off, this does it. The game moves you 60 times this number each second.
void fall_tick(float dt)
{
    if (!hooks_off) return;
    void *go = me(), *cc = comp(go, t_cc), *wk = comp(go, t_walk);
    if (!cc) return;
    float v = il2_sfloat(s_fall);
    if (wk && il2_bool(wk, f_jumping)) v = 0;
    else if (yes(il2_call(m_ground, cc, 0))) v = -.03f;
    else v = fmaxf(-.35f, fminf(v, 0) - 9.81f / 60 * dt);
    il2_ssetf(s_fall, v);
}

int hand_at(int right, V3 *at, Q4 *turn)
{
    void *tr = il2_ref(game_player(), f_hand[right]), *r;
    if (!il2_alive(tr)) return 0;
    *at = game_pos(tr);
    if (turn) *turn = (r = il2_call(m_rot, tr, 0)) ? UNBOX(r, Q4) : (Q4){ 0, 0, 0, 1 };
    return 1;
}

int trigger(int right) { return !menu_open() && game_button(right ? 0x200000 : 0x2000); }
int grip(int right) { return game_button(right ? 0x400000 : 0x4000); }

void buzz(int right, float strength, float seconds)
{
    float f = .5f;
    int c = right ? 2 : 1;
    void *a[] = { &f, &strength, &c };
    if (m_buzz) il2_call(m_buzz, 0, a);
    buzz_ends[right] = strength > 0 ? now_s() + seconds : 0;
}
void buzz_tick(void) { for (int i = 0; i < 2; i++) if (buzz_ends[i] && now_s() > buzz_ends[i]) buzz(i, 0, 0); }

float blade_force(int right) { return il2_sfloat(s_force[right]); }

int blade_at(int right, V3 *at)
{
    void *b = il2_ref(game_player(), f_blade[right]);
    if (!il2_alive(b) || !yes(il2_call(m_active, b, 0))) return 0;
    unsigned char no = 0;
    void *a[] = { t_rend, &no }, *r = il2_call(m_child, b, a), *box = il2_alive(r) ? il2_call(m_rbounds, r, 0) : 0;
    *at = box ? UNBOX(box, V3) : game_pos(go_transform(b));
    return 1;
}

int blade_power(int right) { float f = blade_force(right); return f > 0 ? (int)fminf(f, 1000000) : 0; }
int blade_edge(int right, V3 at[5])
{
    V3 mid, a, b;
    if (dead_or_grabbed() || (s_empty[right] && il2_sbool(s_empty[right])) || !blade_at(right, &mid)) return 0;
    void *tr = go_transform(il2_ref(game_player(), f_blade[right]));
    V3 root = tr ? game_pos(tr) : mid, half = vmul(vunit(vsub(mid, root)), .5f);
    a = vsub(mid, half); b = vadd(mid, half);
    void *n = tr && m_kids && m_getchild && m_objname ? il2_call(m_kids, tr, 0) : 0;
    if (n && UNBOX(n, int32_t) > 1) {                        // the game itself marks where the blade starts and ends
        int zero = 0, one = 1;
        void *x[] = { &zero }, *y[] = { &one }, *p = il2_call(m_getchild, tr, x), *q = il2_call(m_getchild, tr, y), *pn = p ? il2_call(m_objname, p, 0) : 0, *qn = q ? il2_call(m_objname, q, 0) : 0;
        if (pn && qn && (il2_text_is(pn, "LeftSwordBaseLoc") || il2_text_is(pn, "RightSwordBaseLoc")) && (il2_text_is(qn, "LeftSwordEndLoc") || il2_text_is(qn, "RightSwordEndLoc"))) { a = game_pos(p); b = game_pos(q); }
    }
    for (int i = 0; i < 5; i++) at[i] = vlerp(a, b, i * .25f);
    return 1;
}
int blade_in(int boss, int right)
{
    static double touched[CUT_BOSSES][2];
    double now = now_s();
    int fresh = now - touched[boss][right] > .12;
    if (fresh && blade_power(right) < 1) return 0;
    touched[boss][right] = now;
    return fresh;
}
/// The game's own number for a hit, as for a cut with a blade: for what a thunder spear does.
void blade_number(int force)
{
    void *go = il2_ref(game_player(), f_scorepopup), *c = comp(go, t_score), *a[] = { &force };
    if (c && m_score) il2_call(m_score, c, a); else tell("%d", force);
}
void blade_done(int right, int force, int wear)
{
    if (kit_spear_now) kit_spear_hit = 1;
    if (s_worn[right]) { int left = il2_sint(s_worn[right]) - wear; il2_sset(s_worn[right], &left); }
    buzz(right, .8f, .08f);
    void *go = il2_ref(game_player(), f_scorepopup), *c = comp(go, t_score), *a[] = { &force };
    if (c && m_score) il2_call(m_score, c, a); else tell("%d", force);
}

/// How big the number of a hit is, in percent.
static const short damage_sizes[] = { 100, 50, 75, 125, 150, 200, 300 }, damage_order[] = { 50, 75, 100, 125, 150, 200, 300 };
int damage_size(void) { int k = pr_get("set_damagesize"); return damage_sizes[k < 0 || k > 6 ? 0 : k]; }
void damage_next(void)
{
    int now = 0, k = 0;
    while (now < 6 && damage_order[now] != damage_size()) now++;
    int want = damage_order[(now + 1) % 7];
    while (damage_sizes[k] != want) k++;
    pr_put("set_damagesize", k);
    damage_tick(1);
}
/// Twice a second is enough: every level has a new one.
void damage_tick(int at_once)
{
    static double next;
    static void *f_text;
    static float was;
    static void *who;
    if (!at_once && now_s() < next) return;
    next = now_s() + .5;
    if (!f_text) f_text = il2_field(il2_class("", "ScorePopup"), "popupText");
    void *c = f_text && game_player() ? comp(il2_ref(game_player(), f_scorepopup), t_score) : 0, *text = c ? il2_ref(c, f_text) : 0;
    float want = damage_size() / 100.f;
    if (!il2_alive(text) || (who == text && was == want)) return;
    if (want != 1 || who == text) game_scale(game_transform(text), (V3){ want, want, want });
    who = text; was = want;
}

uint32_t sign(const char *name, V3 at, float yaw, float size)
{
    void *go = game_make(name), *t = go ? game_add(go, t_tmp) : 0;
    if (!il2_alive(t)) return 0;
    int middle = 514;
    void *a[] = { &size }, *b[] = { &middle };
    il2_call(m_size, t, a);
    il2_call(m_align, t, b);
    game_place(game_transform(t), at, qturn(0, yaw, 0));
    return il2_hold(t);
}

void sign_gone(uint32_t h)
{
    static void *m;
    void *t = il2_held(h);
    if (!m) m = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0);
    if (il2_alive(t)) { void *go = il2_call(m, t, 0); if (il2_alive(go)) game_destroy(go); }
    il2_drop(h);
}

void sign_text(uint32_t h, const char *text)
{
    void *t = il2_held(h), *a[] = { il2_str(text) };
    if (il2_alive(t)) il2_call(m_text, t, a);
}

/// Both of my hooks hold on to something: where. 0 = not both.
int hooks_at(V3 *left, V3 *right)
{
    static void *f_hook[2];
    if (!f_hook[0]) { void *hk = il2_class("", "GrapplingHook"); f_hook[0] = il2_field(hk, "leftHook"); f_hook[1] = il2_field(hk, "rightHook"); }
    void *g = comp(me(), t_hooks);
    if (!g || !f_hook[0] || !f_hook[1] || !il2_sbool(s_hooked[0]) || !il2_sbool(s_hooked[1])) return 0;
    void *ta = go_transform(il2_ref(g, f_hook[0])), *tb = go_transform(il2_ref(g, f_hook[1]));
    if (!ta || !tb) return 0;
    *left = game_pos(ta);
    *right = game_pos(tb);
    return 1;
}
