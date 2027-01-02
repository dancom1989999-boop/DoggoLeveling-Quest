#include "extra.h"
#include "online.h"
#include "arena.h"
#include "beasts.h"
#include "air.h"
#include "frost.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "titans.h"
#include "vec.h"
#include "world.h"
#include "games.h"
#include "hooks.h"
#include "quality.h"
#include "menu.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *key(const char *a, int i) { static char k[4][40]; static int at; char *o = k[at = (at + 1) % 4]; snprintf(o, 40, "%s%d", a, i); return o; }
static const char *key2(const char *a, const char *b) { static char k[4][48]; static int at; char *o = k[at = (at + 1) % 4]; snprintf(o, 48, "%s%s", a, b); return o; }

// ---- prestige ----

int prestige(void) { int p = pr_get("prestige"); return p < 0 ? 0 : p > PRESTIGE_MOST ? PRESTIGE_MOST : p; }
void prestige_up(void)
{
    if (prestige() >= PRESTIGE_MOST) { note("You have all %d stars", PRESTIGE_MOST); return; }
    if (pr_level() < PRESTIGE_LEVEL) { note("You need level %d", PRESTIGE_LEVEL); return; }
    pr_put("prestige", prestige() + 1);
    pr_put("xp", 0);
    pr_found(W_PRESTIGE);
    sfx_me("flagwin", 1);
    tell("Prestige %d! 10%% more coins and XP for ever", prestige());
    note("Prestige %d. You start at level 1 again and keep everything else", prestige());
    pr_save(1);
}

// ---- quests ----

typedef struct { const char *stat, *text; int goal; } Quest;
static const Quest daily[] = { { "kills", "Kill %d titans", 40 }, { "crawlers", "Kill %d crawlers", 10 }, { "abnormals", "Kill %d abnormal titans", 10 }, { "hard_kills", "Make %d hard cuts", 15 }, { "dungeon_rooms", "Clear %d rooms of the dungeon", 6 },
    { "wins", "Win %d game", 1 }, { "minibosses", "Beat %d bosses in the dungeon", 2 }, { "doubles", "Kill two titans in a row %d times", 10 }, { "all_bosses", "Beat %d big boss", 1 } };
static const Quest weekly[] = { { "kills", "Kill %d titans", 300 }, { "dungeon_rooms", "Clear %d rooms of the dungeon", 40 }, { "all_bosses", "Beat %d big bosses", 6 }, { "wins", "Win %d games", 8 }, { "challenges", "Do %d challenges", 15 } };
#define DAILY ((int)(sizeof daily / sizeof *daily))
#define WEEKLY ((int)(sizeof weekly / sizeof *weekly))

static int day_now(void) { return pr_today(); }
static int week_now(void) { return (pr_today() + 2) / 7; }   // 1 January 2020 was a Wednesday: weeks start on Monday
static const Quest *quest(int i)
{
    if (i == 3) return &weekly[week_now() % WEEKLY];
    static const int step[3] = { 0, 4, 7 };                  // three different ones
    return &daily[(day_now() * 2 + step[i]) % DAILY];
}
static int stamp(int i) { return i == 3 ? 100000 + week_now() : day_now(); }
static void quest_fresh(int i)
{
    if (pr_get(key("q_when", i)) == stamp(i)) return;
    pr_put(key("q_when", i), stamp(i));
    pr_put(key("q_from", i), pr_get(quest(i)->stat));
    pr_put(key("q_done", i), 0);
}
int quest_coins(int i) { return pr_quest_pay(i == 3); }
void quest_text(int i, char *text, int size, int *have, int *goal, int *done)
{
    quest_fresh(i);
    const Quest *q = quest(i);
    snprintf(text, size, q->text, q->goal);
    int h = pr_get(q->stat) - pr_get(key("q_from", i));
    *goal = q->goal;
    *done = pr_get(key("q_done", i)) == 1;
    *have = *done || h > q->goal ? q->goal : h < 0 ? 0 : h;
}
void quests_check(void)
{
    for (int i = 0; i < QUESTS; i++) {
        char t[80];
        int have, goal, done;
        quest_text(i, t, sizeof t, &have, &goal, &done);
        if (done || have < goal) continue;
        pr_put(key("q_done", i), 1);
        tell(i == 3 ? "Weekly quest done! %s" : "Daily quest done! %s", pr_give(quest_coins(i), 0));
        sfx_me("flagwin", .7f);
    }
}

