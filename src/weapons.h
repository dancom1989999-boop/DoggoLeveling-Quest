// The boomerang and the thunder spears, mine and those of other players.
#pragma once
#include "il2.h"
void weapons_init(void);
void weapons_tick(float dt);
void boom_seen(int by, V3 from, V3 dir, float far);                             // another player's throw: only a picture here
void spear_seen(int actor, V3 at, V3 speed);
void spear_seen_stuck(int actor, V3 at);
void spear_seen_hit(int actor, V3 at, float size);
/// Which buttons fire it. which: 0 boomerang, 1 spear; part: 0 press, 1 hold
const char *weapon_button(int which, int part);
void weapon_next_button(int which, int part);
