// The better Titan Forest lives: day and night, birds, crickets and fireflies.
#pragma once
#include "il2.h"
void  sky_tick(float dt, int on);                            // on: the forest stands
void  sky_clear(void);
void  sky_next(void);                                        // the host: day and night go round, always day, always night
const char *sky_status(void);
void  sky_burn(float much);                                  // the forest is on fire: a red light, 0 to 1
float sky_dark(void);                                        // 0 by day, 1 at night
