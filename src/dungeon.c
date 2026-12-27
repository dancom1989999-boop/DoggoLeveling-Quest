// The dungeon: a game for everyone together. Each round is a new room full of goblins and skeletons, and every third room has a mini boss:
// the Goblin Chief or the Bone Knight. You fight on foot with your blades. A hit sends you back to the door and costs the team a heart.
// The host moves the monsters and counts; everyone's own game says whether they were hit. The same messages as Dungeon.cs of the PC mod.
#include "dungeon.h"
#include "arena.h"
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

#define MON 16
enum { GOBLIN, SKELETON, CHIEF, KNIGHT };
static const int model_of[] = { M_GOBLIN, M_SKELETON, M_CHIEF, M_KNIGHT };
static const float size_of[] = { 1, 1, 2.8f, 2.4f }, tall_of[] = { 1.15f, 1.8f, 3.2f, 4.3f }, wide_of[] = { .45f, .5f, 1.2f, 1.2f };
static const char *const name_of[] = { "goblin", "skeleton", "Goblin Chief", "Bone Knight" };
static const float gates[5][2] = { { -12, 22 }, { 0, 22 }, { 12, 22 }, { -22, 6 }, { 22, 6 } };

// What the host knows.
typedef struct { int id, type, hp, max, state; float x, z, yaw, gx, gz; double next, until; } Mon;       // state: 0 walks, 1 stands and strikes, 2 charges
static Mon mon[MON];
static int on, room, hearts, to_spawn, phase, next_id = 1, crowd = 1;
static double next_spawn, next_send, next_full, next_room, heard;
// What everyone sees.
typedef struct { int id, type; float x, z, yaw, sx, sz, syaw, hp; double seen, strike; uint32_t go, part[6]; } View;
static View view[MON];
static int seen_room, seen_hearts, seen_left, seen_phase = 2;
static double my_safe, next_cut[2];
static const char limbs[] = "bhlr12";

int dungeon_on(void) { return on; }
int dungeon_room(void) { return on ? room : seen_room; }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static V3 world_of(float x, float y, float z) { return vadd(arena_place(), (V3){ x, y, z }); }
static int is_boss_room(int n) { return n % 3 == 0; }

const char *dungeon_status(void)
{
    static char s[140];
    if (seen_phase == 2 && !on) return "The dungeon is closed. Start it on the Games page: pick Dungeon.";
    snprintf(s, sizeof s, "Room %d%s. %d monster%s left. %d heart%s", dungeon_room(), is_boss_room(dungeon_room()) ? " (mini boss)" : "", seen_left, seen_left == 1 ? "" : "s", seen_hearts, seen_hearts == 1 ? "" : "s");
    return s;
}

static void gone(View *v) { for (int i = 0; i < 6; i++) { il2_drop(v->part[i]); v->part[i] = 0; } drop(&v->go); v->id = 0; }
void dungeon_clear(void) { for (int i = 0; i < MON; i++) gone(&view[i]); seen_phase = 2; }

// ---- the host ----

static void send(int sure)
{
    float f[MON * 6];
    int n = 0, left = to_spawn;
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (!m->id) continue;
        left++;
        f[n++] = m->id; f[n++] = m->type; f[n++] = m->x; f[n++] = m->z; f[n++] = m->yaw; f[n++] = m->hp / (float)m->max;
    }
    next_send = now_s() + .2;
    if (now_s() > next_full) { next_full = now_s() + 2; sure = 1; }
    seen_room = room; seen_hearts = hearts; seen_left = left; seen_phase = phase;
    heard = now_s();
    net_msg(sure, 0, "dun", "iiiiF", room, hearts, left, phase, f, n);
    // my own view of them
    for (int i = 0; i < MON; i++) view[i].hp = view[i].id ? -1 : 0;
    for (int k = 0; k < n; k += 6) {
        View *v = 0;
        for (int i = 0; i < MON; i++) if (view[i].id == (int)f[k]) v = &view[i];
        for (int i = 0; i < MON && !v; i++) if (!view[i].id) { v = &view[i]; memset(v, 0, sizeof *v); v->id = (int)f[k]; v->sx = f[k + 2]; v->sz = f[k + 3]; v->syaw = f[k + 4]; }
        if (!v) continue;
        v->type = (int)f[k + 1]; v->x = f[k + 2]; v->z = f[k + 3]; v->yaw = f[k + 4]; v->hp = f[k + 5]; v->seen = now_s();
    }
}

