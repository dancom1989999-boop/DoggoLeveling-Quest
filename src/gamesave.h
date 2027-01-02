// The game's own numbers, given back by an admin: lifetime kills, achievements and the capes that come with them. The same as GameSave.cs of the PC mod.
#pragma once
const char *gs_kills(int amount, int to);                    // to: exactly this many, otherwise so many more
const char *gs_achievement(const char *id, int give);
const char *gs_cape(const char *id, int give);
void gs_tick(void);
