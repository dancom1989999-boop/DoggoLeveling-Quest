// How a Super Abnormal moves. Nothing of the game in here: only numbers. The same as Crazy.cs of the PC mod.
#include "crazy.h"
#include <stdint.h>

static float hash(uint32_t n) { n ^= n >> 16; n *= 0x45D9F3Bu; n ^= n >> 16; n *= 0x45D9F3Bu; n ^= n >> 16; return (n & 0xffff) / 65535.f; }
/// Jumps to somewhere else so many times a second, very fast, and stays there. From -1 to 1.
static float snap(float t, float rate, int which)
{
    float q = t * rate;
    int k = (int)floorf(q);
    float a = hash((uint32_t)(k * 31 + which * 977 + 5)), b = hash((uint32_t)((k + 1) * 31 + which * 977 + 5));
    return lerpf(a, b, smooth((q - k - .75f) * 4)) * 2 - 1;
}

int crazy_mode(int id, double time, float *in)
{
    double at = time + (id % 97) * .37;
    long slot = (long)floor(at / CRAZY_SLOT);
    *in = (float)(at - slot * CRAZY_SLOT);
    int now = (int)(hash((uint32_t)(slot * 7 + id * 131)) * 9.999f), was = (int)(hash((uint32_t)((slot - 1) * 7 + id * 131)) * 9.999f);
    return now == was ? (now + 3) % CRAZY : now;             // never the same twice
}

static V3 dir(float x, float y, float z) { return vunit((V3){ x, y, z }); }
/// A leg: so far forwards, the knee bent by so much, and out to the side. In degrees.
static void leg(Crazy *c, int i, float fore, float knee, float out)
{
    float s = i ? 1 : -1, a = fore * PI / 180, b = (fore - knee) * PI / 180, o = out * PI / 180;
    c->leg[i][0] = (V3){ s * sinf(o), -cosf(a) * cosf(o), sinf(a) * cosf(o) };
    c->leg[i][1] = (V3){ s * sinf(o) * .25f, -cosf(b), sinf(b) };
    c->leg[i][1] = vunit(c->leg[i][1]);
}
/// Two legs that run: how far they swing, how much the knee comes up.
static void run(Crazy *c, float walk, float far_, float lift, float base, float knee, float out)
{
    for (int i = 0; i < 2; i++) { float p = walk + (i ? PI : 0); leg(c, i, base + far_ * sinf(p), knee + lift * fmaxf(0, cosf(p)), out); }
}

