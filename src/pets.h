// Pets that follow you. They only look nice.
#pragma once
void pets_tick(float dt);
void pets_cheer(void);
int  pet_have(int i);
int  pet_worn(void);                     // -1 = none
void pet_use(int i);                     // buys it, calls it, or sends it home
void pets_again(void);                                    // other graphics: it is built again
