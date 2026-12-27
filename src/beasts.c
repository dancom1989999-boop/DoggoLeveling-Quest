// The Monkey King, the Storm Roc, the Sand Wyrm and the Widow Queen. The host moves the boss, picks its attacks and counts its health.
// Everyone with DoggoLeveling sees it, and every player's own game says whether that player was hit.
// Each has four weak spots that have to be cut first, and then one more that ends the fight.
#include "beasts.h"
#include "frost.h"
#include "game.h"
#include "games.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

enum { A_ARRIVE, A_HURT, A_ROAR, A_1, A_2, A_3, A_4, ACTS };
#define CORE 4
#define SEGS 9
// Monkey King: slam, bananas, leap, spin.  Storm Roc: dive, feathers, lightning, gust.  Sand Wyrm: erupt, spit, circle, sinkhole.  Widow Queen: webs, pounce, stabs, poison.
static const float length[BEASTS][ACTS] = {
    { 6.2f, 2, 2.6f, 2.6f, 3.2f, 2.4f, 1.9f }, { 4, 6, 2, 3.4f, 2.6f, 3.6f, 2.6f }, { 3.8f, 5, 2, 3.8f, 3, 4.2f, 3 }, { 4.5f, 2.2f, 2, 2.4f, 2.4f, 2.6f, 3 } };
typedef struct { char g; float x, y, z, reach; } Spot;       // seen from that part's turning point, in the model's own size
typedef struct {
    const char *name, *stat, *arrives, *guards, *hit, *open, *furious, *got;
    int model, fill;
    float scale, top, pitch, wide, middle;
    const char *groups;
    Spot spot[5];
} Beast;
static const Beast kinds[BEASTS] = {
    { "Monkey King", "monkey", "The Monkey King is coming! Cut the golden rings on his wrists and ankles", "golden rings left: wrists and ankles", "Ring hit!",
      "His crown is open! Cut the red jewel on top of his head", "The Monkey King is furious! Two rings grew back", "The Monkey King got you",
      M_MONKEY, M_FILLGOLD, 6.5f, 19, .8f, 6, 8, "bhlr12t",
      { { 'r', .17f, -.97f, .41f, 2.4f }, { 'l', -.17f, -.97f, .41f, 2.4f }, { '1', .06f, -.71f, .09f, 2.2f }, { '2', -.06f, -.71f, .09f, 2.2f }, { 'h', 0, .7f, .06f, 2 } } },
    { "Storm Roc", "roc", "The Storm Roc is here! Cut its wings, its tail and its crest", "bunches of feathers left: both wings, the tail and the crest", "Feathers hit!",
      "The storm stone on its back is open! Cut it", "The Storm Roc is furious! Its wings healed", "The Storm Roc got you",
      M_ROC, M_FILLSKY, 5, 9, 1.9f, 6, 0, "bhlrt",
      { { 'r', 1.38f, 0, -.1f, 3.4f }, { 'l', -1.38f, 0, -.1f, 3.4f }, { 't', 0, 0, -.5f, 2.6f }, { 'h', 0, .57f, .25f, 2.2f }, { 'b', 0, .52f, -.1f, 2 } } },
    { "Sand Wyrm", "wyrm", "The Sand Wyrm is coming! Cut its four glowing plates when it comes out of the ground", "glowing plates left on its body", "Plate hit!",
      "Its tail is open! Cut the purple stone at the end of it", "The Sand Wyrm is furious! Two plates grew back", "The Sand Wyrm got you",
      M_WYRMHEAD, M_FILLSAND, 2.3f, 8, .6f, 3.2f, 0, "b",
      { { 'b', 0, 0, 0, 3 }, { 'b', 0, 0, 0, 3 }, { 'b', 0, 0, 0, 3 }, { 'b', 0, 0, 0, 3 }, { 'b', 0, 0, -2.3f, 2.4f } } },
    { "Widow Queen", "widow", "The Widow Queen is coming down! Cut her four legs with the red bands", "legs with a red band left", "Leg hit!",
      "The red mark on her back is open! Cut it", "The Widow Queen is furious! Two legs grew back, and she calls her brood", "The Widow Queen got you",
      M_SPIDER, M_FILLRED, 4.5f, 10, 1.4f, 5, 4, "b1234uvfg",
      { { '1', .475f, .425f, .337f, 2.4f }, { '2', -.475f, .425f, .337f, 2.4f }, { '3', .475f, .425f, .157f, 2.4f }, { '4', -.475f, .425f, .157f, 2.4f }, { 'b', 0, 1.6f, -.88f, 2.2f } } },
};
#define K (&kinds[kind])

static int kind, on, health[5], had[5], helped[24], helped_n, act = -1, cues, seq, last_act = -1, raged, target = -1, want = -1, shown_legs[4], seg_model[SEGS];
static V3 pos, shown, aim, home, from, flat = { 0, 0, 1 }, trail[160];
static int trail_n;
static float yaw, facing, strength = 1, orbit, stride, gy, moved;
static double born, act_at, heard, next_send, next_full, next_attack, next_target, dying, quiet, safe_until, slow_until, next_cut[2], next_thrown, next_dust, next_ground, next_step;
static uint32_t root, part[10], bar, fill, seg[SEGS], rs;
static void *f_scene, *m_reset;

// ---- small helpers ----

