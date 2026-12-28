// The weapons for the dungeon. My own game says what I hit and tells the host; the others only see it fly.
#include "arms.h"
#include "arena.h"
#include "beasts.h"
#include "dungeon.h"
#include "extra.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

enum { BLADES, SWORD, HAMMER, BOW, FIRE, ICE, STORM, HEAL, KNIFE, BOMB };       // the last two are thrown
const Arm arms[ARMS] = {
    { "Blades", "What you always have: one in each hand. Fast.", 0, 0 },
    { "Long sword", "Twice as long as a blade. One swing cuts everything it goes through.", 2000, M_W_SWORD },
    { "War hammer", "Slow and heavy. Stuns what it hits, and hurts what stands next to it.", 3000, M_W_HAMMER },
    { "Bow", "In your left hand. Hold the right trigger, pull your right hand back, let go. Heads count double.", 3500, M_W_BOW },
    { "Fire staff", "Right trigger: a ball of fire that bursts and hurts everything around it.", 4500, M_W_FIRE },
    { "Ice staff", "Right trigger: fast shards of ice. What they hit is slow for 3 seconds.", 4000, M_W_ICE },
    { "Storm staff", "Right trigger: lightning that finds a monster in front of you and jumps to 3 more.", 6000, M_W_STORM },
    { "Healing staff", "Right trigger: a bolt of light. Right grip: gives 1 health to everyone near you, every 12 seconds.", 3000, M_W_HEAL } };

int arms_owned(int w) { char k[16]; snprintf(k, sizeof k, "own_arm%d", w); return w == 0 || pr_get(k); }
int arms_mine(void) { int w = pr_get("dg_arm"); return w > 0 && w < ARMS && arms_owned(w) ? w : 0; }
int arms_shield(void) { return !pr_get("own_shield") ? 0 : pr_get("dg_shield") ? 2 : 1; }
int arms_armour(void) { int a = pr_get("dg_armour"); return a < 0 ? 0 : a > 3 ? 3 : a; }
int arms_armour_price(void) { static const int price[3] = { 1500, 3000, 5000 }; return arms_armour() < 3 ? price[arms_armour()] : 0; }
/// The shield needs a free left hand.
static int shield_on(int w) { return arms_shield() == 2 && w != BLADES && w != BOW; }

static int pay(int price);

const Up arms_ups[ARMS] = {
    { "Poisoned blades", "What you cut is poisoned for 5 seconds.", 2500 }, { "Burning sword", "What you cut burns for 3 seconds.", 3000 }, { "Earthquake", "The hammer hits everything within 3.6 metres, not 1.8.", 3500 },
    { "Triple arrows", "Three arrows at once.", 4500 }, { "Big fire", "The ball bursts half as wide again, and sets monsters on fire.", 5000 }, { "Deep freeze", "Ice stops small monsters completely.", 4500 },
    { "Thunderstorm", "The lightning jumps to 6 more monsters, not 3.", 6000 }, { "Holy light", "Heals 2 health, every 8 seconds.", 3500 } };
int arms_up(int w) { char k[16]; snprintf(k, sizeof k, "own_up%d", w); return w >= 0 && w < ARMS && pr_get(k) == 1; }
void arms_buy_up(int w)
{
    char k[16];
    if (w < 0 || w >= ARMS || arms_up(w)) return;
    if (!arms_owned(w)) { note("Buy the weapon first"); return; }
    if (!pay(arms_ups[w].price)) return;
    snprintf(k, sizeof k, "own_up%d", w);
    pr_put(k, 1);
    pr_check();
    note("%s: %s", arms[w].name, arms_ups[w].name);
}

const char *const class_names[CLASSES] = { "No class", "Knight", "Archer", "Mage", "Healer" };
const char *const class_texts[CLASSES] = { "Nothing special.", "1 more health, and blades, sword and hammer do 20% more damage.", "The bow does 30% more damage, throwing knives 50% more.",
    "Fire, ice and storm do 25% more damage, and shoot sooner.", "The healing staff gives 1 more health, and you heal 1 health every 25 seconds." };
int arms_class(void) { int c = pr_get("dg_class"); return c > 0 && c < CLASSES ? c : 0; }
void arms_next_class(void) { pr_put("dg_class", (arms_class() + 1) % CLASSES); note("%s. %s", class_names[arms_class()], class_texts[arms_class()]); }

