// Doggo Maps on the headset: all shapes and pictures of the better maps, in one file beside the mod. Without it the maps are the game's own and the rest of the mod works as always.
#pragma once
#ifndef MAPS_PLACE
#define MAPS_PLACE "/sdcard/DCIM/AoQMods/mods/doggomaps.pak"
#endif
#define MAPS_NEEDS "1.87.0"                                  // the oldest one that this version can work with
int  maps_in(void);                                          // is it here
const char *maps_version(void);
int  maps_open(void);                                        // looks for it. When the game starts, and when update.c has just fetched it
const unsigned char *maps_file(const char *name);
int  maps_need(void);                                        // 1 and a message if it is missing
const char *maps_missing(void);
void maps_tick(void);
void forest_files(void);                                     // forest.c: takes what it needs out of it
