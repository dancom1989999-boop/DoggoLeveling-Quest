// The game's own titans: they have to see you, they lose you, you and they don't see each other while there is a boss, and one of twenty is a Super Abnormal.
#pragma once
#include "il2.h"
void titans_init(void);
int  titans_start(void);                                     // its hook
void titans_tick(float dt);
int  titans_notice(void *titan, int what);                   // the game tells it something. 0 = it can't see me: not now
int  titans_held(void);                                      // no new ones now, they are switched off
int  titan_super(void *titan);
int  titans_hidden(void);                                    // a boss is here: for me the titans are not, and I am not for them
int  titans_come(void);                                      // the host can switch them off
int  titans_mad(void);                                       // and the Super Abnormals
void titans_next_come(void);
void titans_next_mad(void);
float boss_turn(int hard);                                       // how fast bosses turn: like a normal titan
int  titans_message(int from, void **d, int n);
void *titan_nape_of(void *titan);                            // the place itself, 0 = it has none
V3   titan_nape(void *titan, float *tall);                   // weapons.c: where its nape is, and how high over its feet
int  titans_solid(V3 from, V3 to, V3 *at, V3 *n);            // the same, and where and which way it looks
int  titans_wall(V3 from, V3 to);                             // something solid and steep between these two places, that is no titan and no player
int  titans_hands(void *titan);                              // one of the mad ones, and it turns as it likes now
