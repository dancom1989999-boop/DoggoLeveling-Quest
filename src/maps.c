// Doggo Maps on the headset. The code of the maps is in this mod, it is small; their shapes and pictures are more than half of everything, and they lie in a file of their own:
// doggomaps.pak, made by tools/mapspak.py. It is not read into the memory, the headset only takes what is looked at (mmap), the same as with what is inside the mod itself.
// update.c fetches it by itself if it is not there, so the two come together. Whoever does not want it switches that off and deletes the file. The same idea as DoggoMaps.dll on PC.
#include "maps.h"
#include "ahead.h"
#include "il2.h"
#include "game.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "update.h"
#include "vec.h"
#include "world.h"
#include <fcntl.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct { char what[4]; int api; char version[16]; int files, size; char none[32]; } Head;
typedef struct { char name[24]; int at, size; } File_;
static const unsigned char *pack;

int maps_in(void) { return pack != 0; }
const char *maps_version(void) { return pack ? ((const Head *)pack)->version : ""; }

int maps_open(void)
{
    struct stat s;
    if (pack) return 1;
    int f = open(MAPS_PLACE, O_RDONLY);
    if (f < 0) return 0;
    void *p = !fstat(f, &s) && s.st_size > 4096 ? mmap(0, s.st_size, PROT_READ, MAP_PRIVATE, f, 0) : MAP_FAILED;
    close(f);
    if (p == MAP_FAILED) return 0;
    const Head *h = p;
    int good = !memcmp(h->what, "DGMP", 4) && h->api == 1 && h->size == s.st_size && h->files > 0 && h->files < 100 && !h->version[15] && !update_newer(MAPS_NEEDS, h->version);
    const File_ *e = (const File_ *)(h + 1);
    for (int i = 0; good && i < h->files; i++) good = e[i].at >= 64 && e[i].size >= 0 && e[i].at <= h->size - e[i].size && !e[i].name[23];
    if (!good) { munmap(p, s.st_size); say("Doggo Maps: this file is not whole, or too old"); return 0; }
    pack = p;
    say("Doggo Maps %s is here, %d files", h->version, h->files);
    forest_files();
    return 1;
}
const unsigned char *maps_file(const char *name)
{
    const File_ *e = (const File_ *)(pack + sizeof(Head));
    for (int i = 0; pack && i < ((const Head *)pack)->files; i++) if (!strcmp(e[i].name, name)) { ahead_file(pack + e[i].at, e[i].size); return pack + e[i].at; }
    say("Doggo Maps: %s is missing", name);
    return 0;
}

#include "bosspak.inc"

const char *maps_missing(void) { return update_maps_status(); }
int maps_need(void) { if (pack) return 0; note("This needs Doggo Maps. %s", maps_missing()); return 1; }

/// The host has switched on a map that I don't have: say it once for each server.
void maps_tick(void)
{
    static double next;
    static int told;
    static const char *const keys[] = { "dgForest", "dgCamp", "dgUtgard", "dgTown", "dgCave", "dgDeep" };
    if (pack || now_s() < next) return;
    next = now_s() + 3;
    if (!in_room) { told = 0; return; }
    for (int i = 0; i < 6 && !told; i++) {
        void *v = room_prop(keys[i]);
        if (il2_is(v, "Int32") && UNBOX(v, int32_t) > 0) { told = 1; note("This server uses Doggo Maps and you don't have it, so your map looks different. %s", maps_missing()); }
    }
}
