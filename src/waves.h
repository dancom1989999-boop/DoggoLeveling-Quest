// How hard each wave is, in one place: the graveyard, the castle, the rooms of the dungeon, wave survival and the horde. The same numbers as Waves.cs of the PC version.
// Each wave is a step harder than the one before. How many are there at once has a limit, so that the headset keeps up. After that they have more health, are quicker and of tougher kinds.
// how: 0 = a room of the dungeon, 1 = zombies, 2 = the castle. n = the wave, from 1. c = how many players.
#pragma once
#include <math.h>
static inline int wv_min(int a, int b) { return a < b ? a : b; }
static inline int wv_max(int a, int b) { return a > b ? a : b; }
// ---- on foot ----
static inline int wave_count(int how, int n, int c, int boss) { return !how ? wv_min(boss ? 1 + c + n / 5 : 4 + n + 2 * (c - 1), 24) : wv_min(5 + 2 * n + n / 4 + (how == 1 ? 3 : 2) * (c - 1), 56); }
/// So many at once, the boss too. 16 is the most that a message can hold, and slimes fall into two.
static inline int wave_at_once(int how, int n, int c, int boss) { return !how ? wv_min((boss ? 3 : 4) + c + n / 6, 11) : wv_min((boss ? 5 : 6) + c + n / (how == 1 ? 2 : 3), 14); }
static inline float wave_gap(int how, int n) { return !how ? fmaxf(1.1f - .015f * (n - 1), .7f) : fmaxf(1.1f - .045f * (n - 1), .45f); }
/// How many times its health of the first wave.
static inline float wave_health(int how, int n, int c, int boss)
{
    if (boss) return fminf(fmaxf((1 + .6f * (c - 1)) * (1 + (!how ? .1f : .13f) * (n - 3)), .8f), 14);
    return fminf(1 + (!how ? .1f : how == 1 ? .17f : .16f) * (n - 1), !how ? 4 : 8) * (1 + .06f * wv_min(c - 1, 6));
}
/// The small ones that do not run anyway.
static inline float wave_quick(int how, int n) { return 1 + fminf((!how ? .01f : .02f) * (n - 1), .35f); }
static inline float wave_zombie_speed(int n, int id) { return fminf(1.5f + .17f * (n - 1) + (id % wv_max(2, 6 - n / 3) == 0 ? 1.6f : 0) + id % 3 * .25f, 5.3f); }
/// The time between two attacks, against the first wave.
static inline float wave_rest(int how, int n) { return fmaxf(1 - (!how ? .01f : .025f) * (n - 1), !how ? .75f : .55f); }
/// So many of the small ones attack at the same moment.
static inline int wave_together(int how, int n, int c) { return 1 + c + wv_min(n / (!how ? 8 : 5), 3); }
/// From here on a hit costs one health more. Not on easy, and two waves sooner on nightmare.
static inline int wave_hurts(int how, int n, int hard) { return how && hard && n >= (how == 1 ? 12 : 9) - (hard == 2 ? 2 : 0); }
static inline int wave_gem_loss(int n, int boss) { return (boss ? 3 : 1) + (n >= 9); }
/// Which kind comes next: 0 goblin, 1 skeleton, 2 slime, 3 mage, 4 zombie. r = any number from 0 to 1.
static inline int wave_kind(int how, int n, float r)
{
    if (how == 1) {
        float m = n >= 11 ? fminf(.06f + .01f * (n - 11), .14f) : 0, g = m + (n >= 7 ? fminf(.1f + .02f * (n - 7), .24f) : 0), s = g + (n >= 4 ? fminf(.08f + .02f * (n - 4), .18f) : 0);
        return r < m ? 3 : r < g ? 0 : r < s ? 1 : 4;
    }
    float a = n >= 4 ? !how ? .14f : fminf(.1f + .015f * (n - 4), .24f) : 0, b = n >= 2 ? fmaxf(a, .14f) + .2f : 0, c = n >= 2 ? b + .26f : 0;
    return r < a ? 3 : r < b ? 2 : r < c ? 1 : 0;
}
/// What is new in this wave.
static inline const char *wave_news(int how, int n)
{
    static const char *const zombies[] = { "more of them", "faster", "skeletons come too", "tougher", "more at once", "goblins come too", "more runners", "they attack together", "tougher", "mages come too", "they hit harder", "faster", "more of them" };
    static const char *const castle[] = { "skeletons and slimes", "faster", "mages come too", "tougher", "more at once", "more mages", "faster", "they hit harder", "they attack together", "many more" };
    static const char *const cycle[] = { "tougher", "faster", "more of them" };
    if (how == 1) return n < 2 ? "" : n < 15 ? zombies[n - 2] : n > 24 ? "tougher" : cycle[n % 3];
    return !how || n < 2 || n > 11 ? "" : castle[n - 2];
}
// ---- the game's own titans: wave survival and the horde ----
static inline int wave_titans(int n, int c) { return wv_min(4 + 2 * n + 2 * (c - 1), 50); }
static inline int wave_titans_at_once(int n, int c) { return wv_min(6 + n + 2 * (c - 1), 20); }
static inline float wave_size(int n) { return fminf(1.5f + .18f * n, 5.5f); }       // they are from so big to 1.5 more
static inline float wave_abnormal(int n) { return fminf(.08f + .045f * n, .8f); }
static inline float wave_speed(int n) { return fminf(1 + .05f * (n - 1), 1.75f); }
static inline float wave_time(int titans) { return 240 + 8.f * titans; }
static inline int wave_bosses(int n) { return n >= 15 ? 2 : 1; }
static inline const char *wave_titan_news(int n) { static const char *const news[] = { "faster", "more abnormals", "more of them", "bigger" }; return n < 2 ? "" : n > 23 ? "even more of everything" : news[n % 4]; }
#define HORDE_STEP 75                                        // the horde: a new wave after so many seconds
static inline int wave_horde(int n, int c, int most) { return wv_min(wv_max(8, (int)rintf(most * (.3f + .1f * n))) + 2 * (c - 1), most); }
