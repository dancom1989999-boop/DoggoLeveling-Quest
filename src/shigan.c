// Fight for Shiganshina: a game for the host, only on that map. Everyone starts in a house on the main road and is led outside. The Colossal Titan breaks the outer gate, the game's own
// Armoured Titan runs in, and the players fight him while the Colossal Titan walks to the middle of the town and takes it apart.
// He wears his plates there: they and their rules are in plates.inc, and the hard Armoured Titan of the black flare wears them too.
// The same numbers and messages as Shigan.cs of the PC mod: change them only in both. The host counts. The house is shigan.txt, made by tools/shigan.py.
#include "shigan.h"
#include "air.h"
#include "arena.h"
#include "beasts.h"
#include "bosspak.h"
#include "breach.h"
#include "colossal.h"
#include "forest.h"
#include "frost.h"
#include "game.h"
#include "games.h"
#include "hooks.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "ruins.h"
#include "sfx.h"
#include "spears.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

enum { OFF, HOME, COMES, RUNS, FIGHTS, BEATEN };
#define HOME_LEAST 8.f                                       // in the house: at least,
#define HOME_MOST 25.f                                       // at most,
#define OUT_AFTER 14.f                                       // who is still inside then is put in front of the door
#define HOME_NEAR 9.f                                        // and so far away is outside
#define KICK_AT 7.f                                          // the Colossal Titan is there: he kicks,
#define GATE_AT 8.3f                                         // the gate breaks,
#define COMES_FOR 10.f                                       // the Armoured Titan comes
#define DASH 45.f
#define STOPS_AT 12.f
#define LANDS 1.2f
#define ASIDE 6.5f                                           // so wide he breaks houses
#define STEP_EVERY 30.f
#define STEP_FAR 40.f
#define CENTRE_FOR 240.f
#define WINS 7.f
#define TOWN 350                                             // so many houses down: nothing is left
#define NUMBERS 14
static const V3 home_at = { -8.4f, 0, 141.3f }, old_home = { -8.4f, 11.6f, 141.3f }, door = { -.8f, 0, 141.3f }, view_at = { 5.5f, 0, 170 }, giant_at = { 0, 0, 481 }, arm_at = { 3, 0, 500 }, centre = { 4, 0, 0 };

// ---- how it stands. The host's numbers; everybody else has them from his messages ----
static int phase, run, placed, soon, gate, kicked, dashing, runs, dead;
static double phase_at, centre_at, heard, next_send, next_full, next_dots, next_hits, land_at, roar_at, idle_since, back_at;
static float col_left, town01;
static V3 goal, dash_to, land_to, land_from, house_at;
static uint32_t house;

V3 shigan_goal(void) { return goal; }
int shigan_centre(void) { return centre_at > 0; }
static int map_ok(void) { return breach_map(); }
static float since(void) { return (float)(now_s() - phase_at); }
static float flat(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static void drop(uint32_t *h) { void *o = il2_held(*h); if (il2_alive(o)) game_destroy(o); il2_drop(*h); *h = 0; }
static void next(int to) { phase = to; phase_at = now_s(); soon = 1; }

// him and his plates, and the hard Armoured Titan of the black flare who wears them too
#include "plates.inc"
int shigan_game(void) { return phase != OFF; }
int shigan_on(void) { return phase != OFF || mode == BOSS; }
/// The plates of the game are off. Those of the hard one of the black flare are not mine.
static void bare(void) { if (mode != BOSS) plates_clear(); }

int shigan_start(void)
{
    void *co = il2_class("UnityEngine", "Component"), *ag = il2_class("UnityEngine.AI", "NavMeshAgent"), *tr = il2_class("UnityEngine", "Transform");
    k_arm = il2_class("", "NetworkArmouredTitanController");
    f_agent = il2_field(k_arm, "agent"); f_charging = il2_field(k_arm, "charging"); f_falling = il2_field(k_arm, "falling"); f_sight = il2_field(k_arm, "lineOfSight"); f_search = il2_field(k_arm, "searchingForTarget");
    f_target = il2_field(k_arm, "targetTransform"); f_nape = il2_field(k_arm, "nape"); f_blood = il2_field(k_arm, "napeBlood");
    m_speed = il2_method(ag, "get_speed", 0, 0); m_updp = il2_method(ag, "set_updatePosition", 1, 0); m_updr = il2_method(ag, "set_updateRotation", 1, 0); m_warp = il2_method(ag, "Warp", 1, 0);
    m_enabled = il2_method(il2_class("UnityEngine", "Behaviour"), "get_enabled", 0, 0);
    m_play = il2_method(il2_class("UnityEngine", "ParticleSystem"), "Play", 0, 0); m_rot = il2_method(tr, "get_rotation", 0, 0);
    m_kids = il2_method(co, "GetComponentsInChildren", 2, "Type"); m_name = il2_method(il2_class("UnityEngine", "Object"), "get_name", 0, 0);
    t_tr = il2_held(il2_hold(il2_type(tr))); t_box = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "BoxCollider")))); t_arm = il2_held(il2_hold(il2_type(k_arm)));
    (void)m_on;
    return hook(k_arm, "Update", 0, on_update, &old_update) + hook(k_arm, "HitTree", 0, on_tree, &old_tree) + hook(k_arm, "DismissArmoured", 0, on_dismiss, &old_dismiss)
         + hook(k_arm, "LegStrike", 2, on_leg, &old_leg) + hook(k_arm, "LegStrike_RPC", 2, on_leg_rpc, &old_leg_rpc) + hook(k_arm, "NapeHit", 1, on_nape, &old_nape)
         + hook(k_arm, "NapeHit_RPC", 1, on_nape_rpc, &old_nape_rpc) + hook(k_arm, "KnockDown_RPC", 1, on_knock, &old_knock);
}

