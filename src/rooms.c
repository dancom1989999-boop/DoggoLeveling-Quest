// Traps and chests are worked out by each player's own game: which traps stand where follows from the number of the room, so nobody has to
// send them. A trap looks at my own feet, and every player finds their own things in a chest.
#include "rooms.h"
#include "arena.h"
#include "arms.h"
#include "beasts.h"
#include "dungeon.h"
#include "extra.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

int rooms_theme(int room) { return room >= SHOP_ROOM ? R_MARKET : room >= LAST_ROOM ? R_LAVA : (room < 1 ? 0 : (room - 1) / 5) % 4; }
const char *rooms_name(int room) { static const char *const n[] = { "the old dungeon", "the jungle", "the ice caves", "the lava halls", "the shop" }; return n[rooms_theme(room)]; }
int rooms_coins(int coins, int hard) { return hard == 0 ? coins * 3 / 4 : hard == 2 ? coins * 7 / 4 : coins; }

uint32_t rooms_tint(uint32_t c, int room)
{
    static const struct { int r, g, b; float mid; } to[] = { { 0, 0, 0, 0 }, { 0x5E, 0x74, 0x44, .3f }, { 0xA8, 0xD0, 0xEA, .4f }, { 0x62, 0x38, 0x2E, .3f }, { 0x7A, 0x5C, 0x46, .3f } };
    int t = rooms_theme(room), r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255, big = r > g ? r : g, small = r < g ? r : g;
    if (b > big) big = b;
    if (b < small) small = b;
    if (!t || big - small > 70) return c;                    // bright colours stay
    float k = (.3f * r + .59f * g + .11f * b) / 255 / to[t].mid;
    int R = (int)fminf(to[t].r * k, 255), G = (int)fminf(to[t].g * k, 255), B = (int)fminf(to[t].b * k, 255);
    return (uint32_t)R << 16 | (uint32_t)G << 8 | (uint32_t)B;
}

// ---- objects ----

static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 place_of(float x, float y, float z) { return vadd(arena_place(), (V3){ x, y, z }); }
static uint32_t put(int model, V3 at, Q4 turn, float size)
{
    void *go = simple_thing(model);
    if (!go) return 0;
    game_place(go_transform(go), at, turn);
    game_scale(go_transform(go), (V3){ size, size, size });
    return il2_hold(go);
}
/// The part of it that moves.
static uint32_t lid(uint32_t on, int model)
{
    void *go = il2_held(on), *mat = go ? paint_of(model) : 0, *o = mat ? thing("part", go_transform(go), pivot_of(model, 'h'), mesh_of(model, 'h'), mat) : 0;
    return o ? il2_hold(o) : 0;
}

// The same numbers on every machine.
static uint32_t rs;
static float rr(void) { rs = rs * 1103515245u + 12345u; return (rs >> 16 & 0x7fff) / 32768.f; }

// ---- traps ----

enum { T_SPIKES, T_AXE, T_FLOOR, T_POOL };
typedef struct { int kind, open; float x, z, wide, phase; double since, in; uint32_t go, part; } Trap;
static Trap traps[8];
static uint32_t decor[40];
static int trap_n, decor_n, built;
static double born;

static int free_place(float x, float z, float wide)
{
    const float *o;
    int n = arena_obstacles(&o);
    for (int i = 0; i < n; i++) if (hypotf(x - o[i * 3], z - o[i * 3 + 1]) < o[i * 3 + 2] + wide + .7f) return 0;
    for (int i = 0; i < trap_n; i++) if (hypotf(x - traps[i].x, z - traps[i].z) < 5) return 0;
    return 1;
}

V3 rooms_spot(void)
{
    for (int i = 0; i < 40; i++) { float x = rnd(-12, 12), z = rnd(-10, 10); if (free_place(x, z, .8f)) return (V3){ x, 0, z }; }
    return (V3){ 0, 0, -14 };
}

