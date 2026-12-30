// The clock for our bosses, on the handle of the sword where the game shows its own: 5 minutes for each boss. Every death of a player with this mod costs 30 seconds, with the
// Beast Titan a whole minute. When the time is over the boss goes away. The host decides, the others hear the time from him. And how long you needed, with your best time for each boss.
// Alone, with others and the hard version each have their own best time. A time only counts from the beginning, with all of its health: not in the boss rush, not with two at once,
// not when the host took health from it, and not when you came in the middle. Guests hear from the host whether it counts. The same as Records.cs of the PC version.
#include "records.h"
#include "beasts.h"
#include "ape.h"
#include "eren.h"
#include "rebels.h"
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
#include <string.h>

const char *const boss_stats[] = { "frost", "mountain", "monkey", "roc", "wyrm", "widow", "kraken", "ember", "golem", "samurai", "ripper", "jack", "rusk", "ape", "eren", "jaw", "colossal" };
static int now_ = -1, deaths, told = -1, counts, late, whole = 1;
static float share_ = 1;
static double lost_at = -100;
float boss_left = 1;
float records_share(void) { return share_; }
static double from, came_in, end_, next_tell, last_death, frozen_until;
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
    if (now_ >= 0) on_handle(text, (float)(end_ - now_s())); else if (now_s() < frozen_until) on_handle(text, frozen);
}
static const char *key(const char *what, int boss, int hard, int group) { static char s[4][28]; static int i; i = (i + 1) % 4; snprintf(s[i], sizeof *s, "%s_%s%s%s", what, boss_stats[boss], hard ? "_h" : "", group ? "_g" : "_s"); return s[i]; }
static const char *as_time(int t) { static char s[4][16]; static int i; i = (i + 1) % 4; snprintf(s[i], sizeof *s, "%d:%02d.%02d", t / 6000, t / 100 % 60, t % 100); return s[i]; }
static int host(void) { return am_host || !in_room; }
static int group(void) { int n = 0; for (int i = 0; i < people_n; i++) n += people[i].has_mod; return in_room && n > 1; }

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

static void tell_them(void) { told = counts; if (in_room) net_msg(1, 0, "bosstime", "i", told); }
void records_spoil(void) { if (now_ < 0 || !counts) return; counts = whole = 0; if (host()) tell_them(); }
static int cost(int boss) { return boss == B_APE ? 60 : 30; }
static int host(void);
static void tell_time(void) { next_tell = now_s() + 4; float left = (float)(end_ - now_s()); if (in_room) net_msg(1, 0, "bossclock", "ii", now_, left > 0 ? (int)(left * 100 + .5f) : 0); }
static void lose(const char *who)
{
    end_ -= cost(now_);
    tell_time();
    tell("%s died: %s less", who, cost(now_) == 60 ? "1 minute" : "30 seconds");
}
static int limit_of(int boss) { return boss == 14 || boss == 16 ? 420 : BOSS_TIME; }       // three parts, and 60 metres to climb
void records_heard_time(int boss, int left) { if (host() || left < 0 || left > limit_of(boss) * 100 || boss != now_) return; end_ = now_s() + left / 100.; }
void records_heard_death(const char *who) { if (host() && now_ >= 0) lose(who); }
static const char *one(int boss) { return boss == 16 ? "The Colossal Titan" : boss == 15 ? "The Jaw Titan" : boss == B_EREN ? "The Attack Titan" : boss == B_APE ? "The Beast Titan" : boss == B_RUSK ? "Captain Rusk" : "The boss"; }
/// He got away: something for what was done to him, once.
static void away(void) { if (now_s() - lost_at < 30) return; lost_at = now_s(); pr_lost_boss(now_, boss_left); }
void records_heard_over(int boss) { if (host() || boss < 0 || boss >= BOSSES) return; tell("The time is over. %s is escaping!", one(boss)); if (boss == now_) away(); }
static double by_boss = -100;
/// The boss himself is about to kill me. Only such a death costs time: not titans, falls or anything else.
void records_by_boss(void) { by_boss = now_s(); }
void records_died(void)
{
    if (now_s() - by_boss > 3) return;
    if (now_ < 0 || now_s() - last_death < 4 || now_s() - came_in < 5) return;      // the game reports one death twice at times
    last_death = now_s();
    deaths++;
    if (host()) lose("You"); else { net_msg(1, 0, "bossdeath", ""); tell(cost(now_) == 60 ? "1 minute less" : "30 seconds less"); }
}
void records_heard(int yes) { if (now_ >= 0 && !host()) { counts = yes == 1 && !late; whole = yes == 1; } else told = yes; }

void records_won(const char *stat)
{
    int boss = 0;
    while (boss < BOSSES && strcmp(boss_stats[boss], stat)) boss++;
    if (boss == BOSSES || boss != now_) return;
    int t = (int)((now_s() - from) * 100 + .5), hard = bosses_hard(), g = group(), best = pr_get(key("bt", boss, hard, g));
    now_ = -1;
    frozen = (float)(end_ - now_s());
    frozen_until = now_s() + 8;
    if (t < 1) t = 1;
    if (t > 5999999) t = 5999999;
    if (!counts || t < 300) return;
    pr_put(key("bl", boss, hard, g), t);
    if (!deaths) pr_put(key("bn", boss, hard, g), 1);
    int better = !best || t < best;
    if (better) pr_put(key("bt", boss, hard, g), t);
    if (!better) tell("Time %s. Your best is %s", as_time(t), as_time(best)); else if (best) tell("Time %s. New best! It was %s", as_time(t), as_time(best)); else tell("Time %s. Your first time for this one!", as_time(t));
}

void records_tick(void)
{
    char where[64];
    snprintf(where, sizeof where, "%s%d", map_name(), in_room);
    if (strcmp(where, room)) { strcpy(room, where); came_in = now_s(); now_ = told = -1; frozen_until = 0; }
    int here = frost_which();
    if (here != now_) {
        now_ = here;
        if (here >= 0) {
            from = now_s(); deaths = 0; end_ = from + limit_of(now_);
            late = !host() && now_s() - came_in < 8;         // it was there before me
            counts = !late && (host() ? frost_whole() : told == 1);
            whole = host() ? frost_whole() : told != 0;
            boss_left = 1;
            if (host()) { tell_them(); tell_time(); }
        } else told = -1;
    }
    if (now_ >= 0 && host() && counts && !frost_whole()) records_spoil();
    if (now_ >= 0) { float t = (float)(now_s() - from) / 40; share_ = (whole ? 1 : .5f) * (t < 0 ? 0 : t > 1 ? 1 : t); }
    if (now_ < 0 || !host()) return;
    if (now_s() > next_tell) tell_time();
    if (now_s() < end_) return;
    tell("The time is over. %s is escaping!", one(now_));
    if (in_room) net_msg(1, 0, "bossover", "i", now_);
    away();
    end_ = now_s() + 5;                                      // if it takes a moment
    frost_dismiss();
}
