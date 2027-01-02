// More to do with levels and coins: prestige, daily and weekly quests, hats, trails, kill effects and titles, a skill tree,
// giving coins to others, and clans. The same as Extra.cs of the PC mod.
#pragma once
#include "il2.h"
#define PRESTIGE_LEVEL 50
#define PRESTIGE_MOST 10
int  prestige(void);
void prestige_up(void);
// quests: 0, 1, 2 = today's, 3 = this week's
#define QUESTS 4
void quest_text(int i, char *text, int size, int *have, int *goal, int *done);
int  quest_coins(int i);
void quests_check(void);
// skills
enum { S_FIGHT, S_LIFE, S_COINS, TREES };
#define NODES 5
extern const char *const tree_names[TREES], *const node_texts[TREES][NODES];
int  skill(int tree);                                        // how many of its five steps I have
int  skill_points(void);                                     // not spent yet
void skill_buy(int tree);
void skill_reset(void);
// looks
enum { L_HAT, L_TRAIL, L_EFFECT, L_TITLE, LOOKS };
typedef struct { const char *id, *name; int price, model; const char *stat; int goal; } Look;     // a title has no price: it needs this much of a stat
extern const Look *const looks[LOOKS];
extern const int look_n[LOOKS];
int  look_have(int kind, int i);
int  look_given(const Look *l);                               // can't be bought: a reward from the maker of the mod
const char *effect_reward(const char *key);                  // the name of such a kill effect by its name in the save, or 0
int  look_worn(int kind);                                    // 0 = nothing
void look_use(int kind, int i);
void extra_kill(V3 nape, float high);                         // a titan died by my hand. high: his nape over his feet
void extra_boss_nape(V3 nape, float feet);                   // a boss says where his nape is, right before pr_won_boss
void extra_boss_kill(void);
void extra_game_boss_kill(void);
// coins for others, and clans
void gift(int actor, int coins);
const char *clan_tag(void);
void clan_leave(void);
int  clan_kills(int *people);                                // of everyone in it that I have met this week
extern const int clan_goals[3], clan_coins[3];
int  clan_got(int i);
void clan_is_now(const char *tag);                           // what the database says: the letters above my head follow it
int  week_is(void);
int  week_mine(void);                                        // titans that I killed this week, for my clan
void extra_tick(float dt);
int  extra_message(int from, void **d, int n);
void extra_before_boss_reset(void);                          // progress.c: before the counts of the bosses go

// friends, and the way to their servers: see pals.inc
#define PAL_PLACES 6
typedef struct { char room[64], who[90]; int players, max, full; } PalPlace;
extern PalPlace pal_places[PAL_PLACES];                      // the servers where somebody is whom I know
extern int pal_places_n;
int  pals_start(void);
int  pal_auto(void);
int  pal_looking(void);                                      // I look at the list of servers, and it may take me to them
void pal_auto_flip(void);
void pal_go(int i);
void pal_stay(void);
int  pal_seconds(void);                                      // until I join them, or -1
