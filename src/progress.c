#include "elo.h"
#include "records.h"
#include "progress.h"
#include "smile.h"
#include "rooms.h"
#include "admin.h"
#include "wear.h"
#include "extra.h"
#include "fair.h"
#include "frost.h"
#include "games.h"
#include "players.h"
#include "help.h"
#include "gamesave.h"
#include "world.h"
#include "il2.h"
#include "models.h"
#include "pets.h"
#include "skins.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

const Award awards[] = {
#include "awards.inc"
};
const int award_count = sizeof(awards) / sizeof(awards[0]);
const char *const groups[] = { "Titans", "Strange ones", "Bosses", "Skill", "Style", "Games", "Ranked race", "Weapons and pets", "Level and coins", "Every day" };

typedef struct { int key; const char *id, *text; int goals[5], count; } Challenge;
static const Challenge challenges[] = {
#include "challenges.inc"
};
#define CHALLENGES ((int)(sizeof(challenges) / sizeof(challenges[0])))

const char *const perk_groups[] = { "Fighting", "Rewards" };
// The first ones help you fight, so while they are on your kills are kept off the leaderboard (fair.c).
const PerkInfo perks[PERKS] = {
    { "run", "Swift Feet", "+4% run speed per level" },
    { "jump", "Strong Legs", "+15% jump height per level" },
    { "rush", "Adrenaline", "+5% run speed per level for 8 seconds after a kill" },
    { "reel", "Fast Cables", "+6% speed per level while your hooks pull you" },
    { "range", "Long Cables", "+10% hook range per level" },
    { "dash", "Quick Dash", "10% less wait between air dashes per level" },
    { "gas", "Gas Saver", "Your gas slowly refills, faster per level" },
    { "killgas", "Second Wind", "A kill gives back 3% gas per level" },
    { "blade", "Whetstone", "Your blades slowly repair, faster per level" },
    { "killblade", "Keen Edge", "10% chance per level that a kill repairs your blades a bit" },
    { "boomwait", "Quick Hands", "Throw the boomerang again 0.3 seconds sooner per level" },
    { "boomfar", "Strong Arm", "+10% boomerang distance per level" },
    { "boomwide", "Wide Blade", "+10% wider boomerang cut per level" },
    { "xp", "Fast Learner", "+5% XP per level" },
    { "coins", "Greedy", "+5% coins per level" },
    { "lucky", "Lucky Cut", "5% chance per level of 40 extra coins from a kill" },
    { "bounty", "Bounty", "+10% coins and XP per level from every boss" },
    { "tasks", "Go-Getter", "+10% coins and XP per level from challenges and quests" },
    { "cheap", "Haggler", "New challenges cost 20 coins less per level" },
    { "combo", "Combo Keeper", "+2 seconds per level to keep a combo going" },
};

static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }

// ---- the numbers ----

#define SLOTS 4096                       // always far from full
typedef struct { char k[40]; int v; } Slot;
static Slot table[SLOTS];
static int used, dirty;
static char file[256], dir[200];
const char *pr_folder(void) { return dir; }
static double next_save;

