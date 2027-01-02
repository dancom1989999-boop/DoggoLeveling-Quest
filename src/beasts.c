// The Monkey King, the Storm Roc, the Sand Wyrm and the Widow Queen. The host moves the boss, picks its attacks and counts its health.
// Everyone with DoggoLeveling sees it, and every player's own game says whether that player was hit.
// Each has four weak spots that have to be cut first, and then one more that ends the fight.
#include "beasts.h"
#include "records.h"
#include "air.h"
#include "forest.h"
#include "ruins.h"
#include "rip.h"
#include "sky.h"
#include "titans.h"
#include "frost.h"
#include "game.h"
#include "quality.h"
#include "games.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "ways.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#include "beasthits.inc"
void extra_boss_nape(V3 nape, float feet);                   // extra.c

enum { A_ARRIVE, A_HURT, A_ROAR, A_1, A_2, A_3, A_4, A_5, A_6, A_7, A_8, A_9, A_10, A_11, A_12, A_13, A_14, A_15, A_16, A_17, A_18, A_19, A_20, ACTS };
#define CORE 4
#define SEGS 12
// Monkey King: slam, bananas, leap, spin, swinging through his trees.  Storm Roc: dive, feathers, lightning, gust.
// Sand Wyrm: erupt, spit, circle, sinkhole.  Widow Queen: webs, pounce, stabs, poison.
// The last one uses what stands on the map: he tears out a house or a tree and throws it, it perches on the highest roof,
// it comes up through a house, she jumps on a roof and shoots from there.
static const float length[BEASTS][ACTS] = {
    { 6.2f, 2, 2.6f, 2.6f, 3.2f, 2.4f, 1.9f, 6.6f, 3.6f }, { 4, 6, 2, 3.4f, 2.6f, 3.6f, 2.6f, 0, 6 }, { 3.8f, 5, 2, 3.8f, 3, 4.2f, 3, 0, 4.2f }, { 4.5f, 2.2f, 2, 2.4f, 2.4f, 2.6f, 3, 0, 5.4f },
    { 4, 2.2f, 2, 2.8f, 3.2f, 2.8f, 2.4f, 4.4f, 3.6f }, { 4, 9, 2, 3.4f, 3.4f, 4.4f, 2.8f, 0, 6 }, { 4, 3, 2.6f, 2.8f, 3.6f, 3, 2.4f, 6, 17 }, { 3, 6, 2.4f, 2.6f, 2.4f, 2.8f, 3, 8, 0 },
    { 17.5f, 3, 5, 3.6f, 4.2f, 3.9f, 7.5f, 4.4f, 6 },
    // the lumberjack: arrive, -, roar, throw, spear, spin, split, logs, chop | rage, rush, kick, frenzy, spray, drop | wobble, felled, burn | inferno, cross, waves, rain, crushed
    { 15.5f, 3, 2.8f, 6.6f, 5.2f, 4.4f, 3.2f, 4.4f, 5.4f, 9.6f, 4.4f, 4.6f, 5.3f, 4.1f, 4, 9, 8.8f, 8.6f, 7, 7.2f, 4.6f, 4.4f, 4.6f } };
// The four from here on are not beaten by cutting weak spots one after the other. Each has its own way:
// Kraken: nothing cuts it. It spits barrels of powder; hit one and it flies back into its mouth. Arms that slam, arms from under you, a whirl, a dive.
// Ember Dragon: it burns, so nothing cuts it. Stand behind a pillar of ice: it dives into that, lies on the ground, and its stone can be cut.
// Stone Golem: its five runes light up in an order. Cut them in the same order, three times. It cracks the ground, rolls and raises walls.
// Ghost Samurai: blades go through him. Swing hard just when he strikes and his guard breaks. Later there are four of him, and one has a shadow.
static const Weak spots_wyrm[5] = { { 'b', { 0, 0, 0 }, 3.6f }, { 'b', { 0, 0, 0 }, 3.6f }, { 'b', { 0, 0, 0 }, 3.6f }, { 'b', { 0, 0, 0 }, 3.6f }, { 'b', { 0, 0, -2.5f }, 3 } };
static const int guard_seg[4] = { 2, 5, 7, 9 };              // which parts of the wyrm's body carry a glowing ring
typedef struct {
    const char *name, *stat, *arrives, *guards, *hit, *open, *furious, *got;
    int model, fill;
    float scale, top, pitch, wide, middle;
    const char *groups, *parents;                            // parts, parents first; and pairs of a part and what it hangs on
    const Hit *hits;
    const Weak *spot;
    int like;                                                // it moves like this one
} Beast;
static const Beast kinds[BEASTS] = {
    { "Monkey King", "monkey", "The Monkey King is coming! Cut the golden rings on his wrists and ankles", "golden rings left: wrists and ankles", "Ring hit!",
      "His crown is open! Cut the red jewel on top of his head", "The Monkey King is furious! Two rings grew back", "The Monkey King got you",
      M_MONKEY, M_FILLGOLD, 7, 21, .8f, 7, 9, "bhtlr12uv345678", parents_monkey, hits_monkey, spots_monkey , B_MONKEY },
    { "Storm Roc", "roc", "The Storm Roc is here! Cut the bright feathers on its wings, its tail and its crest", "bunches of feathers left: both wings, the tail and the crest", "Feathers hit!",
      "The storm stone on its back is open! Cut it", "The Storm Roc is furious! Its wings healed", "The Storm Roc got you",
      M_ROC, M_FILLSKY, 6.5f, 11, 1.9f, 8, 0, "bhtlr12uv5678", parents_roc, hits_roc, spots_roc , B_ROC },
    { "Sand Wyrm", "wyrm", "The Sand Wyrm is coming! Cut its four glowing rings when it comes out of the ground", "glowing rings left on its body", "Ring hit!",
      "Its tail is open! Cut the purple stone at the end of it", "The Sand Wyrm is furious! Two rings grew back", "The Sand Wyrm got you",
      M_WYRMHEAD, M_FILLSAND, 3.2f, 10, .6f, 4.6f, 0, "blr12", parents_wyrmhead, hits_wyrmhead, spots_wyrm , B_WYRM },
    { "Widow Queen", "widow", "The Widow Queen is coming down! Cut her four legs with the red bands", "legs with red bands left", "Leg hit!",
      "The red mark on her back is open! Cut it", "The Widow Queen is furious! Two legs grew back, and she calls her brood", "The Widow Queen got you",
      M_SPIDER, M_FILLRED, 5.5f, 15, 1.4f, 7, 5.5f, "bthlr1234uvfgABCDEFGN", parents_spider, hits_spider, spots_spider, B_WIDOW },
    { "Kraken", "kraken", "The Kraken comes out of the ground! Nothing cuts it. Hit its powder barrels back at it", "", "Barrel hit!",
      "", "The Kraken is furious! It spits more barrels, and they burn faster", "The Kraken got you",
      M_KRAKEN, M_FILLRED, 7, 24, .6f, 8, 8, "b1234uvfgABCDEFGN", parents_kraken, hits_kraken, spots_kraken, B_KRAKEN },
    { "Ember Dragon", "ember", "The Ember Dragon is here! While it burns nothing cuts it. Hide behind a pillar of ice when it dives at you", "", "Stone hit!",
      "", "The Ember Dragon is furious! It flies faster", "The Ember Dragon got you",
      M_WYVERN, M_FILLGOLD, 6, 14, .9f, 8, 7, "bhtlr125678", parents_wyvern, hits_wyvern, spots_wyvern, B_ROC },
    { "Stone Golem", "golem", "The Stone Golem wakes up! Watch how its runes light up, and cut them in the same order", "", "Rune",
      "", "Only one more time! The Stone Golem gets faster", "The Stone Golem got you",
      M_GOLEM, M_FILLSKY, 7, 21, .5f, 7, 9, "bhtlr12uv345678", parents_golem, hits_golem, spots_golem, B_MONKEY },
    { "Ghost Samurai", "samurai", "The Ghost Samurai is here! Blades go through him. Swing hard just when he strikes at you", "", "Cut!",
      "", "The Ghost Samurai is furious! Now there are four of him. Only the real one has a shadow", "The Ghost Samurai got you",
      M_SAMURAI, M_FILLSKY, 6, 19, 1.3f, 5, 8, "bhtlr12uv345678", parents_samurai, hits_samurai, spots_samurai, B_MONKEY },
    { "Wall Ripper", "ripper", "Something huge is behind the back wall of Shiganshina! Get away from the wall", "", "Wound hit!",
      "", "The Wall Ripper is furious! It tears new slabs out of the wall, and more titans come", "The Wall Ripper got you",
      M_RIPPER, M_FILLRED, 26, 86, .35f, 22, 40, "bhtlr12uv345678", parents_ripper, hits_ripper, spots_ripper, B_MONKEY },
    { "Giant Lumberjack", "jack", "Something snores in the giant house, far out in the forest.. The Giant Lumberjack is waking up!", "", "Notch hit!",
      "", "The Giant Lumberjack is furious!", "The Giant Lumberjack got you",
      M_JACK, M_FILLRED, 10, 28, .8f, 5, 13, "bhlr12uv3456xsABC", parents_jack, hits_jack, spots_jack, B_MONKEY },
};
#define LIKE (K->like)
#define LEGS (kind == B_WIDOW)                               // its weak spots are whole legs
#define OWN (kind >= B_KRAKEN)                               // its own way to be beaten: see beasts2.inc
#define K (&kinds[kind])

static int kind, on, health[5], had[5], helped[24], helped_n, act = -1, cues, seq, last_act = -1, raged, target = -1, want = -1, shown_legs[4], seg_model[SEGS];
static V3 pos, shown, aim, home, from, flat = { 0, 0, 1 }, trail[200];
static int trail_n, grove_made;
static V3 sw[3];                                             // the three trees he swings through
static float yaw, facing, strength = 1, orbit, stride, gy, moved;
static double born, act_at, heard, next_send, next_full, next_attack, next_target, dying, quiet, safe_until, slow_until, next_cut[2], next_thrown, next_dust, next_ground, next_step;
static uint32_t root, part[24], bar, fill, seg[SEGS], thread_, load_, rs;
static Ruin prey;                                            // host: the house or tree it is going to use
static double next_wreck, want_until;
static void *f_scene, *m_reset;

// ---- small helpers ----

