// Titans on our maps, for whoever moves them: the host, or you when you play alone. The game leads them over ground that was baked for its own buildings, so on our maps they ran into
// towers, houses and walls. On PC the engine makes new ground from our shapes (Floor.cs). The game on the headset was built without that part of the engine, and without the one that
// could push a titan aside: there its own walking is switched off while our map stands, and they are led here, over the same shapes (ways.pak, floor.inc), at the speed the game gives them.
// The game goes on telling them where to go, and everybody else sees them as always. Part of forest.c, after all the maps.
#include "breach.h"
#include "mountain.h"
#include "rip.h"
#include "hooks.h"
#include "floor.inc"

#define WK_MANY 60
#define WK_SLIM 2.f                                          // a bigger one does not go through narrow places. The same as SlimMost of Floor.cs
#define WK_BODY 1.2f                                         // half as wide as it is, for a size of 1
typedef struct { uint32_t o, agent; V3 at, goal, aim, corner[6]; int n, i, kind, has; float yaw, size; double plan; } Walker;
typedef struct { void *k, *agent, *quarry, *attack, *stopped, *turn; } WkKind;
static const unsigned char *ways_pak;
static Walker wk[WK_MANY];
static WkKind wk_kind[4];
static int wk_n, wk_holes, wk_bad, wk_next, wk_later;
static char wk_have[12];
static double wk_look, wk_read;
static void *m_wk_speed;
static unsigned char (*old_dest)(void *, V3, void *);

static int wk_of(void *agent) { for (int i = 0; i < wk_n; i++) if (il2_held(wk[i].agent) == agent) return i; return -1; }
/// The game tells a titan where to go. One of mine has no walking of the game's now, and the engine would only complain.
static unsigned char on_dest(void *agent, V3 to, void *m)
{
    int i = wk_n && agent ? wk_of(agent) : -1;
    if (i < 0) return old_dest(agent, to, m);
    if (vfine(to)) { wk[i].goal = to; wk[i].has = 1; }
    return 1;
}
int walk_start(void) { return hook(il2_class("UnityEngine.AI", "NavMeshAgent"), "SetDestination", 1, on_dest, &old_dest); }
int walk_on(void) { return wk_have[0] != 0; }
/// This titan is led by me: its own walking is off, but it is not busy with anything.
int walk_has(void *titan) { for (int i = 0; i < wk_n; i++) if (il2_held(wk[i].o) == titan) return 1; return 0; }
/// Where a boss walks to next on the way there, as the PC asks the engine. 0: no floor here, or the straight way is the last bit.
int walk_corner(V3 from, V3 to, V3 *corner)
{
    V3 c[12];
    int whole, n = walk_on() ? fl_way(from, to, FL_WIDE | (wk_holes ? FL_OUT : 0), c, 12, &whole) : 0;
    for (int i = 0; i < n; i++) if (hypotf(c[i].x - from.x, c[i].z - from.z) > 4) { if (i == n - 1 && whole) return 0; *corner = c[i]; return 1; }
    return 0;
}

/// Titans can walk here. -1: no floor of mine, ask the game.
int walk_ground(V3 p) { V3 on; return walk_on() ? fl_find(p, 3, FL_ALL, &on) >= 0 : -1; }

