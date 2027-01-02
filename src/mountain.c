#include "records.h"
#include "ruins.h"
#include "mountain.h"
#include "frost.h"
#include "game.h"
#include "games.h"
#include "hooks.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "titans.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>
void extra_boss_nape(V3 nape, float feet);                   // extra.c

#define NAPE 4
enum { ROCKS, ROOTS, THORNS, CALL, KNEES, KINDS };
static const float length[KINDS] = { 3.8f, 4.8f, 2.4f, 2.5f, 3.2f };
static const char *const bones[9] = { "Spine2", "Head", "LeftArm", "RightArm", "LeftForeArm", "RightForeArm", "LeftLeg", "RightLeg", "Neck" };
static const char groups_[] = "bhuveerrK";
static const int spots[9] = { -1, -1, -1, -1, 0, 1, 2, 3, NAPE };
static const V3 nape_at = { 0, .2f, -.36f };

static void *k_titan, *f_agent, *f_anim, *f_mesh, *f_walk, *f_run, *f_turn, *f_target, *m_children, *m_name, *t_tr, *t_titan, *m_child, *m_enable, *m_enabled, *m_speed, *m_get_speed, *m_angular, *m_float, *m_renabled, *m_mats, *m_colour, *f_ground, *m_find, *f_mystring, *f_myground, *m_destroy, *m_parent_go;
static int id, over, seen, placed, woke, health[5], had[5], helped[24], helped_n, last_attack = -1, crowded, gone_id, shown, attack = -1, cues, lifted[2], voice = -1;
static uint32_t h_titan, parts[9], h_hips, h_spine, h_head, h_neck, h_feet[2], bar, fill;
static float size = 8, strength = 1, yaw;
static double born, heard, died, next_slow, next_chase, next_attack, next_tell, next_eyes, gone_at, attack_at, next_bit, next_warn, next_thrown, next_mult;
static V3 place;
static const char *voice_name;
static struct { uint32_t go; double born; } bursts[40];

static void *titan(void) { void *t = il2_held(h_titan); return il2_alive(t) ? t : 0; }
static void *tr_of(uint32_t h) { void *t = il2_held(h); return il2_alive(t) ? t : 0; }
int mountain_here(void) { return id && !over && titan(); }
V3 mountain_at(void) { void *t = titan(); return t ? game_pos(game_transform(t)) : place; }
static V3 spot_at(int i);
static int most(int i) { return (int)((i == NAPE ? 10000 : 2000) * strength + .5f); }
static int roots_left(void) { int n = 0; for (int i = 0; i < NAPE; i++) n += health[i] > 0; return n; }
static float pace(void) { return woke ? .72f : .55f; }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }

void mountain_init(void)
{
    void *go = il2_class("UnityEngine", "GameObject"), *agent = il2_class("UnityEngine.AI", "NavMeshAgent"), *beh = il2_class("UnityEngine", "Behaviour"), *rend = il2_class("UnityEngine", "Renderer"), *pm = il2_class("", "PlayerManager");
    k_titan = il2_class("", "TitanAI_Multi");
    t_titan = il2_held(il2_hold(il2_type(k_titan)));
    t_tr = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "Transform"))));
    f_agent = il2_field(k_titan, "agent"); f_anim = il2_field(k_titan, "anim"); f_mesh = il2_field(k_titan, "titanMesh");
    f_walk = il2_field(k_titan, "walkSpeed"); f_run = il2_field(k_titan, "runSpeed"); f_turn = il2_field(k_titan, "turnSpeed"); f_target = il2_field(k_titan, "playerPosTarget");
    m_children = il2_method(go, "GetComponentsInChildren", 2, "Type");
    m_child = il2_method(go, "GetComponentInChildren", 2, "Type");
    m_parent_go = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0);
    m_name = il2_method(il2_class("UnityEngine", "Object"), "get_name", 0, 0);
    m_enable = il2_method(beh, "set_enabled", 1, 0);
    m_enabled = il2_method(beh, "get_enabled", 0, 0);
    m_speed = il2_method(agent, "set_speed", 1, 0);
    m_get_speed = il2_method(agent, "get_speed", 0, 0);
    m_angular = il2_method(agent, "set_angularSpeed", 1, 0);
    m_float = il2_method(il2_class("UnityEngine", "Animator"), "SetFloat", 2, "String");
    m_renabled = il2_method(rend, "get_enabled", 0, 0);
    m_mats = il2_method(rend, "get_materials", 0, 0);
    m_colour = il2_method(il2_class("UnityEngine", "Material"), "set_color", 1, 0);
    m_find = il2_method(go, "Find", 1, "String");
    f_ground = il2_field(il2_class("", "NetworkAssign"), "groundPosition");
    f_mystring = il2_field(pm, "playerString");
    f_myground = il2_field(pm, "groundPosString");
    m_destroy = il2_method(il2_class("Photon.Pun", "PhotonNetwork"), "Destroy", 1, "GameObject");
}