static float act_length(int a);
static float rr(void) { rs = rs * 1103515245u + 12345u; return (rs >> 16 & 0x7fff) / 32768.f; }          // the same numbers on every machine
static void seed(int n) { rs = (uint32_t)(seq * 7919 + act * 104729 + n * 31337 + 12345); }
static V3 around(V3 p, float least, float most) { float a = rr() * 2 * PI, d = least + rr() * (most - least); return (V3){ p.x + sinf(a) * d, p.y, p.z + cosf(a) * d }; }
static float hdist(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static V3 ahead(float turn) { return qrot(qturn(0, turn, 0), (V3){ 0, 0, 1 }); }
float floor_at(V3 p, float near) { float y, far = near - gy + 80; return ground((V3){ p.x, near + 40, p.z }, far > 120 ? far : 120, near, &y) ? y : near; }      // from high up too: never in mid air
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static int most(int i) { if (OWN) return i < CORE ? 1 : kind == B_GOLEM ? 3 : (int)((kind == B_RIPPER ? 30000 : kind == B_JACK ? 18000 : 9000) * strength + .5f); return (int)((i == CORE ? 9000 : 1500) * strength + .5f); }
static int guards_left(void) { int n = 0; for (int i = 0; i < CORE; i++) n += health[i] > 0; return n; }
static int alive(void) { return on && il2_alive(il2_held(root)); }
int beasts_here(void) { return on; }
int beasts_now(void) { return kind; }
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

static const char *own_status(void);
const char *beasts_status(void)
{
    static char s[160];
    int n = guards_left();
    if (OWN) return own_status();
    if (n) snprintf(s, sizeof s, "%s: %d %s", K->name, n, K->guards);
    else snprintf(s, sizeof s, "%s: the last weak spot is open! %d%% health left", K->name, health[CORE] * 100 / (most(CORE) > 0 ? most(CORE) : 1));
    return s;
}

// ---- dust, leaves and sparks ----

typedef struct { uint32_t go; V3 at, way; double born, ends; float size, grow; int falls; } Bit;
static Bit bits[110];
void beast_bit(int model, V3 where, V3 way, float time, float size, float grow, int falls)
{
    if (air_bit(model, where, way, time, size, grow)) return;
    for (int i = 0; i < quality_bits(); i++) {
        if (bits[i].go) continue;
        void *go = simple_thing(model);
        if (!go) return;
        bits[i] = (Bit){ il2_hold(go), where, way, now_s(), now_s() + time, size, grow, falls };
        if (model == M_HEALRING || model == M_SPELLMARK) game_place(go_transform(go), where, qturn(0, 0, 0)); else game_place(go_transform(go), where, qturn(rnd(0, 360), rnd(0, 360), 0));
        game_scale(go_transform(go), (V3){ size, size, size });
        return;
    }
}
static void burst(int model, V3 p, int n, float speed, float size) { n = quality_much(n); for (int i = 0; i < n; i++) beast_bit(model, vadd(p, rball()), vup(vmul(rball(), speed), speed * .5f), 1.4f, rnd(.5f, 1) * size, .02f, 1); }
static void dust(V3 p, float size) { beast_bit(M_BDUST, p, (V3){ 0, .8f, 0 }, .9f, size * .5f, size, 0); }
static void bits_tick(float dt)
{
    double now = now_s();
    for (int i = 0; i < 110; i++) {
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

void beasts_hurt(V3 from);
static void hurt_me(int fx, V3 from)
{
    void *pm = game_player(), *scene = il2_ref(pm, f_scene);
    if (fx >= 2) { dungeon_hit_me(fx - 1, from); return; }   // 2: one health, 3: two
    if (inside() || dead_or_grabbed()) return;
    if (fx == 1) { if (now_s() > slow_until) tell("You are stuck in a web! You can hardly move"); slow_until = now_s() + 6; return; }
    if (now_s() < safe_until || !on || !il2_alive(scene)) return;
    safe_until = now_s() + 8;
    tell("%s", K->got);
    records_by_boss(-1);
    il2_call(m_reset, scene, 0);
}

// ---- dangers: trees that shoot up, things that fly and burst, rings on the ground, and places you must leave ----

int hazard_owner;
typedef struct { int type, model, mark_model, fx, phase, owner; uint32_t go, mark; V3 a, b, s; double t0, t1, t2; float r, h; } Hz;
#define HAZARDS 72
static Hz hz[HAZARDS];
void hazard(int type, int model, V3 a, V3 b, double t0, double t1, double t2, float r, float h, V3 scale, int mark, int fx)
{
    for (int i = 0; i < HAZARDS; i++) if (!hz[i].type) { hz[i] = (Hz){ type, model, mark, fx, 0, hazard_owner, 0, 0, a, b, scale, t0, t1, t2, r, h }; return; }
}
void hazards_stop(int owner) { for (int i = 0; i < HAZARDS && owner; i++) if (hz[i].type && hz[i].owner == owner) { drop(&hz[i].go); drop(&hz[i].mark); hz[i].type = H_NONE; } }
void hazards_clear(void) { for (int i = 0; i < HAZARDS; i++) { drop(&hz[i].go); drop(&hz[i].mark); hz[i].type = H_NONE; } }
static int trees(void) { int n = 0; for (int i = 0; i < HAZARDS; i++) n += hz[i].type == H_TREE && now_s() < hz[i].t2; return n; }
static int nearest_tree(V3 p)
{
    int best = -1;
    for (int i = 0; i < HAZARDS; i++) if (hz[i].type == H_TREE && now_s() > hz[i].t1 + 1 && now_s() < hz[i].t2 - 6 && (best < 0 || hdist(p, hz[i].a) < hdist(p, hz[best].a))) best = i;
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
    for (int i = 0; i < HAZARDS; i++) {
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
                if (tr) {
                    int layer = hook_layer();
                    game_place(tr, z->a, qturn(0, fmodf(fabsf(z->a.x * 37 + z->a.z * 91), 360), 0));       // turned the same way for everyone
                    for (const Hit *h = hits_jtree; h->g; h++) boss_bar(tr, (V3){ h->a[0], h->a[1], h->a[2] }, (V3){ h->b[0], h->b[1], h->b[2] }, h->r, layer);
                }
                sfx("spikes", z->a, 1, 40, .5f);
                sfx("rumble", z->a, 1, 40, 1.3f);
                burst(M_BLEAF, vup(z->a, 4), 8, 14, 1.6f);
                burst(M_BROCK, vup(z->a, 1), 4, 10, .5f);
                dust(z->a, 9);
            }
            float k = clamp01((float)(now - z->t1) / .9f), gone = clamp01((float)(now - z->t2) / 1.5f), wide = z->h * (.35f + .65f * smooth(k)) * (1 - gone);
            k = 1 - (1 - k) * (1 - k) * (1 - k);              // fast at first, then it settles, with a little shake
            float s = z->h * (.04f + .96f * k + (k < 1 ? .03f * sinf(k * 30) * (1 - k) : 0)) * (1 - gone);
            if (tr) game_scale(tr, (V3){ wide, s, wide });
            if (have && now < z->t1 + .5 && d < z->r && head.y < z->a.y + z->h * .9f && head.y > z->a.y - 2) hurt_me(z->fx, z->a);
            if (now > z->t2 + 1.5) { drop(&z->go); z->type = H_NONE; }
        } else if (z->type == H_SHOT) {
            show_mark(z, now < z->t1, z->r);
            if (now < z->t0) continue;
            if (!z->phase) { z->phase = 1; go = simple_thing(z->model); z->go = il2_hold(go); tr = go_transform(go); if (tr) game_scale(tr, z->s); }
            float k = clamp01((float)((now - z->t0) / (z->t1 - z->t0)));
            V3 p = vup(vlerp(z->a, z->b, k), z->h * 4 * k * (1 - k)), way = vup(vsub(z->b, z->a), z->h * 4 * (1 - 2 * k));
            if (tr) game_place(tr, p, z->model == M_FEATHER ? qlook(way) : qmul(qlook(way), qturn((float)now * 400, 0, 0)));
            if (now < z->t1) continue;
            if (have && vdist(head, z->b) < z->r) hurt_me(z->fx, z->a);
            sfx(z->fx == 1 ? "splat" : z->model == M_BANANA ? "blast" : "slam", z->b, 1, 14, z->model == M_BANANA ? 1.5f : 1.1f);
            burst(z->model == M_BANANA ? M_BSPARK : z->model == M_BROCK || z->model == M_BBONE ? M_BDUST : M_BFLUFF, vup(z->b, 1), z->model == M_BBONE ? 2 : 6, 8, z->r * .25f);
            if (z->model != M_BBONE) dust(z->b, z->r);
            drop(&z->go); drop(&z->mark);
            z->type = H_NONE;
        } else if (z->type == H_RING) {
            float at = z->r * (float)(now - z->t0);
            if (have && fabsf(d - at) < 1.7f && head.y < z->a.y + z->h && head.y > z->a.y - 3) hurt_me(z->fx, z->a);
            if (now > z->t2) z->type = H_NONE;
        } else {                                             // a place: marked first, then it strikes for a while
            show_mark(z, now >= z->t0 && now < (z->model == M_BPOOL ? z->t2 : z->t1), z->r);
            if (now < z->t1) continue;
            if (!z->phase) {
                z->phase = 1;
                if (z->model) { go = simple_thing(z->model); z->go = il2_hold(go); tr = go_transform(go); if (tr) game_place(tr, z->a, qturn(0, rnd(0, 360), 0)); }
                if (z->model == M_BOLT) { sfx("blast", z->a, 1, 30, 1.8f); burst(M_BSPARK, vup(z->a, 1), 5, 10, 1); }
                else if (z->model == M_BSTAB) sfx("spikes", z->a, .9f, 12, 1.2f);
                else if (z->model == M_EARTHSPIKE) { sfx("stonespike", z->a, 1, 70, rnd(.8f, 1.15f)); burst(M_BROCK, vup(z->a, 2), 5, 16, 2.2f); dust(z->a, z->r * 1.5f); }
                else if (z->model == M_BPOOL) sfx("sizzle", z->a, .8f, 10, 1);
                else if (z->fx >= 2 && z->r < 3) sfx("throw", z->a, .6f, 4, 1.6f);
                else { sfx("slam", z->a, 1, 20, .8f); for (int k = 0; k < 5; k++) dust(vadd(z->a, vmul(rball(), z->r * .7f)), z->r * .6f); }
            }
            float k = clamp01((float)(now - z->t1) / .15f) * clamp01((float)(z->t2 - now) / .2f);
            if (tr) game_scale(tr, (V3){ z->s.x, z->s.y * (z->model == M_BOLT ? 1 : k), z->s.z });
            if (have && d < z->r && head.y < z->a.y + z->h && head.y > z->a.y - 3) hurt_me(z->fx, z->a);
            if (now > z->t2) { drop(&z->go); drop(&z->mark); z->type = H_NONE; }
        }
    }
}

void beasts_hurt(V3 from) { hurt_me(0, from); }

// ---- building it ----

/// His trees go back into the ground.
static void fell_trees(void)
{
    for (int i = 0; i < HAZARDS; i++) if (hz[i].type == H_TREE && hz[i].t2 > now_s()) hz[i].t2 = now_s();
    grove_made = 0;
    drop(&load_);
}

/// Other graphics: it is built again.
void beasts_again(void)
{
    for (int i = 0; i < 110; i++) drop(&bits[i].go);
    if (dying) return;
    drop(&root); drop(&bar);
    il2_drop(fill);
    fill = 0;
    for (int i = 0; i < SEGS; i++) drop(&seg[i]);
}

static void own_gone(void);
static void remove_it(void)
{
    on = 0;
    act = -1;
    dying = 0;
    quiet = now_s() + 3;                                     // late messages must not bring it back
    for (int i = 0; i < 24; i++) { il2_drop(part[i]); part[i] = 0; }
    for (int i = 0; i < SEGS; i++) drop(&seg[i]);
    drop(&root); drop(&bar);
    il2_drop(fill);
    fill = 0;
    fell_trees();
    drop(&thread_);
    own_gone();
}

static int seg_wants(int i)
{
    if (i == SEGS - 1) return M_WYRMTAIL;
    for (int k = 0; k < 4; k++) if (guard_seg[k] == i) return health[k] > 0 ? M_WYRMARM : M_WYRMSEG;
    return M_WYRMSEG;
}

static void bars(void *tr, const Hit *h, char only, int layer)
{
    for (; h->g; h++) if (!only || h->g == only) boss_bar(tr, (V3){ h->a[0], h->a[1], h->a[2] }, (V3){ h->b[0], h->b[1], h->b[2] }, h->r, layer);
}

static int build(void)
{
    void *mat = paint_of(K->model), *go = mat ? thing("DoggoLeveling_Beast", 0, shown, 0, 0) : 0;
    if (!go) return 0;
    root = il2_hold(go);
    game_scale(go_transform(go), (V3){ K->scale, K->scale, K->scale });
    for (int i = 0; i < 24; i++) { il2_drop(part[i]); part[i] = 0; }
    int layer = hook_layer();
    for (int i = 0; K->groups[i]; i++) {
        char g = K->groups[i], up = 0;
        for (const char *p = K->parents; *p; p += 2) if (*p == g) up = p[1];
        V3 at = pivot_of(K->model, g);
        if (up) at = vsub(at, pivot_of(K->model, up));
        void *o = thing("part", up ? P(up) : go_transform(go), at, mesh_of(K->model, g), mat);
        part[i] = o ? il2_hold(o) : 0;
        if (o) bars(go_transform(o), K->hits, g, layer);     // something for hooks, spears and blades to touch, on every part
    }
    void *b = simple_thing(M_BARBACK), *f = b ? thing("fill", go_transform(b), (V3){ -5, 0, -.08f }, mesh_of(K->fill, 'b'), paint_of(K->fill)) : 0;
    bar = b ? il2_hold(b) : 0;
    fill = f ? il2_hold(f) : 0;
    for (int i = 0; i < 4; i++) shown_legs[i] = 1;
    trail_n = 0;
    return 1;
}

static V3 spot_at_(int i)
{
    const Weak *s = &K->spot[i];
    V3 at = { s->at[0], s->at[1], s->at[2] };
    if (kind == B_WYRM) { void *tr = go_transform(il2_held(seg[i == CORE ? SEGS - 1 : guard_seg[i]])); return tr ? tr_point(tr, at) : vup(shown, -50); }
    void *tr = P(s->g);
    return tr ? tr_point(tr, at) : shown;
}

/// His jungle: nine giant trees around his place. Everyone works out the same ones from where that is.
static void grove(double when, int erupt)
{
    if (grove_made) return;
    grove_made = 1;
    rs = (uint32_t)(int32_t)floorf(home.x) * 73856093u ^ (uint32_t)(int32_t)floorf(home.z) * 19349663u;
    for (int i = 0; i < 9; i++) {
        float a = (i * 40 + rr() * 22) * PI / 180, d = 24 + rr() * 22, h = 32 + rr() * 10;
        V3 p = { home.x + sinf(a) * d, home.y, home.z + cosf(a) * d };
        p.y = floor_at(p, home.y);
        hazard(H_TREE, M_JTREE, p, p, now_s(), erupt ? when + .2 + i * .16 : when - 5, now_s() + 1e6, 4.5f, h, (V3){ 1, 1, 1 }, M_BMARK, 0);
    }
}

// ---- what the host decides ----

static void send_state(int sure)
{
    next_send = now_s() + (act >= 0 ? .1 : .2);
    if (now_s() > next_full) { next_full = now_s() + 3; sure = 1; }
    heard = now_s();
    net_msg(sure, 0, "beast", "ivfIffifviv", kind, pos, (double)yaw, health, 5, (double)strength, now_s() - born, act, now_s() - act_at, aim, seq, home);
}

static void jk_wake(float t, V3 *p, float *turn_);
static void jack_weaken(void);
static void jack_dying(void);
static void own_start(void);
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
    if (which != B_RIPPER && which != B_JACK) where = forest_clear(where, 9);
    home = where;
    V3 out = { where.x - caller.x, 0, where.z - caller.z };
    out = vlen(out) > 2 ? vunit(out) : (V3){ 0, 0, 1 };
    strength = frost_crowd(2 + beasts_now());
    for (int i = 0; i < 5; i++) { health[i] = most(i); had[i] = 1; }
    helped_n = raged = 0;
    last_act = target = want = -1;
    on = 1;
    born = now_s();
    orbit = 0;
    gy = home.y;
    pos = shown = home;
    if (OWN) own_start();
    if (kind == B_MONKEY) { pos = vadd(home, vmul(out, 150)); pos.y = floor_at(pos, home.y); shown = pos; }
    if (LIKE == B_ROC || which == B_WIDOW) pos = shown = vup(home, which != B_WIDOW ? 150 : 70);
    if (which == B_WYRM || which == B_KRAKEN || which == B_GOLEM) pos = shown = vup(home, which != B_WYRM ? -22 : -10);
    yaw = facing = yaw_of(vmul(out, -1));
    if (which == B_RIPPER) { pos = shown = (V3){ 0, home.y, -560 }; yaw = facing = 0; }           // outside, behind the back wall
    if (which == B_JACK) { jk_wake(0, &pos, &yaw); shown = pos; facing = yaw; }                      // asleep in his house
    drop(&root);
    fell_trees();
    begin(A_ARRIVE, home);
    next_attack = born + length[kind][A_ARRIVE] + 1;
    frost_announce(K->arrives);
}

