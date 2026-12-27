// The dungeon: a game for everyone together. Each round is a new room full of monsters, and every third room has a mini boss:
// the Goblin Chief, the Bone Knight or the Slime King. You fight on foot, with your blades or with weapons bought for the dungeon (arms.c).
// Everyone has health; when it is gone you go back to the door and the team loses a heart. A dead monster's attack is gone with it, and a cut
// interrupts a small monster. The host moves the monsters and counts; everyone's own game says whether they were hit.
// The same messages as Dungeon.cs of the PC mod.
#include "dungeon.h"
#include "arena.h"
#include "arms.h"
#include "beasts.h"
#include "frost.h"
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

enum { GOBLIN, SKELETON, CHIEF, KNIGHT, SLIME, MAGE, KING, SLIMELET, TYPES };
enum { SLOWED = 1, STUNNED = 2 };
#define EACH 8                                               // numbers for each monster in the message: id, type, x, z, yaw, health, most health, slowed or stunned
static const int model_of[TYPES] = { M_GOBLIN, M_SKELETON, M_CHIEF, M_KNIGHT, M_SLIME, M_MAGE, M_SLIME, M_SLIME };
static const float size_of[TYPES] = { 1, 1, 2.8f, 2.4f, 1.3f, 1, 4.2f, .7f }, tall_of[TYPES] = { 1.15f, 1.8f, 3.2f, 4.3f, 1, 2, 3.2f, .6f }, wide_of[TYPES] = { .45f, .5f, 1.2f, 1.2f, .6f, .5f, 2, .35f };
static const int health_of[TYPES] = { 260, 380, 4500, 5500, 340, 420, 5000, 120 };
static const char *const name_of[TYPES] = { "goblin", "skeleton", "Goblin Chief", "Bone Knight", "slime", "mage", "Slime King", "small slime" };
static const float gates[5][2] = { { -12, 22 }, { 0, 22 }, { 12, 22 }, { -22, 6 }, { 22, 6 } };

// What the host knows.
typedef struct { int id, type, hp, max, state, quarters; float x, z, yaw, gx, gz, run; double next, until, slow, stun, struck, blink; } Mon;       // state: 0 walks, 1 stands and strikes, 2 charges or jumps
static Mon mon[MON];
static int on, room, hearts, most_hearts, to_spawn, phase, next_id = 1, crowd = 1;
static double next_spawn, next_send, next_full, next_room, heard, next_shot_at;
// What everyone sees.
typedef struct { int id, type, kind, flags, left, max; float x, z, yaw, sx, sz, syaw, hp; double seen, strike, dead, flash, told; uint32_t go, part[6]; } View;
static View view[MON];
static int seen_room, seen_hearts, seen_left, seen_phase = 2, my_health;
static double my_safe, next_flush;
static struct { int id, amount, effect; } pending[MON];
static const char limbs[] = "bhlr12";

int dungeon_on(void) { return on; }
int dungeon_room(void) { return on ? room : seen_room; }
int dungeon_fight(void) { return arena_kind() == A_DUNGEON && inside(); }
int dungeon_health(int *most) { if (most) *most = 3 + arms_armour(); return my_health; }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 world_of(float x, float y, float z) { return vadd(arena_place(), (V3){ x, y, z }); }
static int is_boss_room(int n) { return n % 3 == 0; }
static int is_boss(int type) { return type == CHIEF || type == KNIGHT || type == KING; }
static int boss_of(int n) { static const int who[3] = { CHIEF, KNIGHT, KING }; return who[(n / 3 - 1) % 3]; }

const char *dungeon_status(void)
{
    static char s[170];
    if (seen_phase == 2 && !on) return "The dungeon is closed. Start it on the Games page: pick Dungeon.";
    int most, h = dungeon_health(&most);
    snprintf(s, sizeof s, "Room %d%s. %d monster%s left. The team has %d heart%s. Your health: %d of %d", dungeon_room(), is_boss_room(dungeon_room()) ? " (mini boss)" : "", seen_left, seen_left == 1 ? "" : "s", seen_hearts, seen_hearts == 1 ? "" : "s", h, most);
    return s;
}