const Item items[ITEMS] = { { "Potion", "Hold it to your mouth: 2 health.", 200, 1, 10, M_POTION }, { "Bombs", "Hurt and stun everything within 3.5 metres.", 250, 2, 10, M_BOMB }, { "Throwing knives", "Fast and straight. Heads count double.", 150, 5, 30, M_KNIFE } };
static const char *const item_key[ITEMS] = { "dg_potion", "dg_bomb", "dg_knife" };
int arms_items(int i) { int n = i >= 0 && i < ITEMS ? pr_get(item_key[i]) : 0; return n < 0 ? 0 : n > items[i].most ? items[i].most : n; }
int arms_room(int i) { return arms_items(i) < items[i].most; }
void arms_find(int i, int n) { n += arms_items(i); pr_put(item_key[i], n > items[i].most ? items[i].most : n); }
void arms_buy_item(int i)
{
    if (!arms_room(i)) { note("You can't carry more of those"); return; }
    if (!pay(items[i].price)) return;
    arms_find(i, items[i].n);
    note("You have %d: %s", arms_items(i), items[i].name);
}

static int strong;                                           // how often I found strength in this dungeon
void arms_stronger(void) { if (strong < 6) strong++; }
void arms_new_game(void) { strong = 0; }
int arms_boost(int amount)
{
    if (amount > 10000000) return amount;
    int more = amount * 25 * strong / 100 + amount * 10 * skill(S_FIGHT) / 100;
    if (skill(S_FIGHT) >= 3 && rand() % (skill(S_FIGHT) >= NODES ? 5 : 10) == 0) return (amount + more) * 3;
    return amount + more;
}
/// How much better my class is with this weapon.
static float knack(int w)
{
    int c = arms_class();
    return c == C_KNIGHT && w <= HAMMER ? 1.2f : c == C_ARCHER && w == BOW ? 1.3f : c == C_ARCHER && w == KNIFE ? 1.5f : c == C_MAGE && w >= FIRE && w <= STORM ? 1.25f : c == C_HEALER && w == HEAL ? 1.3f : 1;
}

static int pay(int price) { if (pr_spend(price)) { sfx_me("buy", .6f); return 1; } return 0; }
void arms_use(int w)
{
    char k[16];
    if (w < 0 || w >= ARMS) return;
    snprintf(k, sizeof k, "own_arm%d", w);
    if (!arms_owned(w)) { if (!pay(arms[w].price)) return; pr_put(k, 1); pr_check(); }
    pr_put("dg_arm", w);
    note("In the dungeon you fight with: %s", arms[w].name);
}
void arms_use_shield(void)
{
    if (!arms_shield()) { if (!pay(SHIELD_PRICE)) return; pr_put("own_shield", 1); pr_check(); }
    pr_put("dg_shield", !pr_get("dg_shield"));
    note(pr_get("dg_shield") ? "The shield is on your left arm, with the sword, the hammer and the staffs" : "The shield is off");
}
void arms_buy_armour(void)
{
    int a = arms_armour();
    if (a >= 3 || !pay(arms_armour_price())) return;
    pr_put("dg_armour", a + 1);
    pr_check();
    note("Armour %d of 3: %d health in the dungeon", a + 1, 4 + a);
}

// ---- what is in the hands ----

static uint32_t held;                                        // the potion, bomb or knife in my left hand
static int held_item = -1, pick, was_left_trigger, was_left_grip;
static V3 left_last, left_speed;
static uint32_t mine[2], bar, nocked;                        // my weapon, my shield; my health; the arrow on the bow
static int mine_kind = -1, was_trigger, was_grip;
static struct { int actor, kind, shield; uint32_t go[2]; double shot; } theirs[24];
static double next_shot, next_heal, cut_at[2][MON];

static V3 last_tip[2], last_head;
static int had_tip[2];
static float quick[2];

typedef struct { uint32_t go; V3 at, way; int kind, mine; double ends; float power; } Shot;
static Shot shots[24];

static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static void *show(uint32_t *h, int model) { void *go = il2_held(*h); if (!il2_alive(go)) { il2_drop(*h); go = simple_thing(model); *h = il2_hold(go); } return go_transform(go); }
static void put_away(void) { drop(&held); held_item = -1; drop(&mine[0]); drop(&mine[1]); drop(&nocked); drop(&bar); mine_kind = -1; had_tip[0] = had_tip[1] = 0; }
void arms_clear(void)
{
    put_away();
    for (int i = 0; i < 24; i++) { drop(&shots[i].go); shots[i].kind = 0; drop(&theirs[i].go[0]); drop(&theirs[i].go[1]); theirs[i].actor = 0; }
}