void beasts_weaken(int percent)
{
    if (!am_host || !on) return;
    if (kind == B_JACK) { jack_weaken(); return; }
    if (kind == B_GOLEM) { if (percent > 50) health[CORE] = 1; } else
    for (int i = OWN ? CORE : 0; i < 5; i++) if (health[i] > 0) { health[i] = (int)(health[i] * (100ll - percent) / 100); if (health[i] < 1) health[i] = 1; }
    send_state(1);
}

void beasts_dismiss(void) { if (am_host && on) { net_msg(1, 0, "beastgone", ""); remove_it(); } }

static void die(void) { on = 0; act = -1; dying = now_s(); quiet = now_s() + 7; sfx("death", shown, 1, 60, K->pitch); }

/// A golden ring, or a patch of feathers, bursts into pieces that fly off and fall down.
static void shatter(int i)
{
    V3 c = spot_at_(i);
    int monkey = kind != B_ROC, n = monkey ? 14 : 10, chip = M_RINGBIT;
    float wide = (monkey ? .28f : .4f) * K->scale;
    for (int k = 0; k < n; k++) {
        float a = k * 2 * PI / n;
        V3 out = { sinf(a), rnd(-.25f, .35f), cosf(a) };
        beast_bit(monkey ? k % 5 == 4 && kind == B_MONKEY ? M_GEMBIT : chip : k % 2 ? M_FEATHER : M_BFLUFF, vadd(c, vmul(out, wide)), vup(vmul(out, rnd(7, 13)), rnd(3, 9)), 2.2f, monkey ? rnd(.9f, 1.5f) : rnd(1, 2), .02f, 1);
    }
    for (int k = 0; k < 5; k++) beast_bit(M_BSPARK, c, vmul(rball(), 12), .7f, 1.1f, .02f, 1);
    sfx("tink", c, 1, 26, .5f);
}

static void damage(int spot, int amount, int by)
{
    if (!on || spot < 0 || spot > CORE || health[spot] <= 0 || (!OWN && (spot == CORE) != (guards_left() == 0))) return;
    int known = 0;
    for (int i = 0; i < helped_n; i++) known |= helped[i] == by;
    if (!known && helped_n < 24) helped[helped_n++] = by;
    health[spot] -= amount > 1 ? amount : 1;
    if (health[spot] < 0) health[spot] = 0;
    if (spot == CORE && !raged && health[CORE] > 0 && health[CORE] < most(CORE) / 2) {
        raged = 1;                                           // once
        if (health[CORE] < most(CORE) * 2 / 5) health[CORE] = most(CORE) * 2 / 5;
        if (!OWN) health[0] = health[1] = most(0) * 3 / 5;
        begin(A_ROAR, pos);
        next_attack = now_s() + length[kind][A_ROAR] + .5;
        if (kind == B_WIDOW && !titans_hidden()) for (int i = 0; i < 3; i++) spawn_titan("Crawler", 0);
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
    extra_boss_nape(spot_at_(CORE), shown.y);
    pr_won_boss(K->stat, K->name);                           // the reward is for every player in the server, also those who never got a cut in
    net_msg(1, 0, "beastwin", "i", kind);
}

/// Three of his trees to swing through: the one closest to him, one on the way, and the one closest to you. 0 = not enough trees.
static int swing_plan(V3 to)
{
    V3 feet[40], mid = vlerp(pos, to, .5f), goal[3] = { pos, mid, to };
    float high[40];
    int n = 0, pick[3] = { -1, -1, -1 };
    for (int i = 0; i < HAZARDS && n < 12; i++) if (hz[i].type == H_TREE && now_s() > hz[i].t1 + 2 && now_s() < hz[i].t2) { feet[n] = hz[i].a; high[n++] = hz[i].h; }
    n += ruins_trees(mid, 60, 26, feet + n, high + n, 28);   // and the big trees of the map itself
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < n; i++) if (i != pick[0] && i != pick[1] && (pick[k] < 0 || hdist(feet[i], goal[k]) < hdist(feet[pick[k]], goal[k]))) pick[k] = i;
    if (pick[1] < 0) return 0;
    if (pick[2] < 0) pick[2] = pick[0];
    for (int k = 0; k < 3; k++) sw[k] = vup(feet[pick[k]], fminf(high[pick[k]] * .8f, 40) - 21);     // he hangs under a branch by one arm
    return 1;
}

