#include "elo.h"
#include "arena.h"
#include "arenart.h"
#include "dungeon.h"
#include "forest.h"
#include "game.h"
#include "games.h"
#include "models.h"
#include "net.h"
#include "party.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "rooms.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#define TEXTFILE(name, file) __asm__(".section .rodata\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.byte 0\n.previous\n"); extern const char name[]
TEXTFILE(gym_txt, "gym.txt");
TEXTFILE(paint_txt, "paint.txt");
TEXTFILE(flags_txt, "flags.txt");
TEXTFILE(colosseum_txt, "colosseum.txt");
TEXTFILE(fort_txt, "fort.txt");
TEXTFILE(dungeon_txt, "dungeon.txt");
TEXTFILE(zombies_txt, "zombies.txt");
TEXTFILE(castle_txt, "castle.txt");
TEXTFILE(hall_txt, "hall.txt");
TEXTFILE(parkour_txt, "parkour.txt");
TEXTFILE(lobby_txt, "lobby.txt");
TEXTFILE(village_txt, "village.txt");
static const char *const names[A_KINDS] = { "", "gym", "paint", "flags", "colosseum", "fort", "dungeon", "zombies", "castle", "hall", "parkour", "lobby", "village" }, *const files[A_KINDS] = { "", gym_txt, paint_txt, flags_txt, colosseum_txt, fort_txt, dungeon_txt, zombies_txt, castle_txt, hall_txt, parkour_txt, lobby_txt, village_txt };
static const float halfx[A_KINDS] = { 0, 32, 40, 38, 30, 40, 24, 24, 24, 32, 44, 28, 75 }, halfz[A_KINDS] = { 0, 21, 26, 24, 30, 26, 24, 24, 24, 21, 26, 22, 55 }, tall[A_KINDS] = { 0, 16, 14, 14, 16, 14, 11, 11, 11, 12, 14, 9, 18 };
static float obstacles[90];
static int obstacle_n, built_room, mark_n;
static Mark marks[100];
int arena_marks(const Mark **m) { *m = marks; return mark_n; }
int arena_room(void) { return built_room; }
int arena_obstacles(const float **xzr) { *xzr = obstacles; return obstacle_n; }
int arena_paints(void) { int k = arena_kind(); return k == A_PAINT || k == A_FORT || k == A_VILLAGE; }

typedef struct { V3 at, half; Q4 turn; int solid, paint; } Box;
#define MOST_BOXES 780
static Box boxes[MOST_BOXES];
static int box_n, kind, off_kind, red, blue, shown_red = -1, shown_blue = -1;
static uint32_t root, signs[2];
static V3 place, off_place, back, spot;
static int has_back, has_spot;
static double next, go_by, next_score;
static void *t_box;

int side_of(const Teams *t, int actor) { for (int i = 0; i < t->n; i++) if (t->actor[i] == actor) return t->side[i]; return -1; }
int arena_kind(void) { return il2_alive(il2_held(root)) ? kind : A_NONE; }
V3  arena_place(void) { return place; }
static int in_it(V3 p) { p = vsub(p, place); return fabsf(p.x) < halfx[kind] + .5f && fabsf(p.z) < halfz[kind] + .5f && p.y > -1 && p.y < tall[kind] + .5f; }
int in_arena(V3 p) { return arena_kind() && in_it(p); }
int inside(void) { V3 p; return arena_kind() && my_place(&p) && in_it(p); }
static int boss(void) { return !in_room || am_host; }

void arena_init(void) { t_box = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "BoxCollider")))); }

const char *arena_status(void)
{
    static char s[90];
    static const char *const what[A_KINDS] = { "", "gym", "paintball map", "flag arena", "colosseum", "paintball fort", "dungeon", "graveyard", "castle", "sports hall", "parkour", "lobby", "prop hunt village" };
    if (!arena_kind()) return "Nothing is open yet.";
    snprintf(s, sizeof s, "The %s is open. Red %d - Blue %d", what[kind], red, blue);
    return s;
}