// ---- things that fly ----

static float speed_of(int kind, float power) { return kind == BOW ? 16 + 34 * power : kind == FIRE ? 20 : kind == ICE ? 30 : kind == KNIFE ? 14 + 16 * power : kind == BOMB ? 6 + 12 * power : 34; }
static void launch(int kind, V3 at, V3 way, float power, int is_mine)
{
    static const int model[ARMS + 2] = { 0, 0, 0, M_ARROW, M_FIREBALL, M_ICESHARD, 0, M_LIGHTBALL, M_KNIFE, M_BOMB };
    for (int i = 0; i < 24; i++) {
        if (shots[i].kind) continue;
        void *go = simple_thing(model[kind]);
        shots[i] = (Shot){ il2_hold(go), at, vmul(vunit(way), speed_of(kind, power)), kind, is_mine, now_s() + 3, power };
        if (go) game_place(go_transform(go), at, qlook(way));
        break;
    }
    sfx(kind == FIRE ? "launch" : kind == ICE ? "spikes" : kind == BOW || kind > HEAL ? "throw" : "pop", at, .7f, 5, kind == BOW ? 1.6f : kind == ICE ? 2 : 1.4f);
}

static void burst(Shot *s)
{
    if (s->kind == FIRE || s->kind == BOMB) {
        int bomb = s->kind == BOMB;
        float wide = bomb ? 3.5f : s->mine && arms_up(FIRE) ? 4.5f : 3;
        sfx("blast", s->at, bomb ? 1 : .8f, bomb ? 14 : 8, bomb ? .9f : 1.4f);
        beast_bit(M_BURST, s->at, (V3){ 0, .6f, 0 }, .35f, 1, wide * 1.6f, 0);
        for (int i = 0; i < 8; i++) beast_bit(i % 2 ? M_FIREBALL : M_BSPARK, s->at, vmul(rball(), 8), .5f, 1, .1f, 0);
        for (int i = 0; s->mine && i < MON; i++) {
            V3 p;
            float tall, wide;
            if (!dungeon_monster(i, &p, &tall, &wide)) continue;
            p.y += clampf(s->at.y - p.y, 0, tall);
            float d = vdist(p, s->at) - wide;
            if (d < wide) dungeon_cut(i, (int)((bomb ? 650 : 380 * knack(FIRE)) * (1 - .5f * clamp01(d / wide))), bomb ? 2 : arms_up(FIRE) ? 4 : 0);
        }
    } else for (int i = 0; i < 3; i++) beast_bit(s->kind == ICE ? M_ICESHARD : M_BSPARK, s->at, vmul(rball(), 4), .4f, s->kind == ICE ? .4f : .2f, .02f, 1);
}

static int fly(Shot *s, float dt)
{
    if (now_s() > s->ends) return 0;
    if (s->kind == BOW) s->way.y -= 7 * dt;
    if (s->kind == FIRE) s->way.y -= 2 * dt;
    if (s->kind == BOMB) s->way.y -= 11 * dt;
    if (s->kind == KNIFE) s->way.y -= 2 * dt;
    V3 to = vadd(s->at, vmul(s->way, dt)), hit = to;
    int wall = arena_wall(s->at, to, &hit, 0), steps = (int)(vdist(s->at, hit) / .3f) + 1;
    if (steps > 12) steps = 12;
    if (s->mine) dungeon_pots_hit(s->at, hit, .2f);
    for (int k = 1; k <= steps; k++) {
        V3 q = vlerp(s->at, hit, k / (float)steps);
        for (int i = 0; i < MON; i++) {
            V3 p;
            float tall, wide;
            if (!dungeon_monster(i, &p, &tall, &wide)) continue;
            float high = q.y - p.y;
            p.y += clampf(high, 0, tall);
            if (vdist(p, q) > wide + .2f) continue;
            s->at = q;
            if (s->mine && s->kind == BOW) dungeon_cut(i, (int)((130 + 420 * s->power) * knack(BOW) * (high > tall * .72f ? 2 : 1)), 0);
            else if (s->mine && s->kind == ICE) dungeon_cut(i, (int)(190 * knack(ICE)), arms_up(ICE) ? 3 : 1);
            else if (s->mine && s->kind == KNIFE) dungeon_cut(i, (int)(240 * knack(KNIFE) * (high > tall * .72f ? 2 : 1)), 0);
            else if (s->mine && s->kind == HEAL) dungeon_cut(i, (int)(170 * knack(HEAL)), 0);
            burst(s);
            return 0;
        }
    }
    s->at = hit;
    if (wall) { burst(s); return 0; }
    void *tr = go_transform(il2_held(s->go));
    if (tr) game_place(tr, s->at, s->kind == BOMB ? qmul(qlook(s->way), qturn((float)fmod(now_s() * 500, 360), 0, 0)) : s->kind == FIRE ? qmul(qlook(s->way), qturn(0, 0, (float)fmod(now_s() * 300, 360))) : qlook(s->way));
    if (s->kind == FIRE && rand() % 3 == 0) beast_bit(M_BSPARK, s->at, rball(), .4f, .25f, .02f, 0);
    return 1;
}

