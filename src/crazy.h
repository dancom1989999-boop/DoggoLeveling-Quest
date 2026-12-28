// How a Super Abnormal moves: where every part of its body points, worked out from the time alone, so everybody sees the same madness.
#pragma once
#include "vec.h"
enum { C_FLAIL, C_SPRINT, C_FREEZE, C_SPIN, C_BACK, C_CRAB, C_CLUTCH, C_DRUNK, C_GALLOP, C_PUPPET, CRAZY, C_DANCE = CRAZY };
/// Angles: forwards, round, to the side. Arms and legs are directions: x to its right, y up, z forwards. [0] left, [1] right; [0] upper, [1] lower part.
typedef struct { V3 hips, chest, head, arm[2][2], leg[2][2]; } Crazy;
int   crazy_mode(int id, double time, float *in);            // what it does now, and for how long already
Crazy crazy_pose(int mode, float t, float walk);             // walk: goes on with every step, 2 pi = two steps
Crazy crazy_mix(const Crazy *a, const Crazy *b, float k);
#define CRAZY_SLOT 2.8                                       // so long it does one thing
