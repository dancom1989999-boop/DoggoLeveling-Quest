#include "elo.h"
#include "gamehud.h"
#include "hooks.h"
#include "forest.h"
#include "games.h"
#include "arena.h"
#include "dungeon.h"
#include "spears.h"
#include "weapons.h"
#include "fair.h"
#include "flares.h"
#include "frost.h"
#include "races.h"
#include "game.h"
#include "help.h"
#include "menu.h"
#include "models.h"
#include "net.h"
#include "party.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "shigan.h"
#include "vec.h"
#include "waves.h"
#include "world.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { G_WAVES, G_HORDE, G_SIZES, G_RUSH, G_TAG, G_HIDE, G_FLAGS, G_FIGHT, G_BALL, G_PAINT, G_DUNGEON, G_RACE, G_LAVA, G_ZOMBIES, G_CASTLE, G_ROYALE, G_PROPS, G_FOOTBALL, G_VOLLEY, G_BOWLING, G_PARK, G_TOWN,
    G_TEAMS = 100, G_HILL, G_POTATO, G_GUNS };      // these four are gone: nobody can start them any more
const char *const game_names[GAMES] = { "Wave survival", "Horde", "Size rounds", "Boss rush", "Tag", "Hide and seek", "Capture the flag", "Blade fight", "Dodgeball", "Paintball",
    "Dungeon", "Kill race", "Floor is lava", "Zombies", "Protect the castle", "Battle royale", "Prop hunt", "Football", "Volleyball", "Bowling", "Parkour race", "Fight for Shiganshina" };
const char *const game_texts[GAMES] = {
    "Bigger and bigger waves of titans, with a boss every 5 waves.",
    "A lot of titans, all the time.",
    "All titans change size every round, from tiny to giant.",
    "One boss after another.",
    "Whoever is it must touch someone. Points for not being it.",
    "One player seeks after 30 seconds. Whoever is found seeks too.",
    "Two teams, in the flag arena. Bring their flag to your base while your own is home.\nIn your half you can knock them out by touching them.",
    "In the colosseum. Everyone against everyone with blades.\nThe one with the most knockouts wins.",
    "In the gym. Hit the other team with a ball, or catch theirs.\nThe last team standing wins the round.",
    "On the paintball map, with paint guns. A hit knocks them out.",
    "Everyone together against goblins and skeletons, on foot with your blades.\nEvery round is a new room, and every third room has a mini boss.",
    "Kill titans. The first player with enough kills wins.",
    "After 10 seconds the floor is lava: touch it and you are out.\nIt rises all the time, so you have to go higher and higher.\nThe last one in the air wins.",
    "Together against waves of zombies on a graveyard. Hits and kills give points:\nopen doors with them, and buy bombs, potions and strength.",
    "Together: protect the crystal of the castle for 12 waves. Alone works too.",
    "Blades, on the normal map. The circle gets smaller, and outside it you lose health.\nWho is down is out. The last one wins.",
    "In a village with houses, a barn, a tower and a maze. Most of you look like crates, barrels and\nbushes and hide. The others have 40 seconds to wait, and then they seek with paint guns. Who is found seeks too.",
    "In the sports hall, two teams. Run into the ball or hit it with your hands.",
    "In the sports hall, two teams. Hit the ball over the net with your hands. 11 points win.",
    "In the sports hall. One after the other, five rounds with two balls each.",
    "Everyone on the same course. The first at the end wins. You can also run them alone:\nmenu, Play, Places.",
    "Together, only on Shiganshina. The Colossal Titan breaks the gate and the Armoured Titan runs in.\nBreak his armour with thunder spears, cut behind his knees, then his nape, before the town has fallen.\nEveryone gets thunder spears."
};

static void *m_make, *m_rpc, *m_id, *m_find, *m_go, *k_obj, *m_destroy, *f_reset, *m_reset, *m_parent, *t_view;
static int first_seeker;
static int running = -1, waiting = -1, wave, left_, size_, it, seekers[24], seeker_n, score[24], score_of[24], caps[2], sized[80], sized_n, fight_max;
static Teams team;
static int arena_game(int g), paints(int g), sports(int g);
static void publish(void);
static int alive[24], alive_n, kill_goal, lava, lava_was, lava_out, lava_left;
static double lava_from;
static double fuse, grounded, race_go;
static double next_slow, next, wave_ends, next_spawn, ends, seek_at, safe_until, wait_ends, next_round;
static uint32_t mine[60], bosses[4];
static const float sizes[] = { .5f, 1, 2.2f, 5, 9 };
static const char *const size_names[] = { "Tiny", "Small", "Normal", "Big", "Giant" };

void games_init(void)
{
    void *net = il2_class("Photon.Pun", "PhotonNetwork"), *view = il2_class("Photon.Pun", "PhotonView"), *comp = il2_class("UnityEngine", "Component");
    m_make = il2_method(net, "Instantiate", 5, "String");
    m_destroy = il2_method(net, "Destroy", 1, "GameObject");
    m_rpc = il2_method(view, "RPC", 3, "String,RpcTarget");
    m_id = il2_method(view, "get_ViewID", 0, 0);
    m_find = il2_method(view, "Find", 1, 0);
    m_go = il2_method(comp, "get_gameObject", 0, 0);
    m_parent = il2_method(comp, "GetComponentInParent", 1, "Type");
    t_view = il2_held(il2_hold(il2_type(view)));
    k_obj = il2_class("System", "Object");
    f_reset = il2_field(il2_class("", "PlayerManager"), "loadCurrentScene");
    m_reset = il2_method(il2_class("", "LoadCurrentScene"), "ResetPlayer", 0, 0);
}

static int making;
static void *(*old_make)(void *, V3, Q4, unsigned char, void *, void *);
/// Everything that is made for the whole server comes by here. On the old Shiganshina the host can have the old titans instead of today's.
static void *on_make(void *name, V3 at, Q4 turn, unsigned char group, void *data, void *mi)
{
    if (!making && running == G_TOWN && (il2_text_is(name, "AbnormalTitan_Multi") || il2_text_is(name, "CrawlerTitanMulti"))) return 0;      // no new titans of the game while the town falls
    if (!making && running < 0 && il2_is(name, "String")) {
        const uint16_t *u = (const uint16_t *)((char *)name + 2 * sizeof(void *) + 4);
        int n = UNBOX(name, int32_t);
        static const char *const today[] = { "AbnormalTitan_Multi", "CrawlerTitanMulti" };
        for (int k = 0; k < 2; k++) {
            int same = n == (int)strlen(today[k]);
            for (int i = 0; i < n && same; i++) same = u[i] == (unsigned char)today[k][i];
            if (!same) continue;
            int old = town_old_titan(&at);
            if (old < 0) return 0;
            if (old) name = il2_str("NetworkTitan");
            break;
        }
    }
    if (!making) data = flares_making(name, data);
    void *go = old_make(name, at, turn, group, data, mi);
    if (!making) flares_made(name, data, go);
    lists_made(name);
    return go;
}
int games_hook(void) { return shigan_start() + hook(il2_class("Photon.Pun", "PhotonNetwork"), "Instantiate", 5, on_make, &old_make); }

