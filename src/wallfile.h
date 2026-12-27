// The shape of Shiganshina's wall, read from the game's own files on this headset: the mod brings none of it along.
// It is only needed to pull the wall apart for the Wall Ripper. Version 0.5.0 of the game; anything else gives 0.
#pragma once
#include <stdint.h>
typedef struct { int verts, tris; float *pos, *uv; int *tri; } WallMesh;       // pos: 3 for each, uv: 2 for each, tri: 3 for each
int  wallfile_read(const char *apk, WallMesh *walls, WallMesh *brick);         // 1 = both are there
void wallfile_free(WallMesh *m);
int  wallfile_pictures(const char *apk, const char *const *names, int count, unsigned char **data, int *bytes, int *wide, int *high, int *format);   // pictures of the game by their names. data: to be freed
extern const char *wallfile_why;                            // why the last reading did not work
#ifdef WALLFILE_TEST
#include <stddef.h>
int wallfile_test(const unsigned char *d, size_t n, const char *name);
#endif
