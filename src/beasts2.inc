// The four bosses that are not beaten by cutting weak spots. What each of them does stands at the top of beasts.c.
// health[CORE] is what the bar shows. The others: dragon: pillar 0 to 3 stands; golem: 0 = the number its order is made from, 3 = how many are right so far.

#define OPEN (act == A_HURT && (kind == B_DRAGON || kind == B_SAMURAI))      // now it can be cut
static const char *ripper_status(void);
static void ripper_gone(void);
static int ripper_message(int from, int host, void **d, int n);
static void ripper_start(void);
static int ripper_hit(V3 p, float reach, int amount);
static void ripper_heard(int what, int amount, int by);
static int ripper_lead(float dt, V3 T, int has, float d, float speed, V3 *to);
static void ripper_acting(V3 head, int have);
static void ripper_tick(void);
static const char *jack_status(void);
static void jack_gone(void);
static void jack_start(void);
static int jack_hit(V3 p, float reach, int amount);
static void jack_heard(int what, int amount, int by);
static int jack_lead(float dt, V3 T, int has, float d, float speed, V3 *to);
static void jack_acting(V3 head, int have, float dt);
static void jack_tick(void);
static int jack_message(int from, int host, void **d, int n);
static int jk_phase(void);
static V3 jk_can(int i);
static void jack_limbs(float t, float w, float *sl, float *sr, float *el, float *er, float *zl, float *zr, float *hl, float *hr, float *kl, float *kr, float *pitch, float *roll, float *lift, float *head);
static void ripper_limbs(float t, float w, float *sl, float *sr, float *el, float *er, float *zl, float *zr, float *hl, float *hr, float *kl, float *kr, float *pitch, float *roll, float *lift, float *head);
#define BARRELS 8
typedef struct { int id, state, amount; V3 a, b; double t0, t1; uint32_t go; } Barrel;     // state: 1 flies here, 2 lies and burns, 3 flies back
static Barrel barrels[BARRELS];
static uint32_t pillar_go[4], glow, twin[3], shade;
static double pillar_back[4], glow_ends, next_word, parried, next_rune, flashed;
static int crash = -1, since_show, told_seq = -1;

static V3 pillar_at(int i) { float a = (i * 90 + 45) * PI / 180; V3 p = { home.x + sinf(a) * 25, home.y, home.z + cosf(a) * 25 }; p.y = floor_at(p, home.y); return p; }
static int order_n(void) { return 6 - (health[CORE] < 1 ? 1 : health[CORE] > 3 ? 3 : health[CORE]); }       // 3, 4, 5
static int order_of(int k)                                   // the k-th rune that lights up. Never the same one twice in a row
{
    uint32_t x = (uint32_t)health[0] * 2654435761u;
    int was = -1, now = 0;
    for (int i = 0; i <= k; i++) { x = x * 1103515245u + 12345u; now = (int)(x >> 16) % 5; if (now == was) now = (now + 1 + (int)(x >> 8) % 4) % 5; was = now; }
    return now;
}
static float act_length(int a) { return kind == B_GOLEM && a == A_5 ? 1.4f + .95f * order_n() : length[kind][a]; }
static void word(const char *s) { if (now_s() < next_word) return; next_word = now_s() + 4; tell("%s", s); }

static const char *own_status(void)
{
    if (kind == B_RIPPER) return ripper_status();
    if (kind == B_JACK) return jack_status();
    static char s[200];
    int p = health[CORE] * 100 / (most(CORE) > 0 ? most(CORE) : 1);
    if (kind == B_GOLEM) snprintf(s, sizeof s, act == A_6 ? "Stone Golem: now you! %d of %d right" : act == A_5 ? "Stone Golem: watch its runes!" : "Stone Golem: %d more times its runes in the right order", act == A_6 ? health[3] : health[CORE], order_n());
    else snprintf(s, sizeof s, kind == B_KRAKEN ? "Kraken: %d%% left. Hit its powder barrels back at it" : kind == B_DRAGON ? OPEN ? "Ember Dragon: %d%% left. It is down! Cut the stone on its back" : "Ember Dragon: %d%% left. Hide behind a pillar of ice when it dives" : OPEN ? "Ghost Samurai: %d%% left. His guard is broken! Cut him" : "Ghost Samurai: %d%% left. Swing hard just when he strikes", p);
    return s;
}

static void own_start(void)
{
    ripper_start();
    for (int i = 0; i < CORE; i++) health[i] = 1;
    if (kind == B_GOLEM) health[3] = 0;
    crash = -1;
    since_show = 0;
    memset(pillar_back, 0, sizeof pillar_back);
    jack_start();
}
static void own_gone(void)
{
    for (int i = 0; i < BARRELS; i++) { drop(&barrels[i].go); barrels[i].state = 0; }
    for (int i = 0; i < 4; i++) drop(&pillar_go[i]);
    for (int i = 0; i < 3; i++) drop(&twin[i]);
    drop(&glow); drop(&shade);
    ripper_gone();
    if (kind == B_JACK) jack_gone();
}

// ---- the barrels of the Kraken ----

