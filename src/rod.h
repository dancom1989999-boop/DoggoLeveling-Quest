// The Rod Reiss Titan. The same fight and messages as on PC.
#pragma once
#include "il2.h"
#define B_ROD 17                                             // his place in the list of bosses
void  rod_init(void);
void  rod_tick(float dt);
void  rod_again(void);                                       // other graphics: he is built again
void  rod_summon(V3 where);                                  // host only
void  rod_dismiss(void);
void  rod_weaken(int percent);
int   rod_here(void);
V3    rod_at(void);
const char *rod_status(void);
void  rod_thrown(V3 p, float reach, int amount);
void  rod_speared(V3 p, int amount);
float rod_bone(V3 p, int *bone);
int   rod_bone_at(int bone, V3 *at, Q4 *turn);
int   rod_aim(V3 from, V3 dir, float far, V3 *out);
int   rod_touches(V3 p);
int   rod_message(int from, int host, void **d, int n);