static void all(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void all(const char *fmt, ...)                        // for me and for everyone with a Doggo mod
{
    char s[200];
    va_list a;
    va_start(a, fmt);
    vsnprintf(s, sizeof s, fmt, a);
    va_end(a);
    tell("%s", s);
    if (am_host) net_say(s);
}

// ---- titans ----

static void *view_of(void *component)
{
    void *a[] = { t_view }, *v = il2_alive(component) && m_parent ? il2_call(m_parent, component, a) : 0;
    return il2_alive(v) ? v : 0;
}
int photon_id(void *component) { void *v = view_of(component), *r = v ? il2_call(m_id, v, 0) : 0; return r ? UNBOX(r, int32_t) : 0; }
void *photon_find(int id) { void *a[] = { &id }, *v = m_find ? il2_call(m_find, 0, a) : 0; return il2_alive(v) ? il2_call(m_go, v, 0) : 0; }
void photon_rpc(void *component, const char *what, int target, void **args, int n)
{
    void *v = view_of(component), *arr = v && m_rpc ? il2_array(k_obj, n) : 0;
    if (!arr) return;
    for (int i = 0; i < n; i++) il2_items(arr)[i] = args[i];
    void *a[] = { il2_str(what), &target, arr };
    il2_call(m_rpc, v, a);
}

static void *make(const char *prefab, V3 at)
{
    Q4 turn = qturn(0, rnd(0, 360), 0);
    unsigned char group = 0;
    void *a[] = { il2_str(prefab), &at, &turn, &group, 0 }, *go;
    making = 1;
    go = am_host && m_make ? il2_call(m_make, 0, a) : 0;
    making = 0;
    return il2_alive(go) ? go : 0;
}

void *games_make(const char *prefab, V3 at, float yaw)
{
    Q4 turn = qturn(0, yaw, 0);
    unsigned char group = 0;
    void *a[] = { il2_str(prefab), &at, &turn, &group, 0 }, *go;
    making = 1;
    go = am_host && m_make ? il2_call(m_make, 0, a) : 0;
    making = 0;
    return il2_alive(go) ? go : 0;
}

/// What moves this titan, or this crawler. fell: is it dead?
static void *titan_part(void *go, int *fell)
{
    static void *type[2], *dead[2], *m;
    static const char *const names[] = { "TitanAI_Multi", "CrawlerAIMulti" };
    if (!m) {
        for (int i = 0; i < 2; i++) { void *k = il2_class("", names[i]); type[i] = il2_held(il2_hold(il2_type(k))); dead[i] = il2_field(k, "titanKilled"); }
        m = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponentInChildren", 2, "Type");
    }
    unsigned char yes = 1;
    for (int i = 0; i < 2 && il2_alive(go); i++) { void *a[] = { type[i], &yes }, *t = type[i] && m ? il2_call(m, go, a) : 0; if (il2_alive(t)) { if (fell) *fell = il2_bool(t, dead[i]); return t; } }
    return 0;
}
static struct { uint32_t go; float by; double at; } to_pace[60];
/// This one walks and runs so many times as fast. The host moves the titans, so everybody sees it.
static void titan_quicker(void *go, float by)
{
    if (!il2_alive(go) || by <= 1.001f) return;
    for (int i = 0; i < 60; i++) if (!to_pace[i].go) { to_pace[i].go = il2_hold(go); to_pace[i].by = by; to_pace[i].at = now_s() + 1; return; }      // after the game has rolled its own speed for it
}
static struct { uint32_t go; float size; double at; } to_size[60];
void *spawn_titan(const char *kind, float size)
{
    void *go = make(!strcmp(kind, "Crawler") ? "CrawlerTitanMulti" : "AbnormalTitan_Multi", (V3){ 0, 0, 0 });
    if (go && size > 0) for (int i = 0; i < 60; i++) if (!to_size[i].go) { to_size[i].go = il2_hold(go); to_size[i].size = size; to_size[i].at = now_s() + 1; break; }
    return go;
}

/// Everyone sees the size: it is the game's own message.
void titan_size(void *titan, float size) { void *a[] = { net_v3((V3){ size, size, size }) }; photon_rpc(titan, "ChangeScale_RPC", 3, a, 1); }

/// A titan the game makes always starts at one of the game's own places. This one is brought to ours as soon as it can walk.
static struct { uint32_t go; V3 at; double until; } to_place[24];
void *spawn_titan_at(const char *kind, float size, V3 at)
{
    void *go = spawn_titan(kind, size);
    if (go) for (int i = 0; i < 24; i++) if (!to_place[i].go) { to_place[i].go = il2_hold(go); to_place[i].at = at; to_place[i].until = now_s() + 8; break; }
    return go;
}

// ---- titans that leave together with the boss who made them ----

static struct { int id, told; double at; } leaving[24];
static void *titan_by(int id, void **view)
{
    static void *t_titan, *m_get;
    if (!t_titan) { t_titan = il2_held(il2_hold(il2_type(il2_class("", "TitanAI_Multi")))); m_get = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponent", 1, "Type"); }
    void *a[] = { &id }, *b[] = { t_titan }, *v = id > 0 && m_find ? il2_call(m_find, 0, a) : 0, *go = il2_alive(v) ? il2_call(m_go, v, 0) : 0, *t = il2_alive(go) && m_get ? il2_call(m_get, go, b) : 0;
    if (view) *view = v;
    return il2_alive(t) ? t : 0;
}
static int titan_fell(void *t) { static void *f; if (!f) f = il2_field(il2_class("", "TitanAI_Multi"), "titanKilled"); return f ? il2_bool(t, f) : 0; }
int titan_id(void *go) { return il2_alive(go) ? photon_id(go_transform(go)) : 0; }
int titan_up(int id) { void *t = titan_by(id, 0); return t && !titan_fell(t); }

/// The way the game's bosses kill titans: everyone sees it, with or without this mod. The host lets them fall, and the one who made a titan takes it away: Photon lets nobody else do that.
void titans_leave(const int *ids, int n)
{
    double at = now_s() + .5;
    for (int i = 0; i < n; i++) {
        int k = 0;
        if (ids[i] <= 0) continue;
        while (k < 24 && leaving[k].id != ids[i]) k++;
        if (k < 24) continue;
        for (k = 0; k < 24 && leaving[k].id; k++) { }
        if (k == 24) return;
        leaving[k].id = ids[i]; leaving[k].told = 0; leaving[k].at = at;
        at += .4;
    }
}

/// At most one titan is told in one frame.
void titans_leave_tick(void)
{
    static void *m_fall, *m_mine;
    for (int i = 0; i < 24; i++) {
        if (!leaving[i].id) continue;
        double t = now_s();
        void *v, *o;
        if (!in_room || !game_player()) { leaving[i].id = 0; continue; }
        if (t < leaving[i].at) continue;
        o = titan_by(leaving[i].id, &v);
        if (!o || t > leaving[i].at + 20) { leaving[i].id = 0; continue; }
        if (!m_fall) { m_fall = il2_method(il2_class("", "TitanAI_Multi"), "KilledByBoss", 0, 0); m_mine = il2_method(il2_class("Photon.Pun", "PhotonView"), "get_IsMine", 0, 0); }
        if (am_host && !titan_fell(o)) { if (!leaving[i].told) { leaving[i].told = 1; if (m_fall) il2_call(m_fall, o, 0); return; } }      // also when I am the host only since now
        else if (t > leaving[i].at + 9.5) {                  // the game does it after ten seconds, but only when the host has made it
            void *is = m_mine ? il2_call(m_mine, v, 0) : 0, *a[] = { il2_call(m_go, o, 0) };
            if (!is || !UNBOX(is, unsigned char)) continue;
            leaving[i].id = 0;
            if (il2_alive(a[0]) && m_destroy) il2_call(m_destroy, 0, a);
            return;
        }
    }
}

static void place_tick(void)
{
    static void *t_titan, *f_agent, *m_child, *m_enable, *m_enabled;
    if (!t_titan) {
        void *k = il2_class("", "TitanAI_Multi"), *beh = il2_class("UnityEngine", "Behaviour");
        t_titan = il2_held(il2_hold(il2_type(k)));
        f_agent = il2_field(k, "agent");
        m_child = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponentInChildren", 2, "Type");
        m_enable = il2_method(beh, "set_enabled", 1, 0);
        m_enabled = il2_method(beh, "get_enabled", 0, 0);
    }
    for (int i = 0; i < 24; i++) {
        if (!to_place[i].go) continue;
        void *go = il2_held(to_place[i].go);
        unsigned char yes = 1, no = 0;
        void *a[] = { t_titan, &yes }, *t = il2_alive(go) && m_child ? il2_call(m_child, go, a) : 0, *agent = il2_alive(t) ? il2_ref(t, f_agent) : 0, *on = il2_alive(agent) ? il2_call(m_enabled, agent, 0) : 0;
        if (on && UNBOX(on, unsigned char)) {
            void *off[] = { &no }, *back[] = { &yes };
            il2_call(m_enable, agent, off);
            game_place(game_transform(t), to_place[i].at, qturn(0, 0, 0));
            il2_call(m_enable, agent, back);
        } else if (il2_alive(go) && now_s() < to_place[i].until) continue;
        il2_drop(to_place[i].go);
        to_place[i].go = 0;
    }
}

static void size_tick(void)
{
    for (int i = 0; i < 60; i++) {
        if (!to_pace[i].go || now_s() < to_pace[i].at) continue;
        void *t = titan_part(il2_held(to_pace[i].go), 0);
        static void *walks[2], *runs[2];
        if (!walks[0]) for (int k = 0; k < 2; k++) { void *c = il2_class("", k ? "CrawlerAIMulti" : "TitanAI_Multi"); walks[k] = il2_field(c, "walkSpeed"); runs[k] = il2_field(c, "runSpeed"); }
        int k = t && il2_is(t, "CrawlerAIMulti");
        for (int j = 0; j < 2 && t; j++) { void *f = j ? runs[k] : walks[k]; float v = 0; if (!f) continue; il2_get(t, f, &v); v *= to_pace[i].by; il2_set(t, f, &v); }
        il2_drop(to_pace[i].go);
        to_pace[i].go = 0;
    }
    for (int i = 0; i < 60; i++) {
        if (!to_size[i].go || now_s() < to_size[i].at) continue;
        void *go = il2_held(to_size[i].go);
        if (il2_alive(go)) titan_size(go_transform(go), to_size[i].size);
        il2_drop(to_size[i].go);
        to_size[i].go = 0;
    }
}

int spawn_boss(int kind)
{
    static const char *const prefab[] = { "networkArmouredTitan", "FemaleMulti", "WarhammerMulti" };
    static void *f_at[3];
    if (!f_at[0]) { void *pm = il2_class("", "PlayerManager"); f_at[0] = il2_field(pm, "armouredSpawn"); f_at[2] = il2_field(pm, "bossSpawn"); }
    void *tr = f_at[kind] ? il2_ref(game_player(), f_at[kind]) : 0, *go = make(prefab[kind], il2_alive(tr) ? game_pos(tr) : (V3){ 0, 0, 0 });
    if (!go) return 0;
    for (int i = 0; i < 4; i++) if (!il2_alive(il2_held(bosses[i]))) { il2_drop(bosses[i]); bosses[i] = il2_hold(go); break; }
    return 1;
}
static int boss_count(void) { int n = 0; for (int i = 0; i < 4; i++) n += bosses[i] && il2_alive(il2_held(bosses[i])); return n; }
static void bosses_gone(void) { for (int i = 0; i < 4; i++) { void *go = il2_held(bosses[i]), *a[] = { go }; if (il2_alive(go) && am_host) il2_call(m_destroy, 0, a); il2_drop(bosses[i]); bosses[i] = 0; } }

// ---- who is in which team, and joining a game that is on ----

static int pick = -1;
static char on_name[40], on_sides[400];                      // what the host tells everybody
static int sided(int g) { return g == G_TEAMS || g == G_FLAGS || g == G_BALL || g == G_PAINT || g == G_FOOTBALL || g == G_VOLLEY; }
static int named(const char *s) { for (int i = 0; i < GAMES; i++) if (!strcmp(game_names[i], s)) return i; return -1; }
int games_pick(void) { return pick; }
int games_titans_wanted(void)
{
    int g = am_host ? running : in_room ? named(on_name) : -1;
    return g == G_WAVES || g == G_HORDE || g == G_SIZES || g == G_RACE || (in_room && !am_host && (!strcmp(on_name, "Titan rain") || !strcmp(on_name, "Random event")));
}
static int sides_now(Teams *t)
{
    if (am_host) { if (running >= 0) *t = team; else t->n = 0; return t->n; }
    t->n = 0;
    for (const char *p = on_sides; *p && t->n < 24; ) {
        int a, s;
        if (sscanf(p, "%d:%d", &a, &s) == 2) { t->actor[t->n] = a; t->side[t->n++] = s != 0; }
        p = strchr(p, ',');
        if (!p) break;
        p++;
    }
    return t->n;
}
static void names_in(const Teams *t, int side, char *out, int size)
{
    int n = 0;
    *out = 0;
    for (int i = 0; i < t->n && n < size - 44; i++) {
        if ((side >= 0 && t->side[i] != side) || person_of(t->actor[i]) < 0) continue;
        n += snprintf(out + n, size - n, "%s%s", n ? ", " : "", t->actor[i] == my_actor ? "<b>you</b>" : person_name(t->actor[i]));
    }
    if (!n) snprintf(out, size, "nobody yet");
}
const char *games_teams_text(void)
{
    static char s[900];
    char a[380], b[380];
    const char *now = am_host ? running >= 0 ? game_names[running] : "" : on_name;
    Teams t;
    if (!in_room) return "You are not in a server. Games are played in one.";
    if (!*now) return "No game is on right now. The host starts them.";
    int g = named(now);
    sides_now(&t);
    if (g == G_TOWN) { snprintf(s, sizeof s, "<b>%s</b> is on. %s", now, shigan_status()); return s; }
    if (g < 0 || !sided(g)) {
        if (t.n && g >= 0 && arena_game(g)) { names_in(&t, -1, a, sizeof a); snprintf(s, sizeof s, "<b>%s</b> is on. In it: %s", now, a); }
        else snprintf(s, sizeof s, "<b>%s</b> is on. Everyone with the mod is in it.", now);
        return s;
    }
    names_in(&t, 0, a, sizeof a); names_in(&t, 1, b, sizeof b);
    snprintf(s, sizeof s, "<b>%s</b> is on.\n<color=#FF6B60>Red:</color> %s\n<color=#6BA8FF>Blue:</color> %s", now, a, b);
    return s;
}
static void tell_on(void)                                    // the host, twice a second
{
    char was[40], sides[400] = "", old[400];
    const char *now = running >= 0 ? game_names[running] : "";
    int n = 0;
    if (running >= 0) for (int i = 0; i < team.n && n < 380; i++) n += snprintf(sides + n, sizeof sides - n, "%d:%d,", team.actor[i], team.side[i]);
    room_text("dgNow", was, sizeof was);
    room_text("dgSides", old, sizeof old);
    void *told = room_prop("dgGame");
    if ((il2_is(told, "Boolean") && UNBOX(told, unsigned char)) != (running >= 0)) room_put("dgGame", net_bool(running >= 0), 0, 0);
    if (strcmp(was, now) || strcmp(old, sides)) room_put("dgNow", il2_str(now), "dgSides", il2_str(sides));
}
static void hear_on(void)                                    // everyone else: a game is on, and I am not in it
{
    static char told[40];
    static double at;
    room_text("dgNow", on_name, sizeof on_name);
    room_text("dgSides", on_sides, sizeof on_sides);
    if (strcmp(told, on_name)) { strcpy(told, on_name); at = now_s() + 6; return; }
    if (!at || now_s() < at) return;
    at = 0;
    Teams t;
    int g = named(on_name);
    if (g < 0 || !(sided(g) || arena_game(g))) return;
    sides_now(&t);
    if (side_of(&t, my_actor) < 0) tell("%s is on. To join it: menu, Play, Join a game", on_name);
}
static void answer(int to, const char *text) { if (to == my_actor) { if (menu_open()) note("%s", text); else tell("%s", text); } else net_msg(1, to, "joined", "s", text); }

/// Host: this player wants into the game that is on. Side -1 = the smaller team.
static void join(int a, int side)
{
    char s[120];
    int g = running, n[2] = { 0, 0 }, at = -1;
    if (g < 0) { answer(a, "No game is on. You are in when the next one starts"); return; }
    if (g < G_TAG) { snprintf(s, sizeof s, "%s: everyone in the server is in it", game_names[g]); answer(a, s); return; }
    if (g == G_TAG || g == G_HIDE || g == G_RACE || g == G_TOWN) { snprintf(s, sizeof s, "%s: you are in it already", game_names[g]); answer(a, s); return; }
    if (g == G_POTATO || g == G_LAVA || g == G_ROYALE || g == G_BOWLING) { snprintf(s, sizeof s, "%s: you are in when the next one starts", game_names[g]); answer(a, s); return; }
    for (int i = 0; i < team.n; i++) { if (team.actor[i] == a) at = i; else if (person_of(team.actor[i]) >= 0) n[team.side[i] != 0]++; }
    int old = at >= 0 ? team.side[at] : -1;
    if (!sided(g)) side = g == G_GUNS || g == G_FIGHT ? n[0] <= n[1] ? 0 : 1 : at >= 0 ? old : 0;      // prop hunt: whoever comes later seeks
    else if (side < 0) side = at >= 0 ? old : n[0] <= n[1] ? 0 : 1;
    else if (old != side && n[side] > n[1 - side]) { answer(a, side ? "Blue has more players already. Red needs you" : "Red has more players already. Blue needs you"); return; }
    if (old != side) {
        if (at < 0) { if (team.n == 24) { answer(a, "The game is full"); return; } at = team.n++; team.actor[at] = a; }
        team.side[at] = side;
        if (paints(g) || (g == G_FLAGS && pr_get("set_flag_guns"))) paint_join(a, side);
        if (g == G_FLAGS) ctf_join(a, side);
        if (g == G_BALL) dodge_join(a, side);
        if (sports(g)) sport_join(a, side);
        if (g == G_TEAMS) publish();
        if (sided(g)) all("%s plays for %s now", person_name(a), side ? "Blue" : "Red"); else all("%s joins the game", person_name(a));
    }
    if (arena_game(g)) arena_spot_for(a, side, n[side]);
    else { snprintf(s, sizeof s, "You are in: %s", game_names[g]); answer(a, s); }
}
void games_choose(int side)
{
    static const char *const name[3] = { "any team", "Red", "Blue" };
    pick = side;
    if (!in_room) { note("You are in no server. This counts in the next game"); return; }
    publish_int("dgTeam", side);
    if (am_host ? running < 0 : !*on_name) { if (side < 0) note("The host puts you in a team"); else note("You play for %s in the next game with teams", name[side + 1]); return; }
    if (am_host) join(my_actor, side); else for (int i = 0; i < people_n; i++) if (people[i].master) { net_msg(1, people[i].actor, "jointeam", "i", side); note("Asked the host: %s", name[side + 1]); }
}
/// The teams for a new game: what everyone chose, and the others where somebody is missing. Never all in one team.
static void sides_for(const int *l, int n, int *side)
{
    int c[2] = { 0, 0 };
    for (int i = 0; i < n; i++) { int k = person_of(l[i]); side[i] = l[i] == my_actor ? pick : k >= 0 ? people[k].pick : -1; if (side[i] >= 0) c[side[i]]++; }
    for (int i = 0; i < n; i++) if (side[i] < 0) { side[i] = c[0] <= c[1] ? 0 : 1; c[side[i]]++; }
    for (int i = n - 1; i >= 0 && n > 1 && (abs(c[0] - c[1]) > 2 || !c[0] || !c[1]); i--) {
        int big = c[0] > c[1] ? 0 : 1;
        if (side[i] != big) continue;
        side[i] = 1 - big; c[big]--; c[1 - big]++;
    }
}

// ---- start and stop ----

int games_any(void) { return running >= 0 || (in_room && !am_host && on_name[0] && strcmp(on_name, "Random event")); }
/// Kills in a game do not count for the leaderboard, on every device. The host tells it to the others (dgGame), also to those with the PC version.
int games_unfair(void) { return running >= 0 || (in_room && !am_host && on_name[0]); }
int games_on(void) { return running >= 0 || waiting >= 0; }
static int fights(int g) { return g == G_DUNGEON || g == G_ZOMBIES || g == G_CASTLE; }          // dungeon.c runs it
static int paints(int g) { return g == G_PAINT || g == G_GUNS || g == G_PROPS; }
static int sports(int g) { return g >= G_FOOTBALL && g <= G_BOWLING ? g - G_FOOTBALL + 1 : 0; }
static int arena_game(int g) { return fights(g) || paints(g) || sports(g) || g == G_PARK || g == G_FLAGS || g == G_BALL || g == G_PAINT || g == G_DUNGEON || g == G_HILL || g == G_FIGHT; }
static int arena_of(int g) { return g == G_ZOMBIES ? A_ZOMBIES : g == G_CASTLE ? A_CASTLE : sports(g) ? A_HALL : g == G_PARK ? A_PARKOUR : g == G_PROPS ? A_VILLAGE : g == G_GUNS ? A_PAINT : g == G_FLAGS ? A_FLAGS : g == G_PAINT ? pr_get("set_paint_fort") ? A_FORT : A_PAINT : g == G_DUNGEON ? A_DUNGEON : g == G_HILL || g == G_FIGHT ? A_COLOS : A_GYM; }
static int arena_ready(int g) { return arena_kind() == arena_of(g) && (!sports(g) || arena_room() == sports(g)); }
static int single(int g) { return g == G_ROYALE || g == G_GUNS || g == G_BOWLING || g == G_PARK || g == G_HILL || g == G_POTATO || g == G_RACE || g == G_LAVA || g == G_TAG || g == G_FIGHT; }      // everyone for themselves
int games_use_gym(void) { return running >= 0 && arena_game(running); }
static int players(int *out, int need)
{
    int n = 0;
    for (int i = 0; i < people_n; i++) if (people[i].plays && (!need || people[i].version >= need) && n < 24) out[n++] = people[i].actor;
    return n;
}

static void publish(void)                                    // blade fights need rules every player's machine can read
{
    char s[400] = "";
    int n = 0;
    if (running == G_TEAMS) for (int i = 0; i < team.n && n < 380; i++) n += snprintf(s + n, sizeof s - n, "%d:%d,", team.actor[i], team.side[i]);
    room_put("dgxFight", net_int(running == G_FIGHT || running == G_TEAMS || running == G_HILL || running == G_ROYALE ? pr_option("set_fight_health", 3) : 0), "dgxTeams", il2_str(s));
    room_put("dgKills", net_int(running == G_RACE ? pr_option("set_kill_goal", 10) : 0), "dgLava", net_int(0));
}

static void reset(void)
{
    wave = left_ = seeker_n = sized_n = caps[0] = caps[1] = alive_n = 0;
    fuse = race_go = 0;
    size_ = 2;
    next = wave_ends = next_spawn = next_round = 0;
    team.n = 0;
    memset(score, 0, sizeof score);
    memset(score_of, 0, sizeof score_of);
    for (int i = 0; i < 60; i++) { il2_drop(mine[i]); mine[i] = 0; }
}

static void add(int actor, int n)
{
    for (int i = 0; i < 24; i++) if (score_of[i] == actor || !score_of[i]) { score_of[i] = actor; score[i] += n; return; }
}

static const char *scores(void)
{
    static char s[200];
    if (running == G_FLAGS) return ctf_status();
    if (fights(running)) return dungeon_status();
    if (running == G_PROPS) { snprintf(s, sizeof s, "%d still hide", paint_props()); return s; }
    if (running == G_BOWLING || running == G_PARK || running == G_TOWN) return "";
    if (running == G_ROYALE || running == G_POTATO || running == G_LAVA) { snprintf(s, sizeof s, "%d player%s left", alive_n, alive_n == 1 ? "" : "s"); return s; }
    if (running == G_BALL || running == G_PAINT || sports(running)) snprintf(s, sizeof s, "Red %d - Blue %d", caps[0], caps[1]);
    else if (running == G_HIDE) snprintf(s, sizeof s, "%d seeker%s", seeker_n, seeker_n == 1 ? "" : "s");
    else if (running == G_TEAMS) {
        int t[2] = { 0, 0 };
        for (int i = 0; i < 24; i++) { int k = score_of[i] ? side_of(&team, score_of[i]) : -1; if (k >= 0) t[k] += score[i]; }
        snprintf(s, sizeof s, "Red %d - Blue %d", t[0], t[1]);
    } else {
        int used[24] = { 0 }, n = 0;
        s[0] = 0;
        for (int k = 0; k < 3; k++) {
            int b = -1;
            for (int i = 0; i < 24; i++) if (score_of[i] && !used[i] && (b < 0 || score[i] > score[b])) b = i;
            if (b < 0) break;
            used[b] = 1;
            n += snprintf(s + n, sizeof s - n, "%s%s %d", k ? ", " : "", person_name(score_of[b]), score[b]);
        }
    }
    return s;
}

const char *games_status(void)
{
    static char s[260];
    if (!in_room) return "You are not in a server";
    if (waiting >= 0) return "Opening the map...";
    if (running < 0) return am_host ? "No game running" : "Only the host of a server can start a game";
    if (running == G_TOWN) return shigan_status();
    if (running == G_WAVES) snprintf(s, sizeof s, "Wave %d, %d titans left", wave, left_);
    else if (running == G_SIZES) snprintf(s, sizeof s, "%s titans", size_names[size_]);
    else if (running == G_RUSH) snprintf(s, sizeof s, "Boss %d", wave);
    else if (running == G_HORDE) snprintf(s, sizeof s, "The horde, wave %d", wave);
    else if (running == G_FLAGS) snprintf(s, sizeof s, "Capture the flag. %s", scores());
    else if (fights(running)) snprintf(s, sizeof s, "%s", scores());
    else snprintf(s, sizeof s, "%s, %.0f s left. %s", game_names[running], ends > now_s() ? ends - now_s() : 0, scores());
    return s;
}

static char over_text[200];
void games_stop(const char *why)
{
    if (waiting >= 0 && running < 0) { waiting = -1; return; }
    if (running < 0) return;
    char s[300], last[200] = "";
    int g = running;
    if (g >= G_TAG && strcmp(why ? why : "", over_text)) snprintf(last, sizeof last, "%s", scores());
    snprintf(s, sizeof s, "%s%s%s", why ? why : "", *last ? ". " : "", last);
    running = -1;
    shigan_end();
    if (am_host) { dodge_end(); paint_end(); ctf_end(); dungeon_end(); sport_end(); royale_end(); }
    bosses_gone();
    reset();
    if (!am_host) return;
    hud_over(why ? s : 0);
    if (g == G_LAVA) hud_lava(0, 0);
    if (g >= G_TAG) publish();
    if (why) all("%s", s);
}

void games_start(int g)
{
    int l[24], n = 0;
    if (!am_host) { not_host("start games"); return; }
    if (elo_on()) { note("Not during a ranked race"); return; }
    if (g == G_TOWN) {
        const char *no = shigan_why();
        if (no) { note("%s", no); return; }
        waiting = -1;
        if (running >= 0) games_stop(0);
        reset();
        running = g;
        bosses_gone();
        shigan_begin();
        publish();
        return;
    }
    if (g >= G_TAG) {
        int need = g == G_PROPS ? 164 : g >= G_ZOMBIES ? 133 : g == G_DUNGEON ? 131 : g > G_DUNGEON || (g == G_PAINT && pr_get("set_paint_fort")) ? 127 : g == G_FLAGS ? 126 : g == G_PAINT ? 121 : g == G_BALL ? 119 : g == G_FIGHT ? 127 : 0;
        n = players(l, need);
        if (n < (fights(g) || sports(g) || g == G_PARK ? 1 : 2)) { if (need) note("Needs at least 2 players with DoggoLeveling 1.%d or newer", need - 100); else note("Needs at least 2 players who have the mod"); return; }
        if (arena_game(g) && !arena_ready(g)) { if (sports(g)) arena_room_put(sports(g)); waiting = g; wait_ends = now_s() + 12; arena_open(arena_of(g)); return; }
    }
    waiting = -1;
    if (running >= 0) games_stop(0);
    reset();
    running = g;
    if (g < G_TAG) { next = now_s() + 5; all("%s starts in 5 seconds", game_names[g]); return; }
    int minutes = pr_option("set_minutes", 5);
    ends = now_s() + minutes * 60;
    safe_until = now_s() + 5;
    for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1), x = l[i]; l[i] = l[j]; l[j] = x; }
    if (g == G_TAG) { it = l[0]; all("Tag! %s is it", person_name(it)); }
    else if (g == G_HIDE) { seekers[seeker_n++] = first_seeker = l[0]; seek_at = now_s() + 30; all("Hide! %s seeks in 30 seconds", person_name(l[0])); }
    else if (g == G_ROYALE) {
        memcpy(alive, l, sizeof alive);
        alive_n = n;
        V3 mid = { 0, 0, 0 };
        int k = 0;
        for (int i = 0; i < people_n; i++) if (people[i].seen && !in_arena(people[i].head)) { mid = vadd(mid, people[i].head); k++; }
        if (k) mid = vmul(mid, 1.f / k);
        ends = now_s() + 600;
        royale_begin(mid, 150, 210);
        all("Battle royale! Stay in the circle. It gets smaller in 15 seconds. Who is down is out");
    } else if (g == G_GUNS || g == G_PROPS || g == G_BOWLING || g == G_PARK) {
        team.n = n;
        int seek = n < 4 ? 1 : n / 3;
        for (int i = 0; i < n; i++) { team.actor[i] = l[i]; team.side[i] = g == G_PROPS ? i >= seek : i % 2; }
        if (g != G_PARK) arena_score(0, 0);
        if (g != G_PARK) arena_spots(&team);
        if (g == G_GUNS) { paint_begin_as(&team, P_GUNS, 6); all("Gun game! Every second hit gives you the next gun. The first with 10 hits wins"); }
        if (g == G_PROPS) { paint_begin_as(&team, P_PROPS, 40); all("Prop hunt! Hide in 40 seconds. Left trigger = look like something else"); }
        if (g == G_BOWLING) { ends = now_s() + 3600; sport_begin(BOWLING, &team); all("Bowling! Five rounds. %s starts", person_name(l[0])); }
        if (g == G_PARK) { static int last; int c = pr_option("set_park", 0); last = last % 3 + 1; park_begin(c > 0 && c < 4 ? c : last); all("Parkour race! The first at the end wins"); }
    }
    else if (fights(g) || g == G_HILL) {
        team.n = n;
        for (int i = 0; i < n; i++) { team.actor[i] = l[i]; team.side[i] = g == G_HILL ? i % 2 : 0; }
        arena_score(0, 0);
        arena_spots(&team);
        if (fights(g)) dungeon_begin(n); else all("King of the hill! Stand alone on the hill in the middle. %d points win", pr_option("set_hill_points", 40));
    } else if (g == G_POTATO || g == G_LAVA) {
        memcpy(alive, l, sizeof alive);
        alive_n = n;
        if (g == G_POTATO) { it = l[0]; fuse = now_s() + rnd(18, 28); safe_until = now_s() + 3; all("Hot potato! %s holds the bomb. Touch someone to pass it on", person_name(it)); }
        else { fuse = now_s() + 10; all("In 10 seconds the floor is lava! Get in the air and stay there"); }
    } else if (g == G_RACE) { elo_sweep(); race_go = now_s() + 5; all("Kill race! The first with %d titan kills wins. It begins in 5 seconds", pr_option("set_kill_goal", 10)); }
    else {
        char names[2][90] = { "", "" };
        int side[24];
        sides_for(l, n, side);
        team.n = n;
        for (int i = 0; i < n; i++) {
            team.actor[i] = l[i];
            team.side[i] = side[i];
            int k = (int)strlen(names[side[i]]);
            snprintf(names[side[i]] + k, sizeof names[0] - k, "%s%s", k ? ", " : "", person_name(l[i]));
        }
        int guns = pr_get("set_flag_guns");
        if (arena_game(g)) { arena_score(0, 0); safe_until = now_s() + 6; }
        if (g == G_FLAGS || g == G_PAINT || g == G_FIGHT) arena_spots(&team);
        if (g == G_PAINT || (g == G_FLAGS && guns)) paint_begin(&team);
        if (g == G_FLAGS) ctf_begin(&team, minutes, guns);
        if (g == G_BALL) dodge_begin(&team);
        if (sports(g)) { arena_spots(&team); sport_begin(sports(g), &team); if (n == 1) { all("Practice: you play alone"); publish(); return; } }
        if (g == G_FIGHT) all("Blade fight! Everyone for themselves"); else all("Red: %s | Blue: %s", names[0], names[1]);
    }
    publish();
}

