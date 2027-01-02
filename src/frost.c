#include "elo.h"
#include "creeps.h"
#include "bosspak.h"
#include "frost.h"
#include "rip.h"
#include "forest.h"
#include "air.h"
extern int test_ripper_anywhere;
#include "beasts.h"
#include "game.h"
#include "mountain.h"
#include "ape.h"
#include "kit.h"
#include "eren.h"
#include "jaw.h"
#include "colossal.h"
#include "rod.h"
#include "ymir.h"
#include "founder.h"
#include "rebels.h"
#include "solo.h"
#include "shigan.h"
#include "ruins.h"
#include "breach.h"
#include "models.h"
#include "moves.h"
#include "net.h"
#include "players.h"
#include "records.h"
#include "progress.h"
#include "sfx.h"
#include "titans.h"
#include "vec.h"
#include "ways.h"
#include "world.h"
#include <stdio.h>
#include <string.h>
void extra_boss_nape(V3 nape, float feet);                   // extra.c

enum { STOMP, SNOWBALL, BREATH, LEAP, RAIN, BEAM, SWIPE, BURST, KINDS };
static const float length[KINDS] = { 1.9f, 2, 4.4f, 2.3f, 3.4f, 4, 1.7f, 2.1f };
#define NAPE 7
static const char order[] = "b12huvfg34ABCDEFGNK", up_of[] = ".bbbbbuv12uvfg34bbb";      // each joint and what it hangs on
#define BONES 19
static const char plates[] = "ABCDEFG";

static uint32_t root, bone[BONES], bar, fill, beam;
static int on, walking, health[8], helped[24], helped_n, target = -1, regrown, attack = -1, attack_on = -1, last_kind = -1, released, crowded;
static V3 pos, at, aim, attack_to, attack_from, beam_to;
static float yaw, strength = 1, facing, rate = 1, floor_y, turned;

// The Frost Titan, and what the Mountain Titan (mountain.c) throws and says: it is one of the game's own titans, so the rest is not needed.
typedef struct { char g; V3 a, b; float wide; } Blob;                                // what hooks and spears can hit: from one end to the other, and how thick
typedef struct {
    const char *name, *stat, *arrives, *core, *open, *furious, *got;
    int model, flesh, spike, ball, falling, shard, fog, beam, mark, fill;
    Legs legs;
    V3 eyes, mouth, hand, foot;
    float middle, top, pitch, foot_wide, pace;
    Blob body[11];
} Style;
static const Style styles[2] = {
    { "Frost Titan", "frost", "The Frost Titan is coming! Break its ice plates", "Ice hit!", "The core in its nape is open! Cut it!", "It is furious! Three ice plates grew back", "The Frost Titan got you",
      M_FROST, 1, M_SPIKE, M_SNOWBALL, M_ICICLE, M_SHARD, M_FOG, M_BEAM, M_MARK, M_BARFILL,
      { 10, 5.5f, .9f, 1.9f, .8f }, { 0, 2.3f, 1.7f }, { 0, 1.1f, 1.8f }, { .6f, -5, 1 }, { 0, -4.7f, .8f }, 13, 26.5f, 1, 2.4f, 1,
      // found by tools/boxes.py, so that they fit his skin and his ice
      { { 'b', { 0, 4.03f, .21f }, { 0, 7, -.1f }, 2.45f }, { 'b', { 0, .47f, .23f }, { 0, 1.6f, -.29f }, 1.75f }, { 'h', { 0, 2.63f, .32f }, { 0, 3.81f, -.16f }, 1.35f },
        { 'u', { .78f, -2.74f, -.12f }, { .41f, 1.14f, -.12f }, 1.1f }, { 'v', { -.78f, -2.74f, -.12f }, { -.41f, 1.14f, -.12f }, 1.1f }, { 'f', { .6f, -4.16f, .39f }, { .64f, -.38f, .17f }, .98f },
        { 'g', { -.6f, -4.16f, .39f }, { -.64f, -.38f, .17f }, .98f }, { '1', { -.04f, -2.96f, -.02f }, { .5f, -.39f, .07f }, 1.18f }, { '2', { .04f, -2.96f, -.02f }, { -.5f, -.39f, .07f }, 1.18f },
        { '3', { .04f, -4.87f, .92f }, { .14f, -.32f, .08f }, 1.15f }, { '4', { -.04f, -4.87f, .92f }, { -.14f, -.32f, .08f }, 1.15f } } },
    { .name = "Mountain Titan", .stat = "mountain", .got = "The Mountain Titan got you", .spike = M_ROOT, .falling = M_BOULDER, .shard = M_BARK, .fog = M_DUST, .mark = M_SAPMARK, .fill = M_GREENFILL, .pitch = .62f }
};
static int kind;                                             // which one is here, or was here last
#define S (&styles[kind])
static Walk walk;
static int act = -1, act_cues, cues, had[8], was_rage, voice = -1, wide_shown;
static const char *voice_name;
static double act_at, born;
static double next_attack, next_send, next_full, next_target, heard, dying, quiet, attack_at, next_floor, next_bump, safe_until, slow_until, next_thrown, next_fog, next_drop;
static void *f_lblade, *f_rblade, *f_scene, *m_reset, *m_active, *m_child, *t_renderer, *m_bounds, *s_lforce, *s_rforce, *s_killed, *s_grabbed;
static void *t_capsule, *m_layer, *t_body, *m_kinematic, *t_hooks, *f_hookable, *m_find, *m_cap_high, *m_cap_was;
static void *f_bossplace, *f_otherplace;

void frost_init(void)
{
    void *pm = il2_class("", "PlayerManager"), *go = il2_class("UnityEngine", "GameObject"), *v = il2_class("", "StaticVariables"), *hooks = il2_class("", "GrapplingHook");
    void *cap = il2_class("UnityEngine", "CapsuleCollider"), *rb = il2_class("UnityEngine", "Rigidbody");
    f_lblade = il2_field(pm, "leftBlade"); f_rblade = il2_field(pm, "rightBlade"); f_scene = il2_field(pm, "loadCurrentScene");
    m_reset = il2_method(il2_class("", "LoadCurrentScene"), "ResetPlayer", 0, 0);
    m_active = il2_method(go, "get_activeInHierarchy", 0, 0);
    m_child = il2_method(go, "GetComponentInChildren", 2, "Type");
    m_layer = il2_method(go, "set_layer", 1, 0);
    t_renderer = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "MeshRenderer"))));
    m_bounds = il2_method(il2_class("UnityEngine", "Renderer"), "get_bounds", 0, 0);
    s_lforce = il2_field(v, "leftForce"); s_rforce = il2_field(v, "rightForce"); s_killed = il2_field(v, "killed"); s_grabbed = il2_field(v, "grabbed");
    t_capsule = il2_held(il2_hold(il2_type(cap)));
    m_cap_high = il2_method(cap, "set_height", 1, 0); m_cap_was = il2_method(cap, "get_height", 0, 0);
    f_bossplace = il2_field(pm, "bossSpawn"); f_otherplace = il2_field(pm, "armouredSpawn");
    moves_init();
    t_body = il2_held(il2_hold(il2_type(rb)));
    m_kinematic = il2_method(rb, "set_isKinematic", 1, 0);
    t_hooks = il2_held(il2_hold(il2_type(hooks)));
    f_hookable = il2_field(hooks, "hookable");
    m_find = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
}

static const char order_[] = { 0, 2, 8, 3, 5, 6, 4, 9, 7 };  // the boss rush. The Mountain Titan needs one of the game's titans, so it is not in it
static int rush = -1, rush_seen, pair, second;
static double rush_from, next_boss;
static float t_now(void) { return fmodf((float)now_s(), 10000); }
static int most(int i) { return (int)((i == NAPE ? 10000 : 1500) * strength + .5f); }
static int rage(void) { return health[NAPE] < most(NAPE) / 2; }
static int plates_left(void) { int n = 0; for (int i = 0; i < NAPE; i++) n += health[i] > 0; return n; }
static float since(void) { return (float)(now_s() - attack_at) * rate; }
static void *joint(char g) { const char *p = strchr(order, g); return go_transform(il2_held(bone[p - order])); }
static V3 on_joint(char g, float x, float y, float z) { return tr_point(joint(g), (V3){ x, y, z }); }
static int here_(void) { return on && il2_alive(il2_held(root)); }
int frost_here(void) { return here_() || mountain_here() || beasts_here() || rebels_here() || ape_here() || eren_here() || jaw_here() || colossal_here() || rod_here() || ymir_here() || founder_here(); }
/// One flag for each boss, in the order of the menu.
void frost_list(unsigned char *list)
{
    int old = rebels_here() ? B_RUSK : beasts_here() ? 2 + beasts_now() : mountain_here() ? 1 : here_() ? 0 : -1;
    for (int i = 0; i < BOSSES; i++) list[i] = i >= B_APE ? kit_is(i - B_APE) : i == old;
}
/// A boss who does not come with a flare: he wants to be alone.
int frost_alone(void) { return here_() || mountain_here() || beasts_here() || rebels_here() || bosses_rushing(); }
/// This one can't come now. Those who come with a flare can be here together.
int frost_taken(int which) { return which >= B_APE ? frost_alone() || kit_is(which - B_APE) || kit_comes(which - B_APE) || (which >= B_GIANTS && giant_here()) : frost_here() || kit_comes(-1); }
/// The signs are over: now he is here.
void frost_arrives(int i, V3 p)
{
    V3 head = { 0, 0, 0 };
    if (!am_host || kit_is(i)) return;
    my_head(&head, 0);
    if (i == KIT_APE) ape_summon(p, head); else if (i == KIT_COLOSSAL) colossal_summon(p); else if (i == KIT_ROD) rod_summon(p); else if (i == KIT_YMIR) ymir_summon(p); else if (i == KIT_FOUNDER) founder_summon(p); else if (i == KIT_JAW) jaw_summon(p); else eren_summon(p);
}
void frost_dismiss_one(int which)
{
    if (kit_comes(which - B_APE)) { kit_cancel(which - B_APE); return; }
    if (which == B_APE) { if (ape_here()) ape_dismiss(); } else if (which == B_EREN) { if (eren_here()) eren_dismiss(); } else if (which == B_JAW) { if (jaw_here()) jaw_dismiss(); } else if (which == B_COLOSSAL) { if (colossal_here()) colossal_dismiss(); } else if (which == B_ROD) { if (rod_here()) rod_dismiss(); } else if (which == B_YMIR) { if (ymir_here()) ymir_dismiss(); } else if (which == B_FOUNDER) { if (founder_here()) founder_dismiss(); }
}
int frost_which(void) { return founder_here() ? B_FOUNDER : ymir_here() ? B_YMIR : rod_here() ? B_ROD : colossal_here() ? B_COLOSSAL : jaw_here() ? B_JAW : eren_here() ? B_EREN : ape_here() ? B_APE : rebels_here() ? B_RUSK : beasts_here() ? 2 + beasts_now() : mountain_here() ? 1 : here_() ? 0 : -1; }
int frost_whole(void) { return rush < 0 && !pair; }
float frost_slow(void) { return (now_s() < slow_until ? .45f : 1) * beasts_slow(); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }

