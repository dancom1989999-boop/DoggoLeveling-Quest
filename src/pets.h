// Pets that follow you. They only look nice.
#pragma once
void pets_tick(float dt);
void pets_cheer(void);
int  pet_have(int i);
int  pet_worn(void);                     // -1 = none
void pet_use(int i);                     // buys it, calls it, or sends it home
int  pet_angle(void);                     // where it is around you: 0 in front, 90 right, 180 behind
void pet_next_angle(void);
const char *pet_side(int angle);         // the same in words
int  pet_percent(void);                  // how big it is
void pet_next_size(void);
int  pets_message(int from, void **d, int n);
void pets_again(void);                                    // other graphics: it is built again