static V3 mouth(void) { return vadd(vup(shown, 9), vmul(ahead(facing), 6)); }
static void blow_up(V3 p, float wide)
{
    V3 me;
    sfx("blast", p, 1, 40, .8f);
    burst(M_BURST, p, 5, 9, 2.4f);
    dust(p, wide);
    if (wide > 0 && my_head(&me, 0) && vdist(me, vup(p, 1)) < wide) hurt_me(0, p);
}
static void barrel_back(int id, int amount)
{
    for (int i = 0; i < BARRELS; i++) {
        Barrel *b = &barrels[i];
        if (!b->state || b->state == 3 || b->id != id) continue;
        void *tr = go_transform(il2_held(b->go));
        *b = (Barrel){ id, 3, amount, tr ? game_pos(tr) : b->b, mouth(), now_s(), now_s() + .9, b->go };
        sfx("launch", b->a, 1, 20, 1.3f);
        if (amount && am_host) net_msg(1, 0, "beastbar", "i", id);
        return;
    }
}
static void barrels_tick(void)
{
    double now = now_s();
    for (int i = 0; i < BARRELS; i++) {
        Barrel *b = &barrels[i];
        if (!b->state) continue;
        if (!il2_alive(il2_held(b->go))) { il2_drop(b->go); b->go = il2_hold(simple_thing(M_PROPBARREL)); }
        void *tr = go_transform(il2_held(b->go));
        float k = clamp01((float)((now - b->t0) / (b->t1 - b->t0))), size = 1.9f;
        V3 p = b->b;
        if (b->state == 1) { p = vup(vlerp(b->a, b->b, k), 40 * k * (1 - k)); if (k >= 1) { b->state = 2; b->t0 = now; b->t1 = now + (raged ? 7 : 10); sfx("slam", b->b, .8f, 10, 1.6f); } }
        else if (b->state == 2) {                            // it burns down. Shortly before the end it shakes
            float left = (float)(b->t1 - now);
            if (left < 2) size *= 1 + .08f * sinf(left * 30);
            if (rand() % 6 == 0) beast_bit(M_BSPARK, vup(b->b, 2.3f), vup(rball(), 2), .5f, .3f, .02f, 0);
            if (left < 0) { blow_up(b->b, 7); drop(&b->go); b->state = 0; continue; }
        } else {
            b->b = mouth();
            p = vup(vlerp(b->a, b->b, k), 16 * k * (1 - k));
            if (k >= 1) {
                blow_up(b->b, 0);
                sfx("pain", b->b, 1, 70, K->pitch);
                int amount = b->amount;
                drop(&b->go);
                b->state = 0;
                if (am_host && amount > 0) damage(CORE, amount > 1000000000 ? 2000000000 : amount * 2, my_actor);
                if (!on) return;
                continue;
            }
        }
        if (tr) { game_place(tr, p, b->state == 2 ? qturn(0, i * 50, 0) : qturn((float)fmod(now * 400, 360), i * 50, 0)); game_scale(tr, (V3){ size, size, size }); }
    }
}
static int barrel_near(V3 p, float reach)
{
    for (int i = 0; i < BARRELS; i++) {
        Barrel *b = &barrels[i];
        if (b->state != 2 && !(b->state == 1 && now_s() > b->t1 - .35)) continue;
        void *tr = go_transform(il2_held(b->go));
        if (tr && vdist(p, vup(game_pos(tr), 1)) < 1.5f + reach) return i;
    }
    return -1;
}

// ---- the four ghosts ----

static int real_one(void) { return (int)(((uint32_t)seq * 2654435761u) >> 13) & 3; }
static V3 ghost_at(int i) { float a = (i * 90 + (float)(now_s() - act_at) * 16) * PI / 180; V3 p = { aim.x + sinf(a) * 14, aim.y, aim.z + cosf(a) * 14 }; return p; }
static float beside(V3 p, V3 feet, float tall) { return p.y < feet.y - 1 || p.y > feet.y + tall ? 1e6f : hdist(p, feet); }       // how far from his axis

// ---- hitting them ----

static void say_hit(int what, int amount) { if (am_host) own_heard(what, amount, my_actor); else net_msg(1, 0, "beasthit", "ii", what, amount); }
/// My blade, boomerang or spear is here. 1 = it hit something.
static int own_hit(V3 p, float reach, int amount)
{
    float t = act >= 0 ? (float)(now_s() - act_at) : 0;
    if (!alive()) return 0;
    if (kind == B_RIPPER) return ripper_hit(p, reach, amount);
    if (kind == B_JACK) return jack_hit(p, reach, amount);
    if (kind == B_KRAKEN) {
        int i = barrel_near(p, reach);
        if (i >= 0) { tell("Barrel hit! %d", amount); say_hit(1000 + barrels[i].id, amount); return 1; }
        if (vdist(p, vup(shown, K->middle)) < K->wide + reach) word("Your blade bounces off. Hit its barrels back at it");
        return 0;
    }
    if (kind == B_DRAGON) {
        if (vdist(p, spot_at_(CORE)) < K->spot[CORE].reach + 1.5f + reach) {
            if (!OPEN) { word("It burns too hot! Make it dive into a pillar of ice"); return 0; }
            tell("Stone hit! %d", amount);
            burst(M_BSPARK, p, 5, 7, .9f);
            sfx("tink", p, 1, 8, rnd(.9f, 1.15f));
            say_hit(CORE, amount);
            return 1;
        }
        return 0;
    }
    if (kind == B_GOLEM) {
        int i = -1;                                          // the closest one
        for (int k = 0; k < 5; k++) if (vdist(p, spot_at_(k)) < K->spot[k].reach + .4f + reach && (i < 0 || vdist(p, spot_at_(k)) < vdist(p, spot_at_(i)))) i = k;
        if (i >= 0) {
            if (act != A_6) { word(act == A_5 ? "Not yet! Watch the whole order first" : "Wait until its runes light up"); return 0; }
            if (now_s() < next_rune) return 0;
            next_rune = now_s() + .6;
            say_hit(i, amount);
            return 1;
        }
        return 0;
    }
    if (act == A_1 && t > .95f && t < 1.75f && !parried && amount >= 120) {          // the duel: swing when he strikes
        V3 me;
        if (my_head(&me, 0) && hdist(me, aim) < 9) { parried = act_at; sfx("tink", p, 1, 30, .6f); burst(M_BSPARK, p, 12, 12, 1.2f); buzz(0, 1, .3f); buzz(1, 1, .3f); say_hit(100, amount); return 1; }
    }
    if (act == A_5 && t > 1) {
        for (int i = 0; i < 4; i++) if (beside(p, ghost_at(i), 17) < 4.6f + reach) { say_hit(200 + i, amount); return 1; }
        return 0;
    }
    if (beside(p, shown, 17) > 4.6f + reach) return 0;
    if (!OPEN) { word("Your blade goes right through him! Swing just when he strikes"); return 0; }
    tell("Cut! %d", amount);
    burst(M_BSPARK, p, 5, 7, .9f);
    sfx("tink", p, 1, 8, rnd(.9f, 1.15f));
    say_hit(CORE, amount);
    return 1;
}