int mountain_is(void *t) { return id && t && (titan() ? t == titan() : photon_id(t) == id); }

// The game's own cuts do nothing to it, except in the eyes: then it stands still for a moment, like every titan.
static void (*old_strike)(void *, int, int, void *), (*old_killed)(void *, void *), (*old_killed_boss)(void *, void *);
static void on_strike(void *self, int sword, int where, void *m)
{
    if (!mountain_is(self)) { old_strike(self, sword, where, m); return; }
    if (where != 3 || over || now_s() < next_eyes) return;
    next_eyes = now_s() + 20;
    photon_rpc(self, "EyesHit_RPC", 0, 0, 0);
    tell("Its eyes! It can't see for a moment");
}
static void on_killed(void *self, void *m) { if (!mountain_is(self) || over) old_killed(self, m); }
static void on_killed_boss(void *self, void *m) { if (!mountain_is(self) || over) old_killed_boss(self, m); }
int mountain_start(void)
{
    return hook(k_titan, "SwordStrike", 2, on_strike, &old_strike) + hook(k_titan, "TitanKilled_RPC", 0, on_killed, &old_killed) + hook(k_titan, "TitanKilledByBoss_RPC", 0, on_killed_boss, &old_killed_boss);
}

static void forget(void)
{
    il2_drop(h_titan); il2_drop(h_hips); il2_drop(h_spine); il2_drop(h_head); il2_drop(h_neck); il2_drop(h_feet[0]); il2_drop(h_feet[1]);
    h_titan = h_hips = h_spine = h_head = h_neck = h_feet[0] = h_feet[1] = 0;
    for (int i = 0; i < 9; i++) drop(&parts[i]);
    il2_drop(fill);
    fill = 0;
    drop(&bar);
    id = over = helped_n = 0;
    attack = -1;
}
static void remove_it(void) { gone_id = id; gone_at = now_s(); sfx_stop(voice, voice_name); forget(); }

static void start(int view, float age)
{
    forget();
    frost_as_mountain();
    id = view;
    born = now_s() - age;
    heard = now_s();
    seen = placed = woke = shown = 0;
    last_attack = -1;
    next_slow = next_chase = next_mult = 0;
    lifted[0] = lifted[1] = 0;
}

const char *mountain_status(void)
{
    static char s[120];
    int n = roots_left();
    if (n) snprintf(s, sizeof s, "Mountain Titan: %d of 4 knots of roots left.", n);
    else snprintf(s, sizeof s, "Mountain Titan: its nape is open! %d%% health left.", (int)(health[NAPE] * 100ll / most(NAPE)));
    return s;
}

// ---- the host ----

static void tell_all(void) { next_tell = now_s() + 3; heard = now_s(); net_msg(1, 0, "mount", "iIfffb", id, health, 5, strength, now_s() - born, size, woke); }

void mountain_summon(V3 where, float turn)
{
    size = !strcmp(map_name(), "Multi_CrystalCaves") ? 4.5f : 8;
    void *go = spawn_titan("Normal", size);
    unsigned char yes = 1;
    void *a[] = { t_titan, &yes }, *t = go ? il2_call(m_child, go, a) : 0;
    int view = il2_alive(t) ? photon_id(t) : 0;
    if (!view) { note("The game refused to make a titan"); return; }
    start(view, 0);
    h_titan = il2_hold(t);
    place = where;
    yaw = turn;
    strength = frost_crowd(1);
    for (int i = 0; i < 5; i++) { health[i] = most(i); had[i] = 1; }
    next_attack = now_s() + 13;
    next_tell = 0;
    frost_announce("The Mountain Titan is waking up! Cut the roots on its elbows and knees");
}

