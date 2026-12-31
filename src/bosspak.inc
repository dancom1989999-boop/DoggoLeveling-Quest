// Doggo Bosses on the headset. Part of maps.c, and made the same way as Doggo Maps: the code of the seven bosses that come with a flare is in this mod, their shapes, pictures and voices
// lie in a file of their own, doggobosses.pak, made by tools/bossespak.py. It is not read into the memory, the headset only takes what is looked at (mmap).
// update.c offers it when it is not there. Without it: their flares are not in the gun, calling one says where to get it, and a guest is told once that the host has something he can't see.
// Nothing of them is built then and nothing of them can hurt you. The same idea as DoggoBosses.dll on PC.
#include "bosspak.h"

static const unsigned char *bpack;
static int btold;
static const char *const bfiles[] = { "ape.pak", "apetex.bin", "eren.pak", "erentex.bin", "erencrystal.pak", "porco.pak", "falco.pak", "jawtex.bin", "bert.pak", "colotex.bin", "rod.pak", "rodtex.bin",
    "ymir.pak", "ymirtex.bin", "founder.pak", "foundertex.bin", "bosssounds.pak" };

int bosspak_in(void) { return bpack != 0; }
const char *bosspak_version(void) { return bpack ? ((const Head *)bpack)->version : ""; }

int bosspak_open(void)
{
    struct stat s;
    if (bpack) return 1;
    int f = open(BOSSPAK_PLACE, O_RDONLY);
    if (f < 0) return 0;
    void *p = !fstat(f, &s) && s.st_size > 4096 ? mmap(0, s.st_size, PROT_READ, MAP_PRIVATE, f, 0) : MAP_FAILED;
    close(f);
    if (p == MAP_FAILED) { say("Doggo Bosses: this file is not whole, or too old"); return 0; }
    const Head *h = p;
    int good = !memcmp(h->what, "DGBP", 4) && h->api == 1 && h->size == s.st_size && h->files > 0 && h->files < 100 && !h->version[15] && !update_newer(BOSSPAK_NEEDS, h->version);
    const File_ *e = (const File_ *)(h + 1);
    for (int i = 0; good && i < h->files; i++) good = e[i].at >= 64 + 32 * h->files && e[i].size >= 16 && e[i].at % 4 == 0 && e[i].at <= h->size - e[i].size && !e[i].name[23];
    for (unsigned k = 0; good && k < sizeof bfiles / sizeof *bfiles; k++) {      // all of them, or it is none at all
        int has = 0;
        for (int i = 0; i < h->files && !has; i++) has = !strcmp(e[i].name, bfiles[k]);
        good = has;
    }
    if (!good) { munmap(p, s.st_size); say("Doggo Bosses: this file is not whole, or too old"); return 0; }
    bpack = p;
    say("Doggo Bosses %s is here, %d files", h->version, h->files);
    return 1;
}
const unsigned char *bosspak_file(const char *name, const unsigned char **end)
{
    const File_ *e = (const File_ *)(bpack + sizeof(Head));
    for (int i = 0; bpack && i < ((const Head *)bpack)->files; i++) if (!strcmp(e[i].name, name)) { ahead_file(bpack + e[i].at, e[i].size); if (end) *end = bpack + e[i].at + e[i].size; return bpack + e[i].at; }
    if (end) *end = 0;
    return 0;
}
void bosspak_use(void)
{
    if (!bpack) return;
    sfx_bosses();
    ape_files(); eren_files(); jaw_files(); colossal_files(); rod_files(); ymir_files(); founder_files();
}

int bosspak_need(void)
{
    if (bpack) return 0;
    const char *s = update_bosses_status();
    if (!strncmp(s, "You can get it", 14)) note("This needs Doggo Bosses. You can get it in the menu: Settings, Updates."); else note("This needs Doggo Bosses. %s", s);
    return 1;
}

/// The host has called a boss that I don't have: say it once for each server, and don't listen to the rest.
int bosspak_message(int host, void **d, int n)
{
    static const char *const words[] = { "kit", "ape", "eren2", "jaw", "colo", "rod", "ymir", "found" };
    if (bpack) return 0;
    for (int i = 0; i < 8; i++) if (il2_text_is(d[0], words[i])) {
        if (i == 1 && n > 1 && il2_is(d[1], "Int32") && UNBOX(d[1], int32_t) == 5) return 0;      // not about him: an old version says which colour its flare has (flares_told)
        if (host && !am_host && !btold) { btold = 1; note("This server uses Doggo Bosses and you don't have it, so you can't see it."); }
        return 1;
    }
    return 0;
}
void bosspak_tick(void) { if (!in_room) btold = 0; }
