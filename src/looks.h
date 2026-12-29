// Better bosses: see looks.c
#pragma once
#include "il2.h"
void  looks_init(void);
void  looks_tick(void);
int   looks_on(void);
int   looks_all(void);                                       // the host's switch
int   looks_mine(void);                                      // only for me
void  looks_switch_all(void);
void  looks_switch_mine(void);
const char *looks_status(void);
void  looks_again(void);                                     // other graphics
/// The Beast Titan's five parts and four materials. bone: his bones in the order of the mesh.
void *looks_beast(int part, const int *bone, int bones, const void *binds, int *paint, int *paints);
void *looks_paint(int i, void *like);                        // 6 to 9 are his: skin 2, skin 1, skin 3, hair. 0 = not yet