// ---- the skill tree ----

const char *const tree_names[TREES] = { "Fighter", "Survivor", "Treasure hunter" };
const char *const node_texts[TREES][NODES] = {
    { "10% more damage in the dungeon", "20% more damage in the dungeon", "30%, and 1 hit in 10 does three times as much", "40% more damage", "50%, and 1 hit in 5 does three times as much" },
    { "1 more health in the dungeon", "Potions give 1 more health", "2 more health in the dungeon", "You heal 1 health every 40 seconds", "3 more health in the dungeon" },
    { "Half as many coins again from chests", "Rooms of the dungeon pay 15% more", "Everything at the merchant is 20% cheaper", "Chests hold one thing more", "10% more coins from everything" } };
int skill(int t) { int s = pr_get(key("skill_", t)); return s < 0 ? 0 : s > NODES ? NODES : s; }
static int spent(void) { int n = 0; for (int t = 0; t < TREES; t++) for (int i = 1; i <= skill(t); i++) n += i; return n; }
int skill_points(void) { int l = pr_level(); return (l > 50 ? 50 : l) / 2 + 25 * prestige() - spent(); }
void skill_buy(int t)
{
    int s = skill(t);
    if (s >= NODES) { note("You have all of it"); return; }
    if (skill_points() < s + 1) { note("This one needs %d points, you have %d. You get one every 2 levels", s + 1, skill_points() < 0 ? 0 : skill_points()); return; }
    pr_put(key("skill_", t), s + 1);
    sfx_me("buy", .6f);
    note("%s: %s", tree_names[t], node_texts[t][s]);
}
void skill_reset(void) { for (int t = 0; t < TREES; t++) pr_put(key("skill_", t), 0); note("All your skill points are free again"); }

// ---- hats, trails, kill effects, titles ----

static const Look hats[] = { { "", "No hat", 0, 0, 0, 0 }, { "crown", "Crown", 6000, M_H_CROWN, 0, 0 }, { "top", "Top hat", 2500, M_H_TOP, 0, 0 }, { "wizard", "Wizard hat", 2500, M_H_WIZARD, 0, 0 }, { "viking", "Viking helmet", 4000, M_H_VIKING, 0, 0 },
    { "horns", "Demon horns", 4000, M_H_HORNS, 0, 0 }, { "halo", "Halo", 6000, M_H_HALO, 0, 0 }, { "party", "Party hat", 1000, M_H_PARTY, 0, 0 }, { "cowboy", "Cowboy hat", 2500, M_H_COWBOY, 0, 0 }, { "banana", "Banana crown", 4000, M_H_BANANA, 0, 0 }, { "dragon", "Dragon crest", 10000, M_H_DRAGON, 0, 0 } };
