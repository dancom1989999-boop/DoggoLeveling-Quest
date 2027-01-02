// The flare gun in a server, and what everyone holds. Every player sees the same flare:
//   - Two more colours. The game's gun has red, green, black, purple and white in a server. Brown calls the Beast Titan, like the game's own brown flare of single
//     player in 0.5.0h, gold the Attack Titan, blue the Jaw Titan, and pink the Colossal Titan. For players without the mod both are white ones: that is what the game knows.
//   - The colour of the smoke comes with the flare itself, so it is right for everyone at once, and also for who joins while it still burns.
//   - The copy of somebody else's flare does not fall on its own any more. The game lets it fall while it also pulls it to its real place, metres beside it.
//   - Which gun or blade somebody holds and the ring of his gun are only told once by the game, so who joined later saw them wrong until the end. Here they are put right.
// The same as Flares.cs of the PC mod.
#include "bosspak.h"
#include "flares.h"
#include "ape.h"
#include "beasts.h"
#include "eren.h"
#include "jaw.h"
#include "colossal.h"
#include "frost.h"
#include "kit.h"
#include "game.h"
#include "games.h"
#include "il2.h"
#include "lists.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "rebels.h"
#include "vec.h"
#include "world.h"
#include "arena.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { GREEN = 1, WHITE = 4, BROWN, GOLD, BLUE, PINK, LAST = 9, OUT = 8, OURS = 5 };
#define MARK "dgFlare"                                       // the first word in the data of a brown (1), golden (2), blue (3) or pink (4) flare
static const float rings[10][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 0 }, { .5f, 0, 1 }, { 1, 1, 1 }, { .36f, .19f, .07f }, { 1, .72f, .08f }, { .1f, .5f, 1 }, { 1, .25f, .62f }, { 1, .38f, .02f } };
static int ring_of(int v) { return (v & 7) + (v >> 8 & 7); }      // the colour in the number everyone gets: 0 to 7, and 256 more for each one after that
static const char *const called[] = { "", "brown", "golden", "blue", "pink", "orange" }, *const comer[] = { "", "Beast Titan", "Attack Titan", "Jaw Titan", "Colossal Titan", "one of the three giants" };
static void *t_gun, *k_go, *k_obj, *k_byte, *f_colours, *f_colour, *f_ring, *f_mesh, *m_objects, *m_view, *m_owner, *m_vid, *m_name, *m_setname, *m_active, *m_comp, *m_find, *m_goof, *m_item;
static void *m_tagged, *m_mine, *m_pvp, *m_red, *t_assign, *f_me, *f_options;
static void *t_view, *t_body, *t_renderer, *m_still, *m_getmat, *m_setmat, *f_hold[5];

void flares_init(void)
{
    void *gun = il2_class("", "NetworkFlareGun"), *ob = il2_class("UnityEngine", "Object"), *pv = il2_class("Photon.Pun", "PhotonView"), *as = il2_class("", "NetworkAssign"), *body = il2_class("UnityEngine", "Rigidbody"), *re = il2_class("UnityEngine", "Renderer");
    k_go = il2_class("UnityEngine", "GameObject"); k_obj = il2_class("System", "Object"); k_byte = il2_class("System", "Byte");
    t_gun = gun ? il2_held(il2_hold(il2_type(gun))) : 0; t_view = pv ? il2_held(il2_hold(il2_type(pv))) : 0; t_body = body ? il2_held(il2_hold(il2_type(body))) : 0; t_renderer = re ? il2_held(il2_hold(il2_type(re))) : 0;
    f_colours = il2_field(gun, "flareColours"); f_colour = il2_field(gun, "currentColour"); f_ring = il2_field(gun, "flareGunRing"); f_mesh = il2_field(gun, "flareGun");
    m_objects = il2_method(ob, "FindObjectsOfType", 1, "Type"); m_name = il2_method(ob, "get_name", 0, 0); m_setname = il2_method(ob, "set_name", 1, 0);
    m_view = il2_method(il2_class("Photon.Pun", "MonoBehaviourPun"), "get_photonView", 0, 0); m_owner = il2_method(pv, "get_OwnerActorNr", 0, 0); m_vid = il2_method(pv, "get_ViewID", 0, 0);
    m_active = il2_method(k_go, "get_activeSelf", 0, 0); m_comp = il2_method(k_go, "GetComponent", 1, "Type"); m_find = il2_method(il2_class("UnityEngine", "Transform"), "Find", 1, 0); m_goof = il2_method(il2_class("UnityEngine", "Component"), "get_gameObject", 0, 0);
    m_item = il2_method(il2_class("ExitGames.Client.Photon", "Hashtable"), "get_Item", 1, "Object"); m_still = il2_method(body, "set_isKinematic", 1, 0);
    m_getmat = il2_method(re, "get_sharedMaterial", 0, 0); m_setmat = il2_method(re, "set_sharedMaterial", 1, 0);
    static const char *const hold[5] = { "leftBlade", "leftBladeStub", "rightBlade", "rightBladeStub", "rightSword" };
    for (int i = 0; i < 5; i++) f_hold[i] = il2_field(as, hold[i]);
    if (!f_colours || !f_colour) t_gun = 0;
    void *pm = il2_class("", "PlayerManager");
    m_tagged = il2_method(k_go, "FindGameObjectsWithTag", 1, 0); m_mine = il2_method(pv, "get_IsMine", 0, 0); m_pvp = il2_method(as, "KilledByPvP", 0, 0); m_red = il2_method(il2_class("", "Options"), "HitByFlare", 0, 0);
    t_assign = as ? il2_held(il2_hold(il2_type(as))) : 0; f_me = il2_field(pm, "networkPlayer"); f_options = il2_field(pm, "options");
}

