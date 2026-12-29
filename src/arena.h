// The gym, the paintball map and the flag arena: high above the level, only one at a time. The same places and messages as in the PC mod.
#pragma once
#include "il2.h"
enum { A_NONE, A_GYM, A_PAINT, A_FLAGS, A_COLOS, A_FORT, A_DUNGEON, A_ZOMBIES, A_CASTLE, A_HALL, A_PARKOUR, A_LOBBY, A_VILLAGE, A_KINDS };
#define A_FIGHTS(k) ((k) == A_DUNGEON || (k) == A_ZOMBIES || (k) == A_CASTLE)       // where dungeon.c runs the monsters
typedef struct { int kind, n; V3 at; } Mark;                 // a place that a game needs to know: a checkpoint, a target, a stand
int  arena_marks(const Mark **m);
int  arena_room(void);                                       // which version of it stands here: the room of the dungeon, open doors, the sport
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
void arena_spot_for(int actor, int side, int k);              // host: one player who comes later
void paint_join(int actor, int side);                        // host: into the game that is on, or to the other side
void ctf_join(int actor, int side);
void dodge_join(int actor, int side);                        // from the next round on
void arena_spots(const Teams *t);                            // host: everyone to their own base
void arena_room_put(int n);                                  // host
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
enum { P_TEAMS, P_GUNS, P_PROPS };
void paint_begin(const Teams *t);
void paint_begin_as(const Teams *t, int style, float wait);  // gun game: everyone for themselves, a hit gives the next gun. Prop hunt: side 1 hides
int  paint_is_prop(int actor);
int  paint_hunt(void);                                       // prop hunt is on
int  paint_level(int actor);
int  paint_props(void);                                      // how many still hide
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