int frost_kind(void) { return kind; }
void frost_as_mountain(void) { kind = 1; }
const char *boss_name(int which) { return which == B_FOUNDER ? "Eren Founding Titan" : which == B_YMIR ? "Ymir Founding Titan" : which == B_ROD ? "Rod Reiss Titan" : which == B_COLOSSAL ? "Colossal Titan" : which == B_JAW ? "Jaw Titan" : which == B_EREN ? "Attack Titan" : which == B_APE ? "Beast Titan" : which == B_RUSK ? "Captain Rusk" : which >= 2 ? beasts_name(which - 2) : styles[which].name; }

const char *frost_status(void)
{
    static char s[140];
    if (!in_room) return "Host a server first. It can be a private one.";
    static char t[330];
    if (rush >= 0) { int s_ = (int)(now_s() - rush_from); snprintf(t, sizeof t, "Boss rush: %d of %d beaten, %d:%02d. %s", rush, (int)sizeof order_, s_ / 60, s_ % 60, beasts_here() ? beasts_status() : ""); return t; }
    if (beasts_here() && here_()) { snprintf(t, sizeof t, "%s. And the Frost Titan: %d plates left", beasts_status(), plates_left()); return t; }
    if (beasts_here()) return beasts_status();
    if (mountain_here()) return mountain_status();
    if (rebels_here()) return rebels_status();
    if (kit_many()) {
        static char all[1500];
        const char *one[] = { ape_here() ? ape_status() : 0, eren_here() ? eren_status() : 0, jaw_here() ? jaw_status() : 0, colossal_here() ? colossal_status() : 0, rod_here() ? rod_status() : 0, ymir_here() ? ymir_status() : 0, founder_here() ? founder_status() : 0 };
        int k = 0;
        for (int i = 0; i < 7; i++) if (one[i] && k < (int)sizeof all - 1) k += snprintf(all + k, sizeof all - k, "%s%s", k ? "\n" : "", one[i]);      // all seven: the three giants were left out
        return all;
    }
    if (!on) return "It is not here.";
    int n = plates_left();
    if (n) snprintf(s, sizeof s, "%s: %d of 7 plates left.", S->name, n);
    else snprintf(s, sizeof s, "%s: the core is open! %d%% health left.", S->name, (int)(health[NAPE] * 100ll / most(NAPE)));
    return s;
}

void frost_announce(const char *s) { tell("%s", s); if (am_host) net_say(s); }

/// For so many players this server is made. Alone in single player: 1.
int frost_slots(void) { return !in_room ? 1 : room_max() <= 0 ? 10 : room_max() > 20 ? 20 : room_max(); }
/// Its health: more for every place in the server, as the game's own bosses have it. A server for one: 0.6, for four 1.8, for ten 4.2 of what stands in its file.
float frost_crowd(int which) { return (.6f + .4f * (frost_slots() - 1)) * (hard_of(which) ? 2 : 1) * (rush >= 0 ? .4f : pair ? .7f : 1); }

// ---- hard versions, two at once, and all of them against the clock ----

int bosses_rushing(void) { return rush >= 0; }
/// Which bosses are the hard ones here: a bit for each. The host's choice, it stays for the next server too.
int hard_of(int which)
{
    void *v = in_room && !solo_on() ? room_prop("dgHardM") : 0;
    int n = in_room && !solo_on() ? il2_is(v, "Int32") ? UNBOX(v, int32_t) : 0 : pr_get("set_hardb");
    return which >= 0 && which < 31 && (n >> which & 1);
}
static int may_change(void) { if (!am_host) { not_host("do that"); return 0; } return 1; }
static double next_hard;
/// The host tells the server what he has chosen.
static void hard_tick(void)
{
    if (now_s() < next_hard) return;
    next_hard = now_s() + 2;
    if (!am_host || !in_room || solo_on() || rush >= 0) return;
    void *v = room_prop("dgHardM");
    int n = pr_get("set_hardb"), was = il2_is(v, "Int32") ? UNBOX(v, int32_t) : 0;
    unsigned char list[BOSSES] = { 0 };
    frost_list(list);
    for (int i = 0; i < BOSSES; i++) if (list[i]) n = (n & ~(1 << i)) | (was & 1 << i);      // who is here stays as he is
    if (n != was) room_put("dgHardM", net_int(n), 0, 0);
}
void hard_set(int which, int on)
{
    unsigned char list[BOSSES] = { 0 };
    if (in_room && !may_change()) return;
    frost_list(list);
    if (which < 0 || which >= BOSSES || list[which] || rush >= 0) { note("Not while he is here. Send him away first"); return; }
    int n = pr_get("set_hardb");
    n = on ? n | 1 << which : n & ~(1 << which);
    pr_put("set_hardb", n); next_hard = 0; hard_tick();
    note("%s: %s", boss_name(which), on ? "hard. More health, new attacks or faster, and twice the reward" : "normal");
}
/// The game's own Armoured Titan: he is no boss of ours, but the host's choice goes the same way.
void hard_set_armoured(int on)
{
    static void *f_his;
    if (in_room && !may_change()) return;
    if (!f_his) f_his = il2_field(il2_class("", "PlayerManager"), "armouredTitan");
    void *pm = game_player(), *go = pm && f_his && in_room ? il2_ref(pm, f_his) : 0;
    if (shigan_hard() || il2_alive(go)) { note("Not while he is here. Send him away first"); return; }
    int n = pr_get("set_hardb");
    n = on ? n | 1 << HARD_ARMOURED : n & ~(1 << HARD_ARMOURED);
    pr_put("set_hardb", n); next_hard = 0; hard_tick();
    note("%s", on ? "Armoured Titan: hard. The host's black flare calls him with his armour" : "Armoured Titan: normal");
}
static void stop_rush(const char *why) { if (rush < 0) return; rush = -1; if (why) frost_announce(why); }
void bosses_pair(int which)
{
    if (!may_change() || frost_here()) return;
    if (which - 2 >= B_RIPPER) { note("This one comes alone"); return; }
    pair = 1;
    frost_summon(which);
    if (!beasts_here()) { pair = 0; return; }
    second = 1;
    frost_summon(0);
    second = 0;
    if (!on) pair = 0;
}
void bosses_rush(void)
{
    if (!may_change()) return;
    if (rush >= 0) { frost_dismiss(); stop_rush("The boss rush is stopped"); return; }
    if (frost_here()) { note("There is a boss here already"); return; }
    rush = 0;
    rush_from = now_s();
    next_boss = now_s() + 5;
    rush_seen = 0;
    frost_announce("Boss rush! All nine of them, one after the other. The clock is running");
}
/// The host heard that one of them is beaten.
void bosses_won(void) { if (rush >= 0) { rush++; rush_seen = 0; next_boss = now_s() + 9; } if (!(here_() && beasts_here())) pair = 0; }
void bosses_over(int seconds)
{
    int best = pr_get("rush_best");
    if (seconds < 30 || seconds > 36000) return;
    if (!best || seconds < best) pr_put("rush_best", seconds);
    tell("Boss rush in %d:%02d! %s%s", seconds / 60, seconds % 60, !best || seconds < best ? "Your best time. " : "", pr_give(0 ? W_RUSH * 2 : W_RUSH, 0));
}
static void rush_tick(void)
{
    if (rush < 0) return;
    if (!am_host || !in_room) { rush = -1; return; }
    if (frost_here()) { rush_seen = 1; return; }
    if (rush_seen && now_s() > next_boss + 20) { stop_rush("The boss is gone. The boss rush is over"); return; }
    if (now_s() < next_boss || rush_seen) return;
    if (rush >= (int)sizeof order_) {
        int s = (int)(now_s() - 9 - rush_from);
        char t[90];
        snprintf(t, sizeof t, "All bosses are beaten in %d:%02d!", s / 60, s % 60);
        rush = -1;
        frost_announce(t);
        net_msg(1, 0, "rushwin", "i", s);
        bosses_over(s);
        return;
    }
    char t[90];
    snprintf(t, sizeof t, "Boss %d of %d", rush + 1, (int)sizeof order_);
    tell("%s", t);
    frost_summon(order_[rush]);
    if (!frost_here()) next_boss = now_s() + 3;
}

static void send_state(int sure)
{
    next_send = now_s() + .2;
    if (now_s() > next_full) { next_full = now_s() + 3; sure = 1; }
    heard = now_s();
    void *d[] = { il2_str("frost"), net_v3(pos), net_float(yaw), net_bool(walking), net_ints(health, 8), net_float(strength), net_int(0), net_float((float)(now_s() - born)) };
    net_send(d, 8, sure, 0);
}
static void send_word(const char *w, int to) { void *d[] = { il2_str(w) }; net_send(d, 1, 1, to); }
static void speak(const char *what, float loud);