static int name_has(void *o, const char *what) { char s[60]; text_plain(o, s, sizeof s); return strstr(s, what) != 0; }
static int num_of(void *m, void *o) { void *r = il2_alive(o) ? il2_call(m, o, 0) : 0; return r ? UNBOX(r, int32_t) : 0; }
static int is_on(void *go) { void *r = il2_alive(go) ? il2_call(m_active, go, 0) : 0; return r && UNBOX(r, unsigned char); }

/// Somebody's gun, 0 = not there (yet).
static void *gun_of(int actor)
{
    void *a[] = { t_gun }, *all = t_gun && m_objects ? il2_call(m_objects, 0, a) : 0;
    for (int i = 0; i < il2_count(all); i++) {
        void *g = il2_items(all)[i], *v = il2_alive(g) ? il2_call(m_view, g, 0) : 0;
        if (num_of(m_owner, v) == actor) return g;
    }
    return 0;
}

// ---- my own gun ----

static uint32_t gun;
static double next_gun, comes_at;
static int colour, comes;

// which of ours are in my gun: the ticks in the settings. One bit for each colour that is not ticked, so a new one is always there
const char *flare_calls(int k) { return k == 4 ? "Rod Reiss Titan, Ymir or Eren: choose on the page Bosses" : comer[k + 1]; }
int  flares_kill(void) { return pr_get("set_flaredie") == 1; }
void flares_kill_flip(void) { pr_put("set_flaredie", !flares_kill()); }
int  flare_ticked(int k) { return !(pr_get("set_noflares") >> k & 1); }
static int in_gun(int k) { return flare_ticked(k) && bosspak_in(); }      // all five call a boss of Doggo Bosses: without it they are not offered
void flare_flip(int k) { pr_put("set_noflares", pr_get("set_noflares") ^ 1 << k); }
/// The place in the gun, and which colour is there.
static int real(int place)
{
    if (place <= WHITE) return place;
    for (int k = 0, at = WHITE; k < OURS; k++) if (in_gun(k) && ++at == place) return BROWN + k;
    return WHITE;
}

