// The Female Titan never gets stuck on her way.
// She walks after a marker that goes along a fixed line, 15 metres at a time, but only while she is close to it. In Training and Utgard a part of that line is so far from
// where she can walk that she stops too far away: the marker waits for her, she waits for the marker. Here the marker goes on by itself when she has stopped.
// She also stood still for ever when the player she was after left the server, and when the host left. Only the host's game moves her. The same as Female.cs of the PC mod.
// The one that happened most: when she gives up on a player she makes HERSELF her target for three seconds. If somebody comes near at that moment, the game never takes that back:
// she is her own target for ever and stands still, mostly at the place where players start.
#include "female.h"
#include "game.h"
#include "il2.h"
#include "models.h"
#include "players.h"
#include "progress.h"
#include "vec.h"
#include "world.h"
#include <math.h>

typedef struct { uint32_t o; V3 at; double since, seen, self; } Her;
typedef struct { void *type, *agent, *target, *follower, *dead, *attacking, *close, *falls, *object, *m_spawn, *m_loop, *m_zone; } Kind;
static Her all[4];
static Kind kind[2];
static void *m_go, *m_get, *m_on, *m_start, *m_path, *m_point, *t_follow, *t_agent, *f_path, *f_gone, *m_speed;
static double next;

void female_init(void)
{
    static const char *const names[] = { "FemaleControllerMulti", "FemaleTitanController" };
    for (int i = 0; i < 2; i++) {
        void *k = il2_class("", names[i]);
        kind[i] = (Kind){ k ? il2_held(il2_hold(il2_type(k))) : 0, il2_field(k, "agent"), il2_field(k, "target"), il2_field(k, "follower"), il2_field(k, "dead"), il2_field(k, "attacking"), il2_field(k, "upClose"), il2_field(k, "fleeTransition"),
            i ? 0 : il2_field(k, "followerObject"), i ? 0 : il2_method(k, "InitialSpawn", 0, 0), il2_method(k, "SetDestinationCR", 0, 0), i ? 0 : il2_method(k, "TriggerZone_RPC", 3, 0) };
    }
    void *go = il2_class("UnityEngine", "GameObject"), *f = il2_class("", "FemaleTitanFollower"), *ag = il2_class("UnityEngine.AI", "NavMeshAgent");
    m_go = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0);
    m_get = il2_method(go, "GetComponent", 1, "Type"); m_on = il2_method(go, "SetActive", 1, 0);
    m_start = il2_method(il2_class("UnityEngine", "MonoBehaviour"), "StartCoroutine", 1, "IEnumerator");
    m_path = il2_method(il2_class("PathCreation", "PathCreator"), "get_path", 0, 0);
    m_point = il2_method(il2_class("PathCreation", "VertexPath"), "GetPointAtDistance", 2, 0);
    t_follow = f ? il2_held(il2_hold(il2_type(f))) : 0; t_agent = ag ? il2_held(il2_hold(il2_type(ag))) : 0;
    m_speed = il2_method(ag, "set_speed", 1, 0);
    f_path = il2_field(f, "currentPath"); f_gone = il2_field(f, "distanceTravelled");
}