void rooms_build(int room)
{
    rooms_clear();
    built = room;
    born = now_s();
    int theme = rooms_theme(room), pool = theme == R_JUNGLE ? M_BPOOL : theme == R_ICE ? M_ICEPOOL : M_LAVAPOOL;
    static const int trap_model[] = { M_SPIKES, M_AXE, M_CRACK, 0 };
    rs = (uint32_t)room * 7919u + 77u;
    int n = room < 2 || room >= SHOP_ROOM ? 0 : room % 3 == 0 ? 2 : 2 + room / 3;
    if (n > 8) n = 8;
    for (int i = 0; i < n; i++) {
        int kind = theme && i % 3 == 0 ? T_POOL : (int)(rr() * 3);
        for (int k = 0; k < 30; k++) {
            float x = rr() * 34 - 17, z = rr() * 27 - 12;
            if (!free_place(x, z, 1.6f)) continue;
            Trap *t = &traps[trap_n++];
            *t = (Trap){ .kind = kind, .x = x, .z = z, .wide = kind == T_POOL ? 1.3f + rr() * .7f : 1.35f, .phase = rr() * 4 };
            int m = kind == T_POOL ? pool : trap_model[kind];
            t->go = put(m, place_of(x, kind == T_AXE ? 10.8f : .02f, z), qturn(0, 0, 0), kind == T_AXE ? 1 : t->wide);
            if (kind == T_SPIKES) t->part = lid(t->go, m);
            break;
        }
    }
    if (!theme || room >= SHOP_ROOM) return;
    int floor_ = theme == R_JUNGLE ? M_FERN : theme == R_ICE ? M_CRYSTAL : M_LAVAROCK, up = theme == R_JUNGLE ? M_VINE : theme == R_ICE ? M_ICICLES : 0;
    int many = quality_much(18);
    for (int i = 0; i < many && decor_n < 40; i++) {         // along the walls, where nobody walks
        float along = rr() * 42 - 21, off = 23.2f - rr() * .8f, x, z;
        int side = i % 3;
        if (side == 0) { x = along; z = off; } else { x = side == 1 ? off : -off; z = along; }
        if (side == 0 ? fabsf(fabsf(x) - 12) < 2.6f || fabsf(x) < 2.6f : fabsf(z - 6) < 2.6f) continue;       // not in front of a gate
        decor[decor_n++] = put(floor_, place_of(x, 0, z), qturn(0, rr() * 360, 0), .8f + rr() * .9f);
        if (up && i % 2 == 0 && decor_n < 40) decor[decor_n++] = put(up, place_of(rr() * 40 - 20, 11, rr() * 40 - 20), qturn(0, rr() * 360, 0), .9f + rr() * .6f);
    }
}

static void spike(Trap *t, V3 me, int hurt, float clock)
{
    float c = fmodf(clock + t->phase, 4), up = c < 2.4f ? -1.05f : c < 3.2f ? -.85f + .06f * sinf(c * 60) : c < 3.3f ? lerpf(-.85f, 0, (c - 3.2f) / .1f) : c < 3.8f ? 0 : lerpf(0, -1.05f, (c - 3.8f) / .2f);
    void *tr = go_transform(il2_held(t->part));
    if (tr) tr_local(tr, (V3){ 0, up, 0 });
    int is = c >= 3.2f && c < 3.8f;
    if (is && !t->open) sfx("spikes", place_of(t->x, 0, t->z), .5f, 4, 1.5f);
    t->open = is;
    if (is && fabsf(me.x - t->x) < t->wide && fabsf(me.z - t->z) < t->wide && me.y < 2.8f) dungeon_hit_me(hurt, vadd(arena_place(), me));
}

