// The things of a level by their kind, shared by everyone in here: going through all there is costs time.
#pragma once
/// Everything of this kind (as the game's own array, 0 = nothing), never much older than so many seconds. What has died since is still in it: look with il2_alive.
void *all_of(void *type, float old);
/// Something was made under this name (a String of the game's): the lists it belongs in are looked at again at once.
void  lists_made(void *name);
void  lists_tick(void);                                      // at most one new list in a frame
