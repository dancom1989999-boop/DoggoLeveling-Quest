// The dungeon: a game for everyone together. Each round is a new room full of monsters, and every third room has a mini boss:
// the Goblin Chief, the Bone Knight or the Slime King. You fight on foot, with your blades or with weapons bought for the dungeon (arms.c).
// Everyone has health; when it is gone you go back to the door and the team loses a heart. A dead monster's attack is gone with it, and a cut
// interrupts a small monster. The host moves the monsters and counts; everyone's own game says whether they were hit.
// The same messages as Dungeon.cs of the PC mod.
#include "dungeon.h"
#include "arena.h"
#include "arms.h"
#include "beasts.h"
#include "extra.h"
#include "frost.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "rooms.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

enum { GOBLIN, SKELETON, CHIEF, KNIGHT, SLIME, MAGE, KING, SLIMELET, DRAGON, ZOMBIE, TYPES };
enum { SLOWED = 1, STUNNED = 2, BURNING = 4, POISONED = 8, QUIETLY = 16 };
#define EACH 8                                               // numbers for each monster in the message: id, type, x, z, yaw, health, most health, slowed or stunned
static const int model_of[TYPES] = { M_GOBLIN, M_SKELETON, M_CHIEF, M_KNIGHT, M_SLIME, M_MAGE, M_SLIME, M_SLIME, M_DRAGON, M_ZOMBIE };
static const float size_of[TYPES] = { 1, 1, 2.8f, 2.4f, 1.3f, 1, 4.2f, .7f, 2.5f, 1 }, tall_of[TYPES] = { 1.15f, 1.8f, 3.2f, 4.3f, 1, 2, 3.2f, .6f, 5, 1.75f }, wide_of[TYPES] = { .45f, .5f, 1.2f, 1.2f, .6f, .5f, 2, .35f, 2, .45f };
static const int health_of[TYPES] = { 260, 380, 4500, 5500, 340, 420, 5000, 120, 9000, 300 };
static const char *const name_of[TYPES] = { "goblin", "skeleton", "Goblin Chief", "Bone Knight", "slime", "mage", "Slime King", "small slime", "Dragon", "zombie" };
// Where they come in at the graveyard, and the part it is in: 0 where you start, 1 the back on the left, 2 the back on the right.
static const float graves[6][3] = { { -22, -13, 0 }, { 22, -13, 0 }, { -12, 22, 1 }, { -22, 6, 1 }, { 12, 22, 2 }, { 22, 6, 2 } };
static const float doors[3][2] = { { -12, -6 }, { 12, -6 }, { 0, 8 } };        // between 0 and 1, 0 and 2, 1 and 2
#define GEM_AT ((V3){ 0, 1.4f, -11 })
#define LAST_WAVE 12                                         // of the castle
static int mode(void) { int k = arena_kind(); return k == A_ZOMBIES ? 1 : k == A_CASTLE ? 2 : 0; }
static const float gates[5][2] = { { -12, 22 }, { 0, 22 }, { 12, 22 }, { -22, 6 }, { 22, 6 } };

// What the host knows.
typedef struct { int id, type, hp, max, state, quarters; float x, z, yaw, gx, gz, run; double next, until, slow, stun, struck, blink, burn, poison, dot; } Mon;       // state: 0 walks, 1 stands and strikes, 2 charges or jumps
static Mon mon[MON];
static int on, room, hearts, most_hearts, to_spawn, phase, next_id = 1, crowd = 1;
static int hard = 1, shop_after, bells[24], bell_n;
static const char *const hard_names[3] = { "Easy", "Normal", "Nightmare" };
static double next_spawn, next_send, next_full, next_room, heard, next_shot_at;
// What everyone sees.
typedef struct { int id, type, kind, flags, left, max; float x, z, yaw, sx, sz, syaw, hp; double seen, strike, dead, flash, told; uint32_t go, part[7]; } View;
static View view[MON];
static int seen_room, seen_hearts, seen_left, seen_phase = 2, seen_hard = 1, my_health;
static double next_regen;
static double my_safe, next_flush;
static struct { int id, amount, effect; } pending[MON];
static const char limbs[] = "bhlr12t";

int dungeon_on(void) { return on; }
int dungeon_room(void) { return on ? room : seen_room; }
int dungeon_fight(void) { return A_FIGHTS(arena_kind()) && inside(); }
int dungeon_health(int *most) { if (most) *most = 3 + arms_armour() + (arms_class() == C_KNIGHT) + (skill(S_LIFE) >= 5 ? 3 : skill(S_LIFE) >= 3 ? 2 : skill(S_LIFE) >= 1); return my_health; }
int dungeon_hard(void) { return on ? hard : seen_phase == 2 ? pr_option("set_dg_hard", 2) - 1 : seen_hard; }
void dungeon_next_hard(void) { int h = pr_option("set_dg_hard", 2) % 3; pr_put("set_dg_hard", h + 1); note("The next dungeon you host: %s", hard_names[h]); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 world_of(float x, float y, float z) { return vadd(arena_place(), (V3){ x, y, z }); }
static int is_boss_room(int n) { return n % (mode() == 1 ? 5 : mode() == 2 ? 4 : 3) == 0; }
static int is_boss(int type) { return type == CHIEF || type == KNIGHT || type == KING || type == DRAGON; }
static int boss_of(int n) { static const int who[3] = { CHIEF, KNIGHT, KING }; if (mode()) return mode() == 2 && n >= LAST_WAVE ? DRAGON : who[(n / (mode() == 1 ? 5 : 4) - 1) % 3]; return n == LAST_ROOM ? DRAGON : who[(n / 3 - 1) % 3]; }
static int cash;                                             // zombies: my points in this game
int  zombie_cash(void) { return cash; }
int  zombie_pay(int n) { if (cash < n) return 0; cash -= n; return 1; }

const char *dungeon_status(void)
{
    static char s[200];
    if (seen_phase == 2 && !on) return "The dungeon is closed. Start it in the menu: Dungeon and monsters.";
    int most, h = dungeon_health(&most);
    if (mode() == 1) { snprintf(s, sizeof s, "Zombies, wave %d. %d left. The team has %d heart%s. Your health: %d of %d. Your points: %d", dungeon_room(), seen_left, seen_hearts, seen_hearts == 1 ? "" : "s", h, most, cash); return s; }
    if (mode() == 2) { snprintf(s, sizeof s, "Protect the castle, wave %d of %d. %d monsters left. The crystal: %d of 60. Your health: %d of %d", dungeon_room(), LAST_WAVE, seen_left, seen_hearts, h, most); return s; }
    if (seen_phase == 3) { snprintf(s, sizeof s, "The shop. Room %d comes next. The team has %d heart%s", dungeon_room() + 1, seen_hearts, seen_hearts == 1 ? "" : "s"); return s; }
    snprintf(s, sizeof s, "%s. Room %d%s. %d monster%s left. The team has %d heart%s. Your health: %d of %d", hard_names[dungeon_hard()], dungeon_room(), is_boss_room(dungeon_room()) ? " (mini boss)" : "", seen_left, seen_left == 1 ? "" : "s", seen_hearts, seen_hearts == 1 ? "" : "s", h, most);
    return s;
}

static void gone(View *v) { hazards_stop(v->id); for (int i = 0; i < 7; i++) { il2_drop(v->part[i]); v->part[i] = 0; } drop(&v->go); v->id = 0; }
void dungeon_again(void) { for (int i = 0; i < MON; i++) if (view[i].id) { for (int k = 0; k < 7; k++) { il2_drop(view[i].part[k]); view[i].part[k] = 0; } drop(&view[i].go); } arms_clear(); }
static void pots_gone(void);
void dungeon_clear(void) { pots_gone(); for (int i = 0; i < MON; i++) if (view[i].id) gone(&view[i]); memset(pending, 0, sizeof pending); seen_phase = 2; arms_clear(); }

// ---- the list of monsters, from the host ----

static void take(const float *f, int n)
{
    double now = now_s();
    for (int i = 0; i < MON; i++) view[i].hp = view[i].id ? -1 : 0;
    for (int k = 0; k + EACH <= n; k += EACH) {
        int id = (int)f[k], type = (int)f[k + 1], fine = 1;
        for (int i = 0; i < EACH; i++) fine &= isfinite(f[k + i]) != 0;
        if (!fine || id <= 0 || type < 0 || type >= TYPES || fabsf(f[k + 2]) > 30 || fabsf(f[k + 3]) > 30 || f[k + 6] < 1) continue;
        View *v = 0;
        for (int i = 0; i < MON; i++) if (view[i].id == id) v = &view[i];
        for (int i = 0; i < MON && !v; i++) if (!view[i].id) { v = &view[i]; memset(v, 0, sizeof *v); v->id = id; v->sx = f[k + 2]; v->sz = f[k + 3]; v->syaw = f[k + 4]; }
        if (!v) continue;
        if (hypotf(f[k + 2] - v->sx, f[k + 3] - v->sz) > 8) { v->sx = f[k + 2]; v->sz = f[k + 3]; }     // a mage that went somewhere else
        v->type = type; v->x = f[k + 2]; v->z = f[k + 3]; v->yaw = f[k + 4]; v->hp = f[k + 5]; v->max = (int)fminf(f[k + 6], 1e8f); v->flags = (int)f[k + 7]; v->seen = now;
        if (now - v->told > .5) v->left = (int)fminf(f[k + 5], 1e8f);           // what I hit myself just now may not be in it yet
    }
}

// ---- the host ----

static void send(int sure)
{
    float f[MON * EACH];
    int n = 0, left = to_spawn;
    double now = now_s();
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (!m->id) continue;
        left++;
        f[n++] = m->id; f[n++] = m->type; f[n++] = m->x; f[n++] = m->z; f[n++] = m->yaw; f[n++] = m->hp; f[n++] = m->max; f[n++] = (now < m->slow ? SLOWED : 0) | (now < m->stun ? STUNNED : 0) | (now < m->burn ? BURNING : 0) | (now < m->poison ? POISONED : 0);
    }
    next_send = now + .15;
    if (now > next_full) { next_full = now + 2; sure = 1; }
    seen_room = room; seen_hearts = hearts; seen_left = left; seen_phase = phase; seen_hard = hard;
    heard = now;
    net_msg(sure, 0, "dun", "iiiiF", room, hearts, left, phase + 10 * hard, f, n);
    take(f, n);
}

