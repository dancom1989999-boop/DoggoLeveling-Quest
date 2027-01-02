// So players with DoggoLeveling see each other's boomerangs and spears, on Quest and on PC.
#pragma once
#include "il2.h"
void net_init(void);
int  net_start(void);
void net_throw(V3 from, V3 dir, float far);
enum { NET_THROW, NET_SPEAR, NET_BLAST, NET_HIT, NET_WIN, NET_SAY, NET_SHOT, NET_KO, NET_RACE, NET_DONE, NET_ADMIN, NET_BRING, NET_IN, NET_GO, NET_GAME, NET_LOOK, NET_GIFT, NET_DANCE, NET_MEAL, NET_FREED, NET_PET, NET_PETJOY, NET_GAS, NET_KILLS, NET_KILLS_END = NET_KILLS + 6, NET_HITS, NET_HITS_END = NET_HITS + 4, NET_RUSH, NET_CHEST, NET_PARK, NET_HEAL, NET_GAMEWON, NET_SHIGAN, NET_SHIGAN_END = NET_SHIGAN + 4, NET_JOIN, NET_BOSSDEATH, NET_BOSSWON, NET_ADMINKEY = NET_BOSSWON + 16, NET_CHAT, NET_CHAT_END = NET_CHAT + 9, NET_CHATHI, NET_CHATMISS, NET_RECORD, NET_CREEP, NET_CREEP_END = NET_CREEP + 11, NET_CREEPHIT, NET_CREEPHIT_END = NET_CREEPHIT + 3, NET_ELO, NET_ELOKILLS, NET_ELOKILLS_END = NET_ELOKILLS + 6, NET_KINDS };
int   net_allowed(int actor, int what, double wait);        // not more often than this from one player
int   net_few(int actor, int what, int many, double wait);  // some rightly come a few at once, like a cut with both blades: this many, and each only so often
void *net_v3(V3 v);
void *net_float(float v);
void *net_int(int v);
void *net_bool(int v);
void *net_ints(const int *v, int n);
void  net_send(void **what, int n, int sure, int to);
void *net_floats(const float *v, int n);
/// The same in one go. what = its name; format: i int, f number, v V3, b yes or no, s text, 0 nothing, I and F: a list, then how many
int  net_spoke(int actor);                                  // he has sent us something, so he has the mod
void net_hi(void);
void  net_msg(int sure, int to, const char *what, const char *format, ...);
void  net_say(const char *s);
void  net_show(void *text);                                  // a line of text that came in
void  net_extras_to(const char *what, int to);
void  net_extras(const char *what, int number);                  // a message of Doggo Extras without anything else in it
