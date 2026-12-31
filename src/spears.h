// The thunder spears, mine and those of other players.
#pragma once
#include "il2.h"
int  spears_start(void);
void spears_tick(float dt);
void spears_late(void);                                      // when everything has moved
void spears_rebuild(void);
void spear_seen(int actor, V3 at, V3 speed, int hand);
void spear_seen_stuck(int actor, V3 at, int hand, int known, int titan);       // known: from a version that waits for the pull
void spear_seen_hit(int actor, V3 at, float size, int hand);
