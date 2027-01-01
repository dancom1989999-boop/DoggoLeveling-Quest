// The map's own houses and trees, for the bosses: they smash them, tear them out, throw them and climb on them. Nothing is really gone:
// a broken one is hidden and comes back after a while. The same rules and message as Ruins.cs of the PC mod.
#pragma once
#include "il2.h"
enum { R_TREE = 1, R_HOUSE = 2, R_OTHER = 4, R_BIG = 8 };    // big ones (towers, the castle) can be stood on, not broken
typedef struct { V3 at, half; int kind; } Ruin;
void ruins_tick(void);
int  ruins_near(V3 p, float far, int kinds, float least_high, Ruin *out);       // the closest one that still stands. 0 = none
int  ruins_tallest(V3 p, float far, Ruin *out);
int  ruins_trees(V3 p, float far, float least_high, V3 *feet, float *high, int most);
void ruins_smash(V3 p, float r, int most);                   // host: these are broken, for everyone
void ruins_fell(V3 at);                                      // host: exactly this one
/// The house that stands, or stood, exactly here, as something of its own that can be moved: the game draws all of them as one piece. 0: not to be had.
void *ruins_copy(V3 at, Ruin *out, V3 *place, Q4 *turn);
void ruins_homes(int *left, int *all);                       // the homes of this map: how many stand, how many there are
void ruins_keep(V3 at, int away);                            // this one is not there for a while, without dust or noise, because something else stands in its place. Everybody does it for himself
int  ruins_last(void);                                       // the kind of the last one that broke
int  ruins_message(int from, int host, void **d, int n);
