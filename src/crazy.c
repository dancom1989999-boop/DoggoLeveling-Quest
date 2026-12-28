// How a Super Abnormal moves. Nothing of the game in here: only numbers. The same as Crazy.cs of the PC mod.
#include "crazy.h"
#include <stdint.h>

static float hash(uint32_t n) { n ^= n >> 16; n *= 0x45D9F3Bu; n ^= n >> 16; n *= 0x45D9F3Bu; n ^= n >> 16; return (n & 0xffff) / 65535.f; }
/// Goes to somewhere else so many times a second. hold: how much of that time it stays where it is. From -1 to 1.
static float drift(float t, float rate, float hold, int which)
{
    float q = t * rate;
    int k = (int)floorf(q);
    float a = hash((uint32_t)(k * 31 + which * 977 + 5)), b = hash((uint32_t)((k + 1) * 31 + which * 977 + 5));
    return lerpf(a, b, smooth((q - k - hold) / (1 - hold))) * 2 - 1;
}

/// When it is mad: every third thing or so is quiet, and that is worse.
static const int things[16] = { C_STARE, C_SPRINT, C_FLAIL, C_STALK, C_BACK, C_PUPPET, C_LOOM, C_GALLOP, C_FREEZE, C_STARE, C_CRAB, C_SPIN, C_STALK, C_CLUTCH, C_DRUNK, C_LOOM };
static int does(int slot, int id) { return hash((uint32_t)(slot * 13 + id * 57 + 3)) < .62f ? C_PLAIN : things[(int)(hash((uint32_t)(slot * 7 + id * 131)) * 15.999f)]; }
int crazy_mode(int id, double time, float *in)
{
    double at = time + (id % 97) * .37;
    int slot = (int)floor(at / CRAZY_SLOT), now = does(slot, id);
    *in = (float)(at - slot * CRAZY_SLOT);
    return now == does(slot - 1, id) ? C_PLAIN : now;        // never the same madness twice
}

static V3 dir(float x, float y, float z) { return vunit((V3){ x, y, z }); }
/// A leg: so far forwards, the knee bent by so much, and out to the side. In degrees.
static void leg(Crazy *c, int i, float fore, float knee, float out)
{
    float s = i ? 1 : -1, a = fore * PI / 180, b = (fore - knee) * PI / 180, o = out * PI / 180;
    c->leg[i][0] = (V3){ s * sinf(o), -cosf(a) * cosf(o), sinf(a) * cosf(o) };
    c->leg[i][1] = vunit((V3){ s * sinf(o) * .25f, -cosf(b), sinf(b) });
}
/// Two legs that run: how far they swing, how much the knee comes up.
static void run(Crazy *c, float walk, float far_, float lift, float base, float knee, float out)
{
    for (int i = 0; i < 2; i++) { float p = walk + (i ? PI : 0), up = .5f + .5f * cosf(p); leg(c, i, base + far_ * sinf(p), knee + lift * up * up, out); }
}