static Mon *spawn(int type, float x, float z)
{
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (m->id) continue;
        float tier = is_boss(type) ? (1 + .6f * (crowd - 1)) * (1 + .08f * (room - 3)) : 1 + (type == ZOMBIE ? .12f : .08f) * (room - 1);
        static const float more[3] = { .7f, 1, 1.6f };
        memset(m, 0, sizeof *m);
        m->id = next_id++;
        m->type = type;
        m->max = m->hp = (int)(health_of[type] * fminf(tier, is_boss(type) ? 8 : 2.6f) * more[hard]);
        m->x = x; m->z = z; m->yaw = 180;
        m->next = now_s() + 1.5 + rnd(0, .6f);
        return m;
    }
    return 0;
}

static void start_room(int n)
{
    room = n;
    phase = 0;
    memset(mon, 0, sizeof mon);
    int boss = is_boss_room(n), m_ = mode();
    if (!m_) { room_put("dgRoom", net_int(room), 0, 0); if (inside()) arena_send_to(arena_spot(0, my_actor % 10)); }       // a new room: back to the door
    to_spawn = boss ? 1 + crowd + n / 6 : 4 + n + 2 * (crowd - 1);
    if (m_ == 1) to_spawn = 5 + 2 * n + 3 * (crowd - 1);
    if (m_ == 2) to_spawn = 5 + 2 * n + 2 * (crowd - 1);
    if (to_spawn > (m_ ? 40 : 22)) to_spawn = m_ ? 40 : 22;
    next_spawn = now_s() + 4;
    if (boss) spawn(boss_of(n), m_ == 1 ? 21 : 0, m_ == 1 ? -13 : 14);
    char s[120];
    if (m_) snprintf(s, sizeof s, boss ? "Wave %d, and the %s comes too!" : "Wave %d!", n, name_of[boss ? boss_of(n) : 0]);
    else if (boss) snprintf(s, sizeof s, "Room %d: the %s is waiting for you!", n, name_of[boss_of(n)]); else if (n % 5 == 1 && n > 1) snprintf(s, sizeof s, "Room %d. Welcome to %s!", n, rooms_name(n)); else snprintf(s, sizeof s, "Room %d. They are coming!", n);
    frost_announce(s);
    send(1);
}

/// The merchant comes: everyone can buy something, and rings the bell when ready.
static void start_shop(void)
{
    phase = 3;
    bell_n = 0;
    next_room = now_s() + 45;
    room_put("dgRoom", net_int(SHOP_ROOM + room), 0, 0);
    if (inside()) arena_send_to(arena_spot(0, my_actor % 10));
    frost_announce("The merchant is here! Hold your hand at something and pull the trigger. Ring the bell when you are ready");
    send(1);
}

static void hears(int who, int what)
{
    if (!on || phase != 3) return;
    char s[120];
    if (what == 1) { hearts++; snprintf(s, sizeof s, "%s bought a heart for the team! %d hearts", person_name(who), hearts); frost_announce(s); send(1); }
    if (what != 2) return;
    int in = 0;
    for (int i = 0; i < bell_n; i++) if (bells[i] == who) return;
    if (bell_n < 24) bells[bell_n++] = who;
    for (int i = 0; i < people_n; i++) in += people[i].seen && in_arena(people[i].head) && (people[i].mine || people[i].has_mod);
    if (bell_n >= in) { next_room = now_s() + 1; return; }
    snprintf(s, sizeof s, "%s is ready (%d of %d)", person_name(who), bell_n, in);
    frost_announce(s);
}
/// Host: someone bought this door.
void zombie_door(int i, int who)
{
    if (!am_host) { net_msg(1, 0, "dundoor", "i", i); return; }
    if (i < 0 || i > 2 || arena_room() >> i & 1) return;
    arena_room_put(arena_room() | 1 << i);
    char s[90];
    snprintf(s, sizeof s, "%s opened a door!", person_name(who));
    frost_announce(s);
}
void dungeon_ask(int what) { if (am_host) hears(my_actor, what); else net_msg(1, 0, "dunbuy", "i", what); }

void dungeon_begin(int players)
{
    on = 1;
    hard = pr_option("set_dg_hard", 2) - 1;
    if (hard < 0 || hard > 2) hard = 1;
    crowd = players < 1 ? 1 : players;
    hearts = 2 + crowd > 8 ? 8 : 2 + crowd;
    hearts += hard == 0 ? 2 : hard == 2 && hearts > 1 ? -1 : 0;
    if (mode() == 1) { hearts++; arena_room_put(0); }        // all doors are closed again
    if (mode() == 2) hearts = 60;
    most_hearts = hearts + 2;
    cash = 0;
    next_id = 1;
    my_health = 0;
    arms_new_game();
    start_room(1);
}

