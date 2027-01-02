#include "players.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "progress.h"
#include "vec.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Person people[24];
static void *m_roomname;
int people_n, my_actor = 1, am_host, in_room;
static void *t_assign, *f_tag, *f_head, *m_view, *m_owner, *m_mine, *m_number, *m_props, *m_item, *m_in, *m_master, *m_local, *m_list, *m_ismaster, *m_nick;
static void *k_bool, *m_room, *m_roomprops, *m_roomset, *k_hash, *m_hash, *m_put, *m_setprops, *k_int, *f_eye, *m_euler;
static double next;

void players_init(void)
{
    void *net = il2_class("Photon.Pun", "PhotonNetwork"), *view = il2_class("Photon.Pun", "PhotonView"), *pl = il2_class("Photon.Realtime", "Player");
    void *as = il2_class("", "NetworkAssign");
    t_assign = il2_held(il2_hold(il2_type(as)));
    f_tag = il2_field(as, "nameTag");
    f_head = il2_field(as, "headPrefab");
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0);
    m_owner = il2_method(view, "get_Owner", 0, 0);
    m_mine = il2_method(view, "get_IsMine", 0, 0);
    m_number = il2_method(pl, "get_ActorNumber", 0, 0);
    m_props = il2_method(pl, "get_CustomProperties", 0, 0);
    m_ismaster = il2_method(pl, "get_IsMasterClient", 0, 0);
    m_nick = il2_method(pl, "get_NickName", 0, 0);
    m_setprops = il2_method(pl, "SetCustomProperties", 3, 0);
    m_in = il2_method(net, "get_InRoom", 0, 0);
    m_master = il2_method(net, "get_IsMasterClient", 0, 0);
    m_local = il2_method(net, "get_LocalPlayer", 0, 0);
    m_list = il2_method(net, "get_PlayerList", 0, 0);
    k_hash = il2_class("ExitGames.Client.Photon", "Hashtable");
    m_hash = il2_method(k_hash, ".ctor", 0, 0);
    m_put = il2_method(k_hash, "set_Item", 2, "Object");
    m_item = il2_method(k_hash, "get_Item", 1, "Object");
    k_int = il2_class("System", "Int32");
    k_bool = il2_class("System", "Boolean");
    m_room = il2_method(net, "get_CurrentRoom", 0, 0);
    m_roomprops = il2_method(il2_class("Photon.Realtime", "RoomInfo"), "get_CustomProperties", 0, 0);
    m_roomset = il2_method(il2_class("Photon.Realtime", "Room"), "SetCustomProperties", 3, 0);
    m_roomname = il2_method(il2_class("Photon.Realtime", "RoomInfo"), "get_Name", 0, 0);
    f_eye = il2_field(il2_class("", "PlayerManager"), "centerEyeAnchor");
    m_euler = il2_method(il2_class("UnityEngine", "Transform"), "get_eulerAngles", 0, 0);
}

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
int room_max(void) { static void *m; if (!m) m = il2_method(il2_class("Photon.Realtime", "Room"), "get_MaxPlayers", 0, 0); void *r = in_room ? il2_call(m_room, 0, 0) : 0, *n = r && m ? il2_call(m, r, 0) : 0; return n ? UNBOX(n, unsigned char) : 0; }
int person_of(int actor) { for (int i = 0; i < people_n; i++) if (people[i].actor == actor) return i; return -1; }

int my_head(V3 *at, float *yaw)
{
    void *tr = go_transform(il2_ref(game_player(), f_eye));
    if (!tr) return 0;
    *at = game_pos(tr);
    void *e = yaw ? il2_call(m_euler, tr, 0) : 0;
    if (yaw) *yaw = e ? UNBOX(e, V3).y : yaw_of(game_forward(tr));
    return 1;
}

int my_eyes(V3 *at, Q4 *turn)
{
    void *tr = go_transform(il2_ref(game_player(), f_eye)), *e = tr ? il2_call(m_euler, tr, 0) : 0;
    if (!e) return 0;
    V3 a = UNBOX(e, V3);
    *at = game_pos(tr);
    *turn = qturn(a.x, a.y, a.z);
    return 1;
}

static void text_of(void *s, char *out, int size)
{
    int n = 0;
    if (il2_is(s, "String")) {
        const uint16_t *c = (const uint16_t *)((char *)s + 2 * sizeof(void *) + 4);
        for (int i = 0; i < UNBOX(s, int32_t) && n < size - 1; i++) if (c[i] >= 32 && c[i] < 127 && c[i] != '<' && c[i] != '>') out[n++] = (char)c[i];
    }
    out[n] = 0;
}

