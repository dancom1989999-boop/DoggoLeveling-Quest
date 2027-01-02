// The better maps live: day and night, stars and a moon, birds, crickets and fireflies.
#pragma once
#include "il2.h"
void  sky_place(int place);                                  // which map stands: 0 none, 1 the forest, 2 Training, 3 the keep. The code of each map calls it
int   sky_where(void);
void  sky_far(void *go, void *mesh, void *material);         // after sky_place: far mountains without light (Sprites/Default): they get dark, and the stars stay behind them
void  sky_lamp(V3 at, float size);                           // after sky_place: here is a lamp or a window. It gets a soft light at night
void  sky_tick(float dt);
void  sky_clear(void);
void  sky_again(void);                                       // other graphics
void  sky_next(void);                                        // the host: day and night go round, always day, always night
const char *sky_status(void);
void  sky_burn(float much);                                  // the forest is on fire: a red light, 0 to 1
float sky_dark(void);                                        // 0 by day, 1 at night
void  sky_town(float dark);                                  // night over a map without day and night: 0 to 1
float sky_town_veil(void);                                   // how much of everything that night takes away