/// Host: what someone hit.
static void own_heard(int what, int amount, int by)
{
    char s[140];
    if (kind == B_RIPPER) { if (on && amount > 0) ripper_heard(what, amount, by); return; }
    if (kind == B_JACK) { if (on && amount > 0) jack_heard(what, amount, by); return; }
    if (!on || amount < 1) return;
    if (kind == B_KRAKEN) { if (what >= 1000) barrel_back(what - 1000, amount); return; }
    if (kind == B_DRAGON) { if (OPEN && what == CORE) damage(CORE, amount, by); return; }
    if (kind == B_SAMURAI) {
        if (what == CORE && OPEN) damage(CORE, amount, by);
        if (what == 100 && act == A_1) { snprintf(s, sizeof s, "%s broke his guard! Cut him now", person_name(by)); frost_announce(s); begin(A_HURT, pos); }
        if (what >= 200 && what < 204 && act == A_5) {
            if (what - 200 == real_one()) { snprintf(s, sizeof s, "%s found the real one! Cut him now", person_name(by)); frost_announce(s); pos = ghost_at(real_one()); begin(A_HURT, pos); }
            else { frost_announce("That was only a shadow! Look for the one that has a shadow"); begin(A_ROAR, pos); }
        }
        return;
    }
    if (act != A_6 || what < 0 || what > 4) return;
    int n = health[3];
    if (n > 0 && what == order_of(n - 1)) return;            // the same rune again: my other blade
    if (what != order_of(n)) { frost_announce("The wrong rune! It starts over"); health[3] = 0; since_show = 1; begin(A_ROAR, pos); return; }
    health[3] = n + 1;
    seq += 0;
    snprintf(s, sizeof s, "Right! %d of %d", health[3], order_n());
    frost_announce(s);
    if (health[3] < order_n()) { send_state(1); return; }
    health[3] = 0;
    if (health[CORE] <= 1) { damage(CORE, 100, by); return; }
    health[CORE]--;
    health[0] = 1 + rand() % 30000;
    if (health[CORE] == 1) { raged = 1; frost_announce(K->furious); } else frost_announce("A layer of stone falls off! Two more times");
    since_show = 0;
    begin(A_HURT, pos);
}

static int own_aim(V3 from_, V3 dir, float far, V3 *out)
{
    V3 list[10];
    int n = 0, found = 0;
    float least = .8f;
    if (kind == B_KRAKEN) for (int i = 0; i < BARRELS; i++) if (barrels[i].state == 2) list[n++] = vup(barrels[i].b, 1);
    if (kind == B_DRAGON && OPEN) list[n++] = spot_at_(CORE);
    if (kind == B_GOLEM && act == A_6) for (int i = 0; i < 5; i++) list[n++] = spot_at_(i);
    if (kind == B_RIPPER) for (int i = 0; i < 4; i++) if (health[i] <= 0) list[n++] = spot_at_(i);
    if (kind == B_JACK) {
        if (jk_phase() == 1) { if (act == A_14) list[n++] = spot_at_(4); else for (int i = 0; i < 2; i++) if (health[i] > 0) list[n++] = spot_at_(i); }
        if (jk_phase() == 2) { for (int i = 0; i < 3; i++) if (health[i] > 0) list[n++] = jk_can(i); if (!n) { void *tr = P('s'); if (tr) list[n++] = tr_point(tr, (V3){ 0, 0, .7f }); } }
    }
    if (kind == B_SAMURAI && OPEN) list[n++] = vup(shown, 8);
    if (kind == B_SAMURAI && act == A_5) for (int i = 0; i < 4; i++) list[n++] = vup(ghost_at(i), 8);
    for (int i = 0; i < n; i++) {
        V3 way = vsub(list[i], from_);
        if (vlen(way) > far || vdot(vunit(way), dir) < least) continue;
        least = vdot(vunit(way), dir);
        *out = list[i];
        found = 1;
    }
    return found;
}

// ---- the host moves them ----

