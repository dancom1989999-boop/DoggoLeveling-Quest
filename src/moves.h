// How the big bosses move: walking with feet that stay where they are put, and the moves from moves.txt.
#pragma once
#include "vec.h"
enum { C_DIP, C_SINK, C_LEAN, C_TWIST, C_ROLL, C_HEAD, C_TURN, C_AR, C_SR, C_ER, C_AL, C_SL, C_EL, C_RZ, C_RY, C_LZ, C_LY, CHANNELS };
enum { MV_STOMP, MV_THROW, MV_BREATH, MV_LEAP, MV_RAIN, MV_BEAM, MV_SWIPE, MV_BURST, MV_RISE, MV_ROAR, MV_HURT, MV_DIE, MOVES };
typedef struct { float hip, knee, ankle, toe, heel; } Legs;  // heights above the ground, and how far the foot reaches, in metres
typedef struct {
    float phase, speed, turning, now[CHANNELS], shake, shake_v, lookx, looky;
    int started, step;                                       // step: 1 right, 2 left foot came down in this frame
} Walk;
typedef struct { float dip, body[3], head[3], ur[3], ul[3], fr, fl, tr, tl, sr, sl; } Pose;
void moves_init(void);
float move_time(int move);
/// speed forward in m/s, turning in degrees/s, look = where its head should turn (degrees), rough = 0..1 trembling
void move_pose(Walk *w, const Legs *legs, int move, float at, float dt, float t, float speed, float turning, float lookx, float looky, float rough, Pose *out);
