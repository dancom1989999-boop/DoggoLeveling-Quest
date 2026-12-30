// The Colossal Titan: Bertholdt, 60 metres tall. The same fight and messages as ColossalTitan.cs of the PC mod.
#pragma once
#include "il2.h"
#define B_COLOSSAL 16                                             // his place in the list of bosses
void  colossal_init(void);
void  colossal_tick(float dt);
void  colossal_again(void);                                       // other graphics: he is built again
void  colossal_summon(V3 where);                                  // host only
void  colossal_dismiss(void);
void  colossal_weaken(int percent);
int   colossal_here(void);
V3    colossal_at(void);
const char *colossal_status(void);
void  colossal_thrown(V3 p, float reach, int amount);
int   colossal_aim(V3 from, V3 dir, float far, V3 *out);
int   colossal_touches(V3 p);
int   colossal_message(int from, int host, void **d, int n);
