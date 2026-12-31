// The Ymir Founding Titan. The same fight and messages as on PC.
#pragma once
#include "il2.h"
#define B_YMIR 18                                             // his place in the list of bosses
void  ymir_init(void);
void  ymir_tick(float dt);
void  ymir_again(void);                                       // other graphics: he is built again
void  ymir_summon(V3 where);                                  // host only
void  ymir_dismiss(void);
void  ymir_weaken(int percent);
int   ymir_here(void);
V3    ymir_at(void);
const char *ymir_status(void);
void  ymir_thrown(V3 p, float reach, int amount);
void  ymir_speared(V3 p, int amount);
float ymir_bone(V3 p, int *bone);
int   ymir_bone_at(int bone, V3 *at, Q4 *turn);
int   ymir_aim(V3 from, V3 dir, float far, V3 *out);
int   ymir_touches(V3 p);
int   ymir_message(int from, int host, void **d, int n);