static void *prop(void *props, const char *key);
void *props_get(void *props, const char *key) { return prop(props, key); }
static void *prop(void *props, const char *key) { void *a[] = { il2_str(key) }; return props ? il2_call(m_item, props, a) : 0; }

static void look(void)
{
    for (int i = 0; i < people_n; i++) { il2_drop(people[i].h_assign); il2_drop(people[i].h_player); il2_drop(people[i].h_tag); il2_drop(people[i].h_head); }
    people_n = 0;
    in_room = yes(il2_call(m_in, 0, 0));
    am_host = in_room && yes(il2_call(m_master, 0, 0));
    my_actor = 1;
    if (!in_room) return;
    void *me = il2_call(m_local, 0, 0), *n = me ? il2_call(m_number, me, 0) : 0;
    if (n) my_actor = UNBOX(n, int32_t);
    void *list = il2_call(m_list, 0, 0);
    for (int i = 0; i < il2_count(list) && people_n < 24; i++) {
        void *p = il2_items(list)[i], *number = p ? il2_call(m_number, p, 0) : 0;
        if (!number) continue;
        Person *q = &people[people_n++];
        memset(q, 0, sizeof *q);
        q->h_player = il2_hold(p);
        q->actor = UNBOX(number, int32_t);
        q->mine = q->actor == my_actor;
        q->master = yes(il2_call(m_ismaster, p, 0));
        void *props = il2_call(m_props, p, 0), *v;
        q->has_mod = q->mine || net_spoke(q->actor) || prop(props, "dgLeveling") != 0;
        q->pick = il2_is(v = prop(props, "dgTeam"), "Int32") && UNBOX(v, int32_t) >= 0 && UNBOX(v, int32_t) < 2 ? UNBOX(v, int32_t) : -1;
        text_of(prop(props, "dgPet"), q->pet, sizeof q->pet);
        q->pet_at = il2_is(v = prop(props, "dgPetAt"), "Int32") ? (int)clampf((float)UNBOX(v, int32_t), 0, 359) : 30;
        q->pet_size = il2_is(v = prop(props, "dgPetSize"), "Int32") ? (int)clampf((float)UNBOX(v, int32_t), 50, 200) : 100;
        if (il2_is(v = prop(props, "dgHandle"), "Int32")) q->handle = UNBOX(v, int32_t);
        q->elo = il2_is(v = prop(props, "dgElo"), "Int32") ? UNBOX(v, int32_t) : 0;
        q->elo_cheats = il2_is(v = prop(props, "dgEloC"), "Boolean") && UNBOX(v, unsigned char);
        if (il2_is(v = prop(props, "dgGrip"), "Int32")) q->grip = UNBOX(v, int32_t);
        if (il2_is(v = prop(props, "dgBlade"), "Int32")) q->blade = UNBOX(v, int32_t);
        if (il2_is(v = prop(props, "dgCape"), "Int32")) q->cape = UNBOX(v, int32_t);
        if (il2_is(v = prop(props, "dgCloak"), "Int32")) q->cloak = UNBOX(v, int32_t);
        if (il2_is(v = prop(props, "dgAvatar"), "Int32")) q->avatar = UNBOX(v, int32_t);
        if (il2_is(v = prop(props, "dgAvX"), "Int32")) q->extras = UNBOX(v, int32_t);
        q->plays = q->mine || (il2_is(v = prop(props, "dgxPlay"), "Boolean") && UNBOX(v, unsigned char));
        q->left = il2_is(v = prop(props, "dgLeft"), "Boolean") && UNBOX(v, unsigned char);
        q->arm = il2_is(v = prop(props, "dgArm"), "Int32") && UNBOX(v, int32_t) > 0 && UNBOX(v, int32_t) < 18 ? UNBOX(v, int32_t) : 0;
        q->spears = il2_is(v = prop(props, "dgSpear"), "Int32") && UNBOX(v, int32_t) == 1;
        q->spear_n = il2_is(v = prop(props, "dgSpearN"), "Int32") ? UNBOX(v, int32_t) : -1;       // left + right * 4, and from 1.99.1 on 16, 32: one under that handle, 64, 128: one of that hand flies, 256: told so. -1: a version without that
        q->gun = il2_is(v = prop(props, "dgGun"), "Int32") && UNBOX(v, int32_t) > 0 && UNBOX(v, int32_t) < 5 ? UNBOX(v, int32_t) : 0;
        q->look = il2_is(v = prop(props, "dgLook"), "Int32") ? UNBOX(v, int32_t) & 0x1fffff : 0;
        q->hands = il2_is(v = prop(props, "dgHands"), "Int32") ? UNBOX(v, int32_t) : -1;
        q->prop = il2_is(v = prop(props, "dgProp"), "Int32") ? UNBOX(v, int32_t) : 1;
        char clan[40];
        text_of(prop(props, "dgClan"), clan, sizeof clan);
        text_of(prop(props, "dgFind"), q->find, sizeof q->find);      // his clan, if he lets himself be found: see pals.inc
        if (sscanf(clan, "%5[A-Z]:%d:%d", q->clan, &q->clan_week, &q->clan_kills) != 3 || q->clan_kills < 0 || q->clan_kills > 20000) q->clan[0] = 0;
        text_of(prop(props, "dgCode"), q->code, sizeof q->code);      // the friend code, if friends and clans are on there
        char ver[16];
        int big = 0, small = 0;
        text_of(prop(props, "dgLeveling"), ver, sizeof ver);
        if (q->mine) strcpy(ver, MOD_VERSION);
        snprintf(q->ver, sizeof q->ver, "%.11s", ver);
        text_of(prop(props, "dgOn"), q->on, sizeof q->on);
        if (strcmp(q->on, "PC") && strcmp(q->on, "Quest")) q->on[0] = 0;
        if (sscanf(ver, "%d.%d", &big, &small) == 2) q->version = big * 100 + small;
    }
    void *arr = all_of(t_assign, 2);                         // somebody new is announced
    for (int i = 0; i < il2_count(arr); i++) {
        void *as = il2_items(arr)[i], *view = il2_alive(as) ? il2_call(m_view, as, 0) : 0, *owner = il2_alive(view) ? il2_call(m_owner, view, 0) : 0;
        void *number = owner ? il2_call(m_number, owner, 0) : 0;
        int k = number ? person_of(UNBOX(number, int32_t)) : -1;
        if (k < 0 || people[k].h_assign) continue;
        people[k].h_assign = il2_hold(as);
        people[k].h_tag = il2_hold(il2_ref(as, f_tag));
        people[k].h_head = f_head ? il2_hold(il2_ref(as, f_head)) : 0;
    }
}

