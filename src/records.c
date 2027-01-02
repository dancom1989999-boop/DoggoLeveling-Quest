// The clock for our bosses, on the handle of the sword where the game shows its own: 5 minutes for each boss. Every death of a player with this mod costs 30 seconds, with the
// Beast Titan and the Jaw Titan a whole minute. When the time is over the boss goes away. The host decides, the others hear the time from him. And how long you needed, with your best time for each boss.
// Alone, with others and the hard version each have their own best time. The time is that of the fight, from the host: whoever was there for at least half of it gets it, also when he came
// later. It does not count in the boss rush, with two at once, or when the host took health from the boss, and then you are told why. The same as Records.cs of the PC version.
#include "records.h"
#include "beasts.h"
#include "ape.h"
#include "eren.h"
#include "jaw.h"
#include "kit.h"
#include "rebels.h"
#include "sfx.h"
#include "frost.h"
#include "game.h"
#include "il2.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "vec.h"
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int imax(int a, int b) { return a > b ? a : b; }
const char *const boss_stats[] = { "frost", "mountain", "monkey", "roc", "wyrm", "widow", "kraken", "ember", "golem", "samurai", "ripper", "jack", "rusk", "ape", "eren", "jaw", "colossal", "rod", "ymir", "founder" };
/// One boss and his clock. Those who come with a flare can be here together, and the handle shows the one whose time ends first.
enum { NOT_SAID, FINE, IN_RUSH, IN_PAIR, WEAKENED };         // why a time does not count
static const char *const because[] = { "the host did not say that it counts", "", "not in the boss rush", "not with two at once", "the host took health from him" };
static struct { int on, deaths, told, counts, whole, why, synced, group, people; float share, left; double from, seen, end, next_tell, lost_at, gone_at; } runs[BOSSES];
static char last_[200];
const char *records_last(void) { return last_; }              // what came of the last fight, for the menu
float boss_left = 1;
float records_share(int boss) { return boss < 0 || boss >= BOSSES ? 1 : runs[boss].share; }
static int first(void) { int b = -1; for (int i = 0; i < BOSSES; i++) if (runs[i].on && (b < 0 || runs[i].end < runs[b].end)) b = i; return b; }
static double came_in, last_death, frozen_until;
static float frozen;
static char room[64];
static void *f_counter, *f_kills, *f_scoring, *m_words, *m_ink, *m_ink_get, *f_down;
static const struct { const char *name; float c[4]; } ink[] = { { "As in the game", { 1, 1, 1, 1 } }, { "White", { 1, 1, 1, 1 } }, { "Red", { 1, .25f, .2f, 1 } }, { "Orange", { 1, .55f, .1f, 1 } }, { "Yellow", { 1, .87f, .2f, 1 } }, { "Green", { .35f, .95f, .35f, 1 } },
    { "Cyan", { .3f, .95f, 1, 1 } }, { "Blue", { .35f, .55f, 1, 1 } }, { "Purple", { .72f, .42f, 1, 1 } }, { "Pink", { 1, .5f, .8f, 1 } } };
#define INKS 10
static struct { uint32_t on; float was[4]; int now; } inked[2];
static const char *const ink_key[2] = { "set_timer_ink", "set_kills_ink" };

static int ink_of(int k) { int i = pr_get(ink_key[k]); return i > 0 && i < INKS ? i : 0; }
const char *records_colour(int k) { return ink[ink_of(k)].name; }
const char *records_colour_code(int k) { static char s[2][8]; const float *c = ink[ink_of(k)].c; snprintf(s[k], sizeof *s, "#%02X%02X%02X", (int)(c[0] * 255), (int)(c[1] * 255), (int)(c[2] * 255)); return s[k]; }
void records_next_colour(int k) { pr_put(ink_key[k], (ink_of(k) + 1) % INKS); }
static void dye(int k, void *text)
{
    int want = ink_of(k);
    if (!il2_alive(text) || !m_ink) return;
    if (il2_held(inked[k].on) != text) {
        void *c = m_ink_get ? il2_call(m_ink_get, text, 0) : 0;
        il2_drop(inked[k].on);
        inked[k].on = il2_hold(text);
        inked[k].now = 0;
        if (c) memcpy(inked[k].was, &UNBOX(c, float), 16); else for (int i = 0; i < 4; i++) inked[k].was[i] = 1;
    }
    if (!want && !inked[k].now) return;
    float c[4];
    memcpy(c, want ? ink[want].c : inked[k].was, 16);
    void *a[] = { c };
    il2_call(m_ink, text, a);
    inked[k].now = want;
}