V3 arena_base(int side) { float s = side ? -1 : 1; return kind == A_FLAGS ? (V3){ 31 * s, 1.12f, 0 } : (V3){ 26 * s, 1.3f, 0 }; }
V3 arena_spot(int side, int k)
{
    float s = side ? -1 : 1, z = k % 5 - 2;
    if (kind == A_FLAGS) return (V3){ s * (33.8f - k / 5 % 2 * 1.4f), 1.03f, z * 2.1f };
    if (kind == A_PAINT || kind == A_FORT) return (V3){ s * (36 + k / 5 % 2 * 2), 0, z * 4.5f };
    if (kind == A_COLOS) return (V3){ s * (23 + k / 5 % 2 * 2), 0, z * 2.2f };
    if (A_FIGHTS(kind)) return (V3){ z * 1.6f, 0, -19 - k / 5 % 2 * 1.5f };
    if (kind == A_HALL) return built_room == 3 ? (V3){ -15 - k / 5 % 2 * 1.5f, 0, z * 1.3f } : built_room == 2 ? (V3){ s * (4 + k / 5 % 2 * 2.5f), 0, z * 1.6f } : (V3){ s * (10 + k / 5 % 2 * 4), 0, z * 3.4f };
    if (kind == A_PARKOUR) return (V3){ -41 + k / 5 % 2 * 1.6f, 1.25f, z * 1.1f + (side == 2 ? -16 : side == 0 ? 16 : 0) };
    if (kind == A_VILLAGE) return (V3){ s * (70 + k / 5 % 2 * 2.2f), 0, z * 4.5f };
    if (kind == A_LOBBY) return (V3){ 14 + k / 5 % 2 * 2, 0, z * 1.8f - 6 };
    return (V3){ s * (13 + k / 5 * 2), 0, z * 3 };
}

// ---- opening, going in and out ----

static void build(V3 at, int k);
static int off_room = 1;
static int has_rooms(int k) { return A_FIGHTS(k) || k == A_HALL; }
static int wanted_room(void) { void *v = room_prop("dgRoom"); return in_room ? il2_is(v, "Int32") ? UNBOX(v, int32_t) : 1 : off_room; }
void arena_room_put(int n) { off_room = n; next = 0; if (in_room) room_put("dgRoom", net_int(n), 0, 0); }

static int wanted(V3 *at)
{
    if (!in_room) { *at = off_place; return off_kind; }
    void *p = room_prop("dgGym"), *k = room_prop("dgArena");
    if (!il2_is(p, "Vector3")) return A_NONE;
    *at = UNBOX(p, V3);
    if (!vfine(*at)) return A_NONE;
    if (il2_is(k, "String")) for (int i = 1; i < A_KINDS; i++) if (il2_text_is(k, names[i])) return i;
    return A_GYM;
}

void arena_open(int k)
{
    V3 p, me;
    if (!boss()) { not_host("open it"); return; }
    if (elo_on()) { note("Not during a ranked race"); return; }
    if (!my_place(&me)) { note("Go into a level first"); return; }
    if (wanted(&p) != k) {
        if (k == A_DUNGEON) arena_room_put(1); else if (A_FIGHTS(k)) arena_room_put(0); else if (k == A_HALL) arena_room_put(off_room >= 1 && off_room <= 3 ? off_room : 1);      // the sport that was asked for a moment ago, not the one that stands there now
        if (inside()) p = place; else { p = vup(me, 150); if (cave_deep_here()) p.y = 300; }      // above the highest cave, and below where the game takes you back
        if (in_room) room_put("dgGym", net_v3(p), "dgArena", il2_str(names[k])); else { off_place = p; off_kind = k; }
        red = blue = 0;
        static const char *const say_it[A_KINDS] = { "", "The gym is open! Menu: Play", "The paintball map is open! Menu: Play", "The flag arena is open! Menu: Play", "The colosseum is open! Menu: Play", "The paintball fort is open! Menu: Play", "The dungeon is open! Menu: Play", "The graveyard is open! Menu: Play", "The castle is open! Menu: Play", "The sports hall is open! Menu: Play", "The parkour is open! Menu: Play", "The lobby is open! Menu: Play", "The prop hunt village is open! Menu: Play" };
        if (in_room) { tell("%s", say_it[k]); net_say(say_it[k]); }
    }
    go_by = now_s() + 8;                                     // as soon as it is built
    next = 0;
}