// ---- the pay for a game: by the minute, for everyone in it, and twice as much for who wins. The numbers are in worth.h ----

static int playing = -1;                                     // the game I am paid for
static float played, over_for;
static double last_look, over_at = -100;
static int in_it(int g)
{
    int l[24], n = 0, me = 0;
    if (g == G_TOWN) return shigan_game();                     // alone too
    if (!sided(g) && !arena_game(g)) return players(l, 0) > 1;                                   // these are for everyone in the server
    if (am_host) { for (int i = 0; i < team.n; i++) { n++; me |= team.actor[i] == my_actor; } return n > 1 && me; }
    for (const char *p = on_sides; *p;) { n++; me |= atoi(p) == my_actor; while (*p && *p != ',') p++; if (*p) p++; }
    return n > 1 && me;
}
/// Twice a second, for everyone: how long I am in the game that is on. The titan games pay by the titan, the dungeon and the waves by the room.
static void pay_clock(void)
{
    double now = now_s();
    float dt = now - last_look > 2 ? 2 : (float)(now - last_look);
    last_look = now;
    int g = !in_room ? -1 : am_host ? running : *on_name ? named(on_name) : -1;
    if (g >= 0 && (g < G_TAG || fights(g))) g = -1;
    if (g == playing) { if (g >= 0 && in_it(g)) played += dt; return; }
    if (playing >= 0) { over_at = now; over_for = played; pr_played_game(played); }
    playing = g;
    played = 0;
}
/// From the host: I won. It can come a moment after the end, which has paid me already.
static void i_won(void)
{
    int after = playing < 0 && now_s() - over_at < 5;
    if (after) over_at = -100;
    pr_won_game(after ? over_for : played, after);
    played = 0;
}

