// What all the bosses that come with a flare share: how they get you, how a cut looks and sounds, their voices, their glance, and where they stand when there are several at once.
// The same as BossKit.cs of the PC mod.
#include "kit.h"
#include "air.h"
#include "ape.h"
#include "colossal.h"
#include "rod.h"
#include "ymir.h"
#include "founder.h"
#include "eren.h"
#include "frost.h"
#include "game.h"
#include "jaw.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "quality.h"
#include "records.h"
#include "sfx.h"
#include "vec.h"
#include "ways.h"
#include "progress.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

float kit_left[KITS] = { 1, 1, 1, 1, 1, 1, 1 };

// ---- they get you like one of the game's own bosses (NetworkArmouredTitanController.PlayerCrushed) ----

void kit_kills(const char *words, int boss)
{
    static void *f_net, *t_assign, *t_blades, *m_boss, *m_grabbed;
    if (!f_net) {
        void *as = il2_class("", "NetworkAssign"), *bl = il2_class("", "NetworkBlades");
        f_net = il2_field(il2_class("", "PlayerManager"), "networkPlayer");
        t_assign = as ? il2_held(il2_hold(il2_type(as))) : 0; t_blades = bl ? il2_held(il2_hold(il2_type(bl))) : 0;
        m_boss = il2_method(as, "KilledByBoss", 0, 0); m_grabbed = il2_method(bl, "grabbed", 1, 0);
    }
    if (!frost_hurt_by(words, boss)) return;
    void *me = f_net ? il2_ref(game_player(), f_net) : 0;
    if (!il2_alive(me)) return;
    void *a = t_assign && m_boss ? game_part(me, t_assign) : 0, *b = t_blades && m_grabbed ? game_part(me, t_blades) : 0;
    int side = 1;
    void *s[] = { &side };
    if (il2_alive(a)) il2_call(m_boss, a, 0);                // blood, for everyone
    if (il2_alive(b)) il2_call(m_grabbed, b, s);
}

// ---- a cut ----

int kit_spear_now, kit_spear_hit;
void kit_cut(V3 at, float amount)
{
    if (kit_spear_now && !kit_spear_hit) { kit_spear_hit = 1; blade_number((int)(amount + .5f)); }
    static const char *const cuts[] = { "cut1", "cut2", "cut3", "cut4", "cut5" };
    static double was;
    static int last;
    ape_blood(at, amount > 700 ? 12 : 5);
    if (now_s() - was < .07) return;                         // both blades at once
    was = now_s();
    last = (last + 1 + rand() % 4) % 5;
    sfx(cuts[last], at, .9f, 7, rnd(.88f, 1.1f) * (amount > 700 ? .85f : 1));
}
void kit_dull(V3 at)
{
    static double was;
    if (now_s() - was < .25) return;
    was = now_s();
    sfx("cutdull", at, .5f, 4, rnd(.85f, 1.2f));
}

// ---- voices ----

void kit_hush(Voice *v) { if (v->from) sfx_stop(v->from - 1, v->file[v->what][v->k]); v->from = 0; }
void kit_say(Voice *v, int what, V3 at, float near)
{
    int n = 0;
    while (n < 3 && v->file[what][n]) n++;
    if (!n) return;
    kit_hush(v);
    v->last[what] = n < 2 ? 0 : (v->last[what] + 1 + rand() % (n - 1)) % n;
    v->what = what; v->k = v->last[what];
    v->from = sfx(v->file[what][v->k], at, v->loud[what], near, rnd(.95f, 1.05f)) + 1;
}
void kit_follow(Voice *v, V3 at) { if (v->from) sfx_follow(v->from - 1, v->file[v->what][v->k], at); }

// ---- his glance, his weight and how he takes a blow ----