static void walk_to(V3 to, float speed, float dt)
{
    if (kind != B_RIPPER && hdist(to, pos) > 12) to = ways_corner(1, pos, to);          // the game's own way there. The Wall Ripper goes through houses
    V3 way = { to.x - pos.x, 0, to.z - pos.z };
    float d = vlen(way);
    if (d < .5f) return;
    way = vmul(way, 1 / d);
    int walls = kind == B_GOLEM || kind == B_SAMURAI;        // they go around walls. The Monkey King and the Widow Queen break what stands in their way, and the Lumberjack lives in the forest
    if (walls && d > 3) way = ahead(ways_steer_for(1, pos, to));
    yaw = yaw_of(way);
    if (!(kind == B_JACK && act == A_3)) speed *= clampf(1.25f - fabsf(angle_to(facing, yaw)) / 80, .12f, 1);      // first it has to turn around
    V3 then = vadd(pos, vmul(way, fminf(speed * dt, d)));
    pos = walls ? ways_step_for(1, pos, then) : then;
    flat = way;
}

static int own_lead(float dt, V3 T, int has, float d, float speed, V3 O, V3 *to);
static void own_acting(V3 head, int have, float dt);
static void own_pose(float t, float w, float *pitch, float *roll, float *lift, float dt);
static int own_hit(V3 p, float reach, int amount);
static int own_aim(V3 from, V3 dir, float far, V3 *out);
static void own_tick(void);
static void own_heard(int what, int amount, int by);
static void barrel_back(int id, int amount);
static void lead(float dt)
{
    double now = now_s();
    float t = (float)(now - act_at);
    if (now > next_target) {
        next_target = now + 1.5;
        float near = 1e9f, crowd = frost_crowd(2 + beasts_now());
        target = -1;
        for (int i = 0; i < people_n; i++) {
            Person *p = &people[i];
            if (!p->has_mod || !p->seen || in_arena(p->head) || hdist(p->head, pos) > near) continue;
            near = hdist(p->head, pos);
            target = p->actor;
        }
        if (fabsf(crowd - strength) > .01f) { for (int i = kind == B_GOLEM ? 5 : OWN ? CORE : 0; i < 5; i++) if (health[i] > 0) { health[i] = (int)(health[i] * crowd / strength + .5f); if (health[i] < 1) health[i] = 1; } strength = crowd; }
    }
    int k = person_of(target), has = k >= 0 && people[k].seen;
    V3 T = has ? people[k].head : home, O = { home.x + cosf(orbit) * 42, home.y + 30 + sinf(orbit * 2) * 4, home.z + sinf(orbit) * 42 };
    float d = hdist(T, pos), speed = (raged ? 1.35f : 1) * (hard_of(2 + beasts_now()) ? 1.2f : 1);
    if (now > next_ground) { next_ground = now + .2; gy = floor_at(pos, LIKE == B_ROC || act == A_ARRIVE ? home.y : gy); }
    if (act >= 0 && t > act_length(act)) { last_act = act; act = -1; next_attack = now + (raged ? 1 : 2.2) * (hard_of(2 + beasts_now()) ? .6 : 1); from = pos; }
    if (LIKE == B_ROC) orbit += (raged ? .5f : .35f) * dt;
    int a = act, pick = -1;
    float r = rnd(0, 1);
    if (OWN) {
        V3 to = T;
        pick = own_lead(dt, T, has, d, speed, O, &to);
        if (pick >= 0) begin(pick, to);
        if (now > next_send) send_state(0);
        return;
    }
    switch (LIKE) {
    case B_MONKEY:
        if (a == A_ARRIVE) {
            if (t < 4.4f) { V3 p = vlerp(from, home, smooth(t / 4.4f)); pos = (V3){ p.x, gy, p.z }; yaw = yaw_of(vsub(home, from)); }
            else pos = vup(home, t < 5.2f ? 56 * (t - 4.4f) / .8f * (1 - (t - 4.4f) / .8f) : 0);
        } else if (a == A_3) { float q = clamp01((t - .5f) / 1.1f); pos = vup(vlerp(from, aim, q), 40 * q * (1 - q)); }
        else if (a == A_5) {                                 // up into a tree, from tree to tree like on a rope, and down on you
            V3 was = pos;
            if (t < 1) { float q = smooth(t); pos = vup(vlerp(from, sw[0], q), 32 * q * (1 - q)); }
            else if (t < 3.6f) { int k = t < 2.3f ? 0 : 1; float q = smooth((t - (k ? 2.3f : 1)) / 1.3f); pos = vup(vlerp(sw[k], sw[k + 1], q), -9 * sinf(q * PI)); }
            else if (t < 4.8f) pos = vup(sw[2], sinf((t - 3.6f) * 4) * .6f);
            else { float q = clamp01(t - 4.8f); pos = vup(vlerp(sw[2], aim, q * q), 24 * q * (1 - q)); }
            V3 way = t > 3.6f && t < 4.8f ? vsub(aim, pos) : vsub(pos, was);
            way.y = 0;
            if (vlen(way) > .02f) yaw = yaw_of(way);
        } else if (a == A_6) yaw = yaw_of(vsub(t < 1 ? prey.at : aim, pos));
        else if (a < 0) {
            pos.y = gy;
            if (has && d > 3) yaw = yaw_of(vsub(T, pos));
            if (want == A_6) {                               // to the house or tree that he is going to throw
                if (now > want_until) want = -1;
                else if (hdist(prey.at, pos) > 10 + fminf(fmaxf(prey.half.x, prey.half.z), 6)) walk_to(prey.at, 14 * speed, dt);
                else { want = -1; pick = A_6; }
            } else if (want == A_2) {                        // he needs bananas: to the nearest tree first
                int tree = nearest_tree(pos);
                if (tree < 0) want = -1;
                else if (hdist(hz[tree].a, pos) > 11) walk_to(hz[tree].a, 12 * speed, dt);
                else { want = -1; pick = A_2; }
            } else if (now < next_attack || !has) { if (has && d > 22) walk_to(T, 9 * speed, dt); }
            else if (length[kind][A_6] > 0 && last_act != A_6 && rnd(0, 1) < .3f && ruins_near(pos, 45, R_TREE | R_HOUSE | R_OTHER, 4, &prey)) { want = A_6; want_until = now + 5; }
            else if (d < 15 && last_act != A_4 && r < .5f) pick = A_4;
            else if (length[kind][A_5] > 0 && last_act != A_5 && rnd(0, 1) < .4f && swing_plan(T)) pick = A_5;
            else if (kind != B_MONKEY && last_act != A_2 && r < .5f) pick = A_2;
            else if (kind == B_MONKEY && trees() > 0 && last_act != A_2 && r < .6f) want = A_2;
            else if (d > 26 && r < .85f) pick = A_3;
            else pick = last_act != A_1 ? A_1 : raged ? A_ROAR : A_3;
        }
        break;
    case B_ROC:
        if (a == A_ARRIVE) pos = vup(O, 150 * (1 - smooth(t / 4)));
        else if (a == A_HURT) pos = vlerp(from, (V3){ from.x, gy + 2, from.z }, smooth(t));
        else if (a == A_1) { pos = t < .6f ? pos : t < 1.8f ? vlerp(from, aim, smooth((t - .6f) / 1.2f)) : vlerp(aim, O, smooth((t - 1.8f) / 1.6f)); if (t > .6f && t < 1.8f) yaw = yaw_of(vsub(aim, from)); }
        else if (a == A_4) { V3 back = { from.x - aim.x, 0, from.z - aim.z }; back = vlen(back) > 1 ? vunit(back) : (V3){ 0, 0, 1 }; pos = vlerp(from, vup(vadd(aim, vmul(back, 25)), 9), smooth(t / .8f)); yaw = yaw_of(vmul(back, -1)); }
        else if (a == A_6) {                                 // on the highest roof around, then off again
            V3 top = { prey.at.x, prey.at.y + prey.half.y + 5, prey.at.z };
            pos = t < 1.5f ? vlerp(from, top, smooth(t / 1.5f)) : t < 4.8f ? top : vlerp(top, O, smooth((t - 4.8f) / 1.2f));
            yaw = yaw_of(t < 1.5f ? vsub(top, from) : vsub(aim, pos));
        } else { pos = vlerp(pos, O, 1 - expf(-1.5f * dt)); yaw = yaw_of((V3){ -sinf(orbit), 0, cosf(orbit) }); if (a < 0 && now > next_attack && has) pick = last_act != A_6 && rnd(0, 1) < .28f && ruins_tallest(home, 75, &prey) ? A_6 : r < .35f ? A_1 : r < .6f ? A_2 : r < .85f ? A_3 : A_4; }
        break;
    case B_WYRM:
        if (a == A_ARRIVE || a == A_1 || a == A_6) {
            if (t < 1.2f) { V3 p = vlerp(from, aim, smooth(t)); pos = (V3){ p.x, gy - 10, p.z }; }
            else if (t < 2) pos = vup(aim, -10 + 42 * smooth((t - 1.2f) / .8f));
            else { float q = clamp01((t - 2) / 1.4f); pos = vup(vadd(aim, vmul(flat, 34 * q)), 32 - 42 * q * q); }
            yaw = yaw_of(flat);
        } else if (a == A_2) { pos.y = gy + (t < .6f ? -10 + 26 * smooth(t / .6f) : t < 2.3f ? 16 : 16 - 26 * smooth((t - 2.3f) / .7f)); yaw = yaw_of(vsub(aim, pos)); }
        else if (a == A_3) {
            float a0 = atan2f(from.z - aim.z, from.x - aim.x) + 1.2f * t;
            V3 c = { aim.x + cosf(a0) * 26, gy - .5f, aim.z + sinf(a0) * 26 };
            yaw = yaw_of(vsub(c, pos));
            pos = vlerp(from, c, smooth(t / .6f));
        } else if (a == A_HURT) { walk_to(vadd(pos, vmul(flat, 10)), 4, dt); pos.y = lerpf(pos.y, gy + 2.5f, 3 * dt); }
        else if (a < 0) {
            pos.y = lerpf(pos.y, gy - 10, 3 * dt);
            if (has && d > 12) walk_to(T, 12 * speed, dt);
            if (now > next_attack && has && last_act != A_6 && rnd(0, 1) < (d < 34 ? .3f : .02f) && ruins_near(T, 26, R_TREE | R_HOUSE | R_OTHER, 3, &prey)) pick = A_6;
            else if (now > next_attack && has && d < 34) pick = r < .4f ? A_1 : r < .6f ? A_2 : r < .85f ? A_3 : A_4;
        }
        break;
    default:
        if (a == A_ARRIVE) pos = vup(home, 70 * (1 - smooth(t / 3.5f)));
        else if (a == A_2) { float q = clamp01((t - .4f) / 1); pos = vup(vlerp(from, aim, q), 36 * q * (1 - q)); }
        else if (a == A_6) {                                 // up on a roof, and from there down on you
            V3 top = { prey.at.x, prey.at.y + prey.half.y, prey.at.z };
            if (t < 1.4f) { float q = clamp01((t - .4f) / 1); pos = vup(vlerp(from, top, q), 40 * q * (1 - q)); }
            else if (t < 4) pos = top;
            else { float q = clamp01(t - 4); pos = vup(vlerp(top, aim, q), 24 * q * (1 - q)); }
            yaw = yaw_of(vsub(t < 1.4f ? top : aim, pos));
        } else if (a < 0) {
            pos.y = gy;
            if (has && d > 3) yaw = yaw_of(vsub(T, pos));
            if (now < next_attack || !has) { if (has && d > 20) walk_to(T, 11 * speed, dt); }
            else if (last_act != A_6 && rnd(0, 1) < .28f && ruins_near(T, 45, R_HOUSE | R_OTHER | R_BIG, 4, &prey) && prey.half.x < 25 && prey.half.z < 25) pick = A_6;
            else if (last_act == A_1 && r < .7f) pick = A_2;
            else if (d < 16 && last_act != A_3 && r < .6f) pick = A_3;
            else pick = r < .4f ? A_1 : r < .65f && d > 14 ? A_2 : r < .85f ? A_4 : A_3;
        }
    }
    if (pick >= 0) {
        V3 to = T;
        if (kind == B_WYRM && pick == A_6) { to = prey.at; to.y = gy; }
        else if (!(LIKE == B_ROC && pick == A_1)) to.y = floor_at(T, T.y - 1.5f);
        begin(pick, to);
    }
    if ((LIKE == B_MONKEY || kind == B_WIDOW) && now > next_wreck && pos.y < gy + 3) { next_wreck = now + .25; ruins_smash(vup(pos, 3), LIKE == B_MONKEY ? 4.5f : 5, 2); }       // it walks right through them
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
    if (OWN) { own_acting(head, have, dt); return; }
    switch (LIKE) {
    case B_MONKEY:
        if (act == A_ARRIVE) {
            if (cue(0, 0)) sfx("roar", body, 1, 250, K->pitch);
            if (kind == B_MONKEY && cue(2, 3)) grove(act_at + 5.2, 1);           // the circles show where his trees will come up
            if (cue(3, 5.5f) && am_host) for (int i = 0; i < HAZARDS; i++) if (hz[i].type == H_TREE) ruins_smash(vup(hz[i].a, 2), 3, 1);    // they come up through the houses
            if (cue(1, 5.2f)) { if (am_host) ruins_smash(vup(home, 2), 14, 6); ring(home); sfx("slam", home, 1, 80, .6f); sfx("blast", home, 1, 80, .5f); for (int i = 0; i < 10; i++) dust(vadd(home, vmul(ahead(i * 36), 9)), 9); burst(M_BROCK, home, 10, 16, .8f); }
        } else if (act == A_ROAR) { for (int i = 0; i < 3; i++) if (cue(i, .7f + i * .5f)) { ring(shown); sfx("slam", shown, 1, 50, .9f); } }
        else if (act == A_1) {                               // a slam shakes the bananas out of his trees
            if (cue(0, .25f)) for (int i = 0; i < HAZARDS; i++) {
                Hz *z = &hz[i];
                if (z->type != H_TREE || now < z->t1 + 1 || now > z->t2) continue;
                rs = (uint32_t)(seq * 7919) + (uint32_t)(int32_t)floorf(z->a.x) * 31u + (uint32_t)(int32_t)floorf(z->a.z) * 17u;
                for (int k = 0; k < (raged ? 3 : 2); k++) {
                    V3 to = around(z->a, 4, 16), top = vup(vlerp(z->a, to, .4f), z->h * .72f);
                    float wait = 1.1f + rr() * .9f;
                    to.y = floor_at(to, z->a.y);
                    hazard(H_SHOT, M_BANANA, top, to, act_at + wait, act_at + wait + 1.1, 0, 4.5f, 1, (V3){ 2.6f, 2.6f, 2.6f }, M_BMARK, 0);
                }
            }
            if (cue(1, 1.1f)) { if (am_host) ruins_smash(vup(shown, 2), 11, 4); ring(shown); sfx("slam", shown, 1, 60, .7f); dust(shown, 12); burst(M_BROCK, shown, 6, 12, .6f); }
        } else if (act == A_2) {
            n = raged ? 5 : 3;
            for (int i = 0; i < n; i++) if (cue(i, 1 + i * .45f)) shot(M_BANANA, spot_at_(0), i == 0 ? aim : around(aim, 3, 12), 1.3f, 5.5f, 9, 2.6f, M_BMARK, 0);
        } else if (act == A_3) {
            if (cue(0, 0)) hazard(H_ZONE, 0, aim, aim, now, act_at + 1.6, act_at + 1.85, 8, 8, none, M_BMARK, 0);
            if (cue(1, 1.6f)) { ring(aim); if (am_host) ruins_smash(vup(aim, 2), 10, 4); }
        } else if (act == A_4 && cue(0, .8f)) {
            sfx("throw", body, 1, 30, .6f);
            for (int i = 0; i < 8; i++) dust(vadd(shown, vmul(ahead(i * 45), 11)), 5);
            if (have && hdist(head, shown) < 14 && head.y < shown.y + 5.5f) hurt_me(0, shown);
        } else if (act == A_5) {
            if (cue(0, 0)) { hazard(H_ZONE, 0, aim, aim, now, act_at + 5.8, act_at + 6.05, 8, 8, none, M_BMARK, 0); sfx("roar", body, 1, 120, 1.1f); }
            for (int i = 0; i < 3; i++) if (cue(1 + i, 3.8f + i * .35f)) shot(M_BANANA, spot_at_(0), i == 0 ? aim : around(aim, 3, 10), 1.2f, 5.5f, 6, 2.6f, M_BMARK, 0);
            for (int i = 0; i < 3; i++) if (cue(4 + i, 1 + i * 1.3f)) { burst(M_BLEAF, vup(shown, 20), 6, 10, 1.4f); sfx("throw", body, .8f, 40, .5f); }
            if (cue(8, 5.8f)) { if (am_host) ruins_smash(vup(aim, 2), 10, 4); ring(aim); sfx("slam", aim, 1, 60, .7f); dust(aim, 12); }
        }
        if (act == A_6) {                                    // he tears it out, holds it over his head, and throws it
            V3 hands = vlerp(spot_at_(0), spot_at_(1), .5f);
            if (cue(0, .8f)) { if (am_host) ruins_fell(prey.at); sfx("roar", body, 1, 80, K->pitch); }
            if (cue(1, .95f)) { drop(&load_); void *go = simple_thing(ruins_last() == R_TREE ? M_TRUNK : M_LUMP); load_ = il2_hold(go); if (go) game_scale(go_transform(go), (V3){ 5, 5, 5 }); }
            void *tr = go_transform(il2_held(load_));
            if (tr) game_place(tr, vup(hands, 4), qturn(0, facing, 0));
            if (cue(2, 2)) { drop(&load_); shot(ruins_last() == R_TREE ? M_TRUNK : M_LUMP, vup(hands, 4), aim, 1.4f, 9, 7, 5, M_BMARK, 0); }
            if (cue(3, 3.4f)) { for (int i = 0; i < 6; i++) beast_bit(ruins_last() == R_TREE ? M_BLEAF : M_LUMP, vup(aim, 2), vup(vmul(rball(), 14), 8), 1.6f, 1.4f, .1f, 1); dust(aim, 12); if (am_host) ruins_smash(vup(aim, 2), 8, 3); }
        } else if (load_) drop(&load_);
        if (moved > 3 && shown.y < gy + 1 && now > next_step) { next_step = now + .32; sfx("step", shown, .8f, 25, .8f); dust(shown, 4); }
        break;
    case B_ROC:
        if (act == A_ARRIVE && cue(0, 0)) sfx("roar", shown, 1, 250, K->pitch);
        if (act == A_6) {                                    // it sits on a roof, screeches, and feathers rain down all around you
            if (cue(0, 1.5f)) { sfx("slam", shown, 1, 60, .8f); for (int i = 0; i < 8; i++) dust(vadd(shown, vmul(ahead(i * 45), 7)), 6); }
            if (cue(1, 1.7f)) sfx("roar", shown, 1, 150, K->pitch);
            for (int i = 0; i < 3; i++) if (cue(2 + i, 2.1f + i * .8f)) for (int k = 0; k < (raged ? 9 : 6); k++) shot(M_FEATHER, vup(shown, 3), k == 0 ? aim : around(aim, 3, 9 + i * 6), 1.1f, 3.2f, 6, 4, M_ZMARK, 0);
            if (cue(6, 4.8f)) { sfx("launch", shown, 1, 80, .7f); if (am_host) ruins_fell(prey.at); }
        }
        if (act == A_1) { if (cue(1, 1.7f) && am_host) ruins_smash(shown, 7, 3); if (cue(0, .4f)) sfx("launch", shown, 1, 80, .7f); if (have && t > 1 && t < 2.3f && vdist(head, shown) < 9) hurt_me(0, shown); }
        else if (act == A_2) { n = raged ? 10 : 7; for (int i = 0; i < n; i++) if (cue(i, .8f + i * .16f)) shot(M_FEATHER, shown, i == 0 ? aim : around(aim, 2, 10), .8f, 3.2f, 1.5f, 4, M_ZMARK, 0); }
        else if (act == A_3) {
            if (cue(1, 1.75f) && am_host) ruins_smash(vup(aim, 2), 12, 3);
            n = raged ? 12 : 8;
            if (cue(0, .3f)) { sfx("charge", shown, 1, 120, 1); for (int i = 0; i < n; i++) zone(M_BOLT, i == 0 ? aim : around(aim, 5, 23), act_at + 1.6 + i * .22, .45f, 4.5f, 90, (V3){ 3, 1.6f, 3 }, M_ZMARK); }
        } else if (act == A_4 && t > .8f && t < 2.2f) {
            V3 f = ahead(facing), to = vsub(head, shown);
            to.y = 0;
            if (have && vlen(to) < 45 && vdot(vunit(to), f) > .5f && !inside()) push_me(vmul(f, 14 * dt));
            if (now > next_dust) { next_dust = now + .1; beast_bit(M_BFLUFF, vadd(shown, rball()), vmul(vup(f, -.2f), 40), 1, 1.5f, 2, 0); }
        }
        break;
    case B_WYRM: {
        int under = shown.y < gy - 3;
        if (under && moved > 2 && now > next_dust) { next_dust = now + .22; dust((V3){ shown.x, gy + .3f, shown.z }, 5); }
        if (have && !under && vdist(head, shown) < 6) hurt_me(0, shown);
        if (!under && act == A_3 && am_host && now > next_wreck) { next_wreck = now + .3; ruins_smash(vup(shown, 2), 5, 2); }
        if (act == A_ARRIVE || act == A_1 || act == A_6) {
            if (cue(2, 1.2f) && am_host) ruins_smash(vup(aim, 2), act == A_6 ? 5 : 8, 4);
            if (act == A_6 && cue(3, 1.3f)) for (int i = 0; i < (raged ? 9 : 6); i++) shot(ruins_last() == R_TREE ? M_TRUNK : M_LUMP, vup(aim, 14), around(aim, 9, 26), 1.3f + i * .12f, 5, 7, 2.4f, M_BMARK, 0);       // pieces of it rain down
            if (cue(0, 0)) { hazard(H_ZONE, 0, aim, aim, now, act_at + 1.2, act_at + 1.7, 7.5f, 36, none, M_BMARK, 0); sfx("rumble", aim, 1, 60, 1); }
            if (cue(1, 1.2f)) { sfx("blast", aim, 1, 80, .6f); sfx("roar", aim, 1, 80, K->pitch); burst(M_BROCK, aim, 14, 18, .9f); for (int i = 0; i < 8; i++) dust(vadd(aim, vmul(ahead(i * 45), 6)), 10); }
        } else if (act == A_2) { n = raged ? 5 : 3; for (int i = 0; i < n; i++) if (cue(i, 1.1f + i * .3f)) shot(M_BROCK, vup(shown, 2), i == 0 ? aim : around(aim, 3, 12), 1.2f, 5, 8, 2.2f, M_BMARK, 0); }
        else if (act == A_4 && cue(1, 1.9f)) { if (am_host) ruins_smash(vup(aim, 2), 9, 4); }
        else if (act == A_4 && cue(0, 0)) { hazard(H_ZONE, 0, aim, aim, now, act_at + 1.8, act_at + 2.4, 10, 3.2f, none, M_BMARK, 0); sfx("rumble", aim, 1, 60, 1.2f); }
        break; }
    default:
        if (act == A_ARRIVE && cue(0, 3.5f)) { sfx("slam", home, 1, 60, 1); dust(home, 10); sfx("growl", body, 1, 80, K->pitch); }
        if (act == A_1) { n = raged ? 5 : 3; for (int i = 0; i < n; i++) if (cue(i, .8f + i * .4f)) shot(M_BWEB, vadd(body, vmul(ahead(facing), 5)), i == 0 ? aim : around(aim, 3, 11), 1, 4.5f, 4, 2.5f, M_GMARK, 1); }
        else if (act == A_2) {
            if (cue(0, 0)) hazard(H_ZONE, 0, aim, aim, now, act_at + 1.4, act_at + 1.65, 7, 7, none, M_BMARK, 0);
            if (cue(1, 1.4f)) { dust(aim, 10); if (am_host) ruins_smash(vup(aim, 2), 7, 3); }
        } else if (act == A_6) {                             // from the roof: webs in a fan, then she drops on you and the house gives way
            if (cue(0, 1.4f)) { sfx("slam", shown, 1, 40, 1.2f); dust(shown, 9); sfx("growl", body, 1, 80, K->pitch); }
            n = raged ? 7 : 5;
            for (int i = 0; i < n; i++) if (cue(1 + i, 1.8f + i * .3f)) shot(M_BWEB, vadd(body, vmul(ahead(facing), 5)), i == 0 ? aim : around(aim, 3, 12), 1.1f, 4.5f, 4, 2.5f, M_GMARK, 1);
            if (cue(10, 3.4f)) hazard(H_ZONE, 0, aim, aim, now, act_at + 5, act_at + 5.25, 8, 7, none, M_BMARK, 0);
            if (cue(11, 4) && am_host) ruins_fell(prey.at);
            if (cue(12, 5)) { dust(aim, 12); sfx("slam", aim, 1, 50, .9f); if (am_host) ruins_smash(vup(aim, 2), 7, 3); }
        } else if (act == A_3) { n = raged ? 7 : 5; if (cue(0, .3f)) for (int i = 0; i < n; i++) zone(M_BSTAB, i == 0 ? aim : around(aim, 2, 10), act_at + 1 + i * .2, .5f, 3, 8, (V3){ 4.5f, 2.6f, 4.5f }, M_BMARK); }
        else if (act == A_4) { n = raged ? 7 : 5; if (cue(0, .6f)) { sfx("breath", body, 1, 40, 1.5f); for (int i = 0; i < n; i++) zone(M_BPOOL, around(i % 2 ? aim : shown, 4, 16), act_at + 1.5 + i * .12, 9, 5.5f, 2.5f, (V3){ 5.5f, 3, 5.5f }, M_GMARK); } }
        if (moved > 3 && now > next_step) { next_step = now + .18; sfx("step", shown, .5f, 20, 1.8f); }
    }
}

