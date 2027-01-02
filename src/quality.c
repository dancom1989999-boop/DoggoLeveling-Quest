// What a level changes is in models.c (rounder shapes, small parts, fur), beasts.c (dust) and arena.c (things that lie around). Here: which
// level it is, and the game's own smooth edges and sharpness, which go along.
#include "titanlooks.h"
#include "quality.h"
#include "spears.h"
#include "arena.h"
#include "beasts.h"
#include "dungeon.h"
#include "forest.h"
#include "frost.h"
#include "il2.h"
#include "models.h"
#include "pets.h"
#include "progress.h"
#include "ape.h"
#include "eren.h"
#include "jaw.h"
#include "colossal.h"
#include "rod.h"
#include "ymir.h"
#include "founder.h"
#include "looks.h"
#include "rebels.h"
#include "vec.h"

const char *const quality_names[QUALITIES] = { "Worse", "Bad", "Fair", "Good", "Very good", "The best" };
const char *const quality_texts[QUALITIES] = {
    "The smoothest: rough shapes, blurry pictures, a plain floor, near trees only, hardly any dust or birds.", "Rough shapes, softer pictures, a plain floor, little dust, fewer birds.", "A bit simpler than normal.",
    "The normal look.", "Rounder shapes, fur, leaves and spikes, a richer floor, more dust, and you see further. For Quest 3.", "Everything on, twice as much of it, sharper, and the furthest view. Quest 3 only: it can get slow in a fight." };

static void *m_aa[2], *m_edge[2], *m_gpu[2];
static int kept, aa, edge, gpu;

void quality_init(void)
{
    // the headset's game has no switches for shadows or distance any more: only for smooth edges, and for how sharp the edge of the picture is
    void *q = il2_class("UnityEngine", "QualitySettings"), *o = il2_class("", "OVRManager");
    m_aa[0] = il2_method(q, "get_antiAliasing", 0, 0); m_aa[1] = il2_method(q, "set_antiAliasing", 1, 0);
    m_edge[0] = il2_method(o, "get_fixedFoveatedRenderingLevel", 0, 0); m_edge[1] = il2_method(o, "set_fixedFoveatedRenderingLevel", 1, 0);
    m_gpu[0] = il2_method(o, "get_gpuLevel", 0, 0); m_gpu[1] = il2_method(o, "set_gpuLevel", 1, 0);
}

int quality(void) { int q = pr_get("set_quality") - 1; return q >= 0 && q < QUALITIES ? q : Q_GOOD; }
int quality_much(int n) { static const float k[] = { .3f, .5f, .8f, 1, 1.4f, 2 }; int m = (int)(n * k[quality()] + .5f); return m < 1 ? 1 : m; }
int quality_bits(void) { static const int n[] = { 12, 24, 40, 56, 80, 110 }; return n[quality()]; }

static int get_i(void **m, int normal) { void *r = m[0] ? il2_call(m[0], 0, 0) : 0; return r ? UNBOX(r, int) : normal; }
static void set_i(void **m, int v) { void *a[] = { &v }; if (m[0] && m[1]) il2_call(m[1], 0, a); }

void quality_level(void)
{
    int q = quality();
    if (!kept) {
        if (q == Q_GOOD) return;                             // nothing was ever changed
        kept = 1;
        aa = get_i(m_aa, 0); edge = get_i(m_edge, 0); gpu = get_i(m_gpu, 2);
    }
    set_i(m_aa, q < 2 ? 0 : q > Q_GOOD && aa < 4 ? 4 : aa);
    set_i(m_edge, q == 0 ? 4 : q == 1 ? 3 : q == 5 ? 0 : edge);
    set_i(m_gpu, q > Q_GOOD || q < 2 ? 4 : gpu);
    if (q == Q_GOOD) kept = 0;
}

/// While the menu is open the picture in the headset has more dots, and is as sharp at the edge as in the middle. on: 0 = as it was.
void quality_sharp(int on)
{
    static float (*get)(void);
    static void (*set)(float);
    static int asked, is, was_edge, was_gpu;
    static float was;
    if (!asked) { asked = 1; get = (float (*)(void))il2_engine("UnityEngine.XR.XRSettings::get_eyeTextureResolutionScale"); set = (void (*)(float))il2_engine("UnityEngine.XR.XRSettings::set_eyeTextureResolutionScale"); }
    if (on == is || (on && (pr_get("set_sharpmenu") != 1 || quality() < 2))) return;
    is = on;
    if (on) {
        was_edge = get_i(m_edge, 0); was_gpu = get_i(m_gpu, 2); was = get && set ? get() : 0;
        set_i(m_edge, 0); set_i(m_gpu, 4);
        if (was > .3f && was < 1.5f) set(was * 1.25f);
        say("the menu: the picture has %.2f of its size, %.2f before", get ? get() : 0, was);
    } else {
        set_i(m_edge, was_edge); set_i(m_gpu, was_gpu);
        if (was > .3f && was < 1.5f) set(was);
    }
}

void quality_set(int q)
{
    if (q < 0 || q >= QUALITIES || q == quality()) return;
    quality_sharp(0);
    pr_put("set_quality", q + 1);
    models_again();                                          // first the shapes, then everything that is made of them
    beasts_again();
    frost_again();
    dungeon_again();
    spears_rebuild();
    rebels_again();
    looks_again();
    titanlooks_again();
    ape_again();
    eren_again();
    jaw_again();
    colossal_again();
    rod_again();
    ymir_again();
    founder_again();
    pets_again();
    arena_again();
    forest_again();
    quality_level();
    note("Graphics: %s", quality_names[q]);
}
