// How the bosses find their way.
#pragma once
#include "il2.h"
void  ways_init(void);
V3    ways_corner(int slot, V3 from, V3 to);                 // where to walk to next, on the way the game's own titans would take
void  ways_clear(void);
float ways_steer(V3 p, V3 to, int *around);                  // which way to turn to get there
V3    ways_step(V3 from, V3 to);                             // where this step really ends
