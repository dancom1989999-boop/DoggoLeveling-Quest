// A hole in the outer wall of Shiganshina: 0 where the gate is, 1 a wider one to the right of it, where Rod Reiss comes through. For this headset alone: who opens it tells the others himself.
#pragma once
#include "il2.h"
#define BREACH_GATE 0
#define BREACH_SIDE 1
#define BREACH_HOLES 2
#define BREACH_WIDE 56.f                                     // the one at the gate: free from side to side
#define BREACH_WIDE_SIDE 94.f                                // the other one
#define BREACH_HIGH 90.1f
int  breach_map(void);                                       // this level has the wall
int  breach_is(int which);
int  breach_made(int which);                                 // it is really open here, not only wanted
void breach_ready(void);                                     // reads the wall's shape beside the game, so that the hole is there at once
void breach_open(int which, int sudden);
void breach_close(int which);
V3   breach_at(int which);                                   // the ground in the middle of the hole
V3   breach_out(int which);                                  // flat, from the town to outside
V3   breach_along(int which);                                // to the right, for who looks out
V3   breach_top(int which, float along);                     // a place on the top of the wall, so many metres to the right of the middle of the hole
V3   breach_outside(void);                                   // where Rod Reiss appears
#define BREACH_COMES 160.f                                   // so far outside of it
void breach_clear(void);
void breach_tick(void);
