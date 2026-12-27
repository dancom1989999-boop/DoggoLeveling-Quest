// What you can buy for the dungeon: a long sword, a war hammer, a bow, four staffs with spells, a shield and armour. The same as Arms.cs of the PC mod.
#pragma once
#include "il2.h"
#define ARMS 8
typedef struct { const char *name, *about; int price, model; } Arm;
extern const Arm arms[ARMS];
int  arms_owned(int w);
int  arms_mine(void);                                        // what is in my hand. 0 = the blades
void arms_use(int w);                                        // buys it if needed, then takes it
int  arms_shield(void);                                      // 0 not bought, 1 bought, 2 on my arm
void arms_use_shield(void);
int  arms_armour(void);                                      // 0 to 3: health on top of the first 3
int  arms_armour_price(void);
void arms_buy_armour(void);
#define SHIELD_PRICE 2500
void arms_tick(float dt);
void arms_clear(void);
int  arms_block(V3 from);
int  arms_message(int from, void **d, int n);
