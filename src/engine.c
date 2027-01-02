// What the engine in the game's own file still has, but gives no name for.
//
// The maker of the game let Unity leave out everything that his own code never asks for. 1,212 of 5,368 functions are left: il2cpp_resolve_icall finds only
// those. The mist can not be read or changed with them, and neither can the shapes of a body be read. What they work on is still there, so it is used directly.
// This is done only in exactly this build of libunity.so (the game's 0.5.0h): the code at each place is compared first. In any other one all of this says no.
#include "il2.h"
#include <stdint.h>
#include <string.h>

enum { S_LIGHT = 0x20, S_ON = 0x150, S_COLOUR = 0x158, S_DENSE = 0x170, R_SHAPES = 0x1b8, R_COUNT = 0x1c0 };      // in the settings of a map, and in a body

#if defined(__arm__)
#include <dlfcn.h>

static const struct { uint32_t at; unsigned char n, is[32]; } places[] = {
    { 0x285280, 20, { 0x10, 0xb5, 0x04, 0x46, 0x0d, 0xf1, 0x96, 0xec, 0x20, 0x30, 0x60, 0xf9, 0x8f, 0x0a, 0x44, 0xf9, 0x8f, 0x0a, 0x10, 0xbd } },      // get_ambientLight: this one has a name
    { 0x392bb4, 12, { 0x00, 0x48, 0x2d, 0xe9, 0x15, 0x00, 0xa0, 0xe3, 0xc1, 0x83, 0xf6, 0xfa } },                                                       // the settings of the map
    { 0x3988b0,  8, { 0x50, 0x11, 0xc0, 0xe5, 0xa9, 0xfd, 0xff, 0xea } },                                                                               // mist on or off, and tell the graphics
    { 0x397f60, 32, { 0x70, 0x40, 0x2d, 0xe9, 0x06, 0x8b, 0x2d, 0xed, 0x00, 0x50, 0xa0, 0xe1, 0x4a, 0x4c, 0x02, 0xeb, 0x00, 0x40, 0xa0, 0xe1, 0x50, 0x01, 0xd5, 0xe5, 0x00, 0x00, 0x50, 0xe3, 0x54, 0x61, 0x95, 0x15 } },
    { 0x3f3780, 12, { 0x00, 0x00, 0x98, 0xe5, 0x04, 0x01, 0x80, 0xe0, 0x00, 0x8a, 0x80, 0xed } },                                                       // a shape is put at [body + 1b8][which]
    { 0x22356c,  8, { 0x00, 0x28, 0x14, 0xbf, 0x80, 0x68, 0x00, 0x20 } },                                                                               // the engine's own one is at 8 of the game's
};
static uintptr_t base;
/// 0: not this build, or too early to tell.
static int here(void)
{
    static int said;
    if (base || said) return base != 0;
    uintptr_t f = (uintptr_t)il2_engine_named("UnityEngine.RenderSettings::get_ambientLight_Injected");
    Dl_info in;
    if (!f) return 0;
    said = 1;
    if (!dladdr((void *)f, &in) || !in.dli_fbase || (f & ~(uintptr_t)1) - (uintptr_t)in.dli_fbase != places[0].at) { say("the engine: another build, no mist of ours"); return 0; }
    uintptr_t b = (uintptr_t)in.dli_fbase;
    for (unsigned i = 0; i < sizeof places / sizeof *places; i++) if (memcmp((void *)(b + places[i].at), places[i].is, places[i].n)) { say("the engine: another build, place %u differs", i); return 0; }
    base = b;
    say("the engine: the mist and the shapes can be used");
    return 1;
}
static char *settings(void) { return here() ? ((char *(*)(void))(base + 0x392bb4))() : 0; }
static void tell(char *s) { ((void (*)(char *, int))(base + 0x3988b0))(s, *(unsigned char *)(s + S_ON)); }

static void fog_colour(float *to) { char *s = settings(); if (s) memcpy(to, s + S_COLOUR, 16); }
static void fog_colour_put(const float *v) { char *s = settings(); if (s) { memcpy(s + S_COLOUR, v, 16); tell(s); } }
static float fog_dense(void) { char *s = settings(); float v = 0; if (s) memcpy(&v, s + S_DENSE, 4); return v; }
static void fog_dense_put(float v) { char *s = settings(); if (s) { memcpy(s + S_DENSE, &v, 4); tell(s); } }
static void light_put(const float *v) { char *s = settings(); if (s) memcpy(s + S_LIGHT, v, 16); }      // the graphics ask for it in each picture
static float shape(void *body, int i)
{
    char *o = body && here() ? *(char **)((char *)body + 8) : 0, *list = o ? *(char **)(o + R_SHAPES) : 0;
    uint32_t n = o ? *(uint32_t *)(o + R_COUNT) : 0;
    float v = 0;
    if (list && i >= 0 && (uint32_t)i < n && n < 256) memcpy(&v, list + i * 4, 4);
    return v >= -200 && v <= 200 ? v : 0;
}
#else
// the test rig: its game has all of them
extern int rig_engine(void);
extern void ic_fget_(float *), ic_fset_(const float *), ic_lput(const float *), ic_dput(float);
extern float ic_dget(void), ic_weight(void *, int);
static int here(void) { return rig_engine(); }
static void fog_colour(float *to) { ic_fget_(to); }
static void fog_colour_put(const float *v) { ic_fset_(v); }
static float fog_dense(void) { return ic_dget(); }
static void fog_dense_put(float v) { ic_dput(v); }
static void light_put(const float *v) { ic_lput(v); }
static float shape(void *body, int i) { return ic_weight(body, i); }
#endif

void *engine_own(const char *name)
{
    static const struct { const char *name; void *is; } have[] = {
        { "UnityEngine.RenderSettings::get_fogColor_Injected", (void *)fog_colour }, { "UnityEngine.RenderSettings::set_fogColor_Injected", (void *)fog_colour_put },
        { "UnityEngine.RenderSettings::get_fogDensity", (void *)fog_dense }, { "UnityEngine.RenderSettings::set_fogDensity", (void *)fog_dense_put },
        { "UnityEngine.RenderSettings::set_ambientLight_Injected", (void *)light_put }, { "UnityEngine.SkinnedMeshRenderer::GetBlendShapeWeight", (void *)shape },
    };
    for (unsigned i = 0; i < sizeof have / sizeof *have; i++) if (!strcmp(name, have[i].name)) return here() ? have[i].is : 0;
    return 0;
}
