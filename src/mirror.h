#pragma once
/// The mirror of the customize menu: bigger, in a frame, and also in the servers, near where you start.
void  mirror_init(void);
int   mirror_start(void);                                    // the hooks: how many worked
void  mirror_keep(void *menu);                               // before anything of ours is on it
void  mirror_grow(void *menu, void *frame, void *feet, void *wood);
void  mirror_tick(void *rig, void *menu);                    // once a second
int   mirror_near(void);                                     // I stand at it in a server: my own body shows what I try on
void  mirror_tell(void);                                     // after CONFIRM: the others
void  avatar_undo(void);                                     // avatar.c: what was not confirmed is gone
