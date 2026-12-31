// The Jaw Titan: Porco or Falco, the host chooses who comes. The same fight and messages as JawTitan.cs of the PC mod.
#pragma once
#include "il2.h"
#define B_JAW 15                                             // his place in the list of bosses
void  jaw_init(void);
void  jaw_tick(float dt);
void  jaw_again(void);                                       // other graphics: he is built again
void  jaw_summon(V3 where);                                  // host only
void  jaw_dismiss(void);
void  jaw_weaken(int percent);
int   jaw_picked(void);                                      // who comes next: 0 Porco, 1 Falco
const char *jaw_who(void);
void  jaw_next(void);
int   jaw_here(void);
V3    jaw_at(void);
const char *jaw_status(void);
void  jaw_thrown(V3 p, float reach, int amount);
void  jaw_speared(V3 p, int amount);
float jaw_bone(V3 p, int *bone);
int   jaw_bone_at(int bone, V3 *at, Q4 *turn);
int   jaw_aim(V3 from, V3 dir, float far, V3 *out);
int   jaw_touches(V3 p);
int   jaw_message(int from, int host, void **d, int n);