static const Look trails[] = { { "", "No trail", 0, 0, 0, 0 }, { "spark", "Sparks", 1500, M_BSPARK, 0, 0 }, { "leaf", "Leaves", 1500, M_BLEAF, 0, 0 }, { "fluff", "Clouds", 2500, M_BFLUFF, 0, 0 }, { "goo", "Slime", 2500, M_BGOO, 0, 0 }, { "fire", "Fire", 6000, M_BURST, 0, 0 }, { "ice", "Ice", 4000, M_ICESHARD, 0, 0 }, { "gem", "Jewels", 6000, M_GEMBIT, 0, 0 }, { "volt", "Lightning", 10000, M_BSPARK, 0, 0 } };
#define RED_BOLTS -7                                         // not a shape: see red_start
static const Look effects[] = { { "", "No effect", 0, 0, 0, 0 }, { "ring", "Golden pieces", 2500, M_RINGBIT, 0, 0 }, { "feather", "Feathers", 1500, M_FEATHER, 0, 0 }, { "fire", "Explosion", 4000, M_BURST, 0, 0 }, { "ice", "Ice", 4000, M_ICESHARD, 0, 0 }, { "gem", "Jewels", 6000, M_GEMBIT, 0, 0 }, { "bone", "Bones", 2500, M_BBONE, 0, 0 }, { "redbolt", "Red lightning", 0, RED_BOLTS, 0, 0 } };
static const Look titles[] = { { "", "No title", 0, 0, 0, 0 }, { "slayer", "Titan Slayer", 0, 0, "kills", 250 }, { "crawl", "Crawler Crusher", 0, 0, "crawlers", 100 }, { "diver", "Dungeon Diver", 0, 0, "dungeon_best", 10 }, { "dragon", "Dragonslayer", 0, 0, "dragons", 1 }, { "king", "King Breaker", 0, 0, "monkey", 3 },
    { "ghost", "Ghost Hunter", 0, 0, "samurai", 1 }, { "hunter", "Boss Hunter", 0, 0, "all_bosses", 25 }, { "night", "Nightmare Walker", 0, 0, "dg_best_nightmare", 10 }, { "champ", "Champion", 0, 0, "wins", 25 }, { "rich", "Golden Hands", 0, 0, "best_coins", 50000 }, { "fast", "Speedrunner", 0, 0, "rush_best", 1 }, { "star", "Prestige", 0, 0, "prestige", 1 } };
#define N(a) ((int)(sizeof(a) / sizeof *(a)))
const Look *const looks[LOOKS] = { hats, trails, effects, titles };
const int look_n[LOOKS] = { N(hats), N(trails), N(effects), N(titles) };
static const char *const look_key[LOOKS] = { "own_hat_", "own_trail_", "own_effect_", "" }, *const wear_key[LOOKS] = { "wear_hat", "wear_trail", "wear_effect", "wear_title" };
/// Can't be bought: a reward from the maker of the mod.
int look_given(const Look *l) { return !l->price && !l->stat && *l->id; }
const char *effect_reward(const char *k) { for (int i = 1; i < N(effects); i++) if (look_given(&effects[i]) && !strcmp(key2("own_effect_", effects[i].id), k)) return effects[i].name; return 0; }
static void no_hats(void);
int look_have(int kind, int i) { const Look *l = &looks[kind][i]; return i == 0 || (l->stat ? pr_get(l->stat) >= l->goal || pr_get(key2("own_title_", l->id)) == 1 : pr_get(key2(look_key[kind], l->id)) == 1); }
int look_worn(int kind) { int i = pr_get(wear_key[kind]); return i > 0 && i < look_n[kind] && look_have(kind, i) ? i : 0; }
void look_use(int kind, int i)
{
    if (i < 0 || i >= look_n[kind]) return;
    const Look *l = &looks[kind][i];
    if (!look_have(kind, i)) {
        if (l->stat) { note("Not yet: %s of %s", num(pr_get(l->stat)), num(l->goal)); return; }
        if (look_given(l)) { note("This one is a reward from the maker of the mod"); return; }
        if (!pr_spend(l->price)) return;
        pr_put(key2(look_key[kind], l->id), 1);
        sfx_me("buy", .6f);
    }
    pr_put(wear_key[kind], look_worn(kind) == i ? 0 : i);
    note(look_worn(kind) == i && i ? "%s: on" : "%s: off", l->name);
}

/// The counts of the bosses go back to 0: titles you have stay yours, and what you did for today's quests still counts.
void extra_before_boss_reset(void)
{
    for (int i = 1; i < N(titles); i++) if (look_have(L_TITLE, i)) pr_put(key2("own_title_", titles[i].id), 1);
    for (int i = 0; i < QUESTS; i++) { quest_fresh(i); if (!strcmp(quest(i)->stat, "all_bosses")) pr_put(key("q_from", i), pr_get(key("q_from", i)) - pr_get("all_bosses")); }
}

