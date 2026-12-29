// Keeps unfair kills off the leaderboards.
#pragma once
#define PERK_WARNING "Careful: with fighting perks on, your kills don't count for the leaderboard"
void fair_init(void);
void fair_start(void);                   // once every mod is loaded
void fair_tick(void);
int  fair_counts(void);                  // would a kill count for the leaderboard right now?
int  fair_ready(void);                   // 0: weapons and fighting perks must stay off
void fair_shot(const char *what);
void fair_helped(void);
void fair_throwing(int on);
const char *fair_status(void);
const char *fair_why(void);
