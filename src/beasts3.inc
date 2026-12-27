// The Wall Ripper: only in Shiganshina. It tears the back wall in two, roars so that every house flies to the walls, and titans pour in.
// It wears four slabs of the wall: both shoulders, chest and back. Blades bounce off them. Put both hooks into one slab and hold on, and it tears off:
// you rip its armour the way it ripped the wall. Under each slab is a wound, and only wounds can be cut. health[0..3]: 1 = that slab is on.
// A wound stays open for 16 seconds, then it slams a new piece of the wall on it. At three quarters, half and a quarter of its health it roars,
// all four slabs are back, and more titans come in through the hole.
#define RIP_HOLD 3.f                                         // how long both hooks have to stay in a slab
#define RIP_WOUND 16.                                        // how long a wound stays open
#define RIP_HEALTH 30000
#define RIP_WALK 4.f                                         // it walks up to the wall from outside
#define RIP_TEAR 7.f                                         // the wall starts to move
#define RIP_OPEN 11.f                                        // and is open
#define RIP_IN 14.5f                                         // it stands in the town and roars: the houses fly
#define RIP_FLOOD 16.5f                                      // the first titans come
static const char *const slab_names[4] = { "right shoulder", "left shoulder", "chest", "back" };
static int rip_latch = -1, rip_regrown, rip_flooded, rip_gate;
static float rip_hold;
static double rip_next_flood, rip_said, rip_back[4];
int test_ripper_anywhere;                                    // for the tests: also where there is no Shiganshina

static int slabs_on(void) { int n = 0; for (int i = 0; i < 4; i++) n += health[i] > 0; return n; }
static const char *ripper_status(void)
{
    static char s[170];
    int p = (int)(health[CORE] * 100ll / (most(CORE) > 0 ? most(CORE) : 1)), on_ = slabs_on();
    if (act == A_ARRIVE) return "Wall Ripper: it is tearing the back wall apart!";
    if (on_ == 4) snprintf(s, sizeof s, "Wall Ripper: %d%% left. Put both hooks into a slab of wall on it and hold on, to tear it off", p);
    else snprintf(s, sizeof s, "Wall Ripper: %d%% left. %d wound%s open: cut %s! %d slab%s still on it", p, 4 - on_, on_ == 3 ? " is" : "s are", on_ == 3 ? "it" : "them", on_, on_ == 1 ? " is" : "s are");
    return s;
}
static void ripper_start(void) { rip_latch = -1; rip_hold = 0; rip_regrown = rip_flooded = rip_gate = 0; rip_next_flood = 0; for (int i = 0; i < 4; i++) rip_back[i] = 0; }

/// Host: the game's own titans, big ones. They come in through the hole in the wall: the places are on the streets just inside it.
static void flood(int n)
{
    static const float street[6] = { -26, -13, 34, -8, 30, -22 };
    void *all[64];
    int have = game_titans(all, 64);
    for (int i = 0; i < n && have + i < 16; i++) {
        V3 at = { street[rip_gate % 6] + rnd(-2, 2), home.y, -428 + (rip_gate / 3 % 2) * 9 };
        rip_gate++;
        spawn_titan_at(i % 3 == 2 ? "Abnormal" : "Normal", rnd(7, 10), at);
        dust((V3){ at.x, home.y + 20, -440 }, 30);
    }
    sfx("step", (V3){ 0, home.y, -440 }, 1, 500, .5f);
}

static int ripper_hit(V3 p, float reach, int amount)
{
    for (int k = 0; k < 4; k++) {
        if (vdist(p, spot_at_(k)) > 9 + reach) continue;
        if (health[k] > 0) { word("Your blade bounces off the stone! Put both hooks into this slab and hold on, to tear it off"); return 0; }
        tell("Wound hit! %d", amount);
        burst(M_BSPARK, p, 5, 9, 1.4f);
        sfx("tink", p, 1, 30, rnd(.6f, .8f));
        say_hit(k, amount);
        return 1;
    }
    if (hdist(p, shown) < K->wide + reach && p.y < shown.y + K->top) word(slabs_on() == 4 ? "Nothing cuts it. Tear a slab of wall off it with both hooks first" : "Only its open wounds can be cut");
    return 0;
}

static void ripper_heard(int what, int amount, int by)
{
    if (what >= 300 && what < 304) {                         // someone tore a slab off
        int k = what - 300;
        char s[120];
        if (health[k] <= 0 || act == A_ARRIVE) return;
        health[k] = 0;
        rip_back[k] = now_s() + RIP_WOUND;
        snprintf(s, sizeof s, "%s tore the slab off its %s! Cut the wound under it, before it covers it again", person_name(by), slab_names[k]);
        frost_announce(s);
        begin(A_HURT, pos);
        next_attack = now_s() + length[kind][A_HURT] + .5;
        return;
    }
    if (what >= 0 && what < 4 && health[what] <= 0) damage(CORE, amount, by);
}

