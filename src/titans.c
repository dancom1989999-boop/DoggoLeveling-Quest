// The game's own titans. They have to see you before they come after you, and they lose you when they have not seen you for a while.
// While there is a boss the game makes no new ones. And one of nine is a Super Abnormal: an abnormal that has gone mad (how it moves: crazy.c).
// The same as Titans.cs of the PC mod.
#include "titans.h"
#include "crazy.h"
#include "frost.h"
#include "game.h"
#include "games.h"
#include "menu.h"
#include "models.h"
#include "mountain.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include "hooks.h"
#include <stdio.h>
#include <string.h>

#define NOTICED 1                                            // what the game tells a titan: here is somebody; it has killed me
#define KILLED 6
#define FORGETS 7                                            // seconds without seeing you
#define DANCE 7.04f                                          // sixteen beats
#define BONES 22
#define MANY 60

typedef struct { void *type, *agent, *target, *path, *quarry, *walk, *run, *anim, *skin, *notice, *calm[5], *attack, *looks[3], *turn; int multi, crawler; } Kind;
static Kind kinds[4];
static void *m_ray, *m_on, *m_get_speed, *m_speed, *m_angular, *m_turns, *m_follows, *m_dest, *m_next, *m_put, *m_set_turn, *m_get_turn, *m_get_local, *m_set_local, *m_lpos, *m_set_lpos, *m_enable, *m_children, *m_name, *m_go, *t_tr, *m_clock, *m_scale, *m_active, *m_objects, *m_more, *f_max1, *f_now1, *t_scoring, *t_spawner, *f_max, *f_theirs[3];
static uint32_t h_spawner;

typedef struct {
    void *o; uint32_t hold;                                  // it stays where it is in memory
    int kind, id, super, told, fast, mode, stopped, hands, chased, dressed, no_looks, began, looked_off[3];
    float wait, run, tall, side;                             // wait: it can't see me yet, but notices me within this distance
    V3 going; float speed;                                   // which way it walks; how fast it was before it was stopped
    int off;                                                 // its feet were not its own while it danced
    double danced, seen, looked, born, dance, next_laugh;
    // its body
    uint32_t bone[BONES]; Q4 was[BONES], wrote[BONES], hips_rest, chest_rest; V3 hips_was, hips_wrote, last; float high, foot, walked, mad, arms;
    V3 at, feet, nape; float yaw;
} Titan;
static Titan all[MANY];
static int telling, max_was, held, alone, missed, theirs_was;      // alone with a boss; so many new ones did not come because of it
static double boss_since;

void titans_init(void)
{
    static const char *const names[] = { "TitanAI_Multi", "CrawlerAIMulti", "TitanAI", "CrawlerAI" };
    for (int i = 0; i < 4; i++) {
        void *k = il2_class("", names[i]);
        Kind *q = &kinds[i];
        static const char *const calm[5] = { "pickingUp", "kneeling", "eyesHit", "leftGrab", "rightGrab" }, *const looks[3] = { "headLook", "leftArmLook", "rightArmLook" };
        *q = (Kind){ k, il2_field(k, "agent"), il2_field(k, "target"), il2_field(k, "path"), i < 2 ? il2_field(k, "playerPosTarget") : 0, il2_field(k, "walkSpeed"), il2_field(k, "runSpeed"),
            i & 1 ? 0 : il2_field(k, "anim"), i & 1 ? 0 : il2_field(k, "titanMesh"), il2_method(k, "TriggerDetected", 1, 0), { 0 }, 0, { 0 }, 0, i < 2, i & 1 };
        for (int j = 0; j < 5 && !(i & 1); j++) q->calm[j] = il2_field(k, calm[j]);
        for (int j = 0; j < 3 && !(i & 1); j++) q->looks[j] = il2_field(k, looks[j]);
        if (!(i & 1)) { q->attack = il2_field(k, "attacking"); q->turn = il2_field(k, "turnSpeed"); }
    }
    void *ag = il2_class("UnityEngine.AI", "NavMeshAgent"), *tr = il2_class("UnityEngine", "Transform"), *go = il2_class("UnityEngine", "GameObject"), *sc = il2_class("", "NetworkSceneController"), *pm = il2_class("", "PlayerManager");
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32");
    m_on = il2_method(il2_class("UnityEngine", "Behaviour"), "get_enabled", 0, 0);
    m_get_speed = il2_method(ag, "get_speed", 0, 0); m_speed = il2_method(ag, "set_speed", 1, 0);
    m_angular = il2_method(ag, "set_angularSpeed", 1, 0);
    m_turns = il2_method(ag, "set_updateRotation", 1, 0); m_follows = il2_method(ag, "set_updatePosition", 1, 0);
    m_dest = il2_method(ag, "get_destination", 0, 0); m_next = il2_method(ag, "get_nextPosition", 0, 0); m_put = il2_method(ag, "set_nextPosition", 1, 0);
    m_set_turn = il2_method(tr, "set_rotation", 1, 0); m_scale = il2_method(tr, "get_lossyScale", 0, 0);
    m_active = il2_method(go, "get_activeInHierarchy", 0, 0);
    m_get_turn = il2_method(tr, "get_rotation", 0, 0);
    m_get_local = il2_method(tr, "get_localRotation", 0, 0); m_set_local = il2_method(tr, "set_localRotation", 1, 0);
    m_lpos = il2_method(tr, "get_localPosition", 0, 0); m_set_lpos = il2_method(tr, "set_localPosition", 1, 0);
    m_enable = il2_method(il2_class("UnityEngine", "Behaviour"), "set_enabled", 1, 0);
    m_children = il2_method(go, "GetComponentsInChildren", 2, "Type");
    m_name = il2_method(il2_class("UnityEngine", "Object"), "get_name", 0, 0);
    m_go = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0);
    t_tr = il2_held(il2_hold(il2_type(tr)));
    m_clock = il2_method(il2_class("Photon.Pun", "PhotonNetwork"), "get_ServerTimestamp", 0, 0);
    m_objects = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    void *so = il2_class("", "Scoring");
    m_more = il2_method(so, "SpawnNewTitan", 0, 0); f_max1 = il2_field(so, "maxTitans"); f_now1 = il2_field(so, "currentTitans");
    t_scoring = so ? il2_held(il2_hold(il2_type(so))) : 0;
    t_spawner = sc ? il2_held(il2_hold(il2_type(sc))) : 0;
    f_max = il2_field(sc, "maxTitans");
    f_theirs[0] = il2_field(pm, "armouredTitan"); f_theirs[1] = il2_field(pm, "femaleTitan"); f_theirs[2] = il2_field(pm, "warhammerTitan");
}

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
static void put_bool(void *m, void *o, int v) { unsigned char b = v != 0; void *a[] = { &b }; if (il2_alive(o)) il2_call(m, o, a); }
static void put_float(void *m, void *o, float v) { void *a[] = { &v }; if (il2_alive(o)) il2_call(m, o, a); }
static float get_float(void *o, void *f, float or_) { float v = or_; if (o && f) il2_get(o, f, &v); return v; }
static void *agent_of(const Titan *t) { void *a = il2_ref(t->o, kinds[t->kind].agent); return il2_alive(a) ? a : 0; }
static void *quarry(const Titan *t) { void *q = kinds[t->kind].quarry ? il2_ref(t->o, kinds[t->kind].quarry) : 0; return il2_alive(q) ? q : 0; }
static int moving_me(void) { return am_host || !in_room; }   // I move the titans