static void my_gun(void)
{
    double t = now_s();
    void *g = il2_held(gun);
    if (!il2_alive(g)) {
        static int looked;
        if (!t_gun || t < next_gun) return;
        next_gun = t + 1;
        il2_drop(gun); gun = 0;
        g = gun_of(my_actor);
        if (!g && ++looked == 20) say("coloured flares: my flare gun is not found");
        if (!g) return;
        gun = il2_hold(g);
        looked = 0;
        say("coloured flares: my gun is ready, %d colours", il2_count(il2_ref(g, f_colours)));
    }
    void *all = il2_ref(g, f_colours);
    int n = WHITE + 1;                                       // the game's five, and those of ours that are ticked
    for (int k = 0; k < OURS; k++) n += in_gun(k);
    if (all && il2_count(all) > WHITE && il2_count(all) <= LAST + 1 && il2_count(all) != n) {
        void *more = il2_array(k_go, n);
        if (more) {
            for (int i = 0; i < n; i++) il2_items(more)[i] = il2_items(all)[i < WHITE ? i : WHITE];
            il2_set(g, f_colours, more);
            if (il2_int(g, f_colour) >= n) { int first = 0; il2_set(g, f_colour, &first); material_tint(f_ring ? il2_ref(g, f_ring) : 0, rings[0][0], rings[0][1], rings[0][2], 1); }
        }
    }
    int now = real(il2_int(g, f_colour));
    if (now != colour) {
        colour = now;
        if (now >= BROWN && now <= LAST) { material_tint(f_ring ? il2_ref(g, f_ring) : 0, rings[now][0], rings[now][1], rings[now][2], 1); if (now > PINK) tell("Orange flare: the %s", boss_name(giant_now())); else if (now == PINK) tell("Pink flare: the Colossal Titan"); else if (now == BLUE) tell("Blue flare: the Jaw Titan, %s", jaw_who()); else tell(now == GOLD ? "Golden flare: the Attack Titan" : "Brown flare: the Beast Titan"); }
    }
    if (comes_at && t > comes_at) { comes_at = 0; if (am_host && !frost_taken(comes)) frost_summon(comes); }
}

static int kind_of(void *data)
{
    if (!data || !il2_is(data, "Object[]") || il2_count(data) < 2) return 0;
    void **d = il2_items(data);
    return il2_is(d[0], "String") && il2_text_is(d[0], MARK) && il2_is(d[1], "Int32") ? UNBOX(d[1], int32_t) : 0;
}

/// A brown or a golden flare of mine is about to be made: the word for it goes along with it.
void *flares_making(void *name, void *data)
{
    if (data || !gun || colour < BROWN || colour > LAST || rebels_here() || !name_has(name, "WhiteFlare")) return data;
    void *d = il2_array(k_obj, 2);
    if (!d) return 0;
    il2_items(d)[0] = il2_str(MARK);
    il2_items(d)[1] = net_int(colour - BROWN + 1);
    return d;
}

static void trails(void *go, int kind);
static void flies(void *go, int from);
static int which_of(int kind) { return kind == 5 ? giant_now() : B_APE + kind - 1; }
void flares_made(void *name, void *data, void *go)
{
    if (il2_alive(go) && name_has(name, "Flare-Network")) { flies(go, 0); flares_shot(il2_held(gun)); }
    int kind = kind_of(data);
    if (kind < 0 || kind > OURS) return;
    if (!gun || !il2_alive(go) || (!kind && data) || rebels_here() || !name_has(name, "Flare")) return;
    if (kind) {
        trails(go, kind);
        say("a %s flare", called[kind]);
        if (kind < 3) net_msg(1, 0, "ape", "ii", 5, kind);                 // for older versions, which don't look at the flare itself
        if (!am_host) { if (kind == 5) tell("Only the host's orange flare calls a giant"); else tell("Only the host's %s flare calls the %s", called[kind], comer[kind]); }
        else if (!frost_taken(which_of(kind))) { if (comes_at && comes != which_of(kind)) frost_summon(comes); comes = which_of(kind); if (!comes_at) comes_at = now_s() + .8; }
        else tell(frost_alone() ? "There is a boss here who wants to be alone" : "He is here already");
    } else if (colour == GREEN && am_host && (kit_many() || kit_comes(-1)) && name_has(name, "GreenFlare")) frost_dismiss();
}

// ---- the flares of the others ----

