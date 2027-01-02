// Photon event 164, the same messages as in the PC mod (Link.cs). A game without the mod ignores them.
// What comes in can show things, and play the bosses, games and races with you. Your save only changes if you let someone be your admin.
#include "elo.h"
#include "creeps.h"
#include "menu.h"
#include "net.h"
#include "titans.h"
#include "extra.h"
#include "flares.h"
#include "frost.h"
#include "hooks.h"
#include "admin.h"
#include "arena.h"
#include "games.h"
#include "players.h"
#include "pets.h"
#include "races.h"
#include "progress.h"
#include "spears.h"
#include "weapons.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define EVENT 164
static void *k_client, *k_object, *k_v3, *k_float, *k_int, *k_bool, *f_fast, *f_targets, *k_opts, *k_send, *f_reliable, *m_raise, *m_in_room, *m_opts, *f_code, *m_sender, *m_data;
static int ready;

void net_init(void)
{
    void *net = il2_class("Photon.Pun", "PhotonNetwork"), *ev = il2_class("ExitGames.Client.Photon", "EventData");
    k_client = il2_class("Photon.Realtime", "LoadBalancingClient");
    k_opts = il2_class("Photon.Realtime", "RaiseEventOptions");
    k_send = il2_class("ExitGames.Client.Photon", "SendOptions");
    k_object = il2_class("System", "Object");
    k_float = il2_class("System", "Single");
    k_int = il2_class("System", "Int32");
    k_bool = il2_class("System", "Boolean");
    f_fast = il2_field(k_send, "SendUnreliable");
    f_targets = il2_field(k_opts, "TargetActors");
    k_v3 = il2_class("UnityEngine", "Vector3");
    f_reliable = il2_field(k_send, "SendReliable");
    m_opts = il2_method(k_opts, ".ctor", 0, 0);
    m_raise = il2_method(net, "RaiseEvent", 4, "Byte");
    m_in_room = il2_method(net, "get_InRoom", 0, 0);
    f_code = il2_field(ev, "Code");
    m_sender = il2_method(ev, "get_Sender", 0, 0);
    m_data = il2_method(ev, "get_CustomData", 0, 0);
    ready = k_object && k_v3 && k_float && k_int && k_bool && f_fast && k_opts && m_opts && f_reliable && m_raise && m_in_room;
    if (!ready) say("other players won't see your boomerang and spears");
}

void *net_v3(V3 v) { return il2_box(k_v3, &v); }
void *net_float(float v) { return il2_box(k_float, &v); }
void *net_int(int v) { return il2_box(k_int, &v); }
void *net_bool(int v) { unsigned char b = v != 0; return il2_box(k_bool, &b); }
void *net_ints(const int *v, int n) { void *a = il2_array(k_int, n); if (a) memcpy(il2_items(a), v, n * sizeof(int)); return a; }

void *net_floats(const float *v, int n) { void *a = il2_array(k_float, n); if (a) memcpy(il2_items(a), v, n * sizeof(float)); return a; }

// The engine hands a method's byte over with its sign, so our 164 arrived as -92. The game's check (less than 200) then
// threw away everything that this mod ever sent from a Quest. So on the way in, the number is made a byte again.
typedef struct { uint32_t a, b; } SendHow;
static unsigned char (*old_raise)(uint32_t, void *, void *, SendHow, void *);
static unsigned char on_raise(uint32_t code, void *what, void *opts, SendHow how, void *m) { return old_raise(code & 255, what, opts, how, m); }
static int sends;

static void raise_event(unsigned char code, void **what, int n, int sure, int to)
{
    static int awake;
    void *in = ready ? il2_call(m_in_room, 0, 0) : 0;
    if (!in || !UNBOX(in, unsigned char)) return;
    if (!awake++) il2_wake(k_send);
    void *arr = il2_array(k_object, n), *opts = il2_new(k_opts);           // new options: to everyone else
    if (!arr || !opts) return;
    il2_call(m_opts, opts, 0);
    if (to) {
        void *one = net_ints(&to, 1);
        if (!one || !f_targets) return;
        il2_set(opts, f_targets, one);
    }
    for (int i = 0; i < n; i++) il2_items(arr)[i] = what[i];
    uint64_t how[4] = { 0 };
    il2_sget(sure ? f_reliable : f_fast, how);
    void *a[] = { &code, arr, opts, how };
    void *went = il2_call(m_raise, 0, a);
    static int told[2];
    int ok = went && UNBOX(went, unsigned char);
    if (!told[ok]++) say(ok ? "sending to the others works" : "a message to the others was not sent (code %d, hooked %d)", code, sends);
}

