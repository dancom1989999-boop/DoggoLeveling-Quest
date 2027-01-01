// The Colossal Titan: Bertholdt, 60 metres tall. The same fight and messages as ColossalTitan.cs of the PC mod.
#pragma once
#include "il2.h"
#define B_COLOSSAL 16                                             // his place in the list of bosses
void  colossal_init(void);
void  colossal_tick(float dt);
void  colossal_again(void);                                       // other graphics: he is built again
void  colossal_summon(V3 where);                                  // host only
void  colossal_comes(V3 at, float way);                           // for the game Fight for Shiganshina: he is here at once, and looks this way
void  colossal_kicks(void);
void  colossal_dismiss(void);
void  colossal_weaken(int percent);
int   colossal_here(void);
V3    colossal_at(void);
const char *colossal_status(void);
void  colossal_thrown(V3 p, float reach, int amount);
void  colossal_speared(V3 p, int amount);
float colossal_bone(V3 p, int *bone);
int   colossal_bone_at(int bone, V3 *at, Q4 *turn);
int   colossal_aim(V3 from, V3 dir, float far, V3 *out);
int   colossal_touches(V3 p);
int   colossal_message(int from, int host, void **d, int n);
