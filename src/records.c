// How long you need for each boss, and your best time. The clock starts when the boss is there and stops when it is beaten; it goes on when you die, but the deaths are counted.
// Alone, with others and the hard version each have their own best time. A time only counts from the beginning, with all of its health: not in the boss rush, not with two at once,
// not when the host took health from it, and not when you came in the middle. Guests hear from the host whether it counts. The same as Records.cs of the PC version.
#include "records.h"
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

const char *const boss_stats[] = { "frost", "mountain", "monkey", "roc", "wyrm", "widow", "kraken", "ember", "golem", "samurai", "ripper", "jack", "rusk", "ape" };
static int now_ = -1, deaths, told = -1, counts, late;
static double from, shown_until, next_text, came_in;
static char room[64], last[160];
static uint32_t line;

int  records_shown(void) { return pr_get("off_clock") != 1; }
void records_switch(void) { pr_put("off_clock", records_shown()); }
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
void records_spoil(void) { if (now_ < 0 || !counts) return; counts = 0; if (host()) tell_them(); }
void records_died(void) { if (now_ >= 0) deaths++; }
void records_heard(int yes) { if (now_ >= 0 && !host()) counts = yes == 1 && !late; else told = yes; }

void records_won(const char *stat)
{
    int boss = 0;
    while (boss < BOSSES && strcmp(boss_stats[boss], stat)) boss++;
    if (boss == BOSSES || boss != now_) return;
    int t = (int)((now_s() - from) * 100 + .5), hard = bosses_hard(), g = group(), best = pr_get(key("bt", boss, hard, g));
    now_ = -1;
    shown_until = now_s() + 12;
    if (t < 1) t = 1;
    if (t > 5999999) t = 5999999;
    if (!counts || t < 300) { snprintf(last, sizeof last, "%s\n<size=70%%><color=#9AA4B2>doesn't count%s", as_time(t), late ? ": you came later" : ""); if (line) sign_text(line, last); return; }
    pr_put(key("bl", boss, hard, g), t);
    if (!deaths) pr_put(key("bn", boss, hard, g), 1);
    int better = !best || t < best;
    if (better) pr_put(key("bt", boss, hard, g), t);
    char d[24] = "no deaths";
    if (deaths) snprintf(d, sizeof d, "%d death%s", deaths, deaths > 1 ? "s" : "");
    snprintf(last, sizeof last, "%s\n<size=70%%>%s%s  %s", as_time(t), better ? "<color=#FFC83D>new best!" : "<color=#9AA4B2>best ", better ? "" : as_time(best), d);
    if (line) sign_text(line, last);
    if (!better) tell("Time %s. Your best is %s", as_time(t), as_time(best)); else if (best) tell("Time %s. New best! It was %s", as_time(t), as_time(best)); else tell("Time %s. Your first time for this one!", as_time(t));
}

static void show(void)
{
    V3 me;
    Q4 turn;
    if (!records_shown() || (now_ < 0 && now_s() >= shown_until) || !my_eyes(&me, &turn)) { if (line) { sign_gone(line); line = 0; } return; }
    if (line && !il2_alive(il2_held(line))) { il2_drop(line); line = 0; }
    if (!line) { if (!(line = sign("DoggoLeveling_Clock", me, 0, .34f))) return; next_text = 0; if (now_ < 0) sign_text(line, last); }
    V3 at = vadd(me, qrot(turn, (V3){ -.02f, -.30f, .9f }));
    game_place(il2_held(line) ? game_transform(il2_held(line)) : 0, at, turn);
    if (now_ < 0 || now_s() < next_text) return;
    next_text = now_s() + .1;
    char s[200];
    int t = (int)((now_s() - from) * 100), best = pr_get(key("bt", now_, bosses_hard(), group())), n;
    n = snprintf(s, sizeof s, "<color=%s>%d:%02d.%d</color>", !counts ? "#9AA4B2" : !best || t < best ? "#FFFFFF" : "#FF7A6B", t / 6000, t / 100 % 60, t / 10 % 10);
    if (!counts) snprintf(s + n, sizeof s - n, "  <size=70%%><color=#9AA4B2>no record</color></size>"); else if (best) snprintf(s + n, sizeof s - n, "  <size=70%%><color=#FFC83D>best %s</color></size>", as_time(best));
    sign_text(line, s);
}

void records_tick(void)
{
    char where[64];
    snprintf(where, sizeof where, "%s%d", map_name(), in_room);
    if (strcmp(where, room)) { strcpy(room, where); came_in = now_s(); now_ = told = -1; shown_until = 0; }
    int here = frost_which();
    if (here != now_) {
        now_ = here;
        if (here >= 0) {
            from = now_s(); deaths = 0;
            late = !host() && now_s() - came_in < 8;         // it was there before me
            counts = !late && (host() ? frost_whole() : told == 1);
            if (host()) tell_them();
        } else told = -1;
    }
    if (now_ >= 0 && host() && counts && !frost_whole()) records_spoil();
    show();
}
