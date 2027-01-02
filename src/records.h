// How long you need for each boss, and your best time. See records.c
#pragma once
void records_tick(void);
void records_won(const char *stat);
void records_died(void);
int  records_clean(void);                                    // the last one: nobody of us died
int  records_world(void);                                    // and it was a world record
void records_by_boss(int which);                             // -1: the only one here
void records_spoil(void);                                    // the host took health from it
void records_heard(int yes, int boss);                                 // from the host: does this one count
#define BOSS_TIME 300
void records_timer(void *timer);                             // the game's own clock on the handle, each time it has written on it
void records_heard_time(int boss, int left, int gone, int why);      // from the host, in hundredths
void records_fresh(int boss);                                // he is called again
void records_world_heard(int from, void *text);              // from another player: what he knows of the world records
void records_strike(const char *line);                       // from the list on GitHub: world records that are false
const char *records_last(void);                              // what came of the last fight, or nothing
const char *records_as_time(int hundredths);
int  records_way(int boss, int k, int *b, int *star, const char **who, int *mine);      // my time and that of the world, for the menu
const char *records_best(int boss, int *worlds);
void records_heard_death(const char *who, int boss);                   // to the host
void records_heard_over(int boss);
const char *records_colour(int kills);                       // 0 the timer, 1 the kills
const char *records_colour_code(int kills);
void records_next_colour(int kills);
const char *records_line(int boss);                          // "alone 2:31.40   together 1:58.02", or nothing
extern const char *const boss_stats[];
/// How much of the reward for this boss is mine: all of it, or half when he did not have all of his health (boss rush, two at once, or the host took some from him).
/// Less when I was here for his last seconds only. Stays what it was when he is gone.
float records_share(int boss);
extern float boss_left;                                      // how much health the boss who is here has left, 1 = all
