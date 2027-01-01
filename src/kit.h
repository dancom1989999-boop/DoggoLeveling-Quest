// What all the bosses that come with a flare share. See kit.c
#pragma once
#include "il2.h"
enum { KIT_APE, KIT_EREN, KIT_JAW, KIT_COLOSSAL, KIT_ROD, KIT_YMIR, KIT_FOUNDER, KITS };     // in the order of the menu, from B_APE on
// Rod Reiss, Ymir and Eren are like the two Jaw Titans: one flare, one place in the menu, and the host chooses who comes. Only one of them at a time.
#define B_GIANTS 17
extern const char *const giants[3];
int  giant(void);
int  giant_now(void);                                        // his place in the list of bosses
void giant_pick(int i);
int  giant_here(void);                                       // one of them is here or on his way
void kit_kills(const char *words, int boss);                 // he got me: like one of the game's own bosses
extern int kit_spear_now, kit_spear_hit;                     // a thunder spear goes off just now: what it hurts shows the game's own number. hit: it has hurt something
void kit_cut(V3 at, float amount);                           // blood, and never the same sound twice in a row
void kit_dull(V3 at);                                        // a place where nothing can hurt him
// Voices: for everything he says there are up to three sounds, and he doesn't take the last one again.
typedef struct { const char *file[4][3]; float loud[4]; int last[4], what, k, from; } Voice;
void kit_say(Voice *v, int what, V3 at, float near);
void kit_follow(Voice *v, V3 at);
void kit_hush(Voice *v);
// His glance, his weight and how he takes a blow: on top of the moves
typedef struct { V3 at; Q4 q; } KitBone;                     // a bone in the world
typedef struct { int parent; V3 at; Q4 turn; } KitRest;      // as it lies in the packs
typedef struct { V3 ahead, bend, speed, last; int known; float up, side, lean, pitch, spin, was, look; } Life;
void kit_struck(Life *l, float syaw, V3 root, V3 at, float how);
/// looks: how much he looks at it, 0 to 1. gives: how much his back moves with his weight, 0 to 1. slow: 1 for 20 metres, more for a bigger one
void kit_life(Life *l, KitBone *w, const void *rest, int bones, V3 root, float syaw, int chest, int neck, int head, V3 eyes, float looks, float gives, float slow, float dt);
// Several at once
int  kit_is(int i);
V3   kit_at(int i);
int  kit_many(void);
V3   kit_free(int me, V3 place);                             // where the next one can come
V3   kit_apart(int me, V3 p, float dt);                      // for the host: two of them don't stand in one another
// How they come and how they go
typedef struct { double comes, goes, next; int bang; } Passage;
int   kit_new(const Passage *p);                             // he has not come out of his bolt yet
int   kit_going(const Passage *p);
int   kit_gone(const Passage *p);
void  kit_come(Passage *p, int which, V3 at);
void  kit_go(Passage *p, int which, V3 at);
float kit_size(const Passage *p, float over, float lasts);   // how big he is just now. over: so long he has been beaten, -1 not. lasts: when he is gone then
float kit_sinks(int which, float over, float lasts);         // so deep he has sunk while he turns into steam
void  kit_steam(Passage *p, int which, const KitBone *w, int bones, V3 at, float over, float lasts);
void  kit_call(int which, V3 at);                            // for the host: he is on his way
void  kit_cancel(int which);
int   kit_comes(int which);                                  // -1: any of them
void  kit_clear(void);
void  kit_fling(V3 me, V3 from, float metres);               // a great blast: off my ropes and far away, but not dead
void  kit_burst(int which, V3 at, float how);                // a flash, bolts, and a ring of dust
void  kit_tick(void);
int   kit_message(int from, int host, void **d, int n);
extern float kit_left[KITS];                                 // how much health each of them has left