static void sparks(V3 a, V3 b)
{
    int n = (int)(vdist(a, b) / .5f) + 1;
    if (n > 26) n = 26;
    for (int i = 0; i <= n; i++) beast_bit(M_BSPARK, vadd(vlerp(a, b, i / (float)n), vmul(rball(), .15f)), (V3){ 0, 0, 0 }, .25f, .22f, .05f, 0);
}

/// Lightning: to the monster closest to where I point, and on to three more.
static void storm(V3 at, V3 way)
{
    int done[MON] = { 0 }, best = -1;
    float least = .85f, damage = 330 * knack(STORM);
    V3 p, from = at;
    float tall, wide;
    for (int i = 0; i < MON; i++) {
        if (!dungeon_monster(i, &p, &tall, &wide)) continue;
        V3 to = vsub(vup(p, tall * .6f), at);
        if (vlen(to) < 17 && vdot(vunit(to), way) > least) { least = vdot(vunit(to), way); best = i; }
    }
    sfx("blast", at, .7f, 10, 2.2f);
    if (best < 0) { V3 to = vadd(at, vmul(way, 12)), hit = to; arena_wall(at, to, &hit, 0); sparks(at, hit); net_msg(1, 0, "dunshot", "ivvf", STORM, vsub(at, arena_place()), vsub(hit, at), 1.); return; }
    for (int k = 0; k < (arms_up(STORM) ? 7 : 4) && best >= 0; k++) {
        dungeon_monster(best, &p, &tall, &wide);
        V3 mid = vup(p, tall * .6f);
        sparks(from, mid);
        net_msg(1, 0, "dunshot", "ivvf", STORM, vsub(from, arena_place()), vsub(mid, from), 1.);
        done[best] = 1;
        dungeon_cut(best, (int)damage, 0);
        damage *= .65f;
        from = mid;
        best = -1;
        float near = 6;
        for (int i = 0; i < MON; i++) if (!done[i] && dungeon_monster(i, &p, &tall, &wide) && vdist(vup(p, tall * .6f), mid) < near) { near = vdist(vup(p, tall * .6f), mid); best = i; }
    }
}

// ---- cutting ----

/// Everything between a and b that is not this far away. Each monster once in a while.
static void swing(int h, V3 a, V3 b, float thick, int amount, int effect, float wait)
{
    dungeon_pots_hit(a, b, thick);
    for (int i = 0; i < MON; i++) {
        V3 p;
        float tall, wide;
        if (!dungeon_monster(i, &p, &tall, &wide) || now_s() < cut_at[h][i]) continue;
        for (int k = 0; k <= 6; k++) {
            V3 q = vlerp(a, b, k / 6.f), c = vup(p, clampf(q.y - p.y, 0, tall));
            if (vdist(q, c) > wide + thick) continue;
            cut_at[h][i] = now_s() + wait;
            dungeon_cut(i, amount, effect);
            buzz(h, .8f, .08f);
            if (effect & 2) for (int j = 0; j < MON; j++) {  // the hammer also hurts what stands next to it
                V3 o;
                float t2, w2;
                if (j == i || !dungeon_monster(j, &o, &t2, &w2) || vdist(o, p) > (arms_up(HAMMER) ? 3.6f : 1.8f) + w2 || now_s() < cut_at[h][j]) continue;
                cut_at[h][j] = now_s() + wait;
                dungeon_cut(j, amount / 2, effect);
            }
            break;
        }
    }
}