/// Between players with DoggoLeveling. sure 0: sent often, so one that gets lost doesn't matter. to 0: everyone else.
void net_send(void **what, int n, int sure, int to) { raise_event(EVENT, what, n, sure, to); }
void net_msg(int sure, int to, const char *what, const char *format, ...)
{
    void *d[12] = { il2_str(what) };
    int n = 1;
    va_list a;
    va_start(a, format);
    for (const char *f = format; *f && n < 12; f++, n++) {
        if (*f == 'i') d[n] = net_int(va_arg(a, int));
        else if (*f == 'f') d[n] = net_float((float)va_arg(a, double));
        else if (*f == 'v') d[n] = net_v3(va_arg(a, V3));
        else if (*f == 'b') d[n] = net_bool(va_arg(a, int));
        else if (*f == 's') d[n] = il2_str(va_arg(a, const char *));
        else if (*f == 'I') { const int *v = va_arg(a, const int *); d[n] = net_ints(v, va_arg(a, int)); }
        else if (*f == 'F') { const float *v = va_arg(a, const float *); d[n] = net_floats(v, va_arg(a, int)); }
    }
    va_end(a);
    raise_event(EVENT, d, n, sure, to);
}
void net_extras(const char *what, int to) { void *d[] = { il2_str(what), net_int(to) }; raise_event(163, d, 2, 1, 0); }
void net_extras_to(const char *what, int to) { void *d[] = { il2_str(what) }; raise_event(163, d, 1, 1, to); }

/// The host's line of text, also for players with Doggo Extras.
void net_say(const char *s)
{
    char b[220];
    snprintf(b, sizeof b, "%s  ", s);                        // two spaces: the mod says it, not the host himself
    void *d[] = { il2_str("say"), il2_str(b) };
    raise_event(163, d, 2, 1, 0);
}

void net_throw(V3 from, V3 dir, float far) { void *d[] = { net_v3(from), net_v3(dir), net_float(far) }; net_send(d, 3, 1, 0); }

// ---- what comes in ----

/// Not more often than this from one player.
int net_allowed(int actor, int what, double wait)
{
    static struct { int actor; double next[NET_KINDS]; } seen[24];
    static int at;
    int i = 0;
    while (i < 24 && seen[i].actor != actor) i++;
    if (i == 24) { i = at = (at + 1) % 24; memset(&seen[i], 0, sizeof seen[i]); seen[i].actor = actor; }
    if (now_s() < seen[i].next[what]) return 0;
    seen[i].next[what] = now_s() + wait;
    return 1;
}

int net_few(int actor, int what, int many, double wait) { for (int i = 0; i < many; i++) if (net_allowed(actor, what + i, wait)) return 1; return 0; }

static void say_text(void *str)
{
    char s[84];
    int n = 0;
    const uint16_t *c = (const uint16_t *)((char *)str + 2 * sizeof(void *) + 4);
    for (int i = 0; i < UNBOX(str, int32_t) && n < 80; i++) if (c[i] >= 32 && c[i] < 127 && c[i] != '<' && c[i] != '>') s[n++] = (char)c[i];
    s[n] = 0;
    int all = UNBOX(str, int32_t), typed = all < 2 || c[all - 1] != ' ' || c[all - 2] != ' ';      // what the host writes himself always shows
    if (n && typed && !menu_open()) notice_add(s); else if (n) tell("%s", s);
}

void net_show(void *text) { say_text(text); }

// Whoever talks to us in our own words has the mod, also when his version did not get here.
static int spoke[32], spoke_n;
int net_spoke(int actor) { for (int i = 0; i < 32; i++) if (spoke[i] == actor && actor) return 1; return 0; }
static void hears(int actor) { if (!net_spoke(actor)) spoke[spoke_n++ % 32] = actor; }
void net_hi(void)
{
    static double next;
    if (!in_room) { memset(spoke, 0, sizeof spoke); next = 0; return; }
    for (int i = 0; i < 32; i++) if (spoke[i] && person_of(spoke[i]) < 0) spoke[i] = 0;      // he has left
    if (now_s() < next) return;
    next = now_s() + 6;
    net_msg(1, 0, "hi", "sii", MOD_VERSION, chat_sent(), chat_tail());
}