static V3 ahead(float y) { return (V3){ sinf(y * PI / 180), 0, cosf(y * PI / 180) }; }
static Q4 back(Q4 q) { return (Q4){ -q.x, -q.y, -q.z, q.w }; }
static Q4 about(V3 axis, float degrees) { float a = degrees * PI / 360; axis = vmul(vunit(axis), sinf(a)); return (Q4){ axis.x, axis.y, axis.z, cosf(a) }; }
/// This bone and all that hangs on it turn by q (in the world).
static void turns(KitBone *w, const KitRest *r, int bones, int b, Q4 q)
{
    unsigned char on[128] = { 0 };
    V3 p = w[b].at;
    on[b] = 1;
    w[b].q = qmul(q, w[b].q);
    for (int i = b + 1; i < bones && i < 128; i++) if (r[i].parent >= 0 && on[r[i].parent]) { on[i] = 1; w[i].at = vadd(p, qrot(q, vsub(w[i].at, p))); w[i].q = qmul(q, w[i].q); }
}
void kit_struck(Life *l, float syaw, V3 root, V3 at, float how)
{
    V3 way = qrot(qturn(0, -syaw, 0), vsub(at, root));
    way.y = 0;
    way = vlen(way) < .1f ? (V3){ 0, 0, -1 } : vunit(way);
    l->speed = vadd(l->speed, vmul((V3){ -way.z, 0, way.x }, how));
}
void kit_life(Life *l, KitBone *w, const void *rest, int bones, V3 root, float syaw, int chest, int neck, int head, V3 eyes, float looks, float gives, float slow, float dt)
{
    const KitRest *r = rest;
    if (dt <= 0) return;
    if (!l->known) {
        Q4 q = { 0, 0, 0, 1 };
        for (int b = head; b >= 0; b = r[b].parent) q = qmul(r[b].turn, q);
        l->ahead = qrot(back(q), (V3){ 0, 0, 1 }); l->known = 1; l->was = syaw; l->last = root;
    }
    Q4 home = qturn(0, syaw, 0), away = back(home);
    float turn = angle_to(l->was, syaw) / dt;
    V3 go = vmul(qrot(away, vsub(root, l->last)), 1 / dt);
    l->was = syaw; l->last = root;
    l->lean += (clampf(-turn * .09f, -8, 8) - l->lean) * (1 - expf(-3 * dt / slow));
    float fast = clampf(go.z, -30, 40);
    l->pitch += (clampf((fast - l->spin) * .9f, -9, 9) - l->pitch) * (1 - expf(-5 * dt / slow));
    l->spin += (fast - l->spin) * (1 - expf(-2.5f * dt / slow));
    float stiff = 70 / slow;
    l->speed = vadd(l->speed, vmul(vadd(vmul(l->bend, -stiff), vmul(l->speed, -(stiff * .055f + 2.2f))), dt));
    l->bend = vadd(l->bend, vmul(l->speed, dt));
    if (vlen(l->bend) > 14) l->bend = vmul(vunit(l->bend), 14);
    int low = chest;
    while (r[low].parent > 0) low = r[low].parent;           // the first bone above the hips
    if (gives > 0) turns(w, r, bones, low, qmul(qmul(home, qturn(l->pitch * gives + l->bend.x, 0, l->lean * gives + l->bend.z)), away));
    l->look += clampf(looks - l->look, -dt * 2.2f / slow, dt * 2.2f / slow);
    if (l->look <= 0) { l->up = l->side = 0; return; }
    V3 to = qrot(away, vsub(eyes, w[head].at)), now = qrot(away, qrot(w[head].q, l->ahead));
    float side = angle_to(yaw_of(now), yaw_of(to)), up = (atan2f(now.y, hypotf(now.x, now.z)) - atan2f(to.y, hypotf(to.x, to.z))) * 180 / PI, k = 1 - expf(-5.5f * dt / slow);
    if (fabsf(side) > 115) side = up = 0;                    // behind him
    l->side += (clampf(side, -68, 68) - l->side) * k; l->up += (clampf(up, -48, 38) - l->up) * k;
    static const float part[] = { .18f, .34f, .48f };
    int b[] = { chest, neck, head };
    V3 across = vcross((V3){ 0, 1, 0 }, ahead(syaw + l->side * l->look));
    for (int i = 0; i < 3; i++) turns(w, r, bones, b[i], qmul(about(across, l->up * l->look * part[i]), qturn(0, l->side * l->look * part[i], 0)));
}

