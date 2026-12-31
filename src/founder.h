// The Eren Founding Titan. The same fight and messages as on PC.
#pragma once
#include "il2.h"
#define B_FOUNDER 19                                             // his place in the list of bosses
void  founder_init(void);
void  founder_tick(float dt);
void  founder_again(void);                                       // other graphics: he is built again
void  founder_summon(V3 where);                                  // host only
void  founder_dismiss(void);
void  founder_weaken(int percent);
int   founder_here(void);
V3    founder_at(void);
const char *founder_status(void);
void  founder_thrown(V3 p, float reach, int amount);
void  founder_speared(V3 p, int amount);
float founder_bone(V3 p, int *bone);
int   founder_bone_at(int bone, V3 *at, Q4 *turn);
int   founder_aim(V3 from, V3 dir, float far, V3 *out);
int   founder_touches(V3 p);
int   founder_message(int from, int host, void **d, int n);