static int own_lead(float dt, V3 T, int has, float d, float speed, V3 O, V3 *to)
{
    double now = now_s();
    float t = (float)(now - act_at), r = rnd(0, 1);
    int a = act, pick = -1, ready = a < 0 && has && now > next_attack;
    V3 floor_ = T;
    floor_.y = floor_at(T, T.y - 1.5f);
    *to = floor_;
    if (kind == B_RIPPER) return ripper_lead(dt, T, has, d, speed, to);
    if (kind == B_JACK) return jack_lead(dt, T, has, d, speed, to);
    if (kind == B_KRAKEN) {
        if (a == A_ARRIVE) pos = vup(home, -22 * (1 - smooth((t - .8f) / 2.4f)));
        else if (a == A_5) {                                 // down, and up again right under you
            if (t < 1.1f) pos.y = from.y - 24 * smooth(t / 1.1f);
            else pos = vup(aim, -24 * (1 - smooth((t - 2.4f) / .7f)));
        } else {
            pos.y = gy;
            if (has && d > 3) yaw = yaw_of(vsub(T, pos));
            if (!ready) return -1;
            since_show++;
            if (d > 50) pick = A_5;
            else if (last_act != A_2 && (since_show > 2 || r < .45f)) { since_show = 0; pick = A_2; }
            else if (d < 20 && last_act != A_4 && r < .7f) pick = A_4;
            else pick = r < .6f ? A_1 : r < .85f ? A_3 : A_5;
        }
        return pick;
    }
    if (kind == B_DRAGON) {
        for (int i = 0; i < 4; i++) if (health[i] <= 0) { if (!pillar_back[i]) pillar_back[i] = now + 35; else if (now > pillar_back[i]) { pillar_back[i] = 0; health[i] = 1; send_state(1); } }       // the ice grows back
        if (a == A_ARRIVE) pos = vup(O, 150 * (1 - smooth(t / 4)));
        else if (a == A_HURT) { pos = vlerp(from, (V3){ from.x, gy + 2, from.z }, smooth(t * 2)); }
        else if (a == A_1) {
            pos = t < .6f ? pos : t < 1.8f ? vlerp(from, aim, smooth((t - .6f) / 1.2f)) : vlerp(aim, O, smooth((t - 1.8f) / 1.6f));
            if (t > .6f && t < 1.8f) yaw = yaw_of(vsub(aim, from));
            if (t >= 1.75f && crash >= 0) {
                health[crash] = 0;
                crash = -1;
                pos = vadd(aim, vmul(vunit((V3){ from.x - aim.x, 0, from.z - aim.z }), 6));
                frost_announce("It crashed into the ice! Its fire is out. Cut the stone on its back");
                last_act = A_1;
                *to = pos;
                return A_HURT;
            }
        } else if (a == A_3) { V3 end = vadd(aim, vmul(vunit((V3){ aim.x - from.x, 0, aim.z - from.z }), 38)); pos = vlerp(from, vup(end, 16), smooth((t - .5f) / 3)); pos.y = aim.y + 16 + (from.y - aim.y - 16) * (1 - smooth(t)); yaw = yaw_of(vsub(end, from)); }
        else if (a == A_4) { V3 back = { from.x - aim.x, 0, from.z - aim.z }; back = vlen(back) > 1 ? vunit(back) : (V3){ 0, 0, 1 }; pos = vlerp(from, vup(vadd(aim, vmul(back, 25)), 9), smooth(t / .8f)); yaw = yaw_of(vmul(back, -1)); }
        else if (a == A_6) { V3 top = { prey.at.x, prey.at.y + prey.half.y + 5, prey.at.z }; pos = t < 1.5f ? vlerp(from, top, smooth(t / 1.5f)) : t < 4.8f ? top : vlerp(top, O, smooth((t - 4.8f) / 1.2f)); yaw = yaw_of(t < 1.5f ? vsub(top, from) : vsub(aim, pos)); }
        else {
            pos = vlerp(pos, O, 1 - expf(-1.5f * dt));
            yaw = yaw_of((V3){ -sinf(orbit), 0, cosf(orbit) });
            if (!ready) return -1;
            pick = last_act != A_1 && r < .5f ? A_1 : last_act != A_6 && r < .58f && ruins_tallest(home, 75, &prey) ? A_6 : r < .72f ? A_2 : r < .87f ? A_3 : A_4;
            if (pick == A_1) {
                *to = T;
                crash = -1;
                for (int i = 0; i < 4; i++) {                // someone stands behind the ice, seen from where it comes from
                    V3 p = pillar_at(i), me = { T.x - p.x, 0, T.z - p.z }, it_ = { pos.x - p.x, 0, pos.z - p.z };
                    if (health[i] > 0 && vlen(me) < 10 && vdot(me, vunit(it_)) < 1.5f) { crash = i; *to = vup(p, 3); }
                }
            }
        }
        return pick;
    }
    if (kind == B_GOLEM) {
        if (a == A_ARRIVE) { pos = vup(home, -22 * (1 - smooth((t - .4f) / 2.6f))); if (has) yaw = yaw_of(vsub(T, pos)); return -1; }
        if (a == A_2) { V3 end = vadd(aim, vmul(vunit((V3){ aim.x - from.x, 0, aim.z - from.z }), 14)); V3 p = vlerp(from, end, smooth((t - .9f) / 2.1f)); pos = (V3){ p.x, gy, p.z }; yaw = yaw_of(vsub(end, from)); return -1; }
        pos.y = gy;
        if (a < 0 || a == A_5) { if (has && d > 3) yaw = yaw_of(vsub(T, pos)); }
        if (last_act == A_5 && a < 0) { last_act = -1; health[3] = 0; frost_announce("Now you! Cut the runes in the same order"); return A_6; }
        if (last_act == A_6 && a < 0) { last_act = -1; health[3] = 0; since_show = 1; frost_announce("Too slow! It shows them again soon"); return -1; }
        if (!ready) { if (a < 0 && has && d > 20) walk_to(T, 7 * speed, dt); return -1; }
        if (since_show >= 2) { since_show = 0; health[0] = 1 + rand() % 30000; health[3] = 0; frost_announce("Watch its runes!"); return A_5; }
        since_show++;
        return d > 24 || (last_act != A_2 && r < .35f) ? A_2 : d < 14 && last_act != A_4 && r < .6f ? A_4 : last_act != A_1 && r < .8f ? A_1 : A_3;
    }
    // the samurai
    if (a == A_ARRIVE) { pos = home; if (has) yaw = yaw_of(vsub(T, pos)); return -1; }
    if (a == A_1) { V3 way = { from.x - aim.x, 0, from.z - aim.z }; way = vlen(way) > .5f ? vunit(way) : (V3){ 0, 0, 1 }; if (vdist(from, aim) > 6) pos = vlerp(from, vadd(aim, vmul(way, 6)), smooth((t - 1) / .35f)); yaw = yaw_of(vmul(way, -1)); return -1; }
    if (a == A_3) { if (t > .9f && !(cues & 1 << 9)) { cues |= 1 << 9; V3 way = vunit((V3){ aim.x - from.x, 0, aim.z - from.z }); pos = vadd(aim, vmul(way, 8)); pos.y = floor_at(pos, aim.y); yaw = yaw_of(vmul(way, -1)); send_state(1); } return -1; }
    if (a == A_5) { pos = ghost_at(real_one()); yaw = yaw_of(vsub(aim, pos)); return -1; }
    pos.y = gy;
    if (a != A_HURT && has && d > 3) yaw = yaw_of(vsub(T, pos));
    if (!ready) { if (a < 0 && has && d > 24) walk_to(T, 13 * speed, dt); return -1; }
    if (raged && last_act != A_5 && r < .35f) return A_5;
    return last_act != A_1 && r < .62f ? A_1 : r < .75f ? A_2 : r < .88f && last_act != A_3 ? A_3 : A_4;
}

