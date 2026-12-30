// What main.c offers to the other files.
#pragma once
#include "il2.h"
#include "lists.h"
void *game_player(void);                                     // PlayerManager, 0 outside a level
int   game_button(int b);                                    // OVRInput.Button, held
void *game_make(const char *name);                           // a new GameObject
void *game_add(void *go, void *type);
void  game_destroy(void *o);
void *game_transform(void *component);
V3    game_pos(void *transform);
V3    game_forward(void *transform);
void  game_place(void *transform, V3 at, Q4 turn);
void  game_scale(void *transform, V3 scale);
int   game_titans(void **out, int max);                      // alive ones
int   game_cut(void *titan, const char *by);                 // 1 if it dies
