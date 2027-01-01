// Fight for Shiganshina, a game for the host. The same as Shigan.cs of the PC mod. See shigan.c
#pragma once
#include "il2.h"
int  shigan_start(void);                                     // the hooks
int  shigan_on(void);                                        // everybody with the mod has thunder spears as long: the game is on, or the hard Armoured Titan of the black flare is here
int  shigan_game(void);                                      // the game is on
int  shigan_hard(void);                                      // the hard Armoured Titan of the black flare is here: see plates.inc
const char *shigan_hard_status(void);                        // and what to do now
V3   shigan_goal(void);                                      // where the Colossal Titan goes now
int  shigan_fresh(void);                                     // I have just come back: the Colossal Titan does not get me right away
int  shigan_centre(void);                                    // he is in the middle of the town
const char *shigan_why(void);                                // why it can't start here, or 0
void shigan_begin(void);                                     // host
void shigan_end(void);
void shigan_left(void);                                      // the host has left
int  shigan_blast(V3 at);                                    // a thunder spear of mine went off. 1: the usual rules for the Armoured Titan are off
const char *shigan_status(void);
void shigan_tick(float dt);
int  shigan_message(int from, int host, void **d, int n);
void games_shigan_won(void);                                 // games.c