static void remove_it(void)
{
    sfx_stop(voice, voice_name);
    on = 0;
    attack = act = -1;
    dying = 0;
    quiet = now_s() + 3;                                     // late messages must not bring it back
    for (int i = 0; i < BONES; i++) { il2_drop(bone[i]); bone[i] = 0; }
    drop(&root); drop(&bar); drop(&beam);
    il2_drop(fill);
    fill = 0;
}

/// Other graphics: it is built again.
void frost_again(void) { if (dying) return; drop(&root); drop(&bar); il2_drop(fill); fill = 0; }

// ---- where it comes from: the game's own place for bosses, or one that the host picked for this map ----

static int place_of(V3 *p, int *own)
{
    char k[24];
    unsigned h = 5381;
    for (const char *c = map_name(); *c; c++) h = h * 33 + (unsigned char)*c;
    static const char axis[] = "xyz";
    int v[3], any = 0;
    for (int i = 0; i < 3; i++) { snprintf(k, sizeof k, "at_%08x%c", h, axis[i]); v[i] = pr_get(k); any |= v[i]; }
    if (own) *own = any != 0;
    if (any) { *p = (V3){ v[0] / 10.f, v[1] / 10.f, v[2] / 10.f }; return 1; }
    void *pm = game_player(), *tr = pm ? il2_ref(pm, f_bossplace) : 0;
    if (!pm) return 0;
    if (!il2_alive(tr)) tr = il2_ref(pm, f_otherplace);
    *p = il2_alive(tr) ? game_pos(tr) : (V3){ 0, 0, 0 };
    float y;
    if (ground(vup(*p, 30), 90, p->y, &y)) p->y = y;
    return 1;
}

const char *frost_where(void)
{
    static char s[100];
    V3 p, me;
    int own;
    if (!my_head(&me, 0) || !place_of(&p, &own)) return "Go into a level to see its place.";
    snprintf(s, sizeof s, "%s, %d m from you", own ? "Your own place on this map" : "The game's place for bosses", (int)vdist(p, me));
    return s;
}

void frost_set_place(int here)
{
    V3 me;
    if (!my_head(&me, 0) || inside()) { note("Go to the normal map first"); return; }
    float y;
    me.y -= 1.6f;
    if (ground(vup(me, 1), 40, me.y, &y)) me.y = y;
    unsigned h = 5381;
    for (const char *c = map_name(); *c; c++) h = h * 33 + (unsigned char)*c;
    char k[24];
    float v[3] = { me.x, me.y, me.z };
    for (int i = 0; i < 3; i++) { snprintf(k, sizeof k, "at_%08x%c", h, "xyz"[i]); pr_put(k, here ? (int)lroundf(v[i] * 10) + (i == 1 && fabsf(v[i]) < .05f) : 0); }
    note(here ? "Bosses come out of the ground here now" : "Back to the game's place for bosses");
}

void frost_go(void)
{
    V3 p;
    if (!place_of(&p, 0) || inside()) { note("Go to the normal map first"); return; }
    V3 house;
    float turn;
    if (beasts_here() && forest_giant(&house, &turn) && vdist(beasts_at(), house) < 60) {      // in front of the giant's door
        p = forest_clear(vadd(house, qrot(qturn(0, turn, 0), (V3){ 26, 0, 105 })), 4);
        if (!teleport(p, 1)) note("Not now: you are dead or grabbed");
        return;
    }
    if (rebels_here()) { if (!teleport(rebels_at(), 1)) note("Not now: you are dead or grabbed"); return; }
    if (kit_many()) { V3 h = { 0, 0, 0 }, c = p; float d = 1e9f; my_head(&h, 0); for (int i = 0; i < KITS; i++) if (kit_is(i) && vdist(kit_at(i), h) < d) { d = vdist(kit_at(i), h); c = kit_at(i); } p = c; } else if (beasts_here()) p = beasts_at(); else if (mountain_here()) p = mountain_at(); else if (here_()) p = pos;
    V3 way = { -p.x, 0, -p.z };
    p = vadd(p, vmul(vlen(way) > 45 ? vunit(way) : (V3){ 0, 0, 1 }, mountain_here() ? 75 : colossal_here() || ymir_here() ? 95 : rod_here() ? 120 : founder_here() ? 190 : 42));
    float y;
    if (ground(vup(p, 30), 90, p.y, &y)) p.y = y;
    if (!teleport(p, 1)) note("Not now: you are dead or grabbed");
}

/// It shows up here: out of the ground if it is new.
static void arrive(V3 where, float turn, float age)
{
    at = where;
    facing = yaw = turn;
    attack = -1;
    memset(&walk, 0, sizeof walk);
    was_rage = 0;
    for (int i = 0; i < 8; i++) had[i] = 1;
    act = age > move_time(MV_RISE) ? -1 : MV_RISE;
    act_at = now_s() - age;
    act_cues = 0;
}

void frost_summon(int which)
{
    V3 head;
    if (elo_on()) { note("Not during a ranked race"); return; }
    records_fresh(which);
    if (which >= B_APE && bosspak_need()) return;
    if (!in_room && solo_can()) { solo_call(which); return; }
    if (!am_host) { not_host("summon it"); return; }
    if (which >= B_APE && !frost_alone() && frost_taken(which)) { note(which >= B_GIANTS ? "One of the three giants is here already" : "He is here already"); return; }
    if (which >= B_APE ? frost_alone() && !(second || pair) : on || mountain_here() || rebels_here() || kit_many() || (beasts_here() && !second)) { note("There is a boss here already"); return; }
    if (which == B_RUSK) { if (pair || second || rush >= 0) { pair = 0; note("Captain Rusk brings her own people. She comes alone"); return; } rebels_summon(); return; }
    if (which >= B_APE) {
        V3 p;
        if (pair || second || rush >= 0) { pair = 0; note("The %s does not come with these", boss_name(which)); return; }
        if (inside() || !my_head(&head, 0) || !place_of(&p, 0)) { note("Not now. Go to the normal map and try again"); return; }
        if (which == B_ROD && breach_map()) p = breach_outside();      // in Shiganshina he comes from outside the wall
        kit_call(which - B_APE, p);
        return;
    }
    if (which >= 2) {
        V3 p;
        if (inside() || !my_head(&head, 0) || !paint_of(M_MONKEY) || !place_of(&p, 0)) { note("Not now. Go to the normal map and try again"); return; }
        if (which - 2 == B_RIPPER) {                         // it comes through the back wall of Shiganshina, and nowhere else
            if (!rip_map() && !test_ripper_anywhere) { note("The Wall Ripper only comes to Shiganshina"); return; }
            if (pair || second || rush >= 0) { note("The Wall Ripper comes alone"); return; }
            p = (V3){ 0, 0, -395 };
            p.y = floor_at(p, 0);
        }
        if (which - 2 == B_JACK) {                           // he sleeps in the giant house of the better Titan Forest
            float turn;
            if (!forest_giant(&p, &turn)) { note("He lives in the Better Titan Forest. Go to the Titan Forest map and switch it on: Better levels, Titan Forest"); return; }
            if (pair || second || rush >= 0) { note("The Giant Lumberjack comes alone"); return; }
        }
        beasts_summon(which - 2, p, head);
        return;
    }
    if (now_s() < quiet || inside() || !my_head(&head, 0) || !paint_of(which ? M_MOUNTAIN : M_FROST) || !place_of(&pos, 0)) { note("Not now. Go to the normal map and try again"); return; }
    kind = which;
    if (second) { pos.x += 38; pos.z += 24; float y; if (ground(vup(pos, 40), 120, pos.y, &y)) pos.y = y; }
    yaw = yaw_of(vsub(head, pos));
    if (which == 1) { mountain_summon(pos, yaw); return; }
    strength = frost_crowd(0);
    regrown = helped_n = 0;
    last_kind = target = attack = -1;
    for (int i = 0; i < 8; i++) health[i] = most(i);
    on = 1;
    born = now_s();
    next_attack = born + move_time(MV_RISE) + .4;
    floor_y = pos.y;
    arrive(pos, yaw, 0);
    send_state(1);
    frost_announce(S->arrives);
}

void frost_weaken(int percent)
{
    records_spoil();
    if (beasts_here()) { beasts_weaken(percent); if (!on) return; }
    if (rebels_here()) { rebels_weaken(percent); return; }
    if (kit_many()) { if (ape_here()) ape_weaken(percent); if (eren_here()) eren_weaken(percent); if (jaw_here()) jaw_weaken(percent); if (colossal_here()) colossal_weaken(percent); if (rod_here()) rod_weaken(percent); if (ymir_here()) ymir_weaken(percent); if (founder_here()) founder_weaken(percent); return; }
    if (mountain_here()) { mountain_weaken(percent); return; }
    if (!am_host || !on) return;
    for (int i = 0; i < 8; i++) if (health[i] > 0) { health[i] = (int)(health[i] * (100ll - percent) / 100); if (health[i] < 1) health[i] = 1; }
    send_state(1);
}

void frost_dismiss(void) { if (kit_many() || kit_comes(-1)) { for (int i = 0; i < KITS; i++) frost_dismiss_one(B_APE + i); return; } if (rush >= 0) stop_rush("The boss rush is stopped"); pair = 0; if (beasts_here()) { beasts_dismiss(); if (!on) return; } if (mountain_here()) { mountain_dismiss(); return; } if (ape_here()) { ape_dismiss(); return; } if (eren_here()) { eren_dismiss(); return; } rebels_dismiss(); if (am_host && on) { send_word("frostgone", 0); remove_it(); } }

// ---- building it ----