void arena_close(void)
{
    if (!boss()) { not_host("close it"); return; }
    if (in_room) room_put("dgGym", 0, "dgArena", 0);
    off_kind = A_NONE;
    next = 0;
}

void arena_bring(void) { if (am_host && arena_kind()) { go_by = now_s() + 8; net_msg(1, 0, "gymgo", ""); } }
void arena_send_to(V3 local) { spot = local; has_spot = 1; go_by = now_s() + 8; }

void arena_enter(void)
{
    if (!arena_kind()) { note("Nothing is open yet"); return; }
    int in = inside();
    if (in && !has_spot) return;
    V3 was, to = has_spot ? spot : kind != A_GYM ? arena_spot(my_actor % 2, my_actor / 2) : (V3){ my_actor % 7 * 1.5f - 4.5f, 0, -4.5f };
    int known = my_place(&was);
    has_spot = 0;
    if (!teleport(vadd(place, to), 1)) { tell("Not now: you are dead or grabbed"); return; }
    if (in) return;
    back = was;
    has_back = known;
    tell("%s", arena_paints() ? "Trigger = shoot, grip = reload. A hit knocks them out" : kind == A_FLAGS ? "Bring the other flag to your base" : kind == A_COLOS ? "The colosseum. Stand on the hill in the middle" : A_FIGHTS(kind) ? "Left grip = take a potion, bomb or knife" : kind == A_PARKOUR ? "Jump from place to place. Gold = checkpoint. Don't fall into the slime" : kind == A_LOBBY ? "The lobby. Stand at the counter to shoot at the targets"
        : kind == A_HALL ? built_room == 3 ? "Bowling: hold a grip button near the ball, let go to roll it" : built_room == 2 ? "Volleyball: hit the ball with your hands" : "Football: run into the ball, or hit it with your hands" : "Hold a grip button near a ball, let go to throw");
}

void arena_leave(void)
{
    if (!inside()) return;
    V3 to = back;
    if (!has_back) { to = vup(place, -150); float y; if (ground(vup(place, -3), 400, place.y - 150, &y)) to.y = y + 1.5f; }
    if (teleport(to, 0)) { has_back = 0; hooks_allowed(1); }
}

void arena_spot_for(int actor, int side, int k) { V3 p = arena_spot(side != 0, k); if (actor == my_actor) arena_send_to(p); else net_msg(1, actor, "gymspot", "v", p); }
void arena_spots(const Teams *t)
{
    int n[2] = { 0, 0 };
    for (int i = 0; i < t->n; i++) {
        int side = t->side[i] ? 1 : 0;
        V3 p = arena_spot(side, n[side]++);
        if (t->actor[i] == my_actor) arena_send_to(p); else net_msg(1, t->actor[i], "gymspot", "v", p);
    }
}

// ---- building it ----

static void gone(void)
{
    void *g = il2_held(root);
    if (il2_alive(g)) game_destroy(g);
    for (int i = 0; i < 2; i++) { void *t = il2_held(signs[i]); if (il2_alive(t)) { static void *m; if (!m) m = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0); void *go = il2_call(m, t, 0); if (il2_alive(go)) game_destroy(go); } il2_drop(signs[i]); signs[i] = 0; }
    il2_drop(root);
    root = 0;
    shown_red = shown_blue = -1;
    balls_gone();
    paint_clear();
    ctf_clear();
    dungeon_clear();
    rooms_clear();
    party_clear();
}