static void lose(Titan *t) { for (int i = 0; i < BONES; i++) il2_drop(t->bone[i]); il2_drop(t->hold); memset(t, 0, sizeof *t); }
static Titan *known(void *o)
{
    Titan *free_ = 0;
    for (int i = 0; i < MANY; i++) { if (all[i].o == o) return &all[i]; if (!all[i].o && !free_) free_ = &all[i]; }
    int k = 0;
    while (k < 4 && il2_class_of(o) != kinds[k].type) k++;
    if (!free_ || k == 4) return 0;
    *free_ = (Titan){ .o = o, .hold = il2_hold(o), .kind = k, .born = now_s(), .next_laugh = now_s() + 3, .mode = -1, .last = game_pos(game_transform(o)) };
    return free_;
}
static void place(Titan *t)
{
    float since = (float)(now_s() - t->looked);
    if (since < .1f) return;
    V3 was = t->feet;
    t->looked = now_s();
    t->feet = game_pos(game_transform(t->o));
    if (since < 1) t->going = vmul(vsub(t->feet, was), 1 / since);
    t->nape = titan_nape(t->o, &t->tall);
}

// ---- what they can see ----

static float to_line(V3 p, V3 a, V3 b) { V3 d = vsub(b, a); float l = vdot(d, d), k = l > 0 ? clamp01(vdot(vsub(p, a), d) / l) : 0; return vdist(p, vadd(a, vmul(d, k))); }
static V3 eyes(const Titan *t) { return vup(t->nape, .06f * t->tall); }

/// Is something solid between them. Titans hide nobody: the game does not say what a ray hits, so it is where they stand that counts.
static int blocked(V3 from, V3 to, const Titan *me)
{
    V3 way = vsub(to, from);
    float left = vlen(way) - .7f;                            // my own hands and body are around my head
    int layers = -1, no_triggers = 1;
    if (left < .5f || !m_ray) return 0;
    way = vunit(way);
    V3 start = from;
    for (int i = 0; i < 7 && left > .1f; i++) {
        float hit[16] = { 0 };                               // a RaycastHit: place, direction, face, distance...
        void *a[] = { &from, &way, hit, &left, &layers, &no_triggers };
        if (!yes(il2_call(m_ray, 0, a))) return 0;
        V3 p = { hit[0], hit[1], hit[2] };
        int titan = vdist(p, start) < .16f * me->tall;       // itself
        for (int k = 0; k < MANY && !titan; k++) titan = all[k].o && &all[k] != me && all[k].tall > 0 && to_line(p, all[k].feet, vup(all[k].nape, .15f * all[k].tall)) < .22f * all[k].tall;
        if (!titan) return 1;
        left -= vdist(p, from) + .35f;
        from = vadd(p, vmul(way, .35f));
    }
    return 0;
}
static int sees(Titan *t, V3 head) { place(t); return !blocked(eyes(t), head, t) || !blocked(eyes(t), vup(head, -.9f), t); }