static struct { int actor, gold; double until; } expected[16];
static int expected_n;
// those that fly just now, for who wants to die from them
#define LIVES 30
#define OWN_AFTER .25
#define OWN_WIDE .9f
#define OWN_FALL 1.5f
#define TOUCHES .85f                                         // the same as in Flares.cs
#define MOST 32
typedef struct { uint32_t o; int from, moved, turned; double born, went; V3 at, way, eye, start; float near; } Shot;      // from 0: my own. way: where it went last, eye: where my head was when I shot, near: how far it was from me then
static Shot flying[MOST];
static int flying_n;
/// How far a place is from my head, neck and chest. Not further down: the hand with the gun is there, and who leans forward has no legs under his head.
static float from_top(V3 p, V3 eye) { float y = clampf(p.y, eye.y - .55f, eye.y + .1f); return hypotf(hypotf(p.x - eye.x, p.z - eye.z), p.y - y); }
static void new_shot(void *tr, int from)
{
    V3 eye;
    if (!my_head(&eye, 0)) eye = (V3){ 0, -999, 0 };
    Shot *f = &flying[flying_n++];
    *f = (Shot){ .o = il2_hold(tr), .from = from, .born = now_s(), .at = game_pos(tr), .eye = eye };
    f->start = f->at; f->went = f->born;
    f->near = from_top(f->at, eye);
}
static void flies(void *go, int from)
{
    if (!flares_kill() || flying_n >= MOST) return;
    void *tr = go_transform(go);
    if (tr) new_shot(tr, from);
}
/// My own flare starts in my hand, so being near it says nothing. It gets me when I shoot at myself, and when it comes back: off the ground or a wall, or down from the sky.
/// It is so fast that it is through me within one picture, so the whole way is looked at. 1 = it got me.
static int own_hits(Shot *f, V3 was, V3 at, V3 head, double age)
{
    V3 way = vsub(at, was);
    float far = sqrtf(vdot(way, way));
    if (!f->turned && f->moved && vdist(was, f->start) > .45f)            // it has touched something, and not just my hand. Not every picture has a step of it, so standing still takes a moment
        f->turned = far > .02f ? vdot(way, f->way) < .9f * far * sqrtf(vdot(f->way, f->way)) : f->born + age - f->went > .08;
    if (far > .02f) { f->way = way; f->moved = 1; f->went = f->born + age; }
    if (!f->turned && age < OWN_AFTER) return 0;             // it leaves the gun. Whether I shot at myself is looked at with the gun: see flares_shot
    float wide = age > 1 && way.y < -.05f ? OWN_FALL : OWN_WIDE;
    for (int k = 0; k <= 8; k++) {
        V3 p = vlerp(was, at, k / 8.f);
        if (hypotf(hypotf(p.x - head.x, p.z - head.z), p.y - clampf(p.y, head.y - 1.7f, head.y + .15f)) <= wide) return 1;
    }
    return 0;
}
/// The game's own death by another player: blood for everyone, and the red around your eyes.
static void like_the_game(void)
{
    void *pm = game_player(), *me = in_room && f_me ? il2_ref(pm, f_me) : 0, *o = f_options ? il2_ref(pm, f_options) : 0;
    void *a[] = { t_assign }, *v[] = { t_view }, *as = il2_alive(me) && t_assign ? il2_call(m_comp, me, a) : 0, *pv = il2_alive(as) && t_view ? il2_call(m_comp, me, v) : 0, *mine = il2_alive(pv) && m_mine ? il2_call(m_mine, pv, 0) : 0;
    if (mine && UNBOX(mine, unsigned char) && m_pvp) il2_call(m_pvp, as, 0);
    if (il2_alive(o) && m_red) il2_call(m_red, o, 0);
}
/// Every flare in a server has the game's own tag "PvP", so the game is asked for all of them, whoever shot them and with whatever mod. Those that were seen leaving a gun are known already.
static void look_for(void)
{
    static double next;
    if (!flares_kill() || !m_tagged || now_s() < next) return;
    next = now_s() + .033;
    void *a[] = { il2_str("PvP") }, *arr = il2_call(m_tagged, 0, a), *v[] = { t_view };
    uint32_t keep = il2_count(arr) ? il2_hold(arr) : 0;
    for (int i = 0; i < il2_count(arr) && flying_n < MOST; i++) {
        void *go = il2_items(arr)[i], *tr = il2_alive(go) ? go_transform(go) : 0;
        int known = !tr;
        for (int k = 0; k < flying_n && !known; k++) known = il2_held(flying[k].o) == tr;
        if (known || !name_has(il2_call(m_name, go, 0), "Flare")) continue;
        void *pv = t_view ? il2_call(m_comp, go, v) : 0;
        int who = num_of(m_owner, pv);
        new_shot(tr, who == my_actor ? 0 : who);
    }
    if (keep) il2_drop(keep);
}
/// Did I hold the gun at my head, neck or chest. tip: where its barrel really ends, way: where it points, 1 long.
static int at_myself(V3 tip, V3 way, V3 eye)
{
    V3 head = vup(eye, .02f), to = vsub(head, tip);
    float ahead = vdot(to, way), off = sqrtf(vdot(to, to));
    if (off < .13f || (ahead > 0 && ahead < 3 && sqrtf(fmaxf(0, off * off - ahead * ahead)) < .19f)) return 1;
    float first = from_top(tip, eye);
    for (int k = 1; k <= 60; k++) { float d = from_top(vadd(tip, vmul(way, k * .025f)), eye); if (d < .19f && d < first - .05f) return 1; }
    return 0;
}
static Q4 game_turned(void *tr)
{
    static void *m;
    if (!m) m = il2_method(il2_class("UnityEngine", "Transform"), "get_rotation", 0, 0);
    void *r = m ? il2_call(m, tr, 0) : 0;
    return r ? UNBOX(r, Q4) : (Q4){ 0, 0, 0, 1 };
}
/// My gun has shot just now. The game does not let the flare start at the end of the barrel but 85 cm before it: who holds the gun at his head has it behind his head, and who holds it at the ground below it.
/// So not the flare is looked at but the gun: the way from its real end to me, and to the ground or the wall right beside me.
#define BARREL .85f
void flares_shot(void *g)
{
    static double last;
    static void *m_ray;
    V3 eye;
    void *e = flares_kill() && il2_alive(g) ? il2_ref(g, il2_field(il2_class_of(g), "barrelEnd")) : 0, *tr = il2_alive(e) ? go_transform(e) : 0;
    if (!tr || now_s() - last < .2 || rebels_here() || inside() || dead_or_grabbed() || !my_head(&eye, 0)) return;
    last = now_s();
    V3 way = qrot(game_turned(tr), (V3){ -1, 0, 0 }), tip = vsub(game_pos(tr), vmul(way, BARREL));
    int got = at_myself(tip, way, eye);
    if (!got) {
        if (!m_ray) m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32");
        float hit[16] = { 0 }, far = 3;                      // a RaycastHit: place, direction, face, distance...
        int mask = 1, no = 1;
        void *a[] = { &tip, &way, hit, &far, &mask, &no }, *r = m_ray ? il2_call(m_ray, 0, a) : 0;
        // not my own gear from the side: that hangs at my hips. Right under me only a floor counts
        if (r && UNBOX(r, unsigned char) && (hypotf(hit[0] - eye.x, hit[2] - eye.z) > .4f || (hit[4] > .7f && way.y < -.3f))) got = hypotf(hypotf(hit[0] - eye.x, hit[2] - eye.z), hit[1] - clampf(hit[1], eye.y - 1.8f, eye.y + .15f)) <= OWN_WIDE;
    }
    if (got && frost_got("Your own flare got you")) like_the_game();
}
static void hits_me(void)
{
    V3 head;
    int have = flying_n && flares_kill() && my_head(&head, 0) && !inside() && !dead_or_grabbed();
    for (int i = flying_n - 1; i >= 0; i--) {
        Shot *f = &flying[i];
        void *tr = il2_held(f->o);
        double age = now_s() - f->born;
        int over = !il2_alive(tr) || age > LIVES;
        if (!over) {
            V3 was = f->at, at = game_pos(tr);
            int got = 0;
            f->at = at;
            if (vdist(was, at) < 25) {
                if (!f->from) got = own_hits(f, was, at, have ? head : f->eye, age) && have;
                else if (have) for (int k = 0; k <= 8 && !got; k++) {      // the way is looked at in short steps, so a fast one is not missed. One that burns on the ground counts too
                    V3 p = vlerp(was, at, k / 8.f);
                    float y = clampf(p.y, head.y - 1.5f, head.y + .15f);
                    got = hypotf(hypotf(p.x - head.x, p.z - head.z), p.y - y) <= TOUCHES;
                }
            }
            if (got) {
                char s[80];
                if (!f->from) snprintf(s, sizeof s, "Your own flare got you");
                else snprintf(s, sizeof s, "A flare from %s got you", person_name(f->from));
                if (frost_got(s)) like_the_game();
                have = 0; over = 1;
            }
        }
        if (over) { il2_drop(f->o); flying[i] = flying[--flying_n]; }
    }
}

