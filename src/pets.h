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
// After the PETS of models.h come the small bosses, one for each boss. You get it for beating him PET_WINS times on hard.
#define PET_WINS 5
extern const int pets_n;
const char *pet_id(int i);
const char *pet_name(int i);
int  pet_boss(int i);                     // which boss, -1 = it is another pet
int  pet_wins(int i);                     // how often he was beaten on hard, up to PET_WINS
void pet_boss_beaten(const char *stat);