static Slot *find(const char *k, int make)
{
    unsigned h = 2166136261u;
    for (const char *p = k; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
    for (int i = 0; i < SLOTS; i++) {
        Slot *s = &table[(h + i) % SLOTS];
        if (s->k[0]) { if (!strcmp(s->k, k)) return s; continue; }
        if (!make || used > SLOTS * 3 / 4 || strlen(k) >= sizeof(s->k)) return 0;
        used++;
        strcpy(s->k, k);
        return s;
    }
    return 0;
}

int pr_get(const char *k) { Slot *s = find(k, 0); return s ? s->v : 0; }
static int has(const char *k) { return find(k, 0) != 0; }
static void set(const char *k, int v) { Slot *s = find(k, 1); if (s) { s->v = v; dirty = 1; } }
static void add(const char *k, int v) { set(k, pr_get(k) + v); }
static void best(const char *k, int v) { if (v > pr_get(k)) set(k, v); }
static int get2(const char *a, const char *b) { char k[80]; snprintf(k, sizeof k, "%s%s", a, b); return pr_get(k); }
static void set2(const char *a, const char *b, int v) { char k[80]; snprintf(k, sizeof k, "%s%s", a, b); set(k, v); }
static int geti(const char *a, int i) { char k[40]; snprintf(k, sizeof k, "%s%d", a, i); return pr_get(k); }
static void seti(const char *a, int i, int v) { char k[40]; snprintf(k, sizeof k, "%s%d", a, i); set(k, v); }

int pr_from(int level) { return 50 * (level - 1) * (level - 1); }
int pr_level(void)
{
    int xp = pr_get("xp"), l = 1;
    while (l < 6000 && pr_from(l + 1) <= xp) l++;
    return l;
}
const char *pr_title(void)
{
    static const char *const t[] = { "Recruit", "Cadet", "Scout", "Veteran", "Elite", "Captain", "Legend" };
    static const int from[] = { 1, 5, 10, 20, 35, 50, 75 };
    int l = pr_level(), i = 6;
    while (i > 0 && l < from[i]) i--;
    return t[i];
}

static int perk(const char *id) { return imin(MAXPERK, get2("perk_", id)); }
/// A fighting perk's level right now: 0 while they are switched off.
int pr_perk(const char *id) { return pr_fight_on() && !elo_mine() && !fair_counts() ? perk(id) : 0; }          // only while the kills made with it don't count for the leaderboard
int pr_fight_wanted(void) { return !pr_get("off_perks") && fair_ready(); }
int pr_fight_on(void) { return pr_fight_wanted() && !mods_locked(); }
/// A reward perk's level right now: 0 while somebody here has no mod.
static int live(const char *id) { return mods_locked() ? 0 : perk(id); }
int pr_fight_levels(void) { int c = 0; for (int i = 0; i < FIGHT; i++) c += pr_owned(i); return c; }
void pr_set_fight(int on) { set("off_perks", !on); }
void pr_put(const char *k, int v) { set(k, v); }
int pr_owned(int p) { return perk(perks[p].id); }
static int perk_levels(void) { int c = 0; for (int i = 0; i < PERKS; i++) c += pr_owned(i); return c; }
static int perks_at(int level) { int c = 0; for (int i = 0; i < PERKS; i++) c += pr_owned(i) >= level; return c; }
int pr_needs(int p) { int need = worth_perk_needs(pr_owned(p) + 1); return pr_level() >= need ? 0 : need; }
/// What this level gives back: what it cost when you bought it. Before 1.90.0 that was 100 for the first, 200 for the second, and so on.
static int back(int p, int level) { return level <= get2("was_", perks[p].id) ? 100 * level : worth_perk(level); }
/// 10% more for each level of this perk.
static int more(int pay, const char *id) { return pay * (10 + live(id)) / 10; }

int pr_messages(void) { return !pr_get("off_messages"); }
void pr_set_messages(int on) { set("off_messages", !on); }
#define TELL(...) do { if (pr_messages()) tell(__VA_ARGS__); } while (0)

// ---- coins ----

static void pay(int coins) { add("coins", coins); add("earned", coins); best("best_coins", pr_get("coins")); }
static void refund(int coins) { add("coins", coins); set("spent", imax(0, pr_get("spent") - coins)); }

/// XP, and the coins for every new level.
static void gain(int xp, int quiet)
{
    int before = pr_level(), coins = 0, open = 0;
    add("xp", xp);
    int now = pr_level();
    for (int l = before + 1; l <= now; l++) { coins += worth_level(l); if (worth_perks_open(l) > open) open = worth_perks_open(l); }
    if (now <= before) return;
    pay(coins);
    if (quiet) return;
    if (open) TELL("Level %d! +%s coins. Perks can go up to level %d now", now, num(coins), open); else TELL("Level %d! +%s coins", now, num(coins));
}

/// The same number of coins and XP, each with its own bonus. extra: coins on top.
static void earn(int much, int extra, int *coins, int *xp)
{
    *xp = (int)rintf(much * (1.f + .05f * live("xp") + .1f * prestige()));
    add("cents", (much + extra) * (100 + 5 * live("coins") + 10 * prestige() + (skill(S_COINS) >= NODES ? 10 : 0)));          // whole coins only, the rest waits here
    *coins = pr_get("cents") / 100;
    set("cents", pr_get("cents") % 100);
    pay(*coins);
    gain(*xp, 0);
}
static void check_awards(int show);
const char *pr_give(int much, int extra)
{
    static char s[2][64];
    static int k;
    int coins, xp;
    earn(much, extra, &coins, &xp);
    check_awards(1);
    char *t = s[k ^= 1];
    if (coins == xp) snprintf(t, sizeof *s, "+%s coins and XP", num(coins)); else snprintf(t, sizeof *s, "+%s coins, +%s XP", num(coins), num(xp));
    return t;
}

int pr_spend(int cost)
{
    if (pr_get("coins") < cost) { note("Costs %s coins, you have %s", num(cost), num(pr_get("coins"))); return 0; }
    add("coins", -cost);
    add("spent", cost);
    return 1;
}

// ---- awards ----

int pr_award_got(const Award *a) { return get2("got_", a->id) == 1; }
/// There are half as many awards since 2.5.0. Who had a pet for 40, 80, 120 or 160 of the old ones keeps it. Once.
void pr_keep_pets(void)
{
    static const char *const pet[] = { "own_pet_goldpup", "own_pet_ghost", "own_pet_stardragon", "own_pet_golddragon" };
    if (pr_get("pets_kept")) return;
    int c = 0;
    for (int i = 0; i < SLOTS; i++) c += table[i].v == 1 && !strncmp(table[i].k, "got_", 4);
    for (int i = 0; i < 4; i++) if (c >= 40 * (i + 1)) set(pet[i], 1);
    set("pets_kept", 1);
}
int pr_awards_got(void) { int c = 0; for (int i = 0; i < award_count; i++) c += pr_award_got(&awards[i]); return c; }
int pr_award_goal(const Award *a) { return a->goal ? a->goal : award_count - 1; }
int pr_award_value(const Award *a)
{
    switch (a->what) {
        case V_LEVEL: return pr_level();
        case V_KINDS: case V_HARDS: { int c = 0; for (int i = 0; i < BOSSES; i++) c += (a->what == V_KINDS ? pr_get(boss_stats[i]) : get2("hard_", boss_stats[i])) > 0; return c; }
        case V_PERKLEVELS: return perk_levels();
        case V_PERKSAT1: return perks_at(1);
        case V_PERKSAT5: return perks_at(MAXPERK);
        case V_GOT: return pr_awards_got();
        case V_PETS: { int c = 0; for (int i = 0; i < PETS; i++) c += get2("own_pet_", models[i].id) == 1; return c; }
        case V_SKINS: { int c = 0; for (int i = 0; i < skin_count; i++) c += !skin_reward(i) && get2("own_", skins[i].id) == 1; return c; }
    }
    return pr_get(a->stat);
}

static int reward(const Award *a, int quiet)
{
    if (get2("paid_", a->id) == 1) return 0;                    // never twice
    set2("paid_", a->id, 1);
    pay(a->coins);
    gain(a->coins, quiet);
    return a->coins;
}

static void check_awards(int show)
{
    int sum = 0, count = 0;
    const char *names[3];
    for (int i = 0; i < award_count; i++) {
        const Award *a = &awards[i];
        if (pr_award_got(a) || pr_award_value(a) < pr_award_goal(a) || get2("off_", a->id) == 1) continue;
        set2("got_", a->id, 1);
        sum += reward(a, !show);
        if (count < 3) names[count] = a->name;
        count++;
    }
    if (!count || !show || !pr_messages()) return;
    int one = count > 3 ? 2 : count;
    for (int i = 0; i < one; i++) award_popup(names[i]);
    if (count > one) { char t[40]; snprintf(t, sizeof t, "%d more awards", count - one); award_popup(t); }
    if (sum > 0) tell("+%s coins and XP", num(sum));
}

// ---- challenges: three at a time, new ones at midnight and at noon, or right away for coins ----

static struct tm local(void) { time_t t = time(0); struct tm r; localtime_r(&t, &r); return r; }

/// Days since 1 January 2020 in your own time zone, as in the PC mod.
static int today(void)
{
    struct tm t = local();
    int y = t.tm_year + 1900, m = t.tm_mon + 1, d = t.tm_mday;
    if (m < 3) { y--; m += 12; }
    int days = 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d - 1;
    return days - 737730;
}
int pr_today(void) { return today(); }
static int period(void) { return today() * 2 + (local().tm_hour >= 12); }

void pr_time_left(char *out, int size)
{
    struct tm t = local();
    int m = (t.tm_hour >= 12 ? 24 : 12) * 60 - (t.tm_hour * 60 + t.tm_min);
    if (m >= 60) snprintf(out, size, "%dh %dm", m / 60, m % 60); else snprintf(out, size, "%dm", m);
}

static const Challenge *at(int slot)
{
    int key = geti("pick", slot);
    for (int i = 0; i < CHALLENGES; i++) if (challenges[i].key == key) return &challenges[i];
    return 0;
}

static int random_below(int n) { return (int)(rand() / (RAND_MAX + 1.0) * n); }

static void deal(void)
{
    const Challenge *from[CHALLENGES], *old[3] = { at(0), at(1), at(2) };
    int n = 0;
    for (int i = 0; i < CHALLENGES; i++)
        if ((strcmp(challenges[i].id, "boom") || pr_get("own_boomerang")) && (strcmp(challenges[i].id, "spear") || pr_get("own_spear"))
            && &challenges[i] != old[0] && &challenges[i] != old[1] && &challenges[i] != old[2]) from[n++] = &challenges[i];
    for (int i = 0; i < 3; i++) {
        int r = random_below(n);
        const Challenge *c = from[r];
        from[r] = from[--n];
        seti("pick", i, c->key);
        seti("goal", i, c->goals[random_below(c->count)]);
        seti("task", i, 0);
        seti("done", i, 0);
    }
}

static void fresh(void)
{
    if (pr_get("period") == period() && at(0) && at(1) && at(2)) return;
    deal();
    set("period", period());
}

int pr_refresh_cost(void) { return W_SWAP - 20 * live("cheap"); }
/// What this challenge pays.
int pr_task_pay(int slot)
{
    fresh();
    const Challenge *c = at(slot);
    int g = geti("goal", slot), i = 0;
    while (i < c->count && c->goals[i] != g) i++;
    return more(worth_challenge(i == c->count ? c->count / 2 : i, c->count), "tasks");
}
int pr_quest_pay(int week) { return more(week ? W_WEEKLY : W_QUEST, "tasks"); }

void pr_refresh(void)
{
    fresh();
    if (!pr_spend(pr_refresh_cost())) return;
    deal();
    add("refreshes", 1);
    note("Three new challenges");
    check_awards(1);
}

static void move_task(const char *what, int value, int adds)
{
    fresh();
    for (int i = 0; i < 3; i++) {
        if (strcmp(at(i)->id, what) || geti("done", i) == 1) continue;
        int old = geti("task", i), v = adds ? old + value : imax(old, value);
        if (v != old) seti("task", i, v);
        if (v < geti("goal", i)) continue;
        seti("done", i, 1);
        add("challenges", 1);
        TELL("Challenge done! %s", pr_give(pr_task_pay(i), 0));
        if (geti("done", 0) + geti("done", 1) + geti("done", 2) < 3) continue;
        add("sweeps", 1);
        TELL("All three challenges done! %s", pr_give(more(W_SWEEP, "tasks"), 0));
    }
}
static void task(const char *id, int v) { move_task(id, v, 1); }
static void task_best(const char *id, int v) { move_task(id, v, 0); }

void pr_task(int slot, char *text, int size, int *have, int *goal, int *done)
{
    fresh();
    int g = geti("goal", slot), n = 0;
    for (const char *p = at(slot)->text; *p && n < size - 12;) {
        if (!strncmp(p, "{0}", 3)) { n += snprintf(text + n, size - n, "%d", g); p += 3; }
        else text[n++] = *p++;
    }
    text[n] = 0;
    *goal = g;
    *done = geti("done", slot) == 1;
    *have = *done ? g : imin(g, geti("task", slot));
}

// ---- things that happen ----

static int combo, recent_at, recent_n, stairs, heavy, odd, force_was;
static double died_at = -100, life_from = -100;
static double rush_ends, combo_ends, last_kill = -100, kill_before = -100, recent[256];

static void count(const char *stat) { add(stat, 1); task(stat, 1); }
static int mix(const char *a, const char *b, const char *c) { return imin(pr_get(a), imin(pr_get(b), pr_get(c))); }

void pr_kill(const KillInfo *k)
{
    count("kills");
    games_my_kill();
    elo_kill(k->thrown != 0);
    count(k->solo ? "solo" : "online");
    if (k->thrown) count(k->thrown);                           // "boom" or "spear"
    count(k->crawler ? "crawlers" : k->abnormal ? "abnormals" : "normals");

    add("life", 1);
    best("best_life", pr_get("life"));
    task_best("life", pr_get("life"));
    const char *kind = k->crawler ? "life_cr" : k->abnormal ? "life_ab" : "life_no";
    add(kind, 1);
    task_best(kind, pr_get(kind));
    int m = mix("life_cr", "life_ab", "life_no");
    task_best("mix", m);
    char b[24];
    snprintf(b, sizeof b, "best_%s", kind);
    best(b, pr_get(kind));
    best("best_mix", m);

    if (k->force >= 0 && k->force < 50000) {                   // not with an instant kill mod
        int f = imin(k->force, TOPFORCE);
        best("best_force", f);
        task_best("force", f);
        if (f >= 600) { add("hard_kills", 1); task("hard", 1); }
        if (f >= 1000) task("heavy", 1);
        if (f >= 1200) add("huge", 1);
    }

    // for the awards: how one kill follows the other
    double now = now_s();
    if (!k->thrown && k->force >= 0 && k->force < 50000) {
        int f = imin(k->force, TOPFORCE);
        stairs = f > force_was ? stairs + 1 : 1; force_was = f; best("best_stairs", stairs);
        heavy = f >= 1000 ? heavy + 1 : 0; best("best_heavy", heavy);
        if (f == 777) add("sevens", 1);
        if (f > 0 && f < 150) add("feather", 1);
    }
    odd = k->abnormal ? odd + 1 : 0; best("best_odd", odd);
    if (now - died_at < 15) { died_at = -100; add("revenge", 1); }
    if (pr_get("life") == 1) life_from = now;
    if (now - life_from <= 60) best("best_start", pr_get("life"));
    if (now - last_kill <= 3) count("doubles");
    if (now - last_kill <= 5 && now - kill_before <= 5) add("triples", 1);
    kill_before = last_kill;
    last_kill = now;
    recent[recent_at] = now;                                    // the kills of the last 2 minutes
    recent_at = (recent_at + 1) % 256;
    if (recent_n < 256) recent_n++;
    while (recent_n > 0 && now - recent[(recent_at - recent_n + 256) % 256] > 120) recent_n--;
    best("best_rush", recent_n);
    task_best("rush", recent_n);
    combo = now < combo_ends ? combo + 1 : 1;
    combo_ends = now + 10 + 2 * live("combo");
    best("best_combo", combo);
    task_best("combo", combo);

    int much = (k->crawler ? W_CRAWLER : k->abnormal ? W_ABNORMAL : W_TITAN) + (k->force >= 600 && k->force < 50000 ? W_HARD : 0) + imin(combo - 1, W_ROW), got[2];
    if (k->smile) { much *= SMILE_TIMES; count("smile"); }
    task("xp", much);
    earn(much, 0, &got[0], &got[1]);

    if (k->hooked) add("hooked", 1);
    if (k->dry) add("dry", 1);
    if (k->worn) add("worn", 1);
    int hour = local().tm_hour;
    if (hour < 5) add("night", 1); else if (hour < 8) add("early", 1);
    int day = today(), last = pr_get("last_day");
    if (last != day) {
        set("last_day", day);
        add("days", 1);
        set("streak", last == day - 1 ? pr_get("streak") + 1 : 1);
        best("best_streak", pr_get("streak"));
        set("day_kills", 0);
        set("day_maps", 0);
    }
    static const char *const tour[] = { "Training", "Shiganshina", "Utgard", "TitanForest", "CrystalCaves" };
    for (int i = 0; i < 5; i++) if (strstr(map_name(), tour[i])) { int m = pr_get("day_maps") | 1 << i, c = 0; if (m == pr_get("day_maps")) break; set("day_maps", m); for (; m; m >>= 1) c += m & 1; best("best_maps", c); }
    add("day_kills", 1);
    best("best_day", pr_get("day_kills"));

    if (random_below(100) < 5 * live("lucky")) {
        pay(W_LUCKY);
        add("lucky", 1);
        TELL("Lucky! +%d coins", W_LUCKY);
    }
    pets_cheer();
    if (pr_perk("rush")) rush_ends = now + 8;
    if (pr_perk("killgas")) add_gas(6 * pr_perk("killgas"));
    if (random_below(100) < 10 * pr_perk("killblade")) repair_blades();
    check_awards(1);
}

float pr_run(void) { return 1 + .04f * pr_perk("run") + (now_s() < rush_ends ? .05f * pr_perk("rush") : 0); }

void pr_most_hits(const char *stat, int hits) { if (hits > pr_get(stat)) { set(stat, hits); check_awards(1); } }

void pr_buy_weapon(const char *key, const char *what, const char *how, int cost)
{
    if (pr_get(key) || !pr_spend(cost)) return;
    set(key, 1);
    note("%s yours! %s", what, how);
    check_awards(1);
}

void pr_boss(void)
{
    add("bosses", 1);
    task("boss", 1);
    TELL("The boss is dead! %s", pr_give(more(W_GAMEBOSS, "bounty"), 0));
    extra_game_boss_kill();
}

void pr_check(void) { check_awards(1); }

void pr_won_boss(const char *stat, const char *name)
{
    static double next;
    static char last[16], key[24];
    if (!strcmp(last, stat) && now_s() < next) return;       // the same one twice: that is one win
    snprintf(last, sizeof last, "%s", stat);
    next = now_s() + 12;
    extra_boss_kill();
    records_won(stat);
    if (records_clean()) add("boss_clean", 1);
    if (records_world()) add("records", 1);
    int i = 0;
    while (i < BOSSES - 1 && strcmp(boss_stats[i], stat)) i++;
    int hard = hard_of(i);
    add(stat, 1);
    add("all_bosses", 1);
    if (hard) { snprintf(key, sizeof key, "hard_%s", stat); add(key, 1); pet_boss_beaten(stat); }
    int much = worth_tens(worth_boss(i) * (hard ? 2 : 1) * records_share(i));
    if (am_host) bosses_won();
    tell(hard ? "%s beaten on hard! %s" : "%s beaten! %s", name, pr_give(more(much, "bounty"), 0));
}

/// The time was over and this boss got away with so much of his health. Up to half of the reward for what you did to him.
void pr_lost_boss(int boss, float left)
{
    left = left < 0 ? 0 : left > 1 ? 1 : left;
    int much = worth_tens(worth_boss(boss) * (hard_of(boss) ? 2 : 1) * records_share(boss) * .5f * (1 - left));
    if (much >= 20) tell("You took %d%% of his health. %s", 100 - (int)ceilf(left * 100), pr_give(more(much, "bounty"), 0));
}

void pr_gift(int coins) { add("coins", coins); best("best_coins", pr_get("coins")); check_awards(1); }

/// Coins alone: a treasure chest.
void pr_found(int coins) { int got[2]; earn(0, coins, &got[0], &got[1]); check_awards(1); }

/// With the skill that makes rooms pay 15% more coins.
static const char *room_pay(int much, int hard) { much = worth_for(much, hard); return pr_give(much, skill(S_COINS) >= 2 ? much * 15 / 100 : 0); }

/// A wave of zombies, or of the castle, is over and I was in it.
void pr_wave(int mode, int wave, int boss, int hard, int won)
{
    static double next;
    if (now_s() < next || wave < 1) return;
    next = now_s() + 6;
    add("waves", 1);
    best(mode == 1 ? "zombie_best" : "castle_best", wave);
    if (won) add("castles", 1);
    if (boss) add("minibosses", 1);
    tell("Wave %d done! %s", wave, room_pay(worth_wave(wave) * (boss ? 2 : 1) + (won ? W_CASTLE : 0), hard));
}

/// A room of the dungeon is cleared and I was in it.
void pr_dungeon(int room, int boss, int hard)
{
    static double next;
    if (now_s() < next || room < 1) return;
    next = now_s() + 8;
    add("dungeon_rooms", 1);
    static const char *const records[3] = { "dg_best_easy", "dg_best_normal", "dg_best_nightmare" };
    best("dungeon_best", room);
    if (room > pr_get(records[hard])) best(records[hard], room);
    if (room >= LAST_ROOM) add("dragons", 1);
    if (boss) add("minibosses", 1);
    tell("Room %d cleared! %s", room, room_pay(worth_room(room) * (boss ? 2 : 1) + (room >= LAST_ROOM ? W_DRAGON : 0), hard));
}

static double next_win;
/// I, or my team, won a game that took this long. paid: its end has paid me already for playing.
void pr_won_game(float seconds, int paid)
{
    int again = now_s() < next_win;                          // quick games over and over: only the first in a minute counts as a win
    if (!again) { next_win = now_s() + 60; add("wins", 1); }
    int much = worth_game(seconds, !again) - (paid ? worth_game(seconds, 0) : 0);
    if (much > 0) tell("You won! %s", pr_give(much, 0)); else tell("You won!");
}
void pr_raced(float seconds, int first)
{
    first = first && now_s() >= next_win;
    if (first) next_win = now_s() + 60;
    int much = worth_game(seconds, first);
    if (much > 0) tell("%s", pr_give(much, 0));
}
void pr_played_game(float seconds) { int much = worth_game(seconds, 0); if (much > 0) tell("Well played! %s", pr_give(much, 0)); }

int pr_option(const char *k, int normal) { int v = pr_get(k); return v ? v : normal; }

// ---- for an admin that you allowed yourself (admin.c) ----

static int starts(const char *k, const char *with) { return !strncmp(k, with, strlen(with)); }
static int write_to(const char *path);
static void backup(const char *name) { char s[300]; snprintf(s, sizeof s, "%s/%s", dir, name); write_to(s); }
void pr_backup(void) { backup("progress-before-admin.txt"); }

static void take_award(const Award *a)
{
    set2("got_", a->id, 0);
    if (pr_award_value(a) >= pr_award_goal(a)) set2("off_", a->id, 1);
}

/// What happened, for both of you to read. amount and text as in the PC mod's Progress.Change.
const char *pr_change(const char *what, int amount, const char *text)
{
    static char s[120];
    if (amount > 1000000) amount = 1000000;
    if (amount < -1000000) amount = -1000000;
    if (!strcmp(what, "coins")) {
        int was = pr_get("coins"), now = imin(100000000, imax(0, was + amount));
        set("coins", now);
        snprintf(s, sizeof s, "%s coins %s", num(abs(now - was)), now >= was ? "added" : "removed");
    } else if (!strcmp(what, "level")) {
        int l = imin(1000, imax(1, pr_level() + amount));
        set("xp", pr_from(l));
        check_awards(1);
        snprintf(s, sizeof s, "level is now %d", l);
    } else if (!strcmp(what, "xp")) {
        int was = pr_get("xp"), now = imin(49900050, imax(0, was + amount));
        set("xp", now);
        check_awards(1);
        snprintf(s, sizeof s, "%s XP %s", num(abs(now - was)), now >= was ? "added" : "removed");
    } else if (!strcmp(what, "coinsto")) {
        set("coins", imax(0, amount));
        snprintf(s, sizeof s, "coins are now %s", num(pr_get("coins")));
    } else if (!strcmp(what, "gamekills") || !strcmp(what, "gamekillsto")) {      // the game's own lifetime kills
        snprintf(s, sizeof s, "%s", gs_kills(amount, what[9] != 0));
    } else if (!strcmp(what, "gameach")) {
        snprintf(s, sizeof s, "%s", gs_achievement(text, amount > 0));
    } else if (!strcmp(what, "gamecape")) {
        snprintf(s, sizeof s, "%s", gs_cape(text, amount > 0));
    } else if (!strcmp(what, "levelto")) {
        set("xp", pr_from(imin(1000, imax(1, amount))));
        check_awards(1);
        snprintf(s, sizeof s, "level is now %d", pr_level());
    } else if (!strcmp(what, "stats")) {
        static const char *const keep[] = { "xp", "coins", "cents", "period", "pick", "goal", "task", "done", "perk_", "own_", "dg_", "wear_", "got_", "off_", "paid_", "lb_", "set_", "at_", "skill_", "prestige", "q_", "clan_", "gift_", "rush_best", "eco", "was_", "bossreset", "elo", "gamecape_" };
        backup("progress-before-change.txt");
        for (int i = 0; i < SLOTS; i++) {
            int kept = 0;
            for (unsigned k = 0; k < sizeof keep / sizeof *keep; k++) kept |= starts(table[i].k, keep[k]);
            if (table[i].k[0] && !kept) table[i].v = 0;
        }
        dirty = 1;
        return "all stats removed";
    } else if (!strcmp(what, "awards")) {
        backup("progress-before-change.txt");
        for (int i = 0; i < award_count; i++) take_award(&awards[i]);
        return "all awards removed";
    } else if (!strcmp(what, "give") || !strcmp(what, "take")) {
        const Award *a = 0;
        for (int i = 0; i < award_count; i++) if (!strcmp(awards[i].id, text)) a = &awards[i];
        if (!a) return "that award does not exist";
        if (*what == 't') take_award(a); else { set2("off_", a->id, 0); set2("got_", a->id, 1); reward(a, 0); }
        snprintf(s, sizeof s, "award %s: %s", *what == 't' ? "removed" : "given", a->name);
    } else if (!strcmp(what, "allawards")) {
        for (int i = 0; i < award_count; i++) if (!pr_award_got(&awards[i])) { set2("off_", awards[i].id, 0); set2("got_", awards[i].id, 1); set2("paid_", awards[i].id, 1); }
        return "all awards given, without their coins";
    } else if (!strcmp(what, "perks") || !strcmp(what, "allperks")) {
        if (*what == 'p') backup("progress-before-change.txt");
        for (int i = 0; i < PERKS; i++) { set2("perk_", perks[i].id, *what == 'p' ? 0 : MAXPERK); set2("was_", perks[i].id, *what == 'p' ? 0 : MAXPERK); }      // a present: it gives back little
        return *what == 'p' ? "all perks removed" : "every perk is at its top level";
    } else if (!strcmp(what, "perk")) {
        int p = 0;
        while (p < PERKS && strcmp(perks[p].id, text)) p++;
        if (p == PERKS) return "that perk does not exist on Quest";
        set2("perk_", text, imin(MAXPERK, imax(0, amount)));
        set2("was_", text, imin(MAXPERK, imax(0, amount)));
        snprintf(s, sizeof s, "%s is now level %d", perks[p].name, pr_owned(p));
    } else if (!strcmp(what, "boomerang") || !strcmp(what, "spear")) {
        set2("own_", what, amount > 0);
        snprintf(s, sizeof s, "%s %s", *what == 's' ? "thunder spears" : "boomerang", amount > 0 ? "given" : "removed");
    } else if (!strcmp(what, "item") || !strcmp(what, "kind")) {
        int n = item_give(text, amount > 0, *what == 'k');
        if (!n) return "that does not exist in this version";
        if (*what == 'i' && amount > 0 && wear_reward(text)) { snprintf(s, sizeof s, "%s given as a reward! Put it on in the Shop, Custom capes", wear_reward(text)); return s; }
        if (*what == 'i' && amount > 0 && effect_reward(text)) { snprintf(s, sizeof s, "%s given as a reward! Put it on in the Shop, Style", effect_reward(text)); return s; }
        if (*what == 'i' && amount > 0 && skin_reward_name(text)) { snprintf(s, sizeof s, "%s given as a reward! Put it on in the Shop, Handles", skin_reward_name(text)); return s; }
        snprintf(s, sizeof s, "%d %s %s", n, n == 1 ? "thing" : "things", amount > 0 ? "given" : "removed");
    } else if (!strcmp(what, "swap")) { add("coins", pr_refresh_cost()); pr_refresh(); return "three new challenges"; }
    else if (!strcmp(what, "all")) { pr_reset(); return "everything reset"; }
    else return "the Quest version of DoggoLeveling can't do that";
    return s;
}

void pr_death(void)
{
    static const char *const life[] = { "life", "life_cr", "life_ab", "life_no" };
    combo = 0;
    if (now_s() - died_at > 4) died_at = now_s();
    stairs = heavy = odd = 0;
    records_died();
    for (int i = 0; i < 4; i++) if (pr_get(life[i])) set(life[i], 0);
}

// ---- the menu's buttons ----

void pr_buy(int p)
{
    int have = pr_owned(p);
    if (have >= MAXPERK) { note("%s is already at its top level", perks[p].name); return; }
    if (pr_needs(p)) { note("You need level %d for that. You are level %d", pr_needs(p), pr_level()); return; }
    if (!pr_spend(worth_perk(have + 1))) return;
    set2("perk_", perks[p].id, have + 1);
    if (p < FIGHT && pr_fight_levels() == 1 && pr_fight_on()) note("%s", PERK_WARNING);
    else note("%s is now level %d of %d", perks[p].name, have + 1, MAXPERK);
    check_awards(1);
}

void pr_remove_perks(void)
{
    int all = 0;
    for (int i = 0; i < PERKS; i++) {
        for (int l = pr_owned(i); l > 0; l--) all += back(i, l);
        if (pr_owned(i)) set2("perk_", perks[i].id, 0);
        if (get2("was_", perks[i].id)) set2("was_", perks[i].id, 0);
    }
    if (all) refund(all);
    if (all) note("All perks removed. %s coins back", num(all)); else note("You have no perks");
}

// ---- the save ----

static int write_to(const char *path)
{
    char tmp[280];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "w");
    if (!f) return 0;
    int ok = 1;
    for (int i = 0; i < SLOTS; i++) if (table[i].k[0]) ok &= fprintf(f, "%s=%d\n", table[i].k, table[i].v) > 0;
    ok &= fflush(f) == 0;
    fsync(fileno(f));
    ok &= fclose(f) == 0;
    if (ok && rename(tmp, path) == 0) return 1;            // a crash while writing never leaves half a save
    unlink(tmp);
    return 0;
}