// ---- perks and boomerang: only when everyone in the server has this mod. The thunder spears work always; their kills never count for the leaderboard ----

static int locked;
static char locked_by[40];
int mods_locked(void) { return locked; }
const char *mods_lock_text(void) { static char s[150]; snprintf(s, sizeof s, "%s doesn't have DoggoLeveling, so perks and the boomerang are locked", locked_by); return s; }
void mods_say_locked(void) { static double again; if (now_s() < again) return; again = now_s() + 3; tell("%s", mods_lock_text()); }
static void lock_look(void)
{
    static double since;
    static int told;
    int who = -1;
    for (int i = 0; i < people_n && in_room; i++) if (!people[i].has_mod) { who = i; break; }
    if (who >= 0 && !locked) since = now_s();
    locked = who >= 0;
    if (locked) snprintf(locked_by, sizeof locked_by, "%s", person_name(people[who].actor));
    if (locked && !told && now_s() - since > 8) {            // whoever has the mod needs a moment to say so
        told = 1;
        if (pr_get("own_boomerang") == 1 || (pr_fight_wanted() && pr_fight_levels() > 0)) tell("%s", mods_lock_text());
    } else if (!locked && told) { told = 0; if (in_room) tell("Everyone here has DoggoLeveling: perks and the boomerang work again"); }
}

void players_soon(void) { next = 0; }
void players_now(void) { static double wait; if (now_s() < wait) return; wait = now_s() + .2; look(); }

void players_tick(void)
{
    net_hi();
    if (now_s() > next) { next = now_s() + .5; look(); lock_look(); if (in_room) { publish_text("dgOn", "Quest"); publish_text("dgLeveling", MOD_VERSION); publish_bool("dgxPlay", 1); } }
    for (int i = 0; i < people_n; i++) {
        Person *p = &people[i];
        void *tag;
        if (p->mine) p->seen = my_head(&p->head, 0);
        else if (il2_alive(tag = il2_held(p->h_tag))) { p->head = vup(game_pos(go_transform(tag)), -.3f); p->seen = 1; }
        else p->seen = 0;
    }
}