void mountain_weaken(int percent)
{
    if (!am_host || !mountain_here()) return;
    for (int i = 0; i < 5; i++) if (health[i] > 0) { health[i] = (int)(health[i] * (100ll - percent) / 100); if (health[i] < 1) health[i] = 1; }
    tell_all();
}

void mountain_dismiss(void)
{
    if (!am_host || !id) return;
    net_msg(1, 0, "mountgone", "");
    void *go = titan() ? il2_call(m_parent_go, titan(), 0) : 0, *a[] = { go };
    remove_it();
    if (il2_alive(go)) il2_call(m_destroy, 0, a);
}

static void begin(int what) { attack = what; attack_at = now_s(); cues = 0; }
static void order(int what) { last_attack = what; net_msg(1, 0, "mountatk", "i", what); begin(what); }
static void helpers(int n, const char *kind) { if (titans_hidden()) return; void *l[12]; for (int i = 0; i < n && game_titans(l, 12) < 8; i++) spawn_titan(kind, 0); }

/// It goes after whoever is closest, with the game's own message.
static void chase(void)
{
    int best = -1;
    float near_ = 2000;
    for (int i = 0; i < people_n; i++) {
        Person *p = &people[i];
        float d = vdist(p->head, mountain_at());
        if (p->seen && p->has_mod && !in_arena(p->head) && d < near_) { near_ = d; best = i; }
    }
    if (best < 0) return;
    void *body, *ground_, *as = il2_held(people[best].h_assign);
    if (people[best].mine) { body = il2_ref(game_player(), f_mystring); ground_ = il2_ref(game_player(), f_myground); }
    else {
        void *g = il2_alive(as) ? il2_ref(as, f_ground) : 0, *go = il2_alive(as) ? il2_call(m_parent_go, as, 0) : 0;
        if (!il2_alive(g) || !il2_alive(go)) return;
        body = il2_call(m_name, go, 0);
        ground_ = il2_call(m_name, g, 0);
    }
    if (!body || !ground_) return;
    void *a[] = { body }, *b[] = { ground_ }, *goal = il2_call(m_find, 0, a);
    if (!il2_alive(goal) || !il2_alive(il2_call(m_find, 0, b)) || il2_ref(titan(), f_target) == go_transform(goal)) return;
    void *what[] = { ground_, body };
    photon_rpc(titan(), "TargetDetected_RPC", 0, what, 2);
}

static void lead(void)
{
    double now = now_s();
    void *t = titan(), *agent = il2_ref(t, f_agent), *on = il2_alive(agent) ? il2_call(m_enabled, agent, 0) : 0;
    if (!placed && on && UNBOX(on, unsigned char)) {         // the game puts new titans at a place of its own: bring it to ours
        placed = 1;
        unsigned char no = 0, yes = 1;
        void *a[] = { &no }, *b[] = { &yes };
        il2_call(m_enable, agent, a);
        game_place(game_transform(t), place, qturn(0, yaw, 0));
        il2_call(m_enable, agent, b);
    }
    if (now > next_tell) tell_all();
    if (now > next_slow) {
        next_slow = now + .4;
        float s = frost_crowd(1);
        if (fabsf(s - strength) > .01f) { for (int i = 0; i < 5; i++) if (health[i] > 0) health[i] = (int)fmaxf(1, health[i] * s / strength); strength = s; }
        if (placed && il2_alive(agent)) {
            // Long legs, slow steps: the speed that belongs to its size and to how fast it moves its legs.
            float v = 5.5f * pace() * size / 2.25f, turn = boss_turn(hard_of(1));
            void *is = il2_call(m_get_speed, agent, 0), *a[] = { &v }, *b[] = { &turn };
            il2_set(t, f_walk, &v); il2_set(t, f_run, &v); il2_set(t, f_turn, &turn);
            if (is && UNBOX(is, float) > 1.5f) { il2_call(m_speed, agent, a); il2_call(m_angular, agent, b); }      // 0 or 1 = it kneels, eats, or can't see
        }
        crowded = 0;
        void *sp = tr_of(h_spine);
        for (int i = 0; i < people_n && sp; i++) crowded |= people[i].seen && vdist(people[i].head, game_pos(sp)) < size * 1.8f;
    }
    if (now - born > 9 && now > next_chase) { next_chase = now + 1.5; chase(); }
    if (attack >= 0 || now < next_attack || !il2_alive(il2_ref(t, f_target))) return;
    int what = crowded && last_attack != THORNS && rnd(0, 1) < .65f ? THORNS : last_attack == ROCKS || (last_attack != ROOTS && rnd(0, 1) < .5f) ? ROOTS : ROCKS;
    order(what);
    next_attack = now + length[what] + (woke ? 1.2 : 3);
}

