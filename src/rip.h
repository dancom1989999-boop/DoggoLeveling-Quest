// What the Wall Ripper does to Shiganshina: the back wall is torn in two and pulled apart, and every house flies to the walls.
// The wall's shape is read from the game's own files (wallfile.c). When the boss is gone, all of it goes back.
#pragma once
#include "il2.h"
int  rip_map(void);                                          // this is Shiganshina
void rip_drive(float wall, double thrown_at);                // every frame while it is here. wall: 0 shut to 1 torn open; thrown_at: when the houses flew, 0 = not yet
void rip_tick(float dt);
void rip_clear(void);                                        // another level
int  rip_wall_open(void);                                    // the wall could really be opened
