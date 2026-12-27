// Sounds, from sounds.pak: made with maths by tools/sounds.py, the same as in the PC mod.
#pragma once
#include "il2.h"
void sfx_init(void);
/// At a place. It is at its loudest up to "near" metres away. Returns a number for sfx_follow, or -1.
int  sfx(const char *name, V3 at, float volume, float near, float pitch);
void sfx_me(const char *name, float volume);                 // only for you, at your ears
void sfx_follow(int voice, const char *name, V3 at);
void sfx_stop(int voice, const char *name);