static void gone(View *v) { hazards_stop(v->id); for (int i = 0; i < 6; i++) { il2_drop(v->part[i]); v->part[i] = 0; } drop(&v->go); v->id = 0; }
void dungeon_clear(void) { for (int i = 0; i < MON; i++) if (view[i].id) gone(&view[i]); memset(pending, 0, sizeof pending); seen_phase = 2; arms_clear(); }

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
        f[n++] = m->id; f[n++] = m->type; f[n++] = m->x; f[n++] = m->z; f[n++] = m->yaw; f[n++] = m->hp; f[n++] = m->max; f[n++] = (now < m->slow ? SLOWED : 0) | (now < m->stun ? STUNNED : 0);
    }
    next_send = now + .15;
    if (now > next_full) { next_full = now + 2; sure = 1; }
    seen_room = room; seen_hearts = hearts; seen_left = left; seen_phase = phase;
    heard = now;
    net_msg(sure, 0, "dun", "iiiiF", room, hearts, left, phase, f, n);
    take(f, n);
}

static Mon *spawn(int type, float x, float z)
{
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (m->id) continue;
        float tier = is_boss(type) ? (1 + .6f * (crowd - 1)) * (1 + .08f * (room - 3)) : 1 + .08f * (room - 1);
        memset(m, 0, sizeof *m);
        m->id = next_id++;
        m->type = type;
        m->max = m->hp = (int)(health_of[type] * fminf(tier, is_boss(type) ? 8 : 2.6f));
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
    room_put("dgRoom", net_int(room), 0, 0);
    int boss = is_boss_room(n);
    to_spawn = boss ? 1 + crowd + n / 6 : 4 + n + 2 * (crowd - 1);
    if (to_spawn > 22) to_spawn = 22;
    next_spawn = now_s() + 4;
    if (boss) spawn(boss_of(n), 0, 14);
    char s[120];
    if (boss) snprintf(s, sizeof s, "Room %d: the %s is waiting for you!", n, name_of[boss_of(n)]); else snprintf(s, sizeof s, "Room %d. They are coming!", n);
    frost_announce(s);
    send(1);
}

