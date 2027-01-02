// The flare gun in a server and what everyone holds: every player sees the same flare, the same ring and the same gun or blades. See flares.c.
#pragma once
void  flares_init(void);
void  flares_tick(void);
void *flares_making(void *name, void *data);                 // I am about to make something for everybody: gives the data that goes along with it
void  flares_made(void *name, void *data, void *go);         // and here it is
void  flares_shot(void *gun);                               // this gun of mine, in a server or alone, has shot just now
void  flares_came(int from, void *event);                    // somebody else made something: what Photon says about it
void  flares_told(int actor, int gold);                      // versions before 1.88 say in a message that their flare is brown or golden
int   flare_ticked(int k);                                   // is this one of ours in my gun: 0 brown, 1 golden, 2 blue, 3 pink
void  flare_flip(int k);
int   flares_kill(void);                                    // the flares of the others can kill me: my own switch
void  flares_kill_flip(void);
const char *flare_calls(int k);
