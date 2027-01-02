// Soft things in the air: dust with stones in it, smoke, flames, mist, sparks, and the trails behind players.
// Hundreds of small pictures that always look at you, in two shapes, so the headset has little to do.
#pragma once
#include "il2.h"
enum { AIR_CLOUD = 0, AIR_GLOW = 6, AIR_STAR, AIR_FLAME, AIR_FLAKE = 10, AIR_SLIME, AIR_LEAF, AIR_BROWNLEAF, AIR_GEM, AIR_RING };      // the pictures of the sheet
typedef struct { int pic, bright; V3 at, way; float life, from, to, turn, slow, falls; unsigned colour; } Air;      // bright: it shines. colour: 0xRRGGBBAA. slow: how the air stops it. falls: metres a second, each second
void  air_add(const Air *a);
void  air_strip(V3 a, V3 b, float wide, float life, unsigned colour);      // a straight piece of light: lightning is made of them
void  air_dust(V3 at, float size);                           // what a foot or a fist throws up. Big ones have stones, earth and leaves in them
void  air_smoke(V3 at, V3 way, float size, float life, unsigned colour);
void  air_flame(V3 at, V3 way, float size, float life);
int   air_bit(int model, V3 at, V3 way, float life, float from, float to);      // instead of the old simple shapes. 0 = this one stays a shape
void  air_trail(int which, V3 from, V3 to, unsigned *dice);  // a piece of the trail between two places
void  air_tick(float dt);
void  air_forest(int on);                                    // darker, with leaves
unsigned char *forest_picture(int i, int *w, int *format, int *bytes);      // forest.c: unpacks one of its pictures. Free it afterwards