Crazy crazy_pose(int mode, float t, float w)
{
    Crazy c = { 0 };
    float s = sinf(w);
    for (int i = 0; i < 2; i++) {                            // arms first: they differ the most
        float d = i ? 1 : -1, o = i * 2.1f;
        V3 up = { d * .3f, -1, 0 }, low = up;
        switch (mode) {
        case C_FLAIL:                                        // arms over its head, thrown around like wet ropes
            up = dir(d * (.55f + .45f * sinf(9 * t + o)), .45f + .8f * sinf(7.1f * t + o), .55f * cosf(8.3f * t + o));
            low = dir(d * cosf(11 * t + o), .4f + sinf(12.7f * t + o * 1.4f), .8f * sinf(9.7f * t + o));
            break;
        case C_SPRINT:                                       // they trail behind it and flutter
            up = dir(d * .4f, .05f + .12f * sinf(19 * t + o), -1); low = dir(d * .25f, .3f + .3f * sinf(23 * t + o * 2), -1);
            break;
        case C_FREEZE:                                       // stuck at a wrong angle, then at another one
            up = dir(d * (.5f + .5f * fabsf(snap(t, 2.6f, 1 + i))), snap(t, 2.6f, 3 + i), .8f * snap(t, 2.6f, 5 + i));
            low = dir(snap(t, 2.6f, 7 + i) + .06f * sinf(61 * t + o), snap(t, 2.6f, 9 + i) + .06f * sinf(67 * t), snap(t, 2.6f, 11 + i));
            break;
        case C_SPIN:                                         // an aeroplane
            up = dir(d, .18f * sinf(5 * t + o), 0); low = dir(d, .3f * sinf(5 * t + o - .9f), .15f);
            break;
        case C_BACK:                                         // it is bent over backwards: they hang down behind its head
            up = dir(d * .45f, -.35f, -.9f + .2f * sinf(6 * t + o)); low = dir(d * (.15f + .3f * sinf(7 * t + o)), -1, -.35f + .3f * sinf(5 * t + o));
            break;
        case C_CRAB: {                                       // claws up, open and shut
            float snap_ = fmaxf(0, sinf(11 * t + o));
            up = dir(d, .1f + .15f * sinf(5.5f * t), .35f); low = dir(-d * .55f * snap_ + d * .25f, 1, .35f);
            break; }
        case C_CLUTCH:                                       // both hands on its head, elbows out
            up = dir(d * .95f, .42f + .1f * sinf(16 * t), .35f); low = dir(-d * .8f, .75f, -.12f);
            break;
        case C_DRUNK: {                                      // windmills
            float a = 5.2f * t + i * 2.4f, b = a - .7f;
            up = dir(d * .4f, cosf(a), sinf(a)); low = dir(d * .15f, cosf(b), sinf(b));
            break; }
        case C_GALLOP: {                                     // they are its front legs
            float p = w + .5f * i + PI * .9f;
            up = dir(d * .22f, -1, .25f + .75f * sinf(p)); low = dir(d * .05f, -1, .1f + .45f * sinf(p + .5f) + .25f * fmaxf(0, cosf(p)));
            break; }
        case C_PUPPET: {                                     // elbows on strings, the rest dangles
            float q = floorf(t * 7) / 7;
            up = dir(d * .95f, .3f + .5f * sinf(q * 5 + i * PI), .1f); low = dir(d * .35f * sinf(q * 9 + o), -1, .35f * sinf(q * 7.3f + o));
            break; }
        }
        c.arm[i][0] = up; c.arm[i][1] = low;
    }
    switch (mode) {
    case C_FLAIL:
        c.hips = (V3){ 16, 24 * s, 12 * s }; c.chest = (V3){ 26 + 14 * sinf(6.3f * t), -34 * s, -16 * s + 12 * sinf(4.7f * t) };
        c.head = (V3){ 10 + 32 * sinf(8.7f * t), 40 * sinf(5.3f * t), 46 * sinf(6.1f * t) };
        run(&c, w, 52, 85, 14, 18, 12 + 10 * sinf(3.1f * t)); break;
    case C_SPRINT:
        c.hips = (V3){ 34, 8 * s, 0 }; c.chest = (V3){ 56, -10 * s, 5 * s }; c.head = (V3){ -8 + 6 * sinf(31 * t), 0, 16 * sinf(27 * t) };
        run(&c, w, 66, 95, 14, 16, 4); break;
    case C_FREEZE:
        c.hips = (V3){ 14 * snap(t, 1.8f, 20), 24 * snap(t, 1.8f, 21), 12 * snap(t, 1.8f, 22) };
        c.chest = (V3){ 26 * snap(t, 2.6f, 23) + 2 * sinf(59 * t), 46 * snap(t, 2.6f, 24), 30 * snap(t, 2.6f, 25) + 2 * sinf(53 * t) };
        c.head = (V3){ 38 * snap(t, 7, 26), 85 * snap(t, 7, 27), 62 * snap(t, 5, 28) };
        for (int i = 0; i < 2; i++) leg(&c, i, 14 + 26 * snap(t, 1.8f, 30 + i), 30 + 26 * snap(t, 1.8f, 32 + i), 12 + 10 * snap(t, 1.8f, 34 + i));
        break;
    case C_SPIN:
        c.hips = (V3){ -6, 0, 8 * sinf(5 * t) }; c.chest = (V3){ -20, 0, 14 * sinf(5 * t) }; c.head = (V3){ -52 + 8 * sinf(13 * t), 0, 24 * sinf(6.7f * t) };
        run(&c, w, 26, 70, 8, 10, 10); break;
    case C_BACK:
        c.hips = (V3){ -34, 0, 6 * s }; c.chest = (V3){ -86, 10 * s, 0 }; c.head = (V3){ -142 + 10 * sinf(5 * t), 30 * sinf(3.4f * t), 0 };
        run(&c, w, 26, 40, 34, 62, 20); break;
    case C_CRAB:
        c.hips = (V3){ 10, 0, 7 * sinf(11 * t) }; c.chest = (V3){ 26, 0, -10 * sinf(11 * t) }; c.head = (V3){ -10, 0, 48 * (sinf(5.5f * t) > 0 ? 1 : -1) * smooth(fabsf(sinf(5.5f * t)) * 3) };
        for (int i = 0; i < 2; i++) { float p = fmaxf(0, sinf(w * 1.4f + i * PI)); leg(&c, i, 34 + 24 * p, 104 + 24 * p, 56 - 14 * p); }
        break;
    case C_CLUTCH:
        c.hips = (V3){ 14 + 12 * sinf(4.4f * t), 0, 0 }; c.chest = (V3){ 34 + 26 * sinf(4.4f * t), 16 * sinf(16 * t), 0 }; c.head = (V3){ 30 + 22 * sinf(4.4f * t), 46 * sinf(16 * t), 10 * sinf(13 * t) };
        for (int i = 0; i < 2; i++) { float p = fmaxf(0, sinf(w + i * PI)); leg(&c, i, 6 + 78 * p, 12 + 88 * p, 8); }
        break;
    case C_DRUNK:
        c.hips = (V3){ 10 * sinf(1.7f * t), 18 * sinf(1.3f * t), 16 * sinf(2.3f * t) }; c.chest = (V3){ 8 + 26 * sinf(1.7f * t + .5f), 0, 38 * sinf(2.3f * t + .4f) };
        c.head = (V3){ 34 * sinf(1.7f * t + 1), 0, 74 * sinf(2.3f * t + 1) };
        run(&c, w, 34, 55, 10, 26 + 18 * sinf(3.7f * t), 6 + 14 * sinf(2.3f * t)); break;
    case C_GALLOP:
        c.hips = (V3){ 74 + 8 * sinf(w), 0, 5 * s }; c.chest = (V3){ 88 + 12 * sinf(w + .6f), 0, -6 * s }; c.head = (V3){ 4 + 16 * sinf(w), 22 * snap(t, 3, 40), 55 * snap(t, 3, 41) };
        for (int i = 0; i < 2; i++) { float p = w + .45f * i; leg(&c, i, 52 + 42 * sinf(p), 92 + 34 * cosf(p), 14); }
        break;
    case C_PUPPET: {
        float q = floorf(t * 7) / 7, z = floorf(w * 1.6f) / 1.6f;
        c.hips = (V3){ 0, 14 * sinf(q * 5), 10 * sinf(q * 6) }; c.chest = (V3){ 14 * sinf(q * 4.1f), 0, 16 * sinf(q * 5) };
        c.head = (V3){ 14 + 22 * sinf(q * 6.3f), 178, 34 * sinf(q * 4.4f) };      // its face is on its back
        for (int i = 0; i < 2; i++) { float p = sinf(z + i * PI); leg(&c, i, 62 * p, p > .3f ? 70 * p : 0, 10); }
        break; }
    case C_DANCE: {                                          // four kinds of steps, four beats each
        float b = t / .44f, hit = 1 - powf(1 - fmodf(b, 1), 3), sway = sinf(b * PI), half = sinf(b * PI * .5f);
        int beat = (int)b, kind = beat / 4 % 4, left = beat & 1;
        for (int i = 0; i < 2; i++) {
            float d = i ? 1 : -1;
            int on = i == left;
            V3 *up = &c.arm[i][0], *low = &c.arm[i][1];
            if (kind == 0) {                                 // one finger to the sky, then to the ground
                *up = on ? vlerp(dir(d * .2f, -.6f, .6f), dir(d * .55f, 1, .2f), hit) : dir(d * .9f, -.55f, -.1f); *low = on ? *up : dir(-d * .75f, -.35f, .5f);
                leg(&c, i, on ? 6 : 24 * hit, on ? 8 : 40 * hit, 16);
            } else if (kind == 1) {                          // squats and kicks
                *up = dir(d * .9f, -.2f, .6f); *low = dir(-d, .12f, .25f);
                leg(&c, i, on ? 88 : 62, on ? 104 - 96 * hit : 128, on ? 4 : 26);
            } else if (kind == 2) {                          // a wave goes through its arms
                *up = dir(d, .55f * sinf(b * PI + i * PI), .1f); *low = dir(d * .55f, sinf(b * PI + i * PI + 1.1f), .1f);
                leg(&c, i, 12 + 12 * sway * d, 34 + 20 * sway * d, 20);
            } else {                                         // round and round over its head, and the knees knock
                *up = dir(d * .3f, 1, .35f * sinf(b * PI * 2 + i)); *low = dir(cosf(b * PI * 2) * .8f, .75f, sinf(b * PI * 2) * .8f);
                leg(&c, i, 26 + 14 * fabsf(sway), 60 + 30 * fabsf(sway), 24 * half);
            }
        }
        c.hips = (V3){ kind == 1 ? 14 : 4, 26 * half, 20 * sway }; c.chest = (V3){ kind == 1 ? 18 : -6 + 10 * sway, -22 * half, -24 * sway };
        c.head = (V3){ 12 - 34 * hit, 30 * half, 30 * sway };
        break; }
    }
    return c;
}

Crazy crazy_mix(const Crazy *a, const Crazy *b, float k)
{
    Crazy c;
    c.hips = vlerp(a->hips, b->hips, k); c.chest = vlerp(a->chest, b->chest, k); c.head = vlerp(a->head, b->head, k);
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { c.arm[i][j] = vunit(vlerp(a->arm[i][j], b->arm[i][j], k)); c.leg[i][j] = vunit(vlerp(a->leg[i][j], b->leg[i][j], k)); }
    return c;
}
