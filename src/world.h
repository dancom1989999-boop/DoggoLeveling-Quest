// The level: its name, moving me around in it, my hands and buttons.
#pragma once
#include "il2.h"
void  world_init(void);
const char *map_name(void);
void map_frame(int begins);                                   // around my own frame: the name is asked for only once
int   teleport(V3 to, int feet);                             // feet: that is the floor there. 0 = not now
int   my_place(V3 *at);                                      // where my body is
void  push_me(V3 by);                                        // a bit to the side, not through walls
int   damage_size(void);                                     // how big the number of a hit is, in percent
void  damage_next(void);
void  damage_tick(int at_once);
void  hooks_drop(void);                                      // both of my hooks let go
void  hooks_allowed(int yes);                                // the gas and the hooks; without them this also makes me fall
void  fall_tick(float dt);
int   hand_at(int right, V3 *at, Q4 *turn);
int   trigger(int right);
int   grip(int right);
void  buzz(int right, float strength, float seconds);
void  buzz_tick(void);
int   im_dead(void);
int   dead_or_grabbed(void);
int   on_ground(void);                                      // my feet are on something
float blade_force(int right);
int   blade_at(int right, V3 *at);
// My blades on a boss, by the rules of the game itself: see Cuts.cs of the PC mod
void *game_part(void *go, void *type);                         // a component of this object, or 0
enum { CUT_FROST, CUT_BEAST, CUT_MOUNTAIN, CUT_RUSK, CUT_APE, CUT_EREN, CUT_JAW, CUT_COLOSSAL, CUT_ROD, CUT_YMIR, CUT_FOUNDER, CUT_PAST /* a place of one of them where nothing counts */, CUT_CREEP, CUT_BOSSES, WEAR_ARMOUR = 2, WEAR_WEAK = 6 };
int   blade_edge(int right, V3 at[5]);                       // five points from the handle to the tip; 0 = there is no blade that can cut
int   blade_power(int right);                                // how fast it is: that is the damage, there is no least speed
int   blade_in(int boss, int right);                         // it is in it now. 1 only when it has just gone in
void  blade_number(int force);                               // only the game's number for a hit
void  blade_done(int right, int force, int wear);            // the cut counts: it wears off, and the game shows its number
int   hooks_at(V3 *left, V3 *right);                       // both of my hooks hold on to something: where
/// A line of text in the level, on a new object.
uint32_t sign(const char *name, V3 at, float yaw, float size);
void  sign_text(uint32_t sign, const char *text);
void  sign_gone(uint32_t sign);
// from arena.c
int   in_arena(V3 p);                                        // somewhere in the arena that is open
int   inside(void);                                          // I am in it
