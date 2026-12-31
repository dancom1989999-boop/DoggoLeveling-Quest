#include "bosspak.h"
#include "ahead.h"
#include "sfx.h"
#include "config.h"
#include "game.h"
#include "models.h"
#include "progress.h"
#include <math.h>
#include <string.h>

#define RATE 22050
#define VOICES 22
#define SOUNDS 176
__asm__(".section .rodata\n.global sounds_pak\n.hidden sounds_pak\nsounds_pak:\n.incbin \"" SRC "/sounds_core.pak\"\n.global sounds_pak_end\n.hidden sounds_pak_end\nsounds_pak_end:\n.previous\n");
extern const unsigned char sounds_pak[], sounds_pak_end[];

static struct { const char *name; const unsigned char *raw; int n; uint32_t clip; } sounds[SOUNDS];
static struct { uint32_t go, source; double since; int sound; } voices[VOICES];
static int count, ready;
static void *k_single, *t_source, *m_create, *m_data, *m_play, *m_stop, *m_playing, *m_clip, *m_volume, *m_pitch, *m_space, *m_near, *m_far, *m_doppler, *m_awake, *m_keep;

/// The sounds of one pack come to the list. Those that are there keep their place: something may be playing.
static void more(const unsigned char *p, const unsigned char *end)
{
    int n;
    if (!p || end - p < 4) return;
    memcpy(&n, p, 4);
    p += 4;
    for (int i = 0; i < n && count < SOUNDS && end - p >= 16; i++) {
        int k;
        memcpy(&k, p + 12, 4);
        if (k < 0 || k > end - p - 16 || p[11]) return;
        sounds[count].name = (const char *)p;
        sounds[count].n = k;
        sounds[count].raw = p + 16;
        p += 16 + k;
        count++;
    }
}
/// The voices of the bosses that come with a flare lie in Doggo Bosses (bosspak.inc). Without it they are silent, and they are not here anyway.
void sfx_bosses(void)
{
    static int have;
    const unsigned char *end, *p = have ? 0 : bosspak_file("bosssounds.pak", &end);
    if (!p) return;
    have = 1;
    more(p, end);
}
void sfx_init(void)
{
    ahead_file(sounds_pak, sounds_pak_end - sounds_pak);
    void *clip = il2_class("UnityEngine", "AudioClip"), *src = il2_class("UnityEngine", "AudioSource");
    k_single = il2_class("System", "Single");
    t_source = il2_held(il2_hold(il2_type(src)));
    m_create = il2_method(clip, "Create", 5, "String,Int32,Int32,Int32,Boolean");
    m_data = il2_method(clip, "SetData", 2, 0);
    m_play = il2_method(src, "Play", 0, 0);
    m_stop = il2_method(src, "Stop", 0, 0);
    m_playing = il2_method(src, "get_isPlaying", 0, 0);
    m_clip = il2_method(src, "set_clip", 1, 0);
    m_volume = il2_method(src, "set_volume", 1, 0);
    m_pitch = il2_method(src, "set_pitch", 1, 0);
    m_space = il2_method(src, "set_spatialBlend", 1, 0);
    m_near = il2_method(src, "set_minDistance", 1, 0);
    m_far = il2_method(src, "set_maxDistance", 1, 0);
    m_doppler = il2_method(src, "set_dopplerLevel", 1, 0);
    m_awake = il2_method(src, "set_playOnAwake", 1, 0);
    m_keep = il2_method(il2_class("UnityEngine", "Object"), "DontDestroyOnLoad", 1, 0);
    more(sounds_pak, sounds_pak_end);
    sfx_bosses();
    ready = k_single && t_source && m_create && m_data && m_play && m_clip && m_volume;
    if (!ready) say("there will be no sounds");
}

static void set_float(void *m, void *o, float v) { void *a[] = { &v }; if (m) il2_call(m, o, a); }

