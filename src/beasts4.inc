// The Giant Lumberjack: only in the better Titan Forest, where he sleeps in the giant house.
// 1. The axe. He wakes up, takes it from the wall, walks out and fells a tree. Then he sees you. He throws his axe, and it comes back; he cuts
//    trees and throws them like spears. He is beaten the way he beats trees: cut the glowing notch in BOTH his boots, he sways; then put both
//    hooks into him and pull him over. On the ground his nape is open. Every fall costs him a sixth of his health.
// 2. The chainsaw, from half of his health on. Three cans of fuel hang on him. Cut them open and he is soaked; then hit his running saw: it
//    throws sparks, and he burns. Mostly that is the end of him.
// 3. Sometimes it is not: then he sets the forest on fire and takes the axe AND the saw. He burns too hot to be cut. Trees he has notched
//    glow: put both hooks into one and pull, and it falls on him. Three of them bury him.
// health[CORE] is the bar. health[3] = the phase + 16 * the tree he is busy with. Phase 1: health[0], [1] = what is left of the notches (right, left).
// Phase 2: health[0..2] = the cans (left hip, right hip, back). Phase 3: health[0] = how many trees have hit him.
// The trees that are cut have the same numbers on every machine. The host says which one falls and to which side ("beastfall"), and now and then
// which ones are gone and which are notched ("beastjack"), for those who come later.
#define J_THROW A_1
#define J_SPEAR A_2
#define J_SPIN A_3
#define J_SPLIT A_4
#define J_LOGS A_5
#define J_CHOP A_6
#define J_RAGE A_7
#define J_RUSH A_8
#define J_KICK A_9
#define J_FRENZY A_10
#define J_SPRAY A_11
#define J_DROP A_12
#define J_WOBBLE A_13
#define J_FELLED A_14
#define J_BURN A_15
#define J_INFERNO A_16
#define J_CROSS A_17
#define J_WAVES A_18
#define J_RAIN A_19
#define J_CRUSHED A_20
#define JSIZE (K->scale)
#define JFELL 2.9f                                           // so long a tree takes to fall
#define JCUT .42f                                            // the piece of a tree that he throws
#define JWAKE 15.5f
static int jk_step, jk_goal, jk_tree, jk_lean[3] = { -1, -1, -1 }, jk_puller, jk_soaked, jk_pull_slot = -1, jk_third, jk_checked;
static float jk_hold, jk_dir;
static double jk_goal_until, jk_next_list, jk_strain, jk_next_lean, jk_still, jk_loop, jk_fire_loop, jk_next_flame, jk_next_drip, jk_voice, jk_told;
static uint32_t jk_prop, jk_axe, jk_band[3];
static V3 jk_from, jk_to, jk_was;
static int jk_planned = -1;
typedef struct { int tree, on, landed, pulled; float dir, h, r; double t0; uint32_t go; V3 foot; } Fell;
static Fell fells[10];
typedef struct { int on; V3 at, way; double t0, t1; float size; uint32_t go; int burns; } Roll;
static Roll rolls[14];
typedef struct { uint32_t go; double until; } Stuck;
static Stuck stuck_[6];
int test_jack;                                               // for the tests: 1 = always the third phase, -1 = never

static int jk_phase(void) { int p = health[3] & 15; return p < 1 ? 1 : p > 3 ? 3 : p; }
static void jk_set(int phase, int tree) { health[3] = phase + 16 * (tree < 0 ? 4000 : tree); }
static int jk_now_tree(void) { int t = health[3] >> 4; return forest_tree_is(t) ? t : -1; }
static int jk_part(void) { return most(CORE) / 6; }
static int jk_notch(void) { return (int)(900 * strength + .5f); }
static int jk_need(void) { return hard_of(2 + beasts_now()) ? 4 : 3; }
static const char can_groups[] = "ABC";
static V3 jk_can(int i) { void *tr = P(can_groups[i]); return tr ? tr_point(tr, (V3){ 0, 0, 0 }) : vup(shown, 12); }
static V3 jk_point(char g, float x, float y, float z) { void *tr = P(g); return tr ? tr_point(tr, (V3){ x, y, z }) : vup(shown, 12); }
static void loud(const char *name, V3 at, float near, float pitch) { sfx(name, at, 1, near, pitch); }
/// How far it is from this place to the line from a to b.
static float to_line(V3 p, V3 a, V3 b) { V3 d = vsub(b, a); float l = vdot(d, d), k = l > 0 ? clamp01(vdot(vsub(p, a), d) / l) : 0; return vdist(p, vadd(a, vmul(d, k))); }
static Q4 lean_to(float side, float deg) { return qmul(qmul(qturn(0, side, 0), qturn(deg, 0, 0)), qturn(0, -side, 0)); }

static const char *jack_status(void)
{
    static char s[190];
    int p = (int)(health[CORE] * 100ll / (most(CORE) > 0 ? most(CORE) : 1)), f = jk_phase();
    if (act == A_ARRIVE) return "Giant Lumberjack: he wakes up in his house. Get out of the way of the door!";
    if (act == J_WOBBLE) return "Giant Lumberjack: he sways! Put BOTH hooks into him and hold on: pull him over";
    if (act == J_FELLED) return "Giant Lumberjack: TIMBER! Cut his nape while he lies there";
    if (act == J_BURN) return "Giant Lumberjack: he burns!";
    if (f == 1) snprintf(s, sizeof s, "Giant Lumberjack: %d%% left. Cut the glowing notch in both his boots (%d left), then pull him over with both hooks", p, (health[0] > 0) + (health[1] > 0));
    else if (f == 2) { int n = (health[0] > 0) + (health[1] > 0) + (health[2] > 0); if (n) snprintf(s, sizeof s, "Giant Lumberjack: %d%% left. Cut open the red cans of fuel on his hips and his back: %d left", p, n); else return "Giant Lumberjack: he is soaked in fuel! Hit his chainsaw: the sparks set him on fire"; }
    else snprintf(s, sizeof s, "Giant Lumberjack: he burns too hot to be cut. Both hooks into a tree with a glowing ring, and pull it down on him: %d of %d", health[0], jk_need());
    return s;
}

static void jack_gone(void)
{
    for (int i = 0; i < 10; i++) { drop(&fells[i].go); fells[i].on = 0; }
    for (int i = 0; i < 14; i++) { drop(&rolls[i].go); rolls[i].on = 0; }
    for (int i = 0; i < 6; i++) drop(&stuck_[i].go);
    for (int i = 0; i < 3; i++) { drop(&jk_band[i]); jk_lean[i] = -1; }
    drop(&jk_prop); drop(&jk_axe);
    forest_trees_back();
    forest_shake(shown, 0);
    sky_burn(0);
}
static void jack_start(void)
{
    jack_gone();
    jk_step = jk_third = jk_soaked = jk_checked = 0; jk_goal = -1; jk_tree = jk_pull_slot = jk_planned = -1; jk_hold = 0; jk_puller = 0;
    jk_next_list = jk_next_lean = jk_still = 0;
    if (kind != B_JACK) return;
    raged = 1;
    health[0] = health[1] = jk_notch(); health[2] = 1; jk_set(1, -1);
}

/// His house: a place in it, seen from its middle. z is towards the door.
static float jk_yaw(void) { V3 at; float y = 0; forest_giant(&at, &y); return y; }
static V3 jk_house(float x, float z) { return vadd(home, qrot(qturn(0, jk_yaw(), 0), (V3){ x, 0, z })); }
/// Where he is while he wakes up. Everybody works it out.
static void jk_wake(float t, V3 *p, float *turn_)
{
    static const float way[][3] = { { 0, 9, 11 }, { 5.6f, 9, 11 }, { 8, -16, 13 }, { 9.8f, -16, 13 }, { 11.6f, 0, 14 }, { 13.6f, 0, 44 }, { JWAKE, 2, 72 } };
    int i = 0;
    while (i < 5 && t > way[i + 1][0]) i++;
    float k = clamp01((t - way[i][0]) / (way[i + 1][0] - way[i][0]));
    V3 a = jk_house(way[i][1], way[i][2]), b = jk_house(way[i + 1][1], way[i + 1][2]), d = vsub(b, a);
    *p = vlerp(a, b, k);
    float inside_ = way[i][2] + (way[i + 1][2] - way[i][2]) * k;
    p->y = home.y + 1.95f * (1 - clamp01((inside_ - 26) / 9));
    *turn_ = t < 5.6f ? jk_yaw() : t > 8 && t < 9.8f ? jk_yaw() - 90 : vlen(d) > 1 ? yaw_of(d) : jk_yaw();
}

// ---- trees that fall ----

static void jk_fell(int tree, float dir, int pulled)
{
    if (!forest_tree_stands(tree)) return;
    for (int i = 0; i < 10; i++) {
        Fell *f = &fells[i];
        if (f->on) continue;
        *f = (Fell){ tree, 1, 0, pulled, dir, 0, 0, now_s(), 0, { 0, 0, 0 } };
        f->foot = forest_tree(tree, &f->r, &f->h);
        void *o = forest_tree_look(tree);
        f->go = o ? il2_hold(o) : 0;
        loud("treecrack", vup(f->foot, 4), 90, rnd(.85f, 1.05f));
        air_dust(f->foot, 9);
        break;
    }
    forest_tree_fell(tree, 1);
    for (int i = 0; i < 3; i++) if (jk_lean[i] == tree) { jk_lean[i] = -1; drop(&jk_band[i]); }
}
static void jk_say_fall(int tree, float dir, int pulled) { if (!am_host || !forest_tree_stands(tree)) return; net_msg(1, 0, "beastfall", "ifi", tree, (double)dir, pulled); jk_fell(tree, dir, pulled); }

static void jk_fells_tick(V3 head, int have)
{
    double now = now_s();
    for (int i = 0; i < 10; i++) {
        Fell *f = &fells[i];
        if (!f->on) continue;
        float t = (float)(now - f->t0), k = clamp01(t / JFELL), deg = 88 * powf(k, 2.7f);
        if (t > JFELL) deg = 88 - 3.5f * fabsf(sinf((t - JFELL) * 7)) * fmaxf(0, 1 - (t - JFELL) * 1.4f);
        void *tr = go_transform(il2_held(f->go));
        V3 way = ahead(f->dir), top = vadd(f->foot, vadd(vmul(way, sinf(deg * PI / 180) * f->h), (V3){ 0, cosf(deg * PI / 180) * f->h, 0 }));
        float sink = t > 11 ? (t - 11) * 3 : 0;
        if (tr) game_place(tr, vup(f->foot, f->r * .7f * k - sink), qmul(lean_to(f->dir, deg), qturn(0, forest_tree_yaw(f->tree), 0)));
        if (have && t < JFELL + .15f && deg > 16 && to_line(head, f->foot, top) < f->r + 2.6f) hurt_me(0, f->foot);
        if (f->landed == 0 && t > .9f) { f->landed = 1; loud("treerush", vlerp(f->foot, top, .6f), 120, rnd(.85f, 1)); }
        if (f->landed == 1 && t > JFELL - .06f) {
            f->landed = 2;
            V3 end = vadd(f->foot, vmul(way, f->h));
            loud("treecrash", vlerp(f->foot, end, .45f), 220, rnd(.82f, 1));
            shake_hands(have ? .3f + .7f * clamp01(1 - to_line(head, f->foot, end) / 200) : .3f, .5f);
            for (int q = 1; q < 8; q++) air_dust(vup(vlerp(f->foot, end, q / 7.f), 1), q == 3 || q == 6 ? 19 : 12);
            burst(M_BROCK, vlerp(f->foot, end, .4f), 8, 14, 1.2f);
            burst(M_BLEAF, vup(vlerp(f->foot, end, .85f), 4), 14, 16, 1.6f);
        }
        if (t > 14) { drop(&f->go); f->on = 0; }
    }
}

