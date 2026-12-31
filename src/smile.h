// The Smiling Titan: a very rare one of the game's own titans. See smile.c
#pragma once
#include "il2.h"
#define SMILE_TIMES 5                                        // she pays so many times what a normal titan does
void smile_init(void);
void smile_tick(void);                                       // every frame, after titans_tick
int  smile_could(void *titan);                               // it may be her, so it is no Super Abnormal
int  smile_is(void *titan);
int  smile_on(void);                                         // the host's switch
void smile_next_on(void);