static void die(void) { over = 1; died = now_s(); attack = -1; cues = 0; memset(health, 0, sizeof health); }

static void damage(int spot, int amount, int by)
{
    if (!mountain_here() || spot < 0 || spot > NAPE || health[spot] <= 0 || (spot == NAPE && roots_left())) return;
    int known = 0;
    for (int i = 0; i < helped_n; i++) known |= helped[i] == by;
    if (!known && helped_n < 24) helped[helped_n++] = by;
    if (amount < 1) amount = 1;
    health[spot] = amount >= health[spot] ? 0 : health[spot] - amount;
    if (spot == NAPE && !woke && health[NAPE] < most(NAPE) / 2) {
        woke = 1;                                            // once
        if (health[NAPE] < most(NAPE) * 2 / 5) health[NAPE] = most(NAPE) * 2 / 5;
        health[0] = health[1] = most(0) * 3 / 4;
        tell_all();
        order(CALL);
        next_attack = now_s() + length[CALL] + .5;
        helpers(3, "Abnormal");
        frost_announce("Now it is really awake! The roots on its arms grew back");
        return;
    }
    tell_all();
    if (health[spot] > 0) return;
    if (spot < NAPE) {
        char s[60];
        int left = roots_left();
        snprintf(s, sizeof s, "A knot of roots is cut! %d left", left);
        frost_announce(left ? s : "Its nape is open! Climb up and cut it");
        if (spot > 1) { photon_rpc(titan(), "Kneel_RPC", 0, 0, 0); order(KNEES); next_attack = now_s() + 6; }           // a knee: down it goes
        if (!woke) helpers(1, "Normal");
        return;
    }
    frost_announce("The Mountain Titan is beaten!");
    net_msg(1, 0, "mountdead", "");
    die();
    photon_rpc(titan(), "TitanKilled_RPC", 0, 0, 0);         // falls, and is gone ten seconds later: all the game's own
    extra_boss_nape(spot_at(NAPE), mountain_at().y);
    pr_won_boss("mountain", "Mountain Titan");               // the reward is for every player in the server, also those who never got a cut in
    net_msg(1, 0, "mountwin", "");
}

int mountain_message(int from, int host, void **d, int n)
{
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (il2_text_is(d[0], "mounthit")) { if (am_host && IS(1, "Int32") && IS(2, "Int32") && net_few(from, NET_HITS, 4, .4)) damage(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), from); return 1; }
    if (il2_text_is(d[0], "mount")) {
        if (!host || am_host || n < 7 || !IS(1, "Int32") || !IS(2, "Int32[]") || !IS(3, "Single") || !IS(4, "Single") || !IS(5, "Single") || !IS(6, "Boolean") || il2_count(d[2]) != 5) return 1;
        int view = UNBOX(d[1], int32_t), first = view != id;
        if (view <= 0 || (view == gone_id && now_s() - gone_at < 30) || over) return 1;
        if (first) { if (id) remove_it(); start(view, clampf(UNBOX(d[4], float), 0, 3600)); placed = 1; }       // the host has put it in its place, also if I am the host later
        heard = now_s();
        strength = clampf(UNBOX(d[3], float), .5f, 20);
        size = clampf(UNBOX(d[5], float), 1, 12);
        woke = UNBOX(d[6], unsigned char) != 0;
        memcpy(health, il2_items(d[2]), sizeof health);
        if (first) for (int i = 0; i < 5; i++) had[i] = health[i] > 0;
        return 1;
    }
    if (il2_text_is(d[0], "mountatk")) { if (host && mountain_here() && IS(1, "Int32") && UNBOX(d[1], uint32_t) < KINDS) begin(UNBOX(d[1], int32_t)); return 1; }
    if (il2_text_is(d[0], "mountdead")) { if (host && id && !over) die(); return 1; }
    if (il2_text_is(d[0], "mountgone")) { if (host && id) remove_it(); return 1; }
    if (il2_text_is(d[0], "mountwin")) { if (host && net_allowed(from, NET_BOSSWON + 1, 4)) { extra_boss_nape(spot_at(NAPE), mountain_at().y); pr_won_boss("mountain", "Mountain Titan"); } return 1; }
    return 0;
}

