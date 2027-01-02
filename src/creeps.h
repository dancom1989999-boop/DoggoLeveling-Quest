// The monsters of Deep Caverns. See creeps.c
#pragma once
#include "il2.h"
int  creeps_on(void);                                        // for me: everyone chooses for himself
void creeps_switch(void);
void creeps_tick(float dt);
void creeps_clear(void);
int  creeps_message(int from, void **d, int n);
void creeps_thrown(V3 p, float reach, int amount);