void dungeon_begin(int players)
{
    on = 1;
    crowd = players < 1 ? 1 : players;
    hearts = 2 + crowd > 8 ? 8 : 2 + crowd;
    most_hearts = hearts + 2;
    next_id = 1;
    my_health = 0;
    start_room(1);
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
    if (!on || phase) return;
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
            Mon was = *m;
            m->id = 0;
            if (boss) { char s[80]; snprintf(s, sizeof s, "The %s is beaten!", name_of[was.type]); frost_announce(s); }
            if (was.type == SLIME) for (int k = -1; k <= 1; k += 2) { Mon *s = spawn(SLIMELET, was.x + k * .8f, was.z); if (s) s->next = now + .8; }
            send(1);
            return;
        }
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
                if (m->type == KING) for (int k = -1; k <= 1; k += 2) spawn(SLIMELET, m->x + k * 2.6f, m->z);
            }
        } else {                                             // a hit breaks off what a small one is doing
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

/// Every frame. 0 = the dungeon is over.
int dungeon_tick_host(float dt)
{
    double now = now_s();
    if (!on) return 0;
    if (arena_kind() != A_DUNGEON) return 0;
    if (hearts <= 0) { char s[100]; snprintf(s, sizeof s, "The dungeon won. You got to room %d", room); frost_announce(s); net_msg(1, 0, "dunover", "i", room); return 0; }
    // who is in the room
    V3 at[24];
    int n = 0;
    for (int i = 0; i < people_n && n < 24; i++) if (people[i].seen && in_arena(people[i].head) && (people[i].mine || people[i].has_mod)) at[n++] = vsub(people[i].head, arena_place());
    if (!n) return 1;                                        // nobody is in yet
    int alive = 0, busy = 0;
    for (int i = 0; i < MON; i++) if (mon[i].id) { alive++; busy += !is_boss(mon[i].type) && mon[i].state && now - mon[i].struck < 1; }
    if (phase == 1) { if (now > next_room) start_room(room + 1); return 1; }
    int most = 4 + crowd;
    if (is_boss_room(room)) most = 3 + crowd;
    if (most > 10) most = 10;
    if (to_spawn > 0 && now > next_spawn && alive < most) {
        const float *g = gates[rand() % 5];
        float r = rnd(0, 1);
        next_spawn = now + 1.1;
        to_spawn--;
        spawn(room >= 4 && r < .14f ? MAGE : room >= 2 && r < .34f ? SLIME : room >= 2 && r < .6f ? SKELETON : GOBLIN, g[0] + rnd(-1, 1), g[1] + rnd(-.5f, .5f));
    }
    if (!to_spawn && !alive) {
        int boss = is_boss_room(room);
        phase = 1;
        next_room = now + 7;
        if (boss && hearts < most_hearts) hearts++;
        char s[120];
        snprintf(s, sizeof s, boss ? "Room %d cleared! A heart back. The next door opens..." : "Room %d cleared! The next door opens...", room);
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
        float dx = at[t].x - m->x, dz = at[t].z - m->z, d = hypotf(dx, dz), speed = 0, wx = 0, wz = 0;
        if (d > .01f) { wx = dx / d; wz = dz / d; }
        V3 me = { m->x, 0, m->z }, you = { at[t].x, 0, at[t].z }, face = { at[t].x, at[t].y - .3f, at[t].z };
        if (m->state && now > m->until) m->state = 0;
        if (now < m->stun) speed = 0;
        else if (m->state == 2) { wx = m->gx; wz = m->gz; speed = m->run; }
        else if (m->state == 1) speed = 0;
        else {
            m->yaw = yaw_of((V3){ wx, 0, wz });
            int ready = now > m->next;
            switch (m->type) {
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
            default:                                         // the Slime King
                speed = 2.2f;
                if (!ready) break;
                { float far = fminf(d, 12); m->next = now + 3.4; m->state = 2; m->run = far / 1.1f; m->until = now + 1.1; m->gx = wx; m->gz = wz; attack(m, 8, me, (V3){ m->x + wx * far, 0, m->z + wz * far }); }
            }
        }
        if (now < m->slow) speed *= .5f;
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
    pr_dungeon(n, boss);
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
    v->flash = v->told = now_s();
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
void dungeon_thrown(V3 at, float reach, int amount, int effect)
{
    static double last[MON];
    static int whom[MON];
    if (arena_kind() != A_DUNGEON) return;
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
    if (arena_kind() != A_DUNGEON || (!am_host && now - heard > 8)) { for (int i = 0; i < MON; i++) if (view[i].id) gone(&view[i]); if (arena_kind() != A_DUNGEON) { seen_phase = 2; my_health = 0; arms_clear(); return; } }
    if (my_health <= 0) dungeon_health(&my_health);
    flush();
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
            for (int k = 0; k < 6; k++) { void *o = thing("part", go_transform(go), pivot_of(model, limbs[k]), mesh_of(model, limbs[k]), mat); il2_drop(v->part[k]); v->part[k] = o ? il2_hold(o) : 0; }
        }
        int stunned = v->flags & STUNNED, slimy = v->type == SLIME || v->type == SLIMELET || v->type == KING;
        float before_x = v->sx, before_z = v->sz, k = 1 - expf(-12 * dt), clock = (float)fmod(now, 1000);
        v->sx += (v->x - v->sx) * k;
        v->sz += (v->z - v->sz) * k;
        v->syaw += angle_to(v->syaw, v->yaw) * k;
        float speed = hypotf(v->sx - before_x, v->sz - before_z) / fmaxf(dt, .001f), swing = sinf(clock * (is_boss(v->type) ? 7 : 12)) * clamp01(speed / 2) * 38;
        float since = (float)(now - v->strike), arm = since < .5f ? -130 * smooth(since / .4f) : since < .8f ? -130 + 170 * smooth((since - .5f) / .12f) : 0, size = size_of[v->type], up = fabsf(swing) * .002f;
        V3 scale = { size, size, size };
        if (slimy) {                                         // it hops and wobbles
            float jump = v->kind == 6 ? .75f : 1.1f, hop = since < jump && (v->kind == 6 || v->kind == 8) ? sinf(since / jump * PI) : 0, wob = sinf(clock * 6 + v->id) * .06f;
            up = hop * (v->type == KING ? 4 : 1.3f) + fabsf(sinf(clock * 5 + v->id)) * .12f * clamp01(speed);
            scale = (V3){ size * (1 + wob - hop * .12f), size * (1 - wob + hop * .2f), size * (1 + wob - hop * .12f) };
        }
        if (now - v->flash < .12) scale = vmul(scale, 1.12f);       // it was hit
        p = world_of(v->sx, up, v->sz);
        game_scale(go_transform(go), scale);
        game_place(go_transform(go), p, stunned ? qturn(8 * sinf(clock * 9), v->syaw, 8 * cosf(clock * 9)) : qturn(since < .8f && !slimy ? -6 : 0, v->syaw, 0));
        void *tr;
        if ((tr = part_of(v, '1'))) tr_turn(tr, qturn(swing, 0, 0));
        if ((tr = part_of(v, '2'))) tr_turn(tr, qturn(-swing, 0, 0));
        if ((tr = part_of(v, 'l'))) tr_turn(tr, qturn(swing * .8f, 0, 0));
        if ((tr = part_of(v, 'r'))) tr_turn(tr, qturn(since < .8f ? arm : -swing * .8f, 0, 0));
        if (stunned && rand() % 12 == 0) beast_bit(M_BSPARK, vup(p, tall_of[v->type] + .2f), rball(), .5f, .2f, .02f, 0);
        if (v->flags & SLOWED && rand() % 10 == 0) beast_bit(M_BFLUFF, vup(p, rnd(0, tall_of[v->type])), (V3){ 0, -.5f, 0 }, .6f, .2f, .02f, 0);
    }
    arms_tick(dt);
}

int dungeon_message(int from, int host, void **d, int n)
{
    if (arms_message(from, d, n)) return 1;
    if (il2_text_is(d[0], "dun")) {
        if (!host || am_host || n < 6 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Int32") || !il2_is(d[3], "Int32") || !il2_is(d[4], "Int32") || !il2_is(d[5], "Single[]")) return 1;
        int c = il2_count(d[5]), was = seen_room, before = seen_phase;
        if (c % EACH || c > MON * EACH) return 1;
        seen_room = UNBOX(d[1], int32_t); seen_hearts = UNBOX(d[2], int32_t); seen_left = UNBOX(d[3], int32_t); seen_phase = UNBOX(d[4], int32_t);
        heard = now_s();
        take((const float *)il2_items(d[5]), c);
        if (seen_room == 1 && before == 2) my_health = 0;    // a new game: full health
        if (seen_room != was && was && dungeon_fight()) arena_send_to(arena_spot(0, my_actor % 10));    // a new room: back to the door
        return 1;
    }
    if (il2_text_is(d[0], "dunatk")) {
        if (host && !am_host && n > 4 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && il2_is(d[3], "Vector3") && il2_is(d[4], "Vector3") && vlen(UNBOX(d[3], V3)) < 60 && vlen(UNBOX(d[4], V3)) < 60 && arena_kind() == A_DUNGEON && UNBOX(d[1], int32_t) > 0)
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
    if (il2_text_is(d[0], "dunclear")) { if (host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Boolean") && net_allowed(from, NET_WIN, 5)) dungeon_cleared(UNBOX(d[1], int32_t), UNBOX(d[2], unsigned char) != 0); return 1; }
    if (il2_text_is(d[0], "dunover")) { if (host) seen_phase = 2; return 1; }
    return 0;
}