// ---- the host starts and ends it ----

const char *shigan_why(void)
{
    if (!map_ok()) return "This game is only on the map Shiganshina of today";
    if (!bosspak_in()) return "This needs Doggo Bosses. Get it in the menu: Settings, Updates";
    return 0;
}
/// Another level, or nobody leads it any more.
static void forget(void)
{
    drop(&house);
    ruins_keep(old_home, 0); town_keep(home_at, 0);
    bare();
    phase = OFF;
    centre_at = land_at = roar_at = idle_since = back_at = next_send = next_full = 0;
    gate = kicked = dashing = runs = dead = 0;
    goal = giant_at; col_left = giant_at.z;
}
void shigan_begin(void)
{
    plates_end();                                            // the hard one of the black flare is the game's own again
    forget();
    frost_dismiss();
    run = 1 + rand() % ((1 << 20) - 1);
    plates_start(GAME); town01 = 1;
    next(HOME);
    frost_announce("Fight for Shiganshina! Go outside and follow the lights");
}
static double home_go;
static void over(void)
{
    int in = placed == run && run, won = phase == BEATEN;
    void *a = arm();
    phase = OFF; bare();                                     // from here on he is the game's own again
    if (am_host) { if (colossal_here()) colossal_dismiss(); if (a && !won) il2_call(il2_method(k_arm, "DismissArmoured", 0, 0), a, 0); }
    breach_close(0);
    forget();
    if (!in) return;
    spears_refill();
    home_go = now_s() + .5;
}
/// After the game everybody goes back to the normal start, but that is on top of the gate: only when the wall is whole again. Who stands in the hole goes into the town first.
static void goes_home(void)
{
    static void *m_find;
    if (home_go <= 0 || now_s() < home_go) return;
    if (!in_room || phase != OFF || inside() || im_dead()) { home_go = 0; return; }
    if (breach_made(0)) { home_go = now_s() + .5; teleport(view_at, 1); return; }
    home_go = 0;
    if (!m_find) m_find = il2_method(il2_class("UnityEngine", "GameObject"), "Find", 1, 0);
    void *n[] = { il2_str("PlayerSpawn") }, *s = m_find ? il2_call(m_find, 0, n) : 0;
    if (il2_alive(s)) teleport(game_pos(go_transform(s)), 1);
}
void shigan_end(void) { if (phase == OFF) return; if (am_host) net_msg(1, 0, "shig", "ii", 2, 0); over(); }
void shigan_left(void) { plates_end(); if (phase != OFF) over(); }

// ---- what everybody is told ----