/// Other graphics: the same place is built again, right away.
void arena_again(void)
{
    if (!arena_kind()) return;
    V3 at = place;
    int k = kind;
    gone();
    build(at, k);
}

/// Very good and The best: small stones and tiles that lie around, in the colours that are there already.
static void scatter(int k)
{
    uint32_t dice = (uint32_t)(k * 101 + built_room);
    int n = quality() == 5 ? 280 : 110;
    float x[4];
    if (k == A_GYM) return;
    for (int i = 0; i < n && box_n < MOST_BOXES; i++) {
        for (int j = 0; j < 4; j++) { dice = dice * 1103515245u + 12345u; x[j] = (dice >> 16 & 0x7fff) / 32768.f; }
        V3 p = { (x[0] * 2 - 1) * (halfx[k] - .5f), .025f, (x[1] * 2 - 1) * (halfz[k] - .5f) };
        if (i % 3) { if (i % 2) p.x = (p.x < 0 ? -1 : 1) * (halfx[k] - .3f - x[2] * 2); else p.z = (p.z < 0 ? -1 : 1) * (halfz[k] - .3f - x[2] * 2); }     // most of it lies along the walls
        if (k == A_PARKOUR || k == A_HALL) continue;
        if (k == A_COLOS && hypotf(p.x, p.z) > halfx[k] - 2) continue;
        float s = .03f + x[3] * .07f;
        boxes[box_n++] = (Box){ p, { s, s * .5f, s * .8f }, qturn(x[2] * 20 - 10, x[3] * 360, x[0] * 20 - 10), 0, i % 2 ? 1 : 2 };
    }
}