int boss_place(V3 *p) { return place_of(p, 0); }
/// The way the game's own bosses face on this map.
float boss_facing(void)
{
    static void *m_turn;
    if (!m_turn) m_turn = il2_method(il2_class("UnityEngine", "Transform"), "get_rotation", 0, 0);
    void *pm = game_player(), *tr = pm ? il2_ref(pm, f_bossplace) : 0;
    if (pm && !il2_alive(tr)) tr = il2_ref(pm, f_otherplace);
    void *r = il2_alive(tr) && m_turn ? il2_call(m_turn, tr, 0) : 0;
    return r ? yaw_of(qrot(UNBOX(r, Q4), (V3){ 0, 0, 1 })) : 180;
}
int hook_layer(void)
{
    int layer = 0;
    void *a[] = { t_hooks }, *arr = t_hooks ? il2_call(m_find, 0, a) : 0;
    if (il2_count(arr)) { int mask = il2_int(il2_items(arr)[0], f_hookable); if (mask && !(mask & 1)) while (!(mask >> layer & 1)) layer++; }
    return layer;
}
/// A capsule. The Quest game has no function to set how wide one is, so the object itself is stretched. For that it has to be 1 wide and 2 high first.
/// It is 1 wide. That a new one is 2 high is what Unity's manual says, and it could not be tried on a headset. If this engine makes it 1 high, every capsule
/// here was only half as long as the part it is for: hooks and thunder spears went through both ends of every arm and leg, while blades, which are counted
/// without the engine, cut there. The game has set_height, so it is set, and the log says once how high it was.
static void capsule_whole(void *c)
{
    static int told;
    float two = 2;
    void *h[] = { &two }, *was = !told && m_cap_was ? il2_call(m_cap_was, c, 0) : 0;
    if (was) { told = 1; say("a new capsule is %.2f high in this game%s", UNBOX(was, float), m_cap_high ? "" : ", and it can not be set"); }
    if (m_cap_high) il2_call(m_cap_high, c, h);
}
void boss_capsule(void *parent, V3 at, float wide, float high, int layer)
{
    void *go = parent ? thing("body", parent, at, 0, 0) : 0, *c = go ? game_add(go, t_capsule) : 0, *a[] = { &layer };
    if (!il2_alive(c)) return;
    capsule_whole(c);
    il2_call(m_layer, go, a);
    game_scale(go_transform(go), (V3){ wide * 2, high / 2, wide * 2 });
}

/// The same between two points of a part, however it lies.
static void own_body(void *go) { unsigned char yes = 1; void *rb = go ? game_add(go, t_body) : 0, *k[] = { &yes }; if (il2_alive(rb)) il2_call(m_kinematic, rb, k); }      // the game ties a hook to the body that it hits
static void *last_bar;
void boss_bar(void *parent, V3 a, V3 b, float r, int layer)
{
    last_bar = 0;
    V3 way = vsub(b, a);
    float len = vlen(way);
    void *go = parent ? thing("body", parent, vmul(vadd(a, b), .5f), 0, 0) : 0, *c = go ? game_add(go, t_capsule) : 0, *l[] = { &layer };
    if (!il2_alive(c)) return;
    capsule_whole(c);
    il2_call(m_layer, go, l);
    if (len > .001f) tr_turn(go_transform(go), qmul(qlook(way), qturn(90, 0, 0)));
    game_scale(go_transform(go), (V3){ r * 2, len / 2 + r, r * 2 });
    last_bar = go;
}

/// A health bar that hangs in the air.
uint32_t frost_bar(uint32_t *part)
{
    void *b = simple_thing(M_BARBACK), *f = b ? thing("fill", go_transform(b), (V3){ -5, 0, -.08f }, mesh_of(S->fill, 'b'), paint_of(S->fill)) : 0;
    *part = f ? il2_hold(f) : 0;
    return b ? il2_hold(b) : 0;
}

static int build(void)
{
    void *mat = paint_of(S->model), *go = mat ? thing("DoggoLeveling_Boss", 0, at, 0, 0) : 0;
    if (!go) return 0;
    root = il2_hold(go);
    unsigned char yes = 1;
    void *rb = game_add(go, t_body), *k[] = { &yes };
    if (il2_alive(rb)) il2_call(m_kinematic, rb, k);
    for (int i = 0; i < BONES; i++) {
        char g = order[i], up = up_of[i];
        V3 p = pivot_of(S->model, g);
        if (up != '.') p = vsub(p, pivot_of(S->model, up));
        void *o = thing("joint", up == '.' ? go_transform(go) : joint(up), p, mesh_of(S->model, g), mat), *mesh, *skin;
        if (!o) { remove_it(); return 0; }
        bone[i] = il2_hold(o);
        if (S->flesh && strchr("bhuvfg1234", g) && flesh_of(g, &mesh, &skin)) thing("flesh", go_transform(o), (V3){ 0, 0, 0 }, mesh, skin);
    }
    int layer = 0;                                           // something for the hooks to hold on to
    void *a[] = { t_hooks }, *arr = t_hooks ? il2_call(m_find, 0, a) : 0;
    if (il2_count(arr)) { int mask = il2_int(il2_items(arr)[0], f_hookable); if (mask && !(mask & 1)) while (!(mask >> layer & 1)) layer++; }
    for (int i = 0; i < 11; i++) { boss_bar(joint(S->body[i].g), S->body[i].a, S->body[i].b, S->body[i].wide, layer); own_body(last_bar); }
    bar = frost_bar(&fill);
    return 1;
}

// ---- ice, snow and fog ----

typedef struct { uint32_t go; V3 at, way; double born, ends; float size, grow, spin; int falls; } Bit;
typedef struct { uint32_t go; V3 at; double from; int done; } Spike;
typedef struct { uint32_t go, mark; V3 at; double from; int used; } Drop;
typedef struct { uint32_t go; V3 from, to; double start; float takes; int used; } Shot;
static Bit bits[64];
static Spike spikes[64];
static Drop drops[24];
static Shot shots[8];
static struct { V3 at; double from; } waves[3];
static int spike_used[64];

static void bit(int model, V3 where, V3 way, float time, float size, float grow, int falls)
{
    if (air_bit(model, where, way, time, size, grow)) return;
    for (int i = 0; i < 64; i++) {
        if (bits[i].go) continue;
        void *go = simple_thing(model);
        if (!go) return;
        bits[i] = (Bit){ il2_hold(go), where, way, now_s(), now_s() + time, size, grow, rnd(0, 360), falls };
        game_place(go_transform(go), where, qturn(rnd(0, 360), rnd(0, 360), 0));
        game_scale(go_transform(go), (V3){ size, size, size });
        return;
    }
}
void frost_puff(V3 p, float size, float time) { bit(S->fog, p, (V3){ 0, .5f, 0 }, time, size * .4f, size * .05f, 0); }
void frost_fog(V3 p, V3 way, float time, float size) { bit(S->fog, p, way, time, size * .25f, size, 0); }
void frost_shards(V3 p, int n)
{
    for (int i = 0; i < n; i++) bit(S->shard, vadd(p, rball()), vup(vmul(rball(), 9), 5), 1.8f, rnd(.3f, .9f), .02f, 1);
}
#define puff frost_puff
#define fog frost_fog
#define shards frost_shards
#define hurt_me frost_hurt_me
static void add_spike(V3 p, double from) { for (int i = 0; i < 64; i++) if (!spike_used[i]) { spike_used[i] = 1; spikes[i] = (Spike){ 0, p, from, 0 }; return; } }

void frost_root(V3 p, double after) { add_spike(p, now_s() + after); }
void frost_boulder(V3 p, double after) { for (int i = 0; i < 24; i++) if (!drops[i].used) { drops[i] = (Drop){ 0, 0, p, now_s() + after, 1 }; break; } }
void frost_ring(V3 p)
{
    air_dust(p, 15);
    for (int i = 0; i < 3; i++) if (!waves[i].from) { waves[i].at = p; waves[i].from = now_s(); break; }
    for (int i = 0; i < 18; i++) fog(vup(p, 1), vmul(qrot(qturn(0, i * 20, 0), (V3){ 0, 0, 1 }), 27), 1.1f, 3);
}

static const char *got_by;
static int by_whom = -1, got_me;
int frost_hurt_by(const char *s, int boss) { got_by = s; by_whom = boss; got_me = 0; hurt_me(); got_by = 0; by_whom = -1; return got_me; }      // another boss, with its own words
static int any_time;
int frost_got(const char *s) { any_time = 1; int r = frost_hurt_by(s, -1); any_time = 0; return r; }      // not a boss: a flare
void hurt_me(void)
{
    void *pm = game_player(), *scene = il2_ref(pm, f_scene);
    if (now_s() < safe_until || !(any_time || frost_here()) || !il2_alive(scene) || il2_sbool(s_killed) || il2_sbool(s_grabbed)) return;
    safe_until = now_s() + 8;
    tell("%s", got_by ? got_by : S->got);
    if (!any_time) records_by_boss(by_whom);
    got_me = 1;
    il2_call(m_reset, scene, 0);
}