/// Which player is it after? By the number of his body, so it does not matter where the middle of that is. -1 = none
static int owner(void *q)
{
    int id = photon_id(q);
    for (int i = 0; i < people_n && id; i++) { void *as = il2_held(people[i].h_assign); if (il2_alive(as) && photon_id(as) == id) return i; }
    return -1;
}
static int after_me(void *q, V3 head) { int i = owner(q); return i >= 0 ? people[i].mine : vdist(game_pos(q), head) < 6; }

// ---- noticing: this runs on the device of the player who came near ----

static void ate(Titan *t);
int titans_notice(void *o, int what)
{
    V3 head;
    if (what != NOTICED && what != KILLED) return 1;
    if (telling || !il2_alive(o) || mountain_is(o)) return 1;
    Titan *t = known(o);
    if (!t) return 1;
    if (what == KILLED) { ate(t); return 1; }
    if (!my_head(&head, 0)) return 1;
    place(t);
    float far = vdist(t->feet, head);
    if (sees(t, head)) { t->chased = 1; return 1; }
    t->wait = fmaxf(t->wait, far);                           // it can't see me yet: as soon as it can, it notices me
    return 0;
}

static void wait_tick(void)
{
    V3 head;
    if (!my_head(&head, 0)) return;
    for (int i = 0; i < MANY; i++) {
        Titan *t = &all[i];
        if (!t->o || !il2_alive(t->o)) continue;
        void *q = quarry(t);
        int busy = q != 0;
        if (t->chased && busy && after_me(q, head)) t->chased = 2;                // it really comes: the game needs a moment for that
        if (t->chased == 2 && !busy && kinds[t->kind].quarry && t->wait <= 0) {       // it lost me, but I am still near
            t->chased = 0;
            place(t);
            float far = vdist(t->feet, head);
            if (far < 70) t->wait = far;
        }
        if (t->wait <= 0) continue;
        place(t);
        if ((busy && after_me(q, head)) || vdist(t->feet, head) > t->wait * 1.15f + 6) { t->wait = 0; continue; }
        if (busy || dead_or_grabbed() || !sees(t, head)) continue;
        t->wait = 0;
        t->chased = 1;
        int what = NOTICED;
        void *a[] = { &what };
        telling = 1;
        il2_call(kinds[t->kind].notice, t->o, a);
        telling = 0;
    }
}

// ---- losing: this runs on the host, who moves the titans ----

static void chase_tick(void)
{
    double now = now_s();
    V3 heads[25];
    int n = 0;
    if (my_head(&heads[0], 0)) n = 1;
    for (int i = 0; i < people_n && n < 25; i++) if (people[i].seen && !people[i].mine) heads[n++] = people[i].head;
    for (int i = 0; i < MANY; i++) {
        Titan *t = &all[i];
        if (!t->o || mountain_is(t->o)) continue;
        const Kind *k = &kinds[t->kind];
        void *q = quarry(t), *ag = agent_of(t);
        V3 goal;
        if (k->quarry) { if (!q) { t->seen = 0; continue; } int i_ = owner(q); goal = i_ < 0 ? game_pos(q) : people[i_].mine && n ? heads[0] : people[i_].head; }
        else { void *d = ag ? il2_call(m_dest, ag, 0) : 0; if (!d) continue; goal = UNBOX(d, V3); }
        int who = -1;
        float best = 8;
        for (int j = 0; j < n; j++) { float d = hypotf(heads[j].x - goal.x, heads[j].z - goal.z); if (d < best) { best = d; who = j; } }
        if (who < 0) { if (!k->quarry) t->seen = 0; continue; }      // it does not go after a player
        if (!t->seen || sees(t, heads[who])) { t->seen = now; continue; }
        if (now - t->seen < FORGETS) continue;
        t->seen = now - FORGETS + 3;
        if (k->quarry) { if (in_room) photon_rpc(t->o, k->crawler ? "CrawlLoseAggro_RPC" : "LoseAggro_RPC", 0, 0, 0); continue; }
        void *path = k->path && k->target ? il2_ref(t->o, k->path) : 0;       // alone: back to where it was going
        if (!il2_alive(path)) continue;
        il2_set(t->o, k->target, path);
        place(t);
        t->wait = fminf(vdist(t->feet, heads[who]), 70);
    }
}

// ---- no new titans while there is a boss ----

