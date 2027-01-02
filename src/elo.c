// The ranked kill race: two players, the normal titans of the game, and who has enough kills first. The winner gets and the loser gives
//     10 x (Elo of the loser / Elo of the winner) x e^((score of the winner - score of the loser) / 100)
// points. The host runs it and tells everybody with one line in the room ("dgRank"). What a race does to my points my own game works out.
// The same as Elo.cs of the PC mod: change both.
#include "elo.h"
#include "admin.h"
#include "ape.h"
#include "arena.h"
#include "frost.h"
#include "games.h"
#include "help.h"
#include "models.h"
#include "fair.h"
#include "il2.h"
#include "game.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include "ways.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FIRST = 1000, LEAST = 100, MOST = 5000, COUNTDOWN = 5 };
enum { NONE, LOADING, READY, ON };
const char *const elo_maps[ELO_MAPS] = { "Training", "Shiganshina", "Utgard Keep", "Titan Forest", "Crystal Caves" };
static const char *const scenes[ELO_MAPS] = { "Multi_Training", "Multi_Shiganshina", "Multi_UtgardKeep", "Multi_TitanForest", "Multi_CrystalCaves" };
static const int goals[] = { 100, 50, 25, 10 };
enum { GOALS = sizeof goals / sizeof *goals };

static int phase, a, b, goal, start_at, elo_a, elo_b, score_a, score_b, map;      // what the room says
static char told[120];
static int asked, asker, ask_map, ask_goal, ask_elo, ask_cheats;
static double asked_until, ask_until, load_until, next_in, foe_gone, clear_at, next_host, said_at, over_at = -100, next_slow, next_bosses, level_at;
static int in_a, in_b, placed, dropped, digit = -1;
static char level[64], sign_now[200];
static uint32_t board, falling[80];
static int falling_n;
static void *t_setup, *t_titan, *t_crawler, *t_boss[3], *m_level, *m_clock, *m_fall, *m_dismiss[3], *f_dead, *m_destroy, *m_up, *m_mine, *m_go, *t_view, *m_find, *m_objects;

static int imax(int x, int y) { return x > y ? x : y; }
static int imin(int x, int y) { return x < y ? x : y; }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void *type_of(const char *ns, const char *n) { void *k = il2_class(ns, n); return k ? il2_held(il2_hold(il2_type(k))) : 0; }
void elo_init(void)
{
    void *net = il2_class("Photon.Pun", "PhotonNetwork"), *view = il2_class("Photon.Pun", "PhotonView"), *co = il2_class("UnityEngine", "Component"), *ti = il2_class("", "TitanAI_Multi");
    t_setup = type_of("", "GameSetupController"); t_titan = type_of("", "TitanAI_Multi"); t_crawler = type_of("", "CrawlerAIMulti"); t_view = type_of("Photon.Pun", "PhotonView");
    static const char *const who[3][3] = { { "", "NetworkArmouredTitanController", "DismissArmoured" }, { "", "FemaleControllerMulti", "DismissFemale" }, { "Prefabs.WarhammerTitan.Scripts", "WarhammerController", "DismissWarhammer" } };
    for (int i = 0; i < 3; i++) { t_boss[i] = type_of(who[i][0], who[i][1]); m_dismiss[i] = il2_method(il2_class(who[i][0], who[i][1]), who[i][2], 0, 0); }
    m_level = il2_method(il2_class("", "GameSetupController"), "OnCLick_ChangeLevel", 1, 0);
    m_clock = il2_method(net, "get_ServerTimestamp", 0, 0); m_destroy = il2_method(net, "Destroy", 1, "GameObject");
    m_fall = il2_method(ti, "KilledByBoss", 0, 0); f_dead = il2_field(ti, "titanKilled");
    m_up = il2_method(co, "GetComponentInParent", 1, "Type"); m_go = il2_method(co, "get_gameObject", 0, 0); m_mine = il2_method(view, "get_IsMine", 0, 0);
    m_objects = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    m_find = il2_method(il2_class("UnityEngine", "GameObject"), "Find", 1, 0);
}
/// All there are right now: a list that is a moment old would leave some standing.
static void *every(void *type) { void *a[] = { type }; return type && m_objects ? il2_call(m_objects, 0, a) : 0; }
static int server_ms(void) { void *t = in_room && m_clock ? il2_call(m_clock, 0, 0) : 0; return t ? UNBOX(t, int32_t) : 0; }
static int since(int ms) { return (int)((uint32_t)server_ms() - (uint32_t)ms); }

