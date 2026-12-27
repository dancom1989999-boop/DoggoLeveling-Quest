// The gym, the paintball map and the flag arena: high above the level, only one at a time. The same places and messages as in the PC mod.
#pragma once
#include "il2.h"
enum { A_NONE, A_GYM, A_PAINT, A_FLAGS, A_COLOS, A_FORT, A_DUNGEON, A_KINDS };
int  arena_paints(void);                                     // one of the two paintball maps is open
typedef struct { int n, actor[24], side[24]; } Teams;        // side 0 red, 1 blue
int  side_of(const Teams *t, int actor);                     // -1 = not in it
void arena_init(void);
void arena_tick(float dt);
int  arena_kind(void);                                       // what is open now
V3   arena_place(void);
void arena_open(int kind);
void arena_close(void);
void arena_enter(void);
void arena_leave(void);
void arena_bring(void);                                      // host: everyone in
void arena_spots(const Teams *t);                            // host: everyone to their own base
void arena_send_to(V3 local);                                // me, to this place in it
V3   arena_base(int side);                                   // in its own space, like all places below
V3   arena_spot(int side, int k);
void arena_score(int red, int blue);                         // host
void arena_count(int side, int points, const char *who);     // host: basketball
const char *arena_status(void);
int  arena_wall(V3 from, V3 to, V3 *hit, V3 *normal);        // world places. 1 = something solid is in between
int  arena_message(int from, int host, void **d, int n);
// paint.c
#define PAINT_GUNS 5
typedef struct { const char *name, *about; int price; float speed, drop, every, reload, spread; int mag, pellets, hold; float muzzle; int model; } PaintGun;
extern const PaintGun paint_guns[PAINT_GUNS];
int  paint_gun(void);                                        // the one in my hand
int  paint_gun_owned(int w);
void paint_gun_use(int w);                                   // buys it if needed, then takes it
void paint_begin(const Teams *t);
void paint_end(void);
int  paint_tick_host(void);                                  // 0 = a whole team is gone
void paint_tick(float dt);
void paint_down(int by, int paint);                          // I am knocked out
int  paint_message(int from, int host, void **d, int n);
void paint_clear(void);
const char *paint_best(void);
// ctf.c
void ctf_begin(const Teams *t, float minutes, int guns);
void ctf_end(void);
int  ctf_enough(void);
void ctf_tick(float dt);
void ctf_knock(int who, int by, int tell_them);
int  ctf_on(void);
int  ctf_side(int actor);
float ctf_run(void);
const char *ctf_status(void);
int  ctf_message(int from, int host, void **d, int n);
void ctf_clear(void);
// ball.c: basketball and dodgeball
void balls_build(void);
void balls_gone(void);
void balls_tick(float dt);
void balls_reset(void);                                      // host
int  balls_message(int from, int host, void **d, int n);
void dodge_begin(const Teams *t);
void dodge_round(void);
void dodge_end(void);
int  dodge_winner(void);                                     // host: the team that won the round, or -1
int  dodge_on(void);
void arena_again(void);                                    // other graphics: it is built again
