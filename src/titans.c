// The game's own titans. They have to see you before they come after you, and they lose you when they have not seen you for a while.
// While one of this mod's bosses is here (not with the game's own), players with this mod don't see them, and can't be seen, caught or killed by them; for everybody else they
// go on as always. The host can switch them off, all of them or only the mad ones. And one of twenty is a Super Abnormal: an abnormal that has gone mad (how it moves: crazy.c).
// The same as Titans.cs of the PC mod.
#include "elo.h"
#include "ape.h"
#include "eren.h"
#include "jaw.h"
#include "colossal.h"
#include "rod.h"
#include "ymir.h"
#include "founder.h"
#include "titans.h"
#include "smile.h"
#include "spears.h"
#include "crazy.h"
#include "frost.h"
#include "kit.h"
#include "game.h"
#include "forest.h"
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
#define DANCE (12 * CRAZY_BEAT)
#define EATS 4.6f                                            // so long it may take until somebody is in its mouth
#define CHEWS 4.2f
#define BONES 25
#define MANY 60
#define OFFS 110                                             // so many parts of one titan can be switched off

typedef struct { void *type, *agent, *target, *path, *quarry, *walk, *run, *anim, *skin, *notice, *calm[3], *grab[2], *attack, *looks[3], *turn, *dead; int multi, crawler; } Kind;
static Kind kinds[4];
static void *m_ray, *m_on, *m_get_speed, *m_speed, *m_angular, *m_turns, *m_follows, *m_dest, *m_next, *m_put, *m_set_turn, *m_get_turn, *m_get_local, *m_set_local, *m_lpos, *m_set_lpos, *m_enable, *m_children, *m_mats, *m_shape, *m_grow, *m_name, *m_go, *t_tr, *m_clock, *m_scale, *m_active, *m_objects, *m_more, *f_max1, *f_now1, *t_scoring, *t_spawner, *f_max;
static uint32_t h_spawner;

typedef struct {
    void *o; uint32_t hold;                                  // it stays where it is in memory
    int kind, id, super, fast, mode, stopped, hands, chased, dressed, no_looks, began, looked_off[3];
    float wait, run, tall, side;                             // wait: it can't see me yet, but notices me within this distance
    V3 going; float speed;                                   // which way it walks; how fast it was before it was stopped
    int off;                                                 // its feet were not its own while it danced
    double danced, seen, looked, born, dance, next_laugh, eats, ate;      // since when it holds somebody, and since when it chews
    int scary, side_, then, holds, masked, sang; float pace, set, turning;          // the one with the face; which hand; it dances afterwards; it is me it holds; how fast, and what I told the game
    Crazy now_, speed_; uint32_t mouth, teeth; V3 arm_[5], points[8]; float lift, lift_v;
    // its body
    uint32_t bone[BONES]; Q4 was[BONES], wrote[BONES], hips_rest, chest_rest; V3 hips_was, hips_wrote, last; float high, walked, stride, mad, arms;
    V3 at, feet, nape; float yaw;
    // while there is a boss: what of it I have switched off
    int plain, ghost, off_n; uint32_t off_[OFFS]; char off_kind[OFFS]; double next_ghost, next_lose;
} Titan;
static Titan all[MANY];
static int telling, max_was, held, alone, missed;      // alone, and they are switched off; so many new ones did not come because of it
static int hidden;
static void *m_gain[2];

static void ghost_init(void);
void titans_init(void)
{
    ghost_init();
    static const char *const names[] = { "TitanAI_Multi", "CrawlerAIMulti", "TitanAI", "CrawlerAI" };
    for (int i = 0; i < 4; i++) {
        void *k = il2_class("", names[i]);
        Kind *q = &kinds[i];
        static const char *const calm[5] = { "pickingUp", "kneeling", "eyesHit", "leftGrab", "rightGrab" }, *const looks[3] = { "headLook", "leftArmLook", "rightArmLook" };
        *q = (Kind){ k, il2_field(k, "agent"), il2_field(k, "target"), il2_field(k, "path"), i < 2 ? il2_field(k, "playerPosTarget") : 0, il2_field(k, "walkSpeed"), il2_field(k, "runSpeed"),
            i & 1 ? 0 : il2_field(k, "anim"), i & 1 ? 0 : il2_field(k, "titanMesh"), il2_method(k, "TriggerDetected", 1, 0), { 0 }, { 0 }, 0, { 0 }, 0, 0, i < 2, i & 1 };
        for (int j = 0; j < 5 && !(i & 1); j++) *(j < 3 ? &q->calm[j] : &q->grab[j - 3]) = il2_field(k, calm[j]);
        for (int j = 0; j < 3 && !(i & 1); j++) q->looks[j] = il2_field(k, looks[j]);
        if (!(i & 1)) { q->attack = il2_field(k, "attacking"); q->turn = il2_field(k, "turnSpeed"); }
        q->dead = il2_field(k, i < 2 ? "titanKilled" : "trigger");
    }
    void *ag = il2_class("UnityEngine.AI", "NavMeshAgent"), *tr = il2_class("UnityEngine", "Transform"), *go = il2_class("UnityEngine", "GameObject"), *sc = il2_class("", "NetworkSceneController"), *pm = il2_class("", "PlayerManager");
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32");
    m_on = il2_method(il2_class("UnityEngine", "Behaviour"), "get_enabled", 0, 0);
    m_get_speed = il2_method(ag, "get_speed", 0, 0); m_speed = il2_method(ag, "set_speed", 1, 0);
    m_angular = il2_method(ag, "set_angularSpeed", 1, 0);
    m_turns = il2_method_or(ag, "set_updateRotation", 1, "UnityEngine.AI.NavMeshAgent::set_updateRotation", IC_SETBOOL); m_follows = il2_method_or(ag, "set_updatePosition", 1, "UnityEngine.AI.NavMeshAgent::set_updatePosition", IC_SETBOOL);
    m_dest = il2_method(ag, "get_destination", 0, 0); m_next = il2_method_or(ag, "get_nextPosition", 0, "UnityEngine.AI.NavMeshAgent::get_nextPosition_Injected", IC_GETV3); m_put = il2_method_or(ag, "set_nextPosition", 1, "UnityEngine.AI.NavMeshAgent::set_nextPosition_Injected", IC_SETV3);
    m_set_turn = il2_method(tr, "set_rotation", 1, 0); m_scale = il2_method(tr, "get_lossyScale", 0, 0);
    m_active = il2_method(go, "get_activeInHierarchy", 0, 0);
    m_get_turn = il2_method(tr, "get_rotation", 0, 0);
    m_get_local = il2_method(tr, "get_localRotation", 0, 0); m_set_local = il2_method(tr, "set_localRotation", 1, 0);
    m_lpos = il2_method(tr, "get_localPosition", 0, 0); m_set_lpos = il2_method(tr, "set_localPosition", 1, 0);
    m_enable = il2_method(il2_class("UnityEngine", "Behaviour"), "set_enabled", 1, 0);
    m_children = il2_method(go, "GetComponentsInChildren", 2, "Type");
    m_mats = il2_method(il2_class("UnityEngine", "Renderer"), "get_materials", 0, 0);
    m_shape = il2_method(il2_class("UnityEngine", "SkinnedMeshRenderer"), "SetBlendShapeWeight", 2, 0);
    m_grow = il2_method(tr, "set_localScale", 1, 0);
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
    m_gain[0] = il2_method(il2_class("", "TitanAI_Multi"), "GainAggro", 0, 0); m_gain[1] = il2_method(il2_class("", "CrawlerAIMulti"), "GainAggro", 0, 0);
}

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
static void put_bool(void *m, void *o, int v) { unsigned char b = v != 0; void *a[] = { &b }; if (il2_alive(o)) il2_call(m, o, a); }
static void put_float(void *m, void *o, float v) { void *a[] = { &v }; if (il2_alive(o)) il2_call(m, o, a); }
static float get_float(void *o, void *f, float or_) { float v = or_; if (o && f) il2_get(o, f, &v); return v; }
static void *agent_of(const Titan *t) { void *a = il2_ref(t->o, kinds[t->kind].agent); return il2_alive(a) ? a : 0; }
static void *quarry(const Titan *t) { void *q = kinds[t->kind].quarry ? il2_ref(t->o, kinds[t->kind].quarry) : 0; return il2_alive(q) ? q : 0; }
static int dead_(const Titan *t) { const Kind *k = &kinds[t->kind]; return k->multi ? il2_bool(t->o, k->dead) : il2_int(t->o, k->dead) == 5; }
static int moving_me(void) { return am_host || !in_room; }   // I move the titans