/// How fast this point of my weapon moves, without my own walking.
static float tip_speed(int h, V3 tip, V3 head, float dt)
{
    float v = had_tip[h] && dt > .001f ? vlen(vsub(vsub(tip, last_tip[h]), vsub(head, last_head))) / dt : 0;
    if (v > 60) v = 0;                                       // I was put somewhere else
    quick[h] = lerpf(quick[h], v, .5f);
    last_tip[h] = tip;
    had_tip[h] = 1;
    return quick[h];
}

int arms_block(V3 from)
{
    V3 at, head;
    Q4 turn;
    if (!shield_on(arms_mine()) || !hand_at(0, &at, &turn) || !my_head(&head, 0)) return 0;
    V3 way = vsub(from, head), front = qrot(turn, (V3){ 0, 0, 1 });
    way.y = front.y = 0;
    if (vlen(way) < .5f || vdot(vunit(way), vunit(front)) < .45f) return 0;
    sfx_me("tink", 1);
    buzz(0, 1, .2f);
    tell("Blocked!");
    for (int i = 0; i < 3; i++) beast_bit(M_BSPARK, at, vmul(rball(), 3), .4f, .15f, .02f, 1);
    return 1;
}

static int healing(void) { return 1 + arms_up(HEAL) + (arms_class() == C_HEALER); }

/// The things in my left hand.
static void carry(int w, V3 at, Q4 turn, V3 head, float dt)
{
    int pull = trigger(0), hold = grip(0), have = 0;
    V3 v = vmul(vsub(at, left_last), 1 / fmaxf(dt, .002f));
    if (vlen(v) < 40) left_speed = vlerp(left_speed, v, .4f);
    left_last = at;
    for (int i = 0; i < ITEMS; i++) have += arms_items(i) > 0;
    if (have && !arms_items(pick)) for (int i = 0; i < ITEMS && !arms_items(pick); i++) pick = (pick + 1) % ITEMS;
    if (pull && !was_left_trigger && !hold) {
        if (!have) tell("You carry nothing. Buy potions, bombs and knives in the shop");
        else { do pick = (pick + 1) % ITEMS; while (!arms_items(pick)); tell("%s: %d. Hold the left grip to take one", items[pick].name, arms_items(pick)); }
    }
    if (hold && !was_left_grip && have && held_item < 0) { held_item = pick; sfx_me("tink", .3f); }
    was_left_trigger = pull;
    was_left_grip = hold;
    if (held_item < 0) return;
    if (hold) {
        void *tr = show(&held, items[held_item].model);
        if (tr) game_place(tr, at, turn);
        V3 to = vsub(at, head);
        if (held_item != ITEM_POTION || vlen(to) > .27f) return;
        int most;
        if (dungeon_health(&most) >= most) { static double told; if (now_s() > told) { told = now_s() + 3; tell("You are healthy already"); } return; }
        arms_find(ITEM_POTION, -1);
        dungeon_heal(skill(S_LIFE) >= 2 ? 3 : 2);
        sfx_me("splat", .6f);
    } else if (held_item != ITEM_POTION && vlen(left_speed) > 1.6f) {
        int knife = held_item == ITEM_KNIFE;
        float fast = vlen(left_speed), power = clamp01(knife ? fast / 6 : fast * 1.7f / 16);
        arms_find(held_item, -1);
        launch(knife ? KNIFE : BOMB, at, left_speed, power, 1);
        net_msg(1, 0, "dunshot", "ivvf", knife ? KNIFE : BOMB, vsub(at, arena_place()), vunit(left_speed), (double)power);
        buzz(0, .5f, .06f);
    }
    drop(&held);
    held_item = -1;
}

