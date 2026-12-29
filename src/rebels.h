// Captain Rusk: she gives a speech on the parade ground of Foxwood Camp, points at a player, and all her soldiers come for you. Only on Training.
// The same fight and messages as Rebels.cs of the PC mod.
#pragma once
#include "il2.h"
#define B_RUSK 12                                            // her place in the list of bosses
void  rebels_init(void);
void  rebels_tick(float dt);
void  rebels_again(void);                                    // other graphics: it is built again
void  rebels_summon(void);                                   // host only
void  rebels_dismiss(void);
void  rebels_weaken(int percent);
int   rebels_here(void);
V3    rebels_at(void);                                       // a free place in front of the platform
const char *rebels_status(void);
void  rebels_thrown(V3 p, float reach, int amount);
int   rebels_aim(V3 from, V3 dir, float far, V3 *out);
int   rebels_touches(V3 p);
float clear_way(V3 from, V3 way, float far);                 // how far until something solid
int   rebels_message(int from, int host, void **d, int n);