/// The host is gone and I am the new one: their game is over.
void dungeon_left(void)
{
    if (on || seen_phase == 2) return;
    for (int i = 0; i < MON; i++) if (view[i].id) gone(&view[i]);
    seen_phase = 2;
    seen_room = 0;
    net_msg(1, 0, "dunover", "i", 0);
}

void dungeon_end(void)
{
    if (!on) return;
    on = 0;
    phase = 2;
    memset(mon, 0, sizeof mon);
    to_spawn = 0;
    send(1);
}

static void attack(Mon *m, int kind, V3 from, V3 to) { m->struck = now_s(); net_msg(1, 0, "dunatk", "iivv", m->id, kind, from, to); dungeon_attack(m->id, kind, from, to); }
static void stop(Mon *m) { if (now_s() - m->struck < 2.5) net_msg(1, 0, "dunstop", "i", m->id); hazards_stop(m->id); }

static void lose_heart(int who)
{
    if (!on || phase || mode() == 2) return;                 // at the castle only the crystal counts
    hearts--;
    char s[120];
    if (hearts > 0) snprintf(s, sizeof s, "%s is down! %d heart%s left", person_name(who), hearts, hearts == 1 ? "" : "s"); else snprintf(s, sizeof s, "%s is down. No hearts left!", person_name(who));
    frost_announce(s);
    send(1);
}

static void damage(int id, int amount, int effect)
{
    double now = now_s();
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (m->id != id || !on || !id) continue;
        int boss = is_boss(m->type);
        m->hp = amount >= m->hp ? 0 : m->hp - (amount > 1 ? amount : 1);
        if (m->hp <= 0) {
            stop(m);                                         // what it was about to do does not happen any more
            if (is_boss(m->type)) for (int k = 0; k < MON; k++) if (m->type == DRAGON && &mon[k] != m) mon[k].id = 0;
            Mon was = *m;
            m->id = 0;
            if (boss) { char s[80]; snprintf(s, sizeof s, "The %s is beaten!", name_of[was.type]); frost_announce(s); }
            if (was.type == SLIME) for (int k = -1; k <= 1; k += 2) { Mon *s = spawn(SLIMELET, was.x + k * .8f, was.z); if (s) s->next = now + .8; }
            send(1);
            return;
        }
        if (effect & BURNING) m->burn = now + 3;
        if (effect & POISONED) m->poison = now + 5;
        if (effect & SLOWED) m->slow = now + (boss ? 1.5 : 3);
        if (boss) {                                          // every quarter of its health it needs a moment
            int q = 3 - (int)((long long)m->hp * 4 / m->max);
            if (q > m->quarters) {
                m->quarters = q;
                stop(m);
                m->state = 0;
                m->stun = now + 2.2;
                m->next = now + 3;
                char s[80];
                snprintf(s, sizeof s, "The %s is dizzy! Now!", name_of[m->type]);
                frost_announce(s);
                if (m->type == DRAGON) for (int k = -1; k <= 1; k += 2) spawn(GOBLIN, k * 12, 20);
                if (m->type == KING) for (int k = -1; k <= 1; k += 2) spawn(SLIMELET, m->x + k * 2.6f, m->z);
            }
        } else if (!(effect & QUIETLY)) {                    // a hit breaks off what a small one is doing
            if (m->state || now - m->struck < 1.2) stop(m);
            m->state = 1;
            m->until = now + .4;
            if (m->next < now + .8) m->next = now + .8;
            if (effect & STUNNED) { m->stun = now + 1.3; if (m->next < now + 1.8) m->next = now + 1.8; }
        }
        send(1);
        return;
    }
}

static int part_at(float x, float z) { return z < -6 ? 0 : x < 0 ? 1 : 2; }