// ---- what everyone sees ----

static void line_of(int model, V3 a, V3 way, int n, float first, float step, double when, float each, float r, float lasts, float size, int mark)
{
    for (int k = 0; k < n; k++) { V3 p = vadd(a, vmul(way, first + k * step)); p.y = floor_at(p, a.y); hazard(H_ZONE, model, p, p, now_s(), when + k * each, when + k * each + lasts, r, 7, (V3){ size, size, size }, mark, 0); }
}
static void show_glow(int i, float seconds) { glow_ends = now_s() + seconds; sfx("tink", spot_at_(i), 1, 60, .5f + .17f * i); flashed = i; }

static void own_acting(V3 head, int have, float dt)
{
    double now = now_s();
    float t = (float)(now - act_at);
    V3 none = { 1, 1, 1 }, body = vup(shown, K->middle);
    int n;
    (void)dt;
    if (kind == B_RIPPER) { ripper_acting(head, have); return; }
    if (kind == B_JACK) { jack_acting(head, have, dt); return; }
    if (kind == B_KRAKEN) {
        if (act == A_ARRIVE) {
            if (cue(0, 0)) { sfx("rumble", home, 1, 120, .8f); hazard(H_ZONE, 0, home, home, now, act_at + 1, act_at + 2, 13, 14, none, M_BMARK, 0); }
            if (cue(1, 1)) { if (am_host) ruins_smash(vup(home, 2), 14, 6); sfx("roar", home, 1, 250, K->pitch); sfx("blast", home, 1, 80, .5f); for (int i = 0; i < 12; i++) dust(vadd(home, vmul(ahead(i * 30), 11)), 9); burst(M_BROCK, home, 12, 18, .8f); }
        } else if (act == A_ROAR) { for (int i = 0; i < 3; i++) if (cue(i, .7f + i * .5f)) { ring(shown); sfx("slam", shown, 1, 50, .7f); } }
        else if (act == A_1) {                               // two or three arms come down in long lines
            n = raged ? 3 : 2;
            for (int i = 0; i < n; i++) if (cue(i, .1f + i * .35f)) line_of(0, (V3){ shown.x, aim.y, shown.z }, qrot(qturn(0, i == 0 ? 0 : i == 1 ? 28 : -28, 0), vunit((V3){ aim.x - shown.x, 0, aim.z - shown.z })), 6, 12, 6.2f, act_at + 1.3 + i * .35, 0, 4.2f, .25f, 1, M_BMARK);
            for (int i = 0; i < n; i++) if (cue(4 + i, 1.3f + i * .35f)) { sfx("slam", vlerp(shown, aim, .6f), 1, 70, .8f); if (am_host) ruins_smash(vup(aim, 2), 6, 2); for (int k = 0; k < 4; k++) dust(vlerp(shown, aim, .3f + k * .25f), 6); }
        } else if (act == A_2) {                             // powder barrels: they lie around you and burn down
            n = raged ? 4 : 3;
            for (int i = 0; i < n; i++) if (cue(i, .7f + i * .5f)) {
                V3 p = i == 0 ? vlerp(aim, shown, .15f) : around(vlerp(aim, shown, .2f), 5, 13);
                p.y = floor_at(p, aim.y);
                Barrel *b = &barrels[(seq * 4 + i) & 7];
                drop(&b->go);
                *b = (Barrel){ seq * 4 + i, 1, 0, mouth(), p, now, now + 1.3, 0 };
                sfx("throw", mouth(), 1, 40, .5f);
            }
        } else if (act == A_3) { n = raged ? 9 : 6; if (cue(0, .3f)) for (int i = 0; i < n; i++) zone(M_TENTACLE, i == 0 ? aim : around(aim, 3, 14), act_at + 1.2 + i * .16, .8f, 3.4f, 9, (V3){ 3.4f, 3.4f, 3.4f }, M_BMARK); }
        else if (act == A_4) {
            if (cue(0, .2f)) hazard(H_ZONE, 0, shown, shown, now, act_at + 1.1, act_at + 1.7, 19, 6, none, M_BMARK, 0);
            if (cue(1, 1.1f)) { sfx("throw", body, 1, 60, .4f); ring(shown); for (int i = 0; i < 10; i++) dust(vadd(shown, vmul(ahead(i * 36), 16)), 6); }
        } else if (act == A_5) {
            if (cue(0, 0)) { sfx("rumble", shown, 1, 80, 1); for (int i = 0; i < 8; i++) dust(vadd(shown, vmul(ahead(i * 45), 10)), 8); }
            if (cue(1, 1.1f)) { hazard(H_ZONE, 0, aim, aim, now, act_at + 2.4, act_at + 3.1, 12, 16, none, M_BMARK, 0); sfx("rumble", aim, 1, 80, .8f); }
            if (cue(2, 2.4f)) { sfx("blast", aim, 1, 80, .5f); sfx("roar", aim, 1, 120, K->pitch); burst(M_BROCK, aim, 10, 18, .9f); for (int i = 0; i < 10; i++) dust(vadd(aim, vmul(ahead(i * 36), 9)), 9); if (am_host) ruins_smash(vup(aim, 2), 12, 5); }
        }
        return;
    }
    if (kind == B_DRAGON) {
        int into = 0;                                        // it dives at a pillar: whoever stands behind it is safe
        for (int i = 0; i < 4; i++) into |= hdist(aim, pillar_at(i)) < 1;
        if (act == A_ARRIVE && cue(0, 0)) sfx("roar", shown, 1, 250, K->pitch);
        if (act == A_HURT && cue(0, 0)) { sfx("break", shown, 1, 60, .6f); sfx("slam", shown, 1, 80, .6f); burst(M_ICESHARD, vup(shown, 5), 14, 18, 3); for (int i = 0; i < 8; i++) dust(vadd(shown, vmul(ahead(i * 45), 8)), 9); for (int i = 0; i < 4; i++) beast_bit(M_BFLUFF, vup(shown, 8), vup(rball(), 5), 2, 3, 5, 0); }
        if (act == A_1) { if (cue(1, 1.7f) && am_host && !into) ruins_smash(shown, 7, 3); if (cue(0, .4f)) sfx("launch", shown, 1, 80, .7f); if (have && !into && t > 1 && t < 2.3f && vdist(head, shown) < 9) hurt_me(0, shown); }
        else if (act == A_2) {                               // a wall of fire all around you, with one way out
            if (cue(0, .4f)) { sfx("charge", shown, 1, 120, 1); int out = (int)(rr() * 14); for (int i = 0; i < 14; i++) { if (i == out || i == (out + 1) % 14) continue; float w = i * 2 * PI / 14; zone(M_FIREBLAST, vadd(aim, (V3){ sinf(w) * 11, 0, cosf(w) * 11 }), act_at + 1.3, 3.2f, 3, 9, (V3){ 3, 3.6f, 3 }, M_BMARK); } }
            if (cue(1, 1.6f)) shot(M_FIREBALL, vup(shown, 8), aim, 1.3f, 6, 4, 6, M_BMARK, 0);
        } else if (act == A_3) {                             // it flies over you and leaves a burning line
            V3 way = vunit((V3){ aim.x - from.x, 0, aim.z - from.z });
            if (cue(0, .2f)) { sfx("roar", shown, 1, 150, K->pitch); line_of(M_FIREBLAST, vsub(aim, vmul(way, 28)), way, 10, 0, 6.4f, act_at + 1.3, .16f, 3.6f, 1.8f, 3.6f, M_BMARK); }
        } else if (act == A_4 && t > .8f && t < 2.2f) {
            V3 f = ahead(facing), to = vsub(head, shown);
            to.y = 0;
            if (have && t > 1.1f && vlen(to) < 30 && vdot(vunit(to), f) > .86f && head.y < shown.y + 12) hurt_me(0, shown);        // it breathes fire
            if (now > next_dust) { next_dust = now + .05; beast_bit(M_BURST, vadd(vadd(vup(shown, 11), vmul(f, 9)), rball()), vmul(vup(f, -.45f), 40), 1, 1.5f, 5, 0); }
        } else if (act == A_6) {
            if (cue(0, 1.5f)) { sfx("slam", shown, 1, 60, .8f); for (int i = 0; i < 8; i++) dust(vadd(shown, vmul(ahead(i * 45), 7)), 6); }
            if (cue(1, 1.7f)) sfx("roar", shown, 1, 150, K->pitch);
            for (int i = 0; i < 3; i++) if (cue(2 + i, 2.1f + i * .8f)) for (int k = 0; k < (raged ? 7 : 5); k++) shot(M_FIREBALL, vup(shown, 8), k == 0 ? aim : around(aim, 4, 10 + i * 6), 1.2f, 3.6f, 6, 4, M_BMARK, 0);
            if (cue(6, 4.8f)) { sfx("launch", shown, 1, 80, .7f); if (am_host) ruins_fell(prey.at); }
        }
        return;
    }
    if (kind == B_GOLEM) {
        if (act == A_ARRIVE) { if (cue(0, 0)) { sfx("rumble", home, 1, 120, .6f); hazard(H_ZONE, 0, home, home, now, act_at + .8, act_at + 2, 10, 14, none, M_BMARK, 0); } if (cue(1, 1.4f)) { sfx("roar", home, 1, 200, K->pitch); burst(M_BROCK, home, 14, 16, 1); if (am_host) ruins_smash(vup(home, 2), 12, 6); for (int i = 0; i < 10; i++) dust(vadd(home, vmul(ahead(i * 36), 9)), 9); } }
        else if (act == A_HURT) { if (cue(0, 0)) { sfx("break", body, 1, 80, .45f); burst(M_BROCK, body, 22, 16, 1.4f); burst(M_LUMP, body, 6, 12, 1.2f); } }
        else if (act == A_ROAR) { if (cue(0, 1)) { ring(shown); sfx("slam", shown, 1, 60, .6f); } }
        else if (act == A_1) {                               // the ground cracks away from it in six lines
            if (cue(0, .2f)) for (int i = 0; i < 6; i++) line_of(M_STONE, (V3){ shown.x, gy, shown.z }, ahead(facing + i * 60), 5, 10, 6, act_at + 1.2, .16f, 3, .9f, 2.8f, M_BMARK);
            if (cue(1, 1.1f)) { sfx("slam", shown, 1, 60, .6f); dust(shown, 12); if (am_host) ruins_smash(vup(shown, 2), 10, 4); }
        } else if (act == A_2) {                             // it curls up and rolls over you
            if (cue(0, 0)) line_of(0, (V3){ shown.x, aim.y, shown.z }, vunit((V3){ aim.x - shown.x, 0, aim.z - shown.z }), (int)clampf(hdist(aim, shown) / 7 + 3, 3, 10), 5, 7, act_at + .9, 0, 5.5f, .01f, 1, M_BMARK);
            if (t > 1 && t < 3) { if (have && hdist(head, shown) < 7 && head.y < shown.y + 13) hurt_me(0, shown); if (now > next_dust) { next_dust = now + .12; dust(shown, 9); sfx("rumble", shown, .7f, 40, 1.4f); if (am_host) ruins_smash(vup(shown, 2), 8, 3); } }
        } else if (act == A_3) {                             // a wall of stone around you, and one falls into the middle
            if (cue(0, .3f)) { int out = (int)(rr() * 12); for (int i = 0; i < 12; i++) { if (i == out || i == (out + 1) % 12) continue; float w = i * 2 * PI / 12; zone(M_STONE, vadd(aim, (V3){ sinf(w) * 9, 0, cosf(w) * 9 }), act_at + 1.1, 3, 2.6f, 9, (V3){ 3.4f, 4.4f, 3.4f }, M_BMARK); } }
            if (cue(1, 1.2f)) shot(M_LUMP, vup(aim, 60), aim, 1.7f, 7, 0, 5, M_BMARK, 0);
        } else if (act == A_4) { for (int i = 0; i < (raged ? 3 : 2); i++) if (cue(i, .8f + i * .55f)) { ring(shown); sfx("slam", shown, 1, 60, .8f); dust(shown, 11); } }
        else if (act == A_5) { for (int k = 0; k < order_n(); k++) if (cue(k, .8f + k * .95f)) show_glow(order_of(k), .7f); }
        else if (act == A_6) for (int i = 0; i < 3; i++) if (cue(i, 4.5f + i * 4)) { ring(shown); sfx("slam", shown, 1, 60, .6f); }          // it does not just stand there
        static int right;
        if (act == A_6) { if (health[3] > right) show_glow(order_of(health[3] - 1), .5f); right = health[3]; } else right = 0;
        if (moved > 3 && act != A_2 && now > next_step) { next_step = now + .5; sfx("step", shown, 1, 35, .5f); dust(shown, 6); }
        return;
    }
    if (act == A_ARRIVE) { if (cue(0, 0)) sfx("charge", home, 1, 120, .5f); if (t < 2.6f && now > next_dust) { next_dust = now + .05; beast_bit(M_BFLUFF, vadd(vup(home, rnd(0, 16)), vmul(rball(), 5)), vmul(rball(), 2), 1, 2, 2, 0); } if (cue(1, 2.4f)) sfx("roar", body, 1, 150, K->pitch); }
    else if (act == A_ROAR) { if (cue(0, .8f)) { sfx("slam", shown, 1, 50, 1.2f); ring(shown); } }
    else if (act == A_HURT) { if (cue(0, 0)) { burst(M_ICESHARD, body, 10, 14, 1.6f); parried = 0; } }
    else if (act == A_1) {                                   // the duel
        if (cue(0, 0)) { parried = 0; sfx("charge", body, 1, 80, 1.4f); }
        if (cue(1, .95f)) { sfx("tink", vup(shown, 14), 1, 80, 1.9f); beast_bit(M_BURST, vup(shown, 14), (V3){ 0, 0, 0 }, .35f, 1, 14, 0); if (have && hdist(head, aim) < 9) { tell("NOW!"); buzz(0, 1, .15f); buzz(1, 1, .15f); } }
        if (cue(2, 1.75f)) { sfx("throw", shown, 1, 40, .5f); if (have && !parried && (hdist(head, shown) < 9 || hdist(head, aim) < 5) && head.y < shown.y + 16) hurt_me(0, shown); if (am_host) ruins_smash(vup(aim, 2), 7, 3); }
    } else if (act == A_2) { if (cue(0, .8f)) { sfx("throw", body, 1, 40, .7f); for (int j = -1 - raged; j <= 1 + raged; j++) line_of(M_SLASH, (V3){ shown.x, aim.y, shown.z }, qrot(qturn(0, j * 22, 0), vunit((V3){ aim.x - shown.x, 0, aim.z - shown.z })), 9, 8, 5.5f, act_at + 1.1, .07f, 3.3f, .25f, 3.2f, M_ZMARK); } }
    else if (act == A_3) {                                   // he is gone, and stands behind you
        if (cue(0, .7f)) { sfx("launch", body, 1, 40, 1.8f); for (int i = 0; i < 12; i++) beast_bit(M_BFLUFF, vadd(vup(shown, i * 1.4f), rball()), vmul(rball(), 4), .8f, 2, 2, 0); }
        if (cue(1, 1.05f)) { sfx("tink", body, 1, 40, 1.6f); hazard(H_ZONE, M_SLASH, aim, aim, now, act_at + 1.9, act_at + 2.15, 8.5f, 9, (V3){ 7, 4, 7 }, M_ZMARK, 0); }
        if (cue(2, 1.9f)) sfx("throw", aim, 1, 40, .6f);
    } else if (act == A_4) { n = raged ? 14 : 9; for (int i = 0; i < n; i++) if (cue(i, .6f + i * .14f)) { V3 p = { aim.x + sinf(i * 1.9f) * i * 1.1f, aim.y, aim.z + cosf(i * 1.9f) * i * 1.1f }; shot(M_ICESHARD, vup(p, 38), p, 1.1f, 3.4f, 0, 8, M_ZMARK, 0); } }
    else if (act == A_5) {
        if (cue(0, 0)) { sfx("charge", vup(aim, 5), 1, 80, .7f); tell("Four of him! Only the real one has a shadow. Cut that one"); }
        if (cue(1, 6)) for (int i = 0; i < 4; i++) hazard(H_ZONE, M_SLASH, ghost_at(i), ghost_at(i), now, act_at + 7, act_at + 7.3, 11, 9, (V3){ 8, 4, 8 }, M_ZMARK, 0);
        if (cue(2, 7)) sfx("throw", aim, 1, 60, .5f);
    }
}