int titans_held(void) { return held || alone; }
static int boss_here(void)
{
    if (frost_here()) return 1;
    void *pm = game_player();                                // the game's own
    int theirs = 0;
    for (int i = 0; i < 3 && pm; i++) { void *g = f_theirs[i] ? il2_ref(pm, f_theirs[i]) : 0; theirs += il2_alive(g) && yes(il2_call(m_active, g, 0)); }
    if (theirs > theirs_was) boss_since = now_s();            // one more: it has its own five minutes
    theirs_was = theirs;
    if (!theirs) return 0;
    return now_s() - boss_since < 330;                       // they leave after five minutes. One that is left over must not stop everything for good
}
/// Alone the game makes a new one after every kill. Those of a boss fight come afterwards.
static void (*old_more)(void *, void *);
static void on_more(void *self, void *m) { if (alone && !in_room) { missed++; return; } old_more(self, m); }
static void on_late(void *self, void *m);
static void (*old_late)(void *, void *);
int titans_start(void) { return hook(il2_class("", "Scoring"), "SpawnNewTitan", 0, on_more, &old_more) + hook(il2_class("", "GrapplingHook"), "LateUpdate", 0, on_late, &old_late); }      // the second one runs when the game has moved everything
static void alone_tick(void)
{
    alone = !in_room && game_player() && boss_here();
    if (in_room) missed = 0;
    if (alone || missed <= 0) return;
    missed--;
    void *a[] = { t_scoring }, *arr = t_scoring ? il2_call(m_objects, 0, a) : 0, *o = il2_count(arr) ? il2_items(arr)[0] : 0;
    if (il2_alive(o) && il2_int(o, f_now1) < il2_int(o, f_max1)) il2_call(m_more, o, 0);
}
static void hold_tick(void)
{
    alone_tick();
    void *o = il2_held(h_spawner);
    if (!f_max || !m_objects || !t_spawner) return;
    if (!in_room || !am_host || !boss_here()) {
        if (held && il2_alive(o)) il2_set(o, f_max, &max_was);
        if (h_spawner) { il2_drop(h_spawner); h_spawner = 0; }
        held = 0;
        return;
    }
    if (!il2_alive(o)) {
        void *a[] = { t_spawner }, *arr = il2_call(m_objects, 0, a);
        il2_drop(h_spawner); h_spawner = 0; held = 0;
        o = il2_count(arr) ? il2_items(arr)[0] : 0;
        if (!il2_alive(o)) return;
        h_spawner = il2_hold(o);
    }
    int now = il2_int(o, f_max), none = 0;
    if (now > 0) max_was = now; else if (!held) max_was = 12;
    held = 1;
    il2_set(o, f_max, &none);
}

// ---- the Super Abnormal ----

/// One of nine, by its number in the room: so everybody has the same ones.
int titan_super(void *o)
{
    Titan *t = o && !mountain_is(o) ? known(o) : 0;
    if (!t || t->kind & 1) return 0;
    if (!t->id) t->id = t->kind == 0 ? photon_id(o) : (int)(((uintptr_t)o >> 4) % 1000000);
    uint32_t n = (uint32_t)t->id;
    for (int i = 0; i < 2; i++) { n ^= n >> 16; n *= 0x45D9F3Bu; }       // well mixed: the numbers of one host are close together
    t->super = t->id && (n ^ n >> 16) % 9 == 4;
    return t->super;
}

/// The same clock for everybody in the room.
static double clock_(void) { void *t = in_room && m_clock ? il2_call(m_clock, 0, 0) : 0; return t ? (UNBOX(t, int32_t) & 0x7fffffff) / 1000. : fmod(now_s(), 100000); }