int elo_on(void) { return phase != NONE && in_room; }
int elo_waiting(void) { return elo_on() && phase != ON; }
int elo_mine(void) { return elo_on() && (my_actor == a || my_actor == b); }
int elo_asked(void) { return asker > 0 && now_s() < ask_until && in_room && person_of(asker) >= 0; }

// ---- my points ----

int elo_points(void) { int e = pr_get("elo"); return e > 0 ? e : FIRST; }
int elo_map(void) { return clampi(pr_get("set_elo_map"), 0, ELO_MAPS - 1); }
void elo_next_map(void) { pr_put("set_elo_map", (elo_map() + 1) % ELO_MAPS); }
int elo_goal(void) { int g = pr_get("set_elo_goal"); for (int i = 0; i < GOALS; i++) if (goals[i] == g) return g; return goals[0]; }
void elo_next_goal(void) { for (int i = 0; i < GOALS; i++) if (goals[i] == elo_goal()) { pr_put("set_elo_goal", goals[(i + 1) % GOALS]); return; } }
int elo_change(int winner, int loser, int ws, int ls)
{
    double w = clampi(winner, LEAST, MOST), l = clampi(loser, LEAST, MOST), d = clampi(ws - ls, 0, 100);
    return clampi((int)floor(10 * (l / w) * exp(d / 100) + .5), 1, 200);
}
int elo_of(int actor) { int i = person_of(actor); return actor == my_actor ? elo_points() : i >= 0 && people[i].elo > 0 ? clampi(people[i].elo, LEAST, MOST) : 0; }
int elo_cheats(int actor) { int i = person_of(actor); return actor != my_actor && i >= 0 && people[i].elo_cheats; }

static void book(int won, int foe, int ws, int ls)
{
    int mine = elo_points(), by = won ? elo_change(mine, foe, ws, ls) : elo_change(foe, mine, ws, ls), now = clampi(mine + (won ? by : -by), LEAST, MOST);
    const char *k = won ? "elo_w" : "elo_l";
    pr_put("elo", now); pr_put(k, pr_get(k) + 1); pr_put("elo_last", now - mine); pr_put("elo_vs", 0);
    if (now > pr_get("elo_best")) pr_put("elo_best", now);
    if (won) { int row = pr_get("elo_row") + 1; pr_put("elo_row", row); if (row > pr_get("elo_rows")) pr_put("elo_rows", row); } else pr_put("elo_row", 0);
    pr_check();
    char s[160];
    snprintf(s, sizeof s, "You %s the ranked race. Your Elo: %d %c %d = <b>%d</b>", won ? "won" : "lost", mine, won ? '+' : '-', abs(now - mine), now);
    tell_sure(s);
    sfx_me(won ? "flagwin" : "pop", .8f);
}
static void fled(void) { int foe = pr_get("elo_vs"); if (foe > 0) book(0, foe, 0, 0); }      // who goes away in the middle has lost

// ---- asking ----

void elo_ask(int actor)
{
    if (!in_room) { note("You are in no server. Host one first"); return; }
    if (!am_host) { note("Only the host can ask for a ranked race, because it clears the map"); return; }
    if (elo_on()) { note("A ranked race is on already"); return; }
    if (actor == my_actor || person_of(actor) < 0) return;
    if (!elo_of(actor)) { note("%s needs DoggoLeveling 2.5.0 or newer", person_name(actor)); return; }
    asked = actor; asked_until = now_s() + 40;
    net_msg(1, actor, "eloask", "iiib", elo_map(), elo_goal(), elo_points(), 0);
    note("You asked %s. Waiting for the answer", person_name(actor));
}
int elo_asked_him(int actor) { return asked == actor && now_s() < asked_until; }
const char *elo_ask_text(void)
{
    static char s[300];
    snprintf(s, sizeof s, "%s (Elo %d) asks you for a ranked kill race: %s, first to %d kills.\nYou win: +%d   You lose: -%d, or so.%s", person_name(asker), ask_elo, elo_maps[ask_map], ask_goal,
        elo_change(elo_points(), ask_elo, ask_goal, ask_goal * 4 / 5), elo_change(ask_elo, elo_points(), ask_goal, ask_goal * 4 / 5), ask_cheats ? "\nCheat mods are loaded in his game." : "");
    return s;
}
void elo_answer(int yes)
{
    if (!elo_asked()) return;
    net_msg(1, asker, "eloanswer", "bi", yes, elo_points());
    if (yes) note("You are in. It starts soon");
    asker = 0;
}