/// Pillars, barrels, ghosts and glowing runes: every frame.
static void own_tick(void)
{
    double now = now_s();
    if (kind == B_RIPPER) { ripper_tick(); return; }
    if (kind == B_JACK) { jack_tick(); return; }
    if (kind == B_KRAKEN) { barrels_tick(); return; }
    if (kind == B_DRAGON) for (int i = 0; i < 4; i++) {
        void *go = il2_held(pillar_go[i]);
        if (health[i] <= 0) { if (il2_alive(go)) { burst(M_ICESHARD, vup(pillar_at(i), 6), 12, 14, 2.6f); drop(&pillar_go[i]); } continue; }
        if (il2_alive(go) || now - born < 1) continue;
        il2_drop(pillar_go[i]);
        go = simple_thing(M_SPIKE);
        pillar_go[i] = il2_hold(go);
        if (!go) continue;
        game_place(go_transform(go), pillar_at(i), qturn(0, i * 70, 0));
        game_scale(go_transform(go), (V3){ 3.6f, 3.8f, 3.6f });
        boss_bar(go_transform(go), (V3){ 0, 0, 0 }, (V3){ 0, 3.6f, 0 }, .8f, hook_layer());
        sfx("spikes", pillar_at(i), 1, 40, .7f);
    }
    if (kind == B_GOLEM) {
        if (now < glow_ends && !il2_alive(il2_held(glow))) { il2_drop(glow); glow = il2_hold(simple_thing(M_LIGHTBALL)); }
        void *tr = go_transform(il2_held(glow));
        if (now >= glow_ends) drop(&glow); else if (tr) { float s = 9 + 2 * sinf((float)fmod(now, 100) * 20); game_place(tr, spot_at_((int)flashed), qturn(0, 0, 0)); game_scale(tr, (V3){ s, s, s }); }
    }
    if (kind == B_SAMURAI) {
        int four = act == A_5 && now - act_at < 7.6, real = real_one(), k = 0;
        for (int i = 0; i < 4; i++) {
            if (i == real) continue;
            if (!four) { drop(&twin[k++]); continue; }
            if (!il2_alive(il2_held(twin[k]))) { il2_drop(twin[k]); twin[k] = il2_hold(simple_thing(M_SAMURAI)); }
            void *tr = go_transform(il2_held(twin[k++]));
            V3 p = ghost_at(i);
            if (tr) { game_place(tr, vup(p, .3f * sinf((float)fmod(now, 100) * 3 + i)), qturn(0, yaw_of(vsub(aim, p)), 0)); game_scale(tr, (V3){ K->scale, K->scale, K->scale }); }
        }
        if (four && !il2_alive(il2_held(shade))) { il2_drop(shade); shade = il2_hold(simple_thing(M_BMARK)); }
        if (!four) drop(&shade);
        else { void *tr = go_transform(il2_held(shade)); if (tr) { game_place(tr, vup(ghost_at(real), .15f), qturn(0, 0, 0)); game_scale(tr, (V3){ 5, 1, 5 }); } }
    }
}