static void axe(Trap *t, V3 me, int hurt, float clock)
{
    float a = 42 * sinf((clock + t->phase) * 1.85f), before = 42 * sinf((clock + t->phase - .03f) * 1.85f), r = a * PI / 180;
    void *tr = go_transform(il2_held(t->go));
    if (tr) game_place(tr, place_of(t->x, 10.8f, t->z), qturn(0, 0, a));
    V3 blade = { t->x + sinf(r) * 9.5f, 10.8f - cosf(r) * 9.5f, t->z }, body = { me.x, clampf(blade.y, me.y - 1.5f, me.y), me.z };
    if ((a > 0) != (before > 0)) sfx("throw", vadd(arena_place(), blade), .6f, 5, .6f);
    if (fabsf(body.x - blade.x) < 1.05f && fabsf(body.y - blade.y) < .7f && fabsf(body.z - blade.z) < .35f) dungeon_hit_me(hurt, vadd(arena_place(), me));
}

static void swap_floor(Trap *t, int model) { drop(&t->go); t->go = put(model, place_of(t->x, .02f, t->z), qturn(0, 0, 0), t->wide); }
static void floor_falls(Trap *t, V3 me, int hurt)
{
    double now = now_s();
    int on = hypotf(me.x - t->x, me.z - t->z) < t->wide && me.y < 2.6f;
    void *tr = go_transform(il2_held(t->go));
    if (t->open == 0) { if (on) { t->open = 1; t->since = now; sfx("rumble", place_of(t->x, 0, t->z), .6f, 5, 2); } }
    else if (t->open == 1) {                                 // it shakes: get off it
        if (tr) game_place(tr, place_of(t->x + rnd(-.03f, .03f), .02f + rnd(0, .03f), t->z + rnd(-.03f, .03f)), qturn(rnd(-1.5f, 1.5f), 0, rnd(-1.5f, 1.5f)));
        if (now - t->since < .9) return;
        t->open = 2;
        t->since = now;
        swap_floor(t, M_PIT);
        sfx("break", place_of(t->x, 0, t->z), .9f, 6, .7f);
        for (int k = 0; k < 6; k++) beast_bit(M_BROCK, place_of(t->x + rnd(-1, 1), .3f, t->z + rnd(-1, 1)), (V3){ 0, 2, 0 }, .9f, .3f, .02f, 1);
    } else {
        if (on && hypotf(me.x - t->x, me.z - t->z) < t->wide * .85f) {
            dungeon_hit_me(hurt, vadd(arena_place(), me));
            tell("You fell through the floor!");
            teleport(vadd(arena_place(), arena_spot(0, my_actor % 10)), 1);
        }
        if (now - t->since > 5) { t->open = 0; swap_floor(t, M_CRACK); }
    }
}

static void pool(Trap *t, V3 me, int hurt, float dt)
{
    int on = hypotf(me.x - t->x, me.z - t->z) < t->wide && me.y < 2.4f;
    t->in = on ? t->in + dt : 0;
    if (t->in > .35) { t->in = 0; dungeon_hit_me(hurt, vadd(arena_place(), me)); }
    if (rand() % 90 == 0) beast_bit(rooms_theme(built) == R_JUNGLE ? M_BGOO : rooms_theme(built) == R_ICE ? M_BFLUFF : M_BSPARK, place_of(t->x + rnd(-1, 1), .1f, t->z + rnd(-1, 1)), (V3){ 0, 1.2f, 0 }, .9f, .15f, .05f, 0);
}

// ---- the chest ----

static struct { int tier, state; V3 at; uint32_t go, lid; double since; } box;       // state: 0 none, 1 closed, 2 open
void rooms_chest(int tier, V3 local)
{
    static const int model[3] = { M_CHEST, M_CHEST2, M_CHEST3 };
    if (tier < 0 || tier > 2 || arena_kind() != A_DUNGEON) return;
    drop(&box.lid); drop(&box.go);
    box.tier = tier; box.state = 1; box.at = local; box.since = now_s();
    box.go = put(model[tier], vadd(arena_place(), local), qturn(0, 0, 0), 1.15f);
    box.lid = lid(box.go, model[tier]);
    sfx("flagwin", vadd(arena_place(), local), .8f, 12, 1.3f);
    for (int i = 0; i < 6; i++) beast_bit(M_BSPARK, vup(vadd(arena_place(), local), .8f), vup(rball(), 2), 1, .3f, .02f, 1);
}

