// The Frost Titan, and what the Mountain Titan (mountain.c) shares with it: places, effects and menu calls. The same fights as in the PC mod, over the same messages, so everyone with DoggoLeveling can join in.
#pragma once
#include "il2.h"
#define BOSSES 20
void  frost_init(void);
void  frost_tick(float dt);
void  frost_summon(int which);                               // host only
int   hard_of(int which);                                    // this one is the hard version here
void  hard_set(int which, int on);
#define HARD_ARMOURED 24                                     // the game's own Armoured Titan has a bit there too: hard = he wears his plates when the host's black flare calls him. See plates.inc
void  hard_set_armoured(int on);
void  bosses_pair(int which);                                // this one and the Frost Titan at once
void  bosses_rush(void);                                     // all of them, one after the other, with a clock
void  bosses_won(void);
int   bosses_rushing(void);
void  bosses_over(int seconds);
void  frost_dismiss(void);
void  frost_weaken(int percent);
void  frost_go(void);                                        // takes me close to it, or to its place
void  frost_set_place(int here);
const char *frost_where(void);
int   frost_here(void);
int   frost_which(void);                                     // the one that is here now, in the order of the menu. -1 none
int   frost_whole(void);                                     // for the host: one boss, on its own and with all of its health
int   frost_kind(void);
const char *boss_name(int which);
const char *frost_status(void);
float frost_slow(void);                                      // its cold breath: my running speed
int  frost_aim(V3 from, V3 dir, float far, V3 *out);
int   frost_touches(V3 p);                                   // a spear explodes on it
void  frost_speared(V3 p, int amount);                       // a thunder spear went off here
int   frost_bone(V3 p, int *bone);                           // the bone of a flare boss closest to it: which boss, or -1
int   frost_bone_at(int boss, int bone, V3 *at, Q4 *turn);
void  frost_thrown(V3 p, float reach, int amount);           // my boomerang or spear came by here
int   frost_message(int from, int host, void **d, int n);    // 1 if it was one of its messages
// for mountain.c
void  frost_as_mountain(void);                               // from now on what flies around is earth, stone and roots
float frost_crowd(int which);
int   frost_slots(void);                                     // for so many players this server is made
void  frost_announce(const char *s);
void  frost_puff(V3 p, float size, float time);
void  frost_fog(V3 p, V3 way, float time, float size);
void  frost_shards(V3 p, int n);
void  frost_root(V3 p, double after);
void  frost_boulder(V3 p, double after);
void  frost_ring(V3 p);
void  frost_hurt_me(void);
void  frost_list(unsigned char *list);                       // which bosses are here, one flag for each
int   frost_alone(void);
void  frost_arrives(int i, V3 p);
int   frost_taken(int which);
void  frost_dismiss_one(int which);                          // one of those who come with a flare. The others stay
int   frost_hurt_by(const char *what, int boss);
int   frost_got(const char *words);                        // something that is not a boss: a flare
uint32_t frost_bar(uint32_t *fill);
void frost_again(void);                                    // other graphics: it is built again