// ---- every frame ----

static V3 on_bone(uint32_t h, V3 p) { void *t = tr_of(h); return t ? tr_point(t, p) : place; }
static V3 spot_at(int i) { void *t = i == NAPE ? 0 : go_transform(il2_held(parts[4 + i])); return i == NAPE ? on_bone(h_neck, nape_at) : t ? game_pos(t) : place; }
static float wide(int i) { return size * (i == NAPE ? .3f : i < 2 ? .32f : .42f); }
static void speak(const char *what)
{
    sfx_stop(voice, voice_name);
    voice_name = what;
    voice = sfx(what, on_bone(h_head, (V3){ 0, 0, 0 }), 1, 55, .6f * rnd(.95f, 1.05f));
}

/// Puts the forest on its bones. 0 = not ready yet.
static int dress(void)
{
    if (parts[0]) return il2_alive(il2_held(parts[0]));
    void *mat = paint_of(M_MOUNTAIN), *go = mat ? il2_call(m_parent_go, titan(), 0) : 0;
    unsigned char yes = 1;
    void *a[] = { t_tr, &yes }, *arr = il2_alive(go) ? il2_call(m_children, go, a) : 0, *found[9] = { 0 };
    for (int i = 0; i < il2_count(arr); i++) {
        void *t = il2_items(arr)[i], *name = il2_alive(t) ? il2_call(m_name, t, 0) : 0;
        char s[60];
        for (int b = 0; b < 12 && name; b++) {
            static const char *const more[] = { "Hips", "LeftFoot", "RightFoot" };
            snprintf(s, sizeof s, "mixamorig:%s", b < 9 ? bones[b] : more[b - 9]);
            if (!il2_text_is(name, s)) continue;
            uint32_t *h = b == 0 ? &h_spine : b == 1 ? &h_head : b == 8 ? &h_neck : b == 9 ? &h_hips : b == 10 ? &h_feet[0] : b == 11 ? &h_feet[1] : 0;
            if (h && !*h) *h = il2_hold(t);
            if (b < 9) found[b] = t;
        }
    }
    int all = h_hips && h_feet[0] && h_feet[1];
    for (int i = 0; i < 9; i++) all &= found[i] != 0;
    if (!all) { static int told; if (arr && !told++) say("the titan has other bones than expected"); return 0; }
    for (int i = 0; i < 9; i++) {
        void *o = thing("DoggoLeveling_Mountain", found[i], groups_[i] == 'K' ? nape_at : (V3){ 0, 0, 0 }, mesh_of(M_MOUNTAIN, groups_[i]), mat);
        if (!o) return 0;
        go_show(o, 0);
        parts[i] = il2_hold(o);
    }
    bar = frost_bar(&fill);
    void *tr = go_transform(il2_held(bar));
    if (tr) game_scale(tr, (V3){ 2.6f, 2.6f, 2.6f });
    return 1;
}

static void spray(V3 where, float from, int n)
{
    for (int i = 0; i < 40 && n; i++) {
        if (bursts[i].go) continue;
        void *go = simple_thing(M_THORN);
        if (!go) return;
        V3 way = vunit(rball());
        game_place(go_transform(go), vadd(where, vmul(way, from)), qmul(qlook(way), qturn(90, 0, 0)));
        game_scale(go_transform(go), (V3){ 1, .02f, 1 });
        bursts[i].go = il2_hold(go);
        bursts[i].born = now_s();
        n--;
    }
}

static int cue(int i, double when) { if (now_s() - attack_at < when || (cues & 1 << i)) return 0; cues |= 1 << i; return 1; }