static void *part_of(void *component, void *type)
{
    void *g = il2_alive(component) ? il2_call(m_go, component, 0) : 0, *a[] = { type }, *c = g && type ? il2_call(m_get, g, a) : 0;
    return il2_alive(c) ? c : 0;
}
static void lose(const Kind *k, void *o, void *agent, void *marker)
{
    float speed = 7;
    int three = 3;
    void *a[] = { &three, il2_str(""), il2_str("") }, *b[] = { &speed };
    if (k->m_zone && il2_bool(o, k->close)) il2_call(k->m_zone, o, a);       // the game's own way: she is no longer close to anybody, and everybody hears of it
    il2_set_bool(o, k->close, 0);
    il2_set_bool(o, k->attacking, 0);
    il2_set(o, k->target, marker);
    if (il2_alive(agent) && m_speed) il2_call(m_speed, agent, b);
}
static void watch(const Kind *k, void *o, double t)
{
    Her *h = 0;
    for (int i = 0; i < 4 && !h; i++) if (all[i].o && il2_held(all[i].o) == o) h = &all[i];
    V3 at = game_pos(game_transform(o));
    if (!h) {
        for (int i = 0; i < 4; i++) if (!all[i].o || !il2_alive(il2_held(all[i].o))) { il2_drop(all[i].o); all[i] = (Her){ il2_hold(o), at, t, t, 0 }; break; }
        return;
    }
    if (t - h->seen < 6 || il2_bool(o, k->dead)) { h->since = t; return; }       // she is still arriving
    void *marker = il2_ref(o, k->follower), *agent = il2_ref(o, k->agent);
    if (k->object && !il2_alive(marker)) {                   // only the host's game fills this in
        void *g = il2_ref(o, k->object);
        marker = il2_alive(g) ? go_transform(g) : 0;
    }
    if (!il2_alive(marker)) return;
    if (k->object && !il2_alive(agent)) {                    // the host left, and now it is me: nobody has told her what to do
        unsigned char yes = 1;
        void *a[] = { &yes };
        if (!(agent = part_of(o, t_agent)) || !k->m_spawn) return;
        il2_set(o, k->agent, agent); il2_set(o, k->follower, marker); il2_set(o, k->target, marker);
        il2_call(m_on, il2_ref(o, k->object), a);
        il2_call(k->m_spawn, o, 0);
        h->seen = t;
        say("Female Titan: the host left, she goes on with me");
        return;
    }
    // Her legs were cut: she falls, lies there and gets up, for up to 6.5 seconds. The game makes her her own target for that long and says so with this. Hands off:
    // sent on her way before she stands, she slid over the ground on her knees
    if (k->falls && il2_bool(o, k->falls)) { h->self = 0; h->at = at; h->since = t; return; }
    void *target = il2_ref(o, k->target);
    if (!il2_alive(target)) {                                // the player she was after has left, and with him the loop that moves her has ended
        il2_set(o, k->target, marker);
        il2_set_bool(o, k->close, 0);
        if (k->m_zone) {
            int six = 6;
            void *a[] = { &six, il2_str(""), il2_str("") };
            il2_set_bool(o, k->attacking, 1);
            il2_call(k->m_zone, o, a);                       // the game's own way to lose him
        }
        il2_set_bool(o, k->attacking, 0);
        void *loop = k->m_loop ? il2_call(k->m_loop, o, 0) : 0, *b[] = { loop };
        if (loop && m_start) il2_call(m_start, o, b);
        h->since = t;
        say("Female Titan: the player she was after is gone, she goes back to her way");
        return;
    }
    if (target == game_transform(o)) {                       // she waits for herself. The game does that for three seconds, longer is the mistake
        if (h->self <= 0) h->self = t;
        if (t - h->self < 4) return;
        lose(k, o, agent, marker);
        h->self = 0; h->at = at; h->since = t;
        say("Female Titan: at %.0f %.0f she was waiting for herself, she goes back to her way", at.x, at.z);
        return;
    }
    h->self = 0;
    if (vdist(at, h->at) > 3) { h->at = at; h->since = t; return; }
    if (target != marker) {                                  // she wants a player she can't get to, or who is long gone
        V3 to = game_pos(target);
        to.y = at.y;
        if (vdist(to, at) < 25 || t - h->since < 8) return;
        lose(k, o, agent, marker);
        h->since = t;
        say("Female Titan: at %.0f %.0f she can't get to the player she is after, she goes back to her way", at.x, at.z);
        return;
    }
    if (t - h->since < 2) return;
    void *f = part_of(marker, t_follow), *creator = f ? il2_ref(f, f_path) : 0, *path = il2_alive(creator) ? il2_call(m_path, creator, 0) : 0;
    if (!path) return;
    float gone = 0;
    int loop = 0;
    il2_get(f, f_gone, &gone);
    gone += 15;
    void *a[] = { &gone, &loop }, *p = il2_call(m_point, path, a);
    if (!p) return;
    V3 to = UNBOX(p, V3), was = game_pos(marker);
    say("Female Titan: stopped at %.0f %.0f, her marker at %.0f %.0f is out of reach. It goes on", at.x, at.z, was.x, was.z);
    il2_set(f, f_gone, &gone);
    game_place(marker, to, (Q4){ 0, 0, 0, 1 });
    h->since = t - 1;                                        // still out of reach? then the next step comes soon
}

void female_tick(void)
{
    double t = now_s();
    if (t < next || !m_go || !m_get || !m_path || !m_point || !f_path || !f_gone || !t_follow) return;
    next = t + .5;
    for (int k = 0; k < 2; k++) {
        if (!kind[k].type || !kind[k].target || !kind[k].follower || !kind[k].agent || !kind[k].dead || !kind[k].attacking || !kind[k].close || (!k && !(in_room && am_host))) continue;
        void *l = all_of(kind[k].type, 1);
        uint32_t keep = l ? il2_hold(l) : 0;
        for (int i = 0; i < il2_count(l); i++) if (il2_alive(il2_items(l)[i])) watch(&kind[k], il2_items(l)[i], t);
        il2_drop(keep);
    }
}
