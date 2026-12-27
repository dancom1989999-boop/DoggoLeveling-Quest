// The Mountain Titan: one of the game's own titans, about 60 metres tall, with a forest on its back. The same fight and messages as Mountain.cs of the PC mod.
#pragma once
#include "il2.h"
void mountain_init(void);
int  mountain_start(void);                                   // its hooks
void mountain_tick(float dt);
void mountain_summon(V3 where, float yaw);
void mountain_weaken(int percent);
void mountain_dismiss(void);
int  mountain_here(void);
int  mountain_is(void *titan);                               // the game's own kills don't work on it
V3   mountain_at(void);
const char *mountain_status(void);
void mountain_thrown(V3 p, float reach, int amount);
int  mountain_aim(V3 from, V3 dir, float far, V3 *out);
int  mountain_touches(V3 p);
int  mountain_message(int from, int host, void **d, int n);