static const char *wk_want(void)
{
    if (!ways_pak || wk_bad || (in_room && !am_host)) return "";
    if (utgard_up) return utgard_up == 1 ? "keep" : ut_hidden ? "grey" : "";
    if (camp_up) return camp_up == 2 ? "campsmall" : "camp";
    if (up == 2) return "forest";
    if (tm_up && tm_hid && !rip_wall_open()) return tm_which == 2 ? "oldtown" : "town";
    return "";
}
static void wk_enable(void *agent, int on) { unsigned char v = on; void *a[] = { &v }; if (il2_alive(agent)) il2_call(m_agent_set_on, agent, a); }
static void wk_drop(int i) { il2_drop(wk[i].o); il2_drop(wk[i].agent); wk[i] = wk[--wk_n]; }
static void wk_free(void)                                    // the game leads them again, over its own ground
{
    while (wk_n) { void *o = il2_held(wk[0].o), *a = il2_held(wk[0].agent); wk_drop(0); if (il2_alive(o) && il2_alive(a)) wk_enable(a, 1); }
    fl_free();
    wk_have[0] = 0; wk_holes = wk_later = 0;
}
/// The file: "DGFL", how many, then for each its name (12), where it lies, how long it is packed and unpacked.
static void wk_take(const char *name)
{
    const unsigned char *p = ways_pak;
    int32_t n, at[3];
    memcpy(&n, p + 4, 4);
    if (memcmp(p, "DGFL", 4) || n < 1 || n > 40) { wk_bad = 1; return; }
    for (int i = 0; i < n; i++) {
        const unsigned char *h = p + 8 + i * 24;
        if (strncmp((const char *)h, name, 12)) continue;
        memcpy(at, h + 12, 12);
        if (!wk_read) { wk_read = now_s() + .6; ahead_ask(p + at[0], at[1], at[2]); return; }      // unpacked beside the game
        if (now_s() < wk_read) return;
        unsigned char *d = unpacked(p + at[0], at[1], at[2]);
        wk_read = 0;
        int ok = d && fl_read(d, at[2]);
        free(d);
        if (!ok) { wk_bad = 1; say("the ground for titans: %s could not be read", name); return; }
        snprintf(wk_have, sizeof wk_have, "%s", name);
        wk_look = 0;
        return;
    }
    wk_bad = 1;
}

