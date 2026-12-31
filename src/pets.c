#include "pets.h"
#include "arena.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "vec.h"
#include "records.h"
#include "frost.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int used, actor, pet, placed, on_ground, turning; uint32_t go, part[6], mesh, va, na; int turns; float steps, breath, goes; V3 pos, last, told; float side, facing, speed, pace, phase, floor, told_facing; double next_look, heard, cheer; } Follower;     // told: where its owner sees it
static Follower all[12];
static double next_check;
#define AWAY 1.7f                                            // so far from you, all the way around
static const char moving[] = "lrt12";

// ---- the small bosses ----
// Each of our bosses that you beat 5 times on hard sends you one: free, never for coins. Their shapes and steps are in bosspets.pak, made from the bosses themselves by tools/bosspets.py:
// one shape of less than 3,000 triangles each, 8 pictures of its walk and 4 of how it stands, and what is between two of them is worked out here. The same as BossPets.cs of the PC version.

#ifndef SRC
#define SRC "."
#endif
__asm__(".section .rodata\n.balign 4\n.global bosspets_pak\n.hidden bosspets_pak\nbosspets_pak:\n.incbin \"" SRC "/bosspets.pak\"\n.balign 4\n.previous\n"); extern const unsigned char bosspets_pak[];
// In the order of the bosses. A player's choice is saved as the place in the list of pets, so only add at the end.
static const char *const boss_names_[BOSSES] = { "Mini Frost Titan", "Mini Mountain Titan", "Mini Monkey King", "Mini Storm Roc", "Mini Sand Wyrm", "Mini Widow Queen", "Mini Kraken", "Mini Ember Wyvern", "Mini Golem", "Mini Samurai", "Mini Ripper", "Mini Lumberjack",
    "Mini Captain Rusk", "Mini Beast Titan", "Mini Attack Titan", "Mini Jaw Titan", "Mini Colossal Titan", "Mini Rod Reiss", "Mini Ymir", "Mini Eren Founder" };