static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }
static int rolls(int n) { return rand() % n; }
// "Red lightning": for five seconds a wave of red lightning runs out from the titan to 20 metres, and bolts shoot out of him on all sides. It only looks: it hurts nobody.
// The same as RedBolts.cs of the PC version, with fewer lights: the headset draws them all.
#define RED_LASTS 5.f
#define RED_REACH 20.f
static struct { V3 from; double began; float ground, reach; } red[3];
static void red_dot(V3 at, float live, float from, float to, unsigned colour) { air_add(&(Air){ AIR_GLOW, 1, at, { 0, 0, 0 }, live, from, to, 0, 0, 0, colour }); }
static void red_piece(V3 a, V3 b, float wide, float live, float strong)
{
    air_strip(a, b, wide, live, 0xFF120C00u | (unsigned)(0xD0 * strong));
    air_strip(a, b, wide * .26f, live, 0xFFC8C000u | (unsigned)(0xFF * strong));
}
/// One bolt: a crooked line of light, red outside and nearly white inside, for a moment. Some have a branch.
static void red_bolt(V3 a, V3 b, float size, float strong)
{
    float l = vdist(a, b), live = rnd(.14f, .24f);
    int parts = imin(quality() > 2 ? 6 : 5, imax(2, (int)(l / 2.6f + .5f))), fork = quality() > 2 && l > 5 && rolls(2) ? 1 + rolls(parts - 1) : -1;
    V3 p = a;
    for (int i = 1; i <= parts; i++) {
        V3 q = vlerp(a, b, i / (float)parts);
        if (i < parts) q = vadd(q, vmul(rball(), fminf(1.6f, l * .11f)));
        red_piece(p, q, size * (1.15f - .5f * i / parts), live, strong);
        if (i == fork) red_piece(q, vadd(vadd(q, vmul(vsub(b, a), .7f / parts)), vmul(rball(), 1.3f)), size * .5f, live, strong);
        p = q;
    }
    if (!rolls(4)) air_add(&(Air){ AIR_STAR, 1, b, vmul(rball(), 5), .5f, .7f, .05f, rnd(-9, 9), .5f, 6, 0xFF6050FF });
}
/// at: his nape, there it all begins. high: how far that is over his feet. Out of a giant it goes further, or it would stay inside him.
static void red_start(V3 at, float high)
{
    int i = 0;
    for (int k = 1; k < 3; k++) if (red[k].began < red[i].began) i = k;      // the oldest one makes room
    red[i].from = at; red[i].began = now_s(); red[i].ground = at.y - high; red[i].reach = fmaxf(RED_REACH, high * .9f);
    sfx("redbolt", at, 1, 9, 1);
    red_dot(at, .5f, 6, 26, 0xFF3020A0);
    red_dot(at, .25f, 4, 10, 0xFFD8D0FF);
}
static void red_tick(void)
{
    static double next;
    double t = now_s();
    int n = 0, q = quality();
    for (int i = 0; i < 3; i++) n += red[i].began && t - red[i].began < RED_LASTS;
    if (!n || t < next) return;
    next = t + (q < 2 ? .17 : .13);
    for (int i = 0; i < 3; i++) {
        float age = (float)(t - red[i].began), u = 1 - age / RED_LASTS, big = red[i].reach / RED_REACH, wide = red[i].reach * (1 - u * u), strong = clamp01((RED_LASTS - age) / 1.2f);      // fast first, and at 20 metres when the time is over
        if (!red[i].began || u <= 0) continue;
        // the wave: a ring of lightning that runs out over the ground
        static const int ring[] = { 10, 12, 16, 20, 22, 24 }, out[] = { 2, 3, 4, 5, 6, 6 };
        int parts = imax(8, ring[q] / n), bolts = imax(1, (int)(out[q] * (.4f + .6f * strong) / n + .5f));
        V3 first = { 0, 0, 0 }, a = { 0, 0, 0 };
        for (int k = 0; k <= parts; k++) {
            float w = k * 2 * PI / parts, r = wide * rnd(.91f, 1.09f);
            V3 b = k == parts ? first : (V3){ red[i].from.x + cosf(w) * r, red[i].ground + rnd(.2f, 2.6f), red[i].from.z + sinf(w) * r };
            if (k) red_piece(a, b, 1.5f * big, .2f, strong); else first = b;
            if (k == 1 + rolls(parts)) red_bolt(red[i].from, b, 1.2f * big, strong);      // from his nape down to the wave
            a = b;
        }
        // and bolts out of his nape, on all sides and a bit up or down, as far as the wave is
        float turn = rnd(0, 2 * PI);
        for (int k = 0; k < bolts; k++) {
            float w = turn + (k + rnd(-.35f, .35f)) * 2 * PI / bolts;
            V3 way = vunit((V3){ cosf(w), rnd(-.3f, .8f), sinf(w) }), start = red[i].from, end = vadd(start, vmul(way, fmaxf(4, wide * rnd(.7f, 1))));
            end.y = fmaxf(end.y, red[i].ground + .2f);
            red_bolt(start, end, 1.2f * big, strong);
        }
        red_dot(red[i].from, .3f, 9, 7, 0xFF181000u | (unsigned)(0x58 * strong));
    }
}