static void build(V3 at, int k)
{
    static const struct { const char *name; int pic; } pics[] = { { "@g_floor", T_GYMFLOOR }, { "@g_wall", T_GYMWALL }, { "@p_ground", T_GRASS }, { "@p_fence", T_FENCE }, { "@p_wood", T_WOOD }, { "@p_crate", T_CRATE } };
    if (!models_ready()) return;                             // not yet, again in half a second
    void *go = thing("DoggoLeveling_Arena", 0, at, 0, 0), *tr = go_transform(go);
    if (!tr) return;
    static uint32_t colours[64];
    int cn = 0;
    box_n = obstacle_n = 0;
    mark_n = 0;
    int section = 0, mine = k == A_HALL ? wanted_room() : k != A_DUNGEON ? 0 : wanted_room() >= SHOP_ROOM ? 99 : (wanted_room() + 5) % 6 + 1;       // the dungeon: only what stands in this room
    built_room = wanted_room();
    for (const char *p = files[k]; *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : "") {
        float v[9];
        char paint[16], name[16];
        int solid;
        if (*p == 'r') { section = atoi(p + 2); continue; }
        if (section && (k == A_ZOMBIES ? wanted_room() >> (section - 1) & 1 : section != mine)) continue;       // zombies: a door that is open is not there
        if (*p == 'm' && mark_n < 100) { Mark *q = &marks[mark_n]; if (sscanf(p, "m %d %d %f %f %f", &q->kind, &q->n, &q->at.x, &q->at.y, &q->at.z) == 5) mark_n++; continue; }
        if (*p == 'o' && obstacle_n < 30) { if (sscanf(p, "o %f %f %f", obstacles + obstacle_n * 3, obstacles + obstacle_n * 3 + 1, obstacles + obstacle_n * 3 + 2) == 3) obstacle_n++; continue; }
        if (*p != 'b' || box_n >= 560 || sscanf(p, "b %f %f %f %f %f %f %f %f %f %15s %d %15s", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, paint, &solid, name) != 12) continue;
        if (name[0] >= '0' && name[0] <= '3' && name[1] && !name[2]) continue;               // the lights of the scoreboard: a line of text here
        Box *b = &boxes[box_n++];
        *b = (Box){ { v[0], v[1], v[2] }, { v[3], v[4], v[5] }, qturn(v[6], v[7], v[8]), solid, -1 };
        if (paint[0] == '@') { for (int i = 0; i < 6; i++) if (!strcmp(paint, pics[i].name)) b->paint = 100 + i; }
        else if (paint[0] != 'n') {
            uint32_t c = (uint32_t)strtoul(paint, 0, 16);
            if (k == A_DUNGEON) c = rooms_tint(c, built_room);
            int i = 0;
            while (i < cn && colours[i] != c) i++;
            if (i == cn && cn < 64) colours[cn++] = c;
            b->paint = i < 64 ? i : 0;
        }
        if (!solid) continue;
        void *c = thing("wall", tr, b->at, 0, 0);
        if (!c) continue;
        tr_turn(go_transform(c), b->turn);
        game_scale(go_transform(c), vmul(b->half, 2));       // the collider itself is always one metre
        game_add(c, t_box);
    }
    int art = arenart_can(k, built_room);                    // the good look: then the boxes are only there to bump into
    if (art) arenart_want(k, built_room, at, k == A_DUNGEON ? rooms_theme(built_room) : 0); else arenart_none();
    if (quality() > Q_GOOD && !art) scatter(k);
    // One shape for all plain colours, and one for each picture, so the headset has little to do.
    for (int g = -1; g < 6 && !art; g++) {
        int n = 0;
        mesh_start();
        for (int i = 0; i < box_n; i++) {
            Box *b = &boxes[i];
            if (g < 0 ? b->paint < 0 || b->paint >= 100 : b->paint != 100 + g) continue;
            mesh_box(b->at, b->half, b->turn, g < 0 ? b->paint : -1, cn);
            n++;
        }
        void *mesh = n ? mesh_done() : 0, *mat = mesh ? material_of(colours, g < 0 ? cn : 0, g < 0 ? 0 : pics[g].pic) : 0;
        if (mat) thing("look", tr, (V3){ 0, 0, 0 }, mesh, mat);
    }
    root = il2_hold(go);
    place = at;
    kind = k;
    if (k == A_DUNGEON) rooms_build(built_room);
    party_build(k);
    if (k == A_GYM || k == A_FLAGS || k == A_COLOS || k == A_HALL) for (int i = 0; i < 2; i++) signs[i] = sign("DoggoLeveling_Score", vadd(at, (V3){ 0, k == A_HALL ? 7 : 9.5f, (k == A_GYM ? 20.5f : k == A_COLOS ? 27.5f : k == A_HALL ? 20.6f : 23.7f) * (i ? -1 : 1) }), i ? 180 : 0, 14);
    if (k == A_GYM) balls_build();
    say("arena %s: %d boxes, %d colours", names[k], box_n, cn);
}

int arena_wall(V3 from, V3 to, V3 *hit, V3 *normal)
{
    if (!arena_kind()) return 0;
    V3 a = vsub(from, place), way = vsub(to, from);
    float best = 1;
    int found = 0;
    for (int i = 0; i < box_n; i++) {
        const Box *b = &boxes[i];
        if (!b->solid) continue;
        Q4 inv = { -b->turn.x, -b->turn.y, -b->turn.z, b->turn.w };
        V3 o = qrot(inv, vsub(a, b->at)), w = qrot(inv, way);
        float O[3] = { o.x, o.y, o.z }, W[3] = { w.x, w.y, w.z }, H[3] = { b->half.x, b->half.y, b->half.z }, t0 = 0, t1 = best;
        int axis = -1;
        float sign_ = 0;
        for (int k = 0; k < 3 && t0 <= t1; k++) {
            if (fabsf(W[k]) < 1e-6f) { if (fabsf(O[k]) > H[k]) t1 = -1; continue; }
            float x = (-H[k] - O[k]) / W[k], y = (H[k] - O[k]) / W[k], s = -1;
            if (x > y) { float z = x; x = y; y = z; s = 1; }
            if (x > t0) { t0 = x; axis = k; sign_ = s; }
            if (y < t1) t1 = y;
        }
        if (t0 > t1 || axis < 0 || t0 >= best) continue;
        best = t0;
        found = 1;
        V3 n = { axis == 0 ? sign_ : 0, axis == 1 ? sign_ : 0, axis == 2 ? sign_ : 0 };
        if (normal) *normal = qrot(b->turn, n);
    }
    if (found && hit) *hit = vadd(from, vmul(way, best));
    return found;
}