static void on_handle(void *text, float left)
{
    char s[16];
    int h = left > 0 ? (int)(left * 100) : 0;
    snprintf(s, sizeof s, "%d:%02d:%02d", h / 6000, h / 100 % 60, h % 100);
    void *a[] = { il2_str(s) };
    il2_call(m_words, text, a);
}
/// After the game has written its own time on the handle.
void records_timer(void *timer)
{
    static double next_ink;
    if (!m_words) {
        void *k = il2_class("", "Timer"), *t = il2_class("TMPro", "TMP_Text"), *g = il2_class("UnityEngine.UI", "Graphic");
        f_counter = il2_field(k, "counterText");
        f_kills = il2_field(il2_class("", "Scoring"), "killsText");
        f_scoring = il2_field(il2_class("", "PlayerManager"), "scoring");
        f_down = il2_field(il2_class("", "StaticVariables"), "countDown");
        m_words = il2_method(t, "set_text", 1, 0);
        m_ink = il2_method(t, "set_color", 1, 0);
        if (!m_ink) m_ink = il2_method(g, "set_color", 1, 0);
        m_ink_get = il2_method(g, "get_color", 0, 0);
    }
    void *text = f_counter && m_words ? il2_ref(timer, f_counter) : 0;
    if (!il2_alive(text)) return;
    if (now_s() >= next_ink) {
        next_ink = now_s() + .5;
        dye(0, text);
        void *sc = f_scoring && f_kills ? il2_ref(game_player(), f_scoring) : 0;
        if (il2_alive(sc)) dye(1, il2_ref(sc, f_kills));
    }
    if (f_down && il2_sbool(f_down)) return;                 // one of the game's own bosses: its time stays there
    int b = first();
    if (b >= 0) on_handle(text, (float)(runs[b].end - now_s())); else if (now_s() < frozen_until) on_handle(text, frozen);
}
static const char *key(const char *what, int boss, int hard, int group) { static char s[4][28]; static int i; i = (i + 1) % 4; snprintf(s[i], sizeof *s, "%s_%s%s%s", what, boss_stats[boss], hard ? "_h" : "", group ? "_g" : "_s"); return s[i]; }
static const char *as_time(int t) { static char s[4][16]; static int i; i = (i + 1) % 4; snprintf(s[i], sizeof *s, "%d:%02d.%02d", t / 6000, t / 100 % 60, t % 100); return s[i]; }
static int host(void) { return am_host || !in_room; }
static int with_mod(void) { int n = 0; for (int i = 0; i < people_n; i++) n += people[i].has_mod || people[i].mine; return n; }
static int group(void) { return in_room && with_mod() > 1; }
static int why_now(void) { return frost_whole() ? FINE : bosses_rushing() ? IN_RUSH : IN_PAIR; }

const char *records_line(int boss)
{
    static char s[200];
    int n = 0;
    *s = 0;
    for (int k = 0; k < 4; k++) {
        int hard = k > 1, g = k % 2, b = pr_get(key("bt", boss, hard, g));
        if (b > 0) n += snprintf(s + n, sizeof s - n, "%s%s%s%s%s", n ? "   " : "", hard ? "hard " : "", g ? "together " : "alone ", as_time(b), pr_get(key("bn", boss, hard, g)) == 1 ? " <color=#FFC83D>*</color>" : "");
    }
    return s;
}