/// Every frame. 0 = the dungeon is over.
int dungeon_tick_host(float dt)
{
    double now = now_s();
    if (!on) return 0;
    if (!A_FIGHTS(arena_kind())) return 0;
    if (hearts <= 0) { char s[100]; snprintf(s, sizeof s, mode() == 1 ? "The zombies won. You got to wave %d" : mode() == 2 ? "The crystal is broken! You got to wave %d" : "The dungeon won. You got to room %d", room); frost_announce(s); net_msg(1, 0, "dunover", "i", room); return 0; }
    // who is in the room
    V3 at[25];
    int n = 0;
    for (int i = 0; i < people_n && n < 24; i++) if (people[i].seen && in_arena(people[i].head) && (people[i].mine || people[i].has_mod)) at[n++] = vsub(people[i].head, arena_place());
    if (!n) return 1;                                        // nobody is in yet
    int alive = 0, busy = 0;
    for (int i = 0; i < MON; i++) if (mon[i].id) { alive++; busy += !is_boss(mon[i].type) && mon[i].state && now - mon[i].struck < 1; }
    int how = mode();
    if (phase == 1 && !how && room >= LAST_ROOM) return now < next_room;                             // the dragon is beaten: that was it
    if (phase == 1 && how == 2 && room >= LAST_WAVE) return now < next_room;
    if (phase) { if (now > next_room) { if (phase == 1 && shop_after) start_shop(); else start_room(room + 1); } else if (now > next_send) send(0); return 1; }
    for (int i = 0; i < MON; i++) {                          // fire and poison go on by themselves
        Mon *m = &mon[i];
        if (!m->id || now < m->dot || (now >= m->burn && now >= m->poison)) continue;
        m->dot = now + .5;
        damage(m->id, (now < m->burn ? 45 : 0) + (now < m->poison ? 30 : 0), QUIETLY);
    }
    int most = (how ? 6 : 4) + crowd;
    if (is_boss_room(room)) most = (how ? 5 : 3) + crowd;
    if (how == 1) most += room / 3;
    if (most > (how ? 13 : 10)) most = how ? 13 : 10;
    if (to_spawn > 0 && now > next_spawn && alive < most) {
        const float *g = gates[rand() % 5];
        if (how == 1) do g = graves[rand() % 6]; while (g[2] > 0 && !(arena_room() & (1 << ((int)g[2] - 1))) && arena_room() < 4);        // only where someone can get to them
        if (how == 1 && g[2] > 0 && !(arena_room() & 3)) g = graves[rand() % 2];
        float r = rnd(0, 1);
        next_spawn = now + 1.1;
        to_spawn--;
        if (how == 1) spawn(ZOMBIE, g[0] + rnd(-.8f, .8f), g[1] + rnd(-.8f, .8f)); else spawn(room >= 4 && r < .14f ? MAGE : room >= 2 && r < .34f ? SLIME : room >= 2 && r < .6f ? SKELETON : GOBLIN, g[0] + rnd(-1, 1), g[1] + rnd(-.5f, .5f));
    }
    if (!to_spawn && !alive) {
        int boss = is_boss_room(room);
        phase = 1;
        shop_after = !how && boss && room < LAST_ROOM;
        int tier = how ? -1 : boss ? 2 : room == 2 || rand() % 100 < 45 ? room >= 7 && rand() % 2 : -1;
        next_room = now + (tier >= 0 ? 13 : 7);
        if (boss && hearts < most_hearts) hearts++;
        if (how == 2) hearts = hearts + 6 > 60 ? 60 : hearts + 6;
        char s[120];
        if (tier >= 0) { V3 c = rooms_spot(); net_msg(1, 0, "dunchest", "iv", tier, c); rooms_chest(tier, c); }
        snprintf(s, sizeof s, boss ? "Room %d cleared! A heart back, and a treasure" : tier >= 0 ? "Room %d cleared! There is a treasure chest. Touch it" : "Room %d cleared! The next door opens...", room);
        if (how) snprintf(s, sizeof s, how == 2 && room >= LAST_WAVE ? "The castle is safe! You held out for all %d waves!" : "Wave %d is over. The next one comes in 7 seconds", room);
        else if (room >= LAST_ROOM) snprintf(s, sizeof s, "The dragon is dead! You beat the whole dungeon on %s!", hard_names[hard]);
        frost_announce(s);
        net_msg(1, 0, "dunclear", "ib", room, boss);
        dungeon_cleared(room, boss);
        send(1);
        return 1;
    }
    const float *obs;
    int on_ = arena_obstacles(&obs), may = busy < 1 + crowd;       // not all of them at the same time
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (!m->id) continue;
        int t = 0;
        for (int k = 1; k < n; k++) if (hypotf(at[k].x - m->x, at[k].z - m->z) < hypotf(at[t].x - m->x, at[t].z - m->z)) t = k;
        int gem = 0;
        if (how == 2 && hypotf(at[t].x - m->x, at[t].z - m->z) > 5.5f) { gem = 1; at[n] = GEM_AT; t = n; }
        float dx = at[t].x - m->x, dz = at[t].z - m->z, d = hypotf(dx, dz), speed = 0, wx = 0, wz = 0;
        if (d > .01f) { wx = dx / d; wz = dz / d; }
        V3 me = { m->x, 0, m->z }, you = { at[t].x, 0, at[t].z }, face = { at[t].x, at[t].y - .3f, at[t].z };
        if (m->state && now > m->until) m->state = 0;
        if (how == 1) {                                      // through the doors, not through the walls
            int z0 = part_at(m->x, m->z), z1 = part_at(at[t].x, at[t].z), open_ = arena_room(), door = z0 == z1 ? -1 : z0 + z1 - 1;       // 0-1 is door 0, 0-2 door 1, 1-2 door 2
            if (door >= 0 && !(open_ >> door & 1)) door = z0 == 0 || z1 == 0 ? z0 == 0 ? (z1 == 1 ? 1 : 0) : 2 : z0 == 1 ? 0 : 1;           // the other way round
            if (door >= 0) {
                float gx = doors[door][0], gz = doors[door][1], side = door == 2 ? (z0 == 1 ? 1 : -1) : z0 == 0 ? 1 : -1;
                if (door == 2) { if (fabsf(m->z - gz) < 1) gx += side * 1.5f; else gx -= side * 1.2f; } else { if (fabsf(m->x - gx) < 1) gz += side * 1.5f; else gz -= side * 1.2f; }
                dx = gx - m->x; dz = gz - m->z; d = hypotf(dx, dz) + 25;
                wx = dx / fmaxf(hypotf(dx, dz), .01f); wz = dz / fmaxf(hypotf(dx, dz), .01f);
            }
        }
        if (now < m->stun) speed = 0;
        else if (gem && !m->state) {
            m->yaw = yaw_of((V3){ wx, 0, wz });
            speed = d < 2.5f + wide_of[m->type] ? 0 : is_boss(m->type) ? 2.4f : m->type == ZOMBIE ? 2 : 3;
            if (!speed && now > m->next) { m->next = now + 3.8; m->state = 1; m->until = now + 1; attack(m, 14, me, (V3){ 0, 0, -11 }); hearts -= is_boss(m->type) ? 3 : 1; send(1); }
        }
        else if (m->state == 2) { wx = m->gx; wz = m->gz; speed = m->run; }
        else if (m->state == 1) speed = 0;
        else {
            m->yaw = yaw_of((V3){ wx, 0, wz });
            int ready = now > m->next;
            switch (m->type) {
            case ZOMBIE:                                     // slow at first. Later ones run
                speed = d < 1.4f ? 0 : fminf(1.5f + .13f * room + (m->id % 5 == 0 ? 1.6f : 0) + (m->id % 3) * .25f, 5);
                if (d < 1.8f && ready && may) { m->next = now + 1.8; m->state = 1; m->until = now + .9; attack(m, 0, me, (V3){ m->x + wx, 0, m->z + wz }); may = 0; }
                break;
            case GOBLIN:
                speed = d < 1.5f ? 0 : fminf(4.4f + .1f * room, 6.2f);
                if (d < 1.9f && ready && may) { m->next = now + 1.9; m->state = 1; m->until = now + .9; attack(m, 0, me, (V3){ m->x + wx, 0, m->z + wz }); may = 0; }
                else if (d < 3 && !may) speed = 0;
                break;
            case SKELETON:
                speed = d > 13 ? 3 : d < 6 ? -2.5f : 0;
                if (ready && d < 20 && now > next_shot_at) { next_shot_at = now + .7; m->next = now + 3.2 + rnd(0, 1); m->state = 1; m->until = now + .6; attack(m, 1, vup(me, 1.5f), face); }
                break;
            case SLIME: case SLIMELET:                       // it hops, and jumps at you
                speed = m->type == SLIME ? 2.6f : 3.6f;
                if (d < 6 && ready && may) { m->next = now + 3; m->state = 2; m->until = now + .75; m->gx = wx; m->gz = wz; m->run = fminf(d, 5) / .75f; attack(m, 6, me, (V3){ m->x + wx * fminf(d, 5), 0, m->z + wz * fminf(d, 5) }); may = 0; }
                break;
            case MAGE:
                speed = d > 15 ? 2.4f : d < 8 ? -2.2f : 0;
                if (d < 4 && now > m->blink) {               // too close: it is somewhere else
                    m->blink = now + 6;
                    float a = rnd(0, 2 * PI);
                    V3 to = { clampf(at[t].x + sinf(a) * 12, -21, 21), 0, clampf(at[t].z + cosf(a) * 12, -21, 21) };
                    attack(m, 9, me, to);
                    m->x = to.x; m->z = to.z;
                } else if (ready && d < 22 && now > next_shot_at) { next_shot_at = now + .7; m->next = now + 4 + rnd(0, 1); m->state = 1; m->until = now + 1; attack(m, 7, me, you); }
                break;
            case CHIEF:
                speed = 3.4f;
                if (!ready) break;
                if (d < 6) { m->next = now + 3.2; m->state = 1; m->until = now + 1.6; attack(m, 2, me, (V3){ m->x + wx * fminf(d, 3), 0, m->z + wz * fminf(d, 3) }); }
                else { float far = fminf(d + 4, 18); m->next = now + 4.5; m->state = 2; m->run = 14; m->until = now + far / 14; m->gx = wx; m->gz = wz; attack(m, 3, me, (V3){ m->x + wx * far, 0, m->z + wz * far }); }
                break;
            case KNIGHT:
                speed = 3.1f;
                if (!ready) break;
                if (d < 5) { m->next = now + 3; m->state = 1; m->until = now + 1.5; attack(m, 4, me, you); }
                else { m->next = now + 3.8; m->state = 1; m->until = now + .7; attack(m, 5, vup(me, 3), face); }
                break;
            case DRAGON:
                speed = 2.8f;
                if (!ready) break;
                if (d < 5.5f) { m->next = now + 2.8; m->state = 1; m->until = now + 1.5; attack(m, 12, me, you); break; }        // its tail
                switch (m->blink = (int)m->blink % 3 + 1, (int)m->blink) {
                case 1: m->next = now + 4; m->state = 1; m->until = now + 2.2; attack(m, 10, me, (V3){ m->x + wx * 17, 0, m->z + wz * 17 }); break;       // fire breath
                case 2: m->next = now + 3.8; m->state = 1; m->until = now + 1.8; attack(m, 11, me, you); break;                                         // fire falls down
                default: { float far = fminf(d, 14); m->next = now + 4; m->state = 2; m->run = far / 1.4f; m->until = now + 1.4; m->gx = wx; m->gz = wz; attack(m, 13, me, (V3){ m->x + wx * far, 0, m->z + wz * far }); }
                }
                break;
            default:                                         // the Slime King
                speed = 2.2f;
                if (!ready) break;
                { float far = fminf(d, 12); m->next = now + 3.4; m->state = 2; m->run = far / 1.1f; m->until = now + 1.1; m->gx = wx; m->gz = wz; attack(m, 8, me, (V3){ m->x + wx * far, 0, m->z + wz * far }); }
            }
        }
        speed *= hard == 0 ? .88f : hard == 2 ? 1.12f : 1;
        if (now < m->slow) speed *= .5f;
        float old_x = m->x, old_z = m->z;
        m->x += wx * speed * dt;
        m->z += wz * speed * dt;
        float own = wide_of[m->type] + .25f;
        for (int k = 0; k < on_; k++) {                      // around the pillars
            float ox = m->x - obs[k * 3], oz = m->z - obs[k * 3 + 1], od = hypotf(ox, oz), need = obs[k * 3 + 2] + own;
            if (od < need && od > .01f) { m->x += ox / od * (need - od) + oz / od * .6f * dt * speed; m->z += oz / od * (need - od) - ox / od * .6f * dt * speed; }
        }
        for (int k = 0; k < MON; k++) {                      // not through each other
            if (k == i || !mon[k].id) continue;
            float ox = m->x - mon[k].x, oz = m->z - mon[k].z, od = hypotf(ox, oz), need = own + wide_of[mon[k].type];
            if (od < need && od > .01f) { m->x += ox / od * (need - od) * .5f; m->z += oz / od * (need - od) * .5f; }
        }
        if (how == 1 && part_at(m->x, m->z) != part_at(old_x, old_z)) {        // only through a door that is open
            int fits = 0;
            for (int k = 0; k < 3; k++) fits |= arena_room() >> k & 1 && fabsf((k == 2 ? m->z : m->x) - doors[k][k == 2]) < 1.7f && fabsf((k == 2 ? m->x : m->z) - doors[k][k != 2]) < 1.5f;
            if (!fits) { m->x = old_x; m->z = old_z; }
        }
        m->x = clampf(m->x, -22.8f, 22.8f);
        m->z = clampf(m->z, -22.8f, 22.8f);
    }
    if (now > next_send) send(0);
    return 1;
}

