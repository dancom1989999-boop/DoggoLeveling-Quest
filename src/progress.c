#include "records.h"
#include "progress.h"
#include "rooms.h"
#include "admin.h"
#include "wear.h"
#include "extra.h"
#include "fair.h"
#include "frost.h"
#include "games.h"
#include "players.h"
#include "help.h"
#include "il2.h"
#include "models.h"
#include "pets.h"
#include "skins.h"
#include <errno.h>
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
const char *const groups[] = { "Titan kills", "Crawlers and abnormals", "Bosses", "Skill", "Solo and multiplayer", "Levels and perks", "Challenges", "Coins", "Style", "Dedication" };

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
    { "xp", "Fast Learner", "+10% XP per level" },
    { "coins", "Greedy", "+20% coins per level" },
    { "lucky", "Lucky Cut", "5% chance per level of 25 extra coins from a kill" },
    { "bounty", "Bounty", "+20% XP and coins per level from bosses" },
    { "tasks", "Go-Getter", "+40 coins per level from each challenge" },
    { "cheap", "Haggler", "New challenges cost 15 coins less per level" },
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
int pr_perk(const char *id) { return pr_fight_on() && !fair_counts() ? perk(id) : 0; }          // only while the kills made with it don't count for the leaderboard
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
int pr_cost(int level) { return 100 * level; }

int pr_messages(void) { return !pr_get("off_messages"); }
void pr_set_messages(int on) { set("off_messages", !on); }
#define TELL(...) do { if (pr_messages()) tell(__VA_ARGS__); } while (0)

// ---- coins ----

static void pay(int coins) { add("coins", coins); add("earned", coins); best("best_coins", pr_get("coins")); }
static void refund(int coins) { add("coins", coins); set("spent", imax(0, pr_get("spent") - coins)); }

static void earn(int xp, int coins)
{
    int before = pr_level();
    add("xp", (int)(xp * (1.f + .1f * live("xp") + .1f * prestige()) + .5f));
    add("cents", coins * (100 + 20 * live("coins") + 10 * prestige() + (skill(S_COINS) >= NODES ? 10 : 0)));          // whole coins only, the rest waits here
    pay(pr_get("cents") / 100);
    set("cents", pr_get("cents") % 100);
    if (pr_level() <= before) return;
    pay(LEVEL_COINS);
    TELL("Level %d! +%d coins", pr_level(), LEVEL_COINS);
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
int pr_awards_got(void) { int c = 0; for (int i = 0; i < award_count; i++) c += pr_award_got(&awards[i]); return c; }
int pr_award_goal(const Award *a) { return a->goal ? a->goal : award_count - 1; }
int pr_award_value(const Award *a)
{
    switch (a->what) {
        case V_LEVEL: return pr_level();
        case V_PERKLEVELS: return perk_levels();
        case V_PERKSAT1: return perks_at(1);
        case V_PERKSAT5: return perks_at(MAXPERK);
        case V_GOT: return pr_awards_got();
        case V_PETS: { int c = 0; for (int i = 0; i < PETS; i++) c += get2("own_pet_", models[i].id) == 1; return c; }
        case V_SKINS: { int c = 0; for (int i = 0; i < skin_count; i++) c += get2("own_", skins[i].id) == 1; return c; }
    }
    return pr_get(a->stat);
}

static int reward(const Award *a)
{
    if (get2("paid_", a->id) == 1) return 0;                    // never twice
    set2("paid_", a->id, 1);
    pay(a->coins);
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
        sum += reward(a);
        if (count < 3) names[count] = a->name;
        count++;
    }
    if (!count || !show || !pr_messages()) return;
    int one = count > 3 ? 2 : count;
    for (int i = 0; i < one; i++) award_popup(names[i]);
    if (count > one) { char t[40]; snprintf(t, sizeof t, "%d more awards", count - one); award_popup(t); }
    if (sum > 0) tell("+%s coins", num(sum));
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

int pr_refresh_cost(void) { return 150 - 15 * live("cheap"); }
int pr_task_coins(void) { return 400 + 40 * live("tasks"); }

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
        if (geti("done", 0) + geti("done", 1) + geti("done", 2) == 3) add("sweeps", 1);
        TELL("Challenge done! +%d coins", pr_task_coins());
        earn(200, pr_task_coins());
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

static int combo, recent_at, recent_n;
static double rush_ends, combo_ends, last_kill = -100, kill_before = -100, recent[256];

static void count(const char *stat) { add(stat, 1); task(stat, 1); }
static int mix(const char *a, const char *b, const char *c) { return imin(pr_get(a), imin(pr_get(b), pr_get(c))); }

void pr_kill(const KillInfo *k)
{
    count("kills");
    games_my_kill();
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

    double now = now_s();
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

    int xp = k->crawler ? 12 : k->abnormal ? 15 : 10;
    task("xp", xp);
    // Coins: 10 for a titan, 12 for a crawler, 15 for an abnormal; 5 more for a hard cut, and 1 more for each kill in a row, up to 10.
    earn(xp, xp + (k->force >= 600 && k->force < 50000 ? HARD_COINS : 0) + imin(combo - 1, COMBO_COINS));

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
    }
    add("day_kills", 1);
    best("best_day", pr_get("day_kills"));

    if (random_below(100) < 5 * live("lucky")) {
        pay(LUCKY_COINS);
        add("lucky", 1);
        TELL("Lucky! +%d coins", LUCKY_COINS);
    }
    pets_cheer();
    if (pr_perk("rush")) rush_ends = now + 8;
    if (pr_perk("killgas")) add_gas(6 * pr_perk("killgas"));
    if (random_below(100) < 10 * pr_perk("killblade")) repair_blades();
    check_awards(1);
}

