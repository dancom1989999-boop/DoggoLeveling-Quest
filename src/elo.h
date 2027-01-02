// The ranked kill race of two players, with Elo points. The same as Elo.cs of the PC mod.
#pragma once
#include "il2.h"
#define ELO_MAPS 5
extern const char *const elo_maps[ELO_MAPS];
void elo_init(void);
void elo_tick(float dt);
int  elo_on(void);                                           // a race is on in this server, or about to be
int  elo_waiting(void);                                      // no new titans yet
int  elo_mine(void);                                         // I am one of the two
int  elo_asked(void);                                        // somebody asks me
const char *elo_ask_text(void);
void elo_answer(int yes);
void elo_ask(int actor);
int  elo_asked_him(int actor);
int  elo_points(void);
int  elo_of(int actor);                                      // 0 = his version has no ranked race
int  elo_cheats(int actor);
int  elo_change(int winner, int loser, int ws, int ls);
int  elo_map(void);
void elo_next_map(void);
int  elo_goal(void);
void elo_next_goal(void);
void elo_kill(int thrown);
void elo_give_up(void);
const char *elo_status(void);
const char *elo_record(void);
int  elo_message(int from, int host, void **d, int n);
void elo_sweep(void);                                        // host: the titans from before go, for a kill race too