/// Host: the Armoured Titan is beaten, and everybody with the mod gets what a won game pays.
static void reward_one(int actor);
void games_shigan_won(void) { int l[24], n = players(l, 0); for (int i = 0; i < n; i++) reward_one(l[i]); }

/// Coins and XP for everyone on the team that won. Each player's own DoggoLeveling adds them.
static void reward_one(int actor) { if (actor == my_actor) i_won(); else if (person_of(actor) >= 0) net_msg(1, actor, "gamewon", ""); }
static int best_player(void) { int b = -1; for (int i = 0; i < 24; i++) if (score_of[i] && score[i] > 0 && (b < 0 || score[i] > score[b])) b = i; return b < 0 ? 0 : score_of[b]; }

static void reward(int side)
{
    if (running >= 0 && single(running)) { if (running == G_LAVA) for (int i = 0; i < alive_n; i++) reward_one(alive[i]); else if (running != G_POTATO && best_player()) reward_one(best_player()); return; }
    if (side < 0) return;
    for (int i = 0; i < team.n; i++) {
        if (team.side[i] != side) continue;
        if (team.actor[i] == my_actor) i_won(); else if (person_of(team.actor[i]) >= 0) net_msg(1, team.actor[i], "gamewon", "");
    }
}

void games_paint_point(int side, int by, int hit)
{
    if (running != G_PAINT) return;
    char a[40], b[40];
    snprintf(a, sizeof a, "%s", person_name(by));
    snprintf(b, sizeof b, "%s", person_name(hit));
    caps[side]++;
    arena_score(caps[0], caps[1]);
    all("%s knocked out %s! Red %d - Blue %d", a, b, caps[0], caps[1]);
    if (caps[side] < pr_option("set_paint_points", 25)) return;
    reward(side);
    games_stop(side ? "Blue wins" : "Red wins");
}