static void fight(float dt)
{
    int w = arms_mine(), pull = trigger(1), fresh = pull && !was_trigger, let_go = !pull && was_trigger, grab = grip(1) && !was_grip;
    V3 at[2], head;
    Q4 turn[2];
    double now = now_s();
    was_trigger = pull;
    was_grip = grip(1);
    if (!my_head(&head, 0) || !hand_at(0, &at[0], &turn[0]) || !hand_at(1, &at[1], &turn[1]) || dead_or_grabbed()) { put_away(); return; }
    if (mine_kind != w) { put_away(); mine_kind = w; }
    carry(w, at[0], turn[0], head, dt);
    int side = w == BOW ? 0 : 1;
    void *tr = w ? show(&mine[0], arms[w].model) : 0, *sh = shield_on(w) ? show(&mine[1], M_W_SHIELD) : 0;
    if (tr) game_place(tr, at[side], turn[side]);
    if (sh) game_place(sh, at[0], turn[0]); else if (mine[1]) drop(&mine[1]);
    // my health, over the left hand
    int most, h = dungeon_health(&most);
    void *b = show(&bar, M_FILLRED);
    if (b) { game_place(b, vup(vadd(at[0], qrot(turn[0], (V3){ -.06f, 0, 0 })), .13f), turn[0]); game_scale(b, (V3){ .012f * clamp01(h / (float)most) + .0001f, .03f, .1f }); }
    V3 ahead = qrot(turn[1], (V3){ 0, 0, 1 });
    if (w == BLADES) for (int k = 0; k < 2; k++) {
        V3 mid;
        if (!blade_at(k, &mid)) { had_tip[k] = 0; continue; }
        V3 tip = vadd(mid, vsub(mid, at[k]));
        if (vdist(tip, at[k]) > 2.5f) tip = mid;
        float force = blade_force(k), v = tip_speed(k, tip, head, dt), hit = fmaxf(force >= 150 ? force : 0, v > 3.5f ? fminf(v * 45, 900) : 0);
        if (hit > 0) swing(k, vlerp(at[k], tip, .2f), tip, .3f, (int)(fminf(hit, 1000000) * knack(BLADES)), arms_up(BLADES) ? 8 : 0, .32f);
    } else if (w == SWORD || w == HAMMER) {
        float len = w == SWORD ? 1.5f : 1.05f, v = tip_speed(1, vadd(at[1], vmul(ahead, len)), head, dt), force = blade_force(1);
        float hit = fmaxf(force >= 5000 ? force : 0, v > 3.5f ? fminf(v * (w == SWORD ? 48 : 80), w == SWORD ? 1100 : 1700) : 0);
        if (hit > 0) swing(1, vadd(at[1], vmul(ahead, w == SWORD ? .25f : .8f)), vadd(at[1], vmul(ahead, len)), w == SWORD ? .22f : .32f, (int)(fminf(hit, 1000000) * knack(w)), w == HAMMER ? 2 : arms_up(SWORD) ? 4 : 0, w == SWORD ? .4f : .8f);
    } else if (w == BOW) {
        float draw = clamp01((vdist(at[0], at[1]) - .15f) / .5f);
        V3 way = vsub(at[0], at[1]);
        way = vlen(way) > .12f ? vunit(way) : qrot(turn[0], (V3){ 0, 0, 1 });
        if (pull && now > next_shot) {
            void *a = show(&nocked, M_ARROW);
            if (a) game_place(a, vadd(at[1], vmul(way, .35f)), qlook(way));
            if (tr) game_place(tr, at[0], qmul(qlook(way), qturn(0, 0, 0)));
        } else if (nocked) drop(&nocked);
        if (let_go && now > next_shot && draw > .12f) {
            next_shot = now + .45;
            for (int k = arms_up(BOW) ? -1 : 0; k <= (arms_up(BOW) ? 1 : 0); k++) {
                V3 one = qrot(qturn(0, k * 7, 0), way);
                launch(BOW, at[0], one, draw, 1);
                net_msg(1, 0, "dunshot", "ivvf", BOW, vsub(at[0], arena_place()), one, (double)draw);
            }
            buzz(0, .7f, .08f);
        }
    } else {
        V3 from = vadd(at[1], vmul(ahead, .95f));
        static const float wait[ARMS] = { 0, 0, 0, 0, 1.3f, .8f, 1.7f, .7f };
        if (fresh && now > next_shot && !arena_wall(at[1], from, 0, 0)) {
            next_shot = now + wait[w] * (arms_class() == C_MAGE ? .8f : 1);
            buzz(1, .8f, .1f);
            if (w == STORM) storm(from, ahead);
            else { launch(w, from, ahead, 1, 1); net_msg(1, 0, "dunshot", "ivvf", w, vsub(from, arena_place()), ahead, 1.); }
        }
        if (w == HEAL && grab) {
            if (now < next_heal) tell("The healing staff needs %d more seconds", (int)(next_heal - now) + 1);
            else { next_heal = now + (arms_up(HEAL) ? 8 : 12); net_msg(1, 0, "dunheal", "vi", vsub(head, arena_place()), healing()); beast_bit(M_HEALRING, vup(head, -1.5f), (V3){ 0, .4f, 0 }, 1, .5f, 6, 0); dungeon_heal(healing()); sfx_me("flagwin", .4f); }
        }
    }
    last_head = head;
}