static void lose(Titan *t) { for (int i = 0; i < t->off_n; i++) il2_drop(t->off_[i]); for (int i = 0; i < BONES; i++) il2_drop(t->bone[i]); il2_drop(t->mouth); il2_drop(t->teeth); il2_drop(t->hold); memset(t, 0, sizeof *t); }
static Titan *known(void *o)
{
    Titan *free_ = 0;
    for (int i = 0; i < MANY; i++) { if (all[i].o == o) return &all[i]; if (!all[i].o && !free_) free_ = &all[i]; }
    int k = 0;
    while (k < 4 && il2_class_of(o) != kinds[k].type) k++;
    if (!free_ || k == 4) return 0;
    *free_ = (Titan){ .o = o, .hold = il2_hold(o), .kind = k, .born = now_s(), .next_laugh = now_s() + rnd(8, 40), .mode = -1, .last = game_pos(game_transform(o)) };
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
/// Something solid and steep between these two places, that is no titan, no player and not the Beast Titan himself.
int titans_solid(V3 from, V3 to, V3 *at, V3 *n);
int titans_wall(V3 from, V3 to) { V3 at, n; return titans_solid(from, to, &at, &n); }
int titans_solid(V3 from, V3 to, V3 *at, V3 *n)
{
    V3 way = vsub(to, from);
    float left = vlen(way);
    int layers = -1, no_triggers = 1;
    if (left < .1f || !m_ray) return 0;
    way = vunit(way);
    for (int i = 0; i < 8 && left > .05f; i++) {
        float hit[16] = { 0 };
        void *a[] = { &from, &way, hit, &left, &layers, &no_triggers };
        if (!yes(il2_call(m_ray, 0, a))) return 0;
        V3 p = { hit[0], hit[1], hit[2] }, head;
        int no = hit[4] > .55f || frost_touches(p);      // whichever boss is here
        for (int k = 0; k < MANY && !no; k++) no = all[k].o && all[k].tall > 0 && to_line(p, all[k].feet, vup(all[k].nape, .15f * all[k].tall)) < .22f * all[k].tall;
        for (int k = 0; k < people_n && !no; k++) if ((no = people[k].seen && (head = people[k].head, 1))) no = hypotf(head.x - p.x, head.z - p.z) < 1.2f && fabsf(head.y - 1 - p.y) < 2;
        if (!no) return 1;
        left -= vdist(p, from) + .5f;
        from = vadd(p, vmul(way, .5f));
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
static int multi(void *o) { void *k = il2_class_of(o); return k == kinds[0].type || k == kinds[1].type; }
int titans_notice(void *o, int what)
{
    V3 head;
    if (hidden && (what == KILLED || what == 7 || what == 8 || (what == NOTICED && !multi(o))) && il2_alive(o) && !mountain_is(o)) return 0;      // it is not there for me: 7 and 8 are its hands
    if (what != NOTICED && what != KILLED) return 1;
    if (what == NOTICED && multi(o)) return 1;               // in a server this is the host being told about anybody: gain() has looked already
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

/// In a server: I came near one, and my game is about to tell the others that it is after me. 0 = not now.
static int gain(void *o)
{
    V3 head;
    if (telling || !il2_alive(o) || mountain_is(o)) return 1;
    if (hidden) return 0;
    Titan *t = known(o);
    if (!t || !my_head(&head, 0)) return 1;
    place(t);
    if (sees(t, head)) { t->chased = 1; return 1; }
    t->wait = fmaxf(t->wait, vdist(t->feet, head));
    return 0;
}
static void (*old_gain0)(void *, void *), (*old_gain1)(void *, void *);
static void on_gain0(void *self, void *m) { if (gain(self)) old_gain0(self, m); }
static void on_gain1(void *self, void *m) { if (gain(self)) old_gain1(self, m); }

static void wait_tick(void)
{
    V3 head;
    if (hidden) { for (int i = 0; i < MANY; i++) all[i].wait = 0; return; }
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
        if (kinds[t->kind].multi && m_gain[t->kind]) il2_call(m_gain[t->kind], t->o, 0); else il2_call(kinds[t->kind].notice, t->o, a);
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

// ---- while there is a boss, titans are not there for me: only on my own device, everybody else sees them as before ----

enum { O_LOOK, O_SOUND, O_SOLID };
static void *t_part[3], *t_zone[4], *m_is[3], *m_put_[3], *m_trigger, *m_comp, *m_body, *m_kin, *m_grav;
static void ghost_init(void)
{
    static const char *const part[3] = { "Renderer", "AudioSource", "Collider" }, *const zone[4] = { "TitanTrigger_Multi", "CrawlerTriggersMulti", "TitanTrigger", "CrawlerTriggers" };
    void *k[3], *rb = il2_class("UnityEngine", "Rigidbody");
    for (int i = 0; i < 3; i++) { k[i] = il2_class("UnityEngine", part[i]); t_part[i] = k[i] ? il2_held(il2_hold(il2_type(k[i]))) : 0; }
    for (int i = 0; i < 4; i++) { void *z = il2_class("", zone[i]); t_zone[i] = z ? il2_held(il2_hold(il2_type(z))) : 0; }
    m_is[O_LOOK] = il2_method(k[O_LOOK], "get_enabled", 0, 0); m_put_[O_LOOK] = il2_method(k[O_LOOK], "set_enabled", 1, 0);
    m_is[O_SOUND] = il2_method(il2_class("UnityEngine", "Behaviour"), "get_enabled", 0, 0); m_put_[O_SOUND] = il2_method(il2_class("UnityEngine", "Behaviour"), "set_enabled", 1, 0);
    m_is[O_SOLID] = il2_method(k[O_SOLID], "get_bounds", 0, 0); m_put_[O_SOLID] = il2_method(k[O_SOLID], "set_enabled", 1, 0);
    m_trigger = il2_method(k[O_SOLID], "get_isTrigger", 0, 0); m_body = il2_method(k[O_SOLID], "get_attachedRigidbody", 0, 0);
    m_kin = il2_method(rb, "get_isKinematic", 0, 0); m_grav = il2_method(rb, "get_useGravity", 0, 0);
    m_comp = il2_method(il2_class("UnityEngine", "Component"), "GetComponent", 1, "Type");
}
int titans_hidden(void) { return hidden; }
/// The headset's game can't say whether a collider is switched on. But one that is off has no size.
static int is_on(int k, void *c)
{
    void *r = il2_call(m_is[k], c, 0);
    if (!r || k != O_SOLID) return yes(r);
    const float *b = &UNBOX(r, float);                       // its middle, and half its size
    return b[3] > 1e-5f || b[4] > 1e-5f || b[5] > 1e-5f;
}
static void vanish(Titan *t)
{
    unsigned char all_ = 1;
    void *go = in_room ? photon_find(photon_id(t->o)) : 0;
    if (!il2_alive(go)) go = il2_call(m_go, t->o, 0);
    if (!il2_alive(go) || !m_children) return;
    uint32_t keep_go = il2_hold(go);
    for (int k = 0; k < 3; k++) {
        if (!t_part[k] || !m_is[k] || !m_put_[k]) continue;
        void *a[] = { t_part[k], &all_ }, *arr = il2_call(m_children, il2_held(keep_go), a);
        uint32_t keep = arr ? il2_hold(arr) : 0;
        for (int i = 0; i < il2_count(arr); i++) {
            void *c = il2_items(arr)[i];
            if (!il2_alive(c) || !is_on(k, c)) continue;
            if (k == O_SOLID) {
                void *z[] = { t_zone[t->kind] };
                if (t_zone[t->kind] && m_comp && m_trigger && yes(il2_call(m_trigger, c, 0)) && il2_alive(il2_call(m_comp, c, z))) continue;      // the host's zones also decide what it does to players without the mod
                void *b = m_body ? il2_call(m_body, c, 0) : 0;
                if (il2_alive(b) && m_kin && m_grav && !yes(il2_call(m_kin, b, 0)) && yes(il2_call(m_grav, b, 0))) continue;      // or it falls through the ground
            }
            int had = 0;
            for (int j = 0; j < t->off_n && !had; j++) had = il2_held(t->off_[j]) == c;
            if (!had && t->off_n == OFFS) continue;
            if (!had) { t->off_[t->off_n] = il2_hold(c); t->off_kind[t->off_n++] = (char)k; }
            put_bool(m_put_[k], c, 0);
        }
        if (keep) il2_drop(keep);
    }
    il2_drop(keep_go);
    t->ghost = 1;
}
static void come_back(Titan *t)
{
    for (int i = 0; i < t->off_n; i++) { void *c = il2_held(t->off_[i]); if (il2_alive(c)) put_bool(m_put_[(int)t->off_kind[i]], c, 1); il2_drop(t->off_[i]); }
    t->off_n = t->ghost = 0;
}
/// If it is after me, it loses me.
static void forget_me(Titan *t)
{
    const Kind *k = &kinds[t->kind];
    V3 head;
    if (now_s() < t->next_lose || !my_head(&head, 0)) return;
    if (k->quarry) {
        void *q = quarry(t);
        if (!q || !after_me(q, head)) return;
        t->next_lose = now_s() + 3;
        photon_rpc(t->o, k->crawler ? "CrawlLoseAggro_RPC" : "LoseAggro_RPC", 0, 0, 0);
        return;
    }
    void *ag = agent_of(t), *d = ag ? il2_call(m_dest, ag, 0) : 0, *path = k->path && k->target ? il2_ref(t->o, k->path) : 0;
    if (!d || !il2_alive(path) || hypotf(UNBOX(d, V3).x - head.x, UNBOX(d, V3).z - head.z) > 8) return;
    t->next_lose = now_s() + 1;
    il2_set(t->o, k->target, path);
}
static void ghost_tick(void)
{
    int want = game_player() && frost_here() && !kit_many() && !games_titans_wanted();      // with those who come with a flare the titans stay, like with the game's own bosses
    if (want && !hidden && dead_or_grabbed()) return;        // first it is over with the one that holds me
    if (!want) {
        if (!hidden) return;
        hidden = 0;
        for (int i = 0; i < MANY; i++) if (all[i].o) come_back(&all[i]);
        return;
    }
    hidden = 1;
    for (int i = 0; i < MANY; i++) {
        Titan *t = &all[i];
        if (!t->o || !il2_alive(t->o)) continue;
        if (mountain_is(t->o)) { if (t->ghost) come_back(t); continue; }      // that one is the boss
        if (now_s() > t->next_ghost) { t->next_ghost = now_s() + (t->ghost ? 2.5 : .8) + (i & 7) * .11; vanish(t); }      // again now and then: it may have got something new. Not all of them in the same picture
        forget_me(t);
    }
}

// ---- the host can switch them off ----

static int come_ = 1, mad_ = 1;
int titans_come(void) { return come_; }
int titans_mad(void) { return mad_; }
static void switch_tick(void)
{
    if (in_room && !am_host) { come_ = !room_flag("dgNoTitans"); mad_ = !room_flag("dgNoSuper"); return; }
    come_ = !pr_get("off_titans") && !elo_waiting(); mad_ = !pr_get("off_supers") && !elo_on();
    if (in_room && (room_flag("dgNoTitans") == come_ || room_flag("dgNoSuper") == mad_)) room_put("dgNoTitans", net_bool(!come_), "dgNoSuper", net_bool(!mad_));
}
static int mine_to_say(void) { if (!in_room || am_host) return 1; note("The host of the server decides that"); return 0; }
void titans_next_come(void) { if (mine_to_say()) { pr_put("off_titans", !pr_get("off_titans")); switch_tick(); } }
void titans_next_mad(void) { if (mine_to_say()) { pr_put("off_supers", !pr_get("off_supers")); switch_tick(); } }

// ---- no new titans while they are switched off ----

int titans_held(void) { return held || alone; }
/// Alone the game makes a new one after every kill. Those that did not come do so when titans are switched on again.
static void (*old_more)(void *, void *);
static void on_more(void *self, void *m) { if (alone && !in_room) { missed++; return; } old_more(self, m); }
static void on_late(void *self, void *m);
static void (*old_late)(void *, void *);
int titans_start(void) { return hook(il2_class("", "Scoring"), "SpawnNewTitan", 0, on_more, &old_more) + hook(il2_class("", "GrapplingHook"), "LateUpdate", 0, on_late, &old_late)
    + hook(il2_class("", "TitanAI_Multi"), "GainAggro", 0, on_gain0, &old_gain0) + hook(il2_class("", "CrawlerAIMulti"), "GainAggro", 0, on_gain1, &old_gain1); }      // the second one runs when the game has moved everything
static void alone_tick(void)
{
    alone = !in_room && game_player() && !come_;
    if (in_room) missed = 0;
    if (alone || missed <= 0) return;
    missed--;
    void *a[] = { t_scoring }, *arr = t_scoring ? il2_call(m_objects, 0, a) : 0, *o = il2_count(arr) ? il2_items(arr)[0] : 0;
    if (il2_alive(o) && il2_int(o, f_now1) < il2_int(o, f_max1)) il2_call(m_more, o, 0);
}
static void hold_tick(void)
{
    switch_tick();
    alone_tick();
    void *o = il2_held(h_spawner);
    if (!f_max || !m_objects || !t_spawner) return;
    if (!in_room || !am_host || come_) {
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
    if ((!mad_ && !t->super) || (!t->id && smile_could(o))) t->plain = 1;      // it stays a normal one
    if (t->plain) return 0;
    if (!t->id) t->id = t->kind == 0 ? photon_id(o) : (int)(((uintptr_t)o >> 4) % 1000000);
    uint32_t n = (uint32_t)t->id;
    for (int i = 0; i < 2; i++) { n ^= n >> 16; n *= 0x45D9F3Bu; }       // well mixed: the numbers of one host are close together
    n ^= n >> 16;
    t->super = t->id && n % 20 == 4;                         // one of twenty, and only every fifth of those has the face
    t->scary = t->super && n / 20 % 5 == 2;
    return t->super;
}

/// The same clock for everybody in the room.
static double clock_(void) { void *t = in_room && m_clock ? il2_call(m_clock, 0, 0) : 0; return t ? (UNBOX(t, int32_t) & 0x7fffffff) / 1000. : fmod(now_s(), 100000); }

static float size_of(const Titan *t) { void *s = il2_call(m_scale, game_transform(t->o), 0); return s ? UNBOX(s, V3).y : 2; }
static void let_go(Titan *t)
{
    void *a = agent_of(t);
    if (a && t->hands) put_bool(m_turns, a, 1);
    if (a && (t->stopped || t->set > 0)) {                   // it runs when it is after somebody, else it walks
        const Kind *k = &kinds[t->kind];
        put_float(m_speed, a, il2_bool(t->o, k->attack) || !k->walk ? fmaxf(t->run > 0 ? t->run : t->speed, 2) : get_float(t->o, k->walk, 2));
    }
    t->hands = t->stopped = 0; t->set = 0;
}
#define NO_SPEED .013f                                       // mine, not the game's: 0 or 1 is how the game itself stops one
/// It stands still. The game can't stop one on the Quest, but it can make it go at no speed at all.
static void halt(Titan *t)
{
    void *a = agent_of(t), *s = t->stopped ? 0 : il2_call(m_get_speed, a, 0);
    if (s) t->speed = UNBOX(s, float);
    t->stopped = 1; t->pace = t->set = 0;
    put_float(m_speed, a, NO_SPEED);
}
static void put_at(Titan *t, V3 p) { void *a = agent_of(t), *b[] = { &p }; if (a) il2_call(m_put, a, b); }
static void hands(Titan *t) { if (!t->hands) put_bool(m_turns, agent_of(t), 0); t->hands = 1; }
int titans_hands(void *o) { for (int i = 0; i < MANY; i++) if (all[i].o && all[i].o == o) return all[i].hands; return 0; }
static void turn_to(Titan *t, Q4 q) { void *a[] = { &q }; il2_call(m_set_turn, game_transform(t->o), a); }
static int eating(const Titan *t) { double n = now_s(); return (t->eats > 0 && n < t->eats + 8) || n < t->ate + CHEWS; }
static void act(Titan *t, float dt)
{
    double now = now_s();
    void *a = agent_of(t), *tr = game_transform(t->o);
    const Kind *k = &kinds[t->kind];
    if (!a || !tr) return;
    if (now - t->born < 6 || (!yes(il2_call(m_on, a, 0)) && !walk_has(t->o))) { let_go(t); t->off = 1; return; }      // the game sets it up first; and while it jumps or eats it is left alone
    if (eating(t)) {                                         // it stands still for that
        void *s = il2_call(m_get_speed, a, 0);
        hands(t);
        if (s && UNBOX(s, float) > 1.5f) halt(t);
        t->mode = -1;
        return;
    }
    if (t->dance > 0) {
        if (t->off) { t->at = game_pos(tr); t->yaw = yaw_of(game_forward(tr)); }      // it goes on where it is now
        if (now > t->dance) { t->dance = 0; game_place(tr, t->at, qturn(0, t->yaw, 0)); put_at(t, t->at); put_bool(m_follows, a, 1); let_go(t); return; }
        t->off = 0;
        float left = (float)(t->dance - now), beat = (DANCE - left) * PI / CRAZY_BEAT, size = size_of(t), soft = clamp01(left / .4f);
        halt(t); hands(t);
        put_bool(m_follows, a, 0);                           // its body is mine now
        put_at(t, t->at);
        Q4 way = qturn(0, t->yaw, 0);
        game_place(tr, vadd(t->at, qrot(way, (V3){ sinf(beat * .25f) * .5f * size * soft, 0, 0 })), qturn(0, t->yaw + (sinf(beat * .25f) * 50 + (left < 2.2f ? smooth((2.2f - left) / 1.7f) * 360 : 0)) * soft, 0));
        return;
    }
    t->off = 0;
    if (!t->fast && k->walk && k->run) {                     // a bit faster than the others
        t->fast = 1;
        t->run = fmaxf(get_float(t->o, k->run, 5), 3) * 1.25f;
        float walk = get_float(t->o, k->walk, 2) * 1.3f;
        il2_set(t->o, k->run, &t->run);
        il2_set(t->o, k->walk, &walk);
        put_float(m_angular, a, 160);
    }
    void *s = il2_call(m_get_speed, a, 0);
    float going = s ? UNBOX(s, float) : 5;
    if (going <= 1.5f && fabsf(going - NO_SPEED) > .001f && (t->set <= 0 || fabsf(going - t->set) > .001f)) { t->stopped = 0; t->set = 0; let_go(t); t->mode = -1; return; }      // it kneels, eats or can't see
    float in;
    int mode = crazy_mode(t->id, clock_(), &in);
    if (mode != t->mode) {                                   // something else
        int hold = t->mode >= 0;
        if (!hold) t->pace = going;
        if (mode == C_PLAIN) let_go(t);
        else if (t->hands && (mode == C_SPRINT || mode == C_GALLOP || mode == C_STALK || mode == C_FLAIL || mode == C_CLUTCH || mode == C_DRUNK || mode == C_PUPPET)) { put_bool(m_turns, a, 1); t->hands = 0; }
        t->mode = mode; t->turning = 0;
        t->side = rand() % 2 ? -1 : 1;
    }
    if (mode == C_PLAIN) return;                             // a titan like the others: the game's own way
    V3 way = t->going;
    float mine = yaw_of(game_forward(tr)), ahead = way.x * way.x + way.z * way.z > .5f ? yaw_of(way) : mine, want = mine, to = mine, most = 0;
    int still = mode == C_FREEZE || mode == C_STARE || mode == C_LOOM;
    float fast = still ? 0 : t->run * (mode == C_SPRINT ? 1.6f : mode == C_GALLOP ? 1.45f : mode == C_STALK ? .4f : mode == C_PUPPET || mode == C_CLUTCH || mode == C_DRUNK ? .8f : 1);
    t->pace += (fast - t->pace) * (1 - expf(-3 * dt));       // it speeds up and slows down, it never jumps from one to the other
    if (still && t->pace < .8f) halt(t);
    else { t->stopped = 0; t->set = t->pace; put_float(m_speed, a, t->pace); }
    switch (mode) {
    case C_SPIN: hands(t); want = mine + t->side * 400 * smooth(in / 1.2f) * smooth(((float)CRAZY_SLOT - in) / 1.2f) * dt; break;      // spins on while it runs
    case C_BACK: hands(t); to = ahead + 180; most = 240; break;                                                                        // backwards
    case C_CRAB: hands(t); to = ahead + 90 * t->side; most = 240; break;                                                               // sideways
    case C_STARE: case C_LOOM: { void *q = quarry(t); if (q) { V3 d = vsub(game_pos(q), t->feet); hands(t); to = yaw_of(d); most = 90; } break; }      // it turns slowly with you
    }
    if (most > 0) {
        float d = clampf(angle_to(mine, to) * 4, -most, most);
        t->turning += (d - t->turning) * (1 - expf(-6 * dt));
        want = mine + t->turning * dt;
    }
    if (want != mine) turn_to(t, qturn(0, want, 0));
}

/// Its body is its own again.
static void wake(Titan *t) { if (t->dance > 0) { put_at(t, game_pos(game_transform(t->o))); put_bool(m_follows, agent_of(t), 1); } t->dance = 0; let_go(t); }

static void dress(Titan *t);
static void mask(Titan *t);
static void dance(Titan *t);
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
        if (far < 90 && now > t->next_laugh && !hidden) { t->next_laugh = now + rnd(35, 80); sfx("giggle", eyes(t), .9f, 14, rnd(.7f, 1)); }
        if (!t->dressed && now - t->born > .8 && far < 260) dress(t);
        if (t->scary && !t->masked && t->dressed > 0) mask(t);
        if (t->then && now > t->ate + CHEWS) { t->then = 0; dance(t); }
        if (moving_me()) act(t, dt); else if (t->stopped || t->hands || t->set > 0 || t->dance > 0) wake(t);      // I am not the host any more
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

enum { HIPS, SPINE, SPINE1, SPINE2, NECK, HEAD, ARM, FOREARM, HAND, UPLEG = 12, LEG, FOOT, TOE = 18, SHOULDER = 20, GRAB = 22, JAW = 24 };       // arms and legs: left, and three further on the right one
static const char *const bone_names[BONES] = { "Hips", "Spine", "Spine1", "Spine2", "Neck", "Head", "LeftArm", "LeftForeArm", "LeftHand", "RightArm", "RightForeArm", "RightHand",
    "LeftUpLeg", "LeftLeg", "LeftFoot", "RightUpLeg", "RightLeg", "RightFoot", "LeftToeBase", "RightToeBase", "LeftShoulder", "RightShoulder", "LeftGrabPos", "RightGrabPos", "Jaw" };
static void *bone(const Titan *t, int i) { return t->bone[i] ? il2_held(t->bone[i]) : 0; }
static V3 bat(const Titan *t, int i) { return game_pos(bone(t, i)); }
static Q4 get_q(void *m, void *tr) { void *r = il2_call(m, tr, 0); return r ? UNBOX(r, Q4) : (Q4){ 0, 0, 0, 1 }; }
static void put_q(void *m, void *tr, Q4 q) { void *a[] = { &q }; il2_call(m, tr, a); }
static int same(const void *a, const void *b, int n) { const float *x = a, *y = b; for (int i = 0; i < n; i++) if (fabsf(x[i] - y[i]) > 1e-5f) return 0; return 1; }

static void put_v(void *m, void *tr, V3 v) { void *a[] = { &v }; if (il2_alive(tr)) il2_call(m, tr, a); }
static V3 get_v(void *m, void *tr) { void *r = il2_alive(tr) ? il2_call(m, tr, 0) : 0; return r ? UNBOX(r, V3) : (V3){ 0, 0, 0 }; }
static const int longer[5] = { FOREARM, FOREARM + 3, HAND, HAND + 3, HEAD };
/// Its arms and its neck are too long. The game may move them back, so this is done again and again.
static void stretch(Titan *t)
{
    const float *k = t->scary ? (const float[]){ 1.22f, 1.3f, 1.28f, 1.2f } : (const float[]){ 1.1f, 1.12f, 1.1f, 1.05f };
    for (int i = 0; i < 5; i++) put_v(m_set_lpos, bone(t, longer[i]), vmul(t->arm_[i], k[i / 2]));
    for (int i = 0; i < 2; i++) put_v(m_grow, bone(t, HAND + i * 3), (V3){ k[3], k[3], k[3] });
}
/// Finds its bones, and gives a scary one its look: pale and dead, with black hair. -1 = it is not built like the others.
static void dress(Titan *t)
{
    static const char *const nails[5] = { "Thumb4", "Index4", "Middle4", "Ring4", "Pinky4" };
    void *paint = t->scary ? paint_of(M_MADFACE) : 0, *nail = paint ? mesh_of(M_MADFACE, 'N') : 0;
    if (t->scary && !nail) { if (now_s() < t->born + 15) return; t->scary = 0; nail = 0; }      // not ready yet
    t->dressed = -1;
    unsigned char yes_ = 1;
    void *go = il2_call(m_go, t->o, 0), *a[] = { t_tr, &yes_ }, *arr = il2_alive(go) ? il2_call(m_children, go, a) : 0;
    uint32_t keep = arr ? il2_hold(arr) : 0;
    for (int i = 0; i < il2_count(arr); i++) {
        void *b = il2_items(arr)[i], *name = il2_alive(b) ? il2_call(m_name, b, 0) : 0;
        char s[60];
        if (!name) continue;
        for (int k = 0; k < BONES; k++) {
            if (t->bone[k]) continue;
            snprintf(s, sizeof s, k < GRAB ? "mixamorig:%s" : "%s", bone_names[k]);
            if (il2_text_is(name, s)) { t->bone[k] = il2_hold(b); break; }
        }
        for (int k = 0; k < 10 && nail; k++) {
            snprintf(s, sizeof s, "mixamorig:%sHand%s", k < 5 ? "Left" : "Right", nails[k % 5]);
            if (il2_text_is(name, s)) { thing("DoggoLeveling_Nail", b, (V3){ 0, 0, 0 }, nail, paint); break; }
        }
    }
    il2_drop(keep);
    for (int i = 0; i < 18; i++) if (!il2_alive(bone(t, i))) { static int told; if (!told++) say("titans have no %s: Super Abnormals move like the others", bone_names[i]); for (int k = 0; k < BONES; k++) { il2_drop(t->bone[k]); t->bone[k] = 0; } return; }
    int sh = t->bone[SHOULDER] && t->bone[SHOULDER + 1] ? SHOULDER : ARM;
    t->hips_rest = qmul(qinv(frame_(bat(t, UPLEG), bat(t, UPLEG + 3), bat(t, HIPS), bat(t, SPINE))), get_q(m_get_turn, bone(t, HIPS)));
    t->chest_rest = qmul(qinv(frame_(bat(t, sh), bat(t, sh == ARM ? ARM + 3 : SHOULDER + 1), bat(t, SPINE2), bat(t, NECK))), get_q(m_get_turn, bone(t, SPINE2)));
    t->high = fmaxf(.5f, 1.143f * (vdist(bat(t, UPLEG), bat(t, LEG)) + vdist(bat(t, LEG), bat(t, FOOT))));      // from its legs, so it may be sitting now
    for (int i = 0; i < 5; i++) t->arm_[i] = get_v(m_lpos, bone(t, longer[i]));
    t->dressed = 1;
    if (!t->scary || !t->bone[JAW]) return;                  // the others look like any titan
    void *skin = il2_ref(t->o, kinds[t->kind].skin), *mats = il2_alive(skin) && m_mats ? il2_call(m_mats, skin, 0) : 0;
    keep = mats ? il2_hold(mats) : 0;
    for (int i = 0; i < il2_count(mats); i++) { void *m = il2_items(mats)[i]; if (il2_alive(m)) { if (i == 0 && il2_count(mats) > 1) material_tint(m, .05f, .045f, .05f, 1); else material_tint(m, .5f, .59f, .63f, 1); } }
    il2_drop(keep);
    float none = 0;
    if (il2_alive(skin) && m_shape) for (int i = 0; i < 3; i++) { void *w[] = { &i, &none }; il2_call(m_shape, skin, w); }      // the face was made for this head
}
/// The face: black holes for eyes, and a mouth that is much too big.
static void mask(Titan *t)
{
    void *paint = paint_of(M_MADFACE), *head = bone(t, HEAD);
    if (!paint || !il2_alive(head) || !t->bone[JAW]) return;
    t->masked = 1;
    void *g = thing("DoggoLeveling_Face", head, (V3){ 0, 0, 0 }, mesh_of(M_MADFACE, 'h'), paint);
    g = thing("DoggoLeveling_Mouth", head, pivot_of(M_MADFACE, 'g'), mesh_of(M_MADFACE, 'g'), paint); if (g) t->mouth = il2_hold(go_transform(g));
    g = thing("DoggoLeveling_Teeth", head, pivot_of(M_MADFACE, 'f'), mesh_of(M_MADFACE, 'f'), paint); if (g) t->teeth = il2_hold(go_transform(g));
}

static void set_bone(Titan *t, int i, Q4 to, float k) { void *b = bone(t, i); if (il2_alive(b)) put_q(m_set_turn, b, k > .999f ? to : qmix(get_q(m_get_turn, b), to, k)); }
static void aim_bone(Titan *t, int i, int child, V3 to, float k) { if (t->bone[child] && t->bone[i]) set_bone(t, i, qmul(qfrom(vsub(bat(t, child), bat(t, i)), to), get_q(m_get_turn, bone(t, i))), k); }
static Q4 turned(V3 a) { return qturn(a.x, a.y, a.z); }

static void put_body(Titan *t, const Crazy *c, float k, float arms, float dt)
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
    float floor_ = game_pos(root).y, u = t->high / 4.585f;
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
    static const int parts[8] = { ARM, FOREARM, ARM + 3, FOREARM + 3, UPLEG, LEG, UPLEG + 3, LEG + 3 };
    Q4 back = qinv(q);
    for (int i = 0; i < 8; i++) {                            // no arm or leg turns faster than this, however far apart two moves are: else it could flip over
        V3 is = qrot(back, vunit(vsub(bat(t, parts[i] + 1), bat(t, parts[i]))));
        float off = acosf(clampf(vdot(is, t->points[i]), -1, 1)) * 180 / PI, most = (i < 4 ? 400 / fmaxf(arms, .2f) : 800 / fmaxf(k, .2f)) * dt;      // less so while the game moves it
        if (t->began && off > most) {
            V3 axis = vcross(t->points[i], is);
            if (vlen(axis) < 1e-3f) axis = vcross(t->points[i], fabsf(t->points[i].y) < .9f ? (V3){ 0, 1, 0 } : (V3){ 1, 0, 0 });
            axis = vmul(vunit(axis), sinf(most * PI / 360));
            is = vunit(qrot((Q4){ axis.x, axis.y, axis.z, cosf(most * PI / 360) }, t->points[i]));
            aim_bone(t, parts[i], parts[i] + 1, qrot(q, is), 1);
        }
        t->points[i] = is;
    }
    if (c->reach > .01f && t->bone[GRAB + t->side_]) {       // the hand that holds somebody
        int r = ARM + t->side_ * 3, g = GRAB + t->side_;
        float d_ = t->side_ ? 1 : -1, near_ = clamp01(c->reach), in = clamp01(c->reach - 1);
        Q4 hq = qmul(q, turned(c->head)), hy = qmul(q, qturn(0, c->head.y, 0));
        V3 head = bat(t, HEAD), show = vadd(head, qrot(hy, (V3){ d_ * .25f * u, -.25f * u, 1.75f * u })), to = vlerp(show, vadd(head, qrot(hq, (V3){ 0, .1f * u, .52f * u })), in);
        V3 S = bat(t, r), E = bat(t, r + 1), way = vsub(to, S), n = vunit(way), pole = qrot(q, (V3){ d_ * .8f, -1, -.2f });
        float l1 = vdist(S, E), l2 = vdist(E, bat(t, g)), far = clampf(vlen(way), fabsf(l1 - l2) + .01f, l1 + l2 - .01f), along = (l1 * l1 + far * far - l2 * l2) / (2 * far), off = sqrtf(fmaxf(0, l1 * l1 - along * along));
        pole = vunit(vsub(pole, vmul(n, vdot(pole, n))));
        aim_bone(t, r, r + 1, vlerp(vsub(E, S), vadd(vmul(n, along), vmul(pole, off)), near_), arms);
        E = bat(t, r + 1);
        V3 hand = vsub(bat(t, g), E);
        set_bone(t, r + 1, qmul(qfrom(hand, vlerp(hand, vsub(to, E), near_)), get_q(m_get_turn, bone(t, r + 1))), arms);
    }
    float low = fminf(fminf(bat(t, FOOT).y, bat(t, FOOT + 3).y), fminf(bat(t, HAND).y, bat(t, HAND + 3).y));
    V3 up = bat(t, HIPS), feet = game_pos(root);
    float tall = up.y - low + .08f * t->high;                // something of it always stands on the ground
    if (!t->began) { t->lift = tall; t->lift_v = 0; }
    t->lift = crazy_soft(t->lift, &t->lift_v, tall, .09f, dt);
    game_place(hips, (V3){ lerpf(up.x, feet.x, k), lerpf(up.y, floor_ + t->lift, k), lerpf(up.z, feet.z, k) }, get_q(m_get_turn, hips));
    for (int i = 0; i < 20; i++) if (t->bone[i]) t->wrote[i] = get_q(m_get_local, bone(t, i));
    p = il2_call(m_lpos, hips, 0);
    if (p) t->hips_wrote = UNBOX(p, V3);
    t->began = 1;
}

/// The game turns its head and its arms towards you after everything else. Not while it is mad.
static void jaw(Titan *t, float open)
{
    void *m = il2_held(t->mouth), *j = il2_held(t->teeth);
    if (!t->masked || !il2_alive(m) || !il2_alive(j)) return;
    V3 p = pivot_of(M_MADFACE, 'g'), q = pivot_of(M_MADFACE, 'f');
    open = clamp01(open);
    tr_local(m, vup(p, -.045f * open)); put_v(m_grow, m, (V3){ 1, .35f + 1.05f * open, 1 });
    tr_local(j, vadd(q, (V3){ 0, -.14f * open, -.01f * open }));
}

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

static void meal(Titan *t, int what);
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
        if (dead_(t)) { t->no_looks = 0; continue; }         // it falls the game's way, at once
        V3 at = game_pos(game_transform(t->o));
        float moved = hypotf(at.x - t->last.x, at.z - t->last.z), far = vdist(at, head);
        t->last = at;
        if (t->dressed <= 0 || far > 180) continue;
        stretch(t);
        for (int j = 0; j < 2; j++) if (k->grab[j] && il2_bool(t->o, k->grab[j]) && t->eats <= 0 && now > t->ate + 2) { t->holds = 1; meal(t, j); }      // it has got me
        if (t->holds && t->eats > 0 && !il2_bool(t->o, k->grab[0]) && !il2_bool(t->o, k->grab[1])) meal(t, 4);
        if (t->holds && t->eats > 0 && now > t->eats + 7) {  // its hand never got to its mouth: then it is over like this
            int killed = KILLED;
            void *b[] = { &killed };
            t->holds = 0; il2_call(k->notice, t->o, b);
        }
        if (t->eats > 0 && now > t->eats + 9) t->eats = t->holds = 0;
        if (now - t->born < 5) continue;
        float in, was;
        double clock = clock_();
        int mode = crazy_mode(t->id, clock, &in), dances = now < t->danced, holds = t->eats > 0, chews = now < t->ate + CHEWS, own = dances || holds || chews, busy = 0;
        int grabs = far < t->high * 2.3f || il2_bool(t->o, k->attack), quiet = mode == C_STARE || mode == C_STALK || mode == C_LOOM;      // so its hands still find you, and you its nape
        for (int j = 0; j < 3; j++) busy |= il2_bool(t->o, k->calm[j]);                                              // it reaches down, kneels or can't see: that is the game's
        float want = holds ? now < t->eats + EATS : own ? 1 : busy || mode == C_PLAIN ? 0 : grabs && !quiet ? .55f : 1;
        t->mad += clampf(want - t->mad, -dt, dt);
        t->arms += clampf((grabs && !own ? .25f : 1) - t->arms, -dt * 2.5f, dt * 2.5f);
        looks(t, t->mad > .5f && t->arms > .5f);
        if (moved < t->high * 2) t->stride += (moved / dt - t->stride) * (1 - expf(-8 * dt));                      // others see it move in small jerks: its legs don't
        if (t->mad <= 0) { jaw(t, .1f); t->began = 0; continue; }
        t->walked = fmodf(t->walked + fmaxf(t->stride * 2 * PI / (2.6f * t->high), 1.2f) * dt, 200 * PI);
        Crazy c;
        if (chews) c = crazy_pose(C_CHEW, (float)(now - t->ate), t->walked, t->side_);
        else if (holds) c = crazy_pose(C_EAT, (float)(now - t->eats), t->walked, t->side_);
        else if (dances) c = crazy_pose(C_DANCE, DANCE - (float)(t->danced - now), t->walked, 0);
        else {
            c = crazy_pose(mode, in, t->walked, 0);
            if (in < 1.1f) { int before = crazy_mode(t->id, clock - in - .01, &was); if (before != C_PLAIN) { Crazy b = crazy_pose(before, in + (float)CRAZY_SLOT, t->walked, 0); c = crazy_mix(&b, &c, smooth(in / 1.1f)); } }
            if (quiet && t->sang != mode && far < 70 && !hidden) { t->sang = mode; if (in < 1.5f && rand() % 3) sfx("rattle", eyes(t), 1, 14, mode == C_LOOM ? .75f : rnd(.9f, 1.1f)); }
            else if (!quiet) t->sang = 0;
        }
        if (c.look > 0) {                                    // everybody sees it look at him
            V3 d = vsub(head, bat(t, HEAD));
            float side = clampf(angle_to(yaw_of(game_forward(game_transform(t->o))), yaw_of(d)), -85, 85), down = clampf(-asinf(clampf(vunit(d).y, -1, 1)) * 180 / PI, -50, 65);
            c.head.x = lerpf(c.head.x, c.head.x * .2f + down, c.look); c.head.y = lerpf(c.head.y, side, c.look); c.chest.y += side * .25f * c.look;
        }
        if (!t->began) { t->now_ = c; memset(&t->speed_, 0, sizeof t->speed_); }
        crazy_follow(&t->now_, &t->speed_, &c, dt);
        float soft = smooth(t->mad);
        put_body(t, &t->now_, soft, soft * smooth(t->arms), dt);
        jaw(t, t->now_.jaw * soft);
    }
}
static void on_late(void *self, void *m) { old_late(self, m); titans_late(); spears_late(); }

// ---- how fast they turn: bosses turn like a normal one ----

static float normal_turn = 60;
float boss_turn(int hard) { return normal_turn * (hard ? 2.2f : 1); }      // degrees a second. Hard bosses are quicker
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
    if (moving_me()) t->dance = now_s() + DANCE;
}
/// It has got somebody (0 in its left hand, 1 in the right one), it has eaten him (2, 3 and then it dances), or it let him go (4).
static void meal_seen(Titan *t, int what)
{
    double now = now_s();
    if (!titan_super(t->o)) return;
    if (what < 2) { t->eats = now; t->side_ = what; t->danced = t->ate = 0; t->then = 0; if (t->dance > 0) wake(t); }
    else {
        if (what < 4 && t->eats > 0) { t->ate = now; t->then = what == 3; sfx("bite", eyes(t), 1, 22, .85f); }
        t->eats = 0; t->holds = 0;
    }
}
static void meal(Titan *t, int what)
{
    if (in_room && t->id) net_msg(1, 0, "supereat", "ii", t->id, what);
    meal_seen(t, what);
}
static void ate(Titan *t)                                    // it has killed me
{
    static double next;
    if (!titan_super(t->o) || now_s() < next) return;
    next = now_s() + 3;                                      // I only die once
    if (t->eats > 0) meal(t, rand() % 4 ? 2 : 3);
}
int titans_message(int from, void **d, int n)
{
    if (!il2_text_is(d[0], "supereat")) return 0;
    if (n < 3 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Int32")) return 1;
    int id = UNBOX(d[1], int32_t), what = UNBOX(d[2], int32_t);
    if (what < 0 || what > 4 || !net_allowed(from, what < 2 ? NET_DANCE : what < 4 ? NET_MEAL : NET_FREED, 1)) return 1;
    for (int i = 0; i < MANY; i++) if (all[i].o && all[i].kind == 0 && all[i].id == id && il2_alive(all[i].o)) meal_seen(&all[i], what);
    return 1;
}

// ---- every frame ----

void titans_tick(float dt)
{
    static double next_wait, next_hold, next_look, next_ghost;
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
    if (now > next_ghost) { next_ghost = now + .25; ghost_tick(); }
    super_tick(dt > .1f ? .1f : dt);
    if (now > next_wait) { next_wait = now + .25; wait_tick(); }
}