/// Alone the game makes its flares without the server: those are found here, ten times a second, while the switch is on.
static void alone(void)
{
    static double next;
    static void *t_flare;
    static int looked;
    if (!looked++) { void *k = il2_class("", "DestroyFlare"); t_flare = k ? il2_held(il2_hold(il2_type(k))) : 0; }
    if (flares_kill() && t_flare && m_objects && now_s() > next) {
        next = now_s() + .1;
        void *a[] = { t_flare }, *arr = il2_call(m_objects, 0, a);
        for (int i = 0; i < il2_count(arr) && flying_n < MOST; i++) {
            void *d = il2_items(arr)[i], *tr = il2_alive(d) ? game_transform(d) : 0;
            int known = 0;
            for (int k = 0; k < flying_n; k++) known |= il2_held(flying[k].o) == tr;
            if (tr && !known) new_shot(tr, 0);
        }
    }
    if (flying_n) hits_me();
}

/// Photon's own words for something that was made: 0 its name, 5 the data that went along, 7 its number.
void flares_came(int from, void *event)
{
    unsigned char n0 = 0, n5 = 5, n7 = 7;
    if (!event || !m_item || !k_byte || !il2_is(event, "Hashtable")) return;
    void *a[] = { il2_box(k_byte, &n0) }, *name = il2_call(m_item, event, a);
    lists_made(name);
    if (!il2_is(name, "String") || !name_has(name, "Flare-Network")) return;
    void *b[] = { il2_box(k_byte, &n5) }, *c[] = { il2_box(k_byte, &n7) }, *id = il2_call(m_item, event, c), *go = il2_is(id, "Int32") ? photon_find(UNBOX(id, int32_t)) : 0;
    if (!il2_alive(go)) return;
    int kind = kind_of(il2_call(m_item, event, b));
    if (kind > 0 && kind <= OURS) trails(go, kind);
    else if (name_has(name, "WhiteFlare")) for (int i = 0; i < expected_n; i++) if (expected[i].actor == from) { trails(go, expected[i].gold ? 2 : 1); expected[i] = expected[--expected_n]; break; }
    unsigned char yes = 1;
    void *t[] = { t_body }, *body = t_body ? il2_call(m_comp, go, t) : 0, *y[] = { &yes };
    flies(go, from);
    if (il2_alive(body)) il2_call(m_still, body, y);         // it goes where its owner's one goes, and nowhere else
}