// ---- things he throws ----

/// The cut piece of the tree he holds or throws: pointed at this side, held at this place.
static void jk_hold_tree(int tree, V3 at, V3 dir, float roll_)
{
    float h = 90;
    if (!il2_alive(il2_held(jk_prop))) { il2_drop(jk_prop); void *o = forest_tree_look(tree); jk_prop = o ? il2_hold(o) : 0; if (o) game_scale(go_transform(o), (V3){ JCUT, JCUT, JCUT }); }
    void *tr = go_transform(il2_held(jk_prop));
    if (tree >= 0) forest_tree(tree, 0, &h);
    dir = vunit(dir);
    if (tr) game_place(tr, vadd(at, vmul(dir, h * JCUT * .3f)), qmul(qmul(qlook(dir), qturn(-90, 0, 0)), qturn(0, roll_, 0)));
}
/// It stays where it hit for a while.
static void jk_leave_tree(double seconds)
{
    int k = 0;
    for (int i = 0; i < 6; i++) if (!stuck_[i].go) { k = i; break; } else if (stuck_[i].until < stuck_[k].until) k = i;
    drop(&stuck_[k].go);
    stuck_[k] = (Stuck){ jk_prop, now_s() + seconds };
    jk_prop = 0;
}
static void jk_impact(V3 p, float size, const char *name)
{
    loud(name, p, 200, rnd(.8f, .95f));
    air_dust(p, size);
    for (int i = 0; i < 5; i++) air_dust(vadd(p, vmul(ahead(i * 72), size * .7f)), size * .5f);
    burst(M_BROCK, vup(p, 1), 12, 20, 1.6f);
    burst(M_LUMP, vup(p, 1), 5, 15, 1.1f);
    V3 me;
    if (my_head(&me, 0)) shake_hands(.2f + .8f * clamp01(1 - vdist(me, p) / 180), .4f);
}
static void jk_ring(V3 p, float speed, float lasts, float high) { hazard(H_RING, 0, p, p, now_s(), now_s(), now_s() + lasts, speed, high, (V3){ 1, 1, 1 }, 0, 0); for (int i = 0; i < 16; i++) beast_bit(M_BDUST, vup(p, 1), vmul(ahead(i * 22.5f), speed), lasts, 4, 6, 0); }

static void jk_rolls_tick(V3 head, int have, float dt)
{
    double now = now_s();
    for (int i = 0; i < 14; i++) {
        Roll *r = &rolls[i];
        if (!r->on || now < r->t0) continue;
        if (now > r->t1) { air_dust(r->at, 9); burst(M_BROCK, r->at, 4, 9, .7f); drop(&r->go); r->on = 0; continue; }
        if (!il2_alive(il2_held(r->go))) { il2_drop(r->go); void *o = simple_thing(M_JLOG); r->go = o ? il2_hold(o) : 0; if (o) game_scale(go_transform(o), (V3){ r->size * 2, r->size * 2, r->size * 2.6f }); }
        float t = (float)(now - r->t0), hop = fabsf(sinf(t * 5 + i)) * 1.1f * clamp01(1.5f - t * .3f);
        r->at = vadd(r->at, vmul(r->way, dt));
        V3 at = vup(r->at, r->size + hop), side = vunit(vcross((V3){ 0, 1, 0 }, r->way)), a = vsub(at, vmul(side, r->size * 2.6f)), b = vadd(at, vmul(side, r->size * 2.6f));
        void *tr = go_transform(il2_held(r->go));
        if (tr) game_place(tr, at, qmul(qlook(side), qturn(0, 0, -t * vlen(r->way) / r->size * 180 / PI)));
        if (have && to_line(head, a, b) < r->size + 1.3f) hurt_me(0, at);
        if (rand() % 7 == 0) air_dust(r->at, 4.5f);
        if (r->burns) air_flame(vadd(at, vmul(side, rnd(-1, 1) * r->size * 2.4f)), (V3){ 0, 3, 0 }, r->size * 1.1f, .6f);
    }
}

// ---- cutting him ----

static int jack_hit(V3 p, float reach, int amount)
{
    float t = act >= 0 ? (float)(now_s() - act_at) : 0;
    int f = jk_phase(), body = hdist(p, shown) < K->wide + 2 + reach && p.y < shown.y + K->top;
    if (act == J_FELLED && t > 1.4f && t < 7.4f && vdist(p, spot_at_(4)) < K->spot[4].reach + 2.5f + reach) {
        tell("Nape hit! %d", amount); burst(M_BSPARK, p, 6, 9, 1.2f); sfx("tink", p, 1, 30, rnd(.7f, .9f)); say_hit(CORE, amount);
        return 1;
    }
    if (f == 1 && act != A_ARRIVE && act != J_FELLED) {
        for (int i = 0; i < 2; i++) {
            if (health[i] <= 0 || vdist(p, spot_at_(i)) > K->spot[i].reach + 1 + reach) continue;
            tell("Notch hit! %d", amount); burst(M_BSPARK, p, 6, 9, 1.2f); sfx("chop", p, .8f, 20, 1.5f); say_hit(i, amount);
            return 1;
        }
        if (body) word(act == J_WOBBLE ? "He sways! Put BOTH hooks into him and hold on" : "You only tickle him. Cut the glowing notch in both his boots");
        return 0;
    }
    if (f == 2 && act != J_RAGE && act != J_BURN) {
        for (int i = 0; i < 3; i++) {
            if (health[i] <= 0 || vdist(p, jk_can(i)) > (i == 2 ? 4.4f : 3.6f) + reach) continue;
            tell("Fuel can hit! %d", amount); burst(M_BSPARK, p, 4, 8, 1); sfx("tink", p, 1, 30, .6f); say_hit(i, amount);
            return 1;
        }
        if (health[0] + health[1] + health[2] <= 0) {
            if (to_line(p, jk_point('s', 0, 0, .1f), jk_point('s', 0, -.04f, 1.5f)) < 3.2f + reach) { sfx("sparks", p, 1, 40, 1); burst(M_BSPARK, p, 20, 16, 1.6f); say_hit(200, amount); return 1; }
            if (body) word("He is soaked in fuel. Hit his chainsaw: its sparks set him on fire");
        } else if (body) word("Your blade does not stop him. Cut open his red cans of fuel: both hips and his back");
        return 0;
    }
    if (f == 3 && body) word("He burns too hot! Pull a tree with a glowing ring down on him, with both hooks");
    return 0;
}

static void jack_win(int by) { health[CORE] = 1; damage(CORE, 1, by); }
static void jack_heard(int what, int amount, int by)
{
    char s[150];
    int f = jk_phase();
    if (what == CORE && act == J_FELLED) { int least = most(CORE) / 2; damage(CORE, health[CORE] - amount < least ? health[CORE] - least + 1 > 1 ? health[CORE] - least : 1 : amount, by); return; }
    if (f == 1 && (what == 0 || what == 1) && health[what] > 0 && act != A_ARRIVE && act != J_FELLED) {
        health[what] = health[what] > amount ? health[what] - amount : 0;
        send_state(1);
        if (health[what] > 0) return;
        if (health[0] + health[1] > 0) { snprintf(s, sizeof s, "%s cut through one boot! Now the other one", person_name(by)); frost_announce(s); return; }
        frost_announce("He sways like a tree! Put BOTH hooks into him and hold on: pull him over");
        begin(J_WOBBLE, pos);
        next_attack = now_s() + length[kind][J_WOBBLE] + .5;
        return;
    }
    if (what == 300 && act == J_WOBBLE) {                    // pulled over: he falls towards whoever did it
        int k = person_of(by);
        V3 to = k >= 0 ? people[k].head : vadd(pos, ahead(yaw));
        jk_puller = by;
        snprintf(s, sizeof s, "TIMBER! %s pulls him over! Cut his nape", person_name(by));
        frost_announce(s);
        begin(J_FELLED, to);
        yaw = yaw_of(vsub(to, pos));
        next_attack = now_s() + length[kind][J_FELLED] + .5;
        return;
    }
    if (f == 2 && what >= 0 && what < 3 && health[what] > 0 && act != J_RAGE && act != J_BURN) {
        int take = amount < health[what] ? amount : health[what];
        health[what] -= take;
        if (health[CORE] > take + 1) damage(CORE, take, by); else health[CORE] = 1;
        send_state(1);
        if (health[what] > 0) return;
        int n = (health[0] > 0) + (health[1] > 0) + (health[2] > 0);
        if (n) snprintf(s, sizeof s, "%s cut a can open! The fuel runs down on him. %d left", person_name(by), n);
        else { health[CORE] = 1; send_state(1); snprintf(s, sizeof s, "He is soaked in fuel! Hit his CHAINSAW: the sparks set him on fire"); }
        frost_announce(s);
        return;
    }
    if (f == 2 && what == 200 && health[0] + health[1] + health[2] <= 0 && act != J_BURN && act != J_RAGE) {
        snprintf(s, sizeof s, "%s strikes sparks from his saw. HE IS ON FIRE!", person_name(by));
        frost_announce(s);
        jk_puller = by;
        begin(J_BURN, pos);
        return;
    }
    if (f == 3 && what >= 500 && what < 503 && jk_lean[what - 500] >= 0 && act != J_INFERNO) {
        int tree = jk_lean[what - 500];
        V3 foot = forest_tree(tree, 0, 0);
        jk_puller = by;
        jk_pull_slot = what - 500;
        jk_from = foot;
        jk_checked = 0;
        jk_dir = yaw_of(vsub(pos, foot));
        jk_still = now_s() + JFELL + .3;                     // he looks up and forgets to run
        if (act >= 0 && act != J_CRUSHED) { act = -1; send_state(1); }
        next_attack = now_s() + JFELL + 1.2;
        forest_tree(tree, 0, &jk_hold);
        jk_say_fall(tree, jk_dir, 1);
        jk_strain = now_s() + JFELL;
    }
}

// ---- host: what he does ----

