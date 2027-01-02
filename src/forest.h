// The better Titan Forest: the map goes on far behind its old edge, with new trees, houses, refill stations and titans.
#pragma once
#include "il2.h"
void forest_tick(float dt);
int  forest_wanted(void);                                    // is it switched on: in a server by the host, alone by me
void forest_switch(void);
void forest_again(void);                                     // other graphics: pictures, floor and far trees are made again
int  forest_limit(void);                                     // how many titans at once
void forest_next_limit(void);
int  camp_wanted(void);                                      // Foxwood Camp: the better Training map. 1 the whole one, 2 the small one
int  camp_shown(void);
void camp_switch(void);
int  camp_looks(void);                                       // only the better look, for you alone
void camp_next_look(void);
const char *camp_look_status(void);
const char *camp_status(void);
int  town_looks(void);                                       // the new look of Shiganshina, for you alone
void town_next_look(void);
const char *town_status(void);
void cave_next_look(void);                                   // the new look of Crystal Caverns
const char *cave_status(void);
int  cave_deep(void);                                        // Deep Caverns, for everyone with the mod: is it switched on
int  cave_deep_can(void);                                    // is the file for it there
int  cave_deep_here(void);                                   // does it stand now
void cave_deep_switch(void);
int  cave_ember(void);                                       // Ember Caverns: another cave, as big as the old one
void cave_ember_switch(void);
int  cave_blue(void);                                        // the old map in blue crystal, for me alone
void cave_blue_switch(void);
const char *cave_blue_status(void);
const char *cave_ember_status(void);
const char *cave_deep_status(void);
int  town_map_wanted(void);                                  // the new Shiganshina, for everyone with the mod
void town_map_switch(void);
int  town_old_here(void);                                    // the Shiganshina of the old game stands here
void town_old_switch(void);
const char *town_old_status(void);
int  town_old_titan(V3 *at);                                // the game wants to make a titan: 0 let it, 1 an old one here instead, -1 none now
void town_titans_switch(void);
const char *town_titans_status(void);
const char *town_map_status(void);
int  town_wall(void);                                        // is our wall there
void town_lay(V3 p, V3 n, float *uv);
void town_show(int on);                                      // our wall, while breach.c has a hole in a copy of the wall
void town_gate(int stands);                                  // the gatehouse of the better map, where breach.c opens the gate
void town_keep(V3 at, int away);                            // our building at this place is away while something else stands there
void town_dress(void *piece);
void town_light(void *mesh, const V3 *v, const V3 *n, V3 at, int vn);
void town_watch(void);
int  utgard_wanted(void);                                    // the better Utgard map. 1 the game's castle made better, 2 Greywatch, a bigger one of our own
int  utgard_shown(void);
void utgard_switch(void);
int  utgard_looks(void);                                     // only the better look, for you alone
void utgard_next_look(void);
const char *utgard_look_status(void);
const char *utgard_status(void);
int  forest_here(void);                                      // the same as forest_shown, but only the forest
int  forest_shown(void);                                     // 0 no, 1 only the better look, 2 all of it
int  forest_mine(void);                                      // I decide: the host, or alone
int  forest_looks(void);                                     // only the better look, for me alone, when the forest itself is off
void forest_next_look(void);
V3   forest_around(V3 p, V3 goal, float wide, float step);   // out of trunks and houses, around them towards the goal. The same place if nothing is there
V3   route(const float *circles, int n, V3 p, V3 goal, float wide);   // the way around what is solid: the next place on it
V3   forest_clear(V3 p, float wide);
int  forest_touch(V3 p, float wide);
void *forest_house_material(void);
// For the Giant Lumberjack: the trees of the new part. Everybody has the same ones, with the same numbers.
int  forest_tree_is(int i);                                  // there is a tree with this number
int  forest_tree_stands(int i);
V3   forest_tree(int i, float *thick, float *high);
int  forest_tree_near(V3 p, float least, float most);
int  forest_tree_any(V3 p, float most);
void forest_tree_fell(int i, int felled);
void forest_trees_back(void);
int  forest_trees_felled(int *out, int most);
void *forest_tree_look(int i);
float forest_tree_yaw(int i);
void forest_tree_lean(int i, float side, float deg);
void forest_shake(V3 p, float much);
int  forest_giant(V3 *at, float *yaw);
const char *forest_status(void);
// walk.inc: titans on our maps, and the way there for bosses
int   walk_start(void);                                      // its hook
int   walk_on(void);                                         // our own ground is there
int   walk_has(void *titan);                                 // this one is led by me: its own walking is switched off, but it is not busy
int   walk_corner(V3 from, V3 to, V3 *corner);               // where a boss walks to next. 0: straight on
int   walk_ground(V3 p);                                     // titans can walk here. -1: ask the game
int  forest_unpack(const unsigned char *from, int most, unsigned char *to, int bytes);
void *forest_corner(void *picture, float r, float g, float b);
int   forest_lit(void);
void  forest_only_once(void *mesh);