// ---- everyone ----

/// Something in the dungeon got me. hurt: how much health. from: where it came from, for the shield.
void dungeon_hit_me(int hurt, V3 from)
{
    double now = now_s();
    if (now < my_safe || !dungeon_fight() || seen_phase) return;
    if (arms_block(from)) { my_safe = now + .5; return; }
    int most;
    dungeon_health(&most);
    my_health -= hurt;
    my_safe = now + 1.2;
    sfx_me("ko", .7f);
    buzz(0, 1, .3f);
    buzz(1, 1, .3f);
    if (my_health > 0) { tell("Hit! %d of %d health left", my_health, most); return; }
    my_health = most;
    my_safe = now + 3;
    tell("You are down! Back to the door");
    teleport(vadd(arena_place(), arena_spot(0, rand() % 10)), 1);
    if (am_host) lose_heart(my_actor); else net_msg(1, 0, "dunhurt", "");
}

void dungeon_heal(int much)
{
    int most;
    if (!dungeon_fight()) return;
    dungeon_health(&most);
    if (my_health >= most) return;
    my_health = my_health + much > most ? most : my_health + much;
    sfx_me("flagwin", .4f);
    tell("Healed! %d of %d health", my_health, most);
}

void dungeon_cleared(int n, int boss)
{
    if (!inside()) return;
    sfx_me("flagwin", .7f);
    dungeon_health(&my_health);
    if (mode()) pr_wave(mode(), n, boss, dungeon_hard(), mode() == 2 && n >= LAST_WAVE); else pr_dungeon(n, boss, dungeon_hard());
    if (mode() == 1) { cash += 100; tell("Wave %d is over! You have %s points for doors and things", n, num(cash)); }
}

/// What a monster does now: everyone sees it and can still get out of the way.
void dungeon_attack(int id, int kind, V3 from, V3 to)
{
    double now = now_s();
    V3 a = vadd(arena_place(), from), b = vadd(arena_place(), to), one = { 1, 1, 1 };
    for (int i = 0; i < MON; i++) if (view[i].id == id) { if (view[i].dead > 0) return; view[i].strike = now; view[i].kind = kind; }
    hazard_owner = id;
    if (kind == 0) hazard(H_ZONE, 0, b, b, now, now + .55, now + .72, 1.25f, 2.4f, one, M_BMARK, 2);
    else if (kind == 1) { hazard(H_SHOT, M_BBONE, a, b, now + .35, now + .35 + vdist(a, b) / 13, 0, .8f, .3f, (V3){ 1.3f, 1.3f, 1.3f }, 0, 2); sfx("throw", a, .7f, 6, 1.5f); }
    else if (kind == 2) { hazard(H_ZONE, 0, b, b, now, now + 1, now + 1.25, 4.6f, 3, one, M_BMARK, 3); sfx("growl", a, 1, 14, 1.6f); }
    else if (kind == 3) { for (int i = 1; i <= 4; i++) { V3 p = vlerp(a, b, i / 4.f); hazard(H_ZONE, 0, p, p, now, now + .3 + i * vdist(a, b) / 56, now + .5 + i * vdist(a, b) / 56, 2.4f, 4, one, M_BMARK, 2); } sfx("roar", a, 1, 14, 1.8f); }
    else if (kind == 4) { hazard(H_ZONE, 0, a, a, now, now + .95, now + 1.2, 5.2f, 4.5f, one, M_BMARK, 3); sfx("growl", a, 1, 14, .9f); }
    else if (kind == 5) {
        V3 way = vsub(b, a), side = vunit(vcross(way, (V3){ 0, 1, 0 }));
        for (int i = -2; i <= 2; i++) { V3 p = vadd(b, vmul(side, i * 2.2f)); hazard(H_SHOT, M_BBONE, a, p, now + .4 + (i + 2) * .08, now + .4 + (i + 2) * .08 + vdist(a, p) / 14, 0, .9f, .3f, (V3){ 2, 2, 2 }, 0, 2); }
        sfx("throw", a, 1, 10, .8f);
    } else if (kind == 6) { hazard(H_ZONE, 0, b, b, now, now + .75, now + .9, 1.3f, 1.8f, one, M_GMARK, 2); sfx("splat", a, .6f, 5, 1.4f); }
    else if (kind == 7) { hazard(H_ZONE, M_SPELLBLAST, b, b, now, now + 1.25, now + 1.6, 2, 3.4f, (V3){ 1.6f, 1, 1.6f }, M_SPELLMARK, 2); sfx("charge", a, .7f, 8, 1.6f); }
    else if (kind == 8) { hazard(H_ZONE, 0, b, b, now, now + 1.1, now + 1.3, 4.4f, 3, one, M_GMARK, 3); sfx("launch", a, 1, 14, .7f); }
    else if (kind == 9) for (int i = 0; i < 6; i++) { beast_bit(M_SPELLMARK, vup(i % 2 ? a : b, .3f + i * .25f), (V3){ 0, .6f, 0 }, .7f, .9f, .2f, 0); if (!i) sfx("throw", b, .8f, 8, .6f); }
    else if (kind == 10) {                                   // the dragon breathes fire: a line of flames, one after the other
        for (int i = 1; i <= 7; i++) { V3 p = vlerp(a, b, i / 7.f); hazard(H_ZONE, M_FIREBLAST, p, p, now, now + .8 + i * .07, now + 1.9, 1.7f, 3, (V3){ 1.7f, 1.5f, 1.7f }, M_BMARK, 2); }
        sfx("roar", a, 1, 18, 1.3f);
    } else if (kind == 11) {                                 // fire falls on you and around you
        for (int i = 0; i < 6; i++) { float w = i * 1.257f, f = i ? 4.6f : 0; V3 p = vadd(b, (V3){ sinf(w) * f, 0, cosf(w) * f }); hazard(H_SHOT, M_FIREBALL, vup(p, 10), p, now + .7 + i * .12, now + 1.3 + i * .12, 0, 1.9f, 0, (V3){ 3, 3, 3 }, M_BMARK, 2); }
        sfx("roar", a, 1, 18, 1.7f);
    } else if (kind == 12) { hazard(H_ZONE, 0, a, a, now, now + .9, now + 1.15, 6.4f, 2.6f, one, M_BMARK, 3); sfx("growl", a, 1, 18, .8f); }
    else if (kind == 13) { hazard(H_ZONE, M_FIREBLAST, b, b, now, now + 1.4, now + 1.7, 5, 4, (V3){ 3, 1, 3 }, M_BMARK, 3); sfx("launch", a, 1, 18, .6f); }
    else if (kind == 14) { V3 g = vadd(arena_place(), GEM_AT); sfx("break", g, .8f, 14, 1.5f); for (int i = 0; i < 6; i++) beast_bit(M_ICESHARD, vadd(g, vmul(rball(), .6f)), vup(vmul(rball(), 4), 3), 1, .6f, .02f, 1); }
    hazard_owner = 0;
}