// ---- several at once ----

static const float wide[KITS] = { 9, 8, 5, 30, 60, 22, 90 };
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
int kit_is(int i) { return i == KIT_APE ? ape_here() : i == KIT_EREN ? eren_here() : i == KIT_JAW ? jaw_here() : i == KIT_COLOSSAL ? colossal_here() : i == KIT_ROD ? rod_here() : i == KIT_YMIR ? ymir_here() : i == KIT_FOUNDER && founder_here(); }
V3  kit_at(int i) { return i == KIT_APE ? ape_at() : i == KIT_EREN ? eren_at() : i == KIT_JAW ? jaw_at() : i == KIT_COLOSSAL ? colossal_at() : i == KIT_ROD ? rod_at() : i == KIT_YMIR ? ymir_at() : founder_at(); }
int kit_many(void) { return ape_here() + eren_here() + jaw_here() + colossal_here() + rod_here() + ymir_here() + founder_here(); }
const char *const giants[3] = { "Rod Reiss", "Ymir", "Eren" };
int  giant(void) { int g = pr_get("set_giant"); return g < 0 || g > 2 ? 0 : g; }
int  giant_now(void) { return B_GIANTS + giant(); }
void giant_pick(int i) { pr_put("set_giant", i); }
int  giant_here(void) { for (int i = KIT_ROD; i < KITS; i++) if (kit_is(i) || kit_comes(i)) return 1; return 0; }
V3 kit_free(int me, V3 place)
{
    for (int ring = 0; ring < 4; ring++) for (int k = 0; k < (ring ? 12 : 1); k++) {
        V3 p = vadd(place, vmul(ahead(k * 30 + ring * 11), ring * 32));
        int ok = 1;
        for (int i = 0; i < KITS && ok; i++) if (i != me && kit_is(i) && flat(kit_at(i), p) < wide[i] + wide[me] + 8) ok = 0;
        if (!ok) continue;
        if (!ring) return place;
        float y;
        if (ground(vup(p, 30), 90, place.y, &y) && fabsf(y - place.y) < 7 && ways_ground((V3){ p.x, y, p.z })) return (V3){ p.x, y, p.z };
    }
    return place;
}
V3 kit_apart(int me, V3 p, float dt)
{
    for (int i = 0; i < KITS; i++) {
        if (i == me || !kit_is(i) || wide[me] > wide[i] * 2) continue;      // the great one doesn't care
        V3 d = vsub(p, kit_at(i));
        d.y = 0;
        float far = vlen(d), least = (wide[i] + wide[me]) * .8f;
        if (far < least) p = ways_step(p, vadd(p, vmul(far < .1f ? (V3){ 1, 0, 0 } : vmul(d, 1 / far), fminf(9 * dt, least - far))));
    }
    return p;
}

