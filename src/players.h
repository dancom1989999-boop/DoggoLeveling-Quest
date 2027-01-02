// Who is in the room, where they are, and what they tell about themselves.
#pragma once
#include "il2.h"
typedef struct { int actor; int mine, master; V3 head; int seen; char pet[24]; int pet_at, pet_size; int handle, elo, elo_cheats, grip, blade, cape, cloak, avatar, extras, has_mod, pick, version, hands, plays, left, gun, arm, spears, spear_n, look, prop, clan_week, clan_kills; char clan[6], ver[12], on[8]; uint32_t h_assign, h_player, h_tag, h_head;  char code[8], find[6]; } Person;   // version 126 = 1.26
extern Person people[24];
extern int people_n, my_actor, am_host, in_room;
void players_init(void);
void players_tick(void);
void players_soon(void);                                     // look again in the next frame
void players_now(void);                                      // or at once
int  person_of(int actor);                                   // place in people, or -1
const char *person_name(int actor);
void players_tell(void);                                     // what I published goes out, at the end of the frame
void publish_int(const char *key, int v);
void publish_text(const char *key, const char *v);
void publish_bool(const char *key, int v);
// What the room remembers. Only the host changes it.
void *room_prop(const char *key);
void *props_get(void *props, const char *key);               // one of the things in a list that Photon keeps
void room_put(const char *key, void *value, const char *key2, void *value2);
int  room_people(void);
void room_clean(void);                                       // the open place and the running game are over
void text_plain(void *str, char *out, int size);              // a text from another player, without anything the menu would read as an order
void room_text(const char *key, char *out, int size);
int  room_flag(const char *key);
int  mods_locked(void);                                      // somebody here has no DoggoLeveling: no perks, boomerang or thunder spears
const char *mods_lock_text(void);
void mods_say_locked(void);                                  // I pressed the button of something that is locked
int  my_head(V3 *at, float *yaw);
int  my_eyes(V3 *at, Q4 *turn);                               // the same, with how my head is turned and tilted
int  person_hand(int i, int right, V3 *at, Q4 *turn);
void *person_holds(int i, int right);                        // the transform that moves with it
int  person_head(int i, V3 *at, Q4 *turn);                   // another player's head as the game shows it: where it is and how it is turned         // another player's hand, by their blade
enum { ROOM_OPEN, ROOM_PRIVATE, ROOM_ALONE };
int room_kind(void);                                         // in the list of servers, not in it, or only the game that runs as a server for me alone
void *room_name(void);                                       // the server's name, a String
int room_max(void);                                          // for how many players the server is made, 0 = it does not say