Crazy crazy_pose(int mode, float t, float w, int side)
{
    Crazy c = { 0 };
    float s = sinf(w);
    for (int i = 0; i < 2; i++) {                            // arms first: they differ the most. The lower part always comes a moment after the upper one
        float d = i ? 1 : -1, o = i * 2.1f;
        V3 up = { d * .3f, -1, 0 }, low = up;
        switch (mode) {
        case C_FLAIL:                                        // arms over its head, thrown around like wet ropes
            up = dir(d * (.6f + .4f * sinf(4.3f * t + o)), .4f + .8f * sinf(3.5f * t + o), .6f * cosf(3.9f * t + o));
            low = dir(d * (.35f + .8f * sinf(4.3f * t + o - 1)), .4f + 1.1f * sinf(3.5f * t + o - 1.1f), .9f * cosf(3.9f * t + o - 1));
            break;
        case C_SPRINT:                                       // they trail behind it and sway
            up = dir(d * .42f, .08f + .14f * sinf(6 * t + o), -1); low = dir(d * (.25f + .15f * sinf(6 * t + o - .9f)), .25f + .3f * sinf(6 * t + o - 1.2f), -1);
            break;
        case C_FREEZE:                                       // twists into a wrong shape, slowly, then into another one
            up = dir(d * (.5f + .5f * fabsf(drift(t, .8f, .35f, 1 + i))), drift(t, .8f, .35f, 3 + i), .8f * drift(t, .8f, .35f, 5 + i));
            low = dir(drift(t - .15f, .8f, .35f, 7 + i), drift(t - .15f, .8f, .35f, 9 + i) + .03f * sinf(15 * t), drift(t - .15f, .8f, .35f, 11 + i));
            break;
        case C_SPIN:                                         // an aeroplane
            up = dir(d, .1f + .2f * sinf(2.6f * t + o), -.1f); low = dir(d, .1f + .34f * sinf(2.6f * t + o - .9f), -.3f);
            break;
        case C_BACK:                                         // it is bent over backwards: they hang down behind its head
            up = dir(d * .45f, -.35f, -.9f + .2f * sinf(3 * t + o)); low = dir(d * (.15f + .3f * sinf(3 * t + o - .8f)), -1, -.35f + .3f * sinf(2.6f * t + o - .8f));
            break;
        case C_CRAB: {                                       // claws up, open and shut
            float shut = .5f + .5f * sinf(5 * t + o);
            up = dir(d, .1f + .15f * sinf(2.5f * t), .35f); low = dir(-d * .6f * shut + d * .25f, 1, .35f);
            break; }
        case C_CLUTCH:                                       // both hands on its head, elbows out
            up = dir(d * .95f, .42f + .08f * sinf(5 * t), .35f); low = dir(-d * .8f, .75f, -.12f);
            break;
        case C_DRUNK: {                                      // windmills
            float a = 2.9f * t + i * 2.4f, b = a - .8f;
            up = dir(d * .45f, cosf(a), sinf(a)); low = dir(d * .2f, cosf(b), sinf(b));
            break; }
        case C_GALLOP: {                                     // they are its front legs
            float p = w + .5f * i + PI * .9f;
            up = dir(d * .22f, -1, .25f + .75f * sinf(p)); low = dir(d * .05f, -1, .1f + .45f * sinf(p - .5f) + .2f * cosf(p));
            break; }
        case C_PUPPET: {                                     // elbows on strings, the rest dangles after them
            float e = drift(t, 1.5f, .3f, 50 + i), f = drift(t - .22f, 1.5f, .1f, 50 + i);
            up = dir(d * .95f, .3f + .55f * e, .1f); low = dir(d * .5f * f, -1, .4f * drift(t - .22f, 1.5f, .1f, 52 + i));
            break; }
        case C_STARE:                                        // they just hang there, a bit too long
            up = dir(d * .2f, -1, .06f); low = dir(d * .06f, -1, .16f + .03f * sinf(1.3f * t + o));
            break;
        case C_STALK:                                        // hands half up, ready
            up = dir(d * .5f, -.7f, .5f + .1f * sinf(1.8f * t + o)); low = dir(d * (.05f + .12f * sinf(1.8f * t + o - .8f)), .2f + .14f * sinf(1.4f * t + o - .8f), 1);
            break;
        case C_LOOM: {                                       // pulls itself together, grows, and opens its arms over you
            float grow = smooth((t - .9f) / 1.5f), lean = smooth((t - 2.5f) / 1.3f);
            up = vunit(vlerp(dir(-d * .1f, -.8f, .6f), dir(d, .55f - .1f * lean + .06f * sinf(1.7f * t + o), .1f + .35f * lean), grow));
            low = vunit(vlerp(dir(-d * .7f, .2f, .6f), vlerp(dir(d * .55f, 1, .1f), dir(d * .25f, .15f + .1f * sinf(1.7f * t + o - .8f), 1), lean), smooth((t - 1.1f) / 1.5f)));
            break; }
        case C_EAT:                                          // the hand that holds somebody goes to its mouth (see reach); the other one shakes with greed
            up = dir(d * .55f, -.75f, .4f); low = dir(-d * (.25f + .1f * sinf(3 * t)), .35f + .12f * sinf(4.1f * t), .9f);
            break;
        case C_CHEW: {                                       // stuffs it in with both hands, then lets them sink
            float stuff = 1 - smooth((t - 1.5f) / .9f);
            up = vunit(vlerp(dir(d * .3f, -1, .1f), dir(d * .55f, -.25f + .06f * sinf(5 * t + i * PI), .8f), stuff)); low = vunit(vlerp(dir(d * .12f, -1, .25f), dir(-d * .62f, .75f, .22f), stuff));
            break; }
        }
        c.arm[i][0] = up; c.arm[i][1] = low;
    }
    switch (mode) {
    case C_FLAIL:
        c.hips = (V3){ 14, 20 * s, 10 * s }; c.chest = (V3){ 24 + 12 * sinf(2.9f * t), -30 * s, -14 * s + 10 * sinf(2.3f * t) };
        c.head = (V3){ 6 + 24 * sinf(3.4f * t), 32 * sinf(2.5f * t), 38 * sinf(2.9f * t) }; c.jaw = .5f + .4f * sinf(2.3f * t);
        run(&c, w, 48, 78, 12, 14, 10); break;
    case C_SPRINT:                                           // low, straight at you, and its face never leaves yours
        c.hips = (V3){ 32, 8 * s, 0 }; c.chest = (V3){ 54, -10 * s, 5 * s }; c.head = (V3){ -6, 0, 9 * sinf(3 * t) }; c.look = .8f; c.jaw = .8f * smooth(t / 2);
        run(&c, w, 60, 88, 12, 12, 4); break;
    case C_FREEZE:
        c.hips = (V3){ 12 * drift(t, .6f, .3f, 20), 22 * drift(t, .6f, .3f, 21), 10 * drift(t, .6f, .3f, 22) };
        c.chest = (V3){ 26 * drift(t, .8f, .35f, 23), 44 * drift(t, .8f, .35f, 24), 30 * drift(t, .8f, .35f, 25) };
        c.head = (V3){ 34 * drift(t, 1.1f, .45f, 26), 75 * drift(t, 1.1f, .45f, 27), 58 * drift(t, 1.1f, .45f, 28) }; c.jaw = .5f + .5f * drift(t, .8f, .2f, 29);
        for (int i = 0; i < 2; i++) leg(&c, i, 12 + 20 * drift(t, .6f, .3f, 30 + i), 26 + 20 * drift(t, .6f, .3f, 32 + i), 12 + 8 * drift(t, .6f, .3f, 34 + i));
        break;
    case C_SPIN:
        c.hips = (V3){ -6, 0, 8 * sinf(2.6f * t) }; c.chest = (V3){ -18, 0, 13 * sinf(2.6f * t) }; c.head = (V3){ -48 + 6 * sinf(2 * t), 0, 20 * sinf(2.6f * t - .6f) }; c.jaw = .7f;
        run(&c, w, 26, 60, 8, 10, 10); break;
    case C_BACK:
        c.hips = (V3){ -34, 0, 6 * s }; c.chest = (V3){ -86, 10 * s, 0 }; c.head = (V3){ -142 + 8 * sinf(2.4f * t), 26 * sinf(1.7f * t), 0 }; c.jaw = .5f;
        run(&c, w, 26, 40, 34, 58, 20); break;
    case C_CRAB:
        c.hips = (V3){ 10, 0, 6 * sinf(5 * t) }; c.chest = (V3){ 26, 0, -9 * sinf(5 * t) }; c.head = (V3){ -10, 0, 44 * sinf(2.5f * t) }; c.look = .6f; c.jaw = .35f + .35f * sinf(5 * t);
        for (int i = 0; i < 2; i++) { float p = .5f + .5f * sinf(w * 1.4f + i * PI); leg(&c, i, 34 + 22 * p, 104 + 22 * p, 56 - 14 * p); }
        break;
    case C_CLUTCH:
        c.hips = (V3){ 12 + 10 * sinf(2.4f * t), 0, 0 }; c.chest = (V3){ 32 + 22 * sinf(2.4f * t), 14 * sinf(5 * t), 0 }; c.head = (V3){ 28 + 18 * sinf(2.4f * t - .4f), 34 * sinf(5 * t - .5f), 9 * sinf(3.7f * t) }; c.jaw = .5f + .5f * sinf(2.4f * t);
        for (int i = 0; i < 2; i++) { float p = .5f + .5f * sinf(w + i * PI); p *= p; leg(&c, i, 6 + 70 * p, 12 + 80 * p, 8); }
        break;
    case C_DRUNK:
        c.hips = (V3){ 10 * sinf(1.4f * t), 16 * sinf(1.1f * t), 14 * sinf(1.9f * t) }; c.chest = (V3){ 8 + 24 * sinf(1.4f * t - .5f), 0, 34 * sinf(1.9f * t - .4f) };
        c.head = (V3){ 30 * sinf(1.4f * t - 1), 0, 62 * sinf(1.9f * t - 1) }; c.jaw = .4f;
        run(&c, w, 32, 50, 10, 24, 6 + 10 * sinf(1.9f * t)); break;
    case C_GALLOP:
        c.hips = (V3){ 74 + 8 * s, 0, 5 * s }; c.chest = (V3){ 88 + 12 * sinf(w - .6f), 0, -6 * s }; c.head = (V3){ 4 + 14 * sinf(w - 1), 0, 40 * drift(t, .7f, .3f, 41) }; c.look = .75f; c.jaw = .7f;
        for (int i = 0; i < 2; i++) { float p = w + .45f * i; leg(&c, i, 52 + 42 * sinf(p), 92 + 34 * cosf(p), 14); }
        break;
    case C_PUPPET:
        c.hips = (V3){ 0, 14 * drift(t, 1.5f, .3f, 60), 10 * drift(t, 1.5f, .3f, 61) }; c.chest = (V3){ 14 * drift(t, 1.5f, .3f, 62), 0, 18 * drift(t, 1.5f, .3f, 63) };
        c.head = (V3){ 14 + 18 * drift(t - .2f, 1.5f, .1f, 64), 178, 32 * drift(t - .2f, 1.5f, .1f, 65) }; c.jaw = .3f;      // its face is on its back
        for (int i = 0; i < 2; i++) { float p = sinf(w + i * PI), k = .5f + .5f * p; leg(&c, i, 52 * p, 4 + 62 * k * k, 10); }
        break;
    case C_PLAIN: case C_STARE:                              // stands still, straight, and looks. Its head sinks to one side, very slowly. Then it smiles
        c.hips = (V3){ 0, 0, 0 }; c.chest = (V3){ 6 + 2.5f * sinf(1.3f * t), 0, 0 }; c.head = (V3){ 6, 0, 46 * smooth((t - .8f) / 2.6f) }; c.look = 1; c.jaw = .75f * smooth((t - 3.2f) / 1.4f);
        for (int i = 0; i < 2; i++) leg(&c, i, 1, 3, 4);
        break;
    case C_STALK:                                            // long careful steps, bent low, its face always on you
        c.hips = (V3){ 22, 7 * s, 4 * s }; c.chest = (V3){ 46 + 3 * sinf(1.8f * t), -9 * s, -4 * s }; c.head = (V3){ 0, 0, 20 * sinf(.9f * t) }; c.look = 1; c.jaw = .2f + .15f * sinf(1.8f * t);
        run(&c, w, 34, 52, 30, 44, 9); break;
    case C_LOOM: {
        float grow = smooth((t - .9f) / 1.5f), lean = smooth((t - 2.5f) / 1.3f), down = smooth(t / .8f) * (1 - grow);
        c.hips = (V3){ 26 * down + 8 * lean, 0, 0 }; c.chest = (V3){ 58 * down - 20 * grow * (1 - lean) + 40 * lean, 0, 5 * sinf(1.7f * t) * lean }; c.head = (V3){ 50 * down - 14 * grow * (1 - lean) + 10 * lean, 0, 16 * sinf(1.2f * t) * lean };
        c.look = .2f + .8f * lean; c.jaw = smooth((t - 2.3f) / 1);
        for (int i = 0; i < 2; i++) leg(&c, i, 6 + 34 * down + 6 * lean, 10 + 62 * down + 8 * lean, 8 + 10 * grow);
        break; }
    case C_EAT: {                                            // lifts it up, looks at it, puts its head to one side... and opens its mouth
        float d = side ? 1 : -1, admire = smooth((t - .4f) / .8f) * (1 - smooth((t - 1.6f) / .7f)), bite = smooth((t - 1.6f) / .9f), gnaw = smooth((t - 2.6f) / .4f);
        c.hips = (V3){ 4 + 6 * bite, -8 * d, 0 }; c.chest = (V3){ 8 + 14 * bite, -10 * d * (1 - bite), 0 }; c.head = (V3){ 10 + 8 * admire + 6 * bite - 8 * gnaw * sinf(6 * t), 6 * d * (1 - bite), 34 * admire * sinf(1.1f * t + .6f) - 7 * d * bite };
        c.jaw = .12f + .88f * smooth((t - 1.1f) / 1.1f) - .4f * gnaw * (.5f + .5f * sinf(6 * t)); c.reach = smooth(t / .9f) + bite;
        for (int i = 0; i < 2; i++) leg(&c, i, i == side ? -8 : 18, 14, 10);
        break; }
    case C_CHEW: {                                           // chews, throws its head back, swallows, and then it looks for you again
        float back = smooth((t - 1.7f) / .7f) * (1 - smooth((t - 3) / .8f)), chew = 1 - smooth((t - 1.7f) / .5f);
        c.hips = (V3){ 6 - 10 * back, 0, 0 }; c.chest = (V3){ 22 - 34 * back, 5 * sinf(3 * t) * chew, 0 }; c.head = (V3){ 22 + 7 * sinf(6 * t) * chew - 78 * back, 9 * sinf(3 * t) * chew, 12 * sinf(2.2f * t) * chew + 30 * smooth((t - 3.1f) / .8f) };
        c.jaw = (.25f + .25f * sinf(6 * t)) * chew + .25f * back + .7f * smooth((t - 3.1f) / .8f); c.look = smooth((t - 3) / .8f);
        for (int i = 0; i < 2; i++) leg(&c, i, i ? 14 : -4, 14, 10);
        break; }
    case C_DANCE: {                                          // four kinds of steps, three beats each
        float b = t / CRAZY_BEAT, hit = smooth(fmodf(b, 1) * 1.6f), sway = sinf(b * PI), half = sinf(b * PI * .5f), knock = .5f - .5f * cosf(b * PI * 2);
        int beat = (int)b, kind = beat / 3 % 4, left = beat & 1;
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
                *up = dir(d, .55f * sinf(b * PI + i * PI), .1f); *low = dir(d * .55f, sinf(b * PI + i * PI - 1.1f), .1f);
                leg(&c, i, 12 + 12 * sway * d, 34 + 20 * sway * d, 20);
            } else {                                         // round and round over its head, and the knees knock
                *up = dir(d * .3f, 1, .35f * sinf(b * PI + i)); *low = dir(cosf(b * PI) * .8f, .75f, sinf(b * PI) * .8f);
                leg(&c, i, 26 + 14 * knock, 60 + 30 * knock, 24 * half);
            }
        }
        c.hips = (V3){ kind == 1 ? 14 : 4, 26 * half, 20 * sway }; c.chest = (V3){ kind == 1 ? 18 : -6 + 10 * sway, -22 * half, -24 * sway };
        c.head = (V3){ 8 - 26 * knock, 30 * half, 30 * sway }; c.jaw = .4f + .3f * knock;
        break; }
    }
    return c;
}

Crazy crazy_mix(const Crazy *a, const Crazy *b, float k)
{
    Crazy c;
    const float *p = (const float *)a, *q = (const float *)b;
    float *r = (float *)&c;
    for (int i = 0; i < CRAZY_FLOATS; i++) r[i] = lerpf(p[i], q[i], k);
    return c;
}

float crazy_soft(float now, float *speed, float to, float time, float dt)
{
    float w = 2 / time, x = w * dt, e = 1 / (1 + x + .48f * x * x + .235f * x * x * x), off = now - to, v = (*speed + w * off) * dt;
    *speed = (*speed - w * v) * e;
    return to + (off + v) * e;
}

void crazy_follow(Crazy *now, Crazy *speed, const Crazy *to, float dt)
{
    float *n = (float *)now, *v = (float *)speed;
    const float *q = (const float *)to;
    for (int i = 0; i < CRAZY_FLOATS; i++) n[i] = crazy_soft(n[i], &v[i], q[i], i < 9 ? .2f : i < 21 ? .22f : i < 33 ? .1f : .16f, dt);      // the body is heavy, the legs have to keep up
}