/// Versions before 1.88 say it in a message of its own, and that one can be here before or after the flare.
void flares_told(int actor, int gold)
{
    void *a[] = { t_view }, *all = t_view && m_objects ? il2_call(m_objects, 0, a) : 0, *best = 0;
    int top = 0;
    for (int i = 0; i < il2_count(all); i++) {
        void *v = il2_items(all)[i];
        if (num_of(m_owner, v) != actor || !name_has(il2_call(m_name, v, 0), "WhiteFlare")) continue;
        int id = num_of(m_vid, v);
        if (id > top) { top = id; best = v; }
    }
    void *go = best ? il2_call(m_goof, best, 0) : 0;
    if (go) trails(go, gold ? 2 : 1);
    else if (expected_n < 16) { expected[expected_n].actor = actor; expected[expected_n].gold = gold; expected[expected_n++].until = now_s() + 3; }
}

/// The flare keeps the game's own smoke, only brown, golden, blue or pink. Its shader takes no colour, so the soft puff itself has it.
static void trails(void *go, int kind)
{
    static uint32_t smoke[OURS];
    static const unsigned char tint[OURS][3] = { { 127, 64, 0 }, { 255, 178, 16 }, { 20, 107, 255 }, { 255, 56, 148 }, { 255, 92, 5 } };
    void *a[] = { il2_str("GreenFlareParticles") }, *tr = go_transform(go), *kid = tr && m_find ? il2_call(m_find, tr, a) : 0, *o = il2_alive(kid) ? il2_call(m_goof, kid, 0) : 0;      // the white flare's smoke has this name in the game
    void *b[] = { t_renderer }, *r = o ? il2_call(m_comp, o, b) : 0, *m = il2_held(smoke[kind - 1]);
    if (!il2_alive(r)) return;
    if (!il2_alive(m)) {
        void *was = il2_call(m_getmat, r, 0);
        unsigned char *px = malloc(64 * 64 * 4 * 2), *p = px;
        if (!px) return;
        for (int n = 64; n; n /= 2) for (int y = 0; y < n; y++) for (int x = 0; x < n; x++, p += 4) {
            float d = hypotf(x + .5f - n * .5f, y + .5f - n * .5f) / (n * .5f), k = d < .97f ? (1 - d / .97f) * (1 - d / .97f) : 0;
            if (n == 1) k = .13f;
            p[0] = tint[kind - 1][0] * k; p[1] = tint[kind - 1][1] * k; p[2] = tint[kind - 1][2] * k; p[3] = 255 * k;
        }
        void *pic = texture_small(px, (int)(p - px), 64, 64, 4);
        free(px);
        if (!pic || !il2_alive(was) || !(m = material_like(was))) return;
        material_picture_only(m, pic);
        il2_drop(smoke[kind - 1]);
        smoke[kind - 1] = il2_hold(m);
    }
    void *c[] = { m }, *d[] = { il2_str("BrownFlareParticles") };
    il2_call(m_setmat, r, c);
    il2_call(m_setname, o, d);
}