static void tell_them(int b) { runs[b].told = runs[b].counts; if (in_room) net_msg(1, 0, "bosstime", "ii", runs[b].told, b); }
static void tell_time(int b);
static void spoil(int b, int why) { if (!runs[b].on || !runs[b].counts) return; runs[b].counts = runs[b].whole = 0; runs[b].why = why; if (host()) { tell_them(b); tell_time(b); } }
void records_spoil(void) { for (int b = 0; b < BOSSES; b++) spoil(b, WEAKENED); }
/// He was called again: a new clock.
void records_fresh(int b) { if (b >= 0 && b < BOSSES && runs[b].gone_at > 0) { runs[b].on = 0; runs[b].gone_at = 0; runs[b].told = -1; } }
static int cost(int boss) { return boss == B_APE || boss == B_JAW ? 60 : 30; }
static void tell_time(int b) { runs[b].next_tell = now_s() + 4; float left = (float)(runs[b].end - now_s()); if (in_room) net_msg(1, 0, "bossclock", "iiii", b, left > 0 ? (int)(left * 100 + .5f) : 0, (int)((now_s() - runs[b].from) * 100 + .5), runs[b].why); }
static void lose(const char *who, int b)
{
    runs[b].end -= cost(b);
    tell_time(b);
    tell("%s died: %s less", who, cost(b) == 60 ? "1 minute" : "30 seconds");
}
static int limit_of(int boss) { return boss == 14 ? 420 : boss >= 16 ? 720 : BOSS_TIME; }       // three parts, and 84 metres to climb
/// gone: for how long he is here already, and why: whether it counts. -1: from a host with an older version.
void records_heard_time(int boss, int left, int gone, int why)
{
    if (host() || boss < 0 || boss >= BOSSES || left < 0 || left > limit_of(boss) * 100 || !runs[boss].on) return;
    runs[boss].end = now_s() + left / 100.;
    if (gone < 0 || gone > 6000000 || why < 0 || why > WEAKENED) return;
    runs[boss].from = now_s() - gone / 100.; runs[boss].synced = 1;      // the same clock for everyone, also for those who came later or missed a message
    runs[boss].why = why; runs[boss].counts = runs[boss].whole = why == FINE;
}
void records_heard_death(const char *who, int boss) { if (boss < 0 || boss >= BOSSES || !runs[boss].on) boss = first(); if (host() && boss >= 0) lose(who, boss); }
static const char *one(int boss) { return boss == 19 ? "The Eren Founding Titan" : boss == 18 ? "The Ymir Founding Titan" : boss == 17 ? "The Rod Reiss Titan" : boss == 16 ? "The Colossal Titan" : boss == 15 ? "The Jaw Titan" : boss == B_EREN ? "The Attack Titan" : boss == B_APE ? "The Beast Titan" : boss == B_RUSK ? "Captain Rusk" : "The boss"; }
/// He got away: something for what was done to him, once.
static void away(int b) { if (runs[b].lost_at && now_s() - runs[b].lost_at < 30) return; runs[b].lost_at = now_s(); pr_lost_boss(b, runs[b].left); }
void records_heard_over(int boss) { if (host() || boss < 0 || boss >= BOSSES) return; tell("The time is over. %s is escaping!", one(boss)); if (runs[boss].on) away(boss); }
static double by_boss = -100;
static int by_which = -1;
/// The boss himself is about to kill me. Only such a death costs time: not titans, falls or anything else.
void records_by_boss(int which) { by_boss = now_s(); by_which = which; }
void records_died(void)
{
    if (now_s() - by_boss > 3) return;
    int b = by_which >= 0 && by_which < BOSSES && runs[by_which].on ? by_which : first();
    if (b < 0 || now_s() - last_death < 4 || now_s() - came_in < 5) return;      // the game reports one death twice at times
    last_death = now_s();
    for (int i = 0; i < BOSSES; i++) runs[i].deaths += runs[i].on;
    if (host()) lose("You", b); else { net_msg(1, 0, "bossdeath", "i", b); tell(cost(b) == 60 ? "1 minute less" : "30 seconds less"); }
}
/// boss -1: an older version, there is only one boss then.
void records_heard(int yes, int b)
{
    if (b < 0) { b = first(); if (b < 0) { for (int i = 0; i < BOSSES; i++) runs[i].told = yes; return; } }
    if (b >= BOSSES) return;
    if (runs[b].on && !host()) { runs[b].counts = runs[b].whole = yes == 1; if (yes == 1) runs[b].why = FINE; else if (runs[b].why == FINE) runs[b].why = NOT_SAID; } else runs[b].told = yes;
}

#include "worldtimes.inc"

static unsigned char here[BOSSES], done[BOSSES];             // done: beaten, but he still lies there
/// The last one: nobody of us died, and it was a world record.
static int clean, a_world;
int records_clean(void) { return clean; }
int records_world(void) { return a_world; }