// ---- hitting them ----

int dungeon_monster(int i, V3 *feet, float *tall, float *wide)
{
    if (i < 0 || i >= MON) return 0;
    View *v = &view[i];
    if (!v->id || v->hp <= 0 || v->dead > 0) return 0;
    *feet = world_of(v->sx, 0, v->sz);
    *tall = tall_of[v->type];
    *wide = wide_of[v->type];
    return 1;
}

/// I hit this one. It counts right away for what I see; the host hears it a moment later.
void dungeon_cut(int i, int amount, int effect)
{
    V3 p;
    float tall, wide;
    if (!dungeon_monster(i, &p, &tall, &wide) || amount < 1) return;
    View *v = &view[i];
    amount = arms_boost(amount);
    v->flash = v->told = now_s();
    if (mode() == 1) cash += v->left > 0 && amount >= v->left ? 60 : 10;
    v->left = amount >= v->left ? 0 : v->left - amount;
    if (!is_boss(v->type)) hazards_stop(v->id);
    else tell("%s hit! %d", name_of[v->type], amount);
    if (!am_host && v->left <= 0) v->dead = now_s();
    sfx("tink", vup(p, tall * .6f), .9f, 4, rnd(.9f, 1.2f));
    beast_bit(M_BSPARK, vup(p, tall * .6f), vup(rball(), 2), .5f, .25f, .02f, 1);
    int free_ = -1;
    for (int k = 0; k < MON; k++) {
        if (pending[k].id == v->id) { pending[k].amount = pending[k].amount > 100000000 - amount ? 100000000 : pending[k].amount + amount; pending[k].effect |= effect; return; }
        if (!pending[k].id && free_ < 0) free_ = k;
    }
    if (free_ >= 0) { pending[free_].id = v->id; pending[free_].amount = amount; pending[free_].effect = effect; }
}

static void flush(void)
{
    int id[MON], amount[MON], effect[MON], n = 0;
    if (now_s() < next_flush) return;
    for (int k = 0; k < MON; k++) if (pending[k].id) { id[n] = pending[k].id; amount[n] = pending[k].amount; effect[n++] = pending[k].effect; pending[k].id = 0; }
    if (!n) return;
    next_flush = now_s() + .12;
    if (am_host) { for (int k = 0; k < n; k++) damage(id[k], amount[k], effect[k]); } else net_msg(1, 0, "dunhit", "III", id, n, amount, n, effect, n);
}

/// Something wide that I threw: everything it touches is hit once in a while.
// ---- the pots: twelve in every room of the dungeon, in other places each time. Anything of yours smashes them; in one of four is a heart ----
#define POTS 12
static uint32_t pot_go[POTS];
static int pots_room = -1, pots_left;                        // pots_left: one bit for each pot that still stands
static V3 pot_at(int n, int i, float *size)
{
    static const float spots[22][2] = { { -21.5f, -21.5f }, { 21.5f, -21.5f }, { -21.5f, 21.5f }, { 21.5f, 21.5f }, { -20, -22.3f }, { 20, -22.3f }, { -22.3f, -19.6f }, { 22.3f, -19.6f }, { -22.3f, -15.5f }, { 22.3f, -15.5f },
        { -22.3f, 0 }, { 22.3f, 0 }, { -22.3f, 13 }, { 22.3f, 13 }, { -6, -22.3f }, { 6, -22.3f }, { -15, -22.3f }, { 15, -22.3f }, { -18, 22.3f }, { 18, 22.3f }, { -6, 22.3f }, { 6, 22.3f } };
    uint32_t r = (uint32_t)n * 2654435761u + 977;
    int k = (int)((r >> 7) % 22 + (uint32_t)i * 7) % 22;
    *size = 1 + (float)((r >> (i % 9 + 3)) % 5) * .14f;
    return world_of(spots[k][0], 0, spots[k][1]);
}
static void pots_gone(void) { for (int i = 0; i < POTS; i++) drop(&pot_go[i]); pots_room = -1; pots_left = 0; }
static void pot_break(int i, int mine)
{
    float size;
    V3 p = pot_at(pots_room, i, &size);
    if (!(pots_left >> i & 1)) return;
    pots_left &= ~(1 << i);
    drop(&pot_go[i]);
    sfx("potbreak", p, 1, 5, rnd(.85f, 1.2f));
    for (int k = 0; k < 7; k++) beast_bit(M_POTSHARD, vup(p, .4f * size), vup(vmul(rball(), 3.5f), 2.5f), 1.3f, .32f * size, .02f, 1);
    beast_bit(M_BDUST, vup(p, .3f), (V3){ 0, .6f, 0 }, .7f, .5f, 1.2f, 0);
    if (!mine) return;
    net_msg(1, 0, "dunpot", "ii", pots_room, i);
    if ((pots_room * 31 + i * 17) % 4 == 0) { int most, h = dungeon_health(&most); if (h < most) { dungeon_heal(1); tell("There was a heart in the pot!"); } else tell("There was a heart in the pot, but your health is full"); }
}
static void pots_tick(void)
{
    int want = !mode() && arena_kind() == A_DUNGEON && seen_phase != 2 && seen_phase != 3 && seen_room > 0 ? seen_room : -1;
    if (want != pots_room) { pots_gone(); pots_room = want; pots_left = want > 0 ? (1 << POTS) - 1 : 0; }
    if (pots_room <= 0 || !models_ready()) return;
    for (int i = 0; i < POTS; i++) {
        if (!(pots_left >> i & 1) || il2_alive(il2_held(pot_go[i]))) continue;
        float size;
        V3 p = pot_at(pots_room, i, &size);
        void *go = simple_thing(M_POT), *tr = go_transform(go);
        if (!tr) continue;
        il2_drop(pot_go[i]);
        pot_go[i] = il2_hold(go);
        game_place(tr, p, qturn(0, (float)(i * 67 % 360), 0));
        game_scale(tr, (V3){ 1.3f * size, 1.3f * size, 1.3f * size });
    }
}
void dungeon_pots_hit(V3 a, V3 b, float reach)
{
    if (pots_room <= 0 || !pots_left) return;
    for (int i = 0; i < POTS; i++) {
        float size;
        if (!(pots_left >> i & 1)) continue;
        V3 c = vup(pot_at(pots_room, i, &size), .45f * size), ab = vsub(b, a);
        float l2 = vdot(ab, ab), k = l2 > 1e-6f ? clamp01(vdot(vsub(c, a), ab) / l2) : 0;
        if (vdist(c, vadd(a, vmul(ab, k))) < reach + .45f * size) pot_break(i, 1);
    }
}