static void effects(float dt)
{
    V3 head = { 0, 0, 0 };
    int here = my_head(&head, 0);
    double now = now_s();
    for (int i = 0; i < 64; i++) {
        Bit *b = &bits[i];
        if (!b->go) continue;
        void *tr = go_transform(il2_held(b->go));
        if (!tr || now > b->ends) { drop(&b->go); continue; }
        if (b->falls) b->way.y -= 14 * dt;
        b->at = vadd(b->at, vmul(b->way, dt));
        b->spin += 160 * dt;
        float s = lerpf(b->size, b->grow, (float)((now - b->born) / (b->ends - b->born)));
        game_place(tr, b->at, qturn(b->spin, b->spin * .7f, 0));
        game_scale(tr, (V3){ s, s, s });
    }
    for (int i = 0; i < 64; i++) {
        Spike *s = &spikes[i];
        if (!spike_used[i] || now < s->from) continue;
        float t = (float)(now - s->from), y;
        if (!s->done) {
            s->done = 1;
            if (ground(vup(s->at, 12), 40, s->at.y, &y)) s->at.y = y;
            void *go = simple_thing(S->spike);
            s->go = il2_hold(go);
            if (go) game_place(go_transform(go), s->at, qturn(0, rnd(0, 360), 0));
            if (here && hypotf(head.x - s->at.x, head.z - s->at.z) < 2.4f && head.y > s->at.y - 1 && head.y < s->at.y + 5.5f) hurt_me();
        }
        if (t > 2.6f || !il2_alive(il2_held(s->go))) { drop(&s->go); spike_used[i] = 0; continue; }
        game_scale(go_transform(il2_held(s->go)), (V3){ 1, fmaxf(.02f, t < .15f ? t / .15f : clamp01((2.6f - t) / .5f)), 1 });
    }
    for (int i = 0; i < 24; i++) {                           // icicles: first the mark on the floor, then they come down
        Drop *d = &drops[i];
        if (!d->used) continue;
        float left = (float)(d->from - now);
        if (!d->mark) {
            void *m = simple_thing(S->mark), *go = simple_thing(S->falling);
            if (!m || !go) { if (m) game_destroy(m); if (go) game_destroy(go); d->used = 0; continue; }
            d->mark = il2_hold(m);
            d->go = il2_hold(go);
            game_place(go_transform(m), vup(d->at, .06f), qturn(0, 0, 0));
        }
        V3 p = vup(d->at, fmaxf(0, left) * 65);
        void *tr = go_transform(il2_held(d->go));
        if (tr) game_place(tr, vup(p, 2.4f), qturn(180, 0, 0));
        if (here && hypotf(head.x - d->at.x, head.z - d->at.z) < (kind ? 2.7f : 1.7f) && fabsf(head.y - p.y) < (kind ? 3.2f : 2.2f)) { hurt_me(); left = 0; }
        if (left > 0 && tr) continue;
        puff(p, 3, .45f);
        if (kind) { sfx("step", p, .7f, 9, rnd(.9f, 1.25f)); shards(p, 1); } else sfx("tink", p, .8f, 5, rnd(.85f, 1.2f));
        drop(&d->go);
        drop(&d->mark);
        d->used = 0;
    }
    for (int i = 0; i < 3; i++) {                            // the ring after its jump: be off the ground
        if (!waves[i].from) continue;
        float r = (float)(now - waves[i].from) * 27;
        V3 off = vsub(head, waves[i].at);
        if (here && fabsf(hypotf(off.x, off.z) - r) < 1.6f && off.y < 3.4f && off.y > -3) hurt_me();
        if (r > 27 * 1.15f) waves[i].from = 0;
    }
    for (int i = 0; i < 8; i++) {
        Shot *s = &shots[i];
        if (!s->used || now < s->start) continue;
        if (!s->go) s->go = il2_hold(simple_thing(S->ball));
        float k = (float)(now - s->start) / s->takes;
        void *tr = go_transform(il2_held(s->go));
        if (!tr) { drop(&s->go); s->used = 0; continue; }
        V3 p = vup(vadd(s->from, vmul(vsub(s->to, s->from), k)), 20 * k * (1 - k));
        game_place(tr, p, qturn(k * 400, 0, 0));
        float far = here ? vdist(p, head) : 1e9f;
        if (k < 1 && far >= 3) continue;
        if (far < 5) hurt_me();
        sfx("burst", p, .8f, 12, S->pitch * rnd(1.05f, 1.3f));
        for (int j = 0; j < 4; j++) fog(vadd(p, vmul(rball(), 2)), vmul(rball(), 5), .7f, 2.5f);
        drop(&s->go);
        s->used = 0;
    }
}

// ---- the host ----

static void begin(int what, V3 to, int who)
{
    cues = 0;
    act = -1;
    attack_from = at;
    attack_on = who;
    beam_to = attack_to = to;
    rate = rage() ? 1.75f : 1.35f;
    attack = what;
    attack_at = now_s();
    released = 0;
}

static int choose(float far, float high)
{
    static const int close_high[] = { SWIPE, BURST, BEAM, RAIN, SNOWBALL }, close_low[] = { SWIPE, STOMP, BREATH, BURST, LEAP, RAIN },
        middle[] = { STOMP, SNOWBALL, BEAM, RAIN, LEAP, BREATH }, away[] = { LEAP, LEAP, SNOWBALL, BEAM, RAIN };
    if (crowded && last_kind != BURST && rnd(0, 1) < .4f) return BURST;
    const int *can = far < 17 ? high > 7 ? close_high : close_low : far < 55 ? middle : away;
    int n = can == close_high || can == away ? 5 : 6, pick;
    do pick = can[rand() % n]; while (pick == last_kind);
    return pick;
}

static void lead(float dt)
{
    double now = now_s();
    if (now - born < move_time(MV_RISE)) { walking = 0; if (now > next_send) send_state(0); return; }       // still coming out
    if (now > next_target) {
        next_target = now + .4;
        target = -1;
        crowded = 0;
        float size = frost_crowd(0), near = 1500;
        if (fabsf(size - strength) > .01f) {                 // someone came or left
            for (int i = 0; i < 8; i++) if (health[i] > 0) { int h = (int)(health[i] * size / strength + .5f); health[i] = h > 1 ? h : 1; }
            strength = size;
        }
        for (int i = 0; i < people_n; i++) {
            Person *p = &people[i];
            if (!p->has_mod || !p->seen) continue;
            if (vdist(p->head, vup(pos, S->middle)) < 13) crowded = 1;
            float d = vdist(p->head, pos);
            if (d < near && !in_arena(p->head) && p->head.y < pos.y + 90) { near = d; target = p->actor; aim = p->head; }
        }
    }
    walking = 0;
    if (target >= 0) {
        V3 way = vsub(aim, pos);
        way.y = 0;
        float far = vlen(way);
        int busy = attack >= 0, slowly = attack == SNOWBALL || attack == RAIN || attack == BEAM;
        if ((!busy || slowly) && far > 12) { V3 c = vsub(ways_corner(2, pos, aim), pos); c.y = 0; if (vlen(c) > 1) way = c; way = qrot(qturn(0, ways_steer_for(2, pos, vadd(pos, way)), 0), (V3){ 0, 0, 1 }); }      // the game's own way there, and around what stands in it
        if (far > 1 && attack != LEAP) { float d = angle_to(yaw, yaw_of(way)), step = boss_turn(hard_of(0)) * dt; yaw += clampf(d, -step, step); }
        if ((!busy || slowly) && far > 9) { walking = 1; pos = ways_step_for(2, pos, vadd(pos, vmul(qrot(qturn(0, yaw, 0), (V3){ 0, 0, 1 }), (rage() ? 21 : far > 90 ? 19 : 14) * S->pace * (slowly ? .5f : act == MV_ROAR || act == MV_HURT ? .2f : 1) * dt))); }      // not through walls
        if (!busy && now > next_attack) {
            int what = choose(far, aim.y - pos.y);
            float y;
            V3 to = aim;
            last_kind = what;
            if (what == LEAP) {
                to = vsub(aim, vmul(vunit((V3){ aim.x - pos.x, 0, aim.z - pos.z }), 3));
                to.y = pos.y;
                to = forest_clear(to, 8);
                if (ground(vup(to, 40), 120, pos.y, &y)) to.y = y;
            }
            void *d[] = { il2_str("frostatk"), net_int(what), net_v3(to), net_int(target) };
            net_send(d, 4, 1, 0);
            begin(what, to, target);
            if (what == LEAP) { pos = to; floor_y = to.y; }
            next_attack = now + length[what] / rate + (rage() ? .25 : .8);
        }
    }
    if (forest_shown() == 2) { V3 free = forest_around(pos, aim, 8, walking ? 14 * dt : 0); if (now > next_bump && walking && vdist(free, pos) > .05f) { next_bump = now + 1.6; air_dust(vlerp(free, aim, 8 / fmaxf(vdist(free, aim), 8)), 11); sfx("thud", pos, .9f, 50, .8f); } pos = free; }       // around trees and houses
    if (now > next_floor) { float y; next_floor = now + .2; if (ground(vup(pos, 30), 90, pos.y, &y)) floor_y = y; }
    pos.y += (floor_y - pos.y) * (1 - expf(-4 * dt));
    if (now > next_send) send_state(0);
}

static void die(void) { sfx_stop(voice, voice_name); on = 0; attack = act = -1; quiet = now_s() + 7.5; dying = now_s(); released = cues = 0; }

static void damage(int spot, int amount, int by)
{
    if (!on || spot < 0 || spot > NAPE || health[spot] <= 0 || (spot == NAPE && plates_left())) return;
    int known = 0;
    for (int i = 0; i < helped_n; i++) known |= helped[i] == by;
    if (!known && helped_n < 24) helped[helped_n++] = by;
    if (amount < 1) amount = 1;
    health[spot] = amount >= health[spot] ? 0 : health[spot] - amount;
    if (spot == NAPE && !regrown && health[NAPE] < most(NAPE) / 2) {
        regrown = 1;                                         // once: some of its ice grows back
        if (health[NAPE] < most(NAPE) * 2 / 5) health[NAPE] = most(NAPE) * 2 / 5;
        health[0] = health[1] = health[6] = most(0) * 3 / 4;
        next_attack = now_s() + 1.7;                         // it roars first
        send_state(1);
        frost_announce(S->furious);
        return;
    }
    if (health[spot] > 0) { if (spot == NAPE) send_state(0); return; }
    send_state(1);
    if (spot < NAPE) {
        char s[50];
        int left = plates_left();
        snprintf(s, sizeof s, "A plate broke! %d left", left);
        frost_announce(left ? s : S->open);
        return;
    }
    char won[60];
    snprintf(won, sizeof won, "The %s is beaten!", S->name);
    frost_announce(won);
    send_word("frostdead", 0);
    extra_boss_nape(on_joint('K', 0, 0, 0), at.y);
    pr_won_boss(S->stat, S->name);                           // the reward is for every player in the server, also those who never got a cut in
    send_word("frostwin", 0);
    die();
}

// ---- how it moves ----

static void turn(char g, float x, float y, float z) { tr_turn(joint(g), qturn(x, y, z)); }