static void wk_init(void)
{
    static const char *const names[] = { "TitanAI_Multi", "CrawlerAIMulti", "TitanAI", "CrawlerAI" };
    for (int i = 0; i < 4; i++) { void *k = il2_class("", names[i]); wk_kind[i] = (WkKind){ k, il2_field(k, "agent"), i < 2 ? il2_field(k, "playerPosTarget") : 0, il2_field(k, "attacking"), il2_field(k, "stopped"), i & 1 ? 0 : il2_field(k, "turnSpeed") }; }
    m_wk_speed = il2_method(il2_class("UnityEngine.AI", "NavMeshAgent"), "get_speed", 0, 0);
}
static void wk_find(void)                                    // new ones, and those that are gone
{
    void *t[WK_MANY];
    int n = game_titans(t, WK_MANY);
    for (int i = wk_n - 1; i >= 0; i--) { void *o = il2_held(wk[i].o); int there = 0; for (int k = 0; k < n; k++) there |= t[k] == o; if (!there || !il2_alive(il2_held(wk[i].agent)) || mountain_is(o)) { if (there && mountain_is(o)) wk_enable(il2_held(wk[i].agent), 1); wk_drop(i); } }
    for (int k = 0; k < n && wk_n < WK_MANY; k++) {
        int kind = -1;
        for (int j = 0; j < 4; j++) if (wk_kind[j].k && il2_class_of(t[k]) == wk_kind[j].k) kind = j;
        void *agent = kind >= 0 && wk_kind[kind].agent ? il2_ref(t[k], wk_kind[kind].agent) : 0, *on = il2_alive(agent) ? il2_call(m_agent_on, agent, 0) : 0;
        if (!on || mountain_is(t[k])) continue;
        int has = wk_of(agent);
        if (!UNBOX(on, unsigned char)) continue;             // mine already, or the game itself has switched it off
        void *tr = game_transform(t[k]), *g = has < 0 && m_agent_goal ? il2_call(m_agent_goal, agent, 0) : 0;
        if (has < 0) {
            Walker *w = &wk[wk_n];
            *w = (Walker){ .o = il2_hold(t[k]), .agent = il2_hold(agent), .kind = kind };
            w->at = w->goal = game_pos(tr); w->yaw = yaw_of(game_forward(tr));
            if (g && vfine(UNBOX(g, V3))) { w->goal = UNBOX(g, V3); w->has = 1; }
            wk_n++;
            V3 on;                                           // a new one begins on a path of the game's, which can lie in a house of ours or outside of the old town. Nobody sees it yet: it gets a good place at once
            if (wk_later && fl_find(w->at, 1.5f, FL_WIDE | FL_SLIM, &on) < 0 && fl_find(w->at, 700, FL_WIDE, &on) >= 0) { w->at = on; game_place(tr, on, qturn(0, w->yaw, 0)); }
        }
        wk_enable(agent, 0);
    }
    wk_later = 1;
    for (int i = 0; i < wk_n; i++) { void *o = il2_held(wk[i].o), *s = m_scale ? il2_call(m_scale, game_transform(o), 0) : 0; wk[i].size = s ? clampf(UNBOX(s, V3).y, .2f, 60) : 2; }
}
static int wk_may(const Walker *w) { return FL_WIDE | (w->size > WK_SLIM ? 0 : FL_SLIM) | (wk_holes ? FL_OUT : 0); }
static void wk_plan(Walker *w, double now)
{
    V3 c[6];
    int whole;
    w->n = fl_way(w->at, w->goal, wk_may(w), c, 6, &whole);
    memcpy(w->corner, c, sizeof c);
    w->i = 0; w->aim = w->goal; w->plan = now + 3 + (rand() & 255) / 200.;
}
static void wk_step(Walker *w, float dt, double now)
{
    void *o = il2_held(w->o), *agent = il2_held(w->agent), *tr = game_transform(o);
    const WkKind *k = &wk_kind[w->kind];
    if (!il2_alive(o) || !il2_alive(agent) || !tr) return;
    w->at = game_pos(tr);
    void *sp = m_wk_speed ? il2_call(m_wk_speed, agent, 0) : 0;
    float speed = sp ? UNBOX(sp, float) : 0;
    int still = k->stopped && il2_bool(o, k->stopped);
    if (k->attack && !still && il2_bool(o, k->attack)) {     // after somebody: as close to him as it can, also when he is on a roof
        void *q = k->quarry ? il2_ref(o, k->quarry) : 0;
        V3 me;
        if (k->quarry ? il2_alive(q) : my_place(&me)) { V3 p = k->quarry ? game_pos(q) : me; if (vfine(p)) { w->goal = p; w->has = 1; } }
    }
    if (!w->has || speed < .02f || (still && !(w->kind & 1))) return;      // a crawler that jumps flies on
    float dx, dz, far;
    float moved = hypotf(w->goal.x - w->aim.x, w->goal.z - w->aim.z), there = w->n ? hypotf(w->corner[w->n - 1].x - w->at.x, w->corner[w->n - 1].z - w->at.z) : 0;
    // a new way: now and then, when the goal has moved (the closer it is, the sooner), and at the last corner that was kept of a long one
    if (now > w->plan || !w->plan || (now > w->plan - 3 && (moved > clampf(hypotf(w->goal.x - w->at.x, w->goal.z - w->at.z) * .15f, 1, 25) || (w->n == 6 && w->i >= 4 && there < 6)))) { if (wk_next <= 0) { if (!w->n) return; } else { wk_next--; wk_plan(w, now); } }
    while (w->i < w->n - 1 && hypotf(w->corner[w->i].x - w->at.x, w->corner[w->i].z - w->at.z) < .6f) w->i++;
    if (w->i >= w->n) return;
    V3 to = w->corner[w->i];
    dx = to.x - w->at.x; dz = to.z - w->at.z; far = hypotf(dx, dz);
    float turn = 100, want = yaw_of((V3){ dx, 0, dz }), left = far;
    if (k->turn) il2_get(o, k->turn, &turn);
    w->yaw = yaw_of(game_forward(tr));
    for (int i = w->i + 1; i < w->n; i++) left += hypotf(w->corner[i].x - w->corner[i - 1].x, w->corner[i].z - w->corner[i - 1].z);
    float off = angle_to(w->yaw, want), yaw = w->yaw;
    if (left < 1.1f && w->i == w->n - 1) return;             // there: the game's own ones stop one metre before
    int hands = titans_hands(o);                             // somebody else turns it now: one of the mad ones
    if (!hands) yaw += clampf(off, -turn * dt, turn * dt);
    float go = fminf(speed * dt * (hands ? 1 : clampf(1.25f - fabsf(off) / 120, .25f, 1)), far);      // first it turns, then it goes: slower as long as it looks elsewhere
    V3 p = w->at, on, aside = { 0, 0, 0 };
    if (far > 1e-3f) { p.x += dx / far * go; p.z += dz / far * go; }
    for (int i = 0; i < wk_n; i++) {                         // not through each other
        const Walker *q = &wk[i];
        float x = p.x - q->at.x, z = p.z - q->at.z, d = hypotf(x, z), room = (w->size + q->size) * WK_BODY * .9f;
        if (q == w || d >= room) continue;
        if (d < .05f) { x = (float)(w - q); z = 1; d = hypotf(x, z); }
        aside.x += x / d * (room - d); aside.z += z / d * (room - d);
    }
    float push = hypotf(aside.x, aside.z), most = 2.5f * dt;
    if (push > most) { aside.x *= most / push; aside.z *= most / push; }
    p.x += aside.x; p.z += aside.z;
    int f = fl_find((V3){ p.x, w->at.y, p.z }, 60, wk_may(w), &on);
    if (f < 0) return;
    float away = hypotf(on.x - p.x, on.z - p.z);
    if (away > .01f) {                                       // pushed off the floor: not further. Or it began in a wall: out of it, at walking speed
        float was = hypotf(on.x - w->at.x, on.z - w->at.z), out_ = fminf(fmaxf(speed, 9) * dt, was);
        if (away < .3f) p = on; else if (was > 1e-3f) { p.x = w->at.x + (on.x - w->at.x) / was * out_; p.z = w->at.z + (on.z - w->at.z) / was * out_; }
    }
    p.y = on.y + .1f - (w->kind & 1 ? 0 : .2f * w->size);    // the game puts the big ones that much deeper
    w->at = p; w->yaw = yaw;
    game_place(tr, p, qturn(0, yaw, 0));
}