// ---- the host ----

static void put(void)
{
    if (phase == NONE) *told = 0;
    else snprintf(told, sizeof told, "%d|%d|%d|%d|%d|%d|%d|%d|%d|%d", phase, a, b, goal, start_at, elo_a, elo_b, score_a, score_b, map);
    room_put("dgRank", phase == NONE ? 0 : il2_str(told), 0, 0);
}
static void begin(int foe, int foe_elo)
{
    games_stop("The game is over: a ranked race begins");
    if (frost_here() || ape_here()) frost_dismiss();
    if (arena_kind()) arena_close();
    a = my_actor; b = foe; elo_a = elo_points(); elo_b = clampi(foe_elo, LEAST, MOST); goal = elo_goal(); map = elo_map(); score_a = score_b = 0; start_at = 0;
    phase = LOADING; in_a = in_b = 0; load_until = now_s() + 60;
    put();
    char s[200], one[40];
    snprintf(one, sizeof one, "%s", person_name(a));
    snprintf(s, sizeof s, "Ranked kill race! %s (%d) against %s (%d) on %s", one, elo_a, person_name(b), elo_b, elo_maps[map]);
    games_all(s);
    if (!strcmp(map_name(), scenes[map])) return;
    void *arr = every(t_setup), *c = il2_count(arr) ? il2_items(arr)[0] : 0, *v[] = { &map };
    if (!il2_alive(c) || !m_level) {
        map = 0;
        for (int i = 0; i < ELO_MAPS; i++) if (!strcmp(map_name(), scenes[i])) map = i;
        put(); games_all("The map could not be changed, so it is this one");
        return;
    }
    il2_call(m_level, c, v);
}
/// The titans from before fall, as when a boss kills them: everybody sees it, and whoever is in a hand is let go. A moment later they are gone.
static void sweep(void)
{
    for (int i = 0; i < falling_n; i++) il2_drop(falling[i]);
    falling_n = 0;
    void *types[] = { t_titan, t_crawler };
    for (int k = 0; k < 2; k++) {
        uint32_t h = il2_hold(every(types[k]));
        for (int i = 0; i < il2_count(il2_held(h)) && falling_n < 80; i++) {
            void *t = il2_items(il2_held(h))[i];
            if (!il2_alive(t)) continue;
            falling[falling_n++] = il2_hold(t);
            if (!k && m_fall && !(f_dead && il2_bool(t, f_dead))) il2_call(m_fall, t, 0);
        }
        il2_drop(h);
    }
    clear_at = now_s() + 2.5;
}
void elo_sweep(void) { sweep(); }
static void sweep_end(void)
{
    if (clear_at <= 0 || now_s() < clear_at) return;
    clear_at = 0;
    for (int i = 0; i < falling_n; i++) {
        void *t = il2_held(falling[i]), *u[] = { t_view }, *v = il2_alive(t) ? il2_call(m_up, t, u) : 0, *my = il2_alive(v) ? il2_call(m_mine, v, 0) : 0, *go = my && UNBOX(my, unsigned char) ? il2_call(m_go, v, 0) : 0, *d[] = { go };
        if (il2_alive(go) && m_destroy) il2_call(m_destroy, 0, d);
        il2_drop(falling[i]);
    }
    falling_n = 0;
}
/// A boss that somebody called with a flare of the game has no place in it.
static void no_bosses(void)
{
    for (int k = 0; k < 3; k++) {
        void *arr = t_boss[k] && m_dismiss[k] ? every(t_boss[k]) : 0;
        if (il2_count(arr) && il2_alive(il2_items(arr)[0])) il2_call(m_dismiss[k], il2_items(arr)[0], 0);
    }
}
static void ended(int winner, int loser, int we, int le, int ws, int ls)
{
    over_at = now_s();
    if (pr_get("elo_vs") <= 0) return;
    if (my_actor == winner) book(1, le, ws, ls); else if (my_actor == loser) book(0, we, ws, ls);
}
static void end_(int winner)
{
    int one = winner == a, we = one ? elo_a : elo_b, le = one ? elo_b : elo_a, ws = one ? score_a : score_b, ls = one ? score_b : score_a, loser = one ? b : a, by = elo_change(we, le, ws, ls);
    phase = NONE; put();
    net_msg(1, 0, "eloend", "iiiiii", winner, loser, we, le, ws, ls);
    ended(winner, loser, we, le, ws, ls);
    char s[200], n[40];
    snprintf(n, sizeof n, "%s", person_name(winner));
    snprintf(s, sizeof s, "%s wins the ranked race %d - %d! %s %d, %s %d", n, ws, ls, n, we + by, person_name(loser), imax(LEAST, le - by));
    games_all(s);
}
static void count(int actor)
{
    if (!am_host || phase != ON || (actor != a && actor != b)) return;
    if (actor == a) score_a++; else score_b++;
    if (imax(score_a, score_b) >= goal) end_(actor); else put();
}
static void cancel(const char *why) { phase = NONE; put(); net_msg(1, 0, "elooff", ""); pr_put("elo_vs", 0); games_all(why); }

