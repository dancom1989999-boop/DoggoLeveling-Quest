// Doggo Bosses on the headset: the shapes, pictures and voices of the seven bosses that come with a flare (the Beast, Attack, Jaw and Colossal Titans, Rod Reiss, Ymir and the Founding Titan),
// in one file beside the mod. Their code is in the mod. Without the file they can't be called, their flares are not in the gun, and the rest of the mod works as always. See bosspak.inc.
#pragma once
#ifndef BOSSPAK_PLACE
#define BOSSPAK_PLACE "/sdcard/DCIM/AoQMods/mods/doggobosses.pak"
#endif
#define BOSSPAK_NEEDS "1.98.0"                               // the oldest one that this version can work with
int  bosspak_in(void);                                       // is it here
const char *bosspak_version(void);
int  bosspak_open(void);                                     // looks for it. When the game starts, and when update.c has just fetched it
void bosspak_use(void);                                      // it came while the game runs: the bosses and the sounds take what they need
const unsigned char *bosspak_file(const char *name, const unsigned char **end);      // 0 when the file is not here
int  bosspak_need(void);                                     // 1 and a message if it is missing
int  bosspak_message(int host, void **d, int n);                    // without the file: 1 for what the host says about one of these bosses, and once for each server a word about it
void bosspak_tick(void);
void ape_files(void); void eren_files(void); void jaw_files(void); void colossal_files(void); void rod_files(void); void ymir_files(void); void founder_files(void);
void sfx_bosses(void);                                       // sfx.c: their voices