typedef struct { const unsigned char *from; int points, corners, wide, high; float size; int flies; } Small;
static Small small_[BOSSES];
static uint32_t small_mat[BOSSES];
static int walk_n, idle_n;
static void small_read(void)
{
    static int done;
    if (done) return;
    done = 1;
    const unsigned char *p = bosspets_pak + 16;
    int n;
    memcpy(&n, bosspets_pak + 4, 4); memcpy(&walk_n, bosspets_pak + 8, 4); memcpy(&idle_n, bosspets_pak + 12, 4);
    for (int i = 0; i < n; i++) {
        Small s;
        int h[4];
        memcpy(h, p + 20, 16); memcpy(&s.size, p + 36, 4);
        s.points = h[0]; s.corners = h[1]; s.wide = h[2]; s.high = h[3]; s.flies = p[16] == 'f'; s.from = p + 40;
        for (int b = 0; b < BOSSES; b++) if (!strncmp((const char *)p, boss_stats[b], 16)) small_[b] = s;
        long long size = 40 + s.points * 4 + s.corners * 2 + (long long)(walk_n + idle_n) * s.points * 9 + 768 + s.wide * s.high;
        p += (size + 3) & ~3LL;
    }
}
int pet_boss(int i) { return i >= PETS ? i - PETS : -1; }
const char *pet_id(int i) { static char s[4][24]; static int at; if (i < PETS) return models[i].id; char *o = s[at = (at + 1) % 4]; snprintf(o, sizeof *s, "boss_%s", boss_stats[i - PETS]); return o; }
const char *pet_name(int i) { return i < PETS ? models[i].name : boss_names_[i - PETS]; }
int pet_wins(int i) { char k[40]; snprintf(k, sizeof k, "hard_%s", boss_stats[i - PETS]); int n = pr_get(k); return n > PET_WINS ? PET_WINS : n; }
/// This boss was just beaten on hard.
void pet_boss_beaten(const char *stat)
{
    char k[40];
    snprintf(k, sizeof k, "hard_%s", stat);
    for (int b = 0; b < BOSSES; b++) if (!strcmp(boss_stats[b], stat) && pr_get(k) == PET_WINS) {
        char s[120];
        snprintf(s, sizeof s, "%d times on hard! The %s is yours. Call it in the menu: Pets", PET_WINS, boss_names_[b]);
        tell_sure(s);
    }
}
/// The corners of one of its pictures: where they are, or which way they look.
static void small_add(const Small *s, int frame, float k, V3 *v, V3 *n)
{
    if (k <= 0) return;
    const unsigned char *p = s->from + s->points * 4 + s->corners * 2 + (size_t)frame * s->points * 9;
    const signed char *c = (const signed char *)p + s->points * 6;
    float a = k * s->size / 32767, b = k / 127;
    for (int i = 0; i < s->points; i++) {
        int16_t q[3];
        memcpy(q, p + i * 6, 6);
        v[i].x += q[0] * a; v[i].y += q[1] * a; v[i].z += q[2] * a;
        n[i].x += c[i * 3] * b; n[i].y += c[i * 3 + 1] * b; n[i].z += c[i * 3 + 2] * b;
    }
}
#define SMALL_MOST 4096
static V3 sv[SMALL_MOST], sn[SMALL_MOST];
static void *small_paint(int b)
{
    void *m = il2_held(small_mat[b]), *base;
    const Small *s = &small_[b];
    if (il2_alive(m)) return m;
    if (!(base = paint_of(0))) return 0;
    il2_drop(small_mat[b]);
    small_mat[b] = 0;
    const unsigned char *p = s->from + s->points * 4 + s->corners * 2 + (size_t)(walk_n + idle_n) * s->points * 9;
    int n = s->wide * s->high;
    unsigned char *px = malloc(n * 4);
    if (!px) return 0;
    for (int i = 0; i < n; i++) { memcpy(px + i * 4, p + p[768 + i] * 3, 3); px[i * 4 + 3] = 255; }
    void *t = texture_raw(px, s->wide, s->high, 0);
    free(px);
    m = t ? material_like(base) : 0;
    if (m) material_picture(m, t, 0, 1);
    small_mat[b] = il2_hold(m);
    return m;
}
static void *small_mesh(int b)
{
    const Small *s = &small_[b];
    if (s->points > SMALL_MOST) return 0;
    float *uv = malloc(s->points * 8);
    int *t = malloc(s->corners * sizeof(int));
    void *m = 0;
    if (uv && t) {
        for (int i = 0; i < s->points * 2; i++) { uint16_t q; memcpy(&q, s->from + i * 2, 2); uv[i] = q / 65535.f; }
        for (int i = 0; i < s->corners; i++) { uint16_t q; memcpy(&q, s->from + s->points * 4 + i * 2, 2); t[i] = q; }
        memset(sv, 0, s->points * sizeof *sv); memset(sn, 0, s->points * sizeof *sn);
        small_add(s, walk_n, 1, sv, sn);
        m = mesh_raw(sv, sn, uv, s->points, t, s->corners);
    }
    free(uv); free(t);
    return m;
}
/// busy: how much it walks, 0 = it stands. pace: steps in a second, both feet.
static void small_move(Follower *f, float busy, float pace, float dt)
{
    f->steps += pace * dt; f->steps -= floorf(f->steps); f->breath += .4f * dt; f->breath -= floorf(f->breath); f->goes += (busy - f->goes) * (1 - expf(-8 * dt));
    V3 me;
    if ((f->turns++ & 1) || !my_head(&me, 0) || vdist(me, f->pos) > 25) return;      // every second time is enough, and further away it stands still
    void *m = il2_held(f->mesh);
    const Small *s = &small_[f->pet - PETS];
    if (!il2_alive(m)) return;
    float a = f->steps * walk_n, b = f->breath * idle_n, g = f->goes < .02f ? 0 : f->goes > .98f ? 1 : f->goes;
    int a0 = (int)a % walk_n, b0 = (int)b % idle_n;
    a -= (int)a; b -= (int)b;
    memset(sv, 0, s->points * sizeof *sv); memset(sn, 0, s->points * sizeof *sn);
    small_add(s, a0, g * (1 - a), sv, sn); small_add(s, (a0 + 1) % walk_n, g * a, sv, sn);
    small_add(s, walk_n + b0, (1 - g) * (1 - b), sv, sn); small_add(s, walk_n + (b0 + 1) % idle_n, (1 - g) * b, sv, sn);
    mesh_move(m, &f->va, &f->na, sv, sn, s->points);
}