/// From the menu: I give up, or the host stops a race of two others.
void elo_give_up(void)
{
    if (!elo_on()) return;
    if (phase != ON) { if (am_host) cancel("The ranked race is off"); else net_msg(1, 0, "elogiveup", ""); return; }
    if (elo_mine()) { if (am_host) end_(my_actor == a ? b : a); else net_msg(1, 0, "elogiveup", ""); }
}
/// I killed a titan. With a spear or the boomerang it does not count here.
void elo_kill(int thrown)
{
    if (!elo_mine() || phase != ON) return;
    if (thrown) { if (now_s() > said_at) { said_at = now_s() + 20; tell("Only kills with your blades count in a ranked race"); } return; }
    if (am_host) count(my_actor); else net_msg(1, 0, "elokill", "");
}

#define INT(i) (i < n && il2_is(d[i], "Int32"))
#define NUM(i) UNBOX(d[i], int32_t)
int elo_message(int from, int host, void **d, int n)
{
    if (!il2_is(d[0], "String")) return 0;
    if (il2_text_is(d[0], "eloask")) {
        if (!host || elo_on() || !INT(1) || !INT(2) || !INT(3) || n < 5 || !il2_is(d[4], "Boolean") || NUM(1) < 0 || NUM(1) >= ELO_MAPS || NUM(2) < 1 || NUM(2) > 500 || !net_allowed(from, NET_ELO, 3)) return 1;
        asker = from; ask_map = NUM(1); ask_goal = NUM(2); ask_elo = clampi(NUM(3), LEAST, MOST); ask_cheats = UNBOX(d[4], unsigned char) != 0; ask_until = now_s() + 38;
        char s[140];
        snprintf(s, sizeof s, "%s asks you for a ranked kill race. Open the menu to answer", person_name(from));
        tell_sure(s); sfx_me("beep", .8f);
        return 1;
    }
    if (il2_text_is(d[0], "eloanswer")) {
        if (!am_host || from != asked || now_s() > asked_until || n < 3 || !il2_is(d[1], "Boolean") || !INT(2)) return 1;
        int yes = UNBOX(d[1], unsigned char);
        asked = 0;
        if (yes && !elo_on()) begin(from, NUM(2));
        else if (!yes) { char s[100]; snprintf(s, sizeof s, "%s said no to the ranked race", person_name(from)); tell_sure(s); }
        return 1;
    }
    if (il2_text_is(d[0], "eloin")) { if (am_host && phase == LOADING) { if (from == a) in_a = 1; else if (from == b) in_b = 1; } return 1; }
    if (il2_text_is(d[0], "elokill")) { if (net_few(from, NET_ELOKILLS, 6, 1.2)) count(from); return 1; }
    if (il2_text_is(d[0], "elogiveup")) { if (am_host && elo_on() && (from == a || from == b)) { if (phase == ON) end_(from == a ? b : a); else cancel("The ranked race is off"); } return 1; }
    if (il2_text_is(d[0], "elooff")) { if (host) pr_put("elo_vs", 0); return 1; }
    if (il2_text_is(d[0], "eloend")) {
        if (!host) return 1;
        for (int i = 1; i < 7; i++) if (!INT(i)) return 1;
        if (NUM(5) >= 0 && NUM(6) >= 0 && NUM(5) <= 500 && NUM(6) <= 500) ended(NUM(1), NUM(2), NUM(3), NUM(4), NUM(5), NUM(6));
        return 1;
    }
    return 0;
}