static void (*old_event)(void *, void *, void *);
static void on_event(void *self, void *ev, void *m)
{
    unsigned char code = 0;
    void *sender = 0, *data = 0;
    il2_get(ev, f_code, &code);
    if (code == EVENT || code == 163 || code == 202) { sender = il2_call(m_sender, ev, 0); data = il2_call(m_data, ev, 0); }   // before the game reuses it
    int from = sender ? UNBOX(sender, int32_t) : 0;
    old_event(self, ev, m);
    if (code == 202) { if (data && from) flares_came(from, data); return; }        // Photon has just made something that another player asked for
    if (code == 254 || code == 255) { players_soon(); return; }                   // somebody came or went: who is here, and who is the host now
    if (!data || !from || !il2_is(data, "Object[]")) return;
    int n = il2_count(data);
    void **d = il2_items(data);
    if (code == EVENT && n > 0) hears(from);
    if (person_of(from) < 0) players_now();                  // his first words can be here before I have looked who is in the room
#define IS_V3(i) (n > (i) && il2_is(d[i], "Vector3"))
    if (code == EVENT && IS_V3(0) && IS_V3(1)) { if (net_allowed(from, NET_THROW, 1)) boom_seen(from, UNBOX(d[0], V3), UNBOX(d[1], V3), n > 2 && il2_is(d[2], "Single") ? UNBOX(d[2], float) : 45); return; }
    if (n < 1 || !il2_is(d[0], "String")) return;
    if (il2_text_is(d[0], "hi")) { if (n > 3 && il2_is(d[2], "Int32") && il2_is(d[3], "Int32")) chat_hi(from, UNBOX(d[2], int32_t), UNBOX(d[3], int32_t)); return; }
    if (il2_text_is(d[0], "chatmiss")) { if (n > 1 && il2_is(d[1], "Int32")) chat_asked(from, UNBOX(d[1], int32_t)); return; }
    int k = person_of(from), host = k >= 0 && people[k].master;
    if (code == 163) {                                       // Doggo Extras: only the host's text
        if (host && n > 1 && il2_text_is(d[0], "say") && il2_is(d[1], "String") && net_allowed(from, NET_SAY, .3)) say_text(d[1]);
        else fight_message(from, d, n);
        return;
    }
    if (il2_text_is(d[0], "chat")) { if (n > 1 && il2_is(d[1], "String")) chat_heard(from, d[1], n > 2 && il2_is(d[2], "Int32") ? UNBOX(d[2], int32_t) : 0); return; }
    if (elo_message(from, host, d, n) || pets_message(from, d, n) || frost_message(from, host, d, n) || arena_message(from, host, d, n) || games_message(from, host, d, n) || races_message(from, host, d, n) || admin_message(from, host, d, n) || titans_message(from, d, n) || extra_message(from, d, n) || creeps_message(from, d, n) || !IS_V3(1)) return;
    V3 at = UNBOX(d[1], V3);
#define HAND(i) (n > (i) && il2_is(d[i], "Int32") ? UNBOX(d[i], int32_t) : 1)
    if (il2_text_is(d[0], "spear") && IS_V3(2)) { if (net_allowed(from, NET_SPEAR, .12)) spear_seen(from, at, UNBOX(d[2], V3), HAND(3) != 0); }
    else if (il2_text_is(d[0], "spearstuck")) spear_seen_stuck(from, at, HAND(2) != 0, n > 2, n > 3 && il2_is(d[3], "Boolean") && UNBOX(d[3], unsigned char));
    else if (il2_text_is(d[0], "spearhit") && n > 2 && il2_is(d[2], "Single")) { float r = UNBOX(d[2], float); spear_seen_hit(from, at, r > 0 && net_allowed(from, NET_BLAST, .12) ? r : 0, HAND(3) < 0 ? -1 : HAND(3) != 0); }
}

int net_start(void)
{
    sends = hook(il2_class("Photon.Pun", "PhotonNetwork"), "RaiseEvent", 4, on_raise, &old_raise);
    return sends + (f_code && m_sender && m_data ? hook(k_client, "OnEvent", 1, on_event, &old_event) : 0);
}
