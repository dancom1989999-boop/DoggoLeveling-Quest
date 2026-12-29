// What the places of 1.33 do: things to buy between the zombies, the crystal of the castle, football, volleyball, bowling, parkour, the lobby with
// its shooting range and trophies; and the circle of the battle royale and the disguises of prop hunt. The same messages as NewGames.cs of the PC mod.
#pragma once
#include "arena.h"
void party_build(int kind);                                  // the arena was just built
void party_clear(void);
void party_tick(float dt);
int  party_message(int from, int host, void **d, int n);
int  party_pellet(V3 from, V3 to, int mine);                 // a ball of paint in the lobby: 1 = it hit a target
int  party_can_shoot(void);                                  // I stand at the counter
// host
enum { FOOTBALL = 1, VOLLEY, BOWLING };
void sport_begin(int which, const Teams *t);
void sport_end(void);
void sport_join(int actor, int side);                        // host: into the game that is on
int  sport_enough(void);
void park_begin(int course);
// battle royale
void royale_begin(V3 middle, float wide, float seconds);     // host
void royale_end(void);
int  royale_on(void);
// prop hunt
int  prop_of(int actor);                                     // what this player looks like, 0 = like a player
void prop_next(void);
const char *park_text(void);
int  range_best(void);
