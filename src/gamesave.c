// The game's own numbers, given back by an admin: when somebody had to install the game anew for the mods, his lifetime kills, his achievements and
// the capes that come with them are gone. Only the admin that admin.c lets in gets here, and the player sees what he changes.
// Kills that were given count for his own total and his rank. They never get to the world leaderboard: fair.c takes them off on the way there.
// The cape of the supporters of the game is not in here: who has it is known to the game's own server, and that gives it back by itself.
// The same as GameSave.cs of the PC mod.
#include "gamesave.h"
#include "il2.h"
#include "progress.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *const ach[][2] = {
    { "SplendidSalute", "Splendid Salute" }, { "ThirtyThree", "Thirty Three" }, { "TheFloorIsLava", "The Floor is Lava" }, { "DoubleDigits", "Double Digits (10 kills)" }, { "ForSparta", "For Sparta (300 kills)" },
    { "Fulcrum", "Fulcrum (1,000 kills)" }, { "Perk", "Perk (10,000 kills)" }, { "Normal10", "10 Streak Normal" }, { "Hardcore10", "10 Streak Hardcore" }, { "Normal100", "100 Streak Normal" }, { "Hardcore100", "100 Streak Hardcore" },
    { "KillArmoured", "Solo Armoured Kill" }, { "KillFemale", "Solo Female Kill" }, { "KillWarhammer", "Solo Warhammer Kill" }, { "SquadLevi", "Squad Levi" } };
enum { ACHS = sizeof ach / sizeof *ach };
static const char *const capes[][2] = { { "levi", "Squad Levi" }, { "scouts", "Scout Regiment" }, { "garrison", "Garrison" }, { "military", "Military Police" } };

// What the game's BinaryFormatter writes for one number, and for one yes or no: always the same, only the value changes.
static const unsigned char one_float[55] = { 0,1,0,0,0,255,255,255,255,1,0,0,0,0,0,0,0,4,1,0,0,0,13,'S','y','s','t','e','m','.','S','i','n','g','l','e',1,0,0,0,7,'m','_','v','a','l','u','e',0,11,0,0,0,0,11 };
static const unsigned char one_yes[53] = { 0,1,0,0,0,255,255,255,255,1,0,0,0,0,0,0,0,4,1,0,0,0,14,'S','y','s','t','e','m','.','B','o','o','l','e','a','n',1,0,0,0,7,'m','_','v','a','l','u','e',0,1,1,11 };

static const char *file_of(const char *name)
{
    static char p[400]; static void *m;
    char dir[300] = "";
    if (!m) m = il2_method(il2_class("UnityEngine", "Application"), "get_persistentDataPath", 0, 0);
    void *s = m ? il2_call(m, 0, 0) : 0;
    if (!il2_is(s, "String")) return 0;
    const uint16_t *u = (const uint16_t *)((char *)s + 2 * sizeof(void *) + 4);
    int n = UNBOX(s, int32_t);
    for (int i = 0; i < n && i < 299; i++) { dir[i] = (char)u[i]; dir[i + 1] = 0; }
    snprintf(p, sizeof p, "%s/saves", dir);
    mkdir(p, 0770);
    snprintf(p, sizeof p, "%s/saves/%s.txt", dir, name);
    return p;
}
static int write_(const char *name, const unsigned char *b, int n)
{
    const char *p = file_of(name);
    FILE *f = p ? fopen(p, "wb") : 0;
    if (!f) return 0;
    int ok = (int)fwrite(b, 1, n, f) == n;
    return !fclose(f) && ok;
}
static int read_(const char *name, unsigned char *b, int n)
{
    const char *p = file_of(name);
    FILE *f = p ? fopen(p, "rb") : 0;
    if (!f) return 0;
    int got = (int)fread(b, 1, n, f);
    fclose(f);
    return got == n;
}

