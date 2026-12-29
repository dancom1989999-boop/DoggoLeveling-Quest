// Four bosses built from simple shapes: the Monkey King, the Storm Roc, the Sand Wyrm and the Widow Queen. The same fights and messages as
// Beasts.cs of the PC mod. Also the dangers on the ground and in the air that they, and the monsters of the dungeon, make.
#pragma once
#include "il2.h"
enum { B_MONKEY, B_ROC, B_WYRM, B_WIDOW, B_KRAKEN, B_DRAGON, B_GOLEM, B_SAMURAI, B_RIPPER, B_JACK, BEASTS };
void  beasts_init(void);
void  beasts_again(void);
void  beasts_tick(float dt);
void  beasts_summon(int which, V3 where, V3 from);           // host only. from = where the one who called it stands
void  beasts_dismiss(void);
void  beasts_weaken(int percent);
int   beasts_here(void);
int   beasts_now(void);
V3    beasts_at(void);
const char *beasts_name(int which);
const char *beasts_status(void);
float beasts_slow(void);                                     // stuck in a web: my running speed
int   beasts_aim(V3 from, V3 dir, float far, V3 *out);
int   beasts_touches(V3 p);                                  // a spear explodes on it
void  beasts_thrown(V3 p, float reach, int amount);
int   beasts_message(int from, int host, void **d, int n);
// What can hit you. fx: 0 = a boss got you, 1 = a web, 2 = something in the dungeon
enum { H_NONE, H_TREE, H_SHOT, H_RING, H_ZONE };
void  hazard(int type, int model, V3 a, V3 b, double t0, double t1, double t2, float r, float h, V3 scale, int mark, int fx);
extern int hazard_owner;                                     // whose danger the next ones are (a monster of the dungeon), 0 = nobody's
void  hazards_stop(int owner);                               // it is dead or was interrupted: its dangers are gone
void  hazards_clear(void);
void  beast_bit(int model, V3 where, V3 way, float time, float size, float grow, int falls);
float floor_at(V3 p, float near);
// from frost.c
int   boss_place(V3 *p);
float boss_facing(void);                                     // the way the bosses of the game face on this map
int   hook_layer(void);
void  boss_capsule(void *parent, V3 at, float wide, float high, int layer);
void  beasts_hurt(V3 from);                                  // something of the boss hit me
void  boss_bar(void *parent, V3 a, V3 b, float r, int layer);  // something round between two points of a part, for hooks to hold on to
// from dungeon.c
void  dungeon_hit_me(int hurt, V3 from);
