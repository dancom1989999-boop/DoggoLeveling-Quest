// The Beast Titan of Attack on Quest 0.5.0h: its real model, pictures, moves and voice, made by the makers of Attack on Quest and used with their permission.
// The same fight and messages as BeastTitan.cs of the PC mod.
#pragma once
#include "il2.h"
#define B_APE 13                                             // his place in the list of bosses
enum { APE_COME = -1, APE_SLAM = 7, APE_GRAB = 8, APE_THROW = 9 };
void  ape_init(void);
void  ape_tick(float dt);
void  ape_again(void);                                       // other graphics: he is built again
void  ape_summon(V3 where, V3 from);                         // host only
void  ape_dismiss(void);
void  ape_weaken(int percent);
void  ape_order(int what);                                   // the host tells him what to do
int   ape_here(void);
V3    ape_at(void);
const char *ape_status(void);
void  ape_thrown(V3 p, float reach, int amount);
int   ape_aim(V3 from, V3 dir, float far, V3 *out);
int   ape_touches(V3 p);
int   ape_message(int from, int host, void **d, int n);