void pr_save(int now)
{
    if (!dirty || (!now && now_s() < next_save)) return;
    next_save = now_s() + 5;                               // the headset can close the game at any time
    if (write_to(file)) { dirty = 0; return; }
    static int told;
    if (!told++) say("could not save to %s (error %d)", file, errno);
}

void pr_reset(void)
{
    char old[300];
    snprintf(old, sizeof old, "%s/progress-before-reset.txt", dir);
    if (!write_to(old)) { note("Could not keep a copy, so nothing was reset"); return; }
    int held = pr_get("lb_held"), had = has("lb_held"), used_help = pr_get("lb_used"), quiet = pr_get("off_messages");
    memset(table, 0, sizeof table);
    used = combo = recent_n = 0;
    combo_ends = rush_ends = 0;
    last_kill = kill_before = -100;
    if (had) set("lb_held", held);                         // the PC mod needs this one
    if (used_help) set("lb_used", 1);
    if (quiet) set("off_messages", 1);
    set("xp", 0);
    set("earned", 0);
    set("eco", 2);
    set("bossreset", 1);
    pr_save(1);
    note("Everything is reset. You start at level 1");
}

/// Once, with this version: everybody's times and trophies of our bosses start again. Awards and titles that you got with them stay, and so does everything else.
static int boss_key(const char *k)
{
    if (!strcmp(k, "all_bosses") || !strcmp(k, "rush_best")) return 1;
    int time = k[0] == 'b' && k[1] && strchr("tln", k[1]) && k[2] == '_';
    if (starts(k, "hard_")) k += 5; else if (time) k += 3;
    for (int i = 0; i < BOSSES; i++) { size_t n = strlen(boss_stats[i]); if (!strncmp(k, boss_stats[i], n) && k[n] == (time ? '_' : 0)) return 1; }
    return 0;
}
static int boss_reset_told;
static void boss_reset(void)
{
    if (pr_get("bossreset")) return;
    int had = 0;
    for (int i = 0; i < SLOTS; i++) had |= table[i].k[0] && table[i].v && boss_key(table[i].k);
    if (had) {
        backup("progress-before-boss-reset.txt");
        extra_before_boss_reset();
        for (int i = 0; i < SLOTS; i++) if (table[i].k[0] && boss_key(table[i].k)) table[i].v = 0;
        boss_reset_told = 1;
    }
    set("bossreset", 1);
    pr_save(1);
}
void pr_tick(void)
{
    static double here;
    if (!boss_reset_told) return;
    if (!cosmetics()) { here = 0; return; }                  // once you are in a level
    if (!here) here = now_s();
    if (now_s() < here + 8) return;
    boss_reset_told = 0;
    tell_sure("New season: all boss times and trophies start again. Everything else is still yours");
}