static void set_pose(const Pose *p)
{
    game_place(go_transform(il2_held(root)), vup(at, -p->dip), qturn(0, facing, 0));
    turn('b', p->body[0], p->body[1], p->body[2]); turn('h', p->head[0], p->head[1], p->head[2]);
    turn('u', p->ur[0], p->ur[1], p->ur[2]); turn('v', p->ul[0], p->ul[1], p->ul[2]); turn('f', p->fr, 0, 0); turn('g', p->fl, 0, 0);
    turn('1', p->tr, 0, 0); turn('2', p->tl, 0, 0); turn('3', p->sr, 0, 0); turn('4', p->sl, 0, 0);
}

static V3 mouth_at(void) { return il2_alive(il2_held(root)) ? on_joint('h', S->mouth.x, S->mouth.y, S->mouth.z) : vup(at, S->middle); }

/// A sound from its mouth. One at a time.
static void speak(const char *what, float loud)
{
    sfx_stop(voice, voice_name);
    voice_name = what;
    voice = sfx(what, mouth_at(), loud, 24, S->pitch * rnd(.95f, 1.05f));
}

/// True once, as soon as its attack has come this far.
static int cue(int number, float when) { if (since() < when || cues & 1 << number) return 0; cues |= 1 << number; return 1; }

static V3 where(int actor, V3 otherwise);
static void pose(float dt, float speed, V3 me)
{
    V3 to = me;
    float near = vdist(me, at);
    if (attack == BEAM) to = beam_to;
    else if (attack >= 0) to = where(attack_on, attack_to);
    else for (int i = 0; i < people_n; i++) { float d = vdist(people[i].head, at); if (people[i].seen && d < near && !in_arena(people[i].head)) { near = d; to = people[i].head; } }
    V3 way = vsub(to, on_joint('h', S->eyes.x, S->eyes.y, S->eyes.z));
    float looky = angle_to(facing, yaw_of(way)), lookx = -atan2f(way.y, hypotf(way.x, way.z)) * 180 / PI;
    if (fabsf(looky) > 115) lookx = looky = 0;               // it can't look behind itself
    float when = attack >= 0 ? since() : (float)(now_s() - act_at);
    float rough = act == MV_ROAR || (act == MV_RISE && when > 2.3f) ? 1.2f : attack == RAIN || attack == BEAM || (attack == BURST && when < 1) ? .8f : rage() ? .25f : 0;
    Pose p;
    move_pose(&walk, &S->legs, attack >= 0 ? attack : act, when, dt, t_now(), speed, turned, lookx, looky, rough, &p);
    set_pose(&p);
}

/// What you hear and see while it comes out of the ground or roars.
static void acting(void)
{
    if (act < 0) return;
    double now = now_s();
    float s = (float)(now - act_at);
    if (act == MV_RISE) {
        if (!(act_cues & 1)) { act_cues |= 1; sfx("rumble", at, 1, 30, S->pitch); }
        if (s < 1.7f && now > next_fog) { next_fog = now + .08; V3 off = vmul(qrot(qturn(0, rnd(0, 360), 0), (V3){ 0, 0, 1 }), rnd(1, 6)); fog(vadd(at, off), vup(off, 5), .9f, 3.5f); if (rnd(0, 1) < .3f) shards(vadd(at, off), 1); }
        if (s > 1.6f && !(act_cues & 2)) { act_cues |= 2; sfx("break", vup(at, 5), 1, 22, S->pitch); shards(vup(at, 6), 12); }
        if (s > 2.3f && !(act_cues & 4)) { act_cues |= 4; speak("roar", 1); }
    }
    if (s > move_time(act)) act = -1;
}

/// Beaten: it reels, goes down on its knees and falls on its face.
static void fall(float dt)
{
    float s = (float)(now_s() - dying);
    if (!il2_alive(il2_held(root)) || s > 7) { remove_it(); return; }
    drop(&bar);
    drop(&beam);
    V3 ahead = qrot(qturn(0, facing, 0), (V3){ 0, 0, 1 });
    if (!(cues & 1)) { cues |= 1; speak("death", 1); shards(mouth_at(), 8); }
    if (s > 1.75f && !(cues & 2)) { cues |= 2; sfx("step", at, 1, 24, S->pitch * .75f); for (int i = 0; i < 5; i++) puff(vadd(at, vmul(rball(), 4)), 4, .9f); }
    if (s > 3.3f && !(cues & 4)) {
        cues |= 4;
        sfx("slam", at, 1, 30, S->pitch * .85f);
        sfx("break", at, .9f, 20, S->pitch * .8f);
        for (int i = 0; i < 6; i++) shards(vup(vadd(at, vmul(ahead, i * S->top / 6)), 1.5f), 5);
    }
    Pose p;
    move_pose(&walk, &S->legs, MV_DIE, s, dt, t_now(), 0, 0, 0, 0, s < 1 ? 1.5f : 0, &p);
    if (s > 4.4f) { float k = clamp01((s - 4.4f) / 2.4f); p.dip += k * k * 6; }            // it sinks away
    set_pose(&p);
}

// ---- hurting it ----

static int shown[8];
static int spot_at(V3 p, float reach)
{
    if (!frost_here() || (act == MV_RISE && now_s() - act_at < 1.7)) return -1;
    int best = -1, open = plates_left() == 0;
    for (int i = 0; i <= NAPE; i++) {
        if (health[i] <= 0 || (i == NAPE) != open) continue;
        float d = vdist(p, on_joint(i == NAPE ? 'K' : plates[i], 0, 0, 0)) - (i == NAPE ? 1.7f : 2);
        if (d < reach) { reach = d; best = i; }
    }
    return best;
}

static void hurt(int spot, int amount, int blade)
{
    puff(on_joint(spot == NAPE ? 'K' : plates[spot], 0, 0, 0), 2.5f, .35f);
    if (!blade) tell("%s %d", spot == NAPE ? "Core hit!" : S->core, amount);
    sfx("tink", on_joint(spot == NAPE ? 'K' : plates[spot], 0, 0, 0), 1, 6, S->pitch * rnd(.9f, 1.15f));
    walk.shake_v += spot == NAPE ? 130 : 70;
    if (am_host) { damage(spot, amount, my_actor); return; }
    void *d[] = { il2_str("frosthit"), net_int(spot), net_int(amount) };
    net_send(d, 3, 1, 0);
}

static void cut(void)
{
    for (int h = 0; h < 2; h++) {
        V3 e[5];
        if (!blade_edge(h, e)) continue;
        int spot = -1;
        for (int k = 0; k < 5 && spot < 0; k++) spot = spot_at(e[k], .45f);
        if (spot < 0 || !blade_in(CUT_FROST, h)) continue;
        int force = blade_power(h);
        blade_done(h, force, spot == NAPE ? WEAR_WEAK : WEAR_ARMOUR);
        hurt(spot, force, 1);
    }
}

/// A thunder spear went off here. Those with a nape are only hurt close to it, the others close to what counts just now.
void frost_speared(V3 p, int amount)
{
    kit_spear_now = 1; kit_spear_hit = 0;                    // what it hurts shows the game's number, like a cut of that strength
    if (rebels_here() || !kit_many()) frost_thrown(p, rebels_here() ? 5 : 3.5f, amount);
    else {
        ape_speared(p, amount); eren_speared(p, amount); jaw_speared(p, amount); colossal_speared(p, amount); rod_speared(p, amount); ymir_speared(p, amount); founder_speared(p, amount);
        if (!kit_spear_hit) frost_thrown(p, 4, amount);      // not at a nape: then at whatever of him can be hurt just now
    }
    kit_spear_now = 0;
}
/// The bone of a flare boss that is closest to this place. Returns which boss, or -1.
int frost_bone(V3 p, int *bone)
{
    float best = 1e9f, d;
    int found = -1, b;
    if (ape_here() && (d = ape_bone(p, &b)) < best) { best = d; found = 0; *bone = b; }
    if (eren_here() && (d = eren_bone(p, &b)) < best) { best = d; found = 1; *bone = b; }
    if (jaw_here() && (d = jaw_bone(p, &b)) < best) { best = d; found = 2; *bone = b; }
    if (colossal_here() && (d = colossal_bone(p, &b) * .3f) < best) { best = d; found = 3; *bone = b; }
    if (rod_here() && (d = rod_bone(p, &b) * .3f) < best) { best = d; found = 4; *bone = b; }
    if (ymir_here() && (d = ymir_bone(p, &b) * .3f) < best) { best = d; found = 5; *bone = b; }
    if (founder_here() && (d = founder_bone(p, &b) * .3f) < best) { best = d; found = 6; *bone = b; }
    return best < 8 ? found : -1;
}
int frost_bone_at(int boss, int bone, V3 *at, Q4 *turn)
{
    return boss == 0 ? ape_here() && ape_bone_at(bone, at, turn) : boss == 1 ? eren_here() && eren_bone_at(bone, at, turn) : boss == 2 ? jaw_here() && jaw_bone_at(bone, at, turn) : boss == 3 ? colossal_here() && colossal_bone_at(bone, at, turn) : boss == 4 ? rod_here() && rod_bone_at(bone, at, turn) : boss == 5 ? ymir_here() && ymir_bone_at(bone, at, turn) : founder_here() && founder_bone_at(bone, at, turn);
}

void frost_thrown(V3 p, float reach, int amount)
{
    creeps_thrown(p, reach, amount);
    if (beasts_here()) { beasts_thrown(p, reach, amount); if (!here_()) return; }
    if (rebels_here()) { rebels_thrown(p, reach, amount); return; }
    if (kit_many()) { if (ape_here()) ape_thrown(p, reach, amount); if (eren_here()) eren_thrown(p, reach, amount); if (jaw_here()) jaw_thrown(p, reach, amount); if (colossal_here()) colossal_thrown(p, reach, amount); if (rod_here()) rod_thrown(p, reach, amount); if (ymir_here()) ymir_thrown(p, reach, amount); if (founder_here()) founder_thrown(p, reach, amount); return; }
    if (mountain_here()) { mountain_thrown(p, reach, amount); return; }
    if (!here_() || now_s() < next_thrown) return;
    int spot = spot_at(p, reach);
    if (spot < 0) return;
    next_thrown = now_s() + .4;
    hurt(spot, amount, 0);
}

