#include "extra.h"
#include "admin.h"
#include "arena.h"
#include "models.h"
#include "net.h"
#include "owner.h"
#include "pets.h"
#include "players.h"
#include "progress.h"
#include "skins.h"
#include "vec.h"
#include "wear.h"
#include "cloak.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

static int asking = -1, admin = -1;
static char ask_name[40], name_[40], fresh[33];
static int fresh_for = -1, owner, saved;
static double fresh_until;

int admin_asking(void) { return asking >= 0; }
int admin_active(void) { return admin >= 0; }
int admin_owner(void) { return admin >= 0 && owner; }
const char *admin_name(void) { return admin >= 0 ? name_ : ask_name; }

int item_give(const char *text, int yes, int kind)
{
    char k[60];
    int n = 0;
#define ITEM(key, group) if (kind ? !strcmp(text, group) : !strcmp(text, key)) { pr_put(key, yes); n++; }
    for (int i = 0; i < pets_n; i++) { snprintf(k, sizeof k, "own_pet_%s", pet_id(i)); ITEM(k, "Pets") }
    for (int i = 0; i < skin_count; i++) { snprintf(k, sizeof k, "own_%s", skins[i].id); ITEM(k, skins[i].grip ? "Grips" : "Handles") }
    for (int i = 0; i < wear_count; i++) ITEM(wear_key(i), wears[i].cape ? "Capes" : "Blades")
    for (int i = 0; i < cloak_count; i++) ITEM(cloak_key(i), "Cloak shapes")
    for (int i = 1; i < look_n[L_EFFECT]; i++) if (look_given(&looks[L_EFFECT][i])) { snprintf(k, sizeof k, "own_effect_%s", looks[L_EFFECT][i].id); ITEM(k, "Kill effects") }
    return n;
}

static void stats(int to)                                    // level, XP, coins, kills, unlocked awards, all awards
{
    int v[] = { pr_level(), pr_get("xp"), pr_get("coins"), pr_get("kills"), pr_awards_got(), award_count };
    net_msg(1, to, "adminstats", "I", v, 6);
}

void admin_allow(void)
{
    if (asking < 0) return;
    pr_backup();
    owner = 0;
    admin = asking;
    strcpy(name_, ask_name);
    asking = -1;
    net_msg(1, admin, "adminyes", "");
    stats(admin);
    note("%s is now your admin", name_);
}
void admin_deny(void) { if (asking >= 0) net_msg(1, asking, "adminno", ""); asking = -1; }
void admin_stop(void) { if (admin < 0 || owner) return; net_msg(1, admin, "adminno", ""); admin = -1; note("%s is no longer your admin", name_); }
void admin_tick(void)
{
    if (asking >= 0 && person_of(asking) < 0) asking = -1;
    if (admin >= 0 && person_of(admin) < 0) { admin = -1; owner = saved = 0; }
    if (!in_room) fresh_for = -1;
}

/// Next to that player. 0 = done, otherwise why not.
static const char *move(V3 to)
{
    V3 me, side = qrot(qturn(0, my_actor * 67, 0), (V3){ 0, 0, 2 });
    if (!my_place(&me)) return "is not in the level";
    if (dead_or_grabbed()) return "is dead or grabbed right now";
    if (!vfine(to)) return "could not be moved";
    V3 dest = vadd(to, side), hit;
    if (arena_wall(to, vadd(to, vmul(side, 1.25f)), &hit, 0)) dest = vup(to, .5f);
    float y;
    int floor_ = ground(vup(dest, 1), 3, dest.y - 1, &y);
    if (floor_) dest.y = y;
    return teleport(dest, floor_) ? 0 : "could not be moved";
}

static void text_of(void *s, char *out, int size)
{
    int n = 0;
    if (il2_is(s, "String")) { const uint16_t *c = (const uint16_t *)((char *)s + 2 * sizeof(void *) + 4); for (; n < UNBOX(s, int32_t) && n < size - 1; n++) out[n] = c[n] < 127 ? (char)c[n] : '?'; }
    out[n] = 0;
}

int admin_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "adminask")) {
        if (from == admin) { net_msg(1, from, "adminyes", ""); stats(from); return 1; }
        if (asking >= 0 || admin >= 0 || !net_allowed(from, NET_ADMIN, 20)) return 1;
        asking = from;
        snprintf(ask_name, sizeof ask_name, "%s", person_name(from));
        tell("%s asks to be your admin. Answer in the DoggoLeveling menu", ask_name);
        return 1;
    }
    if (il2_text_is(d[0], "adminkey")) {                     // the maker of the mod: prove it
        if (from == admin) { net_msg(1, from, "adminyes", ""); stats(from); return 1; }
        if (!net_allowed(from, NET_ADMINKEY, 5) || !owner_fresh(fresh)) return 1;
        fresh_for = from;
        fresh_until = now_s() + 30;
        net_msg(1, from, "adminnonce", "s", fresh);
        return 1;
    }
    if (il2_text_is(d[0], "adminlogin")) {
        char room[101], text[240], sign[520];
        if (from != fresh_for || now_s() > fresh_until || n < 2) return 1;
        fresh_for = -1;                                      // good for one try
        text_of(room_name(), room, sizeof room);
        text_of(d[1], sign, sizeof sign);
        snprintf(text, sizeof text, "DoggoLeveling admin 1|%s|%d|%d|%s", room, my_actor, from, fresh);
        if (!owner_signed(text, sign)) { net_msg(1, from, "adminbad", ""); return 1; }
        if (admin >= 0 && admin != from) net_msg(1, admin, "adminno", "");
        asking = -1;
        admin = from;
        owner = 1;
        saved = 0;
        snprintf(name_, sizeof name_, "%s", person_name(from));
        net_msg(1, from, "adminyes", "b", 1);
        stats(from);
        note("%s, the maker of DoggoLeveling, is here as admin", name_);
        return 1;
    }
    if (il2_text_is(d[0], "admin")) {
        if (from != admin) { net_msg(1, from, "adminno", ""); return 1; }
        if (n < 4 || !il2_is(d[1], "String") || !il2_is(d[2], "Int32")) return 1;
        char what[24], more[60];
        text_of(d[1], what, sizeof what);
        text_of(d[3], more, sizeof more);
        if (owner && !saved) { saved = 1; pr_backup(); }
        const char *r = pr_change(what, UNBOX(d[2], int32_t), more);
        tell("%s: %s", name_, r);
        net_msg(1, from, "adminmsg", "s", r);
        stats(from);
        return 1;
    }
    if (il2_text_is(d[0], "bring")) {
        if (n < 2 || !il2_is(d[1], "Vector3") || !net_allowed(from, NET_BRING, 2)) return 1;
        const char *why = from != admin && !host ? "needs you to be the host or their admin" : move(UNBOX(d[1], V3));
        if (!why) tell("%s brought you here", person_name(from));
        net_msg(1, from, "adminmsg", "s", why ? why : "is here");
        return 1;
    }
    return 0;
}
