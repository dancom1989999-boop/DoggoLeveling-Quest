// The better Titan Forest: the map goes on far behind its old edge, with new trees, houses, refill stations and titans.
#pragma once
#include "il2.h"
void forest_tick(float dt);
int  forest_wanted(void);                                    // is it switched on: in a server by the host, alone by me
void forest_switch(void);
void forest_again(void);                                     // other graphics: pictures, floor and far trees are made again
int  forest_limit(void);                                     // how many titans at once
void forest_next_limit(void);
int  forest_shown(void);                                     // 0 no, 1 only the better look, 2 all of it
int  forest_mine(void);                                      // I decide: the host, or alone
int  forest_looks(void);                                     // only the better look, for me alone, when the forest itself is off
void forest_next_look(void);
V3   forest_around(V3 p, V3 goal, float wide, float step);   // out of trunks and houses, around them towards the goal. The same place if nothing is there
V3   forest_clear(V3 p, float wide);
int  forest_touch(V3 p, float wide);
void *forest_house_material(void);
const char *forest_status(void);