void games_flags_over(int side, const char *text)
{
    if (running != G_FLAGS) return;
    reward(side);
    snprintf(over_text, sizeof over_text, "%s", text);
    games_stop(over_text);
}

// ---- upkeep, twice a second ----

static int titan_lives(void *go) { int fell; return titan_part(go, &fell) && !fell; }

static int titans(void) { static void *l[80]; return game_titans(l, 80); }

static int to_make;                                          // titans of this wave that wait until there is room for them
static void count_titans(void)
{
    left_ = 0;
    for (int i = 0; i < 60; i++) if (mine[i]) { if (il2_alive(il2_held(mine[i])) && titan_lives(il2_held(mine[i]))) left_++; else { il2_drop(mine[i]); mine[i] = 0; } }
}
/// The titans of a wave don't come all at once: never more than the headsets can take.
static void more_titans(void)
{
    count_titans();
    int most = wave_titans_at_once(wave, people_n);
    for (int n = 0; to_make > 0 && left_ < most && n < 6; n++) {
        float r = rnd(0, 1), big = wave_size(wave);
        const char *kind = r < wave_abnormal(wave) ? "Abnormal" : r > .9f ? "Crawler" : "Normal";
        void *go = spawn_titan(kind, *kind == 'C' ? 0 : rnd(big, big + 1.5f));
        to_make--;
        if (!go) continue;
        for (int k = 0; k < 60; k++) if (!mine[k]) { mine[k] = il2_hold(go); left_++; break; }
        titan_quicker(go, wave_speed(wave));
    }
    left_ += to_make;
}
static void wave_tick(void)
{
    if (!wave) to_make = 0;
    if (wave > 0 && now_s() < wave_ends) more_titans(); else { count_titans(); left_ += to_make; }
    if (wave > 0 && (left_ > 0 || boss_count()) && now_s() < wave_ends) return;
    if (wave > 0 && wave_ends > 0) {
        if (left_) all("Wave %d ran out of time", wave); else all("Wave %d cleared!", wave);
        wave_ends = to_make = 0;
        next = now_s() + 8;
        return;
    }
    wave++;
    to_make = wave_titans(wave, people_n);
    wave_ends = now_s() + wave_time(to_make);
    more_titans();
    int bosses = 0;
    if (wave % 5 == 0) for (int k = rand() % 3, i = 0; i < wave_bosses(wave); i++, k = (k + 1) % 3) bosses += spawn_boss(k) != 0;
    const char *news = wave_titan_news(wave);
    all("Wave %d%s%s: %d titans%s", wave, *news ? ", " : "", news, left_, bosses > 1 ? " and two bosses" : bosses ? " and a boss" : "");
}

