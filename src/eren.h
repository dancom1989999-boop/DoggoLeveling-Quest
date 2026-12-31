// The Attack Titan: the model out of the menu of Attack on Quest 0.3.1 with the moves the game's own titans had there, made by the makers of Attack on Quest and used with
// their permission. The same fight and messages as AttackTitan.cs of the PC mod.
#pragma once
#include "il2.h"
#define B_EREN 14                                            // his place in the list of bosses
enum { EREN_COME = -1, EREN_HOOK = 5, EREN_KICK = 7, EREN_JUMP = 8, EREN_STOMP = 9, EREN_COMBO = 14, EREN_ROAR = 11, EREN_CHARGE = 16, EREN_HAMMER = 17, EREN_POUND = 23, EREN_LEAP, EREN_BITE, EREN_BACKFIST, EREN_HURL };
void  eren_init(void);
void  eren_tick(float dt);
void  eren_again(void);                                      // other graphics: he is built again
void  eren_summon(V3 where);                                 // host only
void  eren_dismiss(void);
void  eren_weaken(int percent);
void  eren_order(int what);                                  // the host tells him what to do
int   eren_here(void);
V3    eren_at(void);
const char *eren_status(void);
void  eren_thrown(V3 p, float reach, int amount);
void  eren_speared(V3 p, int amount);
float eren_bone(V3 p, int *bone);
int   eren_bone_at(int bone, V3 *at, Q4 *turn);
int   eren_aim(V3 from, V3 dir, float far, V3 *out);
int   eren_touches(V3 p);
int   eren_message(int from, int host, void **d, int n);