void arms_tick(float dt)
{
    int in = dungeon_fight();
    static double told;
    if (now_s() > told) { told = now_s() + .5; int w = arms_mine(); if (in_room) publish_int("dgArm", w + (shield_on(w) ? 10 : 0)); }
    if (in) fight(dt); else put_away();
    for (int i = 0; i < 24; i++) if (shots[i].kind && !fly(&shots[i], dt)) { drop(&shots[i].go); shots[i].kind = 0; }
    for (int i = 0; i < 24; i++) if (theirs[i].actor && (person_of(theirs[i].actor) < 0 || !in_arena(people[person_of(theirs[i].actor)].head))) { drop(&theirs[i].go[0]); drop(&theirs[i].go[1]); theirs[i].actor = 0; }
    for (int i = 0; i < people_n; i++) {                     // what the others hold
        Person *q = &people[i];
        int k = -1, w = q->arm % 10;
        if (q->mine || !q->seen || !in_arena(q->head)) continue;
        for (int j = 0; j < 24; j++) if (theirs[j].actor == q->actor) k = j;
        for (int j = 0; j < 24 && k < 0; j++) if (!theirs[j].actor) { k = j; memset(&theirs[j], 0, sizeof theirs[j]); theirs[j].actor = q->actor; }
        if (k < 0) continue;
        if (theirs[k].kind != q->arm) { drop(&theirs[k].go[0]); drop(&theirs[k].go[1]); theirs[k].kind = q->arm; }
        V3 hand;
        Q4 look;
        if (w > 0 && w < ARMS && person_hand(i, (w == BOW) == q->left, &hand, &look)) { void *tr = show(&theirs[k].go[0], arms[w].model); if (tr) game_place(tr, hand, look); }
        if (q->arm >= 10 && person_hand(i, q->left, &hand, &look)) { void *tr = show(&theirs[k].go[1], M_W_SHIELD); if (tr) game_place(tr, hand, look); }
    }
}

int arms_message(int from, void **d, int n)
{
    if (il2_text_is(d[0], "dunshot")) {
        static struct { int actor, n; double until; } many[24];
        int w, k = from % 24;
        if (!A_FIGHTS(arena_kind()) || n < 5 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Vector3") || !il2_is(d[3], "Vector3") || !il2_is(d[4], "Single")) return 1;
        if (k < 0 || many[k].actor != from || now_s() > many[k].until) { if (k < 0) return 1; many[k].actor = from; many[k].n = 0; many[k].until = now_s() + 1; }
        if (++many[k].n > 20) return 1;
        w = UNBOX(d[1], int32_t);
        V3 at = UNBOX(d[2], V3), way = UNBOX(d[3], V3);
        float power = UNBOX(d[4], float);
        if (w < BOW || w > BOMB || !vfine(at) || !vfine(way) || vlen(at) > 60 || vlen(way) > 40 || vlen(way) < .05f || !isfinite(power)) return 1;
        at = vadd(at, arena_place());
        if (w == STORM) { sparks(at, vadd(at, way)); sfx("blast", at, .6f, 8, 2.2f); } else launch(w, at, way, clamp01(power), 0);
        return 1;
    }
    if (il2_text_is(d[0], "dunheal")) {
        V3 head;
        if (!A_FIGHTS(arena_kind()) || n < 2 || !il2_is(d[1], "Vector3") || !net_allowed(from, NET_HEAL, 7)) return 1;
        V3 at = UNBOX(d[1], V3);
        if (!vfine(at) || vlen(at) > 60) return 1;
        at = vadd(at, arena_place());
        beast_bit(M_HEALRING, vup(at, -1.5f), (V3){ 0, .4f, 0 }, 1, .5f, 6, 0);
        if (my_head(&head, 0) && vdist(head, at) < 7) dungeon_heal(n > 2 && il2_is(d[2], "Int32") ? (int)clampf(UNBOX(d[2], int32_t), 1, 3) : 1);
        return 1;
    }
    return 0;
}
