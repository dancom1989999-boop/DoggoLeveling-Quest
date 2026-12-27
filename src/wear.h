// Custom blades and capes from the shop. Players with DoggoLeveling see each other's.
#pragma once
typedef struct { int cape; const char *id, *name; int price, colour; float glow, from; int pic; } Wear;
extern const Wear wears[];
extern const int wear_count;
void wear_init(void);
void wear_tick(void);
int  wear_have(int i);
int  wear_worn(int i);
void wear_use(int i);                                        // buys it, puts it on, or takes it off
const char *wear_key(int i);                                 // its name in the save
