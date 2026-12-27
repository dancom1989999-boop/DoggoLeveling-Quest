#include "moves.h"
#include <stdio.h>
#include <string.h>

typedef struct { float t, v[CHANNELS]; char ease; unsigned set; } Key;
static struct { char name[12]; float time; int up, n; Key k[10]; } moves[MOVES];
static const char *const names[CHANNELS] = { "dip", "sink", "lean", "twist", "roll", "head", "turn", "ar", "sr", "er", "al", "sl", "el", "rz", "ry", "lz", "ly" };
static const char *const move_names[MOVES] = { "stomp", "throw", "breath", "leap", "rain", "beam", "swipe", "burst", "rise", "roar", "hurt", "die" };
#ifdef MOVES_FILE
extern const char moves_txt[];
#else
__asm__(".section .rodata\n.global moves_txt\n.hidden moves_txt\nmoves_txt:\n.incbin \"" SRC "/moves.txt\"\n.byte 0\n.previous\n");
extern const char moves_txt[];
#endif

static void put(Key *k, const char *name, float v)
{
    static const struct { const char *both; int a, b; } two[] = { { "arm", C_AR, C_AL }, { "out", C_SR, C_SL }, { "elb", C_ER, C_EL } };
    for (int i = 0; i < 3; i++) if (!strcmp(name, two[i].both)) { k->v[two[i].a] = k->v[two[i].b] = v; k->set |= 1u << two[i].a | 1u << two[i].b; return; }
    for (int i = 0; i < CHANNELS; i++) if (!strcmp(name, names[i])) { k->v[i] = v; k->set |= 1u << i; return; }
}

void moves_init(void)
{
    int now = -1;
    for (const char *p = moves_txt; *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : "") {
        char a[12], b[12];
        float t;
        int used;
        if (sscanf(p, "move %11s %f %11s", a, &t, b) == 3) {
            now = -1;
            for (int i = 0; i < MOVES; i++) if (!strcmp(a, move_names[i])) now = i;
            if (now < 0) continue;
            strcpy(moves[now].name, a);
            moves[now].time = t;
            moves[now].up = b[0] == 'u';
            moves[now].n = 0;
        } else if (now >= 0 && moves[now].n < 10 && sscanf(p, "k %f %1s%n", &t, a, &used) == 2) {
            Key *k = &moves[now].k[moves[now].n++];
            memset(k, 0, sizeof *k);
            k->t = t;
            k->ease = a[0];
            const char *end = strchr(p, '\n');
            for (p += used; sscanf(p, " %11[a-z] %f%n", a, &t, &used) == 2 && (!end || p + used <= end + 1); p += used) put(k, a, t);
            if (!end) return;
            p = end - 1;
            while (*p != '\n') p++;
        }
    }
}

float move_time(int m) { return moves[m].time; }

/// Changes "v" (standing or walking) into what the move wants at this moment.
static void apply(int m, float at, float *v)
{
    static const Key start;
    const Key *a = &start, *b = 0;
    int first = moves[m].n && moves[m].k[0].t <= 0;
    if (first) a = &moves[m].k[0];
    for (int i = first; i < moves[m].n; i++) { b = &moves[m].k[i]; if (at < b->t) break; a = b; b = 0; }
    float k = 1;
    if (!b) b = a;
    else {
        k = clamp01((at - a->t) / (b->t - a->t));
        k = b->ease == 'i' ? k * k : b->ease == 'o' ? 1 - (1 - k) * (1 - k) : k * k * (3 - 2 * k);
    }
    for (int i = 0; i < CHANNELS; i++) {
        if (moves[m].up && i >= C_RZ) continue;
        float from = a->set >> i & 1 ? a->v[i] : v[i], to = b->set >> i & 1 ? b->v[i] : v[i];
        v[i] = from + (to - from) * k;
    }
}

/// Bends a leg so that the foot is at this place: forward z, up y. A foot that tilts stands on its toes or its heel, not in the ground.
static void leg(const Legs *l, float dip, float z, float y, float *thigh, float *shin)
{
    float a = l->hip - l->knee, b = l->knee - l->ankle, up = 0;
    for (int i = 0; i < 4; i++) {
        float dy = l->hip - dip - l->ankle - y - up;
        float d = clampf(sqrtf(z * z + dy * dy), fabsf(a - b) + .3f, a + b - .03f);
        float bend = PI - acosf(clampf((a * a + b * b - d * d) / (2 * a * b), -1, 1)), off = acosf(clampf((a * a + d * d - b * b) / (2 * a * d), -1, 1));
        *thigh = (atan2f(-z, dy) - off) * 180 / PI;
        *shin = bend * 180 / PI;
        float tilt = clampf((*thigh + *shin) * PI / 180, -1.5f, 1.5f), want = tilt > 0 ? l->toe * sinf(tilt) : -l->heel * sinf(tilt);
        up += (want - up) * .7f;
    }
}