static void spawn(int type, float x, float z)
{
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (m->id) continue;
        float tier = 1 + .15f * (room - 1);
        memset(m, 0, sizeof *m);
        m->id = next_id++;
        m->type = type;
        m->max = m->hp = (int)(type == GOBLIN ? 300 * tier : type == SKELETON ? 500 * tier : (type == CHIEF ? 7000 : 9000) * (1 + .6f * (crowd - 1)) * (1 + .1f * (room - 3)));
        m->x = x; m->z = z; m->yaw = 180;
        m->next = now_s() + 1.5;
        return;
    }
}

static void start_room(int n)
{
    room = n;
    phase = 0;
    memset(mon, 0, sizeof mon);
    room_put("dgRoom", net_int(room), 0, 0);
    int boss = is_boss_room(n);
    to_spawn = boss ? 3 + crowd : 4 + 2 * n + 2 * crowd;
    if (to_spawn > 30) to_spawn = 30;
    next_spawn = now_s() + 4;
    if (boss) spawn(n / 3 % 2 ? CHIEF : KNIGHT, 0, 14);
    char s[120];
    if (boss) snprintf(s, sizeof s, "Room %d: the %s is waiting for you!", n, name_of[n / 3 % 2 ? CHIEF : KNIGHT]); else snprintf(s, sizeof s, "Room %d. They are coming!", n);
    frost_announce(s);
    send(1);
}

void dungeon_begin(int players)
{
    on = 1;
    crowd = players < 1 ? 1 : players;
    hearts = 3 + 2 * crowd;
    next_id = 1;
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

static void attack(Mon *m, int kind, V3 from, V3 to) { net_msg(1, 0, "dunatk", "iivv", m->id, kind, from, to); dungeon_attack(m->id, kind, from, to); }

static void lose_heart(int who)
{
    if (!on || phase) return;
    hearts--;
    char s[120];
    if (hearts > 0) snprintf(s, sizeof s, "%s was hit! %d heart%s left", person_name(who), hearts, hearts == 1 ? "" : "s"); else snprintf(s, sizeof s, "%s was hit. No hearts left!", person_name(who));
    frost_announce(s);
    send(1);
}

static void damage(int id, int amount, int by)
{
    (void)by;
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (m->id != id || !on) continue;
        m->hp -= amount > 1 ? amount : 1;
        if (m->hp > 0) { send(1); return; }
        int boss = m->type >= CHIEF;
        if (boss) { char s[80]; snprintf(s, sizeof s, "The %s is beaten!", name_of[m->type]); frost_announce(s); }
        m->id = 0;
        send(1);
        return;
    }
}