/// What makes them look alive between attacks: sparks around the Roc, the thread of the Widow, sand that runs off the Wyrm.
static void extras(void)
{
    double now = now_s();
    static double next;
    if (kind == B_WIDOW) {                                   // she comes down on a thread
        int hangs = act == A_ARRIVE && now - act_at < 3.6;
        void *go = il2_held(thread_);
        if (hangs && !il2_alive(go)) { il2_drop(thread_); go = simple_thing(M_BFLUFF); thread_ = il2_hold(go); }
        if (!hangs && thread_) drop(&thread_);
        if (hangs && go) { float len = home.y + 80 - shown.y; void *tr = go_transform(go); game_place(tr, vup(shown, 8 + len / 2), qturn(0, 0, 0)); game_scale(tr, (V3){ .35f, len, .35f }); }
    }
    if (now < next) return;
    next = now + (raged ? .09 : .16);
    if (kind == B_DRAGON) beast_bit(rand() % 3 ? M_BSPARK : M_BURST, vadd(vup(shown, 7), vmul(rball(), 6)), (V3){ 0, 3, 0 }, .8f, raged ? 1.2f : .7f, .05f, 0);
    else if (kind == B_SAMURAI) beast_bit(M_BFLUFF, vadd(vup(shown, 2), vmul(rball(), 4)), (V3){ 0, 2.5f, 0 }, 1.2f, raged ? 1.2f : .7f, .6f, 0);
    else if (kind == B_GOLEM && moved > 1) beast_bit(M_BROCK, vadd(vup(shown, 8), vmul(rball(), 5)), (V3){ 0, -2, 0 }, .9f, .35f, .02f, 1);
    else if (kind == B_ROC) {                                     // the storm it carries
        void *tr = P(rand() % 2 ? 'v' : 'u');
        if (tr) beast_bit(M_BSPARK, tr_point(tr, (V3){ rnd(-1.5f, 1.5f), 0, rnd(-.6f, .2f) }), vup(vmul(rball(), 3), -4), .7f, raged ? 1.3f : .8f, .02f, 1);
        if (raged && rand() % 3 == 0) beast_bit(M_BFLUFF, vadd(shown, vmul(rball(), 9)), vmul(rball(), 6), .8f, 2, 3, 0);
    } else if (kind == B_WYRM && shown.y > gy - 1 && moved > 2) {
        void *tr = go_transform(il2_held(seg[rand() % SEGS]));
        if (tr) dust(vup(game_pos(tr), -1), 5);
    } else if (kind == B_MONKEY && raged && rand() % 2) beast_bit(M_BSPARK, vadd(spot_at_(4), vmul(rball(), 2)), (V3){ 0, 3, 0 }, .6f, .9f, .02f, 0);
    else if (kind == B_WIDOW && raged) beast_bit(M_BGOO, vadd(vup(shown, 3), vmul(rball(), 4)), (V3){ 0, -6, 0 }, .7f, .7f, .02f, 1);
}

