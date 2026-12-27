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
// An upgrade for each weapon, bought once.
typedef struct { const char *name, *about; int price; } Up;
extern const Up arms_ups[ARMS];
int  arms_up(int w);                                         // 1 = I have it
void arms_buy_up(int w);
// What you are in the dungeon. Free, and you can change it any time.
enum { C_NONE, C_KNIGHT, C_ARCHER, C_MAGE, C_HEALER, CLASSES };
extern const char *const class_names[CLASSES], *const class_texts[CLASSES];
int  arms_class(void);
void arms_next_class(void);
// Things you carry and use up: left trigger = the next one, hold the left grip to take it, let go to throw, or hold a potion to your mouth.
enum { ITEM_POTION, ITEM_BOMB, ITEM_KNIFE, ITEMS };
typedef struct { const char *name, *about; int price, n, most, model; } Item;
extern const Item items[ITEMS];
int  arms_items(int item);
int  arms_room(int item);
void arms_find(int item, int n);
void arms_buy_item(int item);
void arms_stronger(void);                                    // 25% more damage until this dungeon is over
int  arms_boost(int amount);
void arms_new_game(void);
void arms_tick(float dt);
void arms_clear(void);
int  arms_block(V3 from);
int  arms_message(int from, void **d, int n);
