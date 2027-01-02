// What the places of the games look like: shapes with their light in them, made by tools/arenas. What you bump into stays in the .txt files.
#pragma once
#include "il2.h"
int  arenart_can(int kind, int room);                        // there is a good look for it, and this game can show it
void arenart_want(int kind, int room, V3 at, int theme);     // from now on this one; it comes within a moment
void arenart_none(void);
void arenart_tick(int inside);                               // every frame
int  arenart_up(void);                                       // how many shapes are there, for the test
void *arenart_melt(void);                                   // glowing lava, 0 if this game can not show it