static void walk_tick(float dt)
{
    const char *want = wk_want();
    double now = now_s();
    if (wk_have[0] && strcmp(wk_have, want)) wk_free();
    if (!*want) { wk_read = 0; return; }
    if (!wk_kind[0].k) wk_init();
    if (!old_dest || !m_wk_speed || !m_agent_on || !m_agent_set_on) return;      // without the hook they stay the game's
    if (!wk_have[0]) { wk_take(want); return; }
    int holes = !strcmp(wk_have, "town") ? breach_made(0) | breach_made(1) << 1 : 0;
    if (holes != wk_holes) {
        wk_holes = holes;
        fl_open((V3){ 0, 0, 0 }, (V3){ 0, 0, 0 }, 0);
        for (int i = 0; i < 2; i++) if (holes >> i & 1) fl_open(vadd(breach_at(i), vmul(breach_out(i), -32)), vadd(breach_at(i), vmul(breach_out(i), 32)), 1);
    }
    if (now > wk_look) { wk_look = now + .25; wk_find(); }
    wk_next = 1;                                             // not more than one new way in one frame: a long one through the town takes some milliseconds there
    static int first;
    for (int i = 0; i < wk_n; i++) wk_step(&wk[(i + first) % wk_n], fminf(dt, .1f), now);
    first = wk_n ? (first + 1) % wk_n : 0;
}