void dungeon_thrown(V3 at, float reach, int amount, int effect)
{
    static double last[MON];
    static int whom[MON];
    if (!A_FIGHTS(arena_kind())) return;
    dungeon_pots_hit(at, at, reach);
    for (int i = 0; i < MON; i++) {
        V3 p;
        float tall, wide;
        if (!dungeon_monster(i, &p, &tall, &wide) || (whom[i] == view[i].id && now_s() < last[i])) continue;
        p.y += clampf(at.y - p.y, 0, tall);
        if (vdist(at, p) > reach + wide) continue;
        whom[i] = view[i].id;
        last[i] = now_s() + .45;
        dungeon_cut(i, amount, effect);
    }
}

int dungeon_touches(V3 p)
{
    for (int i = 0; i < MON; i++) {
        V3 f;
        float tall, wide;
        if (!dungeon_monster(i, &f, &tall, &wide)) continue;
        f.y += clampf(p.y - f.y, 0, tall);
        if (vdist(p, f) < wide + .25f) return 1;
    }
    return 0;
}

static void *part_of(View *v, char g) { const char *p = strchr(limbs, g); return go_transform(il2_held(v->part[p - limbs])); }

void dungeon_tick(float dt)
{
    double now = now_s();
    if (!am_host && on) { on = 0; memset(mon, 0, sizeof mon); }
    if (!A_FIGHTS(arena_kind()) || (!am_host && now - heard > 8)) { for (int i = 0; i < MON; i++) if (view[i].id) gone(&view[i]); if (!A_FIGHTS(arena_kind())) { seen_phase = 2; my_health = 0; arms_clear(); return; } }
    if (my_health <= 0) dungeon_health(&my_health);
    pots_tick();
    flush();
    if (!mode()) rooms_tick(dt, seen_phase, dungeon_hard());
    int pace = arms_class() == C_HEALER ? 25 : skill(S_LIFE) >= 4 ? 40 : 0;
    if (pace && dungeon_fight()) { int most; if (dungeon_health(&most) >= most || now < next_regen - 41) next_regen = now + pace; else if (now > next_regen) { next_regen = now + pace; dungeon_heal(1); } }
    for (int i = 0; i < MON; i++) {
        View *v = &view[i];
        if (!v->id) continue;
        V3 p = world_of(v->sx, 0, v->sz);
        if (v->dead > 0 && v->hp > 0) {                      // I saw it die, but the host still has it: back it comes
            if (now - v->dead > 1.2) { v->dead = 0; v->left = (int)v->hp; } else { void *go = il2_held(v->go); if (il2_alive(go) && now - v->dead < .1) { go_show(go, 0); for (int k = 0; k < 4; k++) beast_bit(v->type == SKELETON ? M_BBONE : M_BGOO, vup(p, tall_of[v->type] * .5f), vup(vmul(rball(), 5), 3), 1.2f, .5f, .02f, 1); v->dead = now - .1; } continue; }
            if (il2_alive(il2_held(v->go))) go_show(il2_held(v->go), 1);
        }
        if (v->hp <= 0 || now - v->seen > 3) {               // it falls apart
            int big = is_boss(v->type), bones = v->type == SKELETON || v->type == KNIGHT;
            if (v->hp <= 0 && v->dead <= 0) for (int k = 0; k < (big ? 10 : 4); k++) beast_bit(bones ? M_BBONE : M_BGOO, vup(p, tall_of[v->type] * .5f), vup(vmul(rball(), 5), 3), 1.2f, big ? 1.2f : .5f, .02f, 1);
            if (v->hp <= 0) sfx("break", p, .8f, 6, big ? .8f : 1.6f);
            gone(v);
            continue;
        }
        void *go = il2_held(v->go);
        if (!il2_alive(go)) {
            int model = model_of[v->type];
            void *mat = paint_of(model);
            go = mat ? thing("DoggoLeveling_Monster", 0, p, 0, 0) : 0;
            if (!go) continue;
            il2_drop(v->go);
            v->go = il2_hold(go);
            for (int k = 0; k < 7; k++) { if (k == 6 && v->type != DRAGON) break; void *o = thing("part", go_transform(go), pivot_of(model, limbs[k]), mesh_of(model, limbs[k]), mat); il2_drop(v->part[k]); v->part[k] = o ? il2_hold(o) : 0; }
        }
        int stunned = v->flags & STUNNED, slimy = v->type == SLIME || v->type == SLIMELET || v->type == KING;
        float before_x = v->sx, before_z = v->sz, k = 1 - expf(-12 * dt), clock = (float)fmod(now, 1000);
        v->sx += (v->x - v->sx) * k;
        v->sz += (v->z - v->sz) * k;
        v->syaw += angle_to(v->syaw, v->yaw) * k;
        float speed = hypotf(v->sx - before_x, v->sz - before_z) / fmaxf(dt, .001f), swing = sinf(clock * (is_boss(v->type) ? 7 : 12)) * clamp01(speed / 2) * 38;
        float since = (float)(now - v->strike), arm = v->type == ZOMBIE ? (since < .6f ? -50 * sinf(since / .6f * PI) : 0) : since < .5f ? -130 * smooth(since / .4f) : since < .8f ? -130 + 170 * smooth((since - .5f) / .12f) : 0, size = size_of[v->type], up = fabsf(swing) * .002f;
        V3 scale = { size, size, size };
        if (slimy) {                                         // it hops and wobbles
            float jump = v->kind == 6 ? .75f : 1.1f, hop = since < jump && (v->kind == 6 || v->kind == 8) ? sinf(since / jump * PI) : 0, wob = sinf(clock * 6 + v->id) * .06f;
            up = hop * (v->type == KING ? 4 : 1.3f) + fabsf(sinf(clock * 5 + v->id)) * .12f * clamp01(speed);
            scale = (V3){ size * (1 + wob - hop * .12f), size * (1 - wob + hop * .2f), size * (1 + wob - hop * .12f) };
        }
        if (v->type == DRAGON && v->kind == 13 && since < 1.4f) up = sinf(since / 1.4f * PI) * 3.5f;        // it flies
        if (now - v->flash < .12) scale = vmul(scale, 1.12f);       // it was hit
        p = world_of(v->sx, up, v->sz);
        game_scale(go_transform(go), scale);
        game_place(go_transform(go), p, stunned ? qturn(8 * sinf(clock * 9), v->syaw, 8 * cosf(clock * 9)) : qturn(since < .8f && !slimy ? -6 : 0, v->syaw, 0));
        void *tr;
        if ((tr = part_of(v, '1'))) tr_turn(tr, qturn(swing, 0, 0));
        if ((tr = part_of(v, '2'))) tr_turn(tr, qturn(-swing, 0, 0));
        if (v->type == DRAGON) {                             // its wings beat, its tail sweeps, and its neck goes back before the fire
            int flies = v->kind == 13 && since < 1.4f, breath = (v->kind == 10 || v->kind == 11) && since < 2;
            float beat = flies ? 42 * sinf(clock * 16) : 9 * sinf(clock * 2.2f) + 6, neck = breath ? since < .7f ? -28 * smooth(since / .7f) : -28 + 46 * smooth((since - .7f) / .2f) : 4 * sinf(clock * 1.7f);
            if ((tr = part_of(v, 'l'))) tr_turn(tr, qturn(0, 0, -beat));
            if ((tr = part_of(v, 'r'))) tr_turn(tr, qturn(0, 0, beat));
            if ((tr = part_of(v, 'h'))) tr_turn(tr, qturn(neck, breath ? 0 : 10 * sinf(clock * .9f), 0));
            if ((tr = part_of(v, 't'))) tr_turn(tr, qturn(0, v->kind == 12 && since < 1.2f ? 360 * smooth((since - .7f) / .45f) : 16 * sinf(clock * 1.4f), 0));
            if (breath && since > .7f && rand() % 3 == 0) beast_bit(M_FIREBALL, vadd(vup(p, 4.6f), vmul(qrot(qturn(0, v->syaw, 0), (V3){ 0, 0, 1 }), 4)), vadd(vmul(qrot(qturn(0, v->syaw, 0), (V3){ 0, -.35f, 1 }), 13), rball()), .7f, 1, 2, 0);
            if (v->hp < v->max / 2 && rand() % 14 == 0) beast_bit(M_BSPARK, vadd(vup(p, 3), vmul(rball(), 2)), (V3){ 0, 2, 0 }, .9f, .3f, .02f, 0);
        } else if ((tr = part_of(v, 'l'))) tr_turn(tr, qturn(v->type == ZOMBIE ? arm + 6 * sinf(clock * 3 + v->id) : swing * .8f, 0, 0));
        if (v->type != DRAGON && (tr = part_of(v, 'r'))) tr_turn(tr, qturn(v->type == ZOMBIE ? arm - 6 * sinf(clock * 3 + v->id) : since < .8f ? arm : -swing * .8f, 0, 0));
        if (stunned && rand() % 12 == 0) beast_bit(M_BSPARK, vup(p, tall_of[v->type] + .2f), rball(), .5f, .2f, .02f, 0);
        if (v->flags & BURNING && rand() % 5 == 0) beast_bit(M_BURST, vup(p, rnd(.1f, tall_of[v->type])), (V3){ 0, 1.6f, 0 }, .45f, .3f * wide_of[v->type] + .1f, -.1f, 0);
        if (v->flags & POISONED && rand() % 9 == 0) beast_bit(M_BGOO, vup(p, rnd(.1f, tall_of[v->type])), (V3){ 0, .8f, 0 }, .6f, .14f, .02f, 0);
        if (v->flags & SLOWED && rand() % 10 == 0) beast_bit(M_BFLUFF, vup(p, rnd(0, tall_of[v->type])), (V3){ 0, -.5f, 0 }, .6f, .2f, .02f, 0);
    }
    arms_tick(dt);
}