static void own_limbs(float t, float w, float *sl, float *sr, float *el, float *er, float *zl, float *zr, float *hl, float *hr, float *kl, float *kr, float *pitch, float *roll, float *lift, float *head, float dt);
static void pose(float dt)
{
    float t = act >= 0 ? (float)(now_s() - act_at) : 0, w = (float)fmod(now_s() * 6.283, 6283), pitch = 0, roll = 0, lift = 0;
    void *tr = go_transform(il2_held(root));
    stride += moved * dt * (kind == B_WIDOW ? .8f : .3f);
    float s = sinf(stride), walking = clamp01(moved / 4);
    switch (LIKE) {
    case B_KRAKEN: {                                         // eight arms that sway, each with a joint in the middle
        static const char upper[] = "1234uvfg", lower[] = "ABCDEFGN";
        static const float deg[8] = { 40, -40, 85, -85, 125, -125, 165, -165 };
        for (int i = 0; i < 8; i++) {
            float out = 9 * sinf(w * .35f + i * 1.3f), curl = 14 * sinf(w * .35f + i * 1.3f - .9f), side = 8 * sinf(w * .22f + i * 2);
            if (act == A_1 && i < (raged ? 3 : 2)) { float s_ = t - i * .35f, up = smooth(s_ / 1) * (s_ < 1.15f), down = clamp01((s_ - 1.15f) / .15f) * (s_ < 2.2f); out = -38 * up + 62 * down; curl = -20 * up + 48 * down; side = 0; }
            if (act == A_4) { float k = smooth(t / .8f) * (t < 1.9f); out = lerpf(out, 58, k); curl = lerpf(curl, 30, k); }
            if (act == A_ARRIVE || act == A_5) { out -= 14; curl -= 20; }
            if (act == A_6) { float k = smooth(t / .6f) * (t < 2.1f); out = lerpf(out, -26, k); curl = lerpf(curl, -34, k); }
            if (act == A_HURT) { out += 22 * sinf(t * 14 + i); curl += 26 * sinf(t * 11 + i); }
            float a = deg[i] * PI / 180, h = out * PI / 360, c = curl * PI / 360;
            V3 ax = { cosf(a), 0, -sinf(a) };
            void *u = P(upper[i]), *l = P(lower[i]);
            if (u) tr_turn(u, qmul(qturn(0, side, 0), (Q4){ ax.x * sinf(h), 0, ax.z * sinf(h), cosf(h) }));
            if (l) tr_turn(l, (Q4){ ax.x * sinf(c), 0, ax.z * sinf(c), cosf(c) });
        }
        if (act == A_4 && t > .9f && t < 1.8f) facing += 520 * dt;
        pitch = act == A_2 ? -12 * smooth(t / .5f) : act == A_ROAR ? -14 : 3 * sinf(w * .2f);
        roll = act == A_HURT ? 9 * sinf(t * 9) : 0;
        break; }
    case B_MONKEY: {                                         // shoulders and elbows, hips and knees
        float sl = s * 26 * walking, sr = -sl, el = -8 - 14 * fmaxf(s, 0) * walking, er = -8 - 14 * fmaxf(-s, 0) * walking, zl = 0, zr = 0;
        float hl = -sl * .8f, hr = -sr * .8f, kl = 20 * fmaxf(-s, 0) * walking, kr = 20 * fmaxf(s, 0) * walking, head = sinf(w * .25f) * 4, tail = sinf(w * .5f) * 18;
        int air = shown.y > gy + 2.5f;
        if (act == A_ARRIVE && t < 4.4f && kind == B_MONKEY) {        // he gallops in on all fours
            float g = sinf(stride * 1.4f);
            sl = sr = 42 * g; el = er = -18 - 22 * fmaxf(g, 0); hl = hr = -46 * g; kl = kr = 12 + 44 * fmaxf(-g, 0); pitch = 9 * g; lift = .12f * fabsf(g);
        } else if (OWN) {
        } else if (act == A_1) {
            float up = smooth(t / .9f) * (t < 1.1f), down = clamp01((t - 1.1f) / .12f);
            sl = sr = -165 * up + 16 * down; el = er = -28 * up; pitch = -24 * up + 14 * down * (t < 1.7f); head = -25 * up;
        } else if (act == A_6) {                             // bends down, tears it out, holds it up, throws
            float up = smooth((t - .8f) / .4f) * (t < 2), thrown = clamp01((t - 2) / .15f) * (t < 2.7f), bend = smooth(t / .5f) * (t < .9f);
            sl = sr = -40 * bend - 168 * up - 55 * thrown; el = er = -30 * bend - 14 * up; pitch = 22 * bend - 12 * up + 16 * thrown; head = -10 * up;
        } else if (act == A_2) {
            float go = fmodf(fmaxf(t - .55f, 0), .45f) / .45f, th = t < .55f ? 0 : smooth(go * 2.2f) * (go < .6f);
            sr = t < .55f ? -165 * smooth(t / .55f) : -165 + 120 * th; er = t < .55f ? -70 * smooth(t / .55f) : -70 + 62 * th; pitch = -8; head = -10;
        } else if (act == A_ROAR) { sl = sr = -38; zl = 24; zr = -24; el = -105 + 32 * sinf(w * 5); er = -105 - 32 * sinf(w * 5); pitch = -16; head = -28; }
        else if (act == A_4) { float k = smooth((t - .3f) / .3f) * (t < 1.5f); zl = -72 * k; zr = 72 * k; sl = sr = -20 * k; if (t > .4f && t < 1.4f) facing += 720 * dt; tail = 60; }
        else if (act == A_5 && t < 4.8f) {                   // hanging by one arm, the other one free
            int right = t < 1 || (t >= 2.3f && t < 3.6f);
            float swing = t < 3.6f ? sinf(w * .75f) * 14 : sinf(w * 1.2f) * 6, th = 0;
            for (int i = 0; i < 3; i++) { float q = t - (3.8f + i * .35f); if (q > -.25f && q < .3f) th = 1 - fabsf(q - .02f) * 3.5f; }
            if (right) { sr = -176; er = -4; sl = -50 - 90 * th; el = -85 + 60 * th; zr = -6; } else { sl = -176; el = -4; sr = -50 - 90 * th; er = -85 + 60 * th; zl = 6; }
            hl = 18 + swing; hr = 18 - swing; kl = 55 + swing; kr = 55 - swing; roll = (right ? -20 : 20) + swing * .6f; head = -15; tail = swing * 3; air = 0;
        } else if (act == A_HURT) { pitch = 14 * sinf(t * 9) * (1 - t / 2); roll = 10 * sinf(t * 7); sl = sr = -60; el = er = -100; head = -30; }
        if (OWN) { own_limbs(t, w, &sl, &sr, &el, &er, &zl, &zr, &hl, &hr, &kl, &kr, &pitch, &roll, &lift, &head, dt); air = 0; }
        if (air) { sl = sr = -150; el = er = -30; hl = hr = -70; kl = kr = 95; pitch = -15; }
        turn('l', sl, 0, zl); turn('u', el, 0, 0); turn('r', sr, 0, zr); turn('v', er, 0, 0);
        turn('2', hl, 0, 0); turn('4', kl, 0, 0); turn('1', hr, 0, 0); turn('3', kr, 0, 0);
        turn('t', 0, tail, 0); turn('h', head, sinf(w * .13f) * 8, 0);
        lift += fabsf(s) * .06f * walking;
        break; }
    case B_ROC: {                                            // each wing bends in the middle, and the tips follow a moment later
        int dive = act == A_1 && t > .6f && t < 1.8f, down = act == A_HURT;
        float beat = act == A_4 ? 2.4f : .9f, flap = sinf(w * beat) * (act == A_4 ? 40 : 28), tip = sinf(w * beat - 1.1f) * (act == A_4 ? 34 : 24) - 6;
        if (dive) { flap = -8; tip = -30; }
        if (act == A_6 && t > 1.4f && t < 4.8f) { flap = -26 + (t < 2 ? 40 * sinf(w * 2) : 3 * sinf(w * .7f)); tip = 62; }      // wings folded on its perch
        if (down) { flap = -22 + 5 * sinf(w * 2); tip = 48 + 8 * sinf(w * 2.3f); }
        turn('r', 0, dive ? 38 : 0, flap); turn('l', 0, dive ? -38 : 0, -flap);
        turn('v', 0, dive ? 30 : 0, tip); turn('u', 0, dive ? -30 : 0, -tip);
        turn('t', sinf(w * .9f) * 8 + (dive ? -10 : 0), 0, 0); turn('h', act == A_6 && t > 1.6f && t < 2.2f ? -25 : act == A_2 || act == A_3 || act == A_6 ? 28 : dive ? 12 : sinf(w * .3f) * 6, sinf(w * .2f) * 10, 0);
        turn('1', dive ? -75 : down ? 0 : 40, 0, 0); turn('2', dive ? -75 : down ? 0 : 40, 0, 0);
        pitch = act == A_1 ? (dive ? 38 : t >= 1.8f ? -28 : 0) : act == A_4 ? -32 : 0;
        roll = act < 0 || act == A_2 || act == A_3 ? -16 : 0;
        lift = down ? .9f : 0;
        break; }
    case B_WIDOW: {                                          // eight legs, each with a knee
        static const char upper[] = "1234uvfg", lower[] = "ABCDEFGN";
        for (int i = 0; i < 8; i++) {
            float ph = (i % 2 == (i / 2) % 2 ? s : -s) * walking, side = i % 2 ? -1 : 1, up = fmaxf(ph, 0) * 16, y = ph * 14 * side, z = side * up, knee = -side * up * .7f;
            if (act == A_3 && i < 2) { float rise = smooth(t / .8f) * (t < 1), strike = clamp01((t - 1) / .1f) * (t < 2.2f); z = side * (48 * rise - 14 * strike); knee = side * (-55 * rise + 62 * strike); }
            if (((act == A_2) || (act == A_6 && (t < 1.4f || t > 4))) && shown.y > gy + 1.5f) { z = side * -24; knee = side * 40; }
            if (act == A_ARRIVE && t < 3.5f) { z = side * (-18 + 6 * sinf(w * 2 + i)); knee = side * 34; }
            if (act == A_HURT) { z = side * 10 * sinf(t * 12 + i); knee = side * 14 * sinf(t * 9 + i); }
            turn(upper[i], 0, y, z); turn(lower[i], 0, 0, knee);
        }
        turn('t', act == A_4 ? -24 * smooth(t / .6f) * (t < 2.4f) : sinf(w * .6f) * 4, 0, 0);
        turn('h', act == A_1 ? -26 : sinf(w * .8f) * 6, 0, 0);
        turn('l', sinf(w * 3) * 12, 0, 0); turn('r', -sinf(w * 3) * 12, 0, 0);
        lift = act == A_3 ? .5f * smooth(t / .8f) * (t < 1) : sinf(w * .6f) * .1f;
        pitch = act == A_1 || act == A_4 ? -14 * clamp01(t / .5f) : act == A_3 ? -10 : 0;
        break; }
    default: {                                               // the wyrm's four jaws
        float open = 10 + 6 * sinf(w * .7f);
        if ((act == A_ARRIVE || act == A_1 || act == A_6) && t > 1 && t < 2.8f) open = 46;
        if (act == A_2 && t > .8f && t < 2.3f) open = 30 + 16 * sinf(w * 2.4f);
        if (act == A_HURT) open = 28 + 10 * sinf(t * 10);
        turn('r', 0, open, 0); turn('l', 0, -open, 0); turn('1', -open, 0, 0); turn('2', open, 0, 0);
        break; }
    }
    if (dying) { float k = clamp01((float)(now_s() - dying) / 3.5f); if (kind == B_JACK) k = 0; roll += 80 * k * (kind != B_WYRM); lift -= K->wide * .17f * k * k; pitch += 20 * k; }
    if (kind == B_WYRM) {
        V3 way = trail_n > 1 ? vsub(trail[0], trail[1]) : ahead(facing);
        if (tr) game_place(tr, shown, vlen(way) > .05f ? qlook(way) : qturn(0, facing, 0));
        for (int i = 0; i < SEGS; i++) {                     // each part of its body follows the way its head went, thinner towards the tail
            int model = seg_wants(i);
            void *o = il2_held(seg[i]);
            float size = K->scale * (1 - .03f * (i + 1));
            if (!il2_alive(o) || seg_model[i] != model) {
                if (il2_alive(o) && seg_model[i] == M_WYRMARM) burst(M_BROCK, game_pos(go_transform(o)), 8, 10, .6f);
                drop(&seg[i]);
                o = simple_thing(model);
                seg[i] = il2_hold(o);
                seg_model[i] = model;
                if (o) { game_scale(go_transform(o), (V3){ size, size, size }); bars(go_transform(o), model == M_WYRMTAIL ? hits_wyrmtail : hits_wyrmseg, 0, hook_layer()); }
            }
            float want_d = (i + 1) * 5.2f * (1 - .014f * i), d = 0;
            V3 p = shown, q = shown;
            for (int j = 0; j + 1 < trail_n; j++) {
                float step = vdist(trail[j], trail[j + 1]);
                if (d + step >= want_d) { p = vlerp(trail[j], trail[j + 1], (want_d - d) / step); q = trail[j]; break; }
                d += step;
                p = trail[j + 1];
                q = trail[j];
            }
            void *st = go_transform(o);
            if (st) game_place(st, vup(p, dying ? lift * K->scale : 0), vdist(p, q) > .05f ? qlook(vsub(q, p)) : qturn(0, facing, 0));
        }
        return;
    }
    if (tr) game_place(tr, vup(shown, lift * K->scale), qturn(pitch, facing, roll));
}