/// Version 2.3.1: the better maps, bosses and titans and dying from flares start on, also for who has the mod already. Once: who switches one off after that keeps it off,
/// and who has chosen another map in its place keeps that.
static void starts_on(void)
{
    if (pr_get("did_on") == 1) return;
    static const char *const on[] = { "set_forest", "set_forest_look", "set_camp_look", "set_utgard_look", "set_town_look", "set_cave_look", "set_flaredie" }, *const one[] = { "set_camp", "set_utgard", "set_deep_cave", "set_town_map" };
    for (unsigned i = 0; i < sizeof on / sizeof *on; i++) set(on[i], 1);
    for (unsigned i = 0; i < sizeof one / sizeof *one; i++) if (!pr_get(one[i])) set(one[i], 1);      // 2: the small camp, Greywatch, the Ember Caverns, the town of the old game
    set("set_plain_bosses", 0); set("set_plain_titans", 0);
    set("did_on", 1);
}
void pr_load(const char *folder)
{
    srand((unsigned)time(0) ^ (unsigned)getpid());
    snprintf(dir, sizeof dir, "%s", folder);
    mkdir(dir, 0755);
    snprintf(file, sizeof file, "%s/progress.txt", dir);
    FILE *f = fopen(file, "r");
    int lines = 0;
    if (f) {
        char l[160];
        while (fgets(l, sizeof l, f)) {
            char *p = l, *e = strchr(l, '='), *end;
            if (!strncmp(p, "\xEF\xBB\xBF", 3)) p += 3;     // a file edited on a PC
            if (!e || e == p) continue;
            *e = 0;
            long v = strtol(e + 1, &end, 10);
            if (end == e + 1) continue;
            set(p, (int)v);
            lines++;
        }
        fclose(f);
        struct stat st;
        if (!lines && stat(file, &st) == 0 && st.st_size > 0) {
            char bad[300];
            snprintf(bad, sizeof bad, "%s/progress-unreadable.txt", dir);
            rename(file, bad);
            say("the save could not be read. It is kept as progress-unreadable.txt");
        }
    }
    if (!has("earned")) {                                    // a save from the first versions
        int all = pr_get("coins");
        for (int i = 0; i < PERKS; i++) for (int l = pr_owned(i); l > 0; l--) all += 100 * l;
        set("earned", all);
    }
    if (!has("eco")) {                                       // from before 1.90.0, when perks cost less: those levels give back what they cost then
        for (int i = 0; i < PERKS; i++) if (pr_owned(i)) set2("was_", perks[i].id, pr_owned(i));
        set("eco", 2);
    }
    if (pr_get("best_force") > TOPFORCE) set("best_force", TOPFORCE);
    starts_on();
    check_awards(0);
    boss_reset();
    say("save loaded: %d lines, level %d, %d coins", lines, pr_level(), pr_get("coins"));
}