const char *person_name(int actor)
{
    static char out[2][40];
    static int at;
    int i = person_of(actor);
    char *o = out[at ^= 1];
    void *p = i >= 0 ? il2_held(people[i].h_player) : 0;
    text_of(p ? il2_call(m_nick, p, 0) : 0, o, 40);
    if (!*o) strcpy(o, "?");
    return o;
}

// ---- telling the others ----

// What I tell about myself goes out together, once in a frame: a message for each of the twenty things was twenty for everybody whenever somebody came in.
static uint32_t telling;
static struct { char key[16], what[44]; double until; } way[24];

/// 1 = this has been sent, and the server has not answered yet.
static int on_its_way(const char *key, const char *what)
{
    int k = 0;
    for (int i = 0; i < 24; i++) {
        if (!strcmp(way[i].key, key)) { k = i; if (!strcmp(way[i].what, what) && now_s() < way[i].until) return 1; break; }
        if (now_s() > way[i].until && now_s() <= way[k].until) k = i;
    }
    snprintf(way[k].key, sizeof way[k].key, "%s", key);
    snprintf(way[k].what, sizeof way[k].what, "%s", what);
    way[k].until = now_s() + 2;
    return 0;
}

static void publish(const char *key, const char *what, void *value)
{
    if (!in_room || on_its_way(key, what)) return;
    void *h = il2_held(telling);
    if (!h) {
        if (!(h = il2_new(k_hash))) return;
        il2_call(m_hash, h, 0);
        telling = il2_hold(h);
    }
    void *a[] = { il2_str(key), value };
    il2_call(m_put, h, a);
}

/// At the end of every frame.
void players_tell(void)
{
    void *h = il2_held(telling), *me = h && in_room ? il2_call(m_local, 0, 0) : 0, *b[] = { h, 0, 0 };
    if (!h) return;
    if (me) il2_call(m_setprops, me, b);
    il2_drop(telling);
    telling = 0;
}

void publish_int(const char *key, int v)
{
    char s[16];
    void *me = in_room ? il2_call(m_local, 0, 0) : 0, *old = me ? prop(il2_call(m_props, me, 0), key) : 0;
    snprintf(s, sizeof s, "%d", v);
    if (me && (!il2_is(old, "Int32") || UNBOX(old, int32_t) != v)) publish(key, s, il2_box(k_int, &v));
}

void publish_text(const char *key, const char *v)
{
    void *me = in_room ? il2_call(m_local, 0, 0) : 0, *old = me ? prop(il2_call(m_props, me, 0), key) : 0;
    if (me && !(il2_is(old, "String") && il2_text_is(old, v))) publish(key, v, il2_str(v));
}

void publish_bool(const char *key, int v)
{
    void *me = in_room ? il2_call(m_local, 0, 0) : 0, *old = me ? prop(il2_call(m_props, me, 0), key) : 0;
    unsigned char b = v != 0;
    if (me && (!il2_is(old, "Boolean") || UNBOX(old, unsigned char) != b)) publish(key, b ? "yes" : "no", il2_box(k_bool, &b));
}

// ---- the room ----

void *room_prop(const char *key)
{
    void *r = in_room ? il2_call(m_room, 0, 0) : 0;
    return r ? prop(il2_call(m_roomprops, r, 0), key) : 0;
}

void text_plain(void *str, char *out, int size) { text_of(str, out, size); }
void room_text(const char *key, char *out, int size) { text_of(room_prop(key), out, size); }
int room_flag(const char *key) { void *v = room_prop(key); return il2_is(v, "Boolean") && UNBOX(v, unsigned char); }

void room_put(const char *key, void *value, const char *key2, void *value2)
{
    void *r = am_host ? il2_call(m_room, 0, 0) : 0, *h = r ? il2_new(k_hash) : 0;
    if (!h) return;
    il2_call(m_hash, h, 0);
    void *a[] = { il2_str(key), value }, *b[] = { key2 ? il2_str(key2) : 0, value2 }, *c[] = { h, 0, 0 };
    il2_call(m_put, h, a);
    if (key2) il2_call(m_put, h, b);
    il2_call(m_roomset, r, c);
}

/// The open place and the running game, when the new host has no DoggoLeveling and can't end them. Everyone may change what the room remembers.
void room_clean(void)
{
    static const char *const key[] = { "dgGym", "dgArena", "dgGame", "dgNow", "dgSides", "dgxFight", "dgKills", "dgLava", "dgRank" };
    void *r = in_room ? il2_call(m_room, 0, 0) : 0, *h = r ? il2_new(k_hash) : 0, *c[] = { h, 0, 0 };
    if (!h) return;
    il2_call(m_hash, h, 0);
    for (int i = 0; i < 9; i++) { void *a[] = { il2_str(key[i]), 0 }; il2_call(m_put, h, a); }
    il2_call(m_roomset, r, c);
}

