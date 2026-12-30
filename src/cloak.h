// The shapes of the cloaks from the shop. What is on them is picked apart (wear.c): every design fits on every shape.
#pragma once
typedef struct { const char *id, *name; int price; const char *text; } Cloak;
extern const Cloak cloaks[];
extern const int cloak_count;
void cloak_init(void);
int  cloak_have(int i);
int  cloak_worn(void);                                       // its place in the list from 1 on, 0 = the game's own shape
void cloak_use(int i);                                       // buys it, puts it on, or takes it off; -1 = the game's own shape
const char *cloak_key(int i);                                // its name in the save
float *cloak_fit(int which, int w, int h);                    // for glow_picture_by: a design painted again for this shape, 0 = the first
void cloak_dress(void *cloak, void *rend, int which, void *paint);      // paint: the design made for this shape, 0 = what the game's own cloak wears
//       // the cloak of one player; which: from 1 on, 0 = as it was
void cloak_tick(void);                                       // forgets the players who left
