// Races from checkpoint to checkpoint, alone or with everyone who has DoggoLeveling.
#pragma once
#include "il2.h"
void races_tick(void);
void races_scene(void);                                      // another level
void race_add(void);
void race_remove(void);
void race_rings(void);                                       // 14 rings in the air, somewhere new each time
void race_delete(void);
void race_show(void);                                        // my checkpoints, on or off
void race_start(int everyone);
void race_leave(void);
void race_end_all(void);
void race_host_left(void);
int  race_on(void);
int  race_shown(void);
int  race_can_end(void);
const char *race_status(void);
const char *race_course(void);
int  races_message(int from, int host, void **d, int n);