int dungeon_message(int from, int host, void **d, int n)
{
    if (arms_message(from, d, n)) return 1;
    if (il2_text_is(d[0], "dun")) {
        if (!host || am_host || n < 6 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Int32") || !il2_is(d[3], "Int32") || !il2_is(d[4], "Int32") || !il2_is(d[5], "Single[]")) return 1;
        int c = il2_count(d[5]), was = seen_room, before = seen_phase, p = UNBOX(d[4], int32_t);
        if (c % EACH || c > MON * EACH) return 1;
        seen_room = UNBOX(d[1], int32_t); seen_hearts = UNBOX(d[2], int32_t); seen_left = UNBOX(d[3], int32_t); if (p < 0 || p > 29) return 1;
        seen_phase = p % 10; seen_hard = p / 10;
        heard = now_s();
        take((const float *)il2_items(d[5]), c);
        if (seen_room == 1 && before == 2 && was != 1) { my_health = 0; cash = 0; arms_new_game(); }    // a new game: full health
        if (!mode() && ((seen_room != was && was) || (seen_phase == 3 && before != 3)) && dungeon_fight()) arena_send_to(arena_spot(0, my_actor % 10));    // a new room: back to the door
        return 1;
    }
    if (il2_text_is(d[0], "dunpot")) {
        if (n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && UNBOX(d[1], int32_t) == pots_room && UNBOX(d[2], int32_t) >= 0 && UNBOX(d[2], int32_t) < POTS && from != my_actor) pot_break(UNBOX(d[2], int32_t), 0);
        return 1;
    }
    if (il2_text_is(d[0], "dunatk")) {
        if (host && !am_host && n > 4 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && il2_is(d[3], "Vector3") && il2_is(d[4], "Vector3") && vlen(UNBOX(d[3], V3)) < 60 && vlen(UNBOX(d[4], V3)) < 60 && A_FIGHTS(arena_kind()) && UNBOX(d[1], int32_t) > 0)
            dungeon_attack(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), UNBOX(d[3], V3), UNBOX(d[4], V3));
        return 1;
    }
    if (il2_text_is(d[0], "dunstop")) { if (host && !am_host && n > 1 && il2_is(d[1], "Int32") && UNBOX(d[1], int32_t) > 0) hazards_stop(UNBOX(d[1], int32_t)); return 1; }
    if (il2_text_is(d[0], "dunhit")) {
        if (!am_host || n < 4 || !il2_is(d[1], "Int32[]") || !il2_is(d[2], "Int32[]") || !il2_is(d[3], "Int32[]") || !net_allowed(from, NET_HIT, .05)) return 1;
        int c = il2_count(d[1]);
        if (c > MON || il2_count(d[2]) != c || il2_count(d[3]) != c) return 1;
        for (int i = 0; i < c; i++) damage(((int *)il2_items(d[1]))[i], ((int *)il2_items(d[2]))[i], ((int *)il2_items(d[3]))[i]);
        return 1;
    }
    if (il2_text_is(d[0], "dunhurt")) { if (am_host && net_allowed(from, NET_KO, 2)) lose_heart(from); return 1; }
    if (il2_text_is(d[0], "dunclear")) { if (host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Boolean") && UNBOX(d[1], int32_t) >= 1 && UNBOX(d[1], int32_t) <= (mode() ? 999 : LAST_ROOM) && net_allowed(from, NET_WIN, 5)) dungeon_cleared(UNBOX(d[1], int32_t), UNBOX(d[2], unsigned char) != 0); return 1; }
    if (il2_text_is(d[0], "dundoor") || il2_text_is(d[0], "zdoor")) { if (am_host && on && mode() == 1 && n > 1 && il2_is(d[1], "Int32")) zombie_door(UNBOX(d[1], int32_t), from); return 1; }
    if (il2_text_is(d[0], "dunchest")) { if (host && !am_host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Vector3") && vlen(UNBOX(d[2], V3)) < 40 && net_allowed(from, NET_CHEST, 4)) rooms_chest(UNBOX(d[1], int32_t), UNBOX(d[2], V3)); return 1; }
    if (il2_text_is(d[0], "dunbuy")) { if (am_host && n > 1 && il2_is(d[1], "Int32") && net_allowed(from, NET_GO, .5)) hears(from, UNBOX(d[1], int32_t)); return 1; }
    if (il2_text_is(d[0], "dunover")) { if (host) seen_phase = 2, seen_room = 0; return 1; }
    return 0;
}