static float rr(void) { rs = rs * 1103515245u + 12345u; return (rs >> 16 & 0x7fff) / 32768.f; }          // the same numbers on every machine
static void seed(int n) { rs = (uint32_t)(seq * 7919 + act * 104729 + n * 31337 + 12345); }
static V3 around(V3 p, float least, float most) { float a = rr() * 2 * PI, d = least + rr() * (most - least); return (V3){ p.x + sinf(a) * d, p.y, p.z + cosf(a) * d }; }
static float hdist(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static V3 ahead(float turn) { return qrot(qturn(0, turn, 0), (V3){ 0, 0, 1 }); }
float floor_at(V3 p, float near) { float y; return ground((V3){ p.x, near + 40, p.z }, 120, near, &y) ? y : near; }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static int most(int i) { return (int)((i == CORE ? 9000 : 1500) * strength + .5f); }
static int guards_left(void) { int n = 0; for (int i = 0; i < CORE; i++) n += health[i] > 0; return n; }
static int alive(void) { return on && il2_alive(il2_held(root)); }
int beasts_here(void) { return on; }
V3  beasts_at(void) { return shown; }
const char *beasts_name(int which) { return kinds[which].name; }
float beasts_slow(void) { return now_s() < slow_until ? .4f : 1; }
static void *P(char g) { const char *p = strchr(K->groups, g); return p ? go_transform(il2_held(part[p - K->groups])) : 0; }
static void turn(char g, float x, float y, float z) { void *tr = P(g); if (tr) tr_turn(tr, qturn(x, y, z)); }
static int cue(int n, float when) { if (now_s() - act_at < when || cues & 1 << n) return 0; cues |= 1 << n; seed(n); return 1; }

void beasts_init(void)
{
    f_scene = il2_field(il2_class("", "PlayerManager"), "loadCurrentScene");
    m_reset = il2_method(il2_class("", "LoadCurrentScene"), "ResetPlayer", 0, 0);
}

const char *beasts_status(void)
{
    static char s[160];
    int n = guards_left();
    if (n) snprintf(s, sizeof s, "%s: %d %s", K->name, n, K->guards);
    else snprintf(s, sizeof s, "%s: the last weak spot is open! %d%% health left", K->name, health[CORE] * 100 / (most(CORE) > 0 ? most(CORE) : 1));
    return s;
}

// ---- dust, leaves and sparks ----

typedef struct { uint32_t go; V3 at, way; double born, ends; float size, grow; int falls; } Bit;
static Bit bits[56];
void beast_bit(int model, V3 where, V3 way, float time, float size, float grow, int falls)
{
    for (int i = 0; i < 56; i++) {
        if (bits[i].go) continue;
        void *go = simple_thing(model);
        if (!go) return;
        bits[i] = (Bit){ il2_hold(go), where, way, now_s(), now_s() + time, size, grow, falls };
        game_place(go_transform(go), where, qturn(rnd(0, 360), rnd(0, 360), 0));
        game_scale(go_transform(go), (V3){ size, size, size });
        return;
    }
}
static void burst(int model, V3 p, int n, float speed, float size) { for (int i = 0; i < n; i++) beast_bit(model, vadd(p, rball()), vup(vmul(rball(), speed), speed * .5f), 1.4f, rnd(.5f, 1) * size, .02f, 1); }
static void dust(V3 p, float size) { beast_bit(M_BDUST, p, (V3){ 0, .8f, 0 }, .9f, size * .5f, size, 0); }
static void bits_tick(float dt)
{
    double now = now_s();
    for (int i = 0; i < 56; i++) {
        Bit *b = &bits[i];
        if (!b->go) continue;
        void *tr = go_transform(il2_held(b->go));
        if (!tr || now > b->ends) { drop(&b->go); continue; }
        if (b->falls) b->way.y -= 14 * dt;
        b->at = vadd(b->at, vmul(b->way, dt));
        float life = (float)((now - b->born) / (b->ends - b->born)), s = b->falls ? b->size * (1 - life * .6f) : b->size + b->grow * life;
        game_scale(tr, (V3){ s, s, s });
        tr_local(tr, b->at);
    }
}

// ---- being hit ----

static void hurt_me(int fx)
{
    void *pm = game_player(), *scene = il2_ref(pm, f_scene);
    if (fx == 2) { dungeon_hit_me(); return; }
    if (inside() || dead_or_grabbed()) return;
    if (fx == 1) { if (now_s() > slow_until) tell("You are stuck in a web! You can hardly move"); slow_until = now_s() + 6; return; }
    if (now_s() < safe_until || !on || !il2_alive(scene)) return;
    safe_until = now_s() + 8;
    tell("%s", K->got);
    il2_call(m_reset, scene, 0);
}

// ---- dangers: trees that shoot up, things that fly and burst, rings on the ground, and places you must leave ----

typedef struct { int type, model, mark_model, fx, phase; uint32_t go, mark; V3 a, b, s; double t0, t1, t2; float r, h; } Hz;
static Hz hz[48];
void hazard(int type, int model, V3 a, V3 b, double t0, double t1, double t2, float r, float h, V3 scale, int mark, int fx)
{
    for (int i = 0; i < 48; i++) if (!hz[i].type) { hz[i] = (Hz){ type, model, mark, fx, 0, 0, 0, a, b, scale, t0, t1, t2, r, h }; return; }
}
void hazards_clear(void) { for (int i = 0; i < 48; i++) { drop(&hz[i].go); drop(&hz[i].mark); hz[i].type = H_NONE; } }
static int trees(void) { int n = 0; for (int i = 0; i < 48; i++) n += hz[i].type == H_TREE && now_s() < hz[i].t2; return n; }
static int nearest_tree(V3 p)
{
    int best = -1;
    for (int i = 0; i < 48; i++) if (hz[i].type == H_TREE && now_s() > hz[i].t1 + 1 && now_s() < hz[i].t2 - 6 && (best < 0 || hdist(p, hz[i].a) < hdist(p, hz[best].a))) best = i;
    return best;
}
static void show_mark(Hz *z, int want_it, float r)
{
    void *go = il2_held(z->mark);
    if (!want_it) { if (z->mark) drop(&z->mark); return; }
    if (!il2_alive(go) && z->mark_model) { il2_drop(z->mark); go = simple_thing(z->mark_model); z->mark = il2_hold(go); if (go) { game_place(go_transform(go), vup(z->type == H_SHOT ? z->b : z->a, .12f), qturn(0, 0, 0)); game_scale(go_transform(go), (V3){ r, 1, r }); } }
}
static void ring(V3 p) { hazard(H_RING, 0, p, p, now_s(), now_s(), now_s() + 1.3, 24, 2.6f, (V3){ 1, 1, 1 }, 0, 0); for (int i = 0; i < 12; i++) beast_bit(M_BDUST, vup(p, .8f), vmul(ahead(i * 30), 24), 1.3f, 2, 3, 0); }

static void hazards_tick(V3 head, int have)
{
    double now = now_s();
    for (int i = 0; i < 48; i++) {
        Hz *z = &hz[i];
        if (!z->type) continue;
        void *go = il2_held(z->go), *tr = go_transform(go);
        float d = hdist(head, z->type == H_SHOT ? z->b : z->a);
        if (z->type == H_TREE) {
            show_mark(z, now >= z->t0 && now < z->t1, z->r);
            if (now < z->t1) continue;
            if (!z->phase) {                                 // it shoots up
                z->phase = 1;
                go = simple_thing(z->model);
                z->go = il2_hold(go);
                tr = go_transform(go);
                if (tr) { game_place(tr, z->a, qturn(0, rnd(0, 360), 0)); boss_capsule(tr, (V3){ 0, .42f, 0 }, .06f, .9f, hook_layer()); }
                sfx("spikes", z->a, 1, 20, .6f);
                burst(M_BLEAF, vup(z->a, 3), 5, 9, 1.2f);
                dust(z->a, 6);
            }
            float k = clamp01((float)(now - z->t1) / .35f), gone = clamp01((float)(now - z->t2) / 1.5f), s = z->h * (.05f + .95f * k) * (1 - gone);
            if (tr) game_scale(tr, (V3){ z->h * (1 - gone), s, z->h * (1 - gone) });
            if (have && now < z->t1 + .4 && d < z->r && head.y < z->a.y + z->h * .9f && head.y > z->a.y - 2) hurt_me(z->fx);
            if (now > z->t2 + 1.5) { drop(&z->go); z->type = H_NONE; }
        } else if (z->type == H_SHOT) {
            show_mark(z, now < z->t1, z->r);
            if (now < z->t0) continue;
            if (!z->phase) { z->phase = 1; go = simple_thing(z->model); z->go = il2_hold(go); tr = go_transform(go); if (tr) game_scale(tr, z->s); }
            float k = clamp01((float)((now - z->t0) / (z->t1 - z->t0)));
            V3 p = vup(vlerp(z->a, z->b, k), z->h * 4 * k * (1 - k)), way = vup(vsub(z->b, z->a), z->h * 4 * (1 - 2 * k));
            if (tr) game_place(tr, p, z->model == M_FEATHER ? qlook(way) : qmul(qlook(way), qturn((float)now * 400, 0, 0)));
            if (now < z->t1) continue;
            if (have && vdist(head, z->b) < z->r) hurt_me(z->fx);
            sfx(z->fx == 1 ? "splat" : z->model == M_BANANA ? "blast" : "slam", z->b, 1, 14, z->model == M_BANANA ? 1.5f : 1.1f);
            burst(z->model == M_BANANA ? M_BSPARK : z->model == M_BROCK || z->model == M_BBONE ? M_BDUST : M_BFLUFF, vup(z->b, 1), z->model == M_BBONE ? 2 : 6, 8, z->r * .25f);
            if (z->model != M_BBONE) dust(z->b, z->r);
            drop(&z->go); drop(&z->mark);
            z->type = H_NONE;
        } else if (z->type == H_RING) {
            float at = z->r * (float)(now - z->t0);
            if (have && fabsf(d - at) < 1.7f && head.y < z->a.y + z->h && head.y > z->a.y - 3) hurt_me(z->fx);
            if (now > z->t2) z->type = H_NONE;
        } else {                                             // a place: marked first, then it strikes for a while
            show_mark(z, now >= z->t0 && now < (z->model == M_BPOOL ? z->t2 : z->t1), z->r);
            if (now < z->t1) continue;
            if (!z->phase) {
                z->phase = 1;
                if (z->model) { go = simple_thing(z->model); z->go = il2_hold(go); tr = go_transform(go); if (tr) game_place(tr, z->a, qturn(0, rnd(0, 360), 0)); }
                if (z->model == M_BOLT) { sfx("blast", z->a, 1, 30, 1.8f); burst(M_BSPARK, vup(z->a, 1), 5, 10, 1); }
                else if (z->model == M_BSTAB) sfx("spikes", z->a, .9f, 12, 1.2f);
                else if (z->model == M_BPOOL) sfx("sizzle", z->a, .8f, 10, 1);
                else if (z->fx == 2 && z->r < 3) sfx("throw", z->a, .6f, 4, 1.6f);
                else { sfx("slam", z->a, 1, 20, .8f); for (int k = 0; k < 5; k++) dust(vadd(z->a, vmul(rball(), z->r * .7f)), z->r * .6f); }
            }
            float k = clamp01((float)(now - z->t1) / .15f) * clamp01((float)(z->t2 - now) / .2f);
            if (tr) game_scale(tr, (V3){ z->s.x, z->s.y * (z->model == M_BOLT ? 1 : k), z->s.z });
            if (have && d < z->r && head.y < z->a.y + z->h && head.y > z->a.y - 3) hurt_me(z->fx);
            if (now > z->t2) { drop(&z->go); drop(&z->mark); z->type = H_NONE; }
        }
    }
}

// ---- building it ----

static void remove_it(void)
{
    on = 0;
    act = -1;
    dying = 0;
    quiet = now_s() + 3;                                     // late messages must not bring it back
    for (int i = 0; i < 10; i++) { il2_drop(part[i]); part[i] = 0; }
    for (int i = 0; i < SEGS; i++) drop(&seg[i]);
    drop(&root); drop(&bar);
    il2_drop(fill);
    fill = 0;
    for (int i = 0; i < 48; i++) if (hz[i].type == H_TREE && hz[i].t2 > now_s()) hz[i].t2 = now_s();     // his trees go back into the ground
}

static int seg_wants(int i) { return i == SEGS - 1 ? M_WYRMTAIL : i % 2 == 1 && health[i / 2] > 0 ? M_WYRMARM : M_WYRMSEG; }

static int build(void)
{
    void *mat = paint_of(K->model), *go = mat ? thing("DoggoLeveling_Beast", 0, shown, 0, 0) : 0;
    if (!go) return 0;
    root = il2_hold(go);
    game_scale(go_transform(go), (V3){ K->scale, K->scale, K->scale });
    for (int i = 0; K->groups[i]; i++) {
        void *o = thing("part", go_transform(go), pivot_of(K->model, K->groups[i]), mesh_of(K->model, K->groups[i]), mat);
        part[i] = o ? il2_hold(o) : 0;
    }
    int layer = hook_layer();
    static const float body[BEASTS][5] = { { 0, 1.45f, 0, .6f, 1.5f }, { 0, 0, 0, .5f, 2 }, { 0, 0, 0, 1, 2.2f }, { 0, .95f, -.5f, .75f, 2.4f } };      // something for the hooks to hold on to
    boss_capsule(go_transform(go), (V3){ body[kind][0], body[kind][1], body[kind][2] }, body[kind][3], body[kind][4], layer);
    void *b = simple_thing(M_BARBACK), *f = b ? thing("fill", go_transform(b), (V3){ -5, 0, -.08f }, mesh_of(K->fill, 'b'), paint_of(K->fill)) : 0;
    bar = b ? il2_hold(b) : 0;
    fill = f ? il2_hold(f) : 0;
    for (int i = 0; i < 4; i++) shown_legs[i] = 1;
    trail_n = 0;
    return 1;
}

static V3 spot_at_(int i)
{
    const Spot *s = &K->spot[i];
    if (kind == B_WYRM) { void *tr = go_transform(il2_held(seg[i == CORE ? SEGS - 1 : 1 + 2 * i])); return tr ? tr_point(tr, (V3){ s->x, s->y, s->z }) : vup(shown, -50); }
    void *tr = P(s->g);
    return tr ? tr_point(tr, (V3){ s->x, s->y, s->z }) : shown;
}

// ---- what the host decides ----

static void send_state(int sure)
{
    next_send = now_s() + (act >= 0 ? .1 : .2);
    if (now_s() > next_full) { next_full = now_s() + 3; sure = 1; }
    heard = now_s();
    net_msg(sure, 0, "beast", "ivfIffifviv", kind, pos, (double)yaw, health, 5, (double)strength, now_s() - born, act, now_s() - act_at, aim, seq, home);
}

static void begin(int a, V3 to)
{
    act = a;
    act_at = now_s();
    aim = to;
    cues = 0;
    seq++;
    from = pos;
    V3 way = { to.x - pos.x, 0, to.z - pos.z };
    if (vlen(way) > 1) flat = vunit(way);
    if (am_host) send_state(1);
}

void beasts_summon(int which, V3 where, V3 caller)
{
    kind = which;
    home = where;
    V3 out = { where.x - caller.x, 0, where.z - caller.z };
    out = vlen(out) > 2 ? vunit(out) : (V3){ 0, 0, 1 };
    strength = frost_crowd();
    for (int i = 0; i < 5; i++) { health[i] = most(i); had[i] = 1; }
    helped_n = raged = 0;
    last_act = target = want = -1;
    on = 1;
    born = now_s();
    orbit = 0;
    gy = home.y;
    pos = shown = home;
    if (which == B_MONKEY) { pos = vadd(home, vmul(out, 150)); pos.y = floor_at(pos, home.y); shown = pos; }
    if (which == B_ROC || which == B_WIDOW) pos = shown = vup(home, which == B_ROC ? 150 : 70);
    if (which == B_WYRM) pos = shown = vup(home, -7);
    yaw = facing = yaw_of(vmul(out, -1));
    drop(&root);
    begin(A_ARRIVE, home);
    next_attack = born + length[kind][A_ARRIVE] + 1;
    frost_announce(K->arrives);
}

void beasts_weaken(int percent)
{
    if (!am_host || !on) return;
    for (int i = 0; i < 5; i++) if (health[i] > 0) { health[i] = (int)(health[i] * (100ll - percent) / 100); if (health[i] < 1) health[i] = 1; }
    send_state(1);
}

void beasts_dismiss(void) { if (am_host && on) { net_msg(1, 0, "beastgone", ""); remove_it(); } }

static void die(void) { on = 0; act = -1; dying = now_s(); quiet = now_s() + 7; sfx("death", shown, 1, 60, K->pitch); }

static void damage(int spot, int amount, int by)
{
    if (!on || spot < 0 || spot > CORE || health[spot] <= 0 || (spot == CORE) != (guards_left() == 0)) return;
    int known = 0;
    for (int i = 0; i < helped_n; i++) known |= helped[i] == by;
    if (!known && helped_n < 24) helped[helped_n++] = by;
    health[spot] -= amount > 1 ? amount : 1;
    if (health[spot] < 0) health[spot] = 0;
    if (spot == CORE && !raged && health[CORE] > 0 && health[CORE] < most(CORE) / 2) {
        raged = 1;                                           // once
        if (health[CORE] < most(CORE) * 2 / 5) health[CORE] = most(CORE) * 2 / 5;
        health[0] = health[1] = most(0) * 3 / 5;
        begin(A_ROAR, pos);
        next_attack = now_s() + length[kind][A_ROAR] + .5;
        if (kind == B_WIDOW) for (int i = 0; i < 3; i++) spawn_titan("Crawler", 0);
        frost_announce(K->furious);
        return;
    }
    send_state(1);
    if (health[spot] > 0) return;
    if (spot < CORE) {
        char s[120];
        int left = guards_left();
        if (left) { snprintf(s, sizeof s, "One down! %d left", left); frost_announce(s); } else frost_announce(K->open);
        if (act != A_ARRIVE) { begin(A_HURT, pos); next_attack = now_s() + length[kind][A_HURT] + .5; }
        return;
    }
    char s[80];
    snprintf(s, sizeof s, "The %s is beaten!", K->name);
    frost_announce(s);
    net_msg(1, 0, "beastdead", "");
    die();
    for (int i = 0; i < helped_n; i++) if (helped[i] == my_actor) pr_won_boss(K->stat, K->name); else if (person_of(helped[i]) >= 0) net_msg(1, helped[i], "beastwin", "i", kind);
}

static void walk_to(V3 to, float speed, float dt)
{
    V3 way = { to.x - pos.x, 0, to.z - pos.z };
    float d = vlen(way);
    if (d < .5f) return;
    way = vmul(way, 1 / d);
    pos = vadd(pos, vmul(way, fminf(speed * dt, d)));
    yaw = yaw_of(way);
    flat = way;
}

static void lead(float dt)
{
    double now = now_s();
    float t = (float)(now - act_at);
    if (now > next_target) {
        next_target = now + 1.5;
        float near = 1e9f, crowd = frost_crowd();
        target = -1;
        for (int i = 0; i < people_n; i++) {
            Person *p = &people[i];
            if (!p->has_mod || !p->seen || in_arena(p->head) || hdist(p->head, pos) > near) continue;
            near = hdist(p->head, pos);
            target = p->actor;
        }
        if (fabsf(crowd - strength) > .01f) { for (int i = 0; i < 5; i++) if (health[i] > 0) { health[i] = (int)(health[i] * crowd / strength + .5f); if (health[i] < 1) health[i] = 1; } strength = crowd; }
    }
    int k = person_of(target), has = k >= 0 && people[k].seen;
    V3 T = has ? people[k].head : home, O = { home.x + cosf(orbit) * 42, home.y + 30 + sinf(orbit * 2) * 4, home.z + sinf(orbit) * 42 };
    float d = hdist(T, pos), speed = raged ? 1.35f : 1;
    if (now > next_ground) { next_ground = now + .2; gy = floor_at(pos, kind == B_ROC || act == A_ARRIVE ? home.y : gy); }
    if (act >= 0 && t > length[kind][act]) { last_act = act; act = -1; next_attack = now + (raged ? 1 : 2.2); from = pos; }
    if (kind == B_ROC) orbit += (raged ? .5f : .35f) * dt;
    int a = act, pick = -1;
    float r = rnd(0, 1);
    switch (kind) {
    case B_MONKEY:
        if (a == A_ARRIVE) {
            if (t < 4.4f) { V3 p = vlerp(from, home, smooth(t / 4.4f)); pos = (V3){ p.x, gy, p.z }; yaw = yaw_of(vsub(home, from)); }
            else pos = vup(home, t < 5.2f ? 56 * (t - 4.4f) / .8f * (1 - (t - 4.4f) / .8f) : 0);
        } else if (a == A_3) { float q = clamp01((t - .5f) / 1.1f); pos = vup(vlerp(from, aim, q), 40 * q * (1 - q)); }
        else if (a < 0) {
            pos.y = gy;
            if (has && d > 3) yaw = yaw_of(vsub(T, pos));
            if (want == A_2) {                               // he needs bananas: to the nearest tree first
                int tree = nearest_tree(pos);
                if (tree < 0) want = -1;
                else if (hdist(hz[tree].a, pos) > 11) walk_to(hz[tree].a, 11 * speed, dt);
                else { want = -1; pick = A_2; }
            } else if (now < next_attack || !has) { if (has && d > 22) walk_to(T, 9 * speed, dt); }
            else if (d < 15 && last_act != A_4 && r < .6f) pick = A_4;
            else if (d > 26 && r < .4f) pick = A_3;
            else if (trees() > 0 && last_act != A_2 && r < .75f) want = A_2;
            else pick = trees() < 12 ? A_1 : raged ? A_ROAR : A_3;
        }
        break;
    case B_ROC:
        if (a == A_ARRIVE) pos = vup(O, 150 * (1 - smooth(t / 4)));
        else if (a == A_HURT) pos = vlerp(from, (V3){ from.x, gy + 2, from.z }, smooth(t));
        else if (a == A_1) { pos = t < .6f ? pos : t < 1.8f ? vlerp(from, aim, smooth((t - .6f) / 1.2f)) : vlerp(aim, O, smooth((t - 1.8f) / 1.6f)); if (t > .6f && t < 1.8f) yaw = yaw_of(vsub(aim, from)); }
        else if (a == A_4) { V3 back = { from.x - aim.x, 0, from.z - aim.z }; back = vlen(back) > 1 ? vunit(back) : (V3){ 0, 0, 1 }; pos = vlerp(from, vup(vadd(aim, vmul(back, 25)), 9), smooth(t / .8f)); yaw = yaw_of(vmul(back, -1)); }
        else { pos = vlerp(pos, O, 1 - expf(-1.5f * dt)); yaw = yaw_of((V3){ -sinf(orbit), 0, cosf(orbit) }); if (a < 0 && now > next_attack && has) pick = r < .35f ? A_1 : r < .6f ? A_2 : r < .85f ? A_3 : A_4; }
        break;
    case B_WYRM:
        if (a == A_ARRIVE || a == A_1) {
            if (t < 1.2f) { V3 p = vlerp(from, aim, smooth(t)); pos = (V3){ p.x, gy - 7, p.z }; }
            else if (t < 2) pos = vup(aim, -7 + 29 * smooth((t - 1.2f) / .8f));
            else { float q = clamp01((t - 2) / 1.4f); pos = vup(vadd(aim, vmul(flat, 24 * q)), 22 - 29 * q * q); }
            yaw = yaw_of(flat);
        } else if (a == A_2) { pos.y = gy + (t < .6f ? -7 + 18 * smooth(t / .6f) : t < 2.3f ? 11 : 11 - 18 * smooth((t - 2.3f) / .7f)); yaw = yaw_of(vsub(aim, pos)); }
        else if (a == A_3) {
            float a0 = atan2f(from.z - aim.z, from.x - aim.x) + 1.2f * t;
            V3 c = { aim.x + cosf(a0) * 22, gy - .5f, aim.z + sinf(a0) * 22 };
            yaw = yaw_of(vsub(c, pos));
            pos = vlerp(from, c, smooth(t / .6f));
        } else if (a == A_HURT) { walk_to(vadd(pos, vmul(flat, 10)), 4, dt); pos.y = lerpf(pos.y, gy + 1.5f, 3 * dt); }
        else if (a < 0) {
            pos.y = lerpf(pos.y, gy - 7, 3 * dt);
            if (has && d > 12) walk_to(T, 12 * speed, dt);
            if (now > next_attack && has && d < 34) pick = r < .4f ? A_1 : r < .6f ? A_2 : r < .85f ? A_3 : A_4;
        }
        break;
    default:
        if (a == A_ARRIVE) pos = vup(home, 70 * (1 - smooth(t / 3.5f)));
        else if (a == A_2) { float q = clamp01((t - .4f) / 1); pos = vup(vlerp(from, aim, q), 36 * q * (1 - q)); }
        else if (a < 0) {
            pos.y = gy;
            if (has && d > 3) yaw = yaw_of(vsub(T, pos));
            if (now < next_attack || !has) { if (has && d > 20) walk_to(T, 11 * speed, dt); }
            else if (last_act == A_1 && r < .7f) pick = A_2;
            else if (d < 16 && last_act != A_3 && r < .6f) pick = A_3;
            else pick = r < .4f ? A_1 : r < .65f && d > 14 ? A_2 : r < .85f ? A_4 : A_3;
        }
    }
    if (pick >= 0) { V3 to = T; if (!(kind == B_ROC && pick == A_1)) to.y = floor_at(T, T.y - 1.5f); begin(pick, to); }
    if (now > next_send) send_state(0);
}

// ---- what everyone sees: how it stands, and what its attacks do ----

static void shot(int model, V3 a, V3 b, float takes, float r, float arc, float size, int mark, int fx)
{
    hazard(H_SHOT, model, a, b, now_s(), now_s() + takes, now_s() + takes, r, arc, (V3){ size, size, size }, mark, fx);
    sfx("throw", a, 1, 20, K->pitch);
}
static void zone(int model, V3 p, double strikes, float lasts, float r, float h, V3 scale, int mark)
{
    p.y = floor_at(p, p.y);
    hazard(H_ZONE, model, p, p, now_s(), strikes, strikes + lasts, r, h, scale, mark, 0);
}

static void acting(V3 head, int have, float dt)
{
    double now = now_s();
    float t = (float)(now - act_at);
    V3 none = { 1, 1, 1 }, body = vup(shown, K->middle);
    int n;
    if (act == A_ROAR && cue(7, 0)) sfx("roar", body, 1, 80, K->pitch);
    if (act == A_HURT && cue(7, 0)) sfx("pain", body, 1, 60, K->pitch);
    switch (kind) {
    case B_MONKEY:
        if (act == A_ARRIVE) {
            if (cue(0, 0)) sfx("roar", body, 1, 200, K->pitch);
            if (cue(1, 5.2f)) { ring(home); sfx("slam", home, 1, 60, .7f); for (int i = 0; i < 6; i++) { V3 p = around(home, 14, 34); p.y = floor_at(p, home.y); hazard(H_TREE, M_JTREE, p, p, now, now + .5 + i * .12, now + 60, 3.4f, 20 + rr() * 6, none, M_BMARK, 0); } }
        } else if (act == A_ROAR) { for (int i = 0; i < 3; i++) if (cue(i, .7f + i * .5f)) { ring(shown); sfx("slam", shown, 1, 50, .9f); } }
        else if (act == A_1) {
            n = raged ? 9 : 6;
            if (cue(0, .25f)) for (int i = 0; i < n; i++) {
                V3 p = i == 0 ? aim : i % 3 == 2 ? around(shown, 12, 30) : around(aim, 6, 26);
                p.y = floor_at(p, aim.y);
                hazard(H_TREE, M_JTREE, p, p, now, act_at + 1.15 + i * .1, now + 55, 3.4f, 20 + rr() * 6, none, M_BMARK, 0);
            }
            if (cue(1, 1.1f)) { ring(shown); sfx("slam", shown, 1, 60, .7f); dust(shown, 12); }
        } else if (act == A_2) {
            n = raged ? 5 : 3;
            for (int i = 0; i < n; i++) if (cue(i, 1 + i * .45f)) shot(M_BANANA, spot_at_(0), i == 0 ? aim : around(aim, 3, 12), 1.3f, 5.5f, 9, 2.6f, M_BMARK, 0);
        } else if (act == A_3) {
            if (cue(0, 0)) hazard(H_ZONE, 0, aim, aim, now, act_at + 1.6, act_at + 1.85, 8, 8, none, M_BMARK, 0);
            if (cue(1, 1.6f)) ring(aim);
        } else if (act == A_4 && cue(0, .8f)) {
            sfx("throw", body, 1, 30, .6f);
            for (int i = 0; i < 8; i++) dust(vadd(shown, vmul(ahead(i * 45), 11)), 5);
            if (have && hdist(head, shown) < 14 && head.y < shown.y + 5.5f) hurt_me(0);
        }
        if (moved > 3 && shown.y < gy + 1 && now > next_step) { next_step = now + .32; sfx("step", shown, .8f, 25, .8f); dust(shown, 4); }
        break;
    case B_ROC:
        if (act == A_ARRIVE && cue(0, 0)) sfx("roar", shown, 1, 250, K->pitch);
        if (act == A_1) { if (cue(0, .4f)) sfx("launch", shown, 1, 80, .7f); if (have && t > 1 && t < 2.3f && vdist(head, shown) < 7) hurt_me(0); }
        else if (act == A_2) { n = raged ? 8 : 5; for (int i = 0; i < n; i++) if (cue(i, .8f + i * .2f)) shot(M_FEATHER, shown, i == 0 ? aim : around(aim, 2, 10), .8f, 3.2f, 1.5f, 4, M_ZMARK, 0); }
        else if (act == A_3) {
            n = raged ? 9 : 6;
            if (cue(0, .3f)) { sfx("charge", shown, 1, 120, 1); for (int i = 0; i < n; i++) zone(M_BOLT, i == 0 ? aim : around(aim, 5, 23), act_at + 1.6 + i * .22, .45f, 4.5f, 90, (V3){ 2.2f, 1, 2.2f }, M_ZMARK); }
        } else if (act == A_4 && t > .8f && t < 2.2f) {
            V3 f = ahead(facing), to = vsub(head, shown);
            to.y = 0;
            if (have && vlen(to) < 45 && vdot(vunit(to), f) > .5f && !inside()) push_me(vmul(f, 14 * dt));
            if (now > next_dust) { next_dust = now + .1; beast_bit(M_BFLUFF, vadd(shown, rball()), vmul(vup(f, -.2f), 40), 1, 1.5f, 2, 0); }
        }
        break;
    case B_WYRM: {
        int under = shown.y < gy - 2;
        if (under && moved > 2 && now > next_dust) { next_dust = now + .22; dust((V3){ shown.x, gy + .3f, shown.z }, 5); }
        if (have && !under && vdist(head, shown) < 4.8f) hurt_me(0);
        if (act == A_ARRIVE || act == A_1) {
            if (cue(0, 0)) { hazard(H_ZONE, 0, aim, aim, now, act_at + 1.2, act_at + 1.7, 5.5f, 26, none, M_BMARK, 0); sfx("rumble", aim, 1, 60, 1); }
            if (cue(1, 1.2f)) { sfx("blast", aim, 1, 60, .7f); burst(M_BROCK, aim, 6, 12, .5f); }
        } else if (act == A_2) { n = raged ? 5 : 3; for (int i = 0; i < n; i++) if (cue(i, 1.1f + i * .3f)) shot(M_BROCK, vup(shown, 2), i == 0 ? aim : around(aim, 3, 12), 1.2f, 5, 8, 2.2f, M_BMARK, 0); }
        else if (act == A_4 && cue(0, 0)) { hazard(H_ZONE, 0, aim, aim, now, act_at + 1.8, act_at + 2.4, 10, 3.2f, none, M_BMARK, 0); sfx("rumble", aim, 1, 60, 1.2f); }
        break; }
    default:
        if (act == A_ARRIVE && cue(0, 3.5f)) { sfx("slam", home, 1, 60, 1); dust(home, 10); sfx("growl", body, 1, 80, K->pitch); }
        if (act == A_1) { n = raged ? 5 : 3; for (int i = 0; i < n; i++) if (cue(i, .8f + i * .4f)) shot(M_BWEB, vadd(body, vmul(ahead(facing), 5)), i == 0 ? aim : around(aim, 3, 11), 1, 4.5f, 4, 2.5f, M_GMARK, 1); }
        else if (act == A_2) {
            if (cue(0, 0)) hazard(H_ZONE, 0, aim, aim, now, act_at + 1.4, act_at + 1.65, 7, 7, none, M_BMARK, 0);
            if (cue(1, 1.4f)) dust(aim, 10);
        } else if (act == A_3) { n = raged ? 7 : 5; if (cue(0, .3f)) for (int i = 0; i < n; i++) zone(M_BSTAB, i == 0 ? aim : around(aim, 2, 10), act_at + 1 + i * .2, .5f, 3, 8, (V3){ 4.5f, 2.6f, 4.5f }, M_BMARK); }
        else if (act == A_4) { n = raged ? 7 : 5; if (cue(0, .6f)) { sfx("breath", body, 1, 40, 1.5f); for (int i = 0; i < n; i++) zone(M_BPOOL, around(i % 2 ? aim : shown, 4, 16), act_at + 1.5 + i * .12, 9, 5.5f, 2.5f, (V3){ 5.5f, 3, 5.5f }, M_GMARK); } }
        if (moved > 3 && now > next_step) { next_step = now + .18; sfx("step", shown, .5f, 20, 1.8f); }
    }
}

static void pose(float dt)
{
    float t = act >= 0 ? (float)(now_s() - act_at) : 0, w = (float)fmod(now_s() * 6.283, 6283), pitch = 0, roll = 0, lift = 0;
    void *tr = go_transform(il2_held(root));
    stride += moved * dt * (kind == B_WIDOW ? 1.1f : .35f);
    float s = sinf(stride), walking = clamp01(moved / 4);
    switch (kind) {
    case B_MONKEY: {
        float al = s * 30 * walking, ar = -s * 30 * walking, air = shown.y > gy + 2;
        if (act == A_1) { float up = smooth(t / .9f) * (t < 1.1f), down = clamp01((t - 1.1f) / .12f); al = ar = -150 * up + 25 * down; pitch = -22 * up + 12 * down * (t < 1.6f); }
        else if (act == A_2) { float throw_ = fmodf(fmaxf(t - .55f, 0), .45f) / .45f; ar = t < .55f ? -170 * smooth(t / .55f) : -170 + 140 * smooth(throw_ * 2.2f) * (throw_ < .6f); pitch = -8; }
        else if (act == A_ROAR) { al = -75 + 28 * sinf(w * 5); ar = -75 - 28 * sinf(w * 5); pitch = -14; }
        if (air) { al = ar = -120; pitch = -18; }
        turn('l', al, 0, act == A_ROAR ? 25 : 0); turn('r', ar, 0, act == A_ROAR ? -25 : 0);
        turn('1', air ? -50 : -s * 24 * walking, 0, 0); turn('2', air ? -50 : s * 24 * walking, 0, 0);
        turn('t', 0, sinf(w * .5f) * 18, 0); turn('h', act == A_ROAR ? -20 : sinf(w * .25f) * 4, 0, 0);
        lift = fabsf(s) * .25f * walking;
        if (act == A_4) facing += 720 * dt * (t > .4f && t < 1.4f);
        if (act == A_HURT) { pitch = 14 * sinf(t * 9) * (1 - t / 2); roll = 10 * sinf(t * 7); }
        break; }
    case B_ROC: {
        float flap = act == A_1 && t > .6f && t < 1.8f ? -12 : act == A_HURT ? 10 + 6 * sinf(w * 2) : sinf(w * (act == A_4 ? 2.2f : .9f)) * (act == A_4 ? 42 : 30);
        turn('r', 0, act == A_1 && t > .6f && t < 1.8f ? 35 : 0, flap); turn('l', 0, act == A_1 && t > .6f && t < 1.8f ? -35 : 0, -flap);
        turn('t', sinf(w * .9f) * 8, 0, 0); turn('h', act == A_2 || act == A_3 ? 25 : 0, 0, 0);
        pitch = act == A_1 ? (t > .6f && t < 1.8f ? 35 : t >= 1.8f ? -25 : 0) : act == A_4 ? -30 : 0;
        roll = act < 0 || act == A_2 || act == A_3 ? -14 : 0;
        break; }
    case B_WIDOW: {
        static const char legs[] = "1234uvfg";
        for (int i = 0; i < 8; i++) {
            float ph = (i % 2 == (i / 2) % 2 ? s : -s) * walking, side = i % 2 ? -1 : 1, x = 0, y = ph * 16 * side, z = side * fmaxf(ph, 0) * 14;
            if (act == A_3 && i < 2) { float up = smooth(t / .8f) * (t < 1), down = clamp01((t - 1) / .1f) * (t < 2.2f); z = side * (55 * up - 20 * down); }
            if (act == A_2 && shown.y > gy + 1.5f) z = side * -28;
            if (act == A_HURT) z = side * 8 * sinf(t * 12 + i);
            turn(legs[i], x, y, z);
        }
        lift = act == A_3 ? .6f * smooth(t / .8f) * (t < 1) : sinf(w * .6f) * .12f;
        pitch = act == A_1 || act == A_4 ? -16 * clamp01(t / .5f) : act == A_3 ? -10 : 0;
        break; }
    default:
        break;
    }
    if (dying) { float k = clamp01((float)(now_s() - dying) / 3.5f); roll += 80 * k * (kind != B_WYRM); lift -= K->wide * 1.2f * k * k; pitch += 20 * k; }
    if (kind == B_WYRM) {
        V3 way = trail_n > 1 ? vsub(trail[0], trail[1]) : ahead(facing);
        if (tr) game_place(tr, shown, vlen(way) > .05f ? qlook(way) : qturn(0, facing, 0));
        for (int i = 0; i < SEGS; i++) {                     // each part of its body follows the way its head went
            int model = seg_wants(i);
            void *o = il2_held(seg[i]);
            if (!il2_alive(o) || seg_model[i] != model) {
                if (il2_alive(o) && seg_model[i] == M_WYRMARM) burst(M_BROCK, game_pos(go_transform(o)), 6, 9, .5f);
                drop(&seg[i]);
                o = simple_thing(model);
                seg[i] = il2_hold(o);
                seg_model[i] = model;
                if (o) { game_scale(go_transform(o), (V3){ K->scale, K->scale, K->scale }); boss_capsule(go_transform(o), (V3){ 0, 0, 0 }, 1, 2.2f, hook_layer()); }
            }
            float want_d = (i + 1) * 4, d = 0;
            V3 p = shown, q = shown;
            for (int j = 0; j + 1 < trail_n; j++) {
                float step = vdist(trail[j], trail[j + 1]);
                if (d + step >= want_d) { p = vlerp(trail[j], trail[j + 1], (want_d - d) / step); q = trail[j]; break; }
                d += step;
                p = trail[j + 1];
                q = trail[j];
            }
            void *st = go_transform(o);
            if (st) game_place(st, vup(p, dying ? lift : 0), vdist(p, q) > .05f ? qlook(vsub(q, p)) : qturn(0, facing, 0));
        }
        return;
    }
    if (tr) game_place(tr, vup(shown, lift * K->scale), qturn(pitch, facing, roll));
}

static void hurt(int spot, int amount)
{
    V3 p = spot_at_(spot);
    burst(M_BSPARK, p, 4, 6, .8f);
    if (spot == CORE) tell("Weak spot hit! %d", amount); else tell("%s %d", K->hit, amount);
    sfx("tink", p, 1, 6, rnd(.9f, 1.15f));
    if (am_host) damage(spot, amount, my_actor); else net_msg(1, 0, "beasthit", "ii", spot, amount);
}

static int spot_near(V3 p, float reach)
{
    if (!alive()) return -1;
    int best = -1, open = guards_left() == 0;
    for (int i = 0; i <= CORE; i++) {
        if (health[i] <= 0 || (i == CORE) != open) continue;
        float d = vdist(p, spot_at_(i)) - K->spot[i].reach;
        if (d < reach) { reach = d; best = i; }
    }
    return best;
}

void beasts_thrown(V3 p, float reach, int amount)
{
    if (!alive() || now_s() < next_thrown) return;
    int spot = spot_near(p, reach);
    if (spot < 0) return;
    next_thrown = now_s() + .4;
    hurt(spot, amount);
}

int beasts_touches(V3 p)
{
    if (!alive()) return 0;
    if (kind == B_WYRM) for (int i = 0; i < SEGS; i++) { void *tr = go_transform(il2_held(seg[i])); if (tr && vdist(p, game_pos(tr)) < 3.2f) return 1; }
    return vdist(p, vup(shown, K->middle)) < K->wide;
}

void beasts_tick(float dt)
{
    V3 head = { 0, 0, 0 };
    int have = my_head(&head, 0);
    bits_tick(dt);
    hazards_tick(head, have);
    if (!in_room) { if (on || root) remove_it(); return; }
    if (dying) {
        if (now_s() - dying > 4) { remove_it(); return; }
        if (alive() || il2_alive(il2_held(root))) pose(dt);
        void *tr = go_transform(il2_held(bar));
        if (tr) game_scale(tr, (V3){ .001f, .001f, .001f });
        return;
    }
    if (!on) return;
    if (am_host) lead(dt); else if (now_s() - heard > 12) { remove_it(); return; }
    if (!il2_alive(il2_held(root))) {
        for (int i = 0; i < 10; i++) { il2_drop(part[i]); part[i] = 0; }
        il2_drop(root); il2_drop(bar); il2_drop(fill);
        root = bar = fill = 0;
        if (!build()) return;
    }
    V3 before = shown;
    shown = vdist(shown, pos) > 60 ? pos : vlerp(shown, pos, 1 - expf(-10 * dt));
    facing += angle_to(facing, yaw) * (1 - expf(-8 * dt));
    moved = lerpf(moved, vdist(shown, before) / fmaxf(dt, .001f), 6 * dt);
    if (!am_host && now_s() > next_ground) { next_ground = now_s() + .3; gy = floor_at(shown, kind == B_ROC || kind == B_WYRM ? home.y : shown.y); }
    if (kind == B_WYRM && (!trail_n || vdist(trail[0], shown) > .6f)) { memmove(trail + 1, trail, sizeof(V3) * 159); trail[0] = shown; if (trail_n < 160) trail_n++; }
    for (int i = 0; i < CORE; i++) {                         // something was cut off
        int is = health[i] > 0;
        if (had[i] && !is) { sfx("break", spot_at_(i), 1, 20, K->pitch); burst(kind == B_ROC ? M_BFLUFF : kind == B_WYRM ? M_BROCK : M_BSPARK, spot_at_(i), 8, 9, 1); }
        had[i] = is;
        if (kind == B_WIDOW && is != shown_legs[i]) { shown_legs[i] = is; go_show(il2_held(part[1 + i]), is); }
    }
    pose(dt);
    acting(head, have, dt);
    float all = 0, left = 0;
    for (int i = 0; i < 5; i++) { left += health[i]; all += most(i); }
    void *tr = go_transform(il2_held(bar)), *f = go_transform(il2_held(fill));
    V3 top = vup(shown, K->top);
    if (kind == B_WYRM) top.y = fmaxf(top.y, gy + 6);
    if (tr && have) game_place(tr, top, qlook(vsub(top, head)));
    if (f) game_scale(f, (V3){ clampf(left / fmaxf(all, 1), .001f, 1), 1, 1 });
    for (int h = 0; h < 2 && have; h++) {                    // my blades
        V3 b;
        float force = blade_force(h);
        if (!(force >= 150) || now_s() < next_cut[h] || dead_or_grabbed() || !blade_at(h, &b)) continue;
        int spot = spot_near(b, .7f);
        if (spot < 0) continue;
        next_cut[h] = now_s() + .5;
        hurt(spot, (int)fminf(force, 1000000));
    }
}

int beasts_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "beast")) {
        if (!host || am_host || now_s() < quiet || n < 12 || !il2_is(d[11], "Vector3") || !il2_is(d[1], "Int32") || !il2_is(d[2], "Vector3") || !il2_is(d[3], "Single") || !il2_is(d[4], "Int32[]") || !il2_is(d[5], "Single")
            || !il2_is(d[6], "Single") || !il2_is(d[7], "Int32") || !il2_is(d[8], "Single") || !il2_is(d[9], "Vector3") || !il2_is(d[10], "Int32")) return 1;
        int k = UNBOX(d[1], int32_t), a = UNBOX(d[7], int32_t), q = UNBOX(d[10], int32_t);
        V3 p = UNBOX(d[2], V3), to = UNBOX(d[9], V3), hm = UNBOX(d[11], V3);
        float y = UNBOX(d[3], float), s = UNBOX(d[5], float), age = UNBOX(d[6], float), act_age = UNBOX(d[8], float);
        if (k < 0 || k >= BEASTS || il2_count(d[4]) != 5 || !vfine(p) || !vfine(to) || !vfine(hm) || !isfinite(y) || !isfinite(s) || !isfinite(age) || !isfinite(act_age) || a < -1 || a >= ACTS) return 1;
        int first = !on || k != kind;
        if (first) { drop(&root); kind = k; shown = p; facing = fmodf(y, 360); gy = hm.y; born = now_s() - age; trail_n = 0; seq = q - 1; dying = 0; }
        on = 1;
        heard = now_s();
        home = hm;
        pos = p;
        yaw = fmodf(y, 360);
        strength = clampf(s, .5f, 20);
        memcpy(health, il2_items(d[4]), sizeof health);
        if (first) for (int i = 0; i < 5; i++) had[i] = health[i] > 0;
        if (q != seq) {
            seq = q;
            act = a;
            act_at = now_s() - clampf(act_age, 0, 30);
            aim = to;
            cues = 0;
            if (first && act_age > 1) cues = ~0;             // I came later: what is already over is not shown again
        } else if (a < 0) act = -1;
        return 1;
    }
    if (il2_text_is(d[0], "beasthit")) {
        if (am_host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && net_allowed(from, NET_HIT, .1)) damage(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), from);
        return 1;
    }
    if (il2_text_is(d[0], "beastdead")) { if (host && on) die(); return 1; }
    if (il2_text_is(d[0], "beastgone")) { if (host) remove_it(); return 1; }
    if (il2_text_is(d[0], "beastwin")) {
        if (host && n > 1 && il2_is(d[1], "Int32") && net_allowed(from, NET_WIN, 60)) { int k = UNBOX(d[1], int32_t); if (k >= 0 && k < BEASTS) pr_won_boss(kinds[k].stat, kinds[k].name); }
        return 1;
    }
    return 0;
}
