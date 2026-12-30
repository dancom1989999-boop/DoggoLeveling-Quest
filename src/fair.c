// Keeps unfair kills off the leaderboards.
//
// A kill does not count there while your fighting perks are on, or when the boomerang or a thunder spear made it (or was
// just fired). All other kills count as normal. The leaderboard gets kills in two ways, and both are handled:
//   - Treyo's LeaderboardRedirector counts every call of Scoring.UpdateKills. For an unfair kill it is not called at all.
//   - The game sends your lifetime total. Unfair kills never get into it: not into the saved number, the rank, the streaks or
//     the achievements. Up to 1.61 they did and were only taken off before it was sent: those are still remembered (lb_held).
// Kill streaks and clear times can't be split, so once you have used such help they are never sent.
//
// If something here can't do its work, the weapons and the fighting perks stay off. Each of them asks for itself: take this out, switch
// it off or change its answers, and they stop. It also watches the game's own total: if that goes up when it must not, somebody got past
// it, and then they stay off until the game is started again (watch).
#include "games.h"
#include "fair.h"
#include "hooks.h"
#include "il2.h"
#include "players.h"
#include "progress.h"
#include <ctype.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

static void *k_scoring, *k_mongo, *k_lb[4];
static int ready, skipping, throwing;
static void *seen_board;                                     // where the game counts, from the last kill
static double until;
static char reason[48], problem[96] = "it is not ready yet";
static void (**past_leaderboard)(void *, void *);           // the game's own function, behind the leaderboard mod

int fair_ready(void) { return ready; }
const char *fair_why(void) { return problem; }
void fair_throwing(int on) { throwing = on; }

static void mark(const char *why, double seconds)
{
    if (!pr_get("lb_used")) pr_put("lb_used", 1);
    if (now_s() + seconds < until) return;
    until = now_s() + seconds;
    snprintf(reason, sizeof reason, "%s", why);
}

static int perks_on(void) { return pr_fight_on() && pr_fight_levels() > 0; }
static int perks_wanted(void) { return !pr_get("off_perks") && pr_fight_levels() > 0; }
static int fair(void) { return !perks_on() && !throwing && now_s() >= until; }
int fair_counts(void) { return !ready || (!throwing && now_s() >= until && !(perks_wanted() && !mods_locked())); }

void fair_shot(const char *what)
{
    static int told[2];
    int i = strstr(what, "spear") != 0;
    char s[64];
    snprintf(s, sizeof s, "%s was used", what);
    mark(s, 10);
    if (!told[i]++) tell("Careful: kills with %s don't count for the leaderboard", what);
}

void fair_helped(void) { mark("another player refilled you", 10); }

static void broken(const char *why)
{
    if (!ready) return;
    ready = 0;
    snprintf(problem, sizeof problem, "the leaderboard protection was changed");
    say("fair play: %s", why);
    tell("The leaderboard protection was changed. Perks and weapons are off until you start the game again");
}
/// The game's own total must not go up while perks are on.
static void watch(void)
{
    static void *f_total, *f_board, *board;
    static int looked;
    static double next, from;
    static float total = -1;
    double t = now_s();
    if (!ready) return;
    if (!perks_on()) { from = 0; total = -1; return; }
    if (!from) from = t;
    if (t < next) return;
    next = t + 1;
    if (fair() || fair_counts()) { broken("unfair kills would count"); return; }
    if (!looked++) { f_total = il2_field(k_scoring, "totalKills"); f_board = il2_field(k_scoring, "kills"); }
    if (!f_total || !f_board) return;
    void *now = seen_board;
    float n = 0;
    if (!il2_alive(now)) { total = -1; return; }
    il2_get(now, f_total, &n);
    if (now == board && total > 0 && n > total && n < total + 50 && t - from > 3) {
        pr_put("lb_held", pr_get("lb_held") + (int)(n - total + .5f));      // those never get there either
        broken("the game counted kills that don't count");
    }
    board = now;
    total = n;
}

void fair_tick(void)
{
    static double since;
    static int told;
    watch();
    if (games_unfair()) mark("a game is on", 5);
    if (!perks_on()) return;
    mark("perks were on", 30);
    if (!since) since = now_s();
    if (!told && now_s() - since > 10) { told = 1; tell("%s", PERK_WARNING); }       // after the game's own messages
}

const char *fair_status(void)
{
    static char s[96];
    if (perks_on()) return "off, fighting perks are on";
    double left = until - now_s();
    if (left <= 0) return "your kills count";
    snprintf(s, sizeof s, "off for %d s, %s", (int)left + 1, reason);
    return s;
}

// ---- hooks ----