const int pets_n = PETS + BOSSES;
static const char *key(const char *a, int i) { static char k[48]; snprintf(k, sizeof k, "%s%s", a, pet_id(i)); return k; }
int pet_have(int i) { return pr_get(key("own_pet_", i)) == 1 || (i >= PETS ? pet_wins(i) >= PET_WINS : models[i].need && pr_awards_got() >= models[i].need); }
int pet_worn(void) { int i = pr_get("wear_pet") - 1; return i >= 0 && i < pets_n && pet_have(i) ? i : -1; }

void pet_use(int i)
{
    next_check = 0;
    if (pet_worn() == i) { pr_put("wear_pet", 0); note("Your pet went home"); return; }
    if (!pet_have(i)) {
        if (i >= PETS) { note("Beat it %d times on hard: %d of %d", PET_WINS, pet_wins(i), PET_WINS); return; }
        if (models[i].need) { note("You get this one for %d awards", models[i].need); return; }
        if (!pr_spend(models[i].price)) return;
        pr_put(key("own_pet_", i), 1);
        pr_check();
    }
    pr_put("wear_pet", i + 1);
    note("%s follows you now", pet_name(i));
}

void pets_cheer(void)
{
    for (int i = 0; i < 12; i++) if (all[i].used && !all[i].actor) { all[i].cheer = now_s(); if (all[i].placed && in_room) net_msg(1, 0, "petpos", "vfb", all[i].pos, (double)all[i].facing, 1); }
}

// ---- where it is around me ----

int pet_angle(void) { return (pr_option("set_pet_at", 31) - 1) % 360; }
void pet_next_angle(void) { pr_put("set_pet_at", (pet_angle() / 15 * 15 + 15) % 360 + 1); next_check = 0; }
const char *pet_side(int a)
{
    static const char *const sides[8] = { "in front", "front right", "right", "back right", "behind you", "back left", "left", "front left" };
    return sides[((a % 360 + 360) % 360 * 2 + 45) / 90 % 8];
}
int pet_percent(void) { return (int)clampf((float)pr_option("set_pet_size", 100), 50, 200); }
void pet_next_size(void) { int v = pet_percent() / 25 * 25 + 25; pr_put("set_pet_size", v > 200 ? 50 : v); next_check = 0; }

/// My pet is here. About 6 times a second while it moves, surely when it stops, and now and then for who came later.
static void pet_tell(const Follower *f)
{
    static double next_tell, next_word;
    static V3 at;
    static float turn_;
    static int calm;
    double now = now_s();
    if (now < next_tell || !in_room || people_n < 2) return;
    next_tell = now + .16;
    if (vdist(f->pos, at) > .05f || fabsf(angle_to(turn_, f->facing)) > 6) calm = 0;
    else if (++calm != 2 && now < next_word) return;
    at = f->pos;
    turn_ = f->facing;
    next_word = now + 2;
    net_msg(calm == 2, 0, "petpos", "vf", at, (double)turn_);
}

int pets_message(int from, void **d, int n)
{
    if (!il2_text_is(d[0], "petpos")) return 0;
    if (n < 3 || !il2_is(d[1], "Vector3") || !il2_is(d[2], "Single") || !vfine(UNBOX(d[1], V3)) || !(fabsf(UNBOX(d[2], float)) < 1e6f)) return 1;
    int joy = n > 3 && il2_is(d[3], "Boolean") && UNBOX(d[3], unsigned char);
    for (int i = 0; i < 12; i++) {
        Follower *f = &all[i];
        if (!f->used || !f->actor || f->actor != from) continue;
        if (!joy && !net_allowed(from, NET_PET, .05)) return 1;
        if (joy && net_allowed(from, NET_PETJOY, .3)) f->cheer = now_s();
        f->told = UNBOX(d[1], V3);
        f->told_facing = fmodf(UNBOX(d[2], float), 360);
        f->heard = now_s();
    }
    return 1;
}

static void gone(Follower *f)
{
    void *go = il2_held(f->go);
    if (il2_alive(go)) game_destroy(go);
    il2_drop(f->go);
    for (int i = 0; i < 5; i++) il2_drop(f->part[i]);
    void *mesh = il2_held(f->mesh);
    if (il2_alive(mesh)) game_destroy(mesh);                 // each small boss has a shape of its own
    il2_drop(f->mesh); il2_drop(f->va); il2_drop(f->na);
    memset(f, 0, sizeof *f);
}

