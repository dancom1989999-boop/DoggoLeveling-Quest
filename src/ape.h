// The Beast Titan of Attack on Quest 0.5.0h: its real model, pictures, moves and voice, made by the makers of Attack on Quest and used with their permission.
// The same fight and messages as BeastTitan.cs of the PC mod.
#pragma once
#include "il2.h"
#define B_APE 13                                             // his place in the list of bosses
enum { APE_COME = -1, APE_SLAM = 7, APE_GRAB = 8, APE_THROW = 9, APE_SWEEP = 17 };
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
void  ape_speared(V3 p, int amount);
float ape_bone(V3 p, int *bone);
int   ape_bone_at(int bone, V3 *at, Q4 *turn);
int   ape_aim(V3 from, V3 dir, float far, V3 *out);
int   ape_touches(V3 p);
int   ape_message(int from, int host, void **d, int n);
// the game's own lightning, blood, dust and sounds, also for the Attack Titan
enum { E_LIGHTNING, E_BOLT, E_BLOOD, E_DUST, E_FOOT, EFFECTS };
enum { S_THUNDER, S_BOLTS, S_FALL, S_DEAD, S_STEP, CLIPS };
void  ape_borrow(void);
void *ape_effect(int which, V3 at, float size, float seconds);
void *ape_clip(int which);
void  ape_thunder(V3 p);
void  ape_blood(V3 p, int n);
void *ape_stone(int which, V3 at, float wide);               // a stone, this many metres wide. which: 0 a boulder, 1 to 4 broken pieces
void  ape_torn(V3 p, float size);                           // torn up ground