/// at: the nape. high: how far that is over the feet. A boss is bigger than a titan, and so is what comes out of him.
static void effect(int e, V3 at, float high)
{
    if (e <= 0 || e >= N(effects)) return;
    if (effects[e].model == RED_BOLTS) { red_start(at, high); return; }
    int m = effects[e].model;
    float big = clampf(high / 14, 1, 4);
    for (int k = 0; k < (big > 1 ? 16 : 9); k++) beast_bit(m, vadd(at, vmul(rball(), big)), vmul(vup(vmul(rball(), 7), 5), big), 1.3f, big * (m == M_FEATHER ? 1.2f : m == M_ICESHARD ? 1.5f : m == M_BURST ? 1.4f : .5f), m == M_BURST ? 1.5f * big : .02f, m != M_BURST);
    for (int k = 0; k < 4; k++) beast_bit(M_BSPARK, at, vmul(vup(vmul(rball(), 6), 3), big), .7f, .4f * big, .02f, 1);
}
static void my_effect(V3 nape, float high)
{
    int e = look_worn(L_EFFECT);
    if (!e) return;
    high = clampf(high, 1, 100);
    effect(e, nape, high);
    if (in_room) net_msg(0, 0, "killfx", "ivf", e, nape, high);
}
void extra_kill(V3 nape, float high)
{
    if (*clan_tag()) pr_put("clan_mine", pr_get("clan_mine") + 1);
    my_effect(nape, high);
}
// A boss: everyone who gets the reward for him sees his own effect there, and that of the others.
static V3 boss_nape_;
static float boss_high;
static double boss_when = -10;
void extra_boss_nape(V3 nape, float feet) { boss_nape_ = nape; boss_high = nape.y - feet; boss_when = now_s(); }
void extra_boss_kill(void) { if (now_s() - boss_when < .5) { boss_when = -10; my_effect(boss_nape_, boss_high); } }
// The bosses of the game: she or he may be gone when the win comes, so the last place is kept.
static V3 game_boss;
static float game_high;
static double game_when = -100;
static void watch_bosses(void)
{
    static const char *const names[] = { "NetworkArmouredTitanController", "FemaleControllerMulti", "WarhammerController" };
    static void *types[3], *nape;
    if (!look_worn(L_EFFECT)) return;
    for (int i = 0; i < 3; i++) {
        if (!types[i]) { void *k = il2_class("", names[i]); if (!k) continue; types[i] = il2_held(il2_hold(il2_type(k))); if (!i) nape = il2_field(k, "nape"); }
        void *arr = all_of(types[i], 1);
        for (int j = 0; j < il2_count(arr); j++) {
            void *b = il2_items(arr)[j];
            if (!il2_alive(b)) continue;
            V3 feet = game_pos(game_transform(b)), at = vup(feet, 12);
            void *n = i == 0 && nape ? il2_ref(b, nape) : 0;
            if (il2_alive(n)) at = game_pos(go_transform(n)); else if (i == 1 && titan_nape_of(b)) at = game_pos(titan_nape_of(b));
            game_boss = at; game_high = at.y - feet.y; game_when = now_s();
            return;
        }
    }
}
void extra_game_boss_kill(void) { watch_bosses(); if (now_s() - game_when < 12) { game_when = -100; my_effect(game_boss, game_high); } }

