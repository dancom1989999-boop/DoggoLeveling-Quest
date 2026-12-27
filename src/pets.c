#include "pets.h"
#include "arena.h"
#include "game.h"
#include "models.h"
#include "players.h"
#include "progress.h"
#include "vec.h"
#include <stdio.h>
#include <string.h>

typedef struct { int used, actor, pet, placed, on_ground, turning; uint32_t go, part[6]; V3 pos, last; float side, facing, speed, pace, phase, floor; double next_look; } Follower;
static Follower all[12];
static double next_check, cheer = -9;
static const char moving[] = "lrt12";

static const char *key(const char *a, int i) { static char k[48]; snprintf(k, sizeof k, "%s%s", a, models[i].id); return k; }
int pet_have(int i) { return pr_get(key("own_pet_", i)) == 1 || (models[i].need && pr_awards_got() >= models[i].need); }
int pet_worn(void) { int i = pr_get("wear_pet") - 1; return i >= 0 && i < PETS && pet_have(i) ? i : -1; }

void pet_use(int i)
{
    next_check = 0;
    if (pet_worn() == i) { pr_put("wear_pet", 0); note("Your pet went home"); return; }
    if (!pet_have(i)) {
        if (models[i].need) { note("You get this one for %d awards", models[i].need); return; }
        if (!pr_spend(models[i].price)) return;
        pr_put(key("own_pet_", i), 1);
        pr_check();
    }
    pr_put("wear_pet", i + 1);
    note("%s follows you now", models[i].name);
}

void pets_cheer(void) { cheer = now_s(); }

static void gone(Follower *f)
{
    void *go = il2_held(f->go);
    if (il2_alive(go)) game_destroy(go);
    il2_drop(f->go);
    for (int i = 0; i < 5; i++) il2_drop(f->part[i]);
    memset(f, 0, sizeof *f);
}

void pets_again(void) { for (int i = 0; i < 12; i++) if (all[i].used) gone(&all[i]); next_check = 0; }

static void make(Follower *f, int actor, int pet)
{
    void *mat = paint_of(pet), *go = mat ? thing("DoggoLeveling_Pet", 0, (V3){ 0, 0, 0 }, mesh_of(pet, 'b'), mat) : 0;
    if (!go) return;
    memset(f, 0, sizeof *f);
    f->used = 1;
    f->actor = actor;
    f->pet = pet;
    f->go = il2_hold(go);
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
    publish_text("dgPet", mine >= 0 ? models[mine].id : "");
    for (int i = 0; i < people_n && n < 12 && !hunt; i++)
        for (int k = 0; !people[i].mine && people[i].seen && people[i].pet[0] && k < PETS; k++)
            if (!strcmp(people[i].pet, models[k].id)) { want[n].actor = people[i].actor; want[n++].pet = k; break; }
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

static void follow(Follower *f, V3 head, float yaw, float dt)
{
    const Model *m = &models[f->pet];
    int mine = f->actor == 0, flies = m->moves == 'f';
    V3 way = vsub(head, f->last);
    f->last = head;
    if (!f->placed || vlen(way) > 15) { f->side = yaw; f->speed = 0; way = (V3){ 0, 0, 0 }; }
    float off = fabsf(angle_to(f->side, yaw));                // it stays while you look around, and comes along when you really turn
    if (off > 50) f->turning = 1; else if (off < 6) f->turning = 0;
    if (f->turning) f->side += angle_to(f->side, yaw) * near_(3, dt);
    f->speed += (vlen(way) / dt - f->speed) * near_(6, dt);
    V3 goal = vadd(head, qrot(qturn(0, f->side, 0), (V3){ 1, 0, mine ? 1.5f : .3f }));
    if (now_s() > f->next_look) { f->next_look = now_s() + .15; f->on_ground = ground(goal, 3.2f, head.y - 1.6f, &f->floor); }
    int walks = f->on_ground && f->speed < 14 && !flies;
    goal.y = walks ? f->floor : f->on_ground && flies ? fmaxf(f->floor + .4f, head.y - .65f) : head.y - .8f;
    V3 before = f->pos;
    if (!f->placed || vdist(goal, f->pos) > 25) { f->pos = before = goal; f->facing = yaw; f->placed = 1; }
    f->pos = vadd(f->pos, vmul(way, .92f * clamp01((f->speed - 3) / 5)));       // at hook speed it has to keep up
    f->pos = vlerp(f->pos, goal, near_(4, dt));
    if (walks) f->pos.y += (goal.y - f->pos.y) * near_(12, dt);
    V3 step = vsub(f->pos, before);
    step.y = 0;
    f->pace += (vlen(step) / dt - f->pace) * near_(8, dt);
    V3 look = f->pace > .5f ? step : vsub(head, f->pos);
    look.y = 0;
    if (vdot(look, look) > 1e-6f) f->facing += angle_to(f->facing, yaw_of(look)) * near_(6, dt);

    float busy = clamp01(f->pace / 1.2f), t = fmodf((float)now_s(), 1000), up, lean = 0, swing = 0, spin = 0, joy = (float)(now_s() - cheer) / .7f;
    f->phase = fmodf(f->phase + dt * (6 + fminf(f->pace, 5) * 2.4f), 2 * PI * 100);
    if (!walks) { up = sinf(t * 2.2f) * .05f; lean = fminf(f->speed, 20) * .9f; swing = sinf(t * 6) * 14; }
    else if (m->moves == 'h') { up = fabsf(sinf(f->phase)) * .13f * busy; lean = cosf(f->phase) * 10 * busy; }
    else { up = fabsf(sinf(f->phase)) * .02f * busy; swing = sinf(f->phase) * 32 * busy; }
    if (mine && joy >= 0 && joy < 1) { up += sinf(joy * PI) * .35f; spin = 360 * smooth(joy); }
    float flap = sinf(t * (strcmp(m->id, "bee") ? 11 : 55)) * 32;
    game_place(go_transform(il2_held(f->go)), vup(f->pos, up), qturn(lean, f->facing + spin, 0));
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
        if (!f->actor) { if (my_head(&head, &yaw)) follow(f, head, yaw, dt); continue; }
        int k = person_of(f->actor);
        if (k >= 0 && people[k].seen) follow(f, people[k].head, f->pace > .5f ? f->facing : f->side, dt);
    }
}
