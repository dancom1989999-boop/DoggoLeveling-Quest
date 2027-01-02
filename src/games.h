// Games for a whole server. The host runs them; everyone with DoggoLeveling, on Quest or PC, can play along.
#pragma once
#include "il2.h"
#define GAMES 22
#define OLD_GAMES 12                                         // the rest has its own page in the menu
extern const char *const game_names[GAMES], *const game_texts[GAMES];
void games_init(void);
int  games_hook(void);
void games_tick(float dt);
void games_start(int which);
void games_stop(const char *why);
int  games_unfair(void);                                     // a game is on, so kills do not count for the leaderboard
int  games_on(void);
int  games_any(void);                                        // a game is on in this server, whoever is in it
const char *games_status(void);
int  games_use_gym(void);
void games_my_kill(void);                                   // I killed a titan: it counts in a kill race
void games_paint_point(int side, int by, int hit);
int  games_sport_point(int side, const char *what);          // 1 = the game goes on
void games_sport_won(int actor, int points);
void games_park_won(int actor, int course, float seconds);
void games_gun_point(int by, int hit, int level, int goal);
void games_prop_found(int hit, int by);
void games_ring_hurt(void);                                  // I am outside the circle
void games_all(const char *s);
void games_flags_over(int side, const char *text);
int  games_message(int from, int host, void **d, int n);
void fight_message(int from, void **d, int n);               // from Doggo Extras' own messages: blade fights and help
// Titans, only for the host. Everyone sees them.
void *games_make(const char *prefab, V3 at, float yaw);      // host: something of the game for the whole server
void *spawn_titan_at(const char *kind, float size, V3 at);   // the same, and it is brought to this place as soon as it can walk
void *spawn_titan(const char *kind, float size);             // "Normal", "Abnormal" or "Crawler"; size 0 = the game's own. Its GameObject
void  titan_size(void *titan, float size);
int   spawn_boss(int kind);                                  // 0 Armored, 1 Female, 2 Warhammer
// Joining: everyone, not only the host.
void  games_choose(int side);                                // my team from now on: 0 red, 1 blue, -1 any; and into the game that is on
int   games_pick(void);
const char *games_teams_text(void);                          // what is on, and who is in which team
int   games_titans_wanted(void);                             // a game with the game's own titans is on
int   photon_id(void *component);                            // its number in the room, 0 = none
void *photon_find(int id);                                   // its GameObject
int   titan_id(void *go);                                    // the number of a titan that was made here: everybody knows it by that one. 0 = none
int   titan_up(int id);
void  titans_leave(const int *ids, int n);                   // they fall over, one after the other, and are gone ten seconds later. Everyone with the mod calls this
void  titans_leave_tick(void);                               // every frame
void  photon_rpc(void *component, const char *what, int target, void **args, int n);