// ---- what the others see ----

typedef struct { int actor, hat, shown, title; uint32_t go, sign; V3 last; unsigned dice; double seen_kill; char text[80]; } Seen;
static Seen seen[24];
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static void gone(Seen *s) { drop(&s->go); if (s->sign) { sign_gone(s->sign); s->sign = 0; } s->actor = 0; }

static void look_at(Person *p, V3 me, double now)
{
    Seen *s = 0;
    for (int i = 0; i < 24; i++) if (seen[i].actor == p->actor) s = &seen[i];
    for (int i = 0; i < 24 && !s; i++) if (!seen[i].actor) { s = &seen[i]; memset(s, 0, sizeof *s); s->actor = p->actor; s->last = p->head; s->hat = -1; s->title = -1; }
    if (!s) return;
    int hat = p->look & 15, trail = (p->look >> 4 & 7) | (p->look >> 20 & 1) << 3, title = p->look >> 10 & 31, stars = p->look >> 15 & 31;
    if (hat >= N(hats)) hat = 0;
    if (title >= N(titles)) title = 0;
    if (hat != s->hat) { drop(&s->go); s->hat = hat; }
    if (hat) {
        void *go = il2_held(s->go);
        if (!il2_alive(go)) { il2_drop(s->go); go = simple_thing(hats[hat].model); s->go = il2_hold(go); if (go) game_scale(go_transform(go), (V3){ 1.25f, 1.25f, 1.25f }); }
        V3 hand;
        Q4 look = qturn(0, 0, 0);
        float yaw = yaw_of(vsub(p->head, me));
        if (person_hand((int)(p - people), 1, &hand, &look)) yaw = yaw_of(vsub(hand, p->head));       // their hands are in front of them
        V3 top;
        Q4 turned;
        if (go && person_head((int)(p - people), &top, &turned)) game_place(go_transform(go), vadd(top, qrot(turned, (V3){ 0, .12f, -.085f })), turned);       // on the head itself, turned and tilted with it
        else if (go) game_place(go_transform(go), vup(p->head, .16f), qturn(0, yaw, 0));
    }
    char t[80] = "";
    int n = 0;
    if (games_any()) title = stars = 0;                      // nobody is found by his name while a game is on
    if (stars) n += snprintf(t + n, sizeof t - n, "<color=#C58AFF>*%d</color> ", stars);
    if (p->clan[0] && !games_any()) n += snprintf(t + n, sizeof t - n, "<color=#6BC5FF>[%s]</color> ", p->clan);
    if (title) snprintf(t + n, sizeof t - n, "<color=#FFC83D>%s</color>", titles[title].name);
    if (strcmp(t, s->text) || (*t && !s->sign)) { if (s->sign) { sign_gone(s->sign); s->sign = 0; } strcpy(s->text, t); if (*t) { s->sign = sign("DoggoLeveling_Title", p->head, 0, 1.1f); sign_text(s->sign, t); } }
    if (s->sign) {
        void *tr = il2_held(s->sign);
        float far = vdist(me, p->head);
        if (il2_alive(tr)) { void *r = game_transform(tr); game_place(r, vup(p->head, .78f), qturn(0, yaw_of(vsub(p->head, me)), 0)); float z = far > 60 ? .001f : 1 + far * .03f; game_scale(r, (V3){ z, z, z }); }
    }
    if (trail > 0 && trail < N(trails) && vdist(s->last, p->head) > .4f) { air_trail(trail, vup(s->last, -.9f), vup(p->head, -.9f), &s->dice); s->last = p->head; }
}

