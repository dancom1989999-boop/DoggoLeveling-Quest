// Who is in the room, where they are, and what they tell about themselves.
#pragma once
#include "il2.h"
typedef struct { int actor; int mine, master; V3 head; int seen; char pet[24]; int pet_at, pet_size; int handle, grip, blade, cape, has_mod, version, plays, left, gun, arm, look, prop, clan_week, clan_kills; char clan[6]; uint32_t h_assign, h_player, h_tag, h_head; } Person;   // version 126 = 1.26
extern Person people[24];
extern int people_n, my_actor, am_host, in_room;
void players_init(void);
void players_tick(void);
int  person_of(int actor);                                   // place in people, or -1
const char *person_name(int actor);
void publish_int(const char *key, int v);
void publish_text(const char *key, const char *v);
void publish_bool(const char *key, int v);
// What the room remembers. Only the host changes it.
void *room_prop(const char *key);
void room_put(const char *key, void *value, const char *key2, void *value2);
int  room_people(void);
int  my_head(V3 *at, float *yaw);
int  person_hand(int i, int right, V3 *at, Q4 *turn);
int  person_head(int i, V3 *at, Q4 *turn);                   // another player's head as the game shows it: where it is and how it is turned         // another player's hand, by their blade
