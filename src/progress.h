// XP, levels, coins, perks, challenges and awards. The save file is the same as in the PC mod.
#pragma once
enum { V_STAT, V_LEVEL, V_PERKLEVELS, V_PERKSAT1, V_PERKSAT5, V_GOT, V_PETS, V_SKINS, V_KINDS, V_HARDS };
typedef struct { const char *id; int group, goal, coins, what; const char *stat, *name, *how; } Award;
typedef struct { const char *id, *name, *text; } PerkInfo;

#define MOD_VERSION "2.5.0"           // the same number as the PC mod with the same games, because players check it
#define PERKS 20
#define FIGHT 13                         // the first 13 help you fight
#include "worth.h"
#define MAXPERK 5
#define TOPFORCE 1400
extern const Award awards[];
extern const int award_count;
extern const char *const groups[];
extern const PerkInfo perks[PERKS];
extern const char *const perk_groups[];

// What is known about a kill
typedef struct { int crawler, abnormal, solo, force, hooked, dry, worn, smile; const char *thrown; } KillInfo;

void pr_load(const char *folder);
void pr_save(int now);
int  pr_get(const char *k);
void pr_found(int coins);                // coins alone: a treasure chest
const char *pr_give(int pay, int extra);  // the same number of coins and XP, and what it was: "+500 coins and XP"
void pr_gift(int coins);                 // from another player
int  pr_today(void);
int  pr_level(void);
int  pr_from(int level);                 // XP needed for a level
const char *pr_title(void);
int  pr_owned(int perk);
int  pr_perk(const char *id);
int  pr_fight_on(void);                                      // they work now
int  pr_fight_wanted(void);                                  // they are switched on
int  pr_fight_levels(void);
void pr_set_fight(int on);
float pr_run(void);
void pr_put(const char *k, int v);
void pr_keep_pets(void);
int  pr_spend(int cost);
void pr_check(void);
void pr_won_boss(const char *stat, const char *name);
void pr_won_game(float seconds, int paid);
void pr_played_game(float seconds);      // a game is over that I was in for this long
void pr_raced(float seconds, int first);  // at the end of a race with others
void pr_lost_boss(int boss, float left);  // he got away with so much of his health
int  pr_task_pay(int slot);
int  pr_quest_pay(int week);
int  pr_option(const char *k, int normal);   // a setting of a game; 0 = never set
void pr_backup(void);
const char *pr_change(const char *what, int amount, const char *text);
void pr_most_hits(const char *stat, int hits);
void pr_buy_weapon(const char *key, const char *what, const char *how, int cost);
int  pr_needs(int perk);                 // the level I must have for the next level of this perk, 0 = I have it
void pr_buy(int perk);
void pr_remove_perks(void);
int  pr_refresh_cost(void);
void pr_refresh(void);
void pr_task(int slot, char *text, int size, int *have, int *goal, int *done);
void pr_time_left(char *out, int size);
int  pr_award_value(const Award *a);
int  pr_award_goal(const Award *a);
int  pr_award_got(const Award *a);
int  pr_awards_got(void);
int  pr_messages(void);
void pr_set_messages(int on);
void pr_reset(void);

void pr_kill(const KillInfo *k);
void pr_boss(void);
void pr_death(void);

// from elsewhere
double now_s(void);                      // seconds, never going back
const char *pr_folder(void);                                // where the save is
void tell_sure(const char *s);                              // the same for something that comes only once: also for who has the tips off
void tell(const char *fmt, ...) __attribute__((format(printf, 1, 2)));     // in your view, while you play
void note(const char *fmt, ...) __attribute__((format(printf, 1, 2)));     // at the bottom of the menu
void not_host(const char *what);                             // why you can't: you are in no server, or you are not its host
void award_popup(const char *name);
const char *num(int v);                  // 12,345
void pr_tick(void);