// ---- coins for others ----

void gift(int actor, int coins)
{
    if (!in_room || actor == my_actor || person_of(actor) < 0) { note("Nobody there"); return; }
    if (!people[person_of(actor)].has_mod || people[person_of(actor)].version < 132) { note("%s needs DoggoLeveling 1.32 or newer", person_name(actor)); return; }
    static double next;
    if (now_s() < next) { note("Wait a moment"); return; }
    if (!pr_spend(coins)) return;
    next = now_s() + 5;
    net_msg(1, actor, "giftcoins", "i", coins);
    note("You gave %s coins to %s", num(coins), person_name(actor));
    pr_save(1);
}

// ---- clans ----

const int clan_goals[3] = { 250, 1000, 3000 }, clan_coins[3] = { 1000, 2500, 6000 };
const char *clan_tag(void)
{
    static char t[5];
    int n = 0;
    for (int i = 0; i < 4; i++) { int c = pr_get(key("clan_l", i)); if (c >= 1 && c <= 26) t[n++] = (char)('A' + c - 1); }
    t[n] = 0;
    return t;
}
static void clan_new(void) { pr_put("clan_n", 0); }
void clan_leave(void) { for (int i = 0; i < 4; i++) pr_put(key("clan_l", i), 0); clan_new(); note("You left the clan"); }
static void clan_fresh(void)
{
    if (pr_get("clan_week") == week_now()) return;
    pr_put("clan_week", week_now());
    pr_put("clan_mine", 0);
    for (int i = 0; i < 3; i++) pr_put(key("clan_got", i), 0);
    clan_new();
}
static unsigned hash(const char *s) { unsigned h = 5381; for (; *s; s++) h = h * 33 + (unsigned char)*s; return h & 0x7fffffff; }
/// Someone of my clan is here: remember how much they did this week.
static void clan_meet(const char *name, int kills)
{
    int n = pr_get("clan_n"), h = (int)hash(name);
    for (int i = 0; i < n && i < 30; i++) if (pr_get(key("clan_h", i)) == h) { if (kills > pr_get(key("clan_k", i))) pr_put(key("clan_k", i), kills); return; }
    if (n >= 30) return;
    pr_put(key("clan_h", n), h);
    pr_put(key("clan_k", n), kills);
    pr_put("clan_n", n + 1);
    tell("%s is in your clan too!", name);
}
int week_is(void) { return week_now(); }
int week_mine(void) { clan_fresh(); return pr_get("clan_mine"); }
void clan_is_now(const char *tag)
{
    if (!strcmp(tag, clan_tag())) return;
    int n = (int)strlen(tag);
    for (int i = 0; i < 4; i++) pr_put(key("clan_l", i), i < n ? tag[i] - 'A' + 1 : 0);
    clan_new();
}
int clan_kills(int *who)
{
    clan_fresh();
    int others = online_week(who);                           // the database knows of everyone, also in other servers
    if (others >= 0) return others + pr_get("clan_mine");
    int n = pr_get("clan_n"), sum = pr_get("clan_mine");
    if (n > 30) n = 30;
    for (int i = 0; i < n; i++) sum += pr_get(key("clan_k", i));
    if (who) *who = n + 1;
    return sum;
}
int clan_got(int i) { return pr_get(key("clan_got", i)) == 1; }

#include "pals.inc"

