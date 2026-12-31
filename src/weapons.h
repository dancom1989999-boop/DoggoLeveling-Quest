// The boomerang, mine and those of other players.
#pragma once
#include "il2.h"
void weapons_init(void);
void weapons_tick(float dt);
void boom_seen(int by, V3 from, V3 dir, float far);                             // another player's throw: only a picture here
/// Which buttons fire it. which: 0, the boomerang; part: 0 press, 1 hold
const char *weapon_button(int which, int part);
void weapon_next_button(int which, int part);