static void jk_send_list(void)
{
    int l[3 + 150], n = 3;
    for (int i = 0; i < 3; i++) l[i] = jk_lean[i];
    n += forest_trees_felled(l + 3, 150);
    jk_next_list = now_s() + 4;
    net_msg(1, 0, "beastjack", "I", l, n);
}
/// He goes to a tree first, and does this when he is there. 0 = there is no tree around.
static int jk_to_tree(int what)
{
    jk_tree = forest_tree_near(pos, 0, 170);
    if (jk_tree < 0) return 0;
    jk_goal = what;
    jk_goal_until = now_s() + 15;
    return 1;
}

static int jack_lead(float dt, V3 T, int has, float d, float speed, V3 *to)
{
    double now = now_s();
    float t = (float)(now - act_at), r = rnd(0, 1);
    int a = act, f = jk_phase(), tree = jk_now_tree();
    V3 was = pos;
    if (now > jk_next_list) jk_send_list();
    if (f == 3 && jk_pull_slot >= 0 && !jk_checked && now > jk_strain) {          // the tree is down: was he under it?
        jk_checked = 1;
        jk_pull_slot = -1;
        if (to_line((V3){ pos.x, jk_from.y, pos.z }, jk_from, vadd(jk_from, vmul(ahead(jk_dir), jk_hold))) < 13) {
            char s[150];
            health[0]++;
            health[CORE] = health[0] >= jk_need() ? 1 : (int)(most(CORE) * (float)(jk_need() - health[0]) / jk_need());
            snprintf(s, sizeof s, health[0] >= jk_need() ? "%s buries him under a burning tree!" : "TIMBER! %s drops a tree on him. %d of %d", person_name(jk_puller), health[0], jk_need());
            frost_announce(s);
            next_attack = now + length[kind][J_CRUSHED] + .5;
            *to = pos;
            return J_CRUSHED;
        }
        frost_announce("Missed! Wait until he is closer to the tree");
    }
    if (f == 3 && a != J_INFERNO && now > jk_next_lean) {                      // he notches trees around him
        jk_next_lean = now + 1.5;
        for (int i = 0; i < 3; i++) {
            if (jk_lean[i] >= 0 && forest_tree_stands(jk_lean[i]) && hdist(forest_tree(jk_lean[i], 0, 0), pos) < 120) continue;
            jk_lean[i] = -1;
            for (int k = 0; k < 16 && jk_lean[i] < 0; k++) { int q = forest_tree_any(pos, 100); if (q >= 0 && q != jk_lean[0] && q != jk_lean[1] && q != jk_lean[2] && hdist(forest_tree(q, 0, 0), pos) > 12) jk_lean[i] = q; }
            jk_send_list();
        }
    }
    if (a == A_ARRIVE) { jk_wake(t, &pos, &yaw); gy = home.y; return -1; }
    if (a == J_DROP) {
        float k = clamp01((t - .9f) / 1.25f);
        pos = vlerp(from, aim, smooth(k)); pos.y = lerpf(from.y, aim.y, k) + sinf(k * PI) * 40; yaw = hdist(aim, from) > 1 ? yaw_of(vsub(aim, from)) : yaw;
        return -1;
    }
    pos.y = gy;
    if (a == J_RUSH) {
        float k = clamp01((t - 1.1f) / 2.3f);
        V3 way = vunit((V3){ aim.x - from.x, 0, aim.z - from.z });
        float far_ = clampf(hdist(aim, from) + 40, 60, 130);
        V3 want_ = vadd(from, vmul(way, far_ * k));
        for (int n = 0; k > 0 && k < 1 && n < 3; n++) {      // what stands in his way falls, to one side or the other
            int i = forest_tree_near(vadd(pos, vmul(way, 7)), 0, 15);
            if (i < 0) break;
            jk_say_fall(i, yaw_of(way) + (rand() % 2 ? 80 : -80) + rnd(-15, 15), 0);
        }
        pos = (V3){ want_.x, gy, want_.z };
        yaw = yaw_of(way);
        pos = forest_around(pos, vadd(pos, way), 5, 1);
        return -1;
    }
    if (a == J_BURN) {                                       // he runs in a circle, and then he falls
        if (t > 1 && t < 6) { yaw += 130 * dt; pos = forest_around(vadd(pos, vmul(ahead(yaw), 19 * dt)), home, 5, 19 * dt); }
        return -1;
    }
    if (a == J_FELLED) {
        yaw = yaw_of(vsub(aim, pos));
        if (cue(20, 1.5f)) { int least = most(CORE) / 2; damage(CORE, health[CORE] - jk_part() < least ? health[CORE] - least + (health[CORE] <= least) : jk_part(), jk_puller); }
        return -1;
    }
    if (a == J_CHOP) {
        yaw = yaw_of(vsub(aim, pos));
        if (cue(21, 3.7f)) jk_say_fall(tree, has && d < 130 ? yaw_of(vsub(T, aim)) : yaw_of(vsub(aim, pos)), 0);
        return -1;
    }
    if (a == J_SPEAR || a == J_KICK || a == J_LOGS) {        // first towards the tree, then towards you
        if (t < 1.3f && tree >= 0) yaw = yaw_of(vsub(forest_tree(tree, 0, 0), pos)); else yaw = yaw_of(vsub(aim, pos));
        return -1;
    }
    if (a == J_SPIN || a == J_FRENZY || a == J_CROSS) {      // he comes after you while he swings
        if (has && t > .8f && d > 7 && t < length[kind][a] - .8f) walk_to(T, (a == J_SPIN ? 11 : a == J_CROSS ? 9 : 12) * speed, dt);
        pos = forest_around(pos, T, 5, vdist(was, pos));
        return -1;
    }
    if (a >= 0) { if (a != A_ROAR && a != J_RAGE && a != J_INFERNO && t < .7f && hdist(aim, pos) > 2) yaw = yaw_of(vsub(aim, pos)); return -1; }
    if (f == 1 && health[0] + health[1] <= 0) {              // nobody pulled him over, or he is up again
        if (last_act == J_FELLED && health[CORE] <= most(CORE) / 2 + 1) {       // now he is really angry
            health[CORE] = most(CORE) / 2;
            health[0] = health[1] = health[2] = jk_part();
            jk_set(2, -1);
            frost_announce("The Giant Lumberjack RAGES! The trees shake, and he takes his chainsaw. Cut open the red cans of fuel on him");
            next_attack = now + length[kind][J_RAGE] + .3;
            *to = pos;
            return J_RAGE;
        }
        health[0] = jk_notch();
        if (last_act == J_FELLED) health[1] = jk_notch(); else frost_announce("He stands firm again, and ties one of his boots");
        next_attack = now + .8;
        send_state(1);
        return -1;
    }
    if (f == 2 && last_act == J_BURN && !jk_third) {         // mostly this is the end of him
        int chance = pr_get("set_jack3"), go_on = test_jack ? test_jack > 0 : chance == 1 ? 1 : chance == 2 ? 0 : rand() % 5 == 0;
        jk_third = 1;
        if (!go_on) { jack_win(jk_puller); return -1; }
        jk_set(3, -1);
        health[0] = health[1] = health[2] = 0;
        health[CORE] = most(CORE);
        frost_announce("He gets up again. HE SETS THE WHOLE FOREST ON FIRE! Pull the trees with a glowing ring down on him");
        next_attack = now + length[kind][J_INFERNO] + .5;
        *to = pos;
        return J_INFERNO;
    }
    if (f == 3 && health[0] >= jk_need()) { jack_win(jk_puller); return -1; }
    if (now < jk_still) { yaw = yaw_of(vsub(jk_from, pos)); return -1; }
    if (f == 3 && jk_lean[0] < 0 && jk_lean[1] < 0 && jk_lean[2] < 0 && jk_goal < 0) {       // no trees left around here: he goes to where some still stand, or nobody could beat him
        int i = forest_tree_near(pos, 0, 3000);
        if (i >= 0 && hdist(forest_tree(i, 0, 0), pos) > 40) { V3 w = forest_tree(i, 0, 0); walk_to(w, 20 * speed, dt); pos = forest_around(pos, w, 5, vdist(was, pos)); return -1; }
    }
    if (jk_goal >= 0) {                                      // on his way to a tree
        if (!forest_tree_stands(jk_tree) || now > jk_goal_until) { jk_goal = -1; next_attack = now + .3; return -1; }
        float thick;
        V3 foot = forest_tree(jk_tree, &thick, 0);
        if (hdist(foot, pos) > thick + 10.5f) { walk_to(foot, 15 * speed, dt); pos = forest_around(pos, foot, 4.5f, vdist(was, pos)); if (hdist(foot, pos) > thick + 12) return -1; }
        int what = jk_goal;
        jk_goal = -1;
        jk_set(f, jk_tree);
        next_attack = now + length[kind][what] + (f == 1 ? 1.1 : .6);
        *to = what == J_CHOP ? foot : (V3){ T.x, floor_at(T, T.y - 1.6f), T.z };
        return what;
    }
    if (has && d > 5) yaw = yaw_of(vsub(T, pos));
    if (f == 1 && jk_step < 4) {                             // how it begins: he fells a tree, stops, sees you, throws his axe, and takes the next tree
        if (jk_step == 0) { jk_step = 1; if (!jk_to_tree(J_CHOP)) jk_step = 1; return -1; }
        if (now < next_attack || !has) return -1;
        *to = T;
        if (jk_step == 1) { jk_step = 2; next_attack = now + length[kind][A_ROAR]; frost_announce("He stops, and looks at you. He is VERY angry"); return A_ROAR; }
        if (jk_step == 2) { jk_step = 3; next_attack = now + length[kind][J_THROW] + .4; return J_THROW; }
        jk_step = 4;
        if (jk_to_tree(J_SPEAR)) return -1;
    }
    if (!(has && now > next_attack)) {
        if (has && d > (f == 1 ? 34 : 24)) { walk_to(T, (f == 1 ? 13 : 17) * speed, dt); pos = forest_around(pos, T, 5, vdist(was, pos)); }
        return -1;
    }
    *to = T;
    next_attack = now + 2;
    int pick;
    float high = T.y - pos.y;
    if (f == 1) pick = d < 30 && high < 26 ? (r < .5f && last_act != J_SPIN ? J_SPIN : J_SPLIT) : last_act != J_THROW && r < .34f ? J_THROW : last_act != J_SPEAR && r < .68f ? J_SPEAR : last_act != J_LOGS && high < 14 && r < .86f ? J_LOGS : last_act == J_SPEAR ? J_THROW : J_SPEAR;
    else if (f == 2) pick = d < 30 && high < 26 ? (r < .6f && last_act != J_FRENZY ? J_FRENZY : J_SPRAY) : last_act != J_RUSH && r < .3f ? J_RUSH : last_act != J_KICK && r < .6f ? J_KICK : last_act != J_DROP && r < .8f ? J_DROP : last_act != J_SPRAY ? J_SPRAY : J_KICK;
    else pick = last_act != J_CROSS && r < .26f ? J_CROSS : last_act != J_WAVES && r < .46f ? J_WAVES : last_act != J_RAIN && r < .62f ? J_RAIN : last_act != J_RUSH && r < .76f ? J_RUSH : last_act != J_SPEAR && r < .9f ? J_SPEAR : d < 30 ? J_FRENZY : J_THROW;
    if (pick == J_SPEAR || pick == J_KICK || pick == J_LOGS) { if (jk_to_tree(pick)) return -1; pick = f == 1 ? J_THROW : f == 2 ? J_DROP : J_WAVES; }
    if (pick == J_SPLIT || pick == J_DROP || pick == J_SPRAY || pick == J_WAVES || pick == J_RAIN) to->y = floor_at(T, T.y - 1.6f);
    if (pick == J_DROP) *to = forest_clear(*to, 6);
    next_attack = now + length[kind][pick] + (f == 1 ? 1.3 : f == 2 ? .7 : .6);
    return pick;
}