/// Twice a second is not enough for them: every frame. 0 = the dungeon is over.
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
    int alive = 0;
    for (int i = 0; i < MON; i++) alive += mon[i].id != 0;
    if (phase == 1) { if (now > next_room) start_room(room + 1); return 1; }
    if (to_spawn > 0 && now > next_spawn && alive < (is_boss_room(room) ? 6 : 8)) {
        const float *g = gates[rand() % 5];
        next_spawn = now + .8;
        to_spawn--;
        spawn(room > 1 && rnd(0, 1) < .4f ? SKELETON : GOBLIN, g[0] + rnd(-1, 1), g[1] + rnd(-.5f, .5f));
    }
    if (!to_spawn && !alive) {
        int boss = is_boss_room(room);
        phase = 1;
        next_room = now + 7;
        if (boss) hearts += 2;
        char s[120];
        snprintf(s, sizeof s, boss ? "Room %d cleared! 2 hearts back. The next door opens..." : "Room %d cleared! The next door opens...", room);
        frost_announce(s);
        net_msg(1, 0, "dunclear", "ib", room, boss);
        dungeon_cleared(room, boss);
        send(1);
        return 1;
    }
    const float *obs;
    int on_ = arena_obstacles(&obs);
    for (int i = 0; i < MON; i++) {
        Mon *m = &mon[i];
        if (!m->id) continue;
        int t = 0;
        for (int k = 1; k < n; k++) if (hypotf(at[k].x - m->x, at[k].z - m->z) < hypotf(at[t].x - m->x, at[t].z - m->z)) t = k;
        float dx = at[t].x - m->x, dz = at[t].z - m->z, d = hypotf(dx, dz), speed = 0, wx = 0, wz = 0;
        if (d > .01f) { wx = dx / d; wz = dz / d; }
        V3 me = { m->x, 0, m->z }, you = { at[t].x, 0, at[t].z };
        if (m->state && now > m->until) m->state = 0;
        if (m->state == 2) { wx = m->gx; wz = m->gz; speed = 14; }
        else if (m->state == 1) speed = 0;
        else {
            m->yaw = yaw_of((V3){ wx, 0, wz });
            switch (m->type) {
            case GOBLIN:
                speed = fminf(5.2f + .15f * room, 7.5f);
                if (d < 1.7f) { speed = 0; if (now > m->next) { m->next = now + 1.6; m->state = 1; m->until = now + .8; attack(m, 0, me, you); } }
                break;
            case SKELETON:
                speed = d > 13 ? 3 : d < 7 ? -2.5f : 0;
                if (now > m->next && d < 22) { m->next = now + 2.8 + rnd(0, .8f); m->state = 1; m->until = now + .5; attack(m, 1, vup(me, 1.5f), (V3){ at[t].x, at[t].y - .3f, at[t].z }); }
                break;
            case CHIEF:
                speed = 3.6f;
                if (now < m->next) break;
                if (d < 6) { m->next = now + 3.2; m->state = 1; m->until = now + 1.6; attack(m, 2, me, you); }
                else { float far = fminf(d + 4, 18); m->next = now + 4.5; m->state = 2; m->until = now + far / 14; m->gx = wx; m->gz = wz; attack(m, 3, me, (V3){ m->x + wx * far, 0, m->z + wz * far }); }
                break;
            default:
                speed = 3.2f;
                if (now < m->next) break;
                if (d < 5) { m->next = now + 3; m->state = 1; m->until = now + 1.5; attack(m, 4, me, you); }
                else { m->next = now + 4; m->state = 1; m->until = now + .7; attack(m, 5, vup(me, 3), (V3){ at[t].x, at[t].y - .3f, at[t].z }); }
            }
        }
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

void dungeon_hit_me(void)
{
    if (now_s() < my_safe || !inside() || arena_kind() != A_DUNGEON || seen_phase) return;
    my_safe = now_s() + 3;
    sfx_me("ko", .8f);
    buzz(0, 1, .3f);
    buzz(1, 1, .3f);
    tell("A monster got you! Back to the door");
    teleport(vadd(arena_place(), arena_spot(0, rand() % 10)), 1);
    if (am_host) lose_heart(my_actor); else net_msg(1, 0, "dunhurt", "");
}

void dungeon_cleared(int n, int boss)
{
    if (!inside()) return;
    sfx_me("flagwin", .7f);
    pr_dungeon(n, boss);
}

/// What a monster does now: everyone sees it and can still get out of the way.
void dungeon_attack(int id, int kind, V3 from, V3 to)
{
    double now = now_s();
    V3 a = vadd(arena_place(), from), b = vadd(arena_place(), to), one = { 1, 1, 1 };
    for (int i = 0; i < MON; i++) if (view[i].id == id) view[i].strike = now;
    if (kind == 0) hazard(H_ZONE, 0, a, a, now, now + .45, now + .65, 1.9f, 2.6f, one, M_BMARK, 2);
    else if (kind == 1) { hazard(H_SHOT, M_BBONE, a, b, now + .3, now + .3 + vdist(a, b) / 16, 0, 1, .3f, (V3){ 1.3f, 1.3f, 1.3f }, 0, 2); sfx("throw", a, .7f, 6, 1.5f); }
    else if (kind == 2) { hazard(H_ZONE, 0, b, b, now, now + 1, now + 1.25, 5, 3, one, M_BMARK, 2); sfx("growl", a, 1, 14, 1.6f); }
    else if (kind == 3) { for (int i = 1; i <= 4; i++) { V3 p = vlerp(a, b, i / 4.f); hazard(H_ZONE, 0, p, p, now, now + .25 + i * vdist(a, b) / 56, now + .5 + i * vdist(a, b) / 56, 2.6f, 4, one, M_BMARK, 2); } sfx("roar", a, 1, 14, 1.8f); }
    else if (kind == 4) { hazard(H_ZONE, 0, a, a, now, now + .9, now + 1.2, 5.5f, 4.5f, one, M_BMARK, 2); sfx("growl", a, 1, 14, .9f); }
    else if (kind == 5) {
        V3 way = vsub(b, a), side = vunit(vcross(way, (V3){ 0, 1, 0 }));
        for (int i = -2; i <= 2; i++) { V3 p = vadd(b, vmul(side, i * 2.2f)); hazard(H_SHOT, M_BBONE, a, p, now + .4 + (i + 2) * .08, now + .4 + (i + 2) * .08 + vdist(a, p) / 16, 0, 1, .3f, (V3){ 2, 2, 2 }, 0, 2); }
        sfx("throw", a, 1, 10, .8f);
    }
}

static void *part_of(View *v, char g) { const char *p = strchr(limbs, g); return go_transform(il2_held(v->part[p - limbs])); }

void dungeon_tick(float dt)
{
    double now = now_s();
    if (!am_host && on) { on = 0; memset(mon, 0, sizeof mon); }
    if (arena_kind() != A_DUNGEON || (!am_host && now - heard > 8)) { for (int i = 0; i < MON; i++) if (view[i].id) gone(&view[i]); if (arena_kind() != A_DUNGEON) seen_phase = 2; return; }
    V3 head;
    int have = my_head(&head, 0) && inside();
    for (int i = 0; i < MON; i++) {
        View *v = &view[i];
        if (!v->id) continue;
        V3 p = world_of(v->sx, 0, v->sz);
        if (v->hp <= 0 || now - v->seen > 3) {               // it falls apart
            if (v->hp <= 0) { for (int k = 0; k < (v->type >= CHIEF ? 10 : 4); k++) beast_bit(v->type == SKELETON || v->type == KNIGHT ? M_BBONE : M_BGOO, vup(p, tall_of[v->type] * .5f), vup(vmul(rball(), 5), 3), 1.2f, v->type >= CHIEF ? 1.2f : .5f, .02f, 1); sfx("break", p, .8f, 6, v->type >= CHIEF ? .8f : 1.6f); }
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
            game_scale(go_transform(go), (V3){ size_of[v->type], size_of[v->type], size_of[v->type] });
            for (int k = 0; k < 6; k++) { void *o = thing("part", go_transform(go), pivot_of(model, limbs[k]), mesh_of(model, limbs[k]), mat); il2_drop(v->part[k]); v->part[k] = o ? il2_hold(o) : 0; }
        }
        float before_x = v->sx, before_z = v->sz, k = 1 - expf(-12 * dt);
        v->sx += (v->x - v->sx) * k;
        v->sz += (v->z - v->sz) * k;
        v->syaw += angle_to(v->syaw, v->yaw) * k;
        float speed = hypotf(v->sx - before_x, v->sz - before_z) / fmaxf(dt, .001f), swing = sinf((float)fmod(now * (v->type >= CHIEF ? 7 : 12), 6.2832)) * clamp01(speed / 2) * 38;
        float since = (float)(now - v->strike), arm = since < .45f ? -130 * smooth(since / .4f) : since < .8f ? -130 + 170 * smooth((since - .45f) / .12f) : 0;
        p = world_of(v->sx, fabsf(swing) * .002f, v->sz);
        game_place(go_transform(go), p, qturn(since < .8f ? -6 : 0, v->syaw, 0));
        void *tr;
        if ((tr = part_of(v, '1'))) tr_turn(tr, qturn(swing, 0, 0));
        if ((tr = part_of(v, '2'))) tr_turn(tr, qturn(-swing, 0, 0));
        if ((tr = part_of(v, 'l'))) tr_turn(tr, qturn(swing * .8f, 0, 0));
        if ((tr = part_of(v, 'r'))) tr_turn(tr, qturn(since < .8f ? arm : -swing * .8f, 0, 0));
        // my blades
        for (int h = 0; h < 2 && have; h++) {
            V3 b;
            float force = blade_force(h);
            if (!(force >= 150) || now < next_cut[h] || !blade_at(h, &b)) continue;
            V3 c = vup(p, clampf(b.y - p.y, .2f, tall_of[v->type]));
            if (vdist(b, c) > wide_of[v->type] + .45f) continue;
            next_cut[h] = now + .3;
            int amount = (int)fminf(force, 1000000);
            sfx("tink", c, .9f, 4, rnd(.9f, 1.2f));
            beast_bit(M_BSPARK, c, vup(rball(), 2), .5f, .25f, .02f, 1);
            buzz(h, .7f, .08f);
            if (v->type >= CHIEF) tell("%s hit! %d", name_of[v->type], amount);
            if (am_host) damage(v->id, amount, my_actor); else net_msg(1, 0, "dunhit", "ii", v->id, amount);
        }
    }
}

int dungeon_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "dun")) {
        if (!host || am_host || n < 6 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Int32") || !il2_is(d[3], "Int32") || !il2_is(d[4], "Int32") || !il2_is(d[5], "Single[]")) return 1;
        int c = il2_count(d[5]), was = seen_room;
        if (c % 6 || c > MON * 6) return 1;
        seen_room = UNBOX(d[1], int32_t); seen_hearts = UNBOX(d[2], int32_t); seen_left = UNBOX(d[3], int32_t); seen_phase = UNBOX(d[4], int32_t);
        heard = now_s();
        const float *f = (const float *)il2_items(d[5]);
        for (int i = 0; i < MON; i++) if (view[i].id) view[i].hp = -1;
        for (int k = 0; k < c; k += 6) {
            int id = (int)f[k], type = (int)f[k + 1];
            if (id <= 0 || type < 0 || type > KNIGHT || !isfinite(f[k + 2]) || !isfinite(f[k + 3]) || !isfinite(f[k + 4]) || fabsf(f[k + 2]) > 30 || fabsf(f[k + 3]) > 30) continue;
            View *v = 0;
            for (int i = 0; i < MON; i++) if (view[i].id == id) v = &view[i];
            for (int i = 0; i < MON && !v; i++) if (!view[i].id) { v = &view[i]; memset(v, 0, sizeof *v); v->id = id; v->sx = f[k + 2]; v->sz = f[k + 3]; v->syaw = f[k + 4]; }
            if (!v) continue;
            v->type = type; v->x = f[k + 2]; v->z = f[k + 3]; v->yaw = f[k + 4]; v->hp = f[k + 5]; v->seen = now_s();
        }
        if (seen_room != was && was && inside() && arena_kind() == A_DUNGEON) arena_send_to(arena_spot(0, my_actor % 10));    // a new room: back to the door
        return 1;
    }
    if (il2_text_is(d[0], "dunatk")) {
        if (host && !am_host && n > 4 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && il2_is(d[3], "Vector3") && il2_is(d[4], "Vector3") && vlen(UNBOX(d[3], V3)) < 60 && vlen(UNBOX(d[4], V3)) < 60 && arena_kind() == A_DUNGEON)
            dungeon_attack(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), UNBOX(d[3], V3), UNBOX(d[4], V3));
        return 1;
    }
    if (il2_text_is(d[0], "dunhit")) { if (am_host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && net_allowed(from, NET_HIT, .1)) damage(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), from); return 1; }
    if (il2_text_is(d[0], "dunhurt")) { if (am_host && net_allowed(from, NET_KO, 2)) lose_heart(from); return 1; }
    if (il2_text_is(d[0], "dunclear")) { if (host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Boolean") && net_allowed(from, NET_WIN, 5)) dungeon_cleared(UNBOX(d[1], int32_t), UNBOX(d[2], unsigned char) != 0); return 1; }
    if (il2_text_is(d[0], "dunover")) { if (host) seen_phase = 2; return 1; }
    return 0;
}
