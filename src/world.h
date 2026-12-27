// The level: its name, moving me around in it, my hands and buttons.
#pragma once
#include "il2.h"
void  world_init(void);
const char *map_name(void);
int   teleport(V3 to, int feet);                             // feet: that is the floor there. 0 = not now
int   my_place(V3 *at);                                      // where my body is
void  push_me(V3 by);                                        // a bit to the side, not through walls
void  hooks_allowed(int yes);                                // the gas and the hooks; without them this also makes me fall
void  fall_tick(float dt);
int   hand_at(int right, V3 *at, Q4 *turn);
int   trigger(int right);
int   grip(int right);
void  buzz(int right, float strength, float seconds);
void  buzz_tick(void);
int   dead_or_grabbed(void);
int   on_ground(void);                                      // my feet are on something
float blade_force(int right);
int   blade_at(int right, V3 *at);
int   hooks_at(V3 *left, V3 *right);                       // both of my hooks hold on to something: where
/// A line of text in the level, on a new object.
uint32_t sign(const char *name, V3 at, float yaw, float size);
void  sign_text(uint32_t sign, const char *text);
void  sign_gone(uint32_t sign);
// from arena.c
int   in_arena(V3 p);                                        // somewhere in the arena that is open
int   inside(void);                                          // I am in it