void extra_tick(float dt)
{
    red_tick();
    pals_tick();
    static double next;
    double now = now_s();
    V3 me;
    (void)dt;
    if (now > next) {
        next = now + 2;
        watch_bosses();
        clan_fresh();
        quests_check();
        no_hats();
        pr_keep_pets();
        if (*clan_tag()) {
            int sum = clan_kills(0);
            for (int i = 0; i < 3; i++) if (sum >= clan_goals[i] && !clan_got(i)) { pr_put(key("clan_got", i), 1); tell("Your clan killed %s titans this week! %s", num(clan_goals[i]), pr_give(clan_coins[i], 0)); }
        }
        if (in_room) {
            char c[40] = "";
            if (*clan_tag()) snprintf(c, sizeof c, "%s:%d:%d", clan_tag(), week_now(), pr_get("clan_mine"));
            publish_text("dgClan", c);
            publish_int("dgLook", look_worn(L_HAT) | (look_worn(L_TRAIL) & 7) << 4 | look_worn(L_TRAIL) >> 3 << 20 | look_worn(L_EFFECT) << 7 | look_worn(L_TITLE) << 10 | prestige() << 15);
            for (int i = 0; i < people_n; i++) if (!people[i].mine && people[i].clan[0] && *clan_tag() && !strcmp(people[i].clan, clan_tag()) && people[i].clan_week == week_now()) clan_meet(person_name(people[i].actor), people[i].clan_kills);
        }
    }
    int have = my_head(&me, 0);
    for (int i = 0; i < 24; i++) { int k = seen[i].actor ? person_of(seen[i].actor) : 0; if (seen[i].actor && (k < 0 || !people[k].seen || !have || paint_hunt())) gone(&seen[i]); }
    if (!have) return;
    for (int i = 0; i < people_n; i++) if (!people[i].mine && people[i].seen && !paint_hunt() && (people[i].look || people[i].clan[0])) look_at(&people[i], me, now);
    int trail = look_worn(L_TRAIL);                          // mine: behind me
    static V3 last;
    static unsigned dice;
    if (trail && vdist(last, me) > .4f) { static V3 older; air_trail(trail, vup(older, -1), vup(last, -1), &dice); older = last; last = me; }
}

int extra_message(int from, void **d, int n)
{
    if (il2_text_is(d[0], "killfx")) { if (n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Vector3") && vfine(UNBOX(d[2], V3)) && net_allowed(from, NET_LOOK, .4)) effect(UNBOX(d[1], int32_t), UNBOX(d[2], V3), n > 3 && il2_is(d[3], "Single") ? clampf(UNBOX(d[3], float), 1, 100) : 5.6f); return 1; }
    if (il2_text_is(d[0], "giftcoins")) {
        int c = n > 1 && il2_is(d[1], "Int32") ? UNBOX(d[1], int32_t) : 0;
        if (c < 1 || c > 5000 || !net_allowed(from, NET_GIFT, 4)) return 1;
        if (pr_get("gift_day") != day_now()) { pr_put("gift_day", day_now()); pr_put("gift_sum", 0); }
        if (pr_get("gift_sum") + c > 25000) { tell("%s wanted to give you coins, but you got enough for today", person_name(from)); return 1; }
        pr_put("gift_sum", pr_get("gift_sum") + c);
        pr_gift(c);
        tell("%s gave you %s coins!", person_name(from), num(c));
        sfx_me("buy", .8f);
        pr_save(1);
        return 1;
    }
    return 0;
}

/// Hats are not in the menu any more, because the mirror has better ones: what they cost comes back.
static void no_hats(void)
{
    int back = 0;
    for (int i = 1; i < N(hats); i++) { const char *k = key2("own_hat_", hats[i].id); if (pr_get(k) != 1) continue; pr_put(k, 0); back += hats[i].price; }
    if (pr_get("wear_hat")) pr_put("wear_hat", 0);
    if (back <= 0) return;
    char s[120];
    pr_gift(back);
    snprintf(s, sizeof s, "The hats are at the mirror now, as accessories. You got your %s coins back", num(back));
    tell_sure(s);
}