/// The horde never ends, and every 75 seconds a harder wave of it begins.
static void horde_tick(void)
{
    if (now_s() > wave_ends) {
        wave++;
        wave_ends = now_s() + HORDE_STEP;
        const char *news = wave_titan_news(wave);
        if (*news) all("The horde, wave %d: %s!", wave, news); else all("The horde is coming!");
    }
    if (titans() >= wave_horde(wave, people_n, pr_option("set_horde", 20))) return;
    float r = rnd(0, 1), big = wave_size(wave);
    const char *kind = r < wave_abnormal(wave + 2) ? "Abnormal" : r > .92f ? "Crawler" : "Normal";
    titan_quicker(spawn_titan(kind, *kind == 'C' ? 0 : rnd(big, big + 1.5f)), wave_speed(wave));
}

static void sizes_tick(void)
{
    if (now_s() > wave_ends) {
        wave_ends = now_s() + 90;
        size_ = (size_ + 1 + rand() % 4) % 5;
        sized_n = 0;
        all("%s titans!", size_names[size_]);
    }
    void *l[60];
    int n = game_titans(l, 60);
    for (int i = 0; i < n; i++) {
        int id = photon_id(l[i]), k = 0;
        if (!id) continue;
        while (k < sized_n && sized[k] != id) k++;
        if (k < sized_n || sized_n == 80) continue;
        sized[sized_n++] = id;
        titan_size(l[i], sizes[size_]);
    }
}

static void rush_tick(void)
{
    static const char *const names[] = { "Armored", "Female", "Warhammer" };
    if (boss_count()) return;
    if (left_) { left_ = 0; next = now_s() + 8; all("Boss %d is gone! Next one coming", wave); return; }
    int kind = wave % 3;
    if (!spawn_boss(kind)) { games_stop("Boss rush stopped"); return; }
    wave++;
    left_ = 1;
    all("Boss %d: %s Titan", wave, names[kind]);
}

static int head_of(int actor, V3 *at) { int k = person_of(actor); if (k < 0 || !people[k].seen) return 0; *at = people[k].head; return 1; }

static void tag_tick(void)
{
    int l[24], n = players(l, 0), here = 0;
    V3 me, o;
    if (n < 2) { games_stop("Not enough players"); return; }
    for (int i = 0; i < n; i++) here |= l[i] == it;
    if (!here) { it = l[0]; all("%s is it", person_name(it)); }
    for (int i = 0; i < n; i++) if (l[i] != it) add(l[i], 1);
    if (now_s() < safe_until || !head_of(it, &me)) return;
    for (int i = 0; i < n; i++) {
        if (l[i] == it || !head_of(l[i], &o) || vdist(me, o) > 2.5f) continue;
        char old[40];
        snprintf(old, sizeof old, "%s", person_name(it));
        it = l[i];
        safe_until = now_s() + 4;
        all("%s tagged %s!", old, person_name(it));
        return;
    }
}

static void hide_tick(void)
{
    if (seek_at > 0) { if (now_s() < seek_at) return; seek_at = 0; all("Seekers go!"); }
    int l[24], n = players(l, 0), hiding = 0, k = 0;
    for (int i = 0; i < seeker_n; i++) if (person_of(seekers[i]) >= 0) seekers[k++] = seekers[i];
    seeker_n = k;
    if (!k) { games_stop("The seeker left"); return; }
    for (int i = 0; i < n; i++) {
        int found = 0, seeks = 0;
        V3 a, b;
        for (int s = 0; s < seeker_n; s++) seeks |= seekers[s] == l[i];
        if (seeks) continue;
        if (head_of(l[i], &a)) for (int s = 0; s < seeker_n; s++) if (head_of(seekers[s], &b) && vdist(a, b) <= 2.5f) found = 1;
        if (!found || seeker_n == 24) { hiding++; continue; }
        seekers[seeker_n++] = l[i];
        all("%s was found and now seeks", person_name(l[i]));
    }
    if (!hiding) { reward_one(first_seeker); games_stop("Everyone was found. Seekers win"); }
}

static void ball_tick(void)
{
    if (arena_kind() != A_GYM) { games_stop("The gym was closed"); return; }
    if (next_round > 0) { if (now_s() < next_round) return; next_round = 0; dodge_round(); all("Next round!"); return; }
    int won = dodge_winner(), r = 0, b = 0;
    if (won < 0) return;
    for (int i = 0; i < team.n; i++) if (person_of(team.actor[i]) >= 0) { if (team.side[i]) b = 1; else r = 1; }
    caps[won]++;
    arena_score(caps[0], caps[1]);
    if (caps[won] >= pr_option("set_dodge_rounds", 3)) { reward(won); games_stop(won ? "Blue wins" : "Red wins"); return; }
    if (!r || !b) { games_stop("A whole team has left"); return; }
    all("%s wins the round! Red %d - Blue %d", won ? "Blue" : "Red", caps[0], caps[1]);
    next_round = now_s() + 5;
}

// ---- the games of 1.27 ----

static void out_of(int actor)                                // hot potato and lava: this one is out
{
    for (int i = 0; i < alive_n; i++) if (alive[i] == actor) { alive[i] = alive[--alive_n]; return; }
}
static void last_one(void)
{
    char s[80];
    if (alive_n == 1) { snprintf(s, sizeof s, "%s wins", person_name(alive[0])); reward_one(alive[0]); } else snprintf(s, sizeof s, "Nobody is left");
    games_stop(s);
}

static void hill_tick(void)
{
    V3 c = arena_place();
    int on_it = 0, who = 0, goal = pr_option("set_hill_points", 40);
    if (arena_kind() != A_COLOS) { games_stop("The colosseum was closed"); return; }
    for (int i = 0; i < people_n; i++) {
        Person *p = &people[i];
        if (!p->seen || !p->plays || hypotf(p->head.x - c.x, p->head.z - c.z) > 5.2f || p->head.y > c.y + 4.5f || p->head.y < c.y) continue;
        on_it++;
        who = p->actor;
    }
    if (on_it != 1) return;
    add(who, 1);
    int has = 0;
    for (int i = 0; i < 24; i++) if (score_of[i] == who) has = score[i];
    arena_score(has, goal);
    if (has >= goal) { char s[80]; snprintf(s, sizeof s, "%s is king of the hill", person_name(who)); reward_one(who); games_stop(s); }
    else if (has % 10 == 0) all("%s has %d of %d", person_name(who), has, goal);
}

static void potato_tick(void)
{
    V3 me, o;
    for (int i = alive_n - 1; i >= 0; i--) if (person_of(alive[i]) < 0) out_of(alive[i]);
    if (alive_n < 2) { last_one(); return; }
    int here = 0;
    for (int i = 0; i < alive_n; i++) here |= alive[i] == it;
    if (!here) { it = alive[rand() % alive_n]; all("%s holds the bomb now", person_name(it)); }
    if (now_s() > fuse) {
        char old[40];
        snprintf(old, sizeof old, "%s", person_name(it));
        if (head_of(it, &me)) { net_msg(1, 0, "spearhit", "vfi", me, 7., -1); spear_seen_hit(it, me, 7, -1); }
        out_of(it);
        if (alive_n < 2) { all("BOOM! %s is out", old); last_one(); return; }
        it = alive[rand() % alive_n];
        fuse = now_s() + rnd(14, 24);
        safe_until = now_s() + 3;
        all("BOOM! %s is out. %s holds the next bomb", old, person_name(it));
        return;
    }
    if (now_s() < safe_until || !head_of(it, &me)) return;
    for (int i = 0; i < alive_n; i++) {
        if (alive[i] == it || !head_of(alive[i], &o) || vdist(me, o) > 2.5f) continue;
        it = alive[i];
        safe_until = now_s() + 1.5;
        all("%s has the bomb!", person_name(it));
        return;
    }
}

static void race_kill(int actor)                             // host: a titan kill by this player
{
    if (running != G_RACE || now_s() < race_go) return;
    int goal = pr_option("set_kill_goal", 10), has = 0;
    add(actor, 1);
    for (int i = 0; i < 24; i++) if (score_of[i] == actor) has = score[i];
    if (has < goal) { all("%s: %d of %d kills", person_name(actor), has, goal); return; }
    char s[80];
    snprintf(s, sizeof s, "%s wins the kill race", person_name(actor));
    reward_one(actor);
    games_stop(s);
}

static void lava_tick(void)
{
    for (int i = alive_n - 1; i >= 0; i--) if (person_of(alive[i]) < 0) out_of(alive[i]);
    if (fuse && now_s() > fuse) {
        float low = 1e9f, y;
        for (int i = 0; i < people_n; i++) if (people[i].seen && !in_arena(people[i].head)) for (int k = 0; k < 9; k++) {      // somebody may stand on a roof: also look around him
            V3 q = vup(people[i].head, 20);
            if (k) { q.x += 16 * sinf(k * .7854f); q.z += 16 * cosf(k * .7854f); }
            if (ground(q, 320, q.y, &y) && y < low) low = y;
        }
        fuse = 0;
        room_put("dgLava", net_int(1), 0, 0);
        if (low < 1e8f) hud_lava(1, low);
        all("The floor is lava, and it rises! Stay in the air");
    }
    if (alive_n < 2) last_one();
}