// ---- everyone: what it looks and sounds like ----

static void jk_axe_at(V3 mid, Q4 turn_)
{
    if (!il2_alive(il2_held(jk_axe))) { il2_drop(jk_axe); void *o = thing("DoggoLeveling_Axe", 0, mid, mesh_of(M_JACK, 'x'), paint_of(M_JACK)); jk_axe = o ? il2_hold(o) : 0; if (o) game_scale(go_transform(o), (V3){ JSIZE, JSIZE, JSIZE }); }
    void *tr = go_transform(il2_held(jk_axe));
    if (tr) game_place(tr, vsub(mid, qrot(turn_, (V3){ 0, 0, .75f * JSIZE })), turn_);
}
static void jk_saw_loop(const char *name, float every, float pitch) { if (now_s() > jk_loop) { jk_loop = now_s() + every / pitch - .06; sfx(name, jk_point('s', 0, 0, .3f), 1, 90, pitch); } }
static void jk_edge(V3 head, int have, char g, float from_, float to_, float reach) { if (have && to_line(head, jk_point(g, 0, 0, from_), jk_point(g, 0, 0, to_)) < reach) hurt_me(0, shown); }
static void jk_chop_at(V3 p, float pitch) { loud("chop", p, 130, pitch); burst(M_BROCK, p, 5, 11, .5f); burst(M_BLEAF, vup(p, 10), 4, 6, 1); for (int i = 0; i < 4; i++) air_add(&(Air){ AIR_BROWNLEAF, 0, p, vup(vmul(rball(), 9), 6), 1.8f, .5f, .4f, rnd(-7, 7), .5f, 12, 0xD9B27CFF }); V3 me; if (my_head(&me, 0)) shake_hands(.7f * clamp01(1 - vdist(me, p) / 130), .12f); }