/// Where a boomerang should bend to: the open weak spot closest to where I point. 0 = there is none there.
int frost_aim(V3 from, V3 dir, float far, V3 *out)
{
    if (beasts_here() && (beasts_aim(from, dir, far, out) || !here_())) return beasts_aim(from, dir, far, out);
    if (rebels_here()) return rebels_aim(from, dir, far, out);
    if (kit_many()) {                                        // of all of them the one that I point at best
        float best = -1;
        V3 p;
        for (int i = 0; i < KITS; i++) {
            if (!kit_is(i) || !(i == KIT_APE ? ape_aim(from, dir, far, &p) : i == KIT_EREN ? eren_aim(from, dir, far, &p) : i == KIT_JAW ? jaw_aim(from, dir, far, &p) : i == KIT_COLOSSAL ? colossal_aim(from, dir, far, &p) : i == KIT_ROD ? rod_aim(from, dir, far, &p) : i == KIT_YMIR ? ymir_aim(from, dir, far, &p) : founder_aim(from, dir, far, &p))) continue;
            float d = vdot(vunit(vsub(p, from)), dir);
            if (d > best) { best = d; *out = p; }
        }
        return best > -1;
    }
    if (mountain_here()) return mountain_aim(from, dir, far, out);
    int open = plates_left() == 0, found = 0;
    float least = .8f;
    if (!here_()) return 0;
    for (int i = 0; i <= NAPE; i++) {
        if (health[i] <= 0 || (i == NAPE) != open) continue;
        V3 p = on_joint(i == NAPE ? 'K' : plates[i], 0, 0, 0), way = vsub(p, from);
        if (vlen(way) > far || vdot(vunit(way), dir) < least) continue;
        least = vdot(vunit(way), dir);
        *out = p;
        found = 1;
    }
    return found;
}

int frost_touches(V3 p)
{
    if (beasts_here() && (beasts_touches(p) || !here_())) return beasts_touches(p);
    if (rebels_here()) return rebels_touches(p);
    if (kit_many()) return ape_touches(p) || eren_touches(p) || jaw_touches(p) || colossal_touches(p) || rod_touches(p) || ymir_touches(p) || founder_touches(p);
    if (mountain_here()) return mountain_touches(p);
    if (!here_()) return 0;
    if (vdist(p, vup(at, 12)) > 24) return 0;
    for (int i = 0; i < 11; i++) {
        const Blob *o = &S->body[i];
        V3 a = tr_point(joint(o->g), o->a), l = vsub(tr_point(joint(o->g), o->b), a);
        if (vdist(p, vadd(a, vmul(l, clamp01(vdot(vsub(p, a), l) / fmaxf(1e-6f, vdot(l, l)))))) < o->wide + .5f) return 1;
    }
    return 0;
}

// ---- its attacks ----

static float line(V3 from, V3 to, V3 p)                      // how far a point, or the chest below it, is from a line
{
    V3 way = vsub(to, from);
    V3 q = vadd(from, vmul(way, clamp01(vdot(vsub(p, from), way) / fmaxf(.01f, vdot(way, way)))));
    return fminf(vdist(q, p), vdist(q, vup(p, -.5f)));
}

static V3 where(int actor, V3 otherwise) { int i = person_of(actor); return i >= 0 && people[i].seen ? people[i].head : otherwise; }

static void ray(V3 from, V3 to, float wide)
{
    if (wide <= 0) { drop(&beam); return; }
    if (!beam) beam = il2_hold(simple_thing(S->beam));
    void *tr = go_transform(il2_held(beam));
    if (!tr) return;
    game_place(tr, from, qlook(vsub(to, from)));
    game_scale(tr, (V3){ wide * 2, wide * 2, vdist(from, to) });
}

static void attacking(V3 head, float dt)
{
    if (attack < 0) return;
    float s = since();
    double now = now_s();
    V3 ahead = qrot(qturn(0, facing, 0), (V3){ 0, 0, 1 });
    // What you hear.
    if (attack == STOMP) { if (cue(0, .25f)) speak("growl", .9f); if (cue(1, 1.05f)) { sfx("slam", at, 1, 22, S->pitch); sfx("spikes", attack_to, .9f, 14, S->pitch); } }
    else if (attack == SNOWBALL) { if (cue(0, .92f)) sfx("throw", on_joint('f', 0, 0, 0), 1, 18, S->pitch); }
    else if (attack == LEAP) { if (cue(0, .05f)) speak("growl", 1); if (cue(1, .5f)) sfx("launch", at, 1, 22, S->pitch); if (cue(2, 1.55f)) { sfx("slam", attack_to, 1, 30, S->pitch); if (am_host) ruins_smash(vup(attack_to, 2), 10, 5); } }
    else if (attack == RAIN) { if (cue(0, .45f)) speak("roar", 1); }
    else if (attack == BEAM) { if (cue(0, .02f)) speak("charge", .9f); if (cue(1, .9f)) speak("beam", .9f); if (cue(2, 3.7f)) sfx_stop(voice, voice_name); }
    else if (attack == SWIPE) { if (cue(0, .1f)) speak("growl", .8f); if (cue(1, .45f)) sfx("throw", on_joint('f', 0, 0, 0), 1, 20, S->pitch * .75f); }
    else if (attack == BURST) { if (cue(0, .05f)) speak("charge", 1); if (cue(1, 1)) sfx("burst", vup(at, S->middle), 1, 28, S->pitch); }
    else if (attack == BREATH) { if (cue(0, .1f)) speak("growl", .8f); if (cue(1, 1)) speak("breath", 1); }
    if (attack == STOMP && !released && s > 1.05f) {
        released = 1;
        V3 way = vsub(attack_to, at);
        way.y = 0;
        way = vdot(way, way) > 1 ? vunit(way) : ahead;
        for (int l = -2; l <= 2; l++) {                      // three lines at once, five when it is furious
            if (!rage() && abs(l) == 2) continue;
            V3 side = qrot(qturn(0, l * 17, 0), way);
            for (int i = 0; i < 12; i++) add_spike(vadd(vadd(at, vmul(side, 4 + 4.6f * i)), vmul(rball(), .7f)), now + .055 * i);
        }
        for (int i = 0; i < 4; i++) puff(vadd(at, vmul(rball(), 3)), 3, .8f);
    } else if (attack == SNOWBALL && !released && s > 1.12f) {
        released = 1;
        V3 from = on_joint('f', S->hand.x, S->hand.y, S->hand.z), to = vup(where(attack_on, attack_to), -1), across = vunit(vcross((V3){ 0, 1, 0 }, vsub(to, from)));
        float takes = clampf(vdist(from, to) / 48, .55f, 1.8f);
        int more = rage() ? 2 : 1, k = 0;
        for (int i = -more; i <= more; i++) {
            while (k < 8 && shots[k].used) k++;
            if (k < 8) shots[k] = (Shot){ 0, from, vadd(to, vmul(across, i * 7)), now + .08 * abs(i), takes, 1 };
        }
    } else if (attack == LEAP && !released && s > 1.55f) {
        released = 1;
        for (int i = 0; i < 3; i++) if (!waves[i].from) { waves[i].at = attack_to; waves[i].from = now; break; }
        for (int i = 0; i < 18; i++) fog(vup(attack_to, 1), vmul(qrot(qturn(0, i * 20, 0), (V3){ 0, 0, 1 }), 27), 1.1f, 3);
        if (rage()) for (int i = 0; i < 10; i++) add_spike(vadd(attack_to, vmul(qrot(qturn(0, i * 36, 0), (V3){ 0, 0, 1 }), 9)), now + .25);
    } else if (attack == RAIN && s > .6f && s < 3.1f && now > next_drop) {
        next_drop = now + (rage() ? .1 : .16);
        // Around me, and now and then right where I am. The others see their own around them.
        V3 off = rball(), p = head;
        if (rnd(0, 1) >= .3f) { p.x += off.x * 13; p.z += off.z * 13; }
        float y;
        p.y = at.y;
        if (ground(vup(p, 30), 90, at.y, &y)) p.y = y;
        for (int i = 0; i < 24; i++) if (!drops[i].used) { drops[i] = (Drop){ 0, 0, p, now + .75, 1 }; break; }
    } else if (attack == BEAM) {
        V3 eyes = on_joint('h', S->eyes.x, S->eyes.y, S->eyes.z), want = vsub(vup(where(attack_on, beam_to), -.4f), beam_to);
        float step = (rage() ? 19 : 14) * dt, l = vlen(want);
        beam_to = l > step ? vadd(beam_to, vmul(want, step / l)) : vadd(beam_to, want);
        int hot = s > .9f && s < 3.7f;
        V3 end = vadd(eyes, vmul(vunit(vsub(beam_to, eyes)), 140));
        ray(eyes, end, s < .9f ? .06f : hot ? .5f : 0);
        if (hot) {
            if (now > next_fog) { next_fog = now + .1; puff(beam_to, 2.5f, .4f); }
            if (line(eyes, end, head) < 1.25f) hurt_me();
        }
    } else if (attack == SWIPE && s > .55f && s < .95f) {
        V3 shoulder = on_joint('u', 0, 0, 0), hand = on_joint('f', S->hand.x, S->hand.y, S->hand.z);
        if (now > next_fog) { next_fog = now + .04; puff(hand, 3.5f, .35f); }
        if (line(shoulder, vadd(hand, vmul(vunit(vsub(hand, shoulder)), 5)), head) < 3.2f) hurt_me();
    } else if (attack == BURST) {
        V3 middle = vup(at, S->middle);
        if (s < 1 && now > next_fog) { next_fog = now + .06; V3 off = vmul(vunit(rball()), 15); fog(vadd(middle, off), vmul(off, -2), .45f, 1.5f); }
        if (!released && s > 1.02f) {
            released = 1;
            for (int i = 0; i < 24; i++) fog(middle, vmul(vunit(rball()), 32), .5f, 4);
            if (vdist(head, middle) < 16) hurt_me();
        }
    } else if (attack == BREATH && s > 1 && s < 4) {
        V3 mouth = mouth_at(), way = vunit(vsub(attack_to, mouth)), me = vsub(head, mouth);
        float a = acosf(clampf(vdot(way, ahead), -1, 1)) * 180 / PI;       // only forward, and a little to the sides
        if (a > 50) way = vunit(vlerp(ahead, way, 50 / a));
        if (now > next_fog) { next_fog = now + .07; fog(mouth, vmul(vadd(way, vmul(rball(), .28f)), 22), 1.3f, 3.5f); }
        if (vlen(me) < 36 && vdot(vunit(me), way) > .9135f) {
            if (now > slow_until) tell("So cold! You are slow");
            slow_until = now + 2.5;
        }
    }
    if (s > length[attack]) { if (attack == BEAM) ray(at, at, 0); attack = -1; }
}

