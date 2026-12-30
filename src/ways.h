// How the bosses find their way.
#pragma once
#include "il2.h"
void  ways_init(void);
V3    ways_corner(int slot, V3 from, V3 to);                 // where to walk to next, on the way the game's own titans would take
void  ways_clear(void);
extern int ways_who;                                         // whose way: 0 Beast, 4 Attack, 5 Jaw, 6 Colossal Titan
int   ways_ground(V3 p);                                     // titans can walk here
float ways_steer(V3 p, V3 to, int *around);                  // which way to turn to get there
V3    ways_step(V3 from, V3 to);                             // where this step really ends