static void lava_gone(int actor)                             // host: this player touched the floor
{
    if (running != G_LAVA || fuse) return;
    int in = 0;
    for (int i = 0; i < alive_n; i++) in |= alive[i] == actor;
    if (!in) return;
    out_of(actor);
    if (alive_n > 1) all("%s touched the lava! %d left", person_name(actor), alive_n); else { all("%s touched the lava!", person_name(actor)); last_one(); }
}

/// My own kill of a titan: the host counts it in a kill race.
void games_my_kill(void) { if (kill_goal <= 0) return; if (am_host) race_kill(my_actor); else net_msg(1, 0, "gamekill", ""); }

static int leader(void)
{
    int t[2] = { caps[0], caps[1] };
    if (running == G_TEAMS) for (int i = 0; i < 24; i++) { int k = score_of[i] ? side_of(&team, score_of[i]) : -1; if (k >= 0) t[k] += score[i]; }
    return t[0] == t[1] ? -1 : t[0] > t[1] ? 0 : 1;
}

// When the host leaves, everything he had going is over and closed, and the next one starts with a fresh map.

/// I am the host now. What the others see ends with these words of mine.
static void take_over(void)
{
    if (running >= 0) return;
    int boss = frost_here() || bosses_rushing(), place = arena_kind() != 0;
    void *f = room_prop("dgxFight"), *k = room_prop("dgKills"), *l = room_prop("dgLava");
    int game = room_flag("dgGame") > 0 || (il2_is(f, "Int32") && UNBOX(f, int32_t) > 0) || (il2_is(k, "Int32") && UNBOX(k, int32_t) > 0) || (il2_is(l, "Int32") && UNBOX(l, int32_t) > 0);
    shigan_end();
    dodge_end(); paint_end(); ctf_end(); dungeon_left(); sport_end(); royale_end();
    if (game) publish();
    frost_dismiss();
    if (place) arena_close();
    if (boss || game || place) all("The host has left. What was going on is over, and the map is fresh for the new host");
}
/// Somebody without the mod is the host now, so nobody can end it with a word. The first of us takes the place down, and everyone's own game ends the rest by itself.
static void nobody_leads(void)
{
    for (int i = 0; i < people_n; i++) if (people[i].has_mod && people[i].actor < my_actor) return;
    room_clean();
}

/// Every half second: is it still the same host?
static void host_look(void)
{
    static int host;
    static char room[60];
    int now = 0, i;
    char name[60] = "";
    if (in_room) text_plain(room_name(), name, sizeof name);
    for (i = 0; i < people_n && in_room; i++) if (people[i].master) { now = people[i].actor; break; }
    int left = host && now && now != host && !strcmp(name, room);
    if (now || !in_room) { host = now; snprintf(room, sizeof room, "%s", name); }
    if (!left) return;
    race_host_left();
    if (!am_host) shigan_left();
    if (am_host) take_over(); else if (!people[i].has_mod) nobody_leads();
}

static int best_player_(void) { int b = -1; for (int i = 0; i < 24; i++) if (score_of[i] && score[i] > 0 && (b < 0 || score[i] > score[b])) b = i; return b < 0 ? 0 : score_of[b]; }
/// Host, twice a second: what everyone has before their eyes.
static void hud_now(void)
{
    if (running < 0) return;
    char s[260];
    double go = safe_until > now_s() && ends - safe_until > 0 && race_go == 0 && ends - now_s() > pr_option("set_minutes", 5) * 60 - 7 ? safe_until : 0, e = ends;
    int who[24], n = 0, mark = 0;
    if (running == G_WAVES || running == G_RUSH || running == G_HORDE || running == G_SIZES || running < G_TAG) { snprintf(s, sizeof s, "%s", games_status()); hud_say(game_names[running], next > now_s() && !wave ? next : 0, 0, 0, 0, 0, wave || running == G_SIZES ? s : ""); return; }
    snprintf(s, sizeof s, "%s", fights(running) ? dungeon_status() : running == G_TOWN ? shigan_status() : scores());
    char *own = strstr(s, " Your ");                         // the host's own health is nothing for the others
    if (own) *own = 0;
    if (running == G_TAG) { mark = 'T'; who[n++] = it; }
    else if (running == G_HIDE) { mark = 'S'; for (int i = 0; i < seeker_n; i++) who[n++] = seekers[i]; go = seek_at; }
    else if (running == G_RACE || running == G_FIGHT) { int b = best_player_(); if (b) { mark = 'L'; who[n++] = b; } }
    if (running == G_RACE) { go = race_go > now_s() ? race_go : 0; e = 0; if (!*s) snprintf(s, sizeof s, "First to %d kills", pr_option("set_kill_goal", 10)); }
    if (running == G_LAVA) go = fuse;
    if (running == G_PARK || running == G_BOWLING || running == G_TOWN || running == G_FLAGS || fights(running)) { if (running != G_PARK) e = 0; go = 0; }
    hud_say(game_names[running], go, e, mark, who, n, s);
}
static void slow(void)
{
    host_look();
    if (in_room) publish_int("dgTeam", pick);
    if (am_host) tell_on(); else if (in_room) hear_on(); else on_name[0] = on_sides[0] = 0;
    pay_clock();
    size_tick();
    place_tick();
    if (!am_host) { waiting = -1; if (running >= 0) { running = -1; reset(); } return; }
    if (waiting >= 0) { if (arena_ready(waiting)) games_start(waiting); else if (now_s() > wait_ends) { waiting = -1; tell("The map could not be opened"); } }
    hud_now();
    if (running < 0 || now_s() < next) return;
    if (running == G_WAVES) { wave_tick(); return; }
    if (running == G_HORDE) { horde_tick(); return; }
    if (running == G_SIZES) { sizes_tick(); return; }
    if (running == G_RUSH) { rush_tick(); return; }
    if (running == G_FLAGS) {                                // it keeps its own time
        if (arena_kind() != A_FLAGS) games_stop("The flag arena was closed");
        else if (!ctf_enough()) games_stop("A whole team has left");
        else if (pr_get("set_flag_guns")) paint_tick_host();
        return;
    }
    if (fights(running)) return;                             // it has no clock, and goes on every frame
    if (running == G_RACE || running == G_TOWN) return;
    if (now_s() > ends && running == G_PROPS) { for (int i = 0; i < team.n; i++) if (paint_is_prop(team.actor[i])) reward_one(team.actor[i]); games_stop("Time's up. The things win"); return; }
    if (now_s() > ends && running == G_HIDE) {
        int l[24], n = players(l, 0);
        for (int i = 0; i < n; i++) { int seeks = 0; for (int k = 0; k < seeker_n; k++) seeks |= seekers[k] == l[i]; if (!seeks) reward_one(l[i]); }
        games_stop("Time's up. Who was not found wins");
        return;
    }
    if (now_s() > ends) { reward(leader()); games_stop("Time's up"); return; }
    if (running == G_FIGHT) { if (arena_kind() != A_COLOS) games_stop("The colosseum was closed"); return; }
    if (running == G_TAG) tag_tick();
    else if (running == G_HIDE) hide_tick();
    else if (running == G_BALL) ball_tick();
    else if (running == G_PAINT) { if (!arena_paints()) games_stop("The paintball map was closed"); else if (!paint_tick_host()) games_stop("A whole team has left"); }
    else if (running == G_HILL) hill_tick();
    else if (running == G_POTATO) potato_tick();
    else if (running == G_LAVA) lava_tick();
    else if (running == G_ROYALE) { for (int i = alive_n - 1; i >= 0; i--) if (person_of(alive[i]) < 0) out_of(alive[i]); if (alive_n < 2) last_one(); }
    else if (running == G_GUNS) { if (arena_kind() != A_PAINT) games_stop("The paintball map was closed"); else if (!paint_tick_host()) games_stop("Not enough players"); }
    else if (running == G_PROPS) { if (arena_kind() != A_VILLAGE) games_stop("The village was closed"); else if (!paint_tick_host() && paint_props()) games_stop("The seekers have left"); }
    else if (sports(running)) { if (!arena_ready(running)) games_stop("The sports hall was closed"); else if (!sport_enough()) games_stop("A whole team has left"); }
    else if (running == G_PARK) { if (arena_kind() != A_PARKOUR) games_stop("The parkour was closed"); }
}

// ---- blade fights: every player's own game keeps their health ----

static int hp, me_out;
static double next_strike, next_hurt, next_rules;
static char teams_text[400];

static int side_in(int actor)
{
    char want[16];
    int n = snprintf(want, sizeof want, "%d:", actor);
    for (const char *p = teams_text; *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : "") if (!strncmp(p, want, n)) return p[n] == '1';
    return -1;
}
static int foes(int a, int b) { if (!*teams_text) return 1; int x = side_in(a), y = side_in(b); return x >= 0 && y >= 0 && x != y; }