static void attacking(V3 me)
{
    if (attack < 0) return;
    float s = (float)(now_s() - attack_at), y;
    V3 at = mountain_at(), back = on_bone(h_spine, (V3){ 0, .1f, -.7f });
    int close_ = !inside() && vdist(me, at) < 260;
    double now = now_s();
    if (attack == ROCKS) {                                   // it shakes, and boulders come off its back
        if (cue(0, .1)) speak("roar");
        if (cue(1, .6)) sfx("break", back, 1, 40, .6f);
        if (s > .5f && s < 3 && now > next_bit) { next_bit = now + .16; frost_shards(vadd(back, vmul(rball(), size * .6f)), 1); frost_fog(back, vup(vmul(rball(), 8), 22), .8f, 5); }
        if (close_ && s > .8f && s < 3.4f && now > next_warn) {
            next_warn = now + (woke ? .19 : .28);
            // Around me, and now and then right where I am. The others see their own around them.
            V3 off = rball(), p = { me.x, at.y, me.z };
            if (rnd(0, 1) >= .3f) { p.x += off.x * 16; p.z += off.z * 16; }
            if (ground(vup(p, 40), 120, at.y, &y)) p.y = y;
            frost_boulder(p, 1);
        }
    } else if (attack == ROOTS) {                            // its roots come up wherever you stand
        V3 p = { me.x, at.y, me.z };
        if (cue(0, .05)) speak("growl");
        if (close_ && cue(1, .3)) { sfx("rumble", p, .9f, 20, .9f); tell("Roots! Keep moving"); }
        if (close_ && s > .5f && s < 4.1f && now > next_warn) {
            next_warn = now + (woke ? .5 : .75);
            if (ground(vup(p, 40), 120, at.y, &y)) p.y = y;
            for (int i = 0; i < 5; i++) {
                V3 q = i ? vadd(p, vmul(qrot(qturn(0, i * 90 + rnd(0, 45), 0), (V3){ 0, 0, 1 }), 3)) : p;
                frost_puff(q, 3, .65f);                      // the earth moves first
                frost_root(q, .65);
            }
        }
    } else if (attack == THORNS) {                           // the sap lights up, then thorns shoot out: let go of it in time
        if (cue(0, .02)) sfx("charge", back, 1, 45, .8f);
        if (vdist(me, back) < size * 1.7f && cue(1, .05)) tell("The sap lights up! Get off it!");
        float swell = s < 1.35f ? 1 + .16f * sinf(s * 22) * s : 1;
        for (int i = 0; i < NAPE; i++) { void *t = go_transform(il2_held(parts[4 + i])); if (t) game_scale(t, (V3){ swell, swell, swell }); }
        if (cue(2, 1.4)) {
            sfx("spikes", back, 1, 45, .75f);
            spray(back, size * .55f, 12);
            int hit = vdist(me, back) < size * 1.15f;
            for (int i = 0; i < NAPE; i++) if (health[i] > 0) { spray(spot_at(i), size * .3f, 6); hit |= vdist(me, spot_at(i)) < size * .3f + 5.5f; }
            if (hit) frost_hurt_me();
        }
    } else if (attack == CALL) {
        if (cue(0, .05)) speak("roar");
        if (cue(1, .3)) for (int i = 0; i < 8; i++) frost_fog(on_bone(h_head, (V3){ 0, 0, 0 }), vmul(vunit(rball()), 26), .8f, 6);
    } else {                                                 // down on its knees: a ring runs out over the ground
        V3 h = on_bone(h_hips, (V3){ 0, 0, 0 });
        if (((s > .3f && h.y - at.y < size * 3.2f) || s > 2.4f) && cue(0, 0)) { V3 p = { h.x, at.y, h.z }; sfx("slam", p, 1, 60, .55f); frost_ring(p); if (am_host) ruins_smash(vup(p, 2), 16, 6); }
    }
    if (s > length[attack]) attack = -1;
}

