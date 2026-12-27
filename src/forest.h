// The better Titan Forest: the map goes on far behind its old edge, with new trees, houses, refill stations and titans.
#pragma once
void forest_tick(float dt);
int  forest_wanted(void);                                    // is it switched on: in a server by the host, alone by me
void forest_switch(void);
int  forest_limit(void);                                     // how many titans at once
void forest_next_limit(void);
int  forest_shown(void);                                     // it stands now
const char *forest_status(void);