// ---- every frame ----

void frost_tick(float dt)
{
    effects(dt);
    rush_tick();
    beasts_tick(dt);
    ruins_tick();
    rip_tick(dt);
    breach_tick();
    forest_tick(dt);
    mountain_tick(dt);
    rebels_tick(dt);
    kit_tick();
    ape_tick(dt);
    eren_tick(dt);
    jaw_tick(dt);
    colossal_tick(dt);
    rod_tick(dt);
    ymir_tick(dt);
    founder_tick(dt);
    air_tick(dt);
    solo_tick(); hard_tick();
    if (!in_room) { if (on || root) remove_it(); return; }
    if (dying) { fall(dt); return; }
    if (!on) return;
    if (am_host) lead(dt); else if (now_s() - heard > 12) { remove_it(); return; }
    if (!il2_alive(il2_held(root))) {
        for (int i = 0; i < BONES; i++) { il2_drop(bone[i]); bone[i] = 0; }
        il2_drop(root); il2_drop(bar); il2_drop(fill);
        root = bar = fill = 0;
        wide_shown = 1;
        for (int i = 0; i < 8; i++) shown[i] = 1;
        if (!build()) return;
    }
    V3 before = at, head;
    float faced = facing;
    if (attack == LEAP) { float k = clamp01((since() - .55f) / 1); at = vup(vlerp(attack_from, attack_to, k), 68 * k * (1 - k)); }
    else at = vdist(at, pos) > 50 ? pos : vlerp(at, pos, 1 - expf(-8 * dt));
    facing += angle_to(facing, yaw) * (1 - expf(-9 * dt));
    float speed = attack == LEAP ? 0 : clampf(vdot(vsub(at, before), qrot(qturn(0, facing, 0), (V3){ 0, 0, 1 })) / dt, 0, 30);
    turned = angle_to(faced, facing) / dt;
    for (int i = 0; i < 8; i++) {
        int want = i < NAPE ? health[i] > 0 : plates_left() > 0;
        char g = i < NAPE ? plates[i] : 'N';
        if (want == shown[i]) continue;
        shown[i] = want;
        V3 p = on_joint(g, 0, 0, 0);
        go_show(il2_held(bone[strchr(order, g) - order]), want);
        if (!want) shards(p, i == NAPE ? 12 : 8);
    }
    for (int i = 0; i < NAPE; i++) {                         // something broke off: it flinches
        int is = health[i] > 0;
        if (had[i] && !is) { sfx("break", on_joint(plates[i], 0, 0, 0), 1, 16, S->pitch); if (act != MV_RISE) { act = MV_HURT; act_at = now_s(); speak("pain", 1); } }
        had[i] = is;
    }
    if (rage() && !was_rage && health[NAPE] > 0) { act = MV_ROAR; act_at = now_s(); speak("roar", 1); }
    was_rage = rage();
    if (!my_head(&head, 0)) return;
    pose(dt, speed, head);
    sfx_follow(voice, voice_name, mouth_at());
    if (walk.step) {                                         // a foot comes down
        V3 foot = on_joint(walk.step == 1 ? '3' : '4', S->foot.x, S->foot.y, S->foot.z);
        foot.y = at.y;
        sfx("step", foot, clamp01(.45f + speed * .03f), 14, S->pitch * rnd(.9f, 1.08f));
        puff(foot, 2.6f, .6f);
    }
    acting();
    float now = 0, all = 0;
    for (int i = 0; i < 8; i++) { now += health[i]; all += most(i); }
    void *tr = go_transform(il2_held(bar)), *f = go_transform(il2_held(fill));
    if (tr) game_place(tr, vup(at, S->top), qlook(vsub(vup(at, S->top), head)));
    int risen = act != MV_RISE;
    if (tr && risen != wide_shown) { wide_shown = risen; game_scale(tr, risen ? (V3){ 1, 1, 1 } : (V3){ .001f, .001f, .001f }); }
    if (!beasts_here()) boss_left = now / all;
    if (f) game_scale(f, (V3){ clampf(now / all, .001f, 1), 1, 1 });
    cut();
    attacking(head, dt);
    if (walking && attack != LEAP && head.y < at.y + 4.5f)   // its feet
        for (int i = 0; i < 2; i++) { V3 p = on_joint("34"[i], S->foot.x, S->foot.y, S->foot.z); if (hypotf(p.x - head.x, p.z - head.z) < S->foot_wide) hurt_me(); }
}

// ---- messages ----

int frost_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "rushwin")) { if (host && !am_host && n > 1 && il2_is(d[1], "Int32") && net_allowed(from, NET_RUSH, 30)) bosses_over(UNBOX(d[1], int32_t)); return 1; }
    if (ruins_message(from, host, d, n) || beasts_message(from, host, d, n)) return 1;
    if (bosspak_message(host, d, n)) return 1;                  // Doggo Bosses is not here: nothing of the seven is listened to
    if (kit_message(from, host, d, n) || mountain_message(from, host, d, n) || rebels_message(from, host, d, n) || ape_message(from, host, d, n) || eren_message(from, host, d, n) || jaw_message(from, host, d, n) || colossal_message(from, host, d, n) || rod_message(from, host, d, n) || ymir_message(from, host, d, n) || founder_message(from, host, d, n)) return 1;
    if (il2_text_is(d[0], "frost")) {
        if (!host || am_host || now_s() < quiet || n < 6 || !il2_is(d[1], "Vector3") || !il2_is(d[2], "Single") || !il2_is(d[3], "Boolean") || !il2_is(d[4], "Int32[]") || !il2_is(d[5], "Single")) return 1;
        V3 p = UNBOX(d[1], V3);
        float y = UNBOX(d[2], float), s = UNBOX(d[5], float);
        if (il2_count(d[4]) != 8 || !vfine(p) || !isfinite(y) || !isfinite(s)) return 1;
        int first = !on;
        kind = 0;
        if (first) arrive(p, fmodf(y, 360), n > 7 && il2_is(d[7], "Single") && UNBOX(d[7], float) >= 0 ? UNBOX(d[7], float) : 99);
        on = 1;
        heard = now_s();
        pos = p;
        yaw = fmodf(y, 360);
        walking = UNBOX(d[3], unsigned char) != 0;
        strength = clampf(s, .5f, 20);
        memcpy(health, il2_items(d[4]), sizeof health);
        if (first) { was_rage = rage(); for (int i = 0; i < 8; i++) had[i] = health[i] > 0; }
        return 1;
    }
    if (il2_text_is(d[0], "frostatk")) {
        if (!host || !here_() || n < 3 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Vector3")) return 1;
        int k = UNBOX(d[1], int32_t);
        V3 to = UNBOX(d[2], V3);
        if (k >= 0 && k < KINDS && vfine(to)) begin(k, to, n > 3 && il2_is(d[3], "Int32") ? UNBOX(d[3], int32_t) : -1);
        return 1;
    }
    if (il2_text_is(d[0], "frosthit")) {
        if (am_host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32") && net_few(from, NET_HITS, 4, .4)) damage(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), from);
        return 1;
    }
    if (il2_text_is(d[0], "frostdead")) { if (host && on) die(); return 1; }
    if (il2_text_is(d[0], "frostgone")) { if (host) remove_it(); return 1; }
    if (il2_text_is(d[0], "bossclock")) { if (host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Int32")) records_heard_time(UNBOX(d[1], int32_t), UNBOX(d[2], int32_t), n > 3 && il2_is(d[3], "Int32") ? UNBOX(d[3], int32_t) : -1, n > 4 && il2_is(d[4], "Int32") ? UNBOX(d[4], int32_t) : -1); return 1; }
    if (il2_text_is(d[0], "wrec2")) { if (n > 1 && il2_is(d[1], "String")) records_world_heard(from, d[1]); return 1; }
    if (il2_text_is(d[0], "bossover")) { if (host && n > 1 && il2_is(d[1], "Int32")) records_heard_over(UNBOX(d[1], int32_t)); return 1; }
    if (il2_text_is(d[0], "bossdeath")) { if (am_host && net_allowed(from, NET_BOSSDEATH, 4)) { const char *who = person_name(from); records_heard_death(who && *who ? who : "Somebody", n > 1 && il2_is(d[1], "Int32") ? UNBOX(d[1], int32_t) : -1); } return 1; }
    if (il2_text_is(d[0], "bosstime")) { if (host && n > 1 && il2_is(d[1], "Int32")) records_heard(UNBOX(d[1], int32_t), n > 2 && il2_is(d[2], "Int32") ? UNBOX(d[2], int32_t) : -1); return 1; }
    if (il2_text_is(d[0], "frostwin")) { if (host && net_allowed(from, NET_BOSSWON, 4)) { if (il2_alive(il2_held(root))) extra_boss_nape(on_joint('K', 0, 0, 0), at.y); pr_won_boss("frost", "Frost Titan"); } return 1; }
    return 0;
}