static void jack_acting(V3 head, int have, float dt)
{
    double now = now_s();
    float t = (float)(now - act_at);
    V3 none = { 1, 1, 1 }, feet = { shown.x, gy, shown.z }, mouth = jk_point('h', 0, .1f, .3f), way = vunit((V3){ aim.x - shown.x, 0, aim.z - shown.z });
    int tree = jk_now_tree(), f = jk_phase();
    V3 low = { aim.x, aim.y, aim.z }, trunk_ = shown;
    if (tree >= 0) trunk_ = forest_tree(tree, 0, 0);
    if (act != J_SPEAR && act != J_KICK) drop(&jk_prop);
    if (act != J_THROW && act != J_CROSS) drop(&jk_axe);
    if (act != J_DROP && hdist(shown, jk_was) > .08f && now > next_step && moved > 2) {        // his steps
        next_step = now + (moved > 25 ? .3 : .52);
        loud("step", feet, 60, .55f); sfx("thud", feet, .8f, 60, .8f);
        air_dust(feet, 8);
        if (have) shake_hands(.55f * clamp01(1 - hdist(head, shown) / 110), .1f);
    }
    jk_was = shown;
    if (act < 0 && now > jk_voice) { jk_voice = now + rnd(5, 10); loud(f == 1 ? "jackhuh" : "jackyell", mouth, 90, f == 1 ? .85f : .9f); }
    if (f >= 2 && act != J_RAGE && act != J_BURN && act != J_INFERNO && act != J_FRENZY && act != J_RUSH && act != J_SPRAY && act != J_CRUSHED && !(act == J_KICK && t < 1.4f)) jk_saw_loop("sawidle", 2.08f, f == 3 ? 1.1f : 1);
    switch (act) {
    case A_ARRIVE:
        if (t < 3.4f && cue(0, .2f)) loud("snore", mouth, 60, .8f);
        if (cue(1, 3.6f)) loud("jackhuh", mouth, 90, .7f);
        if (cue(2, 4.6f)) { loud("jackyell", mouth, 120, .7f); air_dust(feet, 9); }
        if (cue(3, 9)) { loud("tink", jk_point('x', 0, 0, 1), 80, .5f); loud("jackhuh", mouth, 90, .9f); }
        if (cue(4, 12.6f)) { loud("slam", jk_house(0, 26), 120, .9f); air_dust(jk_house(0, 28), 14); if (am_host) frost_announce("The Giant Lumberjack comes out of his house, and he looks for a tree"); }
        break;
    case A_HURT: case A_ROAR:
        if (cue(0, .5f)) { loud("jackhuh", mouth, 90, .8f); }
        if (cue(1, 1.1f)) { loud("jackyell", mouth, 260, .9f); if (have) shake_hands(.8f, .7f); for (int i = 0; i < 10; i++) beast_bit(M_BDUST, vup(feet, 2), vmul(ahead(i * 36), 26), 1.2f, 3, 5, 0); }
        break;
    case J_CHOP:
        for (int i = 0; i < 4; i++) if (cue(i, .62f + i * .85f)) { V3 p = vadd(vup(trunk_, 6), vmul(vunit(vsub(shown, trunk_)), 5)); jk_chop_at(p, .92f - i * .05f); sfx("jackhuh", mouth, .8f, 70, rnd(.85f, 1)); }
        if (cue(5, 5)) loud("jackhuh", mouth, 90, .8f);
        break;
    case J_THROW: {
        float far_ = vdist(aim, shown), fly = clampf(far_ / 85, .7f, 1.7f), hit_ = 1.5f + fly, back = hit_ + .8f, home_ = back + clampf(far_ / 95, .7f, 1.5f);
        V3 hand = jk_point('v', 0, -.5f, .1f), end = vadd(aim, vmul(way, aim.y - gy > 12 ? 22 : 0));
        end.y = floor_at(end, aim.y - gy > 12 ? gy : aim.y - 1.6f);
        if (cue(0, .1f)) { loud("jackhuh", mouth, 100, .8f); zone(0, end, act_at + hit_, .3f, 17, 16, none, M_BMARK); }
        if (cue(1, 1.4f)) { loud("jackyell", mouth, 200, 1.05f); loud("launch", hand, 120, .8f); jk_from = hand; }
        if (cue(2, hit_)) { jk_impact(end, 26, "treecrash"); loud("chop", end, 200, .6f); jk_ring(end, 38, .95f, 4.5f); for (int i = 0; i < 6; i++) zone(M_EARTHSPIKE, vadd(end, vmul(ahead(i * 60 + rr() * 30), 14)), now + .12, .9f, 5, 9, (V3){ 9, 9, 9 }, 0); }
        if (cue(3, home_)) { loud("slam", hand, 80, 1.3f); loud("jackhuh", mouth, 90, 1); drop(&jk_axe); }
        if (t > 1.5f && t < home_) {
            V3 p; Q4 q = qmul(qturn(0, yaw_of(way), 0), qturn((float)fmod(t * 1150, 360), 0, 0));
            if (t < hit_) { float k = (t - 1.5f) / fly; p = aim.y - gy > 12 ? k < .75f ? vlerp(jk_from, aim, k / .75f) : vlerp(aim, end, (k - .75f) / .25f) : vup(vlerp(jk_from, end, k), sinf(k * PI) * 9); }
            else if (t < back) { p = vup(end, 4); q = qmul(qturn(0, yaw_of(way), 0), qturn(132, 0, 0)); }
            else p = vup(vlerp(vup(end, 4), hand, smooth((t - back) / (home_ - back))), 6 * sinf(clamp01((t - back) / (home_ - back)) * PI));
            jk_axe_at(p, q);
            if (t < hit_ || t > back) { if (now > jk_loop) { jk_loop = now + .8; sfx("axespin", p, 1, 90, 1.1f); } if (have && vdist(head, p) < 7.5f) hurt_me(0, p); if (rand() % 2) air_smoke(p, (V3){ 0, 0, 0 }, 4, .5f, 0xDDE4E850); }
        }
        break; }
    case J_SPEAR: case J_KICK: {
        int kick = act == J_KICK;
        float cut = kick ? 1.35f : 1.6f, go_ = kick ? 1.95f : 3.3f, fly = clampf(vdist(aim, shown) / (kick ? 75 : 105), .5f, 1.5f), hit_ = go_ + fly;
        V3 hand = kick ? vadd(vup(feet, 5), vmul(way, 7)) : vup(jk_point('v', 0, -.5f, .1f), 1), chopped = vadd(vup(trunk_, 5), vmul(vunit(vsub(shown, trunk_)), 4)), over = vadd(low, vmul(way, 26)), over2 = vadd(low, vmul(way, 50));
        over.y = floor_at(over, low.y); over2.y = floor_at(over2, low.y);
        if (kick) { if (t < cut) { jk_saw_loop("sawcut", 2.18f, 1); for (int i = 0; i < 2; i++) air_add(&(Air){ AIR_CLOUD + rand() % 6, 0, chopped, vup(vmul(rball(), 9), 5), .9f, .8f, 2, 1, 1, 9, 0xD9B27CD0 }); } }
        else for (int i = 0; i < 2; i++) if (cue(i, .5f + i * .55f)) jk_chop_at(chopped, .95f);
        if (cue(2, cut)) { loud("treecrack", chopped, 120, 1.4f); forest_tree_fell(tree, 1); air_dust(trunk_, 11); burst(M_BLEAF, vup(trunk_, 30), 12, 12, 1.5f); }
        if (cue(3, kick ? .2f : 1.9f)) { zone(0, low, act_at + hit_, .3f, 12, 14, none, M_BMARK); if (kick) { zone(0, over, act_at + hit_ + .55, .3f, 11, 12, none, M_BMARK); zone(0, over2, act_at + hit_ + 1.05, .3f, 10, 12, none, M_BMARK); } }
        if (cue(4, go_)) { loud("jackyell", mouth, 200, 1.1f); loud(kick ? "slam" : "launch", hand, 130, .7f); jk_from = hand; if (kick) air_dust(hand, 12); }
        if (t > cut && t < go_) {
            float k = smooth((t - cut) / (kick ? .5f : .9f));
            V3 side = vunit(vcross((V3){ 0, 1, 0 }, way)), lie = kick ? side : vunit(vlerp((V3){ 0, -1, 0 }, vup(way, kick ? 0 : .12f), k));
            jk_hold_tree(tree, vlerp(vup(trunk_, 6), hand, k), lie, 0);
        } else if (t >= go_ && jk_prop) {
            V3 p, d2;
            if (t < hit_) { float k = (t - go_) / fly, up_ = kick ? 7 : 11; p = vup(vlerp(jk_from, low, k), up_ * 4 * k * (1 - k)); d2 = vup(vsub(low, jk_from), up_ * 4 * (1 - 2 * k)); }
            else if (kick && t < hit_ + .55f) { float k = (t - hit_) / .55f; p = vup(vlerp(low, over, k), 24 * k * (1 - k)); d2 = way; }
            else if (kick && t < hit_ + 1.05f) { float k = (t - hit_ - .55f) / .5f; p = vup(vlerp(over, over2, k), 16 * k * (1 - k)); d2 = way; }
            else { p = kick ? over2 : low; d2 = way; }
            if (kick) { V3 side = vunit(vcross((V3){ 0, 1, 0 }, way)); float w = t * 7; d2 = vadd(vmul(side, cosf(w * .35f)), vadd(vmul(way, sinf(w * .35f) * cosf(w)), (V3){ 0, .5f * sinf(w), 0 })); p = vup(p, 3); }
            jk_hold_tree(tree, p, d2, t * 90);
            V3 n = vunit(d2);
            if (have && to_line(head, vsub(p, vmul(n, 26)), vadd(p, vmul(n, 9))) < 5.2f && t < hit_ + (kick ? 1.05f : .1f)) hurt_me(0, p);
            if (f == 3) { air_flame(vsub(p, vmul(n, rnd(-6, 24))), (V3){ 0, 2, 0 }, 3, .8f); }
            if (cue(5, hit_)) { jk_impact(low, 22, "treecrash"); jk_ring(low, 34, .8f, 4); if (!kick) jk_leave_tree(9); }
            if (kick && cue(6, hit_ + .55f)) jk_impact(over, 17, "treecrash");
            if (kick && cue(7, hit_ + 1.05f)) { jk_impact(over2, 15, "treecrash"); jk_leave_tree(6); }
        }
        break; }
    case J_SPIN:
        if (cue(0, .1f)) loud("jackyell", mouth, 160, 1);
        if (t > .8f && t < 3.7f) {
            facing += 820 * dt;
            if (now > jk_loop) { jk_loop = now + .72; loud("axespin", shown, 100, 1.2f); }
            jk_edge(head, have, 'x', -.4f, 1.4f, 4.6f);
            if (rand() % 2) beast_bit(M_BDUST, vadd(feet, vmul(ahead(rnd(0, 360)), 15)), vup(vmul(rball(), 14), 4), .9f, 3, 5, 0);
        }
        break;
    case J_SPLIT:
        if (cue(0, .1f)) loud("jackhuh", mouth, 110, .75f);
        if (cue(1, .9f)) loud("jackyell", mouth, 200, .95f);
        if (t > .8f && t < 1.35f) jk_edge(head, have, 'x', -.2f, 1.4f, 4.6f);
        if (cue(2, 1.2f)) {
            V3 p = vadd(feet, vmul(way, 15));
            jk_impact(p, 24, "treecrash"); loud("chop", p, 220, .55f); jk_ring(p, 32, 1, 4);
            for (int b = -1; b <= 1; b++) for (int k = 0; k < 13; k++) { V3 q = vadd(p, vmul(ahead(yaw_of(way) + b * 15 + (rr() - .5f) * 5), 5 + k * 8.5f)); float h = 9 + rr() * 6; q.y = low.y; zone(M_EARTHSPIKE, q, now + .12 + k * .085, .9f, 5, h, (V3){ 10, h, 10 }, k % 2 ? 0 : M_BMARK); }
        }
        break;
    case J_LOGS:
        for (int i = 0; i < 2; i++) if (cue(i, .5f + i * .55f)) jk_chop_at(vup(trunk_, 6), .95f);
        if (cue(2, 1.5f)) { loud("treecrack", trunk_, 120, 1.4f); loud("treecrash", trunk_, 160, 1.1f); forest_tree_fell(tree, 1); air_dust(trunk_, 16); burst(M_BLEAF, vup(trunk_, 30), 14, 14, 1.5f); }
        if (cue(3, 1.8f)) {
            V3 dir = vunit((V3){ aim.x - trunk_.x, 0, aim.z - trunk_.z });
            loud("jackyell", mouth, 180, 1);
            for (int i = 0; i < 7; i++) for (int k = 0; k < 14; k++) if (!rolls[k].on) {
                float off = (i - 3) * 9 + (rr() - .5f) * 6;
                V3 d2 = qrot(qturn(0, off, 0), dir);
                rolls[k] = (Roll){ 1, vadd(vadd(trunk_, vmul(d2, 8)), (V3){ 0, 0, 0 }), vmul(d2, 27 + rr() * 9), now + (i * 5 % 7) * .16, now + 5.4 + rr(), 2.5f + rr() * .7f, 0, f == 3 };
                break;
            }
        }
        if (t > 1.8f && t < 4 && now > next_dust) { next_dust = now + .5; loud("rumble", vadd(trunk_, vmul(way, (t - 1.8f) * 28)), 90, 1.1f); }
        break;
    case J_RAGE:
        if (cue(0, 0)) loud("jackpain", mouth, 160, .85f);
        if (cue(1, 1)) { loud("jackrage", mouth, 900, .95f); sfx_me("quake", .8f); }
        if (t > 1 && t < 5.2f) {                             // every tree around shakes, and leaves and branches come down
            forest_shake(shown, 2.6f * smooth((t - 1) / .5f) * (1 - smooth((t - 4.4f) / .8f)));
            if (have) { shake_hands(.6f, .1f); for (int i = 0; i < 3; i++) air_add(&(Air){ rand() % 3 ? AIR_LEAF : AIR_BROWNLEAF, 0, vadd(head, (V3){ rnd(-34, 34), rnd(8, 30), rnd(-34, 34) }), (V3){ rnd(-3, 3), -4, rnd(-3, 3) }, 4, rnd(.4f, .8f), .5f, rnd(-6, 6), .6f, 2, 0x8A8A7EFF }); if (rand() % 6 == 0) beast_bit(M_TRUNK, vadd(head, (V3){ rnd(-50, 50), 45, rnd(-50, 50) }), (V3){ 0, -12, 0 }, 3, rnd(.4f, 1), .02f, 1); }
            if (now > next_dust) { next_dust = now + .25; for (int i = 0; i < 8; i++) beast_bit(M_BDUST, vup(feet, 2), vmul(ahead(rnd(0, 360)), 40), 1.4f, 4, 7, 0); }
        }
        if (cue(2, 5.3f)) { forest_shake(shown, 0); loud("treecrash", vadd(feet, vmul(ahead(facing + 90), 12)), 90, 1.4f); }       // he throws the axe away
        for (int i = 0; i < 3; i++) if (cue(3 + i, 6 + i * .75f)) { loud("sawcord", jk_point('s', 0, 0, .1f), 110, 1 + i * .08f); air_smoke(jk_point('s', 0, .1f, .2f), (V3){ 0, 4, 0 }, 4, 1.4f, 0x40404090); }
        if (cue(7, 8)) { loud("sawrev", jk_point('s', 0, 0, .4f), 300, 1); loud("jackyell", mouth, 260, .95f); if (have) shake_hands(1, .8f); }
        break;
    case J_RUSH:
        if (cue(0, .05f)) { loud("sawrev", jk_point('s', 0, 0, .4f), 260, 1.05f); loud("jackyell", mouth, 220, .9f); }
        if (cue(1, .1f)) for (int i = 1; i < 7; i++) { V3 p = vadd(feet, vmul(way, i * (clampf(hdist(aim, feet) + 40, 60, 130) / 6))); zone(0, p, act_at + 1.1 + 2.3 * i / 6, .01f, 6, -9, none, M_BMARK); }
        if (t > .9f && t < 3.6f) { jk_saw_loop("sawcut", 2.18f, 1.05f); jk_edge(head, have, 's', -.1f, 1.6f, 5); if (have && t > 1.1f && hdist(head, shown) < 6.5f && head.y < shown.y + 24 && head.y > shown.y - 3) hurt_me(0, shown); beast_bit(M_BDUST, feet, vup(vmul(way, -14), 5), 1, 4, 7, 0); beast_bit(M_BSPARK, jk_point('s', 0, 0, 1.4f), vmul(rball(), 14), .7f, 1, .02f, 1); }
        break;
    case J_FRENZY:
        if (cue(0, .05f)) { loud("sawrev", jk_point('s', 0, 0, .4f), 220, 1.1f); }
        if (cue(1, .7f)) loud("jackyell", mouth, 200, 1.1f);
        for (int i = 0; i < 4; i++) if (cue(2 + i, .9f + i * .95f)) loud("launch", shown, 120, .9f);
        if (t > .8f && t < 4.8f) { jk_saw_loop("sawcut", 2.18f, 1.15f); jk_edge(head, have, 's', -.1f, 1.7f, 4.6f); if (f == 3) jk_edge(head, have, 'x', -.2f, 1.4f, 4.4f); if (rand() % 2) beast_bit(M_BSPARK, jk_point('s', 0, 0, rnd(.4f, 1.5f)), vmul(rball(), 10), .5f, .9f, .02f, 1); }
        break;
    case J_SPRAY: {
        V3 tip = jk_point('s', 0, 0, 1.5f);
        tip.y = gy;
        if (cue(0, .05f)) loud("sawrev", tip, 220, .9f);
        if (t > .7f && t < 3.4f) {
            jk_saw_loop("sawcut", 2.18f, .85f);
            jk_edge(head, have, 's', -.1f, 1.7f, 4.6f);
            for (int i = 0; i < 3; i++) air_add(&(Air){ AIR_CLOUD + rand() % 6, 0, tip, vup(vadd(vmul(way, rnd(14, 34)), vmul(rball(), 9)), rnd(6, 18)), 1.6f, 1.4f, 4, rnd(-1, 1), .7f, 14, 0x6A5A46E0 });
        }
        for (int i = 0; i < 9; i++) if (cue(1 + i, .8f + i * .28f)) for (int k = 0; k < 2; k++) {
            V3 to_ = around(low, k ? 3 : 0, k ? 22 : 9);
            to_.y = floor_at(to_, low.y);
            hazard(H_SHOT, k ? M_LUMP : M_BROCK, tip, to_, now, now + 1 + rr() * .35, 0, 7, 16, k ? (V3){ 2.2f, 2.2f, 2.2f } : (V3){ 4, 4, 4 }, M_BMARK, 0);
        }
        break; }
    case J_DROP:
        if (cue(0, .05f)) { loud("sawrev", jk_point('s', 0, 0, .4f), 240, 1.1f); zone(0, low, act_at + 2.15, .3f, 15, 12, none, M_BMARK); }
        if (cue(1, .9f)) { loud("jackyell", mouth, 240, 1); loud("launch", feet, 160, .6f); air_dust(from, 18); }
        if (cue(2, 2.15f)) {
            jk_impact(low, 30, "treecrash"); loud("quake", low, 260, 1.2f); jk_ring(low, 36, 1.25f, 4.5f);
            for (int b = 0; b < 6; b++) for (int k = 0; k < 7; k++) { V3 q = vadd(low, vmul(ahead(b * 60 + facing), 13 + k * 8)); float h = 8 + rr() * 5; zone(M_EARTHSPIKE, q, now + .15 + k * .09, .8f, 4.5f, h, (V3){ 9, h, 9 }, 0); }
        }
        if (t > 2.15f && t < 3.2f) { jk_saw_loop("sawcut", 2.18f, .9f); burst(M_BSPARK, jk_point('s', 0, 0, 1.4f), 2, 12, 1); }
        break;
    case J_WOBBLE:
        if (cue(0, 0)) { loud("jackpain", mouth, 160, 1); loud("treecrack", vup(feet, 2), 120, 1.2f); }
        if (cue(1, 3) || cue(2, 5.6f)) { loud("treecrack", vup(feet, 2), 120, 1); loud("jackhuh", mouth, 90, 1.1f); }
        break;
    case J_FELLED: {
        V3 end = vadd(feet, vmul(ahead(facing), 24));
        if (cue(0, .05f)) { loud("treecrack", vup(feet, 2), 160, .9f); loud("jackpain", mouth, 200, .8f); }
        if (cue(1, .4f)) zone(0, vadd(feet, vmul(ahead(yaw_of(way)), 14)), act_at + 1.45, .3f, 13, 9, none, M_BMARK);
        if (cue(2, 1.45f)) { jk_impact(vlerp(feet, end, .55f), 34, "treecrash"); loud("quake", feet, 260, 1.1f); jk_ring(vlerp(feet, end, .55f), 34, .8f, 3.5f); for (int i = 0; i < 6; i++) air_dust(vadd(vlerp(feet, end, i / 5.f), vmul(rball(), 5)), 13); }
        if (cue(3, 2.4f)) loud("jackpain", mouth, 120, .7f);
        if (cue(4, 7.6f)) loud("jackyell", mouth, 160, .9f);
        break; }
    case J_BURN:
        if (cue(0, 0)) { loud("ignite", vup(shown, 12), 300, .8f); loud("jackpain", mouth, 220, 1.1f); if (have) shake_hands(1, .5f); burst(M_BURST, vup(shown, 12), 16, 14, 4); }
        if (cue(1, 1.2f)) loud("jackrage", mouth, 400, 1.15f);
        if (cue(2, 5.4f)) loud("jackpain", mouth, 220, .9f);
        if (cue(3, 7.4f)) { jk_impact(vadd(feet, vmul(ahead(facing), 12)), 30, "treecrash"); }
        break;
    case J_INFERNO:
        if (cue(0, .1f)) loud("jackhuh", mouth, 160, .6f);
        if (cue(1, 2)) { loud("jackrage", mouth, 1000, .8f); loud("ignite", vup(shown, 12), 500, .6f); sfx_me("quake", 1); if (have) shake_hands(1, 1.5f); }
        if (cue(2, 2.6f)) { jk_ring(feet, 44, 1.8f, 0); for (int i = 0; i < 24; i++) air_flame(vadd(feet, vmul(ahead(i * 15), 12)), vup(vmul(ahead(i * 15), 26), 2), 6, 1.6f); }
        if (t > 2 && t < 5.5f) forest_shake(shown, 1.6f * (1 - smooth((t - 4.6f) / .8f)));
        if (cue(3, 5.6f)) { forest_shake(shown, 0); loud("sawrev", jk_point('s', 0, 0, .4f), 300, .9f); loud("tink", jk_point('x', 0, 0, 1), 120, .5f); }
        break;
    case J_CROSS: {                                          // the axe flies around him while he comes at you with the saw
        if (cue(0, .1f)) loud("jackyell", mouth, 220, 1);
        if (cue(1, .75f)) loud("launch", shown, 140, .8f);
        if (t > .8f && t < 6.3f) {
            float k = clamp01((t - .8f) / 1.4f) * clamp01((6.3f - t) / 1), a = t * 175, wide_ = 10 + 34 * smooth(k);
            V3 p = vadd(vup(feet, 9 + 5 * sinf(t * 2.1f)), vmul(ahead(a), wide_));
            jk_axe_at(p, qmul(qturn(0, a + 90, 78), qturn((float)fmod(t * 1150, 360), 0, 0)));
            if (now > jk_loop + 0) { }
            if (now > next_dust) { next_dust = now + .75; sfx("axespin", p, 1, 90, 1.1f); }
            if (have && vdist(head, p) < 7.5f) hurt_me(0, p);
            air_flame(p, (V3){ 0, 1, 0 }, 3.4f, .6f);
            jk_edge(head, have, 's', -.1f, 1.7f, 4.6f);
        }
        if (cue(2, 6.3f)) { loud("slam", shown, 90, 1.3f); drop(&jk_axe); }
        break; }
    case J_WAVES:                                            // the saw through the ground, three times: rings of fire
        if (cue(0, .05f)) loud("sawrev", shown, 240, .85f);
        for (int i = 0; i < 3; i++) if (cue(1 + i, 1 + i * 1.05f)) { jk_impact(vadd(feet, vmul(way, 10)), 18, "slam"); loud("ignite", feet, 220, 1); hazard(H_RING, 0, feet, feet, now, now, now + 2.6, 27, 3.4f, none, 0, 0); }
        for (int i = 0; i < 3; i++) { float q = t - 1 - i * 1.05f; if (q > 0 && q < 2.6f) for (int k = 0; k < 5; k++) { float a = rnd(0, 360); air_flame(vadd(vup(feet, .8f), vmul(ahead(a), q * 27)), vmul(ahead(a), 20), 3.6f, .5f); } }
        break;
    case J_RAIN:
        if (cue(0, .05f)) loud("jackhuh", mouth, 140, .7f);
        if (cue(1, .9f)) {
            jk_impact(feet, 26, "treecrash"); loud("jackyell", mouth, 260, .8f); forest_shake(shown, 2);
            for (int i = 0; i < 26; i++) { V3 p = around(low, i < 3 ? 0 : 6, i < 3 ? 6 : 58); p.y = floor_at(p, low.y); double w = now + 1.1 + i * .1; hazard(H_SHOT, M_FIREBALL, vup(vadd(p, (V3){ rr() * 12 - 6, 0, rr() * 12 - 6 }), 62), p, w - 1, w, 0, 6.5f, 0, (V3){ 5, 5, 5 }, M_BMARK, 0); }
        }
        if (cue(2, 2.2f)) forest_shake(shown, 0);
        break;
    case J_CRUSHED:
        if (cue(0, 0)) { loud("jackpain", mouth, 260, .8f); jk_impact(feet, 26, "slam"); burst(M_BURST, vup(shown, 10), 14, 16, 4); }
        if (cue(1, 2.2f)) loud(health[0] >= jk_need() ? "jackrage" : "jackyell", mouth, 300, health[0] >= jk_need() ? .65f : .85f);
        break;
    }
}

