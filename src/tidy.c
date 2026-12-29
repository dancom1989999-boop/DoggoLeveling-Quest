// Small things that keep a game tidy, only on your own screen:
//   - no names over the heads while a game is on, so nobody is found by his name
//   - no swords in places where nobody needs them: paintball, prop hunt, sports, basketball, dodgeball and parkour
//   - who comes in with DoggoLeveling, and with which version
// The same as Tidy.cs of the PC mod.
#include "tidy.h"
#include "arena.h"
#include "game.h"
#include "games.h"
#include "il2.h"
#include "players.h"
#include "progress.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#define MANY 72
typedef struct { int actor, n; uint32_t off[MANY]; } Slot;   // what is off of one player. 24 = me
static Slot swords[25], names[24];
static void *f_left, *f_right, *f_mine[2], *t_rend, *t_canvas, *m_all, *m_is[2], *m_put[2];
static int ready;

static void init(void)
{
    if (ready) return;
    ready = 1;
    void *as = il2_class("", "NetworkAssign"), *pm = il2_class("", "PlayerManager"), *go = il2_class("UnityEngine", "GameObject"), *rend = il2_class("UnityEngine", "Renderer"), *beh = il2_class("UnityEngine", "Behaviour");
    f_left = il2_field(as, "leftWeapon"); f_right = il2_field(as, "rightWeapon");
    f_mine[0] = il2_field(pm, "leftWeapon"); f_mine[1] = il2_field(pm, "rightWeapon");
    t_rend = il2_held(il2_hold(il2_type(rend)));
    t_canvas = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "Canvas"))));
    m_all = il2_method(go, "GetComponentsInChildren", 2, "Type");
    m_is[0] = il2_method(rend, "get_enabled", 0, 0); m_put[0] = il2_method(rend, "set_enabled", 1, 0);
    m_is[1] = il2_method(beh, "get_enabled", 0, 0); m_put[1] = il2_method(beh, "set_enabled", 1, 0);
}

static void turn(int what, void *c, int on) { unsigned char v = on != 0; void *a[] = { &v }; if (il2_alive(c)) il2_call(m_put[what], c, a); }
static void back(int what, Slot *s) { for (int i = 0; i < s->n; i++) { turn(what, il2_held(s->off[i]), 1); il2_drop(s->off[i]); } s->n = 0; s->actor = 0; }
static void hide(int what, Slot *s, void *go)
{
    unsigned char yes = 1;
    void *t = what ? t_canvas : t_rend, *a[] = { t, &yes }, *arr = t && m_all && il2_alive(go) ? il2_call(m_all, go, a) : 0;
    uint32_t keep = arr ? il2_hold(arr) : 0;
    for (int i = 0; i < il2_count(arr); i++) {
        void *c = il2_items(arr)[i], *is = il2_alive(c) ? il2_call(m_is[what], c, 0) : 0;
        if (!is || !UNBOX(is, unsigned char)) continue;
        int had = 0;
        for (int j = 0; j < s->n && !had; j++) had = il2_held(s->off[j]) == c;
        if (!had && s->n == MANY) continue;                  // what can't be put back stays
        if (!had) s->off[s->n++] = il2_hold(c);
        turn(what, c, 0);
    }
    il2_drop(keep);
}

static Slot *slot_of(Slot *l, int actor)
{
    for (int i = 0; i < 24; i++) if (l[i].actor == actor) return &l[i];
    for (int i = 0; i < 24; i++) if (!l[i].actor) { l[i].actor = actor; return &l[i]; }
    return 0;
}

static int no_swords_in(int k) { return k == A_PAINT || k == A_FORT || k == A_VILLAGE || k == A_GYM || k == A_HALL || k == A_PARKOUR || k == A_LOBBY; }

// ---- who has the mod ----

static int told[24], told_n, listed, was_in;
static double in_since, next_line;
static char lines[8][150];
static int line_n;
static void line(const char *s) { if (line_n < 8) snprintf(lines[line_n++], sizeof *lines, "%s", s); }
static void newcomers(void)
{
    double now = now_s();
    if (!in_room) { was_in = listed = told_n = line_n = 0; return; }
    if (!was_in) { was_in = 1; listed = told_n = line_n = 0; in_since = now; }
    for (int i = told_n - 1; i >= 0; i--) if (person_of(told[i]) < 0) told[i] = told[--told_n];      // whoever comes back is told again
    if (now - in_since < 4) return;                          // everyone needs a moment to say what he has
    char s[150] = "";
    int n = 0, here = 0;
    for (int i = 0; i < people_n; i++) {
        Person *p = &people[i];
        int had = p->mine || !p->ver[0];
        for (int j = 0; j < told_n && !had; j++) had = told[j] == p->actor;
        if (had || told_n == 24) continue;
        told[told_n++] = p->actor;
        char one[90];
        snprintf(one, sizeof one, "%s%s%s", p->ver, p->on[0] ? " on " : "", p->on);
        if (listed) {
            snprintf(s, sizeof s, "%s joined with DoggoLeveling %s%s%s", person_name(p->actor), one, strcmp(p->ver, MOD_VERSION) ? ". You have " MOD_VERSION : "", "");
            line(s);
        } else if (here++ < 3) n += snprintf(s + n, sizeof s - n, "%s%s %s", here > 1 ? ", " : "With DoggoLeveling here: ", person_name(p->actor), one);
        if (n > (int)sizeof s - 1) n = sizeof s - 1;
    }
    if (!listed) { listed = 1; if (here) { if (here > 3) snprintf(s + n, sizeof s - n, " and %d more", here - 3); line(s); } }
    if (line_n && now > next_line) { next_line = now + 3; tell("%s", lines[0]); memmove(lines, lines + 1, sizeof *lines * --line_n); }
}

// ---- all of it, twice a second ----

void tidy_tick(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + .5;
    init();
    int no_names = games_any(), place = no_swords_in(arena_kind());
    for (int i = 0; i < 24; i++) {
        int k = swords[i].actor ? person_of(swords[i].actor) : -1;
        if (swords[i].actor && !(k >= 0 && place && people[k].seen && in_arena(people[k].head))) back(0, &swords[i]);
        if (names[i].actor && (!no_names || person_of(names[i].actor) < 0)) back(1, &names[i]);
    }
    if (place && inside()) for (int h = 0; h < 2; h++) hide(0, &swords[24], il2_ref(game_player(), f_mine[h])); else back(0, &swords[24]);
    for (int i = 0; i < people_n && in_room; i++) {
        Person *p = &people[i];
        Slot *s;
        if (p->mine) continue;
        if (no_names && (s = slot_of(names, p->actor))) hide(1, s, il2_held(p->h_tag));
        void *as = il2_held(p->h_assign);
        if (place && p->seen && in_arena(p->head) && il2_alive(as) && (s = slot_of(swords, p->actor))) { hide(0, s, il2_ref(as, f_left)); hide(0, s, il2_ref(as, f_right)); }
    }
    newcomers();
}
