// The game's own titans: they have to see you, they lose you, none come while there is a boss, and one of twenty is a Super Abnormal.
#pragma once
#include "il2.h"
void titans_init(void);
int  titans_start(void);                                     // its hook
void titans_tick(float dt);
int  titans_notice(void *titan, int what);                   // the game tells it something. 0 = it can't see me: not now
int  titans_held(void);                                      // no new ones now, a boss is here
int  titan_super(void *titan);
float boss_turn(void);                                       // how fast bosses turn: like a normal titan
int  titans_message(int from, void **d, int n);
V3   titan_nape(void *titan, float *tall);                   // weapons.c: where its nape is, and how high over its feet