static void loot(int hard)
{
    static const int least[3] = { 60, 150, 400 }, most[3] = { 150, 350, 800 };
    char s[200];
    int coins = rooms_coins((int)rnd(least[box.tier], most[box.tier] + 1), hard), n = 0;
    if (skill(S_COINS) >= 1) coins = coins * 3 / 2;
    pr_found(coins);
    n += snprintf(s, sizeof s, "+%s coins", num(coins));
    for (int i = 0; i < 1 + (box.tier == 2) + (skill(S_COINS) >= 4); i++) {
        float r = rnd(0, 1);
        if (r < .35f) { arms_find(ITEM_POTION, 1); n += snprintf(s + n, sizeof s - n, ", a potion"); }
        else if (r < .6f) { arms_find(ITEM_BOMB, 2); n += snprintf(s + n, sizeof s - n, ", 2 bombs"); }
        else if (r < .82f) { arms_find(ITEM_KNIFE, 4); n += snprintf(s + n, sizeof s - n, ", 4 throwing knives"); }
        else { arms_stronger(); n += snprintf(s + n, sizeof s - n, ", strength: 25%% more damage in this dungeon"); }
    }
    tell("Treasure! %s", s);
}

static void chest_tick(int hard)
{
    if (!box.state) return;
    V3 at = vadd(arena_place(), box.at), hand;
    Q4 q;
    float open = box.state == 2 ? smooth((float)(now_s() - box.since) / .6f) : 0;
    void *tr = go_transform(il2_held(box.lid));
    if (tr) tr_turn(tr, qturn(105 * open, 0, 0));
    if (box.state == 1 && rand() % 30 == 0) beast_bit(M_BSPARK, vadd(vup(at, .7f), vmul(rball(), .5f)), (V3){ 0, .6f, 0 }, .8f, .12f, .02f, 0);
    for (int i = 0; i < 2 && box.state == 1; i++)
        if (hand_at(i, &hand, &q) && vdist(hand, vup(at, .4f)) < 1.1f) {
            box.state = 2;
            box.since = now_s();
            sfx_me("buy", .8f);
            buzz(i, .7f, .2f);
            for (int k = 0; k < 10; k++) beast_bit(M_BSPARK, vup(at, .6f), vup(vmul(rball(), 2), 4), 1.1f, .2f, .02f, 1);
            loot(hard);
        }
}

// ---- the shop ----

#define WARES 6
static const struct { const char *name; int model, price, what, n; float size; } wares[WARES] = {
    { "Potion: 2 health when you drink it", M_POTION, 200, ITEM_POTION, 1, 2.2f }, { "2 bombs", M_BOMB, 250, ITEM_BOMB, 2, 1.8f }, { "5 throwing knives", M_KNIFE, 150, ITEM_KNIFE, 5, 1.8f },
    { "Strength: 25% more damage in this dungeon", M_POWER, 600, 10, 0, 1.7f }, { "A heart for the team", M_HEARTGEM, 800, 11, 0, 1.7f }, { "Ring the bell: the next room", M_BELL, 0, 12, 0, 1.3f } };
static struct { uint32_t stand, ware; } shelf[WARES];
static uint32_t seller;
static int near_, was[2], rung;
static int cost(int i) { return skill(S_COINS) >= 3 ? wares[i].price * 4 / 5 : wares[i].price; }
static double said, nod;

static void shop_gone(void) { for (int i = 0; i < WARES; i++) { drop(&shelf[i].stand); drop(&shelf[i].ware); } drop(&seller); near_ = -1; rung = 0; }
static V3 shelf_at(int i) { return place_of(-10 + i * 4.f, 0, 2); }