/// Its feet: the ground shakes, and under one is no place to be.
static void steps(V3 me)
{
    float floor_ = mountain_at().y;
    for (int i = 0; i < 2; i++) {
        V3 f = on_bone(h_feet[i], (V3){ 0, 0, 0 });
        float up = (f.y - floor_) / size, far_ = hypotf(me.x - f.x, me.z - f.z);         // about 0.36 when it stands on it
        if (up > .5f) lifted[i] = 1;
        else if (lifted[i] && up < .42f) {
            lifted[i] = 0;
            f.y = floor_;
            sfx("step", f, 1, 38, .55f * rnd(.92f, 1.06f));
            for (int j = 0; j < 4; j++) frost_fog(vup(f, 1), vmul(qrot(qturn(0, j * 90, 0), (V3){ 0, 0, 1 }), 9), .9f, 5);
            if (far_ < size * .42f && me.y < floor_ + size * .5f) frost_hurt_me();
            if (far_ < 45 && me.y < floor_ + 4) for (int h = 0; h < 2; h++) buzz(h, (1 - far_ / 50) * .7f, .18f);
        }
    }
}

static int find_spot(V3 p, float reach)
{
    if (!mountain_here() || !parts[0] || !shown) return -1;
    int best = -1, open = !roots_left();
    for (int i = 0; i <= NAPE; i++) {
        if (health[i] <= 0 || (i == NAPE) != open) continue;
        float d = vdist(p, spot_at(i)) - wide(i);
        if (d < reach) { reach = d; best = i; }
    }
    return best;
}
int mountain_aim(V3 from, V3 dir, float far, V3 *out)
{
    int open = !roots_left(), found = 0;
    float least = .8f;
    if (!mountain_here() || !parts[0] || !shown) return 0;
    for (int i = 0; i <= NAPE; i++) {
        if (health[i] <= 0 || (i == NAPE) != open) continue;
        V3 p = spot_at(i), way = vsub(p, from);
        if (vlen(way) > far || vdot(vunit(way), dir) < least) continue;
        least = vdot(vunit(way), dir);
        *out = p;
        found = 1;
    }
    return found;
}