/// Their handles are on their avatar. The blade points along -z.
int person_head(int i, V3 *at, Q4 *turn)
{
    static void *m_rot;
    if (!m_rot) m_rot = il2_method(il2_class("UnityEngine", "Transform"), "get_rotation", 0, 0);
    if (i < 0 || i >= people_n || !people[i].h_head) return 0;
    void *h = il2_held(people[i].h_head), *tr = il2_alive(h) ? go_transform(h) : 0, *r = tr && m_rot ? il2_call(m_rot, tr, 0) : 0;
    if (!r) return 0;
    V3 p = game_pos(tr);
    if (vdist(p, people[i].head) > 1.5f) return 0;           // not the head that is shown: it is somewhere else
    *at = p;
    *turn = UNBOX(r, Q4);
    return 1;
}

static void *handle_of(int i, int right)                      // what shows the handle of this player
{
    static void *t_look, *f_handle[2];
    static uint32_t hold[24];
    static int who[24];
    static double next_look;
    if (!t_look) {
        void *k = il2_class("", "NetworkCosmetics");
        t_look = il2_held(il2_hold(il2_type(k)));
        f_handle[0] = il2_field(k, "leftHandle"); f_handle[1] = il2_field(k, "rightHandle");
    }
    if (now_s() > next_look) {
        next_look = now_s() + 1;
        for (int k = 0; k < 24; k++) { il2_drop(hold[k]); hold[k] = 0; who[k] = 0; }
        void *arr = all_of(t_look, 2);
        for (int k = 0, n = 0; k < il2_count(arr) && n < 24; k++) {
            void *c = il2_items(arr)[k], *view = il2_alive(c) ? il2_call(m_view, c, 0) : 0, *owner = il2_alive(view) ? il2_call(m_owner, view, 0) : 0, *num_ = owner ? il2_call(m_number, owner, 0) : 0;
            if (num_) { who[n] = UNBOX(num_, int32_t); hold[n++] = il2_hold(c); }
        }
    }
    for (int k = 0; k < 24; k++) {
        if (!hold[k] || who[k] != people[i].actor) continue;
        void *h = il2_ref(il2_held(hold[k]), f_handle[right]);
        return il2_alive(h) ? h : 0;
    }
    return 0;
}
int person_hand(int i, int right, V3 *at, Q4 *turn)
{
    static void *m_rot;
    if (!m_rot) m_rot = il2_method(il2_class("UnityEngine", "Transform"), "get_rotation", 0, 0);
    void *h = handle_of(i, right), *tr = h ? game_transform(h) : 0, *r = tr ? il2_call(m_rot, tr, 0) : 0;
    if (!r) return 0;
    Q4 blade = qmul(UNBOX(r, Q4), qturn(0, 180, 0));         // it points along -z. The handle's own place is far beside what you see of it
    *at = vadd(game_pos(tr), qrot(blade, (V3){ .129f, -.003f, -.341f }));
    *turn = qmul(blade, qturn(40, 0, 0));                    // as my own hand is: the game puts the handle in it 40 degrees up
    return 1;
}
/// What moves with it: the object his handle is in.
void *person_holds(int i, int right)
{
    static void *m_up;
    if (!m_up) m_up = il2_method(il2_class("UnityEngine", "Transform"), "get_parent", 0, 0);
    void *h = handle_of(i, right), *tr = h ? game_transform(h) : 0, *up = tr ? il2_call(m_up, tr, 0) : 0;
    return il2_alive(up) ? up : tr;
}
int room_kind(void)
{
    static void *m_seen, *m_off;
    static int looked;
    if (!looked++) { m_seen = il2_method(il2_class("Photon.Realtime", "Room"), "get_IsVisible", 0, 0); m_off = il2_method(il2_class("Photon.Pun", "PhotonNetwork"), "get_OfflineMode", 0, 0); }
    if (m_off && yes(il2_call(m_off, 0, 0))) return ROOM_ALONE;
    void *r = in_room ? il2_call(m_room, 0, 0) : 0;
    return r && m_seen && yes(il2_call(m_seen, r, 0)) ? ROOM_OPEN : ROOM_PRIVATE;      // if the game can't say it, nobody gets the name
}
void *room_name(void) { void *r = in_room ? il2_call(m_room, 0, 0) : 0; return r ? il2_call(m_roomname, r, 0) : 0; }