/// Golem and samurai: arms, legs and how they stand.
static void own_limbs(float t, float w, float *sl, float *sr, float *el, float *er, float *zl, float *zr, float *hl, float *hr, float *kl, float *kr, float *pitch, float *roll, float *lift, float *head, float dt)
{
    (void)dt;
    if (kind == B_RIPPER) { ripper_limbs(t, w, sl, sr, el, er, zl, zr, hl, hr, kl, kr, pitch, roll, lift, head); return; }
    if (kind == B_JACK) { jack_limbs(t, w, sl, sr, el, er, zl, zr, hl, hr, kl, kr, pitch, roll, lift, head); return; }
    if (kind == B_GOLEM) {
        if (act == A_1 || act == A_4) { float up = smooth(t / .8f) * (t < 1.1f), down = clamp01((t - 1.1f) / .12f) * (t < 1.9f); *sl = *sr = -165 * up + 20 * down; *el = *er = -20 * up; *pitch = -14 * up + 16 * down; }
        else if (act == A_2) { float k = smooth((t - .3f) / .5f) * (1 - smooth((t - 3.1f) / .4f)); *sl = *sr = -95 * k; *el = *er = -110 * k; *hl = *hr = -110 * k; *kl = *kr = 125 * k; *pitch = t > .9f && t < 3.1f ? fmodf((t - .9f) * 520, 360) : 0; *lift = .35f * k * (t > .9f); *head = 40 * k; }
        else if (act == A_3) { float k = smooth(t / .5f) * (t < 2.4f); *sl = *sr = -120 * k; *zl = 25 * k; *zr = -25 * k; *el = *er = -20 * k; }
        else if (act == A_5) { *sl = *sr = -30; *zl = -42; *zr = 42; *el = *er = -14; *head = -8; }          // so all its runes can be seen
        else if (act == A_6) { *sl = *sr = 14; *zl = -26; *zr = 26; *el = *er = -10; *hl = *hr = -72; *kl = *kr = 98; *lift = -.42f; *pitch = 16; *head = 12 + 3 * sinf(w * .4f); }          // on its knees: the runes are lower
        else if (act == A_HURT) { *pitch = 10 * sinf(t * 11) * (1 - t / 3); *roll = 12 * sinf(t * 8) * (1 - t / 3); *sl = *sr = -50; *el = *er = -90; }
        else if (act == A_ROAR) { *sl = *sr = -150; *zl = 20; *zr = -20; *pitch = -12; *head = -25; }
        return;
    }
    if (act == A_1) { float up = smooth(t / .6f) * (t < 1.62f), cut = clamp01((t - 1.62f) / .12f); *sr = -165 * up + 25 * cut; *er = -30 * up; *sl = -110 * up + 10 * cut; *el = -50 * up; *zr = 14 * up; *pitch = t > 1 && t < 1.6f ? 20 : 14 * cut; *hl = -30 * up; *hr = 20 * up; }
    else if (act == A_2) { float up = smooth(t / .6f) * (t < .95f), cut = clamp01((t - .95f) / .15f); *zr = 95 * up - 40 * cut; *sr = -80 * up - 40 * cut; *er = -20; *roll = 8 * up - 8 * cut * (t < 1.6f); }
    else if (act == A_3) { float up = smooth((t - 1) / .4f) * (t < 1.85f) * (t > 1), cut = clamp01((t - 1.85f) / .12f); *sr = -170 * up + 20 * cut; *er = -25 * up; *pitch = 16 * cut; }
    else if (act == A_4 || act == A_5 || act == A_ARRIVE) { *sr = -168; *er = -6; *sl = -25; *el = -60; *head = -10; }
    else if (act == A_HURT) { float k = smooth(t / .3f) * (1 - smooth((t - 5.4f) / .5f)); *hl = -80 * k; *kl = 95 * k; *hr = 5 * k; *kr = 90 * k; *lift = -.4f * k; *pitch = 18 * k; *sr = -20 * k; *zr = 30 * k; *head = 24 * k; }
    else if (act == A_ROAR) { *zl = -60; *zr = 60; *sl = *sr = -30; *head = -25; *pitch = -10; }
    *lift += .02f * sinf(w * .5f);                           // he floats a little
}