void records_won(const char *stat)
{
    int boss = 0;
    clean = a_world = 0;
    while (boss < BOSSES && strcmp(boss_stats[boss], stat)) boss++;
    if (boss == BOSSES || !runs[boss].on) return;
    int t = (int)((now_s() - runs[boss].from) * 100 + .5), hard = hard_of(boss), g = runs[boss].group || group(), best = pr_get(key("bt", boss, hard, g));
    runs[boss].on = 0; runs[boss].told = -1; done[boss] = 1;
    frozen = (float)(runs[boss].end - now_s());
    frozen_until = now_s() + 8;
    if (t < 1) t = 1;
    if (t > 5999999) t = 5999999;
    char what[90];
    snprintf(what, sizeof what, "%s%s %s", boss_name(boss), hard ? ", hard:" : ":", as_time(t));
    const char *not_ = !runs[boss].counts ? because[runs[boss].why] : !runs[boss].synced && runs[boss].seen - came_in < 8 && !host() ? "you came later, and the host has an older version" : (runs[boss].seen - runs[boss].from) * 200 > t ? "you were not there for half of the fight" : t < 300 ? "too fast to be true" : 0;
    if (not_) { snprintf(last_, sizeof last_, "%s. It did not count: %s.", what, not_); tell("Time %s. It does not count: %s", as_time(t), not_); return; }
    pr_put(key("bl", boss, hard, g), t);
    clean = !runs[boss].deaths;
    if (!runs[boss].deaths) pr_put(key("bn", boss, hard, g), 1);
    int better = !best || t < best;
    if (better) pr_put(key("bt", boss, hard, g), t);
    int world = w_mine(w_at(boss, hard, g), t, g, imax(runs[boss].people, with_mod()));
    a_world = world;
    snprintf(last_, sizeof last_, "%s, %s. %s%s%s", what, g ? "together" : "alone", world ? "A world record!" : better ? "Your new best!" : "Your best is ", world || better ? "" : as_time(best), world || better ? "" : ".");
    if (world) { char s[60]; snprintf(s, sizeof s, "<color=#FFC83D>WORLD RECORD!</color> %s", as_time(t)); tell_sure(s); sfx_me("flagwin", .8f); return; }
    if (!better) tell("Time %s. Your best is %s", as_time(t), as_time(best)); else if (best) tell("Time %s. New best! It was %s", as_time(t), as_time(best)); else tell("Time %s. Your first time for this one!", as_time(t));
}

void records_tick(void)
{
    w_tick();
    char where[64];
    snprintf(where, sizeof where, "%s%d", map_name(), in_room);
    static int ready;
    if (!ready) { ready = 1; for (int b = 0; b < BOSSES; b++) { runs[b].told = -1; runs[b].whole = 1; runs[b].share = runs[b].left = 1; } }
    if (strcmp(where, room)) { strcpy(room, where); came_in = now_s(); frozen_until = 0; for (int b = 0; b < BOSSES; b++) { runs[b].on = done[b] = 0; runs[b].told = -1; runs[b].gone_at = 0; } }
    frost_list(here);
    for (int b = 0; b < BOSSES; b++) {
        double now = now_s();
        if (!here[b]) {                                      // not at once: he can be away for a moment, and the message that he is beaten can come after it
            done[b] = 0;
            if (runs[b].on && runs[b].gone_at <= 0) runs[b].gone_at = now;
            if (runs[b].on && now - runs[b].gone_at > 4) { runs[b].on = 0; runs[b].told = -1; runs[b].gone_at = 0; }
            continue;
        }
        runs[b].gone_at = 0;
        if (done[b]) continue;
        if (!runs[b].on) {
            runs[b].on = 1; runs[b].from = runs[b].seen = now; runs[b].synced = host(); runs[b].group = 0; runs[b].people = 1; runs[b].deaths = 0; runs[b].end = now + limit_of(b);
            runs[b].counts = host() ? frost_whole() : runs[b].told == 1;
            runs[b].why = host() ? why_now() : runs[b].counts ? FINE : NOT_SAID;
            runs[b].whole = host() ? frost_whole() : runs[b].told != 0;
            runs[b].left = 1;
            if (b < B_APE) boss_left = 1;
            if (host()) { tell_them(b); tell_time(b); }
        }
        if (host() && runs[b].counts && !frost_whole()) spoil(b, why_now());
        if (group()) { runs[b].group = 1; runs[b].people = imax(runs[b].people, with_mod()); }
        runs[b].share = (runs[b].whole ? 1 : .5f) * clamp01((float)(now - runs[b].from) / 40);
        runs[b].left = b >= B_APE ? kit_left[b - B_APE] : boss_left;
        if (!host()) continue;
        if (now > runs[b].next_tell) tell_time(b);
        if (now < runs[b].end) continue;
        tell("The time is over. %s is escaping!", one(b));
        if (in_room) net_msg(1, 0, "bossover", "i", b);
        away(b);
        runs[b].end = now + 5;                               // if it takes a moment
        if (b < B_APE) frost_dismiss(); else frost_dismiss_one(b);
    }
}