float pr_run(void) { return 1 + .04f * pr_perk("run") + (now_s() < rush_ends ? .05f * pr_perk("rush") : 0); }

void pr_most_hits(const char *stat, int hits) { if (hits > pr_get(stat)) { set(stat, hits); check_awards(1); } }

void pr_buy_weapon(const char *key, const char *what, const char *how)
{
    if (pr_get(key) || !pr_spend(WEAPON_COST)) return;
    set(key, 1);
    note("%s yours! %s", what, how);
    check_awards(1);
}

void pr_boss(void)
{
    add("bosses", 1);
    task("boss", 1);
    earn(150 + 30 * live("bounty"), BOSS_COINS + BOSS_COINS / 5 * live("bounty"));
    check_awards(1);
}

void pr_check(void) { check_awards(1); }

void pr_won_boss(const char *stat, const char *name)
{
    static double next;
    static char last[16], key[24];
    if (!strcmp(last, stat) && now_s() < next) return;       // the same one twice: that is one win
    snprintf(last, sizeof last, "%s", stat);
    next = now_s() + 60;
    records_won(stat);
    int hard = bosses_hard();
    add(stat, 1);
    add("all_bosses", 1);
    if (hard) { snprintf(key, sizeof key, "hard_%s", stat); add(key, 1); }
    int coins = pr_get("coins"), xp = pr_get("xp");
    earn(hard ? 7000 : 3000, hard ? WIN_BOSS_COINS * 5 / 2 : WIN_BOSS_COINS);
    if (am_host) bosses_won();
    tell(hard ? "%s beaten on hard! +%s coins, +%s XP" : "%s beaten! +%s coins, +%s XP", name, num(pr_get("coins") - coins), num(pr_get("xp") - xp));
    check_awards(1);
}

/// A room of the dungeon is cleared and I was in it.
/// Coins for a room of the dungeon: 80 for the first, 20 more for each next one, up to 460. Three times that with a mini boss.
int pr_room_coins(int room) { return 60 + 20 * (room > 20 ? 20 : room < 1 ? 1 : room); }

void pr_gift(int coins) { add("coins", coins); best("best_coins", pr_get("coins")); check_awards(1); }

/// Coins from a treasure chest.
void pr_found(int coins) { earn(0, coins); check_awards(1); }

/// A wave of zombies, or of the castle, is over and I was in it.
void pr_wave(int mode, int wave, int boss, int hard, int won)
{
    static double next;
    if (now_s() < next || wave < 1) return;
    next = now_s() + 6;
    int coins = pr_get("coins"), xp = pr_get("xp"), pay = 40 + 20 * (wave > 15 ? 15 : wave);
    add("waves", 1);
    best(mode == 1 ? "zombie_best" : "castle_best", wave);
    if (won) add("castles", 1);
    if (boss) add("minibosses", 1);
    earn(rooms_coins(pay * (boss ? 3 : 1), hard), rooms_coins((pay * (boss ? 3 : 1) + (won ? 3000 : 0)) * (skill(S_COINS) >= 2 ? 115 : 100) / 100, hard));
    tell("Wave %d done! +%s coins, +%s XP", wave, num(pr_get("coins") - coins), num(pr_get("xp") - xp));
    check_awards(1);
}

void pr_dungeon(int room, int boss, int hard)
{
    static double next;
    if (now_s() < next || room < 1) return;
    next = now_s() + 8;
    int k = boss ? 3 : 1, coins = pr_get("coins"), xp = pr_get("xp");
    add("dungeon_rooms", 1);
    static const char *const records[3] = { "dg_best_easy", "dg_best_normal", "dg_best_nightmare" };
    best("dungeon_best", room);
    if (room > pr_get(records[hard])) best(records[hard], room);
    if (room >= LAST_ROOM) add("dragons", 1);
    if (boss) add("minibosses", 1);
    earn(rooms_coins((60 + 20 * (room > 20 ? 20 : room)) * k, hard), rooms_coins((pr_room_coins(room) * k + (room >= LAST_ROOM ? 5000 : 0)) * (skill(S_COINS) >= 2 ? 115 : 100) / 100, hard));
    tell("Room %d cleared! +%s coins, +%s XP", room, num(pr_get("coins") - coins), num(pr_get("xp") - xp));
    check_awards(1);
}