static int ripper_lead(float dt, V3 T, int has, float d, float speed, V3 *to)
{
    double now = now_s();
    float t = (float)(now - act_at), r = rnd(0, 1), age = (float)(now - born);
    int a = act;
    if (a == A_ARRIVE) {
        float z = t < RIP_WALK ? lerpf(-560, -500, t / RIP_WALK) : t < RIP_OPEN ? -500 : lerpf(-500, home.z, smooth((t - RIP_OPEN) / (RIP_IN - RIP_OPEN - .4f)));
        pos = (V3){ 0, home.y, z };
        yaw = 0;
        if (age > RIP_FLOOD && !rip_flooded) { rip_flooded = 1; flood(8); frost_announce("Titans pour in through the hole in the wall!"); rip_next_flood = now + 25; }
        return -1;
    }
    pos.y = gy;
    if (a < 0 && has && d > 6) yaw = yaw_of(vsub(T, pos));
    if (now > rip_next_flood && rip_flooded) { rip_next_flood = now + 18; flood(3); }
    for (int k = 0; k < 4; k++) if (health[k] <= 0 && now > rip_back[k]) {       // it slams a new piece of the wall on the wound
        health[k] = 1;
        send_state(1);
        char s[80];
        snprintf(s, sizeof s, "The Wall Ripper covers its %s again", slab_names[k]);
        frost_announce(s);
    }
    int left = (int)(health[CORE] * 4ll / (most(CORE) > 0 ? most(CORE) : 1)), step = left >= 3 ? 0 : 3 - left;      // 1, 2, 3: under three quarters, half, a quarter
    if (step > rip_regrown && health[CORE] > 0 && (a < 0 || a == A_HURT || (a == A_ROAR && t > 2))) {      // it tears new stone out of the wall
        rip_regrown = step;
        for (int k = 0; k < 4; k++) health[k] = 1;
        if (a != A_ROAR) { begin(A_ROAR, pos); next_attack = now + length[kind][A_ROAR] + .5; }
        flood(4);
        send_state(1);
        frost_announce(step == 3 ? "The Wall Ripper is nearly beaten: it is faster now, and all its slabs are back!" : "The Wall Ripper tears new slabs out of the wall, and more titans come in!");
        return -1;
    }
    if (a >= 0) return -1;
    if (next_attack > now + (rip_regrown >= 2 ? .5 : 1.2)) next_attack = now + (rip_regrown >= 2 ? .5 : 1.2);
    if (!(has && now > next_attack)) {
        if (has && d > 55) { walk_to(T, 10 * speed, dt); pos.x = clampf(pos.x, -300, 300); pos.z = clampf(pos.z, -420, 380); }
        return -1;
    }
    *to = (V3){ T.x, gy, T.z };
    return d < 60 && last_act != A_2 && r < .55f ? A_2 : d < 95 && last_act != A_3 && r < .7f ? A_3 : A_1;
}

