// The dungeon: rooms full of goblins and skeletons, with a mini boss every third room. The same game and messages as Dungeon.cs of the PC mod.
#pragma once
#include "il2.h"
int  dungeon_on(void);                                       // the host runs one now
int  dungeon_room(void);
const char *dungeon_status(void);
void dungeon_clear(void);                                    // the room is rebuilt or gone: its monsters too
void dungeon_begin(int players);                             // host
void dungeon_end(void);
int  dungeon_tick_host(float dt);                            // 0 = it is over
void dungeon_tick(float dt);
void dungeon_attack(int id, int kind, V3 from, V3 to);
void dungeon_cleared(int room, int boss);
int  dungeon_message(int from, int host, void **d, int n);
// from arena.c: the round things in this room that monsters walk around. x, z and how wide, three numbers each
int  arena_obstacles(const float **xzr);
// from progress.c
void pr_dungeon(int room, int boss);
