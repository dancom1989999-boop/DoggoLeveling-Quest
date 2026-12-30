// Grips and handles from the shop. Your choice in the game's own customize menu is never changed.
#pragma once
typedef struct { float r, g, b; } Col;
typedef struct { const char *id, *name; int grip, index, named, achievement, colour; Col (*paint)(float, float); int painted; } Skin;
extern const Skin skins[];
extern const int skin_count;
void skins_init(void);
void skins_tick(void);
int  skin_have(int i);
int  skin_price(int i);
int  skin_worn(int i);
void skin_use(int i);