static void ripper_acting(V3 head, int have)
{
    double now = now_s();
    float t = (float)(now - act_at);
    V3 none = { 1, 1, 1 }, gap = { 0, home.y, -447 }, chest = vup(shown, K->middle);
    (void)head; (void)have;
    if (act == A_ARRIVE) {
        if (cue(0, 0)) sfx("rumble", gap, 1, 500, .45f);
        if (t < RIP_WALK && now > next_step) { next_step = now + 1.05; sfx("step", gap, 1, 500, .4f); buzz(0, .5f, .15f); buzz(1, .5f, .15f); for (int i = 0; i < 6; i++) dust((V3){ rnd(-60, 60), home.y + rnd(0, 80), -446 }, 10); }
        if (cue(1, RIP_WALK)) { sfx("slam", gap, 1, 500, .5f); for (int i = 0; i < 10; i++) dust((V3){ rnd(-8, 8), home.y + i * 9, -446 }, 14); }
        if (t > RIP_WALK && t < RIP_TEAR && now > next_dust) { next_dust = now + .22; V3 p = { rnd(-6, 6), home.y + rnd(0, 90), -446 }; dust(p, 12); burst(M_BROCK, p, 3, 14, 2.5f); sfx("break", p, .8f, 400, rnd(.4f, .7f)); }
        if (cue(2, RIP_TEAR)) { sfx("roar", gap, 1, 600, K->pitch); sfx("break", gap, 1, 600, .3f); buzz(0, 1, .6f); buzz(1, 1, .6f); }
        if (t > RIP_TEAR && t < RIP_OPEN + .5f && now > next_dust) {      // stones fall out of the tear
            float wide = 13 + 38 * smooth((t - RIP_TEAR) / (RIP_OPEN - RIP_TEAR));
            next_dust = now + .1;
            for (int s = -1; s <= 1; s += 2) { V3 p = { s * wide, home.y + rnd(5, 88), rnd(-462, -448) }; beast_bit(rr() < .5f ? M_BROCK : M_LUMP, p, (V3){ -s * rnd(2, 10), rnd(-2, 6), rnd(2, 14) }, 3, rnd(2.5f, 6), .02f, 1); dust(p, 13); }
            if (rr() < .3f) sfx("rumble", gap, .9f, 500, rnd(.5f, .9f));
        }
        if (t > RIP_OPEN && t < RIP_IN && now > next_step) { next_step = now + .9; sfx("step", shown, 1, 400, .4f); dust(shown, 30); buzz(0, .7f, .2f); buzz(1, .7f, .2f); }
        if (cue(3, RIP_IN)) {                                // the roar that throws the houses
            sfx("roar", chest, 1, 800, K->pitch * .8f);
            buzz(0, 1, 1); buzz(1, 1, 1);
            for (int i = 0; i < 24; i++) beast_bit(M_BDUST, vup(shown, 2), vmul(ahead(i * 15), 60), 2.2f, 8, 14, 0);
            if (am_host) frost_announce("The Wall Ripper roars, and every house flies to the walls!");
        }
        return;
    }
    if (act == A_HURT) { if (cue(0, 0)) { sfx("break", chest, 1, 300, .4f); sfx("roar", chest, .8f, 300, K->pitch * 1.3f); burst(M_BROCK, chest, 16, 20, 4); } }
    else if (act == A_ROAR) {
        if (cue(0, .6f)) { sfx("roar", chest, 1, 600, K->pitch); buzz(0, 1, .8f); buzz(1, 1, .8f); for (int i = 0; i < 16; i++) beast_bit(M_BDUST, vup(shown, 2), vmul(ahead(i * 22.5f), 45), 1.8f, 8, 12, 0); }
        if (cue(1, 2.2f)) { for (int i = 0; i < 2; i++) { burst(M_BROCK, spot_at_(i), 12, 14, 3); sfx("slam", spot_at_(i), 1, 300, .7f); } }
    } else if (act == A_1) {                                 // it throws pieces of the wall
        if (cue(0, .7f)) {
            sfx("rumble", chest, 1, 300, .8f);
            for (int i = 0; i < 9 + rip_regrown * 3; i++) { float w = rr() * 2 * PI, far_ = i ? 12 + rr() * 34 : 0; V3 b = { aim.x + sinf(w) * far_, aim.y, aim.z + cosf(w) * far_ }; hazard(H_SHOT, M_LUMP, vup(shown, 62), b, now + i * .16, now + 2.3 + i * .16, 0, 9, 34, (V3){ 6, 6, 6 }, M_BMARK, 0); }
        }
    } else if (act == A_2) {                                 // it stamps: be off the ground
        if (cue(0, 0)) { hazard(H_ZONE, 0, (V3){ shown.x, gy, shown.z }, shown, now, act_at + 1.7, act_at + 2, 75, 9, none, M_BMARK, 0); sfx("rumble", shown, 1, 300, .6f); }
        if (cue(1, 1.7f)) { sfx("slam", shown, 1, 500, .4f); buzz(0, 1, .4f); buzz(1, 1, .4f); for (int i = 0; i < 20; i++) beast_bit(M_BDUST, vup(shown, 1), vmul(ahead(i * 18), 50), 1.5f, 7, 12, 0); }
    } else if (act == A_3) {                                 // its claws sweep over the ground in front of it
        if (cue(0, .2f)) {
            float mid = yaw_of(vsub(aim, shown));
            for (int i = 0; i < 9; i++) { V3 p = vadd((V3){ shown.x, gy, shown.z }, vmul(ahead(mid - 64 + i * 16), 50 + (i % 2) * 22)); zone(0, p, act_at + 1.5 + i * .07, .3f, 15, 34, none, M_BMARK); }
        }
        if (cue(1, 1.5f)) { sfx("slam", shown, 1, 400, .9f); dust(vadd(shown, vmul(ahead(facing), 50)), 30); }
    }
}

