// How a Super Abnormal moves: where every part of its body points, worked out from the time alone, so everybody sees the same madness.
#pragma once
#include "vec.h"
enum { C_FLAIL, C_SPRINT, C_FREEZE, C_SPIN, C_BACK, C_CRAB, C_CLUTCH, C_DRUNK, C_GALLOP, C_PUPPET, C_STARE, C_STALK, C_LOOM, CRAZY, C_DANCE = CRAZY, C_EAT, C_CHEW, C_PLAIN };
/// C_PLAIN: every now and then it is a titan like any other, so you can hit it.
/// Angles: forwards, round, to the side. Arms and legs are directions: x to its right, y up, z forwards. [0] left, [1] right; [0] upper, [1] lower part.
/// look: how much its face follows you. jaw: how far its mouth is open. reach: the hand that holds somebody, 1 = in front of its face, 2 = in its mouth.
typedef struct { V3 hips, chest, head, arm[2][2], leg[2][2]; float look, jaw, reach; } Crazy;
#define CRAZY_FLOATS ((int)(sizeof(Crazy) / sizeof(float)))
int   crazy_mode(int id, double time, float *in);            // what it does now, and for how long already
Crazy crazy_pose(int mode, float t, float walk, int side);   // walk: goes on with every step, 2 pi = two steps. side: 1 = it holds somebody in its right hand
Crazy crazy_mix(const Crazy *a, const Crazy *b, float k);
void  crazy_follow(Crazy *now, Crazy *speed, const Crazy *to, float dt);      // no part of it ever jumps: it speeds up and slows down
float crazy_soft(float now, float *speed, float to, float time, float dt);
#define CRAZY_SLOT 5.4                                       // so long it does one thing
#define CRAZY_BEAT .6f