/// Everyone, every frame, also while he dies: the fire on him.
static void jk_flames(int n) { for (int i = 0; i < n; i++) { static const char on_[] = "bbbhlruv1234"; char g = on_[rand() % 12]; air_flame(jk_point(g, rnd(-.22f, .22f), rnd(-.35f, .25f), rnd(-.25f, .25f)), (V3){ rnd(-2, 2), rnd(5, 10), rnd(-2, 2) }, rnd(2.6f, 5), rnd(.5f, .9f)); } }
static void jack_dying(void) { if (jk_puller || 1) { double now = now_s(); if (now > jk_next_flame) { jk_next_flame = now + (quality() < 2 ? .1 : .05); jk_flames(2); } if (now > jk_fire_loop) { jk_fire_loop = now + 3.9; loud("woodfire", vup(shown, 6), 90, 1); } } }

static void jack_tick(void)
{
    double now = now_s();
    float dt = clampf((float)(now - jk_told), .001f, .05f), t = act >= 0 ? (float)(now - act_at) : 0;
    int f = jk_phase();
    V3 head = { 0, 0, 0 }, l, r;
    int have = my_head(&head, 0);
    // what he carries now
    int axe = act == A_ARRIVE ? t > 9 : f == 1 ? 1 : f == 2 ? act == J_RAGE && t < 5.3f : act != J_INFERNO || t > 5.4f, saw = f == 3 || (f == 2 && (act != J_RAGE || t > 5.6f));
    if (il2_alive(il2_held(jk_axe))) axe = 0;
    const char *groups = "xs56ABC";
    int is[7] = { axe, saw, f == 1 && health[0] > 0 && act != A_ARRIVE, f == 1 && health[1] > 0 && act != A_ARRIVE, f != 2 || health[0] > 0, f != 2 || health[1] > 0, f != 2 || health[2] > 0 };
    if (f == 3 || act == J_BURN) is[4] = is[5] = is[6] = 0;
    for (int i = 0; i < 7; i++) { const char *q = strchr(K->groups, groups[i]); void *o = q ? il2_held(part[q - K->groups]) : 0; if (il2_alive(o)) go_show(o, is[i]); }
    for (int i = 0; i < 3 && f == 2; i++) {                  // a can burst open
        int full = health[i] > 0;
        if (had[i] && !full && act != J_RAGE) { V3 c = jk_can(i); loud("break", c, 90, .7f); loud("sizzle", c, 80, .7f); burst(M_BGOO, c, 10, 9, 1.6f); burst(M_BROCK, c, 6, 12, .8f); }
        had[i] = full;
        if (!full && now > jk_next_drip) { jk_next_drip = now + .07; V3 c = vadd(vup(shown, rnd(6, 19)), vmul(rball(), 4)); air_add(&(Air){ AIR_SLIME, 0, c, (V3){ rnd(-1, 1), -2, rnd(-1, 1) }, 1.1f, .9f, .5f, 0, .1f, 14, 0xC87A20F0 }); }
    }
    if (f != 2) for (int i = 0; i < 3; i++) had[i] = 1;
    if (f == 1 && act != A_ARRIVE) for (int i = 0; i < 2; i++) if (health[i] > 0 && rand() % 9 == 0) air_add(&(Air){ AIR_GLOW, 1, spot_at_(i), (V3){ 0, 1.5f, 0 }, .7f, 4, 2, 0, .5f, 0, 0xFF9A3050 });
    // fire: on him, and in phase 3 everywhere
    int burning = act == J_BURN || f == 3, forest_burns = f == 3 && (act != J_INFERNO || t > 2.2f);
    sky_burn(forest_burns ? 1 : 0);
    if (burning && now > jk_next_flame) { jk_next_flame = now + (quality() < 2 ? .12 : .055); jk_flames(act == J_BURN ? 3 : 1); if (rand() % 3 == 0) air_smoke(vup(shown, 22), (V3){ 0, 8, 0 }, 10, 2.6f, 0x26222090); }
    if (burning && now > jk_fire_loop) { jk_fire_loop = now + 3.95; loud("woodfire", vup(shown, 8), 110, 1); if (forest_burns && have) sfx("woodfire", vadd(head, (V3){ rnd(-20, 20), 4, rnd(-20, 20) }), .8f, 40, .8f); }
    if (forest_burns && have) for (int i = 0; i < (quality() < 2 ? 1 : 3); i++) {      // the trunks around you burn, and embers fly
        int k = forest_tree_any(head, 120);
        float thick;
        if (k < 0) break;
        V3 foot = forest_tree(k, &thick, 0), side = vunit((V3){ head.x - foot.x, 0, head.z - foot.z }), p = vadd(foot, vmul(qrot(qturn(0, rnd(-70, 70), 0), side), thick * .95f));
        p.y += rnd(0, 34);
        air_flame(p, (V3){ 0, rnd(6, 11), 0 }, rnd(3.5f, 7.5f), rnd(.7f, 1.2f));
        if (rand() % 2) air_add(&(Air){ AIR_STAR, 1, vadd(head, (V3){ rnd(-22, 22), rnd(-6, 12), rnd(-22, 22) }), (V3){ rnd(-4, 4), rnd(1, 6), rnd(-4, 4) }, 2.4f, .22f, .05f, 4, .1f, -.6f, 0xFFA040FF });
    }
    // the trees he has notched: a glowing ring around each
    int pull = -1;
    float hold_for = 1.3f;
    for (int i = 0; i < 3; i++) {
        int k = f == 3 && act != J_INFERNO ? jk_lean[i] : -1;
        if (k < 0 || !forest_tree_stands(k)) { if (jk_band[i]) drop(&jk_band[i]); continue; }
        float thick;
        V3 foot = forest_tree(k, &thick, 0);
        if (!il2_alive(il2_held(jk_band[i]))) { il2_drop(jk_band[i]); void *o = simple_thing(M_JNOTCH); jk_band[i] = o ? il2_hold(o) : 0; }
        void *tr = go_transform(il2_held(jk_band[i]));
        float s = thick * (1.08f + .06f * sinf((float)fmod(now, 100) * 6 + i));
        if (tr) { game_place(tr, vup(foot, 9), qturn(0, (float)fmod(now * 40, 360), 0)); game_scale(tr, (V3){ s, s, s }); }
        if (rand() % 4 == 0) air_add(&(Air){ AIR_GLOW, 1, vadd(vup(foot, 9), vmul(ahead(rnd(0, 360)), thick)), (V3){ 0, 3, 0 }, .8f, 5, 2, 0, .5f, 0, 0xFFA03070 });
        if (hooks_at(&l, &r) && hdist(l, foot) < thick + 4 && hdist(r, foot) < thick + 4) pull = 500 + i;
    }
    if (act == J_WOBBLE && t < 8.7f && have && hooks_at(&l, &r)) {
        int in_l = hdist(l, shown) < 9 && l.y > gy - 2 && l.y < gy + 29, in_r = hdist(r, shown) < 9 && r.y > gy - 2 && r.y < gy + 29;
        if (in_l && in_r) { if (hdist(head, shown) > 7) { pull = 300; hold_for = .8f; } else word("Further away! You can't pull from here"); }
        else if (in_l || in_r) word("BOTH hooks into him");
    }
    static int pulling = -1;
    static float held_;
    if (pull != pulling) { if (pull < 0 && held_ > .3f) tell("Your hooks came loose: hold on with both"); pulling = pull; held_ = 0; if (pull >= 0) sfx_me("tink", .6f); }
    if (pull >= 0 && held_ >= 0) {
        held_ += dt;
        shake_hands(.4f + .5f * clamp01(held_ / hold_for), .1f);
        static double said, strain_;
        if (now > strain_) { strain_ = now + 1.4; sfx_me("strain", .9f); }
        if (now > said) { said = now + .3; tell(pull == 300 ? "He tips over... %d%%" : "The tree gives way... %d%%", (int)(clamp01(held_ / hold_for) * 100)); if (pull >= 500) forest_tree_lean(jk_lean[pull - 500], yaw_of(vsub(shown, forest_tree(jk_lean[pull - 500], 0, 0))), held_ * 3); }
        if (held_ > hold_for) { say_hit(pull, 1); held_ = -1; }
    }
    jk_fells_tick(head, have);
    jk_rolls_tick(head, have, dt);
    for (int i = 0; i < 6; i++) if (stuck_[i].go && now > stuck_[i].until) { void *tr = go_transform(il2_held(stuck_[i].go)); if (tr) air_dust(game_pos(tr), 9); drop(&stuck_[i].go); }
    jk_told = now;
}