static float size_of(const Titan *t) { void *s = il2_call(m_scale, game_transform(t->o), 0); return s ? UNBOX(s, V3).y : 2; }
static void let_go(Titan *t)
{
    void *a = agent_of(t);
    if (a && t->hands) put_bool(m_turns, a, 1);
    if (a && t->stopped) put_float(m_speed, a, fmaxf(t->speed, 2));
    t->hands = t->stopped = 0;
}
#define NO_SPEED .013f                                       // mine, not the game's: 0 or 1 is how the game itself stops one
/// It stands still. The game can't stop one on the Quest, but it can make it go at no speed at all.
static void halt(Titan *t)
{
    void *a = agent_of(t), *s = t->stopped ? 0 : il2_call(m_get_speed, a, 0);
    if (s) t->speed = UNBOX(s, float);
    t->stopped = 1;
    put_float(m_speed, a, NO_SPEED);
}
static void put_at(Titan *t, V3 p) { void *a = agent_of(t), *b[] = { &p }; if (a) il2_call(m_put, a, b); }
static void hands(Titan *t) { if (!t->hands) put_bool(m_turns, agent_of(t), 0); t->hands = 1; }
static void turn_to(Titan *t, Q4 q) { void *a[] = { &q }; il2_call(m_set_turn, game_transform(t->o), a); }
static void act(Titan *t, float dt)
{
    double now = now_s();
    void *a = agent_of(t), *tr = game_transform(t->o);
    const Kind *k = &kinds[t->kind];
    if (!a || !tr) return;
    if (now - t->born < 6 || !yes(il2_call(m_on, a, 0))) { let_go(t); t->off = 1; return; }      // the game sets it up first; and while it jumps or eats it is left alone
    if (t->dance > 0) {
        if (now > t->dance) { t->dance = 0; game_place(tr, t->at, qturn(0, t->yaw, 0)); put_at(t, t->at); put_bool(m_follows, a, 1); let_go(t); return; }
        if (t->off) { t->at = game_pos(tr); t->yaw = yaw_of(game_forward(tr)); }      // it goes on where it is now
        t->off = 0;
        float left = (float)(t->dance - now), beat = (DANCE - left) * PI / .44f, size = size_of(t), soft = clamp01(left / .4f);
        halt(t); hands(t);
        put_bool(m_follows, a, 0);                           // its body is mine now
        put_at(t, t->at);
        Q4 way = qturn(0, t->yaw, 0);
        game_place(tr, vadd(t->at, qrot(way, (V3){ sinf(beat * .25f) * .5f * size * soft, 0, 0 })), qturn(0, t->yaw + (sinf(beat * .25f) * 50 + (left < 1.8f && left > .6f ? (1.8f - left) / 1.2f * 720 : 0)) * soft, 0));
        return;
    }
    t->off = 0;
    if (!t->fast && k->walk && k->run) {                     // much faster than the others
        t->fast = 1;
        t->run = fmaxf(get_float(t->o, k->run, 5), 3) * 1.6f;
        float walk = get_float(t->o, k->walk, 2) * 1.8f;
        il2_set(t->o, k->run, &t->run);
        il2_set(t->o, k->walk, &walk);
        put_float(m_angular, a, 160);
    }
    void *s = il2_call(m_get_speed, a, 0);
    float going = s ? UNBOX(s, float) : 5;
    if (going <= 1.5f && fabsf(going - NO_SPEED) > .001f) { t->stopped = 0; let_go(t); t->mode = -1; return; }      // it kneels, eats or can't see
    float in;
    int mode = crazy_mode(t->id, clock_(), &in);
    if (mode != t->mode) {                                   // something else, just like that
        let_go(t);
        t->mode = mode;
        t->side = rand() % 2 ? -1 : 1;
        if (mode == C_SPRINT || mode == C_SPIN || mode == C_GALLOP) sfx("giggle", eyes(t), 1, 20, 1.35f);
    }
    V3 way = t->going;
    float mine = yaw_of(game_forward(tr)), ahead = way.x * way.x + way.z * way.z > .5f ? yaw_of(way) : mine, want = mine;
    if (mode != C_FREEZE) put_float(m_speed, a, t->run * (mode == C_SPRINT ? 2 : mode == C_GALLOP ? 1.6f : mode == C_PUPPET || mode == C_CLUTCH ? .75f : 1));
    switch (mode) {
    case C_FREEZE: halt(t); break;                           // stops dead and shivers
    case C_SPIN: hands(t); want = mine + t->side * 640 * dt; break;                                                  // spins on while it runs
    case C_BACK: hands(t); want = mine + clampf(angle_to(mine, ahead + 180), -520 * dt, 520 * dt); break;            // backwards
    case C_CRAB: hands(t); want = mine + clampf(angle_to(mine, ahead + 90 * t->side), -520 * dt, 520 * dt); break;   // sideways
    case C_DRUNK: { V3 by = vmul(qrot(qturn(0, ahead, 0), (V3){ 1, 0, 0 }), sinf((float)fmod(now, 1000) * 2.3f) * t->run * .8f * dt); void *q = il2_call(m_next, a, 0); if (q) put_at(t, vadd(UNBOX(q, V3), by)); break; }      // from side to side
    }
    if (want != mine) turn_to(t, qturn(0, want, 0));
}

/// Its body is its own again.
static void wake(Titan *t) { if (t->dance > 0) { put_at(t, game_pos(game_transform(t->o))); put_bool(m_follows, agent_of(t), 1); } t->dance = 0; let_go(t); }

static void super_tick(float dt)
{
    double now = now_s();
    V3 head;
    int have = my_head(&head, 0);
    for (int i = 0; i < MANY; i++) {
        Titan *t = &all[i];
        if (!t->o || !t->super || !il2_alive(t->o)) continue;
        if (mountain_is(t->o)) { wake(t); t->super = 0; continue; }      // that is only known a moment later
        place(t);
        float far = have ? vdist(head, t->feet) : 1e9f;
        if (far < 130 && now > t->next_laugh) { t->next_laugh = now + rnd(5, 11); sfx("giggle", eyes(t), 1, 16, rnd(.75f, 1.25f)); }
        if (!t->told && far < 95 && sees(t, head)) { t->told = 1; tell("SUPER ABNORMAL! It is completely mad"); }
        if (moving_me()) act(t, dt); else if (t->stopped || t->hands || t->dance > 0) wake(t);      // I am not the host any more
    }
}

// ---- its body: everybody works it out, after the game has moved it ----

