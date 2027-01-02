// Better titans: see titanlooks.c
#pragma once
void titanlooks_init(void);
void titanlooks_tick(void);
void titanlooks_again(void);                                 // other graphics
int  titanlooks_all(void), titanlooks_mine(void);
void titanlooks_switch_all(void), titanlooks_switch_mine(void);
const char *titanlooks_status(void);
void titanlooks_leave(void *skin);
int  titanlooks_shown(void *skin);                            // does the game show this titan: its own body may be off because of ours