static void fight_tick(void)
{
    if (now_s() > next_rules) {
        next_rules = now_s() + .5;
        void *v = room_prop("dgxFight"), *t = room_prop("dgxTeams");
        fight_max = il2_is(v, "Int32") ? UNBOX(v, int32_t) : 0;
        void *kills = room_prop("dgKills"), *hot = room_prop("dgLava");
        kill_goal = il2_is(kills, "Int32") ? UNBOX(kills, int32_t) : 0;
        lava = il2_is(hot, "Int32") && UNBOX(hot, int32_t) == 1;
        if (lava && !lava_was) { lava_out = lava_left = 0; grounded = lava_from = 0; }
        lava_was = lava;
        if (fight_max > 100) fight_max = 100;
        int n = 0;
        if (il2_is(t, "String")) { const uint16_t *c = (const uint16_t *)((char *)t + 2 * sizeof(void *) + 4); for (; n < UNBOX(t, int32_t) && n < (int)sizeof teams_text - 1; n++) teams_text[n] = (char)c[n]; }
        teams_text[n] = 0;
        v = room_prop("dgxGas");
        if (il2_is(v, "Boolean") && UNBOX(v, unsigned char)) add_gas(200);
    }
    if (fight_max <= 0) { hp = me_out = 0; return; }
    if (royale_on() && me_out) return;
    if (!hp) { hp = fight_max; next_hurt = now_s() + 5; tell("Blade fight! Health %d", hp); }
    if (now_s() < next_strike || dead_or_grabbed()) return;
    for (int h = 0; h < 2; h++) {
        V3 b;
        if (blade_force(h) < 150 || !blade_at(h, &b)) continue;
        for (int i = 0; i < people_n; i++) {
            Person *p = &people[i];
            if (p->mine || !p->seen || !p->plays || !foes(my_actor, p->actor)) continue;
            if (vdist(b, vup(p->head, clampf(b.y - p->head.y, -1.6f, .2f))) >= 1) continue;
            next_strike = now_s() + .7;
            net_extras_to("pvp", p->actor);
            return;
        }
    }
}

static void royale_out(int actor)                            // host
{
    int in = 0;
    for (int i = 0; i < alive_n; i++) in |= alive[i] == actor;
    if (running != G_ROYALE || !in) return;
    out_of(actor);
    if (alive_n > 1) all("%s is out! %d left", person_name(actor), alive_n); else last_one();
}
/// I am outside the circle: one health less.
void games_ring_hurt(void)
{
    if (me_out || fight_max <= 0 || hp <= 0) return;
    buzz(0, 1, .2f);
    buzz(1, 1, .2f);
    if (--hp > 0) { tell("Outside the circle! Health %d", hp); return; }
    hp = fight_max;
    me_out = 1;
    tell("The circle got you. You are out!");
    if (am_host) royale_out(my_actor); else net_msg(1, 0, "royalout", "");
    void *l = il2_ref(game_player(), f_reset);
    if (il2_alive(l)) il2_call(m_reset, l, 0);
}

// ---- the games of 1.33: party.c and paint.c say what happened ----

void games_all(const char *s) { all("%s", s); }
int games_sport_point(int side, const char *what)
{
    int g = running, goal = g == G_VOLLEY ? 11 : 5;
    if (!am_host || !sports(g)) return 0;
    caps[side]++;
    arena_score(caps[0], caps[1]);
    if (caps[side] < goal) { all("%s %s!  Red %d - Blue %d", what, side ? "Blue" : "Red", caps[0], caps[1]); return 1; }
    if (team.n > 1) reward(side);
    games_stop(side ? "Blue wins" : "Red wins");
    return 0;
}
void games_sport_won(int actor, int points)
{
    char s[100];
    if (running != G_BOWLING) return;
    snprintf(s, sizeof s, "%s wins with %d points", person_name(actor), points);
    if (team.n > 1) reward_one(actor);
    games_stop(s);
}
void games_park_won(int actor, int course, float seconds)
{
    char s[100];
    (void)course;
    if (running != G_PARK) return;
    snprintf(s, sizeof s, "%s wins the parkour race in %.2f s", person_name(actor), seconds);
    if (team.n > 1) reward_one(actor);
    games_stop(s);
}
void games_gun_point(int by, int hit, int level, int goal)
{
    char s[120], a[40];
    if (running != G_GUNS) return;
    snprintf(a, sizeof a, "%s", person_name(by));
    add(by, 1);
    if (level < goal) { snprintf(s, sizeof s, "%s hit %s: %d of %d", a, person_name(hit), level, goal); all("%s", s); return; }
    reward_one(by);
    snprintf(s, sizeof s, "%s wins the gun game", a);
    games_stop(s);
}
void games_prop_found(int hit, int by)
{
    char a[40];
    if (running != G_PROPS) return;
    snprintf(a, sizeof a, "%s", person_name(by));
    all("%s found %s! %d still hide", a, person_name(hit), paint_props());
    add(by, 1);
    if (paint_props()) return;
    for (int i = 0; i < team.n; i++) if (!team.side[i]) reward_one(team.actor[i]);      // those who sought from the beginning
    games_stop("Everyone was found. The seekers win");
}

void fight_message(int from, void **d, int n)
{
    int k = person_of(from);
    if (k < 0) return;
    if (il2_text_is(d[0], "pvpdown")) {
        if (n < 2 || !il2_is(d[1], "Int32")) return;
        int by = UNBOX(d[1], int32_t);
        if (running == G_FIGHT || running == G_TEAMS) add(by, 1);
        if (running == G_ROYALE) royale_out(from);
        if (by == my_actor) tell("You got %s!", person_name(from));
    } else if (il2_text_is(d[0], "blades")) { if (net_allowed(from, NET_GAME, 2)) { for (int i = 0; i < 6; i++) repair_blades(); fair_helped(); } }
    else if (il2_text_is(d[0], "gas")) { if (net_allowed(from, NET_GAS, 2)) { add_gas(200); fair_helped(); } }
    else if (il2_text_is(d[0], "pvp")) {
        V3 me;
        if (fight_max <= 0 || hp <= 0 || me_out || now_s() < next_hurt || dead_or_grabbed() || !people[k].plays || !foes(from, my_actor) || !my_head(&me, 0) || !people[k].seen || vdist(me, people[k].head) > 8) return;
        next_hurt = now_s() + 1;
        buzz(0, 1, .2f);
        buzz(1, 1, .2f);
        if (--hp > 0) { tell("Hit by %s! Health %d", person_name(from), hp); return; }
        hp = fight_max;
        next_hurt = now_s() + 10;
        if (royale_on()) { me_out = 1; tell("%s got you. You are out!", person_name(from)); } else tell("%s got you", person_name(from));
        net_extras("pvpdown", from);
        if (running == G_FIGHT || running == G_TEAMS) add(from, 1);
        if (running == G_ROYALE) royale_out(my_actor);
        int was_in = inside();
        void *l = il2_ref(game_player(), f_reset);
        if (il2_alive(l)) il2_call(m_reset, l, 0);
        if (was_in && arena_kind()) arena_send_to(arena_spot(rand() % 2, rand() % 10));      // back into the arena, at a start place
    }
}

void games_tick(float dt)
{
    if (now_s() > next_slow) { next_slow = now_s() + .5; slow(); }
    shigan_tick(dt);
    if (in_room) fight_tick(); else { hp = 0; lava = kill_goal = 0; }
    if (fights(running) && am_host && !dungeon_tick_host(dt)) games_stop(running == G_DUNGEON ? "The dungeon is over" : "The game is over");
    if (lava && !lava_out && inside()) {                     // the lava can't reach him in there: out on the map with him, and once a few seconds to get up
        arena_leave();
        if (!lava_left) { lava_left = 1; lava_from = now_s() + 8; }
        tell("The lava is on the map. Get in the air!");
    } else if (lava && !lava_out && now_s() < lava_from) grounded = 0;
    else if (lava && !lava_out) {                    // the floor is lava: a moment on the ground and I am out
        int down = dead_or_grabbed(), deep = 0;
        float y; V3 head; float yaw_;
        if (hud_lava_level(&y) && my_head(&head, &yaw_)) deep = head.y - 1.5f < y;      // it has risen to my feet
        if (down || deep || on_ground()) {
            if (!grounded) grounded = now_s();
            if (down || now_s() - grounded > 1.2) {
                lava_out = 1;
                tell("You touched the lava. You are out!");
                if (am_host) lava_gone(my_actor); else net_msg(1, 0, "lavaout", "");
            }
        } else grounded = 0;
    }
}

int games_message(int from, int host, void **d, int n)
{
    if (shigan_message(from, host, d, n)) return 1;
    if (il2_text_is(d[0], "jointeam")) { if (am_host && n > 1 && il2_is(d[1], "Int32") && UNBOX(d[1], int32_t) >= -1 && UNBOX(d[1], int32_t) <= 1 && net_allowed(from, NET_JOIN, 1)) join(from, UNBOX(d[1], int32_t)); return 1; }
    if (il2_text_is(d[0], "joined")) {
        if (!host || n < 2 || !il2_is(d[1], "String") || !net_allowed(from, NET_JOIN, .5)) return 1;
        char s[92];
        text_plain(d[1], s, sizeof s);
        if (menu_open()) note("%s", s); else tell("%s", s);
        return 1;
    }
    if (il2_text_is(d[0], "gamekill")) { if (am_host && net_few(from, NET_KILLS, 6, 1.8)) race_kill(from); return 1; }
    if (il2_text_is(d[0], "royalout")) { if (am_host && net_allowed(from, NET_GAME, 2)) royale_out(from); return 1; }
    if (il2_text_is(d[0], "lavaout")) { if (am_host && net_allowed(from, NET_GAME, 2)) lava_gone(from); return 1; }
    if (!il2_text_is(d[0], "gamewon")) return 0;
    if (host && net_allowed(from, NET_GAMEWON, 30)) i_won();
    return 1;
}
