// Games for a whole server. The host runs them; everyone with DoggoLeveling, on Quest or PC, can play along.
#pragma once
#include "il2.h"
#define GAMES 16
extern const char *const game_names[GAMES], *const game_texts[GAMES];
void games_init(void);
void games_tick(float dt);
void games_start(int which);
void games_stop(const char *why);
int  games_on(void);
const char *games_status(void);
int  games_use_gym(void);
void games_my_kill(void);                                   // I killed a titan: it counts in a kill race
void games_paint_point(int side, int by, int hit);
void games_flags_over(int side, const char *text);
int  games_message(int from, int host, void **d, int n);
void fight_message(int from, void **d, int n);               // from Doggo Extras' own messages: blade fights and help
// Titans, only for the host. Everyone sees them.
void *spawn_titan(const char *kind, float size);             // "Normal", "Abnormal" or "Crawler"; size 0 = the game's own. Its GameObject
void  titan_size(void *titan, float size);
int   spawn_boss(int kind);                                  // 0 Armored, 1 Female, 2 Warhammer
int   photon_id(void *component);                            // its number in the room, 0 = none
void *photon_find(int id);                                   // its GameObject
void  photon_rpc(void *component, const char *what, int target, void **args, int n);