static int jack_message(int from, int host, void **d, int n)
{
    (void)from;
    if (il2_text_is(d[0], "beastfall")) { if (host && !am_host && n > 3 && il2_is(d[1], "Int32") && il2_is(d[2], "Single") && il2_is(d[3], "Int32") && isfinite(UNBOX(d[2], float))) jk_fell(UNBOX(d[1], int32_t), fmodf(UNBOX(d[2], float), 360), UNBOX(d[3], int32_t)); return 1; }
    if (il2_text_is(d[0], "beastjack")) {
        if (!host || am_host || n < 2 || !il2_is(d[1], "Int32[]") || il2_count(d[1]) < 3 || !on || kind != B_JACK) return 1;
        const int32_t *l = (const int32_t *)il2_items(d[1]);
        for (int i = 0; i < 3; i++) jk_lean[i] = forest_tree_stands(l[i]) ? l[i] : -1;
        for (int i = 3; i < il2_count(d[1]) && i < 160; i++) forest_tree_fell(l[i], 1);
        return 1;
    }
    return 0;
}

static void jack_limbs(float t, float w, float *sl, float *sr, float *el, float *er, float *zl, float *zr, float *hl, float *hr, float *kl, float *kr, float *pitch, float *roll, float *lift, float *head)
{
    int f = jk_phase();
    float axe = 0, axe_z = 0, saw = 62, saw_y = -8, s = sinf(stride), going = clamp01(moved / 4);
    if (dying) {                                             // he lies where he fell
        *pitch = 87; *lift = .22f; *sl = -150; *sr = -165; *zl = -24; *zr = 20; *el = *er = -14; *hl = 6; *hr = -4; *kl = *kr = 8; *head = 10;
        turn('x', 86, 0, 0); turn('s', 88, 0, 0);
        return;
    }
    if (f >= 2 && act != J_RAGE && act != J_BURN) {          // the saw in front of him; in the last phase the axe in the other hand
        *sl = -26 + 6 * s * going; *el = -62; *zl = 14;
        if (f == 2) { *sr = -44; *er = -54; *zr = -28; } else { *sr = -34 - 20 * s * going; *er = -22; *zr = 12; }
        *pitch = 7 * going + 3;
    } else if (f == 1) { *sr = -18 + 14 * s * going; *er = -20; axe = -10; *pitch = 6 * going; }
    if (going > .5f && moved > 24) { *hl *= 1.5f; *hr *= 1.5f; *pitch += 10; }
#define UP(a, b) smooth((t - (a)) / ((b) - (a)))
#define PULSE(a, b, c, d) (UP(a, b) * (1 - UP(c, d)))
    switch (act) {
    case A_ARRIVE: {
        float sit = 1 - UP(3.6f, 5.4f), reach_ = PULSE(8, 8.8f, 9.2f, 9.8f), duck = PULSE(11.4f, 12, 13, 13.6f), nod = 4 * sinf(w * .28f);
        if (t < 5.6f) { *lift = -.86f * sit; *hr = -92 * sit; *hl = -86 * sit; *kr = 62 * sit; *kl = 54 * sit; *sl = *sr = -26 * sit; *el = *er = -50 * sit; *zl = 8; *zr = -8; *pitch = 14 * sit + (t < 3.6f ? nod * .4f : 0) + 16 * PULSE(3.8f, 4.4f, 4.8f, 5.5f); *head = (t < 3.6f ? 30 + nod : 10 * sit); }
        else { *sr = -18 - 92 * reach_; *er = -20 + 10 * reach_; *pitch = 26 * duck + 6 * going; *head = -14 * duck; }
        break; }
    case A_ROAR: case A_HURT: {
        float look = PULSE(.1f, .5f, .8f, 1.1f), k = PULSE(1, 1.25f, 2.1f, 2.6f), shiver = k * 2 * sinf(t * 41);
        *sr = -30 - 40 * k; *sl = -10 - 40 * k; *zl = -36 * k; *zr = 36 * k; *el = *er = -40 * k - 10; *pitch = -4 * look + 16 * k + shiver; *head = -6 * look - 18 * k + shiver;
        break; }
    case J_CHOP: case J_SPEAR: case J_LOGS: {
        float beat = act == J_CHOP ? .85f : .55f, first = act == J_CHOP ? .62f : .5f;
        int n = act == J_CHOP ? 4 : 2;
        float q = t - first + beat * .8f, end = first + (n - 1) * beat + .3f;
        if (t < end) {
            float k = q < 0 ? 0 : fmodf(q, beat) / beat, up = k < .72f ? smooth(k / .5f) : 1 - clamp01((k - .72f) / .08f);      // up slowly, down like lightning
            *sr = -24 - 132 * up; *er = -14 - 34 * up; *sl = -30 - 112 * up; *el = -26 - 34 * up; *zr = -14 - 6 * up; *zl = 22 + 6 * up; *pitch = 24 - 36 * up; *roll = -7 * up; *hr = -16; *hl = 18; *kr = 12; *kl = 6; *head = -8 * up;
        } else if (act == J_SPEAR) {
            float lift_ = UP(1.6f, 2.5f), thrown = clamp01((t - 3.26f) / .1f) * (1 - UP(3.9f, 4.6f)), hold = lift_ * (t < 3.26f);
            *sr = -166 * hold - 50 * thrown - 20 * (1 - hold); *er = -26 * hold - 8; *zr = 14 * hold; *sl = -64 * hold + 30 * thrown; *el = -20; *zl = -22 * hold; *pitch = -15 * hold + 30 * thrown; *hr = 22 * hold - 26 * thrown; *hl = -24 * hold + 26 * thrown; *kl = 14; *head = -8 * hold;
        } else { float k = PULSE(1.6f, 1.75f, 2, 2.6f); *hr = -62 * k; *kr = 26 * k; *pitch = -12 * k; *sl = *sr = -30; }      // a kick sends the logs off
        break; }
    case J_THROW: {
        float wind = UP(.1f, 1.1f) * (t < 1.42f), out = clamp01((t - 1.42f) / .09f) * (1 - UP(2.1f, 2.8f)), far_ = vdist(aim, shown), home_ = 1.5f + clampf(far_ / 85, .7f, 1.7f) + .8f + clampf(far_ / 95, .7f, 1.5f), ready = PULSE(home_ - .5f, home_ - .1f, home_, home_ + .4f);
        *sr = -172 * wind - 46 * out - 100 * ready - 10; *er = -52 * wind - 6; *zr = -6 * wind + 10 * ready; *sl = -64 * wind + 34 * out; *zl = -20 * wind; *el = -16; *pitch = -20 * wind + 30 * out - 6 * ready; *roll = 9 * wind; *hl = -34 * wind + 24 * out; *kl = 20 * wind; *hr = 24 * wind - 24 * out; *head = -6 * wind; axe = -40 * wind;
        break; }
    case J_SPIN: { float k = PULSE(.3f, .8f, 3.6f, 4.1f); *sr = -78 * k; *zr = 62 * k; *er = -8; *sl = -30 * k; *zl = -62 * k; *pitch = 12 * k; axe = 85 * k; *kl = *kr = 16 * k; *hl = *hr = -12 * k; break; }
    case J_SPLIT: { float up = UP(.1f, .95f) * (t < 1.08f), down = clamp01((t - 1.08f) / .12f) * (1 - UP(2.3f, 2.9f)); *sr = -170 * up - 44 * down; *er = -44 * up; *sl = -160 * up - 48 * down; *el = -52 * up - 10 * down; *zl = 14; *zr = -10; *pitch = -24 * up + 46 * down; *lift = .14f * up - .1f * down; *kl = *kr = 30 * down; *hl = *hr = -26 * down; axe = 10 * down; break; }
    case J_RAGE: {
        float bent = PULSE(0, .5f, .8f, 1.1f), k = PULSE(.9f, 1.4f, 4.8f, 5.3f), sh = k * 2.2f * sinf(t * 39), cord = t > 5.8f && t < 7.7f ? fmaxf(0, sinf((t - 5.8f) / .75f * 2 * PI - 1.4f)) : 0, hold = UP(5.5f, 5.9f);
        *pitch = 30 * bent - 18 * k + sh + 12 * hold * (t < 7.8f); *head = 20 * bent - 34 * k + sh; *sl = -40 * k - 28 * hold; *sr = -40 * k - (30 + 20 * cord) * hold; *zl = -62 * k + 12 * hold; *zr = 62 * k + 16 * cord; *el = -26 * k - 66 * hold; *er = -26 * k - (40 + 62 * cord) * hold; *roll = sh * .5f;
        if (t > 7.9f) { *sl = -100; *el = -30; *sr = -60; *er = -50; *zr = -20; *head = -20; *pitch = -8; saw = 40; }
        break; }
    case J_RUSH: { float k = PULSE(.2f, .8f, 3.5f, 4.2f); *pitch = 26 * k; *sl = -52 * k - 20; *el = -34; *zl = 10; if (f == 2) { *sr = -60 * k - 10; *er = -42; *zr = -28; } else { *sr = -140 * k; *er = -20; } *head = -20 * k; saw = 66; break; }
    case J_KICK: {
        float cut = PULSE(0, .3f, 1.3f, 1.5f), wind = PULSE(1.4f, 1.7f, 1.85f, 1.93f), kick = clamp01((t - 1.88f) / .08f) * (1 - UP(2.3f, 2.8f));
        *sl = -46 * cut - 20; *el = -30; *zl = 10; *pitch = 18 * cut + 8 * wind - 20 * kick; *hr = 42 * wind - 88 * kick; *kr = 60 * wind + 8 * kick; *hl = 6; *sr = -30 + 40 * kick; saw = 60; saw_y = 20 * sinf(t * 30) * cut * .1f - 8;
        break; }
    case J_FRENZY: {
        float q = (t - .9f) / .95f, on_ = PULSE(.4f, .9f, 4.6f, 5.1f), swing = t > .9f ? cosf(q * PI) : 1;       // from one side to the other; every second one is high
        int low_ = (int)fmaxf(0, floorf(q)) % 2 == 0;
        *zl = (-20 + 58 * swing) * on_; *sl = (low_ ? -44 : -104) * on_ - 10; *el = -14; *pitch = (low_ ? 24 : 4) * on_; *roll = -14 * swing * on_; saw = low_ ? 50 : 84; saw_y = -26 * swing * on_; *head = -10;
        if (f == 2) { *sr = *sl * .8f; *er = -40; *zr = (-10 + 30 * swing) * on_; } else { *sr = (low_ ? -110 : -50) * on_; *zr = (20 - 58 * swing) * on_; axe = 85 * on_; }
        *hl = 12 * swing; *hr = -12 * swing;
        break; }
    case J_SPRAY: { float k = PULSE(.1f, .7f, 3.4f, 3.9f); *pitch = 34 * k + 1.5f * k * sinf(t * 47); *sl = -38 * k - 10; *el = -20; *sr = -50 * k; *er = -34; *zr = f == 2 ? -26 * k : 10; saw = 108; *kl = *kr = 22 * k; *hl = *hr = -20 * k; *lift = -.06f * k; *head = -18 * k; break; }
    case J_DROP: { float crouch = PULSE(.1f, .7f, .85f, 1), air = PULSE(.9f, 1.2f, 2, 2.15f), land = clamp01((t - 2.12f) / .06f) * (1 - UP(3, 3.7f)); *sl = -165 * air - 50 * land - 20; *sr = (f == 2 ? -150 : -165) * air - 50 * land; *zr = f == 2 ? -20 : 8; *el = *er = -20; *pitch = 20 * crouch - 14 * air + 44 * land; *hl = *hr = -46 * crouch - 60 * air - 44 * land; *kl = *kr = 74 * crouch + 90 * air + 64 * land; *lift = -.2f * crouch - .24f * land; saw = 60 + 40 * land; break; }
    case J_WOBBLE: { float a = 1 - .3f * clamp01(t / 9); *roll = 13 * a * sinf(t * 2.3f); *pitch = 9 * a * sinf(t * 1.7f + 1); *sl = -30 + 60 * sinf(t * 5); *sr = -30 - 60 * sinf(t * 5); *zl = -78; *zr = 78; *el = *er = -14; *hl = 26 * sinf(t * 2.3f); *hr = -26 * sinf(t * 2.3f); *kl = 24 * fmaxf(0, sinf(t * 2.3f)); *kr = 24 * fmaxf(0, -sinf(t * 2.3f)); *head = 12 * sinf(t * 3.1f); axe = 30 * sinf(t * 4); break; }
    case J_FELLED: { float k = clamp01(t / 1.45f), down = t < 1.45f ? k * k * k : 1 - UP(7.2f, 8.6f), hop = t > 1.45f && t < 2.2f ? sinf((t - 1.45f) / .75f * PI) * .08f : 0; *pitch = 87 * down; *lift = .2f * down + hop; *sl = -150 * down; *sr = -162 * down; *zl = -30 * down; *zr = 26 * down; axe = 86 * down; *el = *er = -12; *hl = 6; *hr = -6; *kl = t > 1.45f && t < 7 ? 20 * fmaxf(0, sinf(t * 3)) : 0; *kr = t > 1.45f && t < 7 ? 20 * fmaxf(0, -sinf(t * 3)) : 0; *head = 12 * down; break; }
    case J_BURN: {
        float run = PULSE(.6f, 1, 5.8f, 6.3f), knee = PULSE(5.9f, 6.5f, 7, 7.4f), down = clamp01((t - 6.9f) / .5f); down *= down;
        *sl = -120 * run + 50 * run * sinf(t * 17) - 40 * knee; *sr = -120 * run - 50 * run * sinf(t * 15) - 40 * knee; *zl = -34 * run; *zr = 34 * run; *el = *er = -40 * run - 60 * knee; *pitch = 10 * run + 12 * knee * (1 - down) + 87 * down; *head = -26 * run + 20 * knee; *hl = *hl * run - 20 * knee * (1 - down); *hr = *hr * run - 20 * knee * (1 - down); *kl = *kr = 96 * knee * (1 - down) + 12 * run; *lift = -.42f * knee * (1 - down) + .22f * down; *roll = 7 * run * sinf(t * 9);
        if (down > .5f) { *sl = -150; *sr = -165; *zl = -24; *zr = 20; *el = *er = -14; axe = 86; saw = 88; }
        break; }
    case J_INFERNO: { float down = 1 - UP(.6f, 2), k = PULSE(2, 2.5f, 4.9f, 5.4f), sh = k * 2.4f * sinf(t * 37); *pitch = 87 * down - 18 * k + sh; *lift = .2f * down; axe = 86 * down; saw = 62 + 26 * down; *sl = -150 * down - 60 * k; *sr = -165 * down - 60 * k; *zl = -24 * down - 64 * k; *zr = 20 * down + 64 * k; *el = *er = -30 * k - 14; *head = -34 * k + sh; if (t > 5.4f) { *sl = -100; *el = -20; *sr = -150; *er = -20; *zr = 26; *zl = -26; saw = 40; } break; }
    case J_CROSS: { float k = PULSE(.7f, 1, 6.2f, 6.8f); *sr = -160 * PULSE(0, .5f, .68f, .8f) - 60 * k; *zr = 50 * k; *er = -10; *sl = -60 * k - 20 + 26 * sinf(t * 5) * k; *el = -26; *zl = (-10 + 34 * sinf(t * 3.3f)) * k; *pitch = 12 * k; saw = 60; saw_y = 26 * sinf(t * 3.3f) * k; break; }
    case J_WAVES: { float q = fmodf(fmaxf(t - .1f, 0), 1.05f) / 1.05f, on_ = t < 3.6f, up = on_ * smooth(q / .6f) * (q < .8f), down = on_ * clamp01((q - .8f) / .1f); *sl = -140 * up - 50 * down - 20; *sr = -150 * up - 50 * down - 20; *el = *er = -26; *pitch = -12 * up + 36 * down; *zr = 14; *zl = -10; *kl = *kr = 24 * down; saw = 60 + 40 * down; break; }
    case J_RAIN: { float up = UP(0, .7f) * (t < .85f), down = clamp01((t - .82f) / .08f) * (1 - UP(1.3f, 1.8f)), k = PULSE(1.5f, 1.9f, 3.6f, 4.2f); *hr = -80 * up; *kr = 80 * up; *pitch = -8 * up + 14 * down - 10 * k; *sl = -120 * k - 20; *sr = -150 * k - 20; *zl = -34 * k; *zr = 34 * k; *head = -30 * k; break; }
    case J_CRUSHED: { int last = health[0] >= jk_need(); float down = clamp01(t / .3f) * (last ? 1 : 1 - UP(3, 4.3f)); *pitch = 87 * down; *lift = .2f * down; axe = 86 * down; saw = 62 + 26 * down; *sl = -150 * down; *sr = -165 * down; *zl = -24 * down; *zr = 20 * down; *kl = 16 * fmaxf(0, sinf(t * 5)) * down; *kr = 16 * fmaxf(0, -sinf(t * 5)) * down; *head = 10 * down; break; }
    }
#undef UP
#undef PULSE
    turn('x', axe, 0, axe_z);
    turn('s', saw, saw_y, 0);
}

/// For the host's button: on to the next part of the fight.
static void jack_weaken(void)
{
    int f = jk_phase();
    if (f == 1) { health[CORE] = most(CORE) / 2; health[0] = health[1] = 0; last_act = J_FELLED; act = -1; }
    else if (f == 2) { health[0] = health[1] = health[2] = 0; health[CORE] = 1; }
    else { health[0] = jk_need() - 1; health[CORE] = most(CORE) / jk_need(); }
    send_state(1);
}