void pets_again(void) { for (int i = 0; i < 12; i++) if (all[i].used) gone(&all[i]); next_check = 0; }

static void make(Follower *f, int actor, int pet)
{
    int b = pet_boss(pet);
    if (b >= 0) small_read();
    void *mat = b < 0 ? paint_of(pet) : small_[b].from ? small_paint(b) : 0, *shape = !mat ? 0 : b < 0 ? mesh_of(pet, 'b') : small_mesh(b), *go = shape ? thing("DoggoLeveling_Pet", 0, (V3){ 0, 0, 0 }, shape, mat) : 0;
    if (!go) return;
    memset(f, 0, sizeof *f);
    f->used = 1;
    f->actor = actor;
    f->pet = pet;
    f->heard = f->cheer = -99;
    f->go = il2_hold(go);
    if (b >= 0) { f->mesh = il2_hold(shape); return; }
    for (int i = 0; i < 5; i++) {
        void *mesh = mesh_of(pet, moving[i]), *p = mesh ? thing("part", go_transform(go), pivot_of(pet, moving[i]), mesh, mat) : 0;
        f->part[i] = il2_hold(p);
    }
}

static void check(void)
{
    struct { int actor, pet; } want[12];
    int n = 0, mine = pet_worn(), hunt = paint_hunt();       // prop hunt: a pet would show where someone hides
    if (mine >= 0 && !hunt) { want[n].actor = 0; want[n++].pet = mine; }
    publish_text("dgPet", mine >= 0 ? pet_id(mine) : "");
    publish_int("dgPetAt", pet_angle());
    publish_int("dgPetSize", pet_percent());
    for (int i = 0; i < people_n && n < 12 && !hunt; i++)
        for (int k = 0; !people[i].mine && people[i].seen && people[i].pet[0] && k < pets_n; k++)
            if (!strcmp(people[i].pet, pet_id(k))) { want[n].actor = people[i].actor; want[n++].pet = k; break; }
    for (int i = 0; i < 12; i++) {
        int keep = 0;
        for (int j = 0; j < n; j++) keep |= all[i].used && want[j].actor == all[i].actor && want[j].pet == all[i].pet && il2_alive(il2_held(all[i].go));
        if (all[i].used && !keep) gone(&all[i]);
    }
    for (int j = 0; j < n; j++) {
        int have = 0, slot = -1;
        for (int i = 0; i < 12; i++) { have |= all[i].used && all[i].actor == want[j].actor; if (!all[i].used && slot < 0) slot = i; }
        if (!have && slot >= 0) { make(&all[slot], want[j].actor, want[j].pet); return; }      // one at a time, no hiccup
    }
}

static void turn(Follower *f, int part, float x, float y, float z) { if (f->part[part]) tr_turn(go_transform(il2_held(f->part[part])), qturn(x, y, z)); }
static float near_(float speed, float dt) { return 1 - expf(-speed * dt); }