static void hurt(int spot, V3 p, int amount, int blade)
{
    frost_puff(p, 1.6f, .35f);
    frost_shards(p, 2);
    if (!blade) tell("%s hit! %d", spot == NAPE ? "Nape" : "Roots", amount);
    sfx("tink", p, .9f, 6, .62f * rnd(.9f, 1.15f));
    if (am_host) damage(spot, amount, my_actor); else net_msg(1, 0, "mounthit", "ii", spot, amount);
}
static void cut(void)
{
    for (int h = 0; h < 2; h++) {
        V3 e[5], p = { 0, 0, 0 };
        if (!blade_edge(h, e)) continue;
        int spot = -1;
        for (int k = 0; k < 5 && spot < 0; k++) { p = e[k]; spot = find_spot(p, .6f); }
        if (spot < 0 || !blade_in(CUT_MOUNTAIN, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, spot == NAPE ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(spot, p, force, 1);
    }
}
void mountain_thrown(V3 p, float reach, int amount)
{
    int spot = now_s() < next_thrown ? -1 : find_spot(p, reach);
    if (spot < 0) return;
    next_thrown = now_s() + .4;
    hurt(spot, p, amount, 0);
}
int mountain_touches(V3 p) { return find_spot(p, .4f) >= 0; }           // everywhere else it is a titan like any other

static void falling(void)
{
    float s = (float)(now_s() - died);
    V3 sp = on_bone(h_spine, (V3){ 0, 0, 0 }), hd = on_bone(h_head, (V3){ 0, 0, 0 }), ft = on_bone(h_feet[0], (V3){ 0, 0, 0 });
    void *b = il2_held(bar);
    if (il2_alive(b)) go_show(b, 0);
    if (!(cues & 1)) { cues |= 1; speak("death"); frost_shards(hd, 12); }
    if (!(cues & 2) && s > .6f && (sp.y - mountain_at().y < size * 1.6f || s > 5)) {
        cues |= 2;
        sfx("slam", sp, 1, 70, .5f);
        sfx("rumble", sp, 1, 60, .6f);
        for (int i = 0; i < 10; i++) frost_fog(vlerp(ft, hd, i / 9.f), vup(vmul(rball(), 9), 3), 1.6f, 9);
    }
    if (s > 4 && now_s() > next_bit) { next_bit = now_s() + .2; frost_fog(vadd(vlerp(ft, hd, rnd(.4f, 1)), vmul(rball(), size * .6f)), (V3){ 0, 7, 0 }, 1.8f, 7); }     // steam
    if (s > 14) remove_it();
}

void mountain_tick(float dt)
{
    (void)dt;
    for (int i = 0; i < 40; i++) {
        if (!bursts[i].go) continue;
        float s = (float)(now_s() - bursts[i].born);
        void *t = go_transform(il2_held(bursts[i].go));
        if (!t || s > .9f) { drop(&bursts[i].go); continue; }
        game_scale(t, (V3){ 1, fmaxf(.02f, s < .12f ? s / .12f : clamp01((.9f - s) / .35f)), 1 });
    }
    if (!id) return;
    if (!in_room) { remove_it(); return; }
    if (!titan()) {
        unsigned char yes = 1;
        void *go = seen ? 0 : photon_find(id), *a[] = { t_titan, &yes }, *t = go ? il2_call(m_child, go, a) : 0;
        if (!il2_alive(t)) {
            if (!seen && now_s() - heard < 12) return;       // on its way
            if (am_host && !over) net_msg(1, 0, "mountgone", "");
            remove_it();
            return;
        }
        il2_drop(h_titan);
        h_titan = il2_hold(t);
    }
    seen = 1;
    if (!over && am_host) lead();
    else if (!over && now_s() - heard > 12) { remove_it(); return; }
    void *skin = il2_ref(titan(), f_mesh);
    V3 me;
    if (!il2_alive(skin) || !my_head(&me, 0) || !dress()) return;
    void *is = il2_call(m_renabled, skin, 0);
    int visible = is && UNBOX(is, unsigned char);
    if (visible && !shown) {
        shown = 1;                                           // its skin has the colour of old bark
        void *mats = il2_call(m_mats, skin, 0);
        struct { float r, g, b, a; } bark = { .62f, .6f, .46f, 1 };
        void *a[] = { &bark };
        if (il2_count(mats) && il2_items(mats)[0]) il2_call(m_colour, il2_items(mats)[0], a);
        speak("roar");
        sfx("rumble", mountain_at(), 1, 60, .7f);
        for (int i = 0; i < 8; i++) frost_puff(vadd(mountain_at(), vmul(qrot(qturn(0, i * 45, 0), (V3){ 0, 0, 1 }), size)), size, 1.4f);
    }
    for (int i = 0; i < 9; i++) {
        int s = spots[i], want = visible && (s < 0 || (s == NAPE ? roots_left() > 0 : health[s] > 0)) && !(over && s >= 0);
        void *go = il2_held(parts[i]);
        static int now_shown[9];
        static uint32_t of[9];
        if (of[i] != parts[i]) { of[i] = parts[i]; now_shown[i] = 0; }
        if (il2_alive(go) && want != now_shown[i]) { go_show(go, want); now_shown[i] = want; }
    }
    if (now_s() > next_mult) {
        next_mult = now_s() + .3;
        void *anim = il2_ref(titan(), f_anim);
        float v = pace();
        void *a[] = { il2_str("Multiplier"), &v };
        if (il2_alive(anim)) il2_call(m_float, anim, a);
    }
    V3 hd = on_bone(h_head, (V3){ 0, 0, 0 });
    sfx_follow(voice, voice_name, hd);
    for (int i = 0; i < 5; i++) {                            // something was cut off
        int is_ = health[i] > 0;
        if (had[i] && !is_ && !over) { V3 p = spot_at(i); sfx("break", p, 1, 30, .7f); speak("pain"); frost_shards(p, 10); frost_puff(p, size, .8f); }
        had[i] = is_;
    }
    if (over) { falling(); return; }
    steps(me);
    void *b = il2_held(bar), *f = go_transform(il2_held(fill));
    if (il2_alive(b)) {
        int want = visible && now_s() - born > 7;
        go_show(b, want);
        V3 p = vup(hd, size * 2);
        game_place(go_transform(b), p, qlook(vsub(p, me)));
        float now = 0, all = 0;
        for (int i = 0; i < 5; i++) { now += health[i]; all += most(i); }
        boss_left = now / fmaxf(1, all);
        if (f) game_scale(f, (V3){ clampf(now / fmaxf(1, all), .001f, 1), 1, 1 });
    }
    cut();
    attacking(me);
}