void pr_won_game(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + 60;
    add("wins", 1);
    int coins = pr_get("coins"), xp = pr_get("xp");
    earn(300, WIN_GAME_COINS);
    tell("Your team won! +%s coins, +%s XP", num(pr_get("coins") - coins), num(pr_get("xp") - xp));
    check_awards(1);
}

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
    } else if (!strcmp(what, "levelto")) {
        set("xp", pr_from(imin(1000, imax(1, amount))));
        check_awards(1);
        snprintf(s, sizeof s, "level is now %d", pr_level());
    } else if (!strcmp(what, "stats")) {
        static const char *const keep[] = { "xp", "coins", "cents", "period", "pick", "goal", "task", "done", "perk_", "own_", "dg_", "wear_", "got_", "off_", "paid_", "lb_", "set_", "at_", "skill_", "prestige", "q_", "clan_", "gift_", "rush_best" };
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
        if (*what == 't') take_award(a); else { set2("off_", a->id, 0); set2("got_", a->id, 1); reward(a); }
        snprintf(s, sizeof s, "award %s: %s", *what == 't' ? "removed" : "given", a->name);
    } else if (!strcmp(what, "allawards")) {
        for (int i = 0; i < award_count; i++) if (!pr_award_got(&awards[i])) { set2("off_", awards[i].id, 0); set2("got_", awards[i].id, 1); set2("paid_", awards[i].id, 1); }
        return "all awards given, without their coins";
    } else if (!strcmp(what, "perks") || !strcmp(what, "allperks")) {
        if (*what == 'p') backup("progress-before-change.txt");
        for (int i = 0; i < PERKS; i++) set2("perk_", perks[i].id, *what == 'p' ? 0 : MAXPERK);
        return *what == 'p' ? "all perks removed" : "every perk is at its top level";
    } else if (!strcmp(what, "perk")) {
        int p = 0;
        while (p < PERKS && strcmp(perks[p].id, text)) p++;
        if (p == PERKS) return "that perk does not exist on Quest";
        set2("perk_", text, imin(MAXPERK, imax(0, amount)));
        snprintf(s, sizeof s, "%s is now level %d", perks[p].name, pr_owned(p));
    } else if (!strcmp(what, "boomerang") || !strcmp(what, "spear")) {
        set2("own_", what, amount > 0);
        snprintf(s, sizeof s, "%s %s", *what == 's' ? "thunder spears" : "boomerang", amount > 0 ? "given" : "removed");
    } else if (!strcmp(what, "item") || !strcmp(what, "kind")) {
        int n = item_give(text, amount > 0, *what == 'k');
        if (!n) return "that does not exist in this version";
        if (*what == 'i' && amount > 0 && wear_reward(text)) { snprintf(s, sizeof s, "%s given as a reward! Put it on in the Shop, Custom capes", wear_reward(text)); return s; }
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
    records_died();
    for (int i = 0; i < 4; i++) if (pr_get(life[i])) set(life[i], 0);
}

// ---- the menu's buttons ----

void pr_buy(int p)
{
    int have = pr_owned(p);
    if (have >= MAXPERK) { note("%s is already at its top level", perks[p].name); return; }
    if (!pr_spend(pr_cost(have + 1))) return;
    set2("perk_", perks[p].id, have + 1);
    if (p < FIGHT && pr_fight_levels() == 1 && pr_fight_on()) note("%s", PERK_WARNING);
    else note("%s is now level %d of %d", perks[p].name, have + 1, MAXPERK);
    check_awards(1);
}

void pr_remove_perks(void)
{
    int back = 0;
    for (int i = 0; i < PERKS; i++) {
        for (int l = pr_owned(i); l > 0; l--) back += pr_cost(l);
        if (pr_owned(i)) set2("perk_", perks[i].id, 0);
    }
    if (back) refund(back);
    if (back) note("All perks removed. %s coins back", num(back)); else note("You have no perks");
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
    pr_save(1);
    note("Everything is reset. You start at level 1");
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
        for (int i = 0; i < PERKS; i++) for (int l = pr_owned(i); l > 0; l--) all += pr_cost(l);
        set("earned", all);
    }
    if (pr_get("best_force") > TOPFORCE) set("best_force", TOPFORCE);
    check_awards(0);
    say("save loaded: %d lines, level %d, %d coins", lines, pr_level(), pr_get("coins"));
}