static void (*old_kills)(void *, void *);
static void on_kills(void *self, void *m)
{
    seen_board = self;
    if (fair()) { old_kills(self, m); return; }
    static void *f_kills, *f_text, *f_now, *m_more, *m_text;
    static int looked;
    if (!looked++) {
        f_kills = il2_field(k_scoring, "kills"); f_text = il2_field(k_scoring, "killsText"); f_now = il2_field(k_scoring, "currentTitans");
        m_more = il2_method(k_scoring, "SpawnNewTitan", 0, 0); m_text = il2_method(il2_class("TMPro", "TMP_Text"), "set_text", 1, "String");
    }
    if (f_kills && f_now && m_more) {                        // what is left of it: the number on the screen of this level, and the next titan
        float n = 0;
        int there = il2_int(self, f_now) - 1;
        char s[40];
        il2_get(self, f_kills, &n);
        n++;
        il2_set(self, f_kills, &n);
        il2_set(self, f_now, &there);
        snprintf(s, sizeof s, "Kills: %.0f", n);
        void *text = f_text ? il2_ref(self, f_text) : 0, *a[] = { il2_str(s) };
        if (il2_alive(text) && m_text) il2_call(m_text, text, a);
        il2_call(m_more, self, 0);
        return;
    }
    // another version of the game: the old way
    pr_put("lb_held", pr_get("lb_held") + 1);
    skipping = 1;
    (past_leaderboard && *past_leaderboard ? *past_leaderboard : old_kills)(self, m);
    skipping = 0;
}

static void (*old_total)(void *, int, void *, void *);
static void on_total(void *self, int total, void *regiment, void *m)
{
    if (skipping) return;
    total -= pr_get("lb_held");
    old_total(self, total < 0 ? 0 : total, regiment, m);
}

// (string name, float value). The value only passes through, as the number it is stored as.
#define STREAK(n) \
    static void (*old_streak##n)(void *, uint32_t, void *); \
    static void on_streak##n(void *name, uint32_t value, void *m) { if (!pr_get("lb_used") && !pr_get("lb_held")) old_streak##n(name, value, m); }
STREAK(0) STREAK(1) STREAK(2) STREAK(3)

void fair_init(void)
{
    static const char *const lb[] = { "Highscores", "TitanClearLB", "DummyClearLB", "HardcoreKillstreakLBFetch" };
    k_scoring = il2_class("", "Scoring");
    k_mongo = il2_class("", "LeaderboardMongoDB");
    for (int i = 0; i < 4; i++) k_lb[i] = il2_class("", lb[i]);
}

static int same(const char *a, const char *b, int n) { while (n--) if (tolower((unsigned char)*a++) != *b++) return 0; return 1; }

/// The file of a loaded leaderboard mod, if there is one.
static int find_leaderboard(char *path, int size)
{
    char line[512];
    FILE *f = fopen("/proc/self/maps", "r");
    int found = 0;
    while (f && !found && fgets(line, sizeof line, f)) {
        char *p = strchr(line, '/'), *file = p ? strrchr(p, '/') : 0;
        if (!file) continue;
        p[strcspn(p, "\n")] = 0;
        for (char *c = file; *c && !found; c++) found = strlen(c) >= 11 && same(c, "leaderboard", 11);
        if (found) snprintf(path, size, "%s", p);
    }
    if (f) fclose(f);
    return found;
}

/// After every mod is loaded, so these hooks come before the leaderboard mod's.
void fair_start(void)
{
    char path[300];
    if (find_leaderboard(path, sizeof path)) {
        void *lib = dlopen(path, RTLD_NOW | RTLD_NOLOAD);
        if (!lib) lib = dlopen(strrchr(path, '/') + 1, RTLD_NOW | RTLD_NOLOAD);
        if (lib) *(void **)&past_leaderboard = dlsym(lib, "LBR_UpdateKills");
        if (!past_leaderboard || !*past_leaderboard) {
            snprintf(problem, sizeof problem, "this version of the leaderboard mod counts in another way");
            say("fair play: %s (%s)", problem, path);
            return;
        }
        say("fair play: unfair kills go past %s", strrchr(path, '/') + 1);
    }
    static void *const mine[] = { on_streak0, on_streak1, on_streak2, on_streak3 };
    static void *const old[] = { &old_streak0, &old_streak1, &old_streak2, &old_streak3 };
    static const char *const add[] = { "AddNewHighscore", "AddNewHighscore", "AddNewHighscore", "AddNewHardcoreKillstreak" };
    int ok = hook(k_scoring, "UpdateKills", 0, on_kills, &old_kills);
    ok &= hook(k_mongo, "UpdatePlayer", 2, on_total, &old_total);
    for (int i = 0; i < 4; i++) ok &= hook(k_lb[i], add[i], 2, mine[i], old[i]);
    if (!ok) { snprintf(problem, sizeof problem, "the game's score code could not be reached"); say("fair play: %s", problem); return; }
    ready = 1;
    problem[0] = 0;
}
