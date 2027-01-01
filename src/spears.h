// The thunder spears, mine and those of other players.
#pragma once
#include "il2.h"
int  spears_start(void);
void spears_tick(float dt);
void spears_late(void);                                      // when everything has moved
void spears_rebuild(void);
int  spears_wiped(V3 at, float wide);                        // a hand wipes over this place: what is stuck there is gone, without an explosion. How many of mine
void spear_seen(int actor, V3 at, V3 speed, int hand);
void spear_seen_stuck(int actor, V3 at, int hand, int known, int titan);       // known: from a version that waits for the pull
void spear_seen_hit(int actor, V3 at, float size, int hand);
int  spears_range_level(void);                               // 0 to 5: the upgrades of the cord
int  spears_range(void);                                     // metres a spear flies before it explodes by itself
void spears_buy_range(void);
void spears_refill(void);                                    // three at each hip again
int  spears_used(void);                                      // the switch in the shop: off, and nothing hangs at my hips
void spears_switch(void);
int  spears_left(int right);                                 // spears that hang at that hip