// ---- how they come and how they go ----
// First there are signs of it, 2.7 seconds, for everyone: the light on the ground, arcs, the air that is sucked in. Then the great bolt, and he grows out of the steam.
// When he goes away: steam out of all of him, the bolt, and he shrinks into it. When he is beaten he turns into steam, slowly.
#define SIGNS 2.7f
#define GROWS .55f
#define LEAVES 1.9f
#define FADES 4.5f
#define FLASH 1.2f                                           // so long after he has begun to go
static const float tall[KITS] = { 22, 22, 10, 107, 40, 80, 120 };
static const unsigned light[KITS] = { 0xFFC87800u, 0xFFE89A00u, 0x9ACCFF00u, 0xFF9A5000u, 0xFF602000u, 0xE8E0B000u, 0xFFD0A000u };
static struct { int on, mine; V3 at; double from, next, bolt; } omens[KITS];
static unsigned faint(int i, float a) { return light[i] | (unsigned)(clamp01(a) * 255); }
static void glows(V3 at, float life, float from, float to, unsigned c) { air_add(&(Air){ AIR_GLOW, 1, at, (V3){ 0, 0, 0 }, life, from, to, 0, 0, 0, c }); }
static void spark(V3 at, V3 way, float life, float size, float falls, unsigned c) { air_add(&(Air){ AIR_STAR, 1, at, way, life, size, .03f, 5, .4f, falls, c }); }
/// Lightning out of light: a jagged line of it from the ground up, white inside and with the colour of the boss around it.
static void arc(int which, V3 at, float high, float life)
{
    int n = quality_much(24);
    if (n < 12) n = 12;
    float step = high / n;
    V3 p = at, lean = vmul(rball(), .35f);
    lean.y = 0;
    for (int i = 0; i <= n; i++) {
        float thin = 1 - .55f * i / n;
        glows(p, life, step * 3.4f * thin, step * 2.4f * thin, 0xFFFFFAFFu);
        if (i % 2 == 0) glows(p, life * 1.6f, step * 8 * thin, step * 6 * thin, faint(which, .4f));
        V3 side = vmul(rball(), step * .85f);
        side.y = 0;
        p = vup(vadd(p, vadd(vmul(lean, step), side)), step);
    }
}
static float mixes(float a, float b, float k) { return a + (b - a) * clamp01(k); }
static float share(double a, double b, double t) { return clamp01((float)((t - a) / (b - a))); }
int kit_comes(int which) { for (int i = 0; i < KITS; i++) if (omens[i].on && (which < 0 || which == i)) return 1; return 0; }
static V3 flung;
static V3 around(float r);
#define SLOWS 1.7f
void kit_clear(void) { memset(omens, 0, sizeof omens); flung = (V3){ 0, 0, 0 }; }
/// A great blast: I fly about so many metres, away from there. New hooks work at once: they stop the flight.
void kit_fling(V3 me, V3 from, float metres)
{
    V3 away = vsub(me, from);
    if (inside() || dead_or_grabbed()) return;
    away.y = 0;
    if (vlen(away) < .1f) away = around(1);
    flung = vup(vmul(vunit(away), metres * SLOWS), fminf(26, 8 + metres * .3f));
    hooks_drop();
    buzz(0, 1, .5f); buzz(1, 1, .5f);
}
static void flies(void)
{
    static double last;
    double t = now_s();
    float dt = fminf((float)(t - last), .05f);
    last = t;
    if (vlen(flung) < 1 || inside() || dead_or_grabbed()) { flung = (V3){ 0, 0, 0 }; return; }
    push_me(vmul(flung, dt));
    flung = vmul(flung, expf(-SLOWS * dt));
}
static void signs(int which, V3 at, int mine)
{
    memset(&omens[which], 0, sizeof omens[which]);
    omens[which].on = 1; omens[which].mine = mine; omens[which].at = at; omens[which].from = now_s();
    ape_borrow();
    sfx("bossomen", vup(at, 4), 1, which >= KIT_COLOSSAL ? 260 : 130, which >= KIT_COLOSSAL ? .8f : which == KIT_JAW ? 1.2f : 1);
    tell(which == KIT_FOUNDER ? "The ground is shaking... something enormous is coming!" : which == KIT_YMIR ? "It is getting very quiet..." : which == KIT_COLOSSAL || which == KIT_ROD ? "The air is getting hot... get away!" : which == KIT_JAW ? "Something fast is coming..." : "Something great is coming...");
}
void kit_call(int which, V3 at)
{
    at = kit_free(which, at);
    for (int i = 0; i < KITS; i++) if (omens[i].on && vdist(omens[i].at, at) < wide[which] + wide[i]) at.x += wide[which] + wide[i] + 8;
    float y;
    if (ground(vup(at, 30), 90, at.y, &y)) at.y = y;
    net_msg(1, 0, "kit", "iiv", 0, which, at);
    signs(which, at, 1);
}
void kit_cancel(int which) { if (!omens[which].on) return; omens[which].on = 0; if (am_host) net_msg(1, 0, "kit", "ii", 1, which); }
int kit_message(int from, int host, void **d, int n)
{
    (void)from;
    if (!il2_text_is(d[0], "kit")) return 0;
    if (!host || am_host || n < 3 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Int32")) return 1;
    int op = UNBOX(d[1], int32_t), which = UNBOX(d[2], int32_t);
    if (which < 0 || which >= KITS) return 1;
    if (op == 1) omens[which].on = 0;
    else if (!op && n > 3 && il2_is(d[3], "Vector3") && vfine(UNBOX(d[3], V3)) && !kit_is(which)) signs(which, UNBOX(d[3], V3), 0);
    return 1;
}
static V3 around(float r) { return vmul(ahead(rnd(0, 360)), r); }
void kit_tick(void)
{
    if (!in_room || !game_player()) { kit_clear(); return; }
    flies();
    double now = now_s();
    for (int i = 0; i < KITS; i++) {
        if (!omens[i].on) continue;
        float t = (float)(now - omens[i].from), k = clamp01(t / SIGNS), r = wide[i] * 1.3f, high = tall[i];
        V3 at = omens[i].at;
        if (t > SIGNS + (omens[i].mine ? 0 : 1.2f)) { omens[i].on = 0; if (omens[i].mine && am_host) frost_arrives(i, at); continue; }
        if (t > SIGNS) continue;
        if (now > omens[i].next) {
            omens[i].next = now + .07 / fmaxf(.4f, quality_much(10) / 10.f);
            glows(vup(at, 1), .2f, r * (.8f + 1.6f * k) * rnd(.85f, 1.15f), r * (.8f + 1.6f * k), faint(i, .12f + .4f * k * k));      // the light on the ground
            for (int q = 0; q < 2; q++) {                    // the air is sucked in and goes up
                V3 off = around(r * rnd(1.5f, 3));
                air_smoke(vup(vadd(at, off), rnd(.5f, 3)), vup(vmul(off, -(.7f + 1.1f * k)), 2 + high * .12f * k), r * .45f, 1.1f, 0xC8C0B600u | (unsigned)(60 + 90 * k));
            }
            spark(vup(vadd(at, around(r * rnd(0, 1.6f))), .3f), vup(vmul(rball(), 2), 4 + 14 * k), rnd(.5f, 1.1f), .14f + high * .004f, -2, light[i] | 255);
        }
        if (now > omens[i].bolt) {                           // small arcs, more and more of them
            omens[i].bolt = now + mixes(.5f, .1f, k);
            V3 p = vadd(at, around(r * rnd(.1f, 1.2f)));
            arc(i, p, mixes(.25f, .8f, k) * high * rnd(.6f, 1.2f), .13f);
            glows(vup(p, 1), .16f, r * .9f, r * .3f, faint(i, .55f));
            sfx("sparks", p, .35f + .4f * k, 30, rnd(.8f, 1.5f));
        }
        V3 me;
        if (k > .75f && my_head(&me, 0) && vdist(me, at) < 60) { buzz(0, (k - .75f) * 2, .05f); buzz(1, (k - .75f) * 2, .05f); }
    }
}
/// The great bolt: a flash, a ring that runs over the ground, and a column of steam as high as he is.
void kit_burst(int which, V3 at, float how)
{
    float r = wide[which] * how, high = tall[which] * how;
    V3 mid = vup(at, high * .5f);
    if (!ape_effect(E_LIGHTNING, vup(at, .03f), clampf(high / 6, 2.5f, 12), 6)) arc(which, at, high * 4, .45f);
    for (int i = 0; i < 4; i++) arc(which, vadd(at, around(r * rnd(.4f, 1.3f))), high * rnd(1.6f, 3), rnd(.18f, .4f));
    glows(mid, .35f, high * 3.2f, high * 5, 0xFFFFF4FFu);
    glows(mid, 1.1f, high * 2, high * 3, faint(which, .8f));
    int n = quality_much(24);
    for (int i = 0; i < n; i++) {
        V3 d = ahead(i * 360.f / n + rnd(-7, 7));
        air_smoke(vup(vadd(at, vmul(d, r * .5f)), 1.5f), vup(vmul(d, 18 + r * 2.2f), 1.5f), 5 + r * .7f, 1.7f, i % 3 ? 0xE8E4DEB4u : 0xB4A490B0u);
        air_smoke(vup(vadd(at, vmul(d, r * rnd(.1f, .7f))), high * rnd(.05f, 1)), vup(vmul(d, rnd(2, 6)), high * .18f), 4 + high * .24f, rnd(1.4f, 2.6f), 0xF2EEE8DCu);
        if (i % 2 == 0) spark(vadd(mid, vmul(rball(), r)), vup(vmul(d, rnd(10, 26)), rnd(4, 18)), rnd(.7f, 1.6f), .3f + high * .006f, 9, light[which] | 255);
    }
    ape_torn(at, clampf(r * .12f, .7f, 3.2f));
    sfx("bossarrive", vup(at, 5), 1, which == KIT_COLOSSAL ? 400 : 200, which == KIT_COLOSSAL ? .75f : which == KIT_JAW ? 1.25f : 1);
}
int  kit_new(const Passage *p) { return !p->comes && !p->goes; }
int  kit_going(const Passage *p) { return p->goes > 0; }
int  kit_gone(const Passage *p) { return p->goes > 0 && now_s() > p->goes + LEAVES; }
void kit_come(Passage *p, int which, V3 at) { memset(p, 0, sizeof *p); p->comes = now_s(); kit_burst(which, at, 1); }
void kit_go(Passage *p, int which, V3 at)
{
    if (p->goes > 0) return;
    memset(p, 0, sizeof *p);
    p->goes = now_s();
    ape_borrow();
    sfx("bosssteam", vup(at, tall[which] * .5f), 1, 120, which == KIT_COLOSSAL ? .7f : 1);
}
float kit_size(const Passage *p, float over, float lasts)
{
    double t = now_s();
    if (p->goes > 0) return mixes(1, .02f, share(p->goes + FLASH, p->goes + FLASH + .35, t));
    if (over >= 0) return mixes(1, .9f, share(lasts - FADES, lasts, over));
    float k = p->comes > 0 ? share(p->comes, p->comes + GROWS, t) : 1, u = 1 - k;
    return k >= 1 ? 1 : mixes(.12f, 1, 1 - u * u * u) + sinf(k * PI) * .05f;
}
float kit_sinks(int which, float over, float lasts) { return over < 0 ? 0 : smooth(share(lasts - FADES, lasts, over)) * tall[which] * .16f; }
void kit_steam(Passage *p, int which, const KitBone *w, int bones, V3 at, float over, float lasts)
{
    double t = now_s();
    float much = p->goes > 0 ? t < p->goes + FLASH ? share(p->goes, p->goes + .7, t) : 0 : over >= 0 ? .25f + .75f * share(lasts - FADES - 2, lasts - 1, over) : p->comes > 0 && t < p->comes + 2.6 ? 1 - (float)(t - p->comes) / 2.6f : 0, h = tall[which];
    if (p->goes > 0 && !p->bang && t > p->goes + FLASH) { p->bang = 1; kit_burst(which, at, .75f); }
    if (much <= 0 || t < p->next) return;
    p->next = t + .06 / fmaxf(.4f, quality_much(10) / 10.f);
    for (int n = 0; n < 3; n++) {
        if (rnd(0, 1) > much) continue;
        V3 away = vunit(rball());
        away.y *= .3f;
        air_smoke(vadd(w[rand() % bones].at, vmul(away, h * .05f)), vup(vmul(away, h * .09f), h * .16f), 2.2f + h * .17f, rnd(1.2f, 2.3f), n % 2 ? 0xE2DAD0A8u : 0xF0ECE6C8u);
    }
    if (p->goes > 0 && rnd(0, 1) < .3f) arc(which, vadd(at, around(wide[which] * .7f)), h * rnd(.5f, 1.1f), .12f);
}
