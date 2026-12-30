// What everything pays and costs, in one place, so it stays in balance. The same numbers as Worth.cs of the PC mod: change both.
//
// The rule: a minute of play is worth about 150 coins and 150 XP, whatever you do. Harder things pay up to twice that, easy ones less.
// Coins and XP always come together, the same number of both. Only level-ups, treasure chests and gifts are coins alone.
#pragma once
#include <math.h>
// kills
#define W_TITAN 20
#define W_CRAWLER 25
#define W_ABNORMAL 30
#define W_HARD 10
#define W_ROW 10
#define W_LUCKY 40
// bosses: the game's own, the ten big ones, and those with a fight in several parts (Wall Ripper, Giant Lumberjack, Captain Rusk, Beast Titan, Attack Titan)
#define W_GAMEBOSS 500
#define W_BOSS 800
#define W_BIGBOSS 1200
#define W_RUSH 1000
static inline int worth_boss(int i) { return i >= 10 ? W_BIGBOSS : W_BOSS; }
// the dungeon, waves, courses
#define W_DRAGON 1500
#define W_CASTLE 800
#define W_COURSE 100
#define W_RANGE 200
static inline int worth_room(int n) { return 80 + 5 * (n < 1 ? 1 : n > 30 ? 30 : n); }
static inline int worth_wave(int n) { return 100 + 10 * (n < 1 ? 1 : n > 20 ? 20 : n); }
/// Easy pays less, nightmare more.
static inline int worth_for(int pay, int hard) { return hard == 0 ? pay * 3 / 4 : hard == 2 ? pay * 3 / 2 : pay; }
static inline int worth_tens(float v) { return (int)rintf(v / 10) * 10; }
// games: by the minute, twice as much if you win
#define W_MINUTE 100
#define W_LONGEST 10
static inline int worth_game(float seconds, int won)
{
    float m = seconds / 60;
    if (seconds < 30 && !won) return 0;
    return worth_tens(W_MINUTE * (m < .5f ? .5f : m > W_LONGEST ? W_LONGEST : m) * (won ? 2 : 1));
}
// challenges, quests, clans, prestige
#define W_SWEEP 300
#define W_QUEST 500
#define W_WEEKLY 3000
#define W_PRESTIGE 10000
#define W_SWAP 200
/// A challenge pays by how hard its goal is: 250 for the first of its goals, 650 for the last.
static inline int worth_challenge(int step, int steps) { return 250 + (int)rintf(steps < 2 ? 4.f : 8.f * step / (steps - 1)) * 50; }
/// For reaching this level. Every fifth one is a big one.
static inline int worth_level(int l) { return l % 5 == 0 ? 50 * l : 10 * l; }
// perks: what each level costs, and the level you need for it
static inline int perk_step(int level) { return level < 1 ? 0 : level > 5 ? 4 : level - 1; }
static inline int worth_perk(int level) { static const int c[5] = { 250, 500, 1000, 1500, 2500 }; return c[perk_step(level)]; }
static inline int worth_perk_needs(int level) { static const int n[5] = { 1, 5, 10, 20, 30 }; return n[perk_step(level)]; }
static inline int worth_perks_open(int level) { return level == 5 ? 2 : level == 10 ? 3 : level == 20 ? 4 : level == 30 ? 5 : 0; }
#define W_BOOMERANG 6000
#define W_SPEARS 10000