static Q4 qinv(Q4 q) { return (Q4){ -q.x, -q.y, -q.z, q.w }; }
static Q4 qmix(Q4 a, Q4 b, float k)
{
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w, s = d < 0 ? -1 : 1, w = 1 - k;
    Q4 q = { a.x * w + b.x * k * s, a.y * w + b.y * k * s, a.z * w + b.z * k * s, a.w * w + b.w * k * s };
    float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return l > 1e-6f ? (Q4){ q.x / l, q.y / l, q.z / l, q.w / l } : b;
}
static Q4 qfrom(V3 a, V3 b)                                  // turns one direction into the other
{
    a = vunit(a); b = vunit(b);
    float d = vdot(a, b);
    if (d < -.9999f) { V3 x = fabsf(a.x) < .9f ? vunit(vcross((V3){ 1, 0, 0 }, a)) : vunit(vcross((V3){ 0, 1, 0 }, a)); return (Q4){ x.x, x.y, x.z, 0 }; }
    V3 c = vcross(a, b);
    float w = 1 + d, l = sqrtf(vdot(c, c) + w * w);
    return (Q4){ c.x / l, c.y / l, c.z / l, w / l };
}
/// Which way a part of the body looks, by three or four places on it that never move against each other.
static Q4 frame_(V3 left, V3 right, V3 low, V3 high)
{
    V3 y = vunit(vsub(high, low)), z = vunit(vcross(vsub(right, left), y)), x = vcross(y, z);
    float t = x.x + y.y + z.z, s;
    if (t > 0) { s = sqrtf(t + 1) * 2; return (Q4){ (y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, s / 4 }; }
    if (x.x > y.y && x.x > z.z) { s = sqrtf(1 + x.x - y.y - z.z) * 2; return (Q4){ s / 4, (x.y + y.x) / s, (z.x + x.z) / s, (y.z - z.y) / s }; }
    if (y.y > z.z) { s = sqrtf(1 + y.y - x.x - z.z) * 2; return (Q4){ (x.y + y.x) / s, s / 4, (y.z + z.y) / s, (z.x - x.z) / s }; }
    s = sqrtf(1 + z.z - x.x - y.y) * 2;
    return (Q4){ (z.x + x.z) / s, (y.z + z.y) / s, s / 4, (x.y - y.x) / s };
}

enum { HIPS, SPINE, SPINE1, SPINE2, NECK, HEAD, ARM, FOREARM, HAND, UPLEG = 12, LEG, FOOT, TOE = 18, SHOULDER = 20 };       // arms and legs: left, and three further on the right one
static const char *const bone_names[BONES] = { "Hips", "Spine", "Spine1", "Spine2", "Neck", "Head", "LeftArm", "LeftForeArm", "LeftHand", "RightArm", "RightForeArm", "RightHand",
    "LeftUpLeg", "LeftLeg", "LeftFoot", "RightUpLeg", "RightLeg", "RightFoot", "LeftToeBase", "RightToeBase", "LeftShoulder", "RightShoulder" };
static void *bone(const Titan *t, int i) { return t->bone[i] ? il2_held(t->bone[i]) : 0; }
static V3 bat(const Titan *t, int i) { return game_pos(bone(t, i)); }
static Q4 get_q(void *m, void *tr) { void *r = il2_call(m, tr, 0); return r ? UNBOX(r, Q4) : (Q4){ 0, 0, 0, 1 }; }
static void put_q(void *m, void *tr, Q4 q) { void *a[] = { &q }; il2_call(m, tr, a); }
static int same(const void *a, const void *b, int n) { const float *x = a, *y = b; for (int i = 0; i < n; i++) if (fabsf(x[i] - y[i]) > 1e-5f) return 0; return 1; }

static int find_bones(Titan *t)                              // 1 it has them all
{
    if (t->dressed) return t->dressed > 0;
    t->dressed = -1;
    unsigned char yes_ = 1;
    void *go = il2_call(m_go, t->o, 0), *a[] = { t_tr, &yes_ }, *arr = il2_alive(go) ? il2_call(m_children, go, a) : 0;
    uint32_t keep = arr ? il2_hold(arr) : 0;
    for (int i = 0; i < il2_count(arr); i++) {
        void *b = il2_items(arr)[i], *name = il2_alive(b) ? il2_call(m_name, b, 0) : 0;
        char s[60];
        for (int k = 0; k < BONES && name; k++) {
            if (t->bone[k]) continue;
            snprintf(s, sizeof s, "mixamorig:%s", bone_names[k]);
            if (il2_text_is(name, s)) { t->bone[k] = il2_hold(b); break; }
        }
    }
    il2_drop(keep);
    for (int i = 0; i < 18; i++) if (!il2_alive(bone(t, i))) { static int told; if (!told++) say("titans have no %s: Super Abnormals move like the others", bone_names[i]); for (int k = 0; k < BONES; k++) { il2_drop(t->bone[k]); t->bone[k] = 0; } return 0; }
    int sh = t->bone[SHOULDER] && t->bone[SHOULDER + 1] ? SHOULDER : ARM;
    float floor_ = game_pos(game_transform(t->o)).y;
    t->hips_rest = qmul(qinv(frame_(bat(t, UPLEG), bat(t, UPLEG + 3), bat(t, HIPS), bat(t, SPINE))), get_q(m_get_turn, bone(t, HIPS)));
    t->chest_rest = qmul(qinv(frame_(bat(t, sh), bat(t, sh == ARM ? ARM + 3 : SHOULDER + 1), bat(t, SPINE2), bat(t, NECK))), get_q(m_get_turn, bone(t, SPINE2)));
    t->high = fmaxf(.5f, bat(t, HIPS).y - floor_);
    t->foot = fminf(bat(t, FOOT).y, bat(t, FOOT + 3).y) - floor_;
    t->dressed = 1;
    return 1;
}

static void set_bone(Titan *t, int i, Q4 to, float k) { void *b = bone(t, i); if (il2_alive(b)) put_q(m_set_turn, b, k > .999f ? to : qmix(get_q(m_get_turn, b), to, k)); }
static void aim_bone(Titan *t, int i, int child, V3 to, float k) { if (t->bone[child] && t->bone[i]) set_bone(t, i, qmul(qfrom(vsub(bat(t, child), bat(t, i)), to), get_q(m_get_turn, bone(t, i))), k); }
static Q4 turned(V3 a) { return qturn(a.x, a.y, a.z); }

static void put_body(Titan *t, const Crazy *c, float k, float arms)
{
    for (int i = 0; i < 20; i++) {                           // when the game did not move a bone since last time: from where it was, not from where I put it
        void *b = bone(t, i);
        if (!b) continue;
        Q4 q = get_q(m_get_local, b);
        if (t->began && same(&q, &t->wrote[i], 4)) put_q(m_set_local, b, t->was[i]); else t->was[i] = q;
    }
    void *hips = bone(t, HIPS), *p = il2_call(m_lpos, hips, 0), *a[] = { &t->hips_was };
    V3 at = p ? UNBOX(p, V3) : (V3){ 0, 0, 0 };
    if (t->began && same(&at, &t->hips_wrote, 3)) il2_call(m_set_lpos, hips, a); else t->hips_was = at;
    void *root = game_transform(t->o);
    float floor_ = game_pos(root).y, stands = fminf(bat(t, FOOT).y, bat(t, FOOT + 3).y) - floor_;
    if (stands < t->high) t->foot = lerpf(t->foot, stands, .1f);
    Q4 q = qturn(0, yaw_of(game_forward(root)), 0);
    set_bone(t, HIPS, qmul(qmul(q, turned(c->hips)), t->hips_rest), k);
    set_bone(t, SPINE, qmul(qmul(q, turned(vlerp(c->hips, c->chest, .33f))), t->chest_rest), k);
    set_bone(t, SPINE1, qmul(qmul(q, turned(vlerp(c->hips, c->chest, .67f))), t->chest_rest), k);
    set_bone(t, SPINE2, qmul(qmul(q, turned(c->chest)), t->chest_rest), k);
    set_bone(t, NECK, qmul(qmul(q, turned(vlerp(c->chest, c->head, .45f))), t->chest_rest), k);
    set_bone(t, HEAD, qmul(qmul(q, turned(c->head)), t->chest_rest), k);
    V3 toes = qrot(qmul(q, qturn(0, c->hips.y, 0)), (V3){ 0, -.3f, 1 });
    for (int i = 0; i < 2; i++) {
        int r = ARM + i * 3, l = UPLEG + i * 3;
        aim_bone(t, r, r + 1, qrot(q, c->arm[i][0]), arms); aim_bone(t, r + 1, r + 2, qrot(q, c->arm[i][1]), arms);
        aim_bone(t, l, l + 1, qrot(q, c->leg[i][0]), k); aim_bone(t, l + 1, l + 2, qrot(q, c->leg[i][1]), k); aim_bone(t, l + 2, TOE + i, toes, k * .8f);
    }
    float low = fminf(fminf(bat(t, FOOT).y, bat(t, FOOT + 3).y), fminf(bat(t, HAND).y, bat(t, HAND + 3).y));
    V3 up = vup(bat(t, HIPS), (floor_ + t->foot - low) * k);                                                         // something of it always stands on the ground
    game_place(hips, up, get_q(m_get_turn, hips));
    for (int i = 0; i < 20; i++) if (t->bone[i]) t->wrote[i] = get_q(m_get_local, bone(t, i));
    p = il2_call(m_lpos, hips, 0);
    if (p) t->hips_wrote = UNBOX(p, V3);
    t->began = 1;
}

/// The game turns its head and its arms towards you after everything else. Not while it is mad.
static void looks(Titan *t, int off)
{
    if (off == t->no_looks) return;
    t->no_looks = off;
    for (int i = 0; i < 3; i++) {
        void *l = kinds[t->kind].looks[i] ? il2_ref(t->o, kinds[t->kind].looks[i]) : 0;
        if (!il2_alive(l)) continue;
        if (off) { t->looked_off[i] = yes(il2_call(m_on, l, 0)); if (t->looked_off[i]) put_bool(m_enable, l, 0); }
        else if (t->looked_off[i]) put_bool(m_enable, l, 1);
    }
}

void titans_late(void)
{
    static double last;
    double now = now_s();
    float dt = clampf((float)(now - last), .001f, .1f);
    last = now;
    V3 head;
    if (!game_player() || !my_head(&head, 0)) return;
    for (int i = 0; i < MANY; i++) {
        Titan *t = &all[i];
        const Kind *k = &kinds[t->kind];
        if (!t->o || !t->super || !il2_alive(t->o) || mountain_is(t->o)) continue;
        V3 at = game_pos(game_transform(t->o));
        float moved = hypotf(at.x - t->last.x, at.z - t->last.z), far = vdist(at, head);
        t->last = at;
        if (now - t->born < 5 || far > 180 || !find_bones(t)) continue;
        int busy = 0, dances = now < t->danced, grabs = far < t->high * 2.3f || il2_bool(t->o, k->attack);       // so its hands still find you
        for (int j = 0; j < 5; j++) busy |= il2_bool(t->o, k->calm[j]);                                              // it eats, holds somebody, kneels or can't see: that is the game's
        t->mad += clampf((busy && !dances ? 0 : 1) - t->mad, -dt * 4, dt * 4);
        t->arms += clampf((grabs && !dances ? .25f : 1) - t->arms, -dt * 4, dt * 4);
        looks(t, t->mad > .5f && t->arms > .5f);
        if (t->mad <= 0) continue;
        if (moved < t->high * 2) t->walked = fmodf(t->walked + fmaxf(moved * 2 * PI / (2.6f * t->high), dt * 2), 200 * PI);
        Crazy c;
        if (dances) c = crazy_pose(C_DANCE, DANCE - (float)(t->danced - now), t->walked);
        else {
            double clock = clock_();
            float in, was;
            int mode = crazy_mode(t->id, clock, &in);
            c = crazy_pose(mode, in, t->walked);
            if (in < .3f) { Crazy b = crazy_pose(crazy_mode(t->id, clock - in - .01, &was), in + (float)CRAZY_SLOT, t->walked); c = crazy_mix(&b, &c, smooth(in / .3f)); }
        }
        put_body(t, &c, t->mad, t->mad * t->arms);
    }
}
static void on_late(void *self, void *m) { old_late(self, m); titans_late(); }

// ---- how fast they turn: bosses turn like a normal one ----

static float normal_turn = 60;
float boss_turn(void) { return normal_turn * (bosses_hard() ? 2.2f : 1); }      // degrees a second. Hard bosses are quicker
static void turn_tick(void)
{
    float sum = 0;
    int n = 0;
    for (int i = 0; i < MANY; i++) {
        if (!all[i].o || all[i].kind || all[i].super || !il2_alive(all[i].o) || mountain_is(all[i].o)) continue;
        float v = get_float(all[i].o, kinds[0].turn, 0);
        if (v > 5 && v < 720) { sum += v; n++; }
    }
    if (n) normal_turn = clampf(sum / n, 15, 240);
}

// ---- it has killed somebody ----

static void dance(Titan *t)
{
    if (!t->super || t->dance > 0 || now_s() < t->danced) return;
    t->danced = now_s() + DANCE;
    let_go(t);
    place(t);
    t->at = t->feet; t->yaw = yaw_of(game_forward(game_transform(t->o)));
    t->next_laugh = now_s() + 1.5;
    tell("The Super Abnormal dances!");
    if (moving_me()) t->dance = now_s() + DANCE;
}
static void ate(Titan *t)                                    // it has killed me
{
    static double next;
    if (!titan_super(t->o) || now_s() < next) return;
    next = now_s() + 3;                                      // I only die once
    if (rand() % 10 > 5) return;
    if (in_room && t->id) net_msg(1, 0, "superdance", "i", t->id);
    dance(t);
}
int titans_message(int from, void **d, int n)
{
    if (!il2_text_is(d[0], "superdance")) return 0;
    if (n < 2 || !il2_is(d[1], "Int32") || !net_allowed(from, NET_DANCE, 5)) return 1;
    int id = UNBOX(d[1], int32_t);
    for (int i = 0; i < MANY; i++) if (all[i].o && all[i].kind == 0 && all[i].id == id && il2_alive(all[i].o) && titan_super(all[i].o)) dance(&all[i]);
    return 1;
}

// ---- every frame ----

void titans_tick(float dt)
{
    static double next_wait, next_hold, next_look;
    double now = now_s();
    if (now > next_hold) { next_hold = now + .5; hold_tick(); }
    if (now > next_look) {
        void *t[MANY];
        next_look = now + .5;
        int n = game_titans(t, MANY);                        // alive ones
        for (int i = 0; i < MANY; i++) {
            int there = 0;
            for (int j = 0; j < n && all[i].o; j++) there |= t[j] == all[i].o;
            if (!all[i].o || there) continue;
            if (il2_alive(all[i].o) && all[i].dance > 0 && !all[i].off) game_place(game_transform(all[i].o), all[i].at, qturn(0, all[i].yaw, 0));      // it falls on the ground, and stays there
            lose(&all[i]);
        }
        for (int i = 0; i < n; i++) { Titan *q = known(t[i]); if (q) { place(q); titan_super(t[i]); } }
        turn_tick();
        if (moving_me()) chase_tick();
    }
    super_tick(dt > .1f ? .1f : dt);
    if (now > next_wait) { next_wait = now + .25; wait_tick(); }
}