/// Everyone, every frame: the wall and the houses, its slabs, and my own hooks in a slab.
static void ripper_tick(void)
{
    double now = now_s();
    float age = (float)(now - born), dt = 1 / 72.f;
    static double last;
    if (last > 0 && now - last < .2) dt = (float)(now - last);
    last = now;
    rip_drive(clamp01((age - RIP_TEAR) / (RIP_OPEN - RIP_TEAR)), age >= RIP_IN ? born + RIP_IN : 0);
    for (int i = 0; i < 4; i++) {
        int is = health[i] > 0;
        void *g = P("5678"[i]);
        if (had[i] != is) {
            V3 c = spot_at_(i);
            had[i] = is;
            sfx(is ? "slam" : "break", c, 1, 300, .5f);
            burst(M_BROCK, c, 14, 18, 3);
            if (!is) beast_bit(M_WALLSLAB, c, vadd(vmul(vunit(vsub(c, vup(shown, K->middle))), 16), (V3){ 0, 6, 0 }), 4, 14, .02f, 1);
        }
        if (g && is != shown_legs[i]) { shown_legs[i] = is; const char *q = strchr(K->groups, "5678"[i]); if (q) go_show(il2_held(part[q - K->groups]), is); }
    }
    V3 l, r;                                                 // my hooks
    if (act == A_ARRIVE || !hooks_at(&l, &r)) { rip_latch = -1; rip_hold = 0; return; }
    if (rip_latch < 0) for (int k = 0; k < 4; k++) if (health[k] > 0 && vdist(l, spot_at_(k)) < 13 && vdist(r, spot_at_(k)) < 13) { rip_latch = k; rip_hold = 0; sfx_me("tink", .6f); }
    if (rip_latch < 0) return;
    if (health[rip_latch] <= 0) { rip_latch = -1; return; }  // someone else was faster
    if (vdist(l, spot_at_(rip_latch)) > 17 || vdist(r, spot_at_(rip_latch)) > 17) { rip_latch = -1; rip_hold = 0; tell("A hook came loose: both hooks have to stay in the slab"); return; }
    rip_hold += dt;
    buzz(0, .5f, .1f); buzz(1, .5f, .1f);
    if (now > rip_said) { rip_said = now + .5; tell("Tearing the slab off its %s... %d%%", slab_names[rip_latch], (int)(clamp01(rip_hold / RIP_HOLD) * 100)); if (rr() < .6f) burst(M_BROCK, spot_at_(rip_latch), 3, 8, 1.5f); }
    if (rip_hold < RIP_HOLD) return;
    say_hit(300 + rip_latch, 1);
    rip_latch = -1;
    rip_hold = -1;                                           // not at once again
}

static void ripper_limbs(float t, float w, float *sl, float *sr, float *el, float *er, float *zl, float *zr, float *hl, float *hr, float *kl, float *kr, float *pitch, float *roll, float *lift, float *head)
{
    (void)hl; (void)hr; (void)kl; (void)kr; (void)lift;
    if (act == A_ARRIVE) {
        if (t > RIP_WALK && t < RIP_OPEN) {                  // its claws are in the wall, and it pulls it apart
            float pull = smooth((t - RIP_TEAR) / (RIP_OPEN - RIP_TEAR));
            *sl = *sr = -95; *el = *er = -18 - 30 * pull; *zl = 8 - 62 * pull; *zr = -8 + 62 * pull; *pitch = 10 - 14 * pull + (t < RIP_TEAR ? 2 * sinf(t * 14) : 0); *head = -6;
        } else if (t >= RIP_IN) { float k = smooth((t - RIP_IN) / .5f); *sl = *sr = -40 * k; *zl = -60 * k; *zr = 60 * k; *el = *er = -30 * k; *pitch = -14 * k; *head = -28 * k; }
    }
    else if (act == A_HURT) { *pitch = 8 * sinf(t * 9) * (1 - t / 3); *roll = 9 * sinf(t * 7) * (1 - t / 3); *sl = *sr = -40; *el = *er = -70; *head = 14; }
    else if (act == A_ROAR) { float k = smooth(t / .6f) * (1 - smooth((t - 4) / .8f)); *sl = *sr = -40 * k; *zl = -60 * k; *zr = 60 * k; *el = *er = -30 * k; *pitch = -14 * k; *head = -28 * k; }
    else if (act == A_1) { float up = smooth(t / .6f) * (t < .9f), down = clamp01((t - .9f) / .2f) * (t < 2); *sl = *sr = -170 * up - 40 * down; *el = *er = -30 * up; *pitch = -10 * up + 18 * down; }
    else if (act == A_2) { float up = smooth(t / 1.2f) * (t < 1.6f), down = clamp01((t - 1.6f) / .12f) * (t < 2.4f); *hr = -70 * up; *kr = 80 * up; *pitch = -6 * up + 10 * down; *roll = -5 * up; *sl = *sr = -20 * down; }
    else if (act == A_3) { float back = smooth(t / 1.2f) * (t < 1.4f), sweep = clamp01((t - 1.4f) / .5f) * (t < 2.6f); *sr = -70 * (back + sweep); *zr = 70 * back - 80 * sweep; *er = -15; *pitch = 22 * (back + sweep); *roll = 10 * back - 14 * sweep; *sl = -20; }
    (void)w;
}