static void hurt(int spot, int amount, int blade)
{
    V3 p = spot_at_(spot);
    burst(M_BSPARK, p, 4, 6, .8f);
    if (blade) { } else if (spot == CORE) tell("Weak spot hit! %d", amount); else tell("%s %d", K->hit, amount);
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
    if (OWN) { if (own_hit(p, reach, amount)) next_thrown = now_s() + .4; return; }
    int spot = spot_near(p, reach);
    if (spot < 0) return;
    next_thrown = now_s() + .4;
    hurt(spot, amount, 0);
}

/// The weak spot that can be hit now and is closest to where I point. For the boomerang.
int beasts_aim(V3 from, V3 dir, float far, V3 *out)
{
    int open = guards_left() == 0, found = 0;
    float least = .8f;
    if (!alive()) return 0;
    if (OWN) return own_aim(from, dir, far, out);
    for (int i = 0; i <= CORE; i++) {
        if (health[i] <= 0 || (i == CORE) != open) continue;
        V3 p = spot_at_(i), way = vsub(p, from);
        if (vlen(way) > far || vdot(vunit(way), dir) < least) continue;
        least = vdot(vunit(way), dir);
        *out = p;
        found = 1;
    }
    return found;
}

int beasts_touches(V3 p)
{
    if (!alive()) return 0;
    if (kind == B_WYRM) for (int i = 0; i < SEGS; i++) { void *tr = go_transform(il2_held(seg[i])); if (tr && vdist(p, game_pos(tr)) < 4.5f) return 1; }
    if (vdist(p, vup(shown, K->middle)) > K->top + 2 * K->wide) return 0;
    for (const Hit *h = K->hits; h->g; h++) {                // the same shapes that the hooks hold on to
        void *tr = P(h->g);
        if (!tr || (LEGS && strchr("1A2B3C4D", h->g) && !shown_legs[(strchr("1A2B3C4D", h->g) - "1A2B3C4D") / 2])) continue;
        V3 a = tr_point(tr, (V3){ h->a[0], h->a[1], h->a[2] }), l = vsub(tr_point(tr, (V3){ h->b[0], h->b[1], h->b[2] }), a);
        if (vdist(p, vadd(a, vmul(l, clamp01(vdot(vsub(p, a), l) / fmaxf(1e-6f, vdot(l, l)))))) < h->r * K->scale + .5f) return 1;
    }
    return 0;
}