static void *one_of(const char *klass)                       // the one of the level, 0 = there is none
{
    static void *m;
    void *k = il2_class("", klass);
    if (!m) m = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    void *a[] = { k ? il2_type(k) : 0 }, *arr = k && m ? il2_call(m, 0, a) : 0, *o = il2_count(arr) ? il2_items(arr)[0] : 0;
    return il2_alive(o) ? o : 0;
}
static int has(int i) { unsigned char b[53]; return read_(ach[i][0], b, 53) && b[51]; }
static void unlock(int i)
{
    write_(ach[i][0], one_yes, sizeof one_yes);
    void *o = one_of("Achievements"), *m = o ? il2_method(il2_class("", "Achievements"), ach[i][0], 0, 0) : 0;
    if (m) il2_call(m, o, 0);                                // shows it now; the file is there either way
}

const char *gs_kills(int amount, int to)
{
    static char s[160];
    void *sc = one_of("Scoring"), *f = il2_field(il2_class("", "Scoring"), "totalKills");
    float total = 0;
    unsigned char b[55];
    if (sc && f) il2_get(sc, f, &total); else if (read_("TotalKills", b, 55)) memcpy(&total, b + 50, 4);
    int was = (int)(total + .5f), now = to ? amount : was + amount;
    now = now < 0 ? 0 : now > 1000000 ? 1000000 : now;
    if (now == was) { snprintf(s, sizeof s, "lifetime kills stay %s", num(was)); return s; }
    int held = pr_get("lb_held") + now - was;
    pr_put("lb_held", held < 0 ? 0 : held);                  // first this, so that the leaderboard never sees them
    total = (float)now;
    if (sc && f) il2_set(sc, f, &total);
    memcpy(b, one_float, 55); memcpy(b + 50, &total, 4);
    if (!write_("TotalKills", b, 55)) { snprintf(s, sizeof s, "lifetime kills could not be saved"); return s; }
    static const int at[4] = { 10, 300, 1000, 10000 };
    int more = 0;
    for (int i = 0; i < 4; i++) if (now >= at[i] && !has(3 + i)) { unlock(3 + i); more++; }
    char w[20];
    snprintf(w, sizeof w, "%s", num(was));
    int n = snprintf(s, sizeof s, "lifetime kills: %s, now %s", w, num(now));
    if (more) snprintf(s + n, sizeof s - n, ", and %d achievement%s for them", more, more > 1 ? "s" : "");
    return s;
}
const char *gs_achievement(const char *id, int give)
{
    static char s[160];
    if (!strcmp(id, "all")) { int c = 0; for (int i = 0; i < ACHS; i++) if (!has(i)) { unlock(i); c++; } snprintf(s, sizeof s, "all achievements of the game given (%d new)", c); return s; }
    for (int i = 0; i < ACHS; i++) {
        if (strcmp(ach[i][0], id)) continue;
        if (give && has(i)) { snprintf(s, sizeof s, "%s was there already", ach[i][1]); return s; }
        if (give) { unlock(i); snprintf(s, sizeof s, "achievement of the game given: %s", ach[i][1]); return s; }
        const char *p = file_of(id);
        if (p) unlink(p);
        snprintf(s, sizeof s, "achievement of the game removed: %s, from the next level on", ach[i][1]);
        return s;
    }
    return "that achievement does not exist";
}
static void flag(const char *id, int on) { void *f = il2_field(il2_class("", "StaticVariables"), id); unsigned char v = on != 0; if (f) il2_sset(f, &v); }
const char *gs_cape(const char *id, int give)
{
    static char s[160], k[40];
    if (!strcmp(id, "levi")) return gs_achievement("SquadLevi", give);
    for (int i = 1; i < 4; i++) {
        if (strcmp(capes[i][0], id)) continue;
        snprintf(k, sizeof k, "gamecape_%s", id);
        pr_put(k, give ? 1 : 0);
        flag(id, give);
        snprintf(s, sizeof s, "cape of the game %s: %s. It is at the mirror, page CLOAK, from the next level on", give ? "given" : "removed", capes[i][1]);
        return s;
    }
    return "that cape does not exist";
}
/// The game asks for these five seconds after a level has begun.
void gs_tick(void)
{
    static double next;
    char k[40];
    if (now_s() < next) return;
    next = now_s() + 2;
    for (int i = 1; i < 4; i++) { snprintf(k, sizeof k, "gamecape_%s", capes[i][0]); if (pr_get(k) == 1) flag(capes[i][0], 1); }
}