// ---- twice a second ----

static void read_room(void)
{
    char s[120] = "";
    if (in_room) room_text("dgRank", s, sizeof s);
    if (am_host && phase != NONE) { if (strcmp(s, told) && now_s() > next_host) { next_host = now_s() + 3; put(); } return; }
    if (!strcmp(s, told) && !(!*s && phase != NONE)) return;
    snprintf(told, sizeof told, "%s", s);
    int p, v[9];
    if (sscanf(s, "%d|%d|%d|%d|%d|%d|%d|%d|%d|%d", &p, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]) != 10) { phase = NONE; return; }
    phase = clampi(p, 0, 3); a = v[0]; b = v[1]; goal = v[2]; start_at = v[3]; elo_a = v[4]; elo_b = v[5]; score_a = v[6]; score_b = v[7]; map = clampi(v[8], 0, ELO_MAPS - 1);
}
/// Both begin where the map begins.
static void to_start(void)
{
    static const char *const names[] = { "PlayerSpawn", "RespawnPoint" };
    for (int i = 0; i < 2; i++) {
        void *n[] = { il2_str(names[i]) }, *g = m_find ? il2_call(m_find, 0, n) : 0;
        if (!il2_alive(g)) continue;
        V3 at = game_pos(go_transform(g));
        at.x += my_actor == a ? -1.2f : 1.2f;
        teleport(at, 0);
        return;
    }
}
static void slow(void)
{
    double now = now_s();
    if (!in_room) { if (phase != NONE || *told) { phase = NONE; *told = 0; asked = asker = 0; } fled(); return; }
    publish_int("dgElo", elo_points());
    publish_bool("dgEloC", 0);
    read_room();
    sweep_end();
    if (phase == NONE) { placed = dropped = 0; digit = -1; foe_gone = 0; if (pr_get("elo_vs") > 0 && now - over_at > 8) pr_put("elo_vs", 0); return; }
    if (person_of(a) < 0 || person_of(b) < 0) {
        if (foe_gone <= 0) foe_gone = now;
        if (now - foe_gone < 3) return;
        if (elo_mine() && phase == ON && pr_get("elo_vs") > 0) { int one = my_actor == a, mine = one ? score_a : score_b, h = one ? score_b : score_a; tell_sure("The other one has left"); book(1, one ? elo_b : elo_a, mine, imin(mine, h)); over_at = now; }
        if (elo_mine()) pr_put("elo_vs", 0);
        if (am_host) { phase = NONE; put(); games_all("The ranked race is over: one of them has left"); }
        return;
    }
    foe_gone = 0;
    if (phase == LOADING) {
        if (elo_mine() && !strcmp(map_name(), scenes[map]) && now - level_at > 3 && now > next_in) { next_in = now + 1.5; if (am_host) { if (my_actor == a) in_a = 1; else in_b = 1; } else net_msg(1, 0, "eloin", ""); }
        if (!am_host) return;
        if (in_a && in_b) { phase = READY; start_at = (int)((uint32_t)server_ms() + COUNTDOWN * 1000 + 600); put(); sweep(); no_bosses(); }
        else if (now > load_until) cancel("The ranked race is off: the map did not load for both");
        return;
    }
    if (phase == READY) {
        if (elo_mine() && !placed) { placed = 1; if (now - level_at > 15) to_start(); for (int i = 0; i < 6; i++) repair_blades(); add_gas(200); fair_helped(); }
        if (am_host && since(start_at) >= 0) { phase = ON; put(); next_bosses = now + 4; }
    }
    if (phase != ON) return;
    if (elo_mine() && pr_get("elo_vs") <= 0 && !dropped) { char s[60]; dropped = 1; pr_put("elo_vs", my_actor == a ? elo_b : elo_a); snprintf(s, sizeof s, "Go! First to %d", goal); tell_sure(s); sfx_me("beep", 1); }
    if (am_host && now > next_bosses) { next_bosses = now + 4; no_bosses(); }
}