// ---- what everyone holds ----
// One number for each player: the colour of the flare gun, + 8 when it is out, + 16 for a broken and 32 for no left blade, + 64 and 128 for the right one.

static struct { int actor; uint32_t gun; double wrong; } other[24];

static int blade(void *as, int k) { return is_on(il2_ref(as, f_hold[k])) ? 0 : is_on(il2_ref(as, f_hold[k + 1])) ? 1 : 2; }
static int held(void *as, int ring, void *flare_gun) { return (ring > 7 ? 7 + (ring - 7) * 256 : ring) + (is_on(flare_gun) ? OUT : 0) + blade(as, 0) * 16 + blade(as, 2) * 64; }
static void show(void *go, int on) { if (il2_alive(go) && is_on(go) != (on != 0)) go_show(go, on); }

static void hands(void)
{
    static double next, next_look;
    static int told = -1, last;
    double t = now_s();
    if (t < next || !f_mesh || !f_hold[0] || !f_hold[1] || !f_hold[2] || !f_hold[3] || !f_hold[4]) return;
    next = t + .5;
    void *g = il2_held(gun);
    for (int i = 0; i < people_n; i++) {
        Person *p = &people[i];
        void *as = il2_held(p->h_assign);
        if (!il2_alive(as)) continue;
        if (p->mine) {
            if (!il2_alive(g)) continue;
            int now = held(as, colour < 0 ? 0 : colour > LAST ? LAST : colour, il2_ref(g, f_mesh));
            if (now == last && now != told && (now || told > 0 || p->hands > 0)) { told = now; publish_int("dgHands", now); }      // only what stays that way for a moment
            last = now;
            continue;
        }
        if (p->hands < 0 || p->hands > 2047 || ring_of(p->hands) > LAST) continue;
        int k = -1, v = p->hands;
        for (int j = 0; j < 24; j++) if (other[j].actor == p->actor) k = j;
        for (int j = 0; j < 24 && k < 0; j++) if (!other[j].actor || person_of(other[j].actor) < 0) { k = j; il2_drop(other[j].gun); memset(&other[j], 0, sizeof other[j]); other[j].actor = p->actor; }
        if (k < 0) continue;
        void *his = il2_held(other[k].gun);
        if (!il2_alive(his)) {
            if (t < next_look) continue;
            his = gun_of(p->actor);
            if (!his) { next_look = t + 2; continue; }
            il2_drop(other[k].gun);
            other[k].gun = il2_hold(his);
        }
        void *mesh = il2_ref(his, f_mesh);
        material_tint(f_ring ? il2_ref(his, f_ring) : 0, rings[ring_of(v)][0], rings[ring_of(v)][1], rings[ring_of(v)][2], 1);
        if (held(as, ring_of(v), mesh) == v) { other[k].wrong = 0; continue; }
        if (!other[k].wrong) { other[k].wrong = t; continue; }                                                                   // the game's own message may still be on its way
        if (t < other[k].wrong + 1.4) continue;
        other[k].wrong = 0;
        show(mesh, v & OUT); show(il2_ref(as, f_hold[4]), !(v & OUT));
        show(il2_ref(as, f_hold[0]), (v >> 4 & 3) == 0); show(il2_ref(as, f_hold[1]), (v >> 4 & 3) == 1);
        show(il2_ref(as, f_hold[2]), (v >> 6 & 3) == 0); show(il2_ref(as, f_hold[3]), (v >> 6 & 3) == 1);
    }
}

void flares_tick(void)
{
    if (!in_room) { comes_at = 0; expected_n = 0; alone(); return; }
    my_gun();
    look_for();
    if (flying_n) hits_me();
    for (int i = expected_n - 1; i >= 0; i--) if (now_s() > expected[i].until) expected[i] = expected[--expected_n];
    hands();
}
