// The bosses in single player. They think in terms of a server and its host, so while one is here this makes a server that exists only
// on your own headset (Photon's offline mode): nothing goes over the internet and nobody can join. It is gone 12 seconds after the last
// boss, when you change the map, and as soon as the game's own multiplayer page is open. The same as Solo.cs of the PC version.
#include <string.h>
#include "il2.h"
#include "game.h"
#include "world.h"
#include "lists.h"
#include "rebels.h"
#include "players.h"
#include "frost.h"
#include "beasts.h"
#include "kit.h"
#include "progress.h"
#include "solo.h"

static int on, wanted = -1;
static double since, empty;
static char map[40];
static void *net, *m_off, *m_isoff, *m_conn, *m_disc, *m_create, *k_opt, *m_opt, *m_max, *t_menu, *f_text, *m_connect;

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
static int go_active(void *part)
{
    static void *m_go, *m_act;
    if (!m_go) { m_go = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0); m_act = il2_method(il2_class("UnityEngine", "GameObject"), "get_activeInHierarchy", 0, 0); }
    void *go = m_go && m_act ? il2_call(m_go, part, 0) : 0;
    return go && yes(il2_call(m_act, go, 0));
}
static int get(void *m) { return m && yes(il2_call(m, 0, 0)); }
static void offline(int v) { unsigned char b = v != 0; void *a[] = { &b }; if (m_off) il2_call(m_off, 0, a); }
static void setup(void)
{
    if (net) return;
    net = il2_class("Photon.Pun", "PhotonNetwork");
    m_off = il2_method(net, "set_OfflineMode", 1, 0); m_isoff = il2_method(net, "get_OfflineMode", 0, 0); m_conn = il2_method(net, "get_IsConnected", 0, 0);
    m_disc = il2_method(net, "Disconnect", 0, 0); m_create = il2_method(net, "CreateRoom", 4, 0);
    k_opt = il2_class("Photon.Realtime", "RoomOptions"); m_opt = il2_method(k_opt, ".ctor", 0, 0); m_max = il2_field(k_opt, "MaxPlayers");
    void *k = il2_class("PhotonNetworkingAoQ", "NetworkMenu");
    t_menu = il2_type(k); f_text = il2_field(k, "serverText"); m_connect = il2_method(k, "ConnectMultiplayer", 0, 0);
}
int solo_on(void) { return on; }
int solo_can(void) { return on || (!in_room && game_player() && *map_name() && strncmp(map_name(), "Multi_", 6)); }
void solo_call(int which)
{
    setup();
    if (which == 1 || which == B_RUSK || which == 2 + B_RIPPER || which == 2 + B_JACK) { note("%s needs the map of a server. Host one, it can be a private one", boss_name(which)); return; }
    wanted = which; since = now_s();
    if (get(m_conn) && !get(m_isoff)) il2_call(m_disc, 0, 0);
    note("%s is coming", boss_name(which));
}
static void stop(void)
{
    wanted = -1;
    if (!on) return;
    if (frost_here()) frost_dismiss();
    on = 0;
    offline(0);
    players_soon();
}
/// The game's own page for multiplayer is open: that one needs the real server.
static int page_open(void **menu)
{
    void *arr = all_of(t_menu, 1);
    for (int i = 0; i < il2_count(arr); i++) {
        void *m = il2_items(arr)[i], *t = il2_alive(m) ? il2_ref(m, f_text) : 0;
        if (il2_alive(t) && go_active(t)) { *menu = m; return 1; }
    }
    return 0;
}
void solo_tick(void)
{
    double t = now_s();
    if (on) {
        static double look;
        void *menu = 0;
        if (strcmp(map_name(), map) || !get(m_isoff)) { stop(); return; }
        if (t > look) { look = t + .3; if (page_open(&menu)) { stop(); if (m_connect) il2_call(m_connect, menu, 0); return; } }
        if (frost_here() || kit_comes(-1) || wanted >= 0) empty = t;
        else if (t - empty > 12) { stop(); return; }
    }
    if (wanted < 0) return;
    if (!on) {
        if (!solo_can() || t - since > 10) { wanted = -1; note("Not now. Try again in a moment"); return; }
        if (get(m_conn)) return;                             // it is still leaving
        void *o = k_opt ? il2_new(k_opt) : 0;
        if (!o || !m_create || !m_max) { wanted = -1; note("Not now. Try again in a moment"); return; }
        il2_call(m_opt, o, 0);
        il2_set_bool(o, m_max, 1);              // a byte
        offline(1);
        void *a[] = { il2_str("single player"), o, 0, 0 };
        if (!yes(il2_call(m_create, 0, a))) { offline(0); wanted = -1; return; }
        on = 1; strncpy(map, map_name(), sizeof map - 1); since = empty = t;
        players_soon();
        return;
    }
    if (t - since < 1.2 || !am_host) return;
    int k = wanted; wanted = -1;
    frost_summon(k);
}