void move_pose(Walk *w, const Legs *l, int move, float at, float dt, float t, float speed, float turning, float lookx, float looky, float rough, Pose *o)
{
    float size = l->hip / 10, v[CHANNELS] = { 0 };
    w->speed += (speed - w->speed) * (1 - expf(-7 * dt));
    w->turning += (fabsf(turning) - w->turning) * (1 - expf(-6 * dt));
    float go = clamp01(w->speed / (7 * size)), run = clamp01((w->speed / size - 12) / 9), spot = clamp01((w->turning - 20) / 50) * (1 - go);
    float stride = (4 + .32f * w->speed / size) * size * go, duty = .6f - .13f * run;
    float before = w->phase;
    w->phase += dt * (go > .02f ? w->speed * duty / fmaxf(stride, 1) : 0) + dt * .9f * spot;
    w->phase -= floorf(w->phase);
    w->step = 0;
    float foot[2][2], down[2];
    for (int i = 0; i < 2; i++) {
        float p = w->phase + i * .5f, b = before + i * .5f;
        p -= floorf(p); b -= floorf(b);
        down[i] = p < duty;
        if (p < duty && b >= duty && (go > .15f || spot > .3f)) w->step = i + 1;
        float s = p < duty ? 0 : (p - duty) / (1 - duty), sm = s * s * (3 - 2 * s);
        foot[i][0] = p < duty ? stride * (.5f - p / duty) : stride * (sm - .5f);
        foot[i][1] = p < duty ? 0 : sinf(s * PI) * ((1 + .9f * run) * go + 1.1f * spot) * size;
    }
    float swing = sinf(w->phase * 2 * PI), bob = cosf(w->phase * 4 * PI + .6f), breathe = sinf(t * 1.25f), idle = 1 - go;
    v[C_DIP] = (.45f + .07f * breathe) * size + (1 + .5f * run) * size * go + .28f * size * go * bob;
    v[C_LEAN] = 3 + 1.4f * breathe * idle + (7 + 9 * run) * go - 1.6f * bob * go;
    v[C_TWIST] = -swing * (8 + 5 * run) * go + 2.5f * sinf(t * .43f) * idle;
    v[C_ROLL] = cosf(w->phase * 2 * PI) * 2.6f * (go + spot * .6f) + 1.2f * sinf(t * .6f) * idle;
    v[C_AR] = -swing * -(20 + 16 * run) * go + 3 * breathe * idle;
    v[C_AL] = -v[C_AR] + 6 * breathe * idle;
    v[C_SR] = 9 + 1.5f * breathe + 5 * run * go; v[C_SL] = v[C_SR];
    v[C_ER] = -16 - 2 * breathe - (14 + 38 * run) * go - 10 * swing * go; v[C_EL] = -16 - 2 * breathe - (14 + 38 * run) * go + 10 * swing * go;
    v[C_RZ] = foot[0][0]; v[C_RY] = foot[0][1]; v[C_LZ] = foot[1][0]; v[C_LY] = foot[1][1];
    if (move >= 0) {
        float m[CHANNELS];
        memcpy(m, v, sizeof m);
        // Metres in moves.txt are for hips at 10 m. This one can be smaller.
        static const int metres[] = { C_DIP, C_SINK, C_RZ, C_RY, C_LZ, C_LY };
        for (int i = 0; i < 6; i++) m[metres[i]] /= size;
        apply(move, at, m);
        for (int i = 0; i < 6; i++) m[metres[i]] *= size;
        memcpy(v, m, sizeof v);
    }
    // Every joint follows a little behind, so nothing ever jumps. The feet hardly, or they would slide.
    for (int i = 0; i < CHANNELS; i++) {
        float quick = i >= C_RZ ? 60 : i == C_SINK ? 100 : i == C_HEAD || i == C_TURN ? 13 : i == C_ER || i == C_EL ? 20 : 26;
        w->now[i] = w->started ? w->now[i] + (v[i] - w->now[i]) * (1 - expf(-quick * dt)) : v[i];
    }
    w->started = 1;
    // Hits shake it: a spring that comes to rest.
    w->shake_v += (-160 * w->shake - 11 * w->shake_v) * dt;
    w->shake += w->shake_v * dt;
    w->lookx += (clampf(lookx, -28, 32) - w->lookx) * (1 - expf(-5 * dt));
    w->looky += (clampf(looky, -58, 58) - w->looky) * (1 - expf(-5 * dt));
    const float *n = w->now;
    float r1 = rough * sinf(t * 47), r2 = rough * sinf(t * 39 + 2);
    o->dip = n[C_DIP] + n[C_SINK];
    o->body[0] = n[C_LEAN] - w->shake + r1; o->body[1] = n[C_TWIST] + w->shake * .5f; o->body[2] = n[C_ROLL] + r2;
    o->head[0] = n[C_HEAD] - n[C_LEAN] * .55f + w->lookx + w->shake * .8f + r2 * 1.5f; o->head[1] = n[C_TURN] - n[C_TWIST] * .7f + w->looky; o->head[2] = -n[C_ROLL] * .6f;
    o->ur[0] = n[C_AR] + r1 * 2; o->ur[1] = 0; o->ur[2] = n[C_SR] + w->shake * .4f;
    o->ul[0] = n[C_AL] + r2 * 2; o->ul[1] = 0; o->ul[2] = -n[C_SL] - w->shake * .4f;
    o->fr = n[C_ER]; o->fl = n[C_EL];
    float dip = clampf(n[C_DIP], -.3f, l->hip - 1);
    leg(l, dip, n[C_RZ], n[C_RY], &o->tr, &o->sr);
    leg(l, dip, n[C_LZ], n[C_LY], &o->tl, &o->sl);
    (void)down;
}
