// What a game shows before your eyes: its name, the time that is left, the score, the count down, who is it, and how it ended. The host writes it into the room.
#pragma once
#include "il2.h"
/// Host: what everyone sees now. go and ends: when it begins and when it is over, in my own time (now_s), 0 = no such thing. its: players with a mark over their heads; mark: 'T' it, 'S' seeker, 'L' in the lead.
void hud_say(const char *game, double go, double ends, int mark, const int *its, int its_n, const char *text);
void hud_over(const char *how);                              // host: the game has ended like this
void hud_lava(int on, float base);                           // host: the lava begins here and rises
int  hud_lava_level(float *y);                               // everyone: how high it stands now
void hud_tick(float dt);