static void send(int sure)
{
    double t = now_s();
    soon = 0; next_send = t + .25;
    float f[NUMBERS] = { run, phase, since(), legs | (down() ? 4 : 0) | (gate ? 8 : 0) | (centre_at > 0 ? 16 : 0), leg_hit[0], leg_hit[1], muscle[0], muscle[1], nape_n, nape_left / nape_all(), view, col_left, town01, down_until > t ? (float)(down_until - t) : 0 };
    net_msg(sure, 0, "shig", "iF", 0, f, NUMBERS);
}
int shigan_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "armh")) return plates_message(from, host, d, n);
    if (!il2_text_is(d[0], "shig")) return 0;
    if (n < 3 || !il2_is(d[1], "Int32")) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == 0 && host && !am_host && il2_is(d[2], "Single[]") && il2_count(d[2]) >= NUMBERS) {
        float f[NUMBERS];
        memcpy(f, il2_items(d[2]), sizeof f);
        for (int i = 0; i < NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int p = (int)f[1], bits = (int)f[3], was_legs = legs, was_nape = nape_n, g = bits & 8;
        if (!map_ok() || p <= OFF || p > BEATEN) return 1;
        if ((int)f[0] != run || phase == OFF) { forget(); plates_start(GAME); run = (int)f[0]; was_legs = was_nape = 0; }
        if (p != phase || fabsf(since() - f[2]) > 1) phase_at = t - fmaxf(0, f[2]);
        phase = p; legs = bits & 3;
        if (bits & 16 && centre_at <= 0) centre_at = t;
        leg_hit[0] = (int)f[4]; leg_hit[1] = (int)f[5]; muscle[0] = f[6]; muscle[1] = f[7]; nape_n = (int)clampf(f[8], 0, NAPE_SPEARS); nape_left = f[9]; view = (int)f[10]; col_left = f[11]; town01 = f[12];
        down_until = f[13] > 0 ? t + f[13] : 0;
        if (g && !gate) { gate = 1; breach_open(0, phase == COMES); }
        heard = t;
        if (was_legs != legs || was_nape != nape_n) breaks(1);
    } else if (op == 1 && am_host && n > 3 && il2_is(d[2], "Int32") && il2_is(d[3], "Vector3")) {
        int part = UNBOX(d[2], int32_t);
        V3 at = UNBOX(d[3], V3);
        if (phase != OFF) spear_from(from, part, at);
    } else if (op == 2 && host && !am_host && phase != OFF) over();
    return 1;
}

const char *shigan_status(void)
{
    static char s[260];
    int n;
    if (phase == OFF) return "";
    if (phase != FIGHTS) return phase == HOME ? "Go outside and follow the lights" : phase == COMES ? "Look at the outer gate!" : phase == RUNS ? "The Armoured Titan is coming!" : "The Armoured Titan is beaten!";
    n = plates_line(s, sizeof s);
    if (centre_at > 0) snprintf(s + n, sizeof s - n, ". The Colossal Titan destroys the town: %d%% is left", (int)ceilf(100 * town01));
    else snprintf(s + n, sizeof s - n, ". The Colossal Titan is %.0f m from the middle of the town", col_left);
    return s;
}

// ---- the host: what counts ----

int shigan_blast(V3 at) { return plates_blast(at); }
/// For plates.inc: spears and cuts count now; I move him myself now; what has changed goes to everybody, at once or with the next numbers.
static int game_fights(void) { return phase == FIGHTS; }
static int game_holds(void) { return runs || dashing || land_at > 0; }
static void game_told(int sure) { if (sure) send(1); else soon = 1; }
/// The host: his nape is cut through. The game's own end of him is on its way.
static void game_beaten(void)
{
    next(BEATEN); send(1);
    frost_announce("The Armoured Titan is beaten! Shiganshina is saved");
    games_shigan_won();
    if (colossal_here()) colossal_dismiss();
}

// ---- the host: how it goes on ----

