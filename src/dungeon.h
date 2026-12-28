// The dungeon: rooms full of goblins and skeletons, with a mini boss every third room. The same game and messages as Dungeon.cs of the PC mod.
#pragma once
#include "il2.h"
// Also zombies and protect the castle: the same monsters in another place, with waves instead of rooms.
int  zombie_cash(void);                                      // my points
int  zombie_pay(int n);                                      // 0 = not enough
void zombie_door(int i, int who);
int  dungeon_on(void);                                       // the host runs one now
int  dungeon_room(void);
const char *dungeon_status(void);
void dungeon_clear(void);                                    // the room is rebuilt or gone: its monsters too
void dungeon_begin(int players);                             // host
void dungeon_end(void);
void dungeon_left(void);
int  dungeon_tick_host(float dt);                            // 0 = it is over
void dungeon_tick(float dt);
void dungeon_attack(int id, int kind, V3 from, V3 to);
#define MON 16
int  dungeon_fight(void);                                    // I am in the dungeon
int  dungeon_health(int *most);
int  dungeon_hard(void);                                     // 0 easy, 1 normal, 2 nightmare
void dungeon_next_hard(void);                                // the host picks the next one
void dungeon_ask(int what);                                  // from the shop: 1 a heart for the team, 2 the bell
void dungeon_heal(int much);
void dungeon_pots_hit(V3 a, V3 b, float reach);              // something of mine went from a to b: the pots in its way are smashed
int  dungeon_monster(int i, V3 *feet, float *tall, float *wide);       // 0 = there is none with this number, 0 to MON - 1
void dungeon_cut(int i, int amount, int effect);             // effect: 1 slower, 2 stunned, 4 burning, 8 poisoned
void dungeon_thrown(V3 at, float reach, int amount, int effect);
int  dungeon_touches(V3 p);
void dungeon_cleared(int room, int boss);
int  dungeon_message(int from, int host, void **d, int n);
// from arena.c: the round things in this room that monsters walk around. x, z and how wide, three numbers each
int  arena_obstacles(const float **xzr);
// from progress.c
void pr_dungeon(int room, int boss, int hard);
void pr_wave(int mode, int wave, int boss, int hard, int won);          // 1 zombies, 2 the castle
void dungeon_again(void);                                    // other graphics: it is built again
