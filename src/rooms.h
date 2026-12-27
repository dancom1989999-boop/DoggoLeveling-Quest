// What stands in a room of the dungeon besides monsters: the look of the jungle, the ice and the lava, traps, treasure chests, and the merchant
// who comes after each boss. The same as Rooms.cs of the PC mod.
#pragma once
#include "il2.h"
#define SHOP_ROOM 1000                                       // the room number of the shop is this + the room before it
#define LAST_ROOM 30                                         // the dragon
enum { R_STONE, R_JUNGLE, R_ICE, R_LAVA, R_MARKET };
int      rooms_theme(int room);
const char *rooms_name(int room);
uint32_t rooms_tint(uint32_t colour, int room);
void     rooms_build(int room);                              // the arena was just built
void     rooms_clear(void);
void     rooms_tick(float dt, int phase, int hard);          // phase: 0 fighting, 1 a break, 3 the shop
void     rooms_chest(int tier, V3 local);                    // 0 wood, 1 silver, 2 gold
V3       rooms_spot(void);                                   // a place for a chest, away from pillars and traps
int      rooms_coins(int coins, int hard);                   // easy pays less, nightmare more