static int nearest(V3 from, V3 *at)
{
    float best = 1e9f;
    int any = 0;
    *at = view_at;
    for (int i = 0; i < people_n; i++) {
        V3 h;
        if (people[i].mine) { if (!my_head(&h, 0)) continue; } else if (people[i].seen) h = people[i].head; else continue;
        if (in_arena(h) || flat(h, from) >= best) continue;
        best = flat(h, from); *at = h; any = 1;
    }
    at->x = clampf(at->x, -330, 330); at->z = clampf(at->z, -400, 400);
    return any;
}
static V3 street(V3 p) { float y; if (ground((V3){ p.x, 40, p.z }, 80, 0, &y)) p.y = fminf(y, 2); return p; }
static void land(void *tr)
{
    static void *m_sample;
    dashing = 0; land_to = land_from = game_pos(tr); land_at = now_s() + LANDS;
    if (!m_sample) m_sample = il2_method(il2_class("UnityEngine.AI", "NavMesh"), "SamplePosition", 4, "Vector3,,Single,Int32");
    struct { V3 at, normal; float dist; int mask, hit; } on;
    memset(&on, 0, sizeof on);
    float far = 40;
    int all = -1;
    void *a[] = { &land_from, &on, &far, &all }, *r = m_sample ? il2_call(m_sample, 0, a) : 0;
    if (r && UNBOX(r, unsigned char) && vfine(on.at)) land_to = on.at;
}
/// His way in, and his dashes: then I move him, straight on and through houses. His place goes to everyone with the game's own messages.
static void moves(float dt)
{
    static void *m_root;
    if (!m_root) m_root = il2_method(il2_class("UnityEngine", "Transform"), "get_root", 0, 0);
    void *a = arm(), *tr = il2_call(m_root, game_transform(a), 0), *agent = il2_ref(a, f_agent);
    double t = now_s();
    if (!tr || !il2_alive(agent)) return;
    int charging = il2_bool(a, f_charging);
    V3 at = game_pos(tr);
    void *sp = il2_call(m_speed, agent, 0);
    float speed = sp ? UNBOX(sp, float) : 0;
    if (roar_at > 0 && t > roar_at) { roar_at = 0; nearest(at, &dash_to); photon_rpc(a, "StartCharge_RPC", 0, 0, 0); land_at = 0; return; }
    if (!dashing && charging && speed > 30) {
        dashing = 1; land_at = 0;
        if (!runs) { void *to = il2_ref(a, f_target); dash_to = il2_alive(to) ? game_pos(to) : view_at; if (!vfine(dash_to)) dash_to = view_at; }
        set_bool(agent, m_updp, 0); set_bool(agent, m_updr, 0);
    }
    if (dashing && !charging) land(tr);                      // he was brought down on his way
    if (dashing) {
        V3 way = { dash_to.x - at.x, 0, dash_to.z - at.z };
        float far = vlen(way);
        if (far < STOPS_AT) {
            land(tr);
            il2_set_bool(a, f_charging, 0); il2_set_bool(a, f_sight, 1); il2_set_bool(a, f_search, 0); runs = 0;
            photon_rpc(a, "StopCharge_RPC", 0, 0, 0);
            if (phase == RUNS) next(FIGHTS);
        } else {
            way = vunit(way);
            V3 p = vadd(at, vmul(way, fminf(DASH * dt, far))), g = street(p);
            p.y = at.y + clampf(g.y - at.y, -12 * dt, 12 * dt);      // the street, not the roofs
            V3 f = game_forward(tr);
            float y = yaw_of(f);
            y += clampf(angle_to(y, yaw_of(way)), -240 * dt, 240 * dt);
            game_place(tr, p, qturn(0, y, 0));
            if (t > next_hits) { next_hits = t + .08; ruins_smash(vup(vadd(p, vmul(way, 6)), 4), ASIDE, 4); }
        }
    } else if (land_at > 0) {                                // to the closest place where he can walk by himself
        float k = clamp01(1 - (float)(land_at - t) / LANDS);
        game_place(tr, vlerp(land_from, land_to, k), qturn(0, yaw_of(game_forward(tr)), 0));
        if (k >= 1) {
            void *on = il2_call(m_enabled, agent, 0), *w[] = { &land_to };
            land_at = 0;
            if (on && UNBOX(on, unsigned char)) {
                if (m_warp) il2_call(m_warp, agent, w);
                else {                                       // the Quest game has no Warp: an agent that is switched on again begins where its body stands
                    static void *m_put;
                    if (!m_put) m_put = il2_method(il2_class("UnityEngine", "Behaviour"), "set_enabled", 1, 0);
                    set_bool(agent, m_put, 0); set_bool(agent, m_put, 1);
                }
            }
            set_bool(agent, m_updp, 1); set_bool(agent, m_updr, 1);
        }
    } else if (phase == FIGHTS && !down() && !il2_bool(a, f_sight)) {      // he has lost everybody: he runs to the closest one
        V3 x;
        if (idle_since <= 0) idle_since = t;
        if (t - idle_since > 2) { idle_since = 0; if (nearest(at, &x)) { runs = 1; roar_at = t; } }
    } else idle_since = 0;
}
/// Step by step to the middle of the town: one step each 30 seconds.
static void giant_steps(void)
{
    int left, all, n = (int)(since() / STEP_EVERY) + 1;
    goal = (V3){ centre.x, 0, fmaxf(centre.z, giant_at.z - n * STEP_FAR) };
    col_left = flat(colossal_at(), centre);
    ruins_homes(&left, &all);
    town01 = clamp01(1 - (all - left) / (float)TOWN);
    if (centre_at <= 0 && col_left < 12) { centre_at = now_s(); soon = 1; frost_announce("The Colossal Titan is in the middle of the town! Be quick!"); }
    if (town01 <= 0 || (centre_at > 0 && now_s() - centre_at > CENTRE_FOR)) { frost_announce("Shiganshina has fallen"); games_stop("Shiganshina has fallen. The titans win"); }
}
static void lead(float dt)
{
    double t = now_s();
    if (phase == HOME) {
        int all = 1;
        for (int i = 0; i < people_n; i++) { V3 h; if (people[i].mine ? my_head(&h, 0) : people[i].has_mod && people[i].seen && (h = people[i].head, 1)) if (!in_arena(h) && flat(h, home_at) < HOME_NEAR) all = 0; }
        if (since() > HOME_MOST || (all && since() > HOME_LEAST)) { next(COMES); colossal_comes(giant_at, 180); }
    } else if (phase == COMES) {
        if (since() > KICK_AT && !kicked) { kicked = 1; colossal_kicks(); }
        if (since() > GATE_AT && !gate) { gate = 1; breach_open(0, 1); frost_announce("The gate is broken!"); send(1); }
        if (since() > COMES_FOR) {
            static void *m_get;
            unsigned char yes = 1;
            if (!m_get) m_get = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponentInChildren", 2, "Type");
            void *go = games_make("networkArmouredTitan", arm_at, 180), *c[] = { t_arm, &yes }, *a = il2_alive(go) ? il2_call(m_get, go, c) : 0;
            if (!il2_alive(a)) { games_stop("The Armoured Titan could not come"); return; }
            arm_h = il2_hold(a); view = photon_id(a); runs = 1; roar_at = t + .5;
            next(RUNS);
            frost_announce("The Armoured Titan! Spears at his legs, then cut behind his knee");
        }
    } else if (phase == RUNS || phase == FIGHTS) {
        if (!arm()) { games_stop("The Armoured Titan is gone"); return; }
        if (!colossal_here() && since() > 1) { games_stop("The Colossal Titan is gone"); return; }
        moves(dt);
        if (phase == FIGHTS) giant_steps();
    } else if (phase == BEATEN && since() > WINS) { games_stop("Shiganshina is saved"); return; }
    if (phase == OFF) return;
    if (t > next_full) { next_full = t + 2; send(1); } else if (soon || t > next_send) send(soon);
}