#include "beasts2.inc"
#include "beasts3.inc"
#include "beasts4.inc"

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
        if (kind == B_JACK && il2_alive(il2_held(root))) jack_dying();
        void *tr = go_transform(il2_held(bar));
        if (tr) game_scale(tr, (V3){ .001f, .001f, .001f });
        return;
    }
    if (!on) return;
    static const float wide[BEASTS] = { 5, 6, 4, 5, 7, 6, 6, 2.2f, 0, 0 };       // trees and houses of the better Titan Forest are in their way too
    if (am_host) {
        V3 was = pos;
        lead(dt);
        if (wide[kind] > 0 && forest_shown() == 2) pos = forest_around(pos, act >= 0 ? aim : target >= 0 && person_of(target) >= 0 ? people[person_of(target)].head : home, wide[kind], fminf(vdist(was, pos), 1));
    } else if (now_s() - heard > 12) { remove_it(); return; }
    if (!il2_alive(il2_held(root))) {
        for (int i = 0; i < 24; i++) { il2_drop(part[i]); part[i] = 0; }
        il2_drop(root); il2_drop(bar); il2_drop(fill);
        root = bar = fill = 0;
        if (!build()) return;
    }
    V3 before = shown;
    if (kind == B_SAMURAI && vdist(shown, pos) > 5 && (act == A_3 || act == A_5)) facing = yaw;      // he stands somewhere else all at once
    shown = vdist(shown, pos) > (kind == B_KRAKEN ? 8 : kind == B_SAMURAI && (act == A_3 || act == A_5) ? 5 : 60) ? pos : vlerp(shown, pos, 1 - expf(-10 * dt));
    float since = act >= 0 ? (float)(now_s() - act_at) : 0;     // while it whirls around, nothing turns it back
    int whirls = kind == B_MONKEY ? act == A_4 && since > .4f && since < 1.4f : kind == B_KRAKEN ? act == A_4 && since > .9f && since < 1.8f : kind == B_JACK && act == A_3 && since > .8f && since < 3.7f;
    if (!whirls) {                                              // like a normal titan, so you can get to its side and its back
        int loose = act == A_ARRIVE || kind == B_WYRM || (kind == B_JACK && (act == J_FELLED || act == J_BURN)) || (LIKE == B_ROC && act >= 0);      // these don't turn after you
        float most = (loose ? 400 : boss_turn(hard_of(2 + beasts_now()))) * dt;
        facing += clampf(angle_to(facing, yaw) * (1 - expf(-8 * dt)), -most, most);
    }
    moved = lerpf(moved, vdist(shown, before) / fmaxf(dt, .001f), 6 * dt);
    static double next_crash;
    if (moved > 12 && wide[kind] > 0 && now_s() > next_crash && forest_shown() == 2 && forest_touch(shown, wide[kind] + .8f)) {      // it runs into something: bark and stones fly
        next_crash = now_s() + 1.3;
        V3 hit = vadd(shown, vmul(ahead(facing), wide[kind]));
        air_dust(hit, 13);
        burst(M_BLEAF, vup(hit, 12), 8, 9, 1.2f);
        for (int i = 0; i < 4; i++) beast_bit(M_BROCK, vup(hit, 3), vup(vmul(rball(), 9), 6), 1.8f, rnd(.4f, 1), .04f, 1);
        sfx("thud", hit, 1, 60, rnd(.7f, .9f));
    }
    if (!am_host && now_s() > next_ground) { next_ground = now_s() + .3; gy = floor_at(shown, LIKE == B_ROC || kind == B_WYRM || kind == B_KRAKEN ? home.y : shown.y); }
    if (kind == B_WYRM && (!trail_n || vdist(trail[0], shown) > .6f)) { memmove(trail + 1, trail, sizeof(V3) * 199); trail[0] = shown; if (trail_n < 200) trail_n++; }
    if (OWN) own_tick();
    for (int i = 0; i < CORE && !OWN; i++) {                 // something was cut off
        int is = health[i] > 0;
        if (had[i] && !is) { if (kind != B_WYRM && !LEGS) shatter(i); sfx("break", spot_at_(i), 1, 20, K->pitch); burst(kind == B_ROC ? M_BFLUFF : kind == B_WYRM ? M_BROCK : M_BSPARK, spot_at_(i), 8, 9, 1); }
        had[i] = is;
        if (kind != B_WYRM && is != shown_legs[i]) { shown_legs[i] = is; const char *g = strchr(K->groups, (LEGS ? "1234" : "5678")[i]); if (g) go_show(il2_held(part[g - K->groups]), is); }
    }
    if (kind == B_MONKEY && !grove_made && now_s() - born > 6.6) grove(now_s(), 0);       // I came later: his trees stand already
    pose(dt);
    acting(head, have, dt);
    extras();
    float all = 0, left = 0;
    for (int i = OWN ? CORE : 0; i < 5; i++) { left += health[i]; all += most(i); }
    if (have) boss_left = left / fmaxf(all, 1);
    void *tr = go_transform(il2_held(bar)), *f = go_transform(il2_held(fill));
    V3 top = vup(shown, K->top);
    if (kind == B_WYRM) top.y = fmaxf(top.y, gy + 6);
    if (tr && have) game_place(tr, top, qlook(vsub(top, head)));
    if (f) game_scale(f, (V3){ clampf(left / fmaxf(all, 1), .001f, 1), 1, 1 });
    for (int h = 0; h < 2 && have; h++) {                    // my blades
        V3 e[5];
        if (!blade_edge(h, e)) continue;
        int force = blade_power(h), spot = -1;
        if (OWN) {                                           // these have their own parts: what a blade does there, and how often
            if (force >= 1 && now_s() >= next_cut[h]) for (int k = 0; k < 5; k++) if (own_hit(e[k], .45f, force)) { next_cut[h] = now_s() + .5; blade_done(h, force, WEAR_ARMOUR); break; }
            continue;
        }
        for (int k = 0; k < 5 && spot < 0; k++) spot = spot_near(e[k], .45f);
        if (spot < 0 || !blade_in(CUT_BEAST, h)) continue;
        blade_done(h, force, spot == CORE ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(spot, force, 1);
    }
}

int beasts_message(int from, int host, void **d, int n)
{
    if (ripper_message(from, host, d, n)) return 1;
    if (jack_message(from, host, d, n)) return 1;
    if (il2_text_is(d[0], "beast")) {
        if (!host || am_host || now_s() < quiet || n < 12 || !il2_is(d[11], "Vector3") || !il2_is(d[1], "Int32") || !il2_is(d[2], "Vector3") || !il2_is(d[3], "Single") || !il2_is(d[4], "Int32[]") || !il2_is(d[5], "Single")
            || !il2_is(d[6], "Single") || !il2_is(d[7], "Int32") || !il2_is(d[8], "Single") || !il2_is(d[9], "Vector3") || !il2_is(d[10], "Int32")) return 1;
        int k = UNBOX(d[1], int32_t), a = UNBOX(d[7], int32_t), q = UNBOX(d[10], int32_t);
        V3 p = UNBOX(d[2], V3), to = UNBOX(d[9], V3), hm = UNBOX(d[11], V3);
        float y = UNBOX(d[3], float), s = UNBOX(d[5], float), age = UNBOX(d[6], float), act_age = UNBOX(d[8], float);
        if (k < 0 || k >= BEASTS || il2_count(d[4]) != 5 || !vfine(p) || !vfine(to) || !vfine(hm) || !isfinite(y) || !isfinite(s) || !isfinite(age) || !isfinite(act_age) || a < -1 || a >= ACTS) return 1;
        int first = !on || k != kind || vdist(hm, home) > 1;     // another place: it was called again
        if (first) { drop(&root); fell_trees(); kind = k; shown = p; facing = fmodf(y, 360); gy = hm.y; born = now_s() - age; trail_n = 0; seq = q - 1; dying = 0; }
        on = 1;
        heard = now_s();
        home = hm;
        pos = p;
        yaw = fmodf(y, 360);
        strength = clampf(s, .5f, 20);
        memcpy(health, il2_items(d[4]), sizeof health);
        if (first) for (int i = 0; i < 5; i++) had[i] = health[i] > 0;
        if (first && k == B_JACK) jack_gone();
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
        if (am_host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && net_few(from, NET_HITS, 4, .4)) { if (OWN) own_heard(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), from); else damage(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), from); }
        return 1;
    }
    if (il2_text_is(d[0], "beastbar")) { if (host && !am_host && n > 1 && il2_is(d[1], "Int32")) barrel_back(UNBOX(d[1], int32_t), 0); return 1; }
    if (il2_text_is(d[0], "beastdead")) { if (host && on) die(); return 1; }
    if (il2_text_is(d[0], "beastgone")) { if (host) remove_it(); return 1; }
    if (il2_text_is(d[0], "beastwin")) {
        if (host && n > 1 && il2_is(d[1], "Int32") && UNBOX(d[1], uint32_t) < BEASTS) { int k = UNBOX(d[1], int32_t); if (net_allowed(from, NET_BOSSWON + 2 + k, 4)) { if (k == kind) extra_boss_nape(spot_at_(CORE), shown.y); pr_won_boss(kinds[k].stat, kinds[k].name); } }
        return 1;
    }
    return 0;
}
