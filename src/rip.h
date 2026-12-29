// What the Wall Ripper does to Shiganshina: the back wall is torn in two and pulled apart, and every house flies to the walls.
// The wall's shape is read from the game's own files (wallfile.c). When the boss is gone, all of it goes back.
#pragma once
#include "il2.h"
int  rip_map(void);                                          // this is Shiganshina
void rip_drive(float wall, double thrown_at);                // every frame while it is here. wall: 0 shut to 1 torn open; thrown_at: when the houses flew, 0 = not yet
void rip_tick(float dt);
void rip_clear(void);                                        // another level
int  rip_wall_open(void);
void *rip_solid(void *mesh, V3 at);                          // stands in the way, but is not drawn
#define RIP_TOWERS 20
int  rip_tower(V3 p);                                        // which tower of rubble this point is in or on, -1 = none. Only once they stand
V3   rip_tower_top(int t);
void rip_shake(double at);
int  rip_bridge_near(V3 p);                                  // the bridge of the map closest to this place that still stands, -1 = none
V3   rip_bridge_at(int i);
void rip_bridge_put(int i, V3 at, Q4 turn);                  // it is carried or thrown: where it is now
void rip_bridge_broke(int i);                                // gone until the boss is
void rip_heard_why(void *text, const char *who);             // another player says why the wall is not torn on their device                                   // everything that was thrown hops for a few seconds                                    // the wall could really be opened