static void *clip_of(int i)
{
    void *c = il2_held(sounds[i].clip);
    if (il2_alive(c)) return c;
    il2_drop(sounds[i].clip);
    sounds[i].clip = 0;
    static float wave[256];
    if (!wave[0]) for (int k = 0; k < 256; k++) { float v = k / 127.5f - 1; wave[k] = (v < 0 ? -1 : 1) * (powf(256, fabsf(v)) - 1) / 255; }
    int n = sounds[i].n, one = 1, rate = RATE, zero = 0;
    unsigned char no = 0;
    void *data = il2_array(k_single, n);
    if (!data) return 0;
    float *f = (float *)il2_items(data);
    for (int k = 0; k < n; k++) f[k] = wave[sounds[i].raw[k]];
    uint32_t keep = il2_hold(data);
    void *a[] = { il2_str("DoggoLeveling_Sound"), &n, &one, &rate, &no };
    c = il2_call(m_create, 0, a);
    void *b[] = { il2_held(keep), &zero };
    if (il2_alive(c)) { il2_call(m_data, c, b); sounds[i].clip = il2_hold(c); }
    il2_drop(keep);
    return il2_alive(c) ? c : 0;
}

static int playing(int v) { void *s = il2_held(voices[v].source), *r = il2_alive(s) ? il2_call(m_playing, s, 0) : 0; return r && UNBOX(r, unsigned char); }

static int start(const char *name, V3 at, float volume, float near, float pitch, float space)
{
    volume *= config_loud();
    if (!ready || volume <= .01f) return -1;
    int s = 0, v = 0;
    while (s < count && strcmp(sounds[s].name, name)) s++;
    if (s == count) return -1;
    for (int i = 0; i < VOICES; i++) {                       // a free one, or else the one that has been playing longest
        if (!voices[i].source || !playing(i)) { v = i; break; }
        if (voices[i].since < voices[v].since) v = i;
    }
    void *src = il2_held(voices[v].source);
    if (!il2_alive(src) || !il2_alive(il2_held(voices[v].go))) {
        il2_drop(voices[v].source); il2_drop(voices[v].go);
        voices[v].source = voices[v].go = 0;
        void *go = game_make("DoggoLeveling_Sound");
        src = go ? game_add(go, t_source) : 0;
        if (!il2_alive(src)) return -1;
        void *a[] = { go };
        if (m_keep) il2_call(m_keep, 0, a);
        voices[v].go = il2_hold(go);
        voices[v].source = il2_hold(src);
        unsigned char no = 0;
        void *b[] = { &no };
        if (m_awake) il2_call(m_awake, src, b);
        set_float(m_doppler, src, 0);
    }
    void *clip = clip_of(s), *a[] = { clip };
    if (!clip) return -1;
    il2_call(m_stop, src, 0);
    game_place(go_transform(il2_held(voices[v].go)), at, (Q4){ 0, 0, 0, 1 });
    il2_call(m_clip, src, a);
    set_float(m_volume, src, volume > 1 ? 1 : volume);
    set_float(m_pitch, src, pitch);
    set_float(m_space, src, space);
    set_float(m_near, src, near);
    set_float(m_far, src, near * 60);
    il2_call(m_play, src, 0);
    voices[v].since = now_s();
    voices[v].sound = s;
    return v;
}

int sfx(const char *name, V3 at, float volume, float near, float pitch) { return start(name, at, volume, near, pitch, 1); }
void sfx_me(const char *name, float volume) { start(name, (V3){ 0, 0, 0 }, volume, 1, 1, 0); }
static int is_on(int v, const char *name) { return v >= 0 && v < VOICES && name && !strcmp(sounds[voices[v].sound].name, name) && playing(v); }
void sfx_follow(int v, const char *name, V3 at) { if (is_on(v, name)) game_place(go_transform(il2_held(voices[v].go)), at, (Q4){ 0, 0, 0, 1 }); }
void sfx_stop(int v, const char *name) { if (is_on(v, name)) il2_call(m_stop, il2_held(voices[v].source), 0); }
