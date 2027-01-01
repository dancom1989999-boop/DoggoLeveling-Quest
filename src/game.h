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

/// Unity takes the first of a corner's four bones when it counts fewer than four, so the strongest have to come first: sorts each corner's weights, biggest first.
static inline void bw_sort(void *items, int n)
{
    struct { float w[4]; int b[4]; } *v = items;
    for (int i = 0; i < n; i++) for (int a = 1; a < 4; a++) for (int k = a; k > 0 && v[i].w[k] > v[i].w[k - 1]; k--) { float w = v[i].w[k]; int b = v[i].b[k]; v[i].w[k] = v[i].w[k - 1]; v[i].b[k] = v[i].b[k - 1]; v[i].w[k - 1] = w; v[i].b[k - 1] = b; }
}