static void follow(Follower *f, V3 head, float yaw, int around, float size, float dt)
{
    int boss = pet_boss(f->pet);
    const Model *m = &models[boss < 0 ? f->pet : 0];
    int mine = f->actor == 0, flies = boss < 0 ? m->moves == 'f' : small_[boss].flies;
    V3 way = vsub(head, f->last);
    f->last = head;
    if (!f->placed || vlen(way) > 15) { f->side = yaw; f->speed = 0; way = (V3){ 0, 0, 0 }; }
    float off = fabsf(angle_to(f->side, yaw));                // it stays while you look around, and comes along when you really turn
    if (off > 50) f->turning = 1; else if (off < 6) f->turning = 0;
    if (f->turning) f->side += angle_to(f->side, yaw) * near_(3, dt);
    f->speed += (vlen(way) / dt - f->speed) * near_(6, dt);
    // Another player's: where they see it themselves. When they fly, their picture here is late, so it stays at the same side of them instead.
    float fast = clamp01((f->speed - 3) / 5), told = !mine && now_s() - f->heard < 5 ? 1 - fast : 0;
    if (told > .9f) { V3 s = vsub(f->told, head); s.y = 0; if (vlen(s) > .8f && vlen(s) < 3) f->side += angle_to(f->side, yaw_of(s) - around) * near_(3, dt); }
    V3 goal = vadd(head, qrot(qturn(0, f->side + around, 0), (V3){ 0, 0, AWAY }));
    if (now_s() > f->next_look) { f->next_look = now_s() + .15; f->on_ground = ground(goal, 3.2f, head.y - 1.6f, &f->floor); }
    int walks = f->on_ground && f->speed < 14 && !flies;
    goal.y = walks ? f->floor : f->on_ground && flies ? fmaxf(f->floor + .4f, head.y - .65f) : head.y - .8f;
    if (told > 0) goal = vlerp(goal, f->told, told);
    V3 before = f->pos;
    if (!f->placed || vdist(goal, f->pos) > 25) { f->pos = before = goal; f->facing = yaw; f->placed = 1; }
    f->pos = vadd(f->pos, vmul(way, .92f * fast));           // at hook speed it has to keep up
    f->pos = vlerp(f->pos, goal, near_(told > .5f ? 9 : 4, dt));
    if (walks) f->pos.y += (goal.y - f->pos.y) * near_(12, dt);
    V3 step = vsub(f->pos, before);
    step.y = 0;
    f->pace += (vlen(step) / dt - f->pace) * near_(8, dt);
    V3 look = f->pace > .5f ? step : vsub(head, f->pos);
    look.y = 0;
    if (told > .5f) f->facing += angle_to(f->facing, f->told_facing) * near_(9, dt);
    else if (vdot(look, look) > 1e-6f) f->facing += angle_to(f->facing, yaw_of(look)) * near_(6, dt);

    float busy = clamp01(f->pace / 1.2f), t = fmodf((float)now_s(), 1000), up, lean = 0, swing = 0, spin = 0, joy = (float)(now_s() - f->cheer) / .7f;
    f->phase = fmodf(f->phase + dt * (6 + fminf(f->pace, 5) * 2.4f), 2 * PI * 100);
    if (!walks) { up = sinf(t * 2.2f) * .05f; lean = fminf(f->speed, 20) * .9f; swing = sinf(t * 6) * 14; }
    else if (boss < 0 && m->moves == 'h') { up = fabsf(sinf(f->phase)) * .13f * busy; lean = cosf(f->phase) * 10 * busy; }
    else { up = fabsf(sinf(f->phase)) * .02f * busy; swing = sinf(f->phase) * 32 * busy; }
    if (joy >= 0 && joy < 1) { up += sinf(joy * PI) * .35f; spin = 360 * smooth(joy); }
    float flap = sinf(t * (strcmp(m->id, "bee") ? 11 : 55)) * 32;
    void *tr = go_transform(il2_held(f->go));
    game_place(tr, vup(f->pos, up * size), qturn(lean, f->facing + spin, 0));
    game_scale(tr, (V3){ size, size, size });
    if (boss >= 0) { small_move(f, flies ? 1 : walks ? busy : .6f, flies ? 1.3f + fminf(f->speed, 10) * .12f : walks ? fminf(f->pace / (.55f * size), 2.4f) : 1, dt); return; }
    turn(f, 0, 0, 0, flies ? -flap : -fabsf(swing) * .5f);
    turn(f, 1, 0, 0, flies ? flap : fabsf(swing) * .5f);
    turn(f, 2, 0, sinf(t * (busy > .3f ? 6 : 11)) * 22, 0);
    turn(f, 3, swing, 0, 0);
    turn(f, 4, -swing, 0, 0);
}

void pets_tick(float dt)
{
    if (now_s() > next_check) { next_check = now_s() + 1; check(); }
    for (int i = 0; i < 12; i++) {
        Follower *f = &all[i];
        V3 head;
        float yaw;
        if (!f->used || !il2_alive(il2_held(f->go))) continue;
        if (!f->actor) { if (my_head(&head, &yaw)) { follow(f, head, yaw, pet_angle(), pet_percent() * .01f, dt); pet_tell(f); } continue; }
        int k = person_of(f->actor);
        if (k < 0 || !people[k].seen) continue;
        V3 top, way;
        Q4 look;
        yaw = f->pace > .5f ? f->facing : f->side;           // which way they look: from the head the game shows
        if (person_head(k, &top, &look)) { way = qrot(look, (V3){ 0, 0, 1 }); way.y = 0; if (vlen(way) > .1f) yaw = yaw_of(way); }
        follow(f, people[k].head, yaw, people[k].pet_at, people[k].pet_size * .01f, dt);
    }
}