// ---- what everybody sees ----

__asm__(".section .rodata\n.global shigan_txt\n.hidden shigan_txt\nshigan_txt:\n.incbin \"" SRC "/shigan.txt\"\n.byte 0\n.previous\n");
extern const char shigan_txt[];
static int build(void)
{
    static uint32_t colours[32];
    int cn = 0, boxes = 0;
    if (il2_alive(il2_held(house))) return 1;
    il2_drop(house); house = 0;
    breach_ready();                                          // the shape of the wall is read while they are still inside
    if (!models_ready()) return 0;
    ruins_keep(old_home, 1);                                 // the game's own house there is hidden as long as ours stands
    town_keep(home_at, 1);                                   // and the one of the better map (2.0.0 left it standing: you were shut in)
    house_at = street(home_at);
    void *go = thing("DoggoLeveling_StartHouse", 0, house_at, 0, 0), *tr = go_transform(go);
    if (!tr) return 0;
    for (int pass = 0; pass < 2; pass++) {                   // first the colours, then the boxes: all in one shape
        if (pass) mesh_start();
        for (const char *p = shigan_txt; *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : "") {
            float v[9];
            char paint[16], name[16];
            int solid, i = 0;
            if (*p != 'b' || sscanf(p, "b %f %f %f %f %f %f %f %f %f %15s %d %15s", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, paint, &solid, name) != 12) continue;
            uint32_t c = (uint32_t)strtoul(paint, 0, 16);
            while (i < cn && colours[i] != c) i++;
            if (!pass) { if (i == cn && cn < 32) colours[cn++] = c; continue; }
            V3 at = { v[0], v[1], v[2] }, half = { v[3], v[4], v[5] };
            Q4 q = qturn(v[6], v[7], v[8]);
            mesh_box(at, half, q, i < cn ? i : 0, cn);
            boxes++;
            if (!solid) continue;
            void *w = thing("wall", tr, at, 0, 0);
            if (!w) continue;
            tr_turn(go_transform(w), q);
            game_scale(go_transform(w), vmul(half, 2));
            game_add(w, t_box);
        }
    }
    void *mesh = mesh_done(), *mat = mesh ? material_of(colours, cn, 0) : 0;
    if (mat) thing("look", tr, (V3){ 0, 0, 0 }, mesh, mat);
    house = il2_hold(go);
    say("the start house: %d boxes, %d colours", boxes, cn);
    return 1;
}
/// Soft lights on the ground from the door to the place with the view. They run ahead, and nothing stands in the way.
static void lights(void)
{
    double t = now_s();
    if (t < next_dots) return;
    next_dots = t + .12;
    float far = vdist(door, view_at);
    if (house && phase == HOME) for (int i = 0; i < 4; i++) {      // from the middle of the room to the door
        V3 p = vlerp(vadd(house_at, (V3){ 1.5f, 0, 0 }), (V3){ door.x, house_at.y, door.z }, (i + fmodf((float)fmod(t, 1000) * 7, 4) / 4) / 4);
        p.y += .45f; air_add(&(Air){ AIR_GLOW, 1, p, { 0, 0, 0 }, .3f, .4f, .3f, 0, 0, 0, 0xFFD880C0 });
    }
    for (float s = fmodf((float)fmod(t, 1000) * 7, 4); s < far; s += 4) { V3 p = vlerp(door, view_at, s / far); p.y = .35f; air_add(&(Air){ AIR_GLOW, 1, p, { 0, 0, 0 }, .3f, .55f, .4f, 0, 0, 0, 0xFFD880C0 }); }
    for (int i = 0; i < 6; i++) air_add(&(Air){ AIR_GLOW, 1, vadd(view_at, qrot(qturn(0, i * 60 + (float)fmod(t * 50, 360), 0), (V3){ 0, .35f, 1.8f })), { 0, 0, 0 }, .3f, .5f, .4f, 0, 0, 0, 0xFFE8B0C0 });
}
/// Where somebody starts who comes later, or who was killed: on the main road, a good way from him.
static V3 back_to(void)
{
    float z = arm() ? game_pos(game_transform(arm())).z : 260;
    z = z > 60 ? clampf(z - 75, -60, view_at.z) : clampf(z + 75, -60, view_at.z);
    return street((V3){ 5.5f, 0, z });
}
static const V3 start_at = { 0, 0, 454 };                    // the game's start is on top of the gate, and there the Colossal Titan stands
#define FRESH_FOR 4
static double fresh_until;
int shigan_fresh(void) { return phase != OFF && (now_s() < fresh_until || dead); }
static void me(void)
{
    int killed = im_dead(), in = phase == HOME && since() < HOME_MOST - 5;
    if (dead && !killed) back_at = now_s() + .4;             // the game puts me on the wall, and there is a hole in it now
    dead = killed;
    V3 h;
    if (gate && back_at <= 0 && !killed && my_head(&h, 0) && flat(h, start_at) < 6 && h.y > 40) back_at = now_s() + .4;
    if (back_at > 0) fresh_until = now_s() + FRESH_FOR;
    if (back_at > 0 && now_s() > back_at && !killed && (phase == HOME || teleport(back_to(), 1))) back_at = 0;      // again and again until it works
    static double next_out;
    if (house && !killed && placed == run && (phase != HOME || since() > OUT_AFTER) && now_s() > next_out && my_head(&h, 0)) {      // nobody stays shut in
        V3 l = vsub(h, house_at);
        if (fabsf(l.x) < 6.1f && fabsf(l.z) < 5.1f && l.y < 6) { next_out = now_s() + 1.5; V3 to = street((V3){ door.x + 1.2f, 0, door.z }); to.y += .2f; teleport(to, 1); }
    }
    if (placed == run || killed || inside() || (!house && phase == HOME)) return;
    int k = my_actor % 12;
    if (!teleport(in ? vadd(house_at, (V3){ 1.9f + k % 3 * 1.2f, .16f, k / 3 % 4 * .8f - 1.6f }) : back_to(), 1)) return;
    placed = run;
    spears_refill();
    tell("%s", phase == HOME ? "Go outside and follow the lights. You have thunder spears at your hips" : shigan_status());
}

void shigan_tick(float dt)
{
    plates_tick(dt);
    goes_home();
    if (phase == OFF) return;
    if (!in_room || !game_player()) { forget(); return; }
    if (!map_ok()) { forget(); return; }
    if (dt <= 0) return;
    if (dt > .1f) dt = .1f;
    find();
    if (am_host) lead(dt); else if (now_s() - heard > 12) { over(); return; }
    if (phase == OFF) return;
    if (build() && phase <= COMES) lights();
    dress(); falls(dt);
    me();
}