// ---- every frame: the numbers before you ----

static void text_now(char *s, int size)
{
    *s = 0;
    if (!elo_on() || inside()) return;
    int mine = elo_mine(), second = mine && my_actor == b;
    if (phase == LOADING) { if (mine) snprintf(s, size, "<size=70%%>The ranked race begins when both are here</size>"); return; }
    if (phase == READY) {
        int left = clampi((int)ceilf(-since(start_at) / 1000.f), 0, COUNTDOWN);
        if (left != digit) { digit = left; if (mine && left > 0) sfx_me("beep", .7f); }
        if (mine) { if (left > 0) snprintf(s, size, "<size=180%%><b>%d</b></size>", left); else snprintf(s, size, "<size=180%%><b>GO!</b></size>"); }
        return;
    }
    char one[40];
    snprintf(one, sizeof one, "%s", mine ? "You" : person_name(a));
    snprintf(s, size, "%s <b><color=#7CE38B>%d</color></b>  -  <b><color=#FF7A6B>%d</color></b> %s", one, second ? score_b : score_a, second ? score_a : score_b, person_name(second ? a : b));
}
void elo_tick(float dt)
{
    if (strcmp(level, map_name())) { snprintf(level, sizeof level, "%s", map_name()); level_at = now_s(); if (board) { il2_drop(board); board = 0; } }
    if (now_s() > next_slow) { next_slow = now_s() + .5; slow(); }
    char s[200];
    V3 eye; Q4 q;
    text_now(s, sizeof s);
    if (!*s || !my_eyes(&eye, &q)) { if (board) { sign_gone(board); board = 0; *sign_now = 0; } return; }
    static V3 at;
    V3 to = vadd(eye, qrot(q, (V3){ 0, .52f, 1.5f }));
    if (!board || !il2_alive(il2_held(board))) { if (board) il2_drop(board); board = sign("DoggoLeveling_Elo", at = to, 0, .9f); *sign_now = 0; if (!board) return; }
    if (strcmp(s, sign_now)) { snprintf(sign_now, sizeof sign_now, "%s", s); sign_text(board, s); }
    float k = fmaxf(.5f, 1 - expf(-14 * dt));
    at = vdist(at, to) > 1 ? to : vadd(at, vmul(vsub(to, at), k));
    V3 f = vsub(at, eye);
    game_place(game_transform(il2_held(board)), at, qlook(f));
}

const char *elo_status(void)
{
    static char s[200]; char one[40];
    if (!elo_on()) return "";
    snprintf(one, sizeof one, "%s", person_name(a));
    int n = snprintf(s, sizeof s, "%s (%d) against %s (%d)", one, elo_a, person_name(b), elo_b);
    if (phase == ON) snprintf(s + n, sizeof s - n, ": %d - %d, first to %d", score_a, score_b, goal); else snprintf(s + n, sizeof s - n, ". It starts soon");
    return s;
}
const char *elo_record(void)
{
    static char s[80];
    int n = snprintf(s, sizeof s, "%d won, %d lost", pr_get("elo_w"), pr_get("elo_l")), l = pr_get("elo_last");
    if (l) snprintf(s + n, sizeof s - n, ", last %+d", l);
    return s;
}
void rig_elo(void (*out)(const char *)) { char s[300]; snprintf(s, sizeof s, "%d %d %d %d-%d/%d map %d elo %d vs %d sign '%s' asked %d", phase, a, b, score_a, score_b, goal, map, elo_points(), pr_get("elo_vs"), sign_now, elo_asked()); out(s); }