static void shop_tick(void)
{
    if (!il2_alive(il2_held(seller))) {
        shop_gone();
        for (int i = 0; i < WARES; i++) { shelf[i].stand = put(M_STAND, shelf_at(i), qturn(0, 0, 0), 1); shelf[i].ware = put(wares[i].model, vup(shelf_at(i), 1.35f), qturn(0, 0, 0), wares[i].size); }
        seller = put(M_MERCHANT, place_of(0, 0, 5), qturn(0, 0, 0), 1.1f);
        sfx("buy", place_of(0, 1, 5), .7f, 10, .8f);
    }
    float t = (float)fmod(now_s(), 1000);
    void *tr = go_transform(il2_held(seller));
    V3 head = { 0, 0, 0 };
    my_head(&head, 0);
    if (tr) game_place(tr, place_of(0, .03f * fabsf(sinf(t * 2)), 5), qturn(now_s() < nod ? 14 * sinf((float)(nod - now_s()) * 9) : 0, yaw_of(vsub(place_of(0, 0, 5), head)), 0));
    int now_near = -1;
    for (int i = 0; i < WARES; i++) {
        if ((tr = go_transform(il2_held(shelf[i].ware)))) game_place(tr, vup(shelf_at(i), 1.35f + .04f * sinf(t * 2 + i)), qturn(0, fmodf(t * 40, 360), 0));
        for (int k = 0; k < 2; k++) {
            V3 hand;
            Q4 q;
            if (!hand_at(k, &hand, &q) || vdist(hand, vup(shelf_at(i), 1.3f)) > .75f) continue;
            now_near = i;
            if (!trigger(k) || was[k]) continue;
            if (wares[i].what < 3 && !arms_room(wares[i].what)) { tell("You can't carry more of those"); continue; }
            if (wares[i].what == 12 ? rung : wares[i].price && !pr_spend(cost(i))) { tell(wares[i].what == 12 ? "You rang it already. The others have to ring it too" : "You have %s coins, it costs %s", num(pr_get("coins")), num(cost(i))); continue; }
            nod = now_s() + 1;
            buzz(k, .7f, .15f);
            sfx_me(wares[i].what == 12 ? "tink" : "buy", .8f);
            if (wares[i].what < 3) { arms_find(wares[i].what, wares[i].n); tell("Bought: %s", wares[i].name); }
            else if (wares[i].what == 10) { arms_stronger(); tell("You feel strong: 25%% more damage"); }
            else { if (wares[i].what == 12) rung = 1; dungeon_ask(wares[i].what - 10); }
        }
    }
    was[0] = trigger(0);
    was[1] = trigger(1);
    if (now_near >= 0 && (now_near != near_ || now_s() > said)) {
        said = now_s() + 4;
        if (wares[now_near].price) tell("%s: %s coins. Trigger = buy", wares[now_near].name, num(cost(now_near))); else tell("%s. Trigger = ring", wares[now_near].name);
    }
    near_ = now_near;
}

// ---- every frame ----

void rooms_clear(void)
{
    for (int i = 0; i < trap_n; i++) { drop(&traps[i].part); drop(&traps[i].go); }
    for (int i = 0; i < decor_n; i++) drop(&decor[i]);
    trap_n = decor_n = 0;
    drop(&box.lid); drop(&box.go);
    box.state = 0;
    shop_gone();
}

void rooms_tick(float dt, int phase, int hard)
{
    V3 me;
    if (phase == 3 && built >= SHOP_ROOM) shop_tick(); else if (seller) shop_gone();
    int have = my_head(&me, 0) && inside();
    if (!have) return;
    chest_tick(hard);
    me = vsub(me, arena_place());
    float clock = (float)fmod(now_s(), 4000);
    int hurt = hard == 2 ? 2 : 1;
    if (phase || now_s() - born < 3) me.y = 50;                       // they move, but nobody is hit right at the start
    for (int i = 0; i < trap_n; i++) {
        Trap *t = &traps[i];
        if (!il2_alive(il2_held(t->go))) continue;
        if (t->kind == T_SPIKES) spike(t, me, hurt, clock);
        else if (t->kind == T_AXE) axe(t, me, hurt, clock);
        else if (t->kind == T_FLOOR) floor_falls(t, me, hurt);
        else pool(t, me, hurt, dt);
    }
}