// ---- the score ----

static void show(void)
{
    if (red == shown_red && blue == shown_blue) return;
    char s[90];
    snprintf(s, sizeof s, "<color=#FF5450>%d</color>  -  <color=#5A9BFF>%d</color>", red, blue);
    for (int i = 0; i < 2; i++) sign_text(signs[i], s);
    shown_red = red;
    shown_blue = blue;
}

void arena_score(int r, int b) { red = r; blue = b; show(); net_msg(1, 0, "gymscore", "iis", r, b, ""); }
void arena_count(int side, int points, const char *who)      // basketball, host
{
    if (games_use_gym()) return;                             // the board is for that game now
    if (side > 0) red += points; else blue += points;
    char s[90];
    int won = (red > blue ? red : blue) >= 21;
    if (won) snprintf(s, sizeof s, "%s wins %d - %d!", side > 0 ? "Red" : "Blue", red, blue); else snprintf(s, sizeof s, "%s scored %d!  Red %d - Blue %d", who, points, red, blue);
    if (won) red = blue = 0;
    show();
    if (inside()) tell("%s", s);
    net_msg(1, 0, "gymscore", "iis", red, blue, s);
}

// ---- every frame ----

void arena_tick(float dt)
{
    double now = now_s();
    if (now > next) {
        next = now + .5;
        V3 at = place;
        int k = wanted(&at);
        if (root && il2_alive(il2_held(root)) && k == kind && has_rooms(k) && vdist(at, place) <= 1 && wanted_room() != built_room) gone();      // the next room: the same place, so nobody has to leave
        else if (root && (!il2_alive(il2_held(root)) || k != kind || vdist(at, place) > 1)) { arena_leave(); hooks_allowed(1); gone(); }
        if (k && !root) build(at, k);
        if (arena_kind()) {
            if (now < go_by && !dead_or_grabbed()) { go_by = 0; arena_enter(); }
            show();
            if (am_host && now > next_score) { next_score = now + 5; net_msg(1, 0, "gymscore", "iis", red, blue, ""); }
        }
    }
    int k = arena_kind();
    if (k) arenart_tick(inside()); else arenart_none();
    if (k) {
        int in = inside();
        hooks_allowed(!in);                                  // the grip buttons also fire the gas, and hooks have no place in here
        if (in) fall_tick(dt);
        if (k == A_GYM) balls_tick(dt);
    }
    paint_tick(dt);
    ctf_tick(dt);
    dungeon_tick(dt);
    party_tick(dt);
}

int arena_message(int from, int host, void **d, int n)
{
    if (paint_message(from, host, d, n) || ctf_message(from, host, d, n) || balls_message(from, host, d, n) || dungeon_message(from, host, d, n) || party_message(from, host, d, n)) return 1;
    if (il2_text_is(d[0], "gymscore")) {
        if (!host || am_host || n < 4 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Int32")) return 1;
        red = UNBOX(d[1], int32_t);
        blue = UNBOX(d[2], int32_t);
        if (arena_kind()) show();
        if (inside() && il2_is(d[3], "String") && UNBOX(d[3], int32_t) > 0) net_show(d[3]);
        return 1;
    }
    if (il2_text_is(d[0], "gymspot")) { if (host && n > 1 && il2_is(d[1], "Vector3") && vlen(UNBOX(d[1], V3)) < 100) arena_send_to(UNBOX(d[1], V3)); return 1; }
    if (il2_text_is(d[0], "gymgo")) { if (host && net_allowed(from, NET_GO, 5)) go_by = now_s() + 8; return 1; }
    return 0;
}
