// The Wall Ripper: only in Shiganshina.
// 1. It walks up to the back wall from outside and tears it in two. It roars: every house flies away. Most heap up against the walls,
//    some pile up into ten towers of rubble in the town.
// 2. It stays outside and sends its own titans in through the hole (the Wallborn: cut their glowing nape). Kill enough of them.
// 3. Then it is angry: a roar that shakes the whole map, and it comes in. Now it can be beaten.
// It wears four slabs of the wall: both shoulders, chest and back. Blades bounce off them. Put ONE hook into a slab and the OTHER into a
// tower of rubble, and hold on: the slab is torn off and flies to the tower. Under it is a wound, and only wounds can be cut.
// health[0..3]: 1 = that slab is on. A wound stays open for a while, then it slams a new piece of the wall on it. At three quarters, half and
// a quarter of its health the quake comes again, all four slabs are back, and more Wallborn come in.
// Its attacks. A_1: pieces of the wall, or rocks from the sky. A_2: a stamp, or three rings that run over the ground. A_3: its claws, or
// fire from its chest. A_4: it leaps to one of the bridges of the map, tears it out, jumps and throws it down (when all three are gone:
// a keep out of the ground), or it runs you down. A_5: it slams its hands down, and spikes of rock
// shoot out of the ground. A_6: the quake. Which of the two it is: by the number of the act, so everyone sees the same.
#define RIP_HOLD 2.2f                                        // how long the two hooks have to stay where they are
#define RIP_WOUND 18.                                        // how long a wound stays open
#define RIP_WALK 4.f                                         // it walks up to the wall from outside
#define RIP_TEAR 7.f                                         // the wall starts to move
#define RIP_OPEN 11.f                                        // and is open
#define RIP_IN 14.5f                                         // it roars through the hole: the houses fly
#define RIP_OUT -500.f                                       // where it stands while it waits outside
#define HORDE 12
#define ALT (seq & 1)
static const char *const slab_names[4] = { "right shoulder", "left shoulder", "chest", "back" };
typedef struct { int id, type, hp, state; float x, z, yaw; double next, until; } Wb;       // what the host knows. type 1 = a brute. state 1 = it strikes
typedef struct { int id, type, hp; float x, z, yaw, sx, sz, syaw, walk; double seen, strike, cut, step; uint32_t go, part[10]; } WbView;
static Wb wb[HORDE];
static WbView wv[HORDE];
static const char wb_groups[] = "bhlurv1324";
static int rip_latch = -1, rip_tower_ = -1, rip_regrown, rip_stage, rip_kills, rip_need = 8, rip_next_id = 1, rip_born;
static float rip_hold;
static double rip_next_spawn, rip_said, rip_back[4], rip_next_send, rip_next_throw, rip_heard, rip_growl, rip_strain;
static uint32_t rip_prop;
static V3 rip_was, rip_from, rip_end, rip_stand, rip_flung;
static int rip_pick = -1, rip_planned = -1;
int test_ripper_anywhere;                                    // for the tests: also where there is no Shiganshina

static void quake_wave(V3 p, int n, float speed, float size);
static void shake_hands(float much, float time);
static int slabs_on(void) { int n = 0; for (int i = 0; i < 4; i++) n += health[i] > 0; return n; }
static float wb_size(int id, int type) { return type ? 6.6f + (id * 53 % 8) * .1f : 4.6f + (id * 37 % 10) * .1f; }
static int horde_alive(void) { int n = 0; for (int i = 0; i < HORDE; i++) n += wb[i].id > 0; return n; }
static const char *ripper_status(void)
{
    static char s[190];
    int p = (int)(health[CORE] * 100ll / (most(CORE) > 0 ? most(CORE) : 1)), on_ = slabs_on();
    if (act == A_ARRIVE) return "Wall Ripper: it is tearing the back wall apart!";
    if (rip_stage < 2) snprintf(s, sizeof s, "Wall Ripper: it waits outside and sends its titans in. Cut their glowing napes: %d of %d", rip_kills < rip_need ? rip_kills : rip_need, rip_need);
    else if (on_ == 4) snprintf(s, sizeof s, "Wall Ripper: %d%% left. One hook into a slab on it, the other into a tower of rubble, and hold on: the slab tears off", p);
    else snprintf(s, sizeof s, "Wall Ripper: %d%% left. %d wound%s open: cut %s! %d slab%s still on it", p, 4 - on_, on_ == 3 ? " is" : "s are", on_ == 3 ? "it" : "them", on_, on_ == 1 ? " is" : "s are");
    return s;
}
static void wb_gone(WbView *v) { for (int k = 0; k < 10; k++) { il2_drop(v->part[k]); v->part[k] = 0; } drop(&v->go); v->id = 0; }
static void ripper_gone(void) { for (int i = 0; i < HORDE; i++) { if (wv[i].id) wb_gone(&wv[i]); wb[i].id = 0; } drop(&rip_prop); }
static void ripper_start(void)
{
    ripper_gone();
    rip_latch = rip_tower_ = -1; rip_hold = 0; rip_regrown = rip_stage = rip_kills = 0; rip_need = 8; rip_next_spawn = rip_next_throw = 0;
    for (int i = 0; i < 4; i++) rip_back[i] = 0;
}

// ---- the Wallborn: its own titans ----

/// Host: one more comes in through the hole.
static void horde_spawn(void)
{
    for (int i = 0; i < HORDE; i++) {
        if (wb[i].id) continue;
        int id = rip_next_id++;
        if (rip_next_id > 90000) rip_next_id = 1;
        wb[i] = (Wb){ id, rip_born++ % 4 == 3, 0, 0, rnd(-26, 26), -456, 0, now_s() + 2, 0 };
        wb[i].hp = wb[i].type ? 2400 : 600;
        return;
    }
}

/// Everyone: this one strikes at that place.
static void horde_strike(int id, V3 p)
{
    V3 none = { 1, 1, 1 };
    for (int i = 0; i < HORDE; i++) {
        WbView *v = &wv[i];
        if (v->id != id) continue;
        v->strike = now_s();
        zone(0, p, now_s() + 1.1, .35f, v->type ? 11 : 8, 3 * wb_size(id, v->type) + 4, none, M_BMARK);
        sfx("hordegrowl", (V3){ v->sx, home.y + 2.5f * wb_size(id, v->type), v->sz }, 1, 60, v->type ? .8f : 1.1f);
    }
}

static void horde_take(const float *f, int n)
{
    for (int i = 0; i < HORDE; i++) {
        WbView *v = &wv[i];
        int found = 0;
        for (int k = 0; k < n; k += 6) if ((int)f[k] == v->id) found = 1;
        if (v->id && !found) v->hp = 0;                      // it is not on the list any more: someone cut it down
    }
    for (int k = 0; k < n; k += 6) {
        WbView *v = 0;
        if (!isfinite(f[k + 2]) || !isfinite(f[k + 3]) || !isfinite(f[k + 4]) || f[k] < 1) continue;
        for (int i = 0; i < HORDE; i++) if (wv[i].id == (int)f[k]) v = &wv[i];
        if (!v) for (int i = 0; i < HORDE && !v; i++) if (!wv[i].id) { v = &wv[i]; memset(v, 0, sizeof *v); v->id = (int)f[k]; v->sx = f[k + 2]; v->sz = f[k + 3]; v->syaw = f[k + 4]; }
        if (!v) continue;
        v->type = f[k + 1] > .5f; v->x = f[k + 2]; v->z = f[k + 3]; v->yaw = f[k + 4]; v->hp = (int)f[k + 5]; v->seen = now_s();
    }
}

static void horde_send(void)
{
    float f[HORDE * 6];
    int n = 0;
    for (int i = 0; i < HORDE; i++) if (wb[i].id) { Wb *h = &wb[i]; f[n++] = (float)h->id; f[n++] = (float)h->type; f[n++] = h->x; f[n++] = h->z; f[n++] = h->yaw; f[n++] = (float)h->hp; }
    rip_next_send = now_s() + .2;
    net_msg(0, 0, "beastrip", "iiiF", rip_stage, rip_kills, rip_need, f, n);
    rip_heard = now_s();
    horde_take(f, n);
}

/// Host: they walk to the players and strike.
static void horde_host(float dt)
{
    double now = now_s();
    int players = 0, alive = horde_alive();
    for (int i = 0; i < people_n; i++) players += people[i].has_mod && people[i].seen && !in_arena(people[i].head);
    for (int i = 0; i < HORDE; i++) {
        Wb *h = &wb[i];
        if (!h->id) continue;
        float size = wb_size(h->id, h->type), near = 1e9f, reach = h->type ? 13 : 9;
        V3 T = { 0, home.y, -300 };
        int has = 0;
        for (int k = 0; k < people_n; k++) {
            Person *p = &people[k];
            float d = hypotf(p->head.x - h->x, p->head.z - h->z);
            if (!p->has_mod || !p->seen || in_arena(p->head) || d > near) continue;
            near = d; T = p->head; has = 1;
        }
        if (h->state == 1) { if (now > h->until) h->state = 0; continue; }
        V3 to = T;
        if (h->z < -428) to = (V3){ h->x, 0, -420 };         // first through the hole
        float d = hypotf(to.x - h->x, to.z - h->z), speed = (h->type ? 6.5f : 9.5f) * (rip_stage == 2 ? 1.15f : 1);
        if (d > 1) h->yaw += clampf(angle_to(h->yaw, yaw_of((V3){ to.x - h->x, 0, to.z - h->z })), -150 * dt, 150 * dt);
        if (has && h->z >= -428 && d < reach && T.y < home.y + 3 * size + 8 && now > h->next) {
            V3 p = { T.x, home.y, T.z };
            h->state = 1; h->until = now + 2; h->next = now + 3.4;
            net_msg(1, 0, "beastwb", "iv", h->id, p);
            horde_strike(h->id, p);
        } else if (d > reach * .6f) { h->x += sinf(h->yaw * PI / 180) * speed * dt; h->z += cosf(h->yaw * PI / 180) * speed * dt; }
        for (int k = 0; k < HORDE; k++) {                    // not through each other
            Wb *o = &wb[k];
            float gap = hypotf(o->x - h->x, o->z - h->z), want = size * .9f + wb_size(o->id, o->type) * .9f;
            if (k == i || !o->id || gap > want || gap < .01f) continue;
            h->x += (h->x - o->x) / gap * (want - gap) * .5f; h->z += (h->z - o->z) / gap * (want - gap) * .5f;
        }
        h->x = clampf(h->x, h->z < -430 ? -30 : -380, h->z < -430 ? 30 : 380);
        h->z = clampf(h->z, -458, 400);
    }
    int cap = rip_stage < 2 ? (3 + players > 7 ? 7 : 3 + players) : 2 + rip_regrown;
    if (rip_stage >= 1 && now > rip_next_spawn && alive < cap) { rip_next_spawn = now + (rip_stage < 2 ? 2.2 : 9); horde_spawn(); }
    if (now > rip_next_send) horde_send();
}

static V3 wb_nape(const WbView *v) { float s = wb_size(v->id, v->type); return vadd((V3){ v->sx, home.y, v->sz }, qrot(qturn(0, v->syaw, 0), (V3){ 0, 2.3f * s, -.28f * s })); }

/// Everyone, every frame: how they look and move.
static void horde_tick(float dt)
{
    double now = now_s();
    for (int i = 0; i < HORDE; i++) {
        WbView *v = &wv[i];
        if (!v->id) continue;
        float size = wb_size(v->id, v->type), tall = 3 * size;
        V3 feet = { v->sx, home.y, v->sz };
        if (v->hp <= 0 || now - v->seen > 1.2) {             // it falls apart
            for (int k = 0; k < 9; k++) beast_bit(k % 3 ? M_BROCK : M_LUMP, vup(feet, rnd(.2f, 1) * tall), vup(vmul(rball(), 14), 8), 2.2f, size * rnd(.35f, .7f), .02f, 1);
            for (int k = 0; k < 4; k++) dust(vup(feet, k * tall * .3f), size * 2.4f);
            burst(M_BSPARK, wb_nape(v), 8, 12, 1.5f);
            sfx("hordedie", vup(feet, tall * .7f), 1, 90, v->type ? .8f : 1.1f);
            wb_gone(v);
            continue;
        }
        void *go = il2_held(v->go);
        if (!il2_alive(go)) {
            int model = v->type ? M_WALLBRUTE : M_WALLBORN;
            void *mat = paint_of(model);
            go = mat ? thing("DoggoLeveling_Wallborn", 0, feet, 0, 0) : 0;
            if (!go) continue;
            il2_drop(v->go);
            v->go = il2_hold(go);
            for (int k = 0; k < 10; k++) {                   // the fore arm hangs on the upper arm, the shin on the thigh
                char g = wb_groups[k];
                int under = g == 'u' || g == 'v' || g == '3' || g == '4';
                void *up = under ? go_transform(il2_held(v->part[k - 1])) : go_transform(go), *o = up ? thing("part", up, under ? vsub(pivot_of(model, g), pivot_of(model, wb_groups[k - 1])) : pivot_of(model, g), mesh_of(model, g), mat) : 0;
                il2_drop(v->part[k]);
                v->part[k] = o ? il2_hold(o) : 0;
            }
            int layer = hook_layer();                        // something on every part for hooks to hold on to
            for (const Hit *h = v->type ? hits_wallbrute : hits_wallborn; h->g; h++) {
                const char *q = strchr(wb_groups, h->g);
                void *on_ = q ? go_transform(il2_held(v->part[q - wb_groups])) : 0;
                if (on_) boss_bar(on_, (V3){ h->a[0], h->a[1], h->a[2] }, (V3){ h->b[0], h->b[1], h->b[2] }, h->r, layer);
            }
            game_scale(go_transform(go), (V3){ size, size, size });
        }
        float bx = v->sx, bz = v->sz, k = 1 - expf(-8 * dt);
        v->sx += (v->x - v->sx) * k; v->sz += (v->z - v->sz) * k; v->syaw += angle_to(v->syaw, v->yaw) * k;
        float speed = hypotf(v->sx - bx, v->sz - bz) / fmaxf(dt, .001f), going = clamp01(speed / 4), before = sinf(v->walk);
        v->walk += dt * (3.2f + speed * .22f) * going;
        float s = sinf(v->walk), c = cosf(v->walk), since = (float)(now - v->strike), hit = now - v->cut < .15 ? 1.06f : 1;
        float up = since < .9f ? smooth(since / .7f) : since < 1.3f ? 1 - smooth((since - 1) / .14f) : 0, down = since > 1 && since < 2 ? smooth((since - 1) / .14f) * (1 - smooth((since - 1.5f) / .5f)) : 0;
        float sway = sinf((float)fmod(now, 1000) * 1.3f + v->id);
        feet = (V3){ v->sx, home.y + fabsf(s) * .05f * size * going, v->sz };
        game_scale(go_transform(go), (V3){ size * hit, size * hit, size * hit });
        game_place(go_transform(go), feet, qturn(7 * going + 24 * down - 8 * up, v->syaw, 3 * s * going));
        void *t;
        #define WB(g) ((t = go_transform(il2_held(v->part[strchr(wb_groups, g) - wb_groups]))) != 0)
        if (WB('1')) tr_turn(t, qturn(-34 * s * going, 0, 0));
        if (WB('2')) tr_turn(t, qturn(34 * s * going, 0, 0));
        if (WB('3')) tr_turn(t, qturn(fmaxf(0, 46 * c) * going + 4, 0, 0));
        if (WB('4')) tr_turn(t, qturn(fmaxf(0, -46 * c) * going + 4, 0, 0));
        if (WB('l')) tr_turn(t, qturn(26 * s * going - 165 * up + 30 * down, 0, 6 + 3 * sway));
        if (WB('r')) tr_turn(t, qturn(-26 * s * going - 165 * up + 30 * down, 0, -6 - 3 * sway));
        if (WB('u')) tr_turn(t, qturn(-16 - 12 * going - 20 * up, 0, 0));
        if (WB('v')) tr_turn(t, qturn(-16 - 12 * going - 20 * up, 0, 0));
        if (WB('h')) tr_turn(t, qturn(-10 * up + 16 * down + 3 * sway, 12 * sway * (1 - up), 0));
        #undef WB
        if (going > .3f && s * before < 0 && now > v->step) { v->step = now + .3; sfx("ripstep", feet, .55f, 40, v->type ? 1.5f : 1.9f); dust(feet, size * 1.2f); }
        if (rand() % 500 == 0) sfx("hordegrowl", vup(feet, tall * .8f), .8f, 50, v->type ? .75f : 1);
        if (rand() % 6 == 0) beast_bit(M_BSPARK, vadd(wb_nape(v), vmul(rball(), size * .12f)), (V3){ 0, 2, 0 }, .6f, .12f * size, .02f, 0);
    }
}

static int ripper_message(int from, int host, void **d, int n)
{
    if (il2_text_is(d[0], "beastrip")) {
        if (!host || am_host || n < 5 || !il2_is(d[1], "Int32") || !il2_is(d[2], "Int32") || !il2_is(d[3], "Int32") || !il2_is(d[4], "Single[]") || il2_count(d[4]) % 6 || il2_count(d[4]) > HORDE * 6) return 1;
        rip_stage = UNBOX(d[1], int32_t); rip_kills = UNBOX(d[2], int32_t); rip_need = UNBOX(d[3], int32_t);
        rip_heard = now_s();
        horde_take((const float *)il2_items(d[4]), il2_count(d[4]));
        return 1;
    }
    if (il2_text_is(d[0], "beastwhy")) { if (n > 1 && il2_is(d[1], "String")) rip_heard_why(d[1], person_name(from)); return 1; }
    if (il2_text_is(d[0], "beastwb")) { if (host && !am_host && n > 2 && il2_is(d[1], "Int32") && il2_is(d[2], "Vector3") && vfine(UNBOX(d[2], V3))) horde_strike(UNBOX(d[1], int32_t), UNBOX(d[2], V3)); return 1; }
    return 0;
}

// ---- cutting it, and tearing its slabs off ----

static int ripper_hit(V3 p, float reach, int amount)
{
    for (int i = 0; i < HORDE; i++) {                        // its titans first
        WbView *v = &wv[i];
        if (!v->id || v->hp <= 0) continue;
        float size = wb_size(v->id, v->type);
        if (vdist(p, wb_nape(v)) < 1 + size * .24f + reach) {
            if (now_s() - v->cut < .3) return 0;
            v->cut = now_s();
            tell("Nape hit! %d", amount);
            burst(M_BSPARK, p, 6, 9, 1.2f);
            sfx("tink", p, 1, 30, rnd(.7f, .9f));
            say_hit(400 + v->id, amount);
            return 1;
        }
        if (hypotf(p.x - v->sx, p.z - v->sz) < size * .8f + reach && p.y < home.y + 3 * size) { word("Its titans are rock. Only the glowing nape, at the back of the neck, can be cut"); return 0; }
    }
    for (int k = 0; k < 4; k++) {
        if (vdist(p, spot_at_(k)) > (health[k] > 0 ? 9.5f : 7.5f) + reach) continue;       // the slab is bigger than the wound under it
        if (health[k] > 0) { word(rip_stage < 2 ? "Your blade bounces off the stone! First cut down its titans" : "Your blade bounces off the stone! One hook into this slab and the other into a tower of rubble, and hold on"); return 0; }
        tell("Wound hit! %d", amount);
        burst(M_BSPARK, p, 5, 9, 1.4f);
        sfx("tink", p, 1, 30, rnd(.6f, .8f));
        say_hit(k, amount);
        return 1;
    }
    if (hdist(p, shown) < K->wide + reach && p.y < shown.y + K->top) word(rip_stage < 2 ? "Nothing cuts it yet. Cut down its titans first" : slabs_on() == 4 ? "Nothing cuts it. Tear a slab of wall off it first: one hook into the slab, the other into a tower of rubble" : "Only its open wounds can be cut");
    return 0;
}

static void ripper_heard(int what, int amount, int by)
{
    if (what >= 400) {                                       // someone cut one of its titans
        for (int i = 0; i < HORDE; i++) {
            Wb *h = &wb[i];
            if (!h->id || h->id != what - 400) continue;
            h->hp -= amount;
            if (h->hp > 0) { horde_send(); return; }
            h->id = 0;
            rip_kills++;
            horde_send();
            if (rip_stage < 2 && rip_kills < rip_need && (rip_need - rip_kills) % 2 == 0) { char s[90]; snprintf(s, sizeof s, "%s cut one down! %d more, and the Wall Ripper comes in", person_name(by), rip_need - rip_kills); frost_announce(s); }
            return;
        }
        return;
    }
    if (what >= 300 && what < 400) {                         // someone tore a slab off: which one, and to which tower
        int k = (what - 300) % 10, tower = (what - 300) / 10;
        char s[130];
        if (k > 3 || health[k] <= 0 || act == A_ARRIVE || rip_stage < 2) return;
        health[k] = 0;
        rip_back[k] = now_s() + RIP_WOUND;
        snprintf(s, sizeof s, "%s tore the slab off its %s! Cut the wound under it, before it covers it again", person_name(by), slab_names[k]);
        frost_announce(s);
        begin(A_HURT, rip_tower_top(tower));
        next_attack = now_s() + length[kind][A_HURT] + .5;
        return;
    }
    if (what >= 0 && what < 4 && health[what] <= 0 && rip_stage == 2) damage(CORE, amount, by);
}

/// Once for each A_4, on every machine: where the run ends, or which bridge it takes and where it stands to take it.
static void rip_plan(V3 start)
{
    if (act != A_4 || rip_planned == seq) return;
    rip_planned = seq;
    rip_from = (V3){ start.x, gy, start.z };
    V3 way = { aim.x - start.x, 0, aim.z - start.z };
    way = vlen(way) > 1 ? vunit(way) : ahead(facing);
    rip_end = (V3){ clampf(aim.x + way.x * 50, -300, 300), gy, clampf(aim.z + way.z * 50, -395, 380) };
    rip_pick = ALT ? -1 : rip_bridge_near(start);
    if (rip_pick >= 0) {
        V3 b = rip_bridge_at(rip_pick), off = { start.x - b.x, 0, start.z - b.z };
        off = vlen(off) > 1 ? vunit(off) : (V3){ 1, 0, 0 };
        rip_stand = (V3){ b.x + off.x * 34, gy, b.z + off.z * 34 };
    }
}

/// Everyone: what it threw comes down. Pieces fly everywhere, and a ring runs out.
static void big_landing(void)
{
    double now = now_s();
    V3 none = { 1, 1, 1 };
    sfx("crash", aim, 1, 1200, .7f); sfx("blast", aim, 1, 900, .6f);
    shake_hands(1, 1);
    quake_wave(aim, 30, 70, 16);
    burst(M_LUMP, vup(aim, 6), 14, 40, 6); burst(M_BROCK, vup(aim, 6), 24, 50, 5);
    hazard(H_RING, 0, aim, aim, now, now, now + 2.5, 40, 4, none, 0, 0);
    for (int i = 0; i < 16; i++) { float w = i * 22.5f + rr() * 15, far_ = 85 + rr() * 80; V3 b = vadd(aim, vmul(ahead(w), far_)); b.y = floor_at(b, aim.y); hazard(H_SHOT, i % 3 ? M_LUMP : M_BROCK, vup(aim, 8), b, now, now + 1.5 + rr() * .7, 0, 10, 45, (V3){ 7, 7, 7 }, M_BMARK, 0); }
}

// ---- host: what it does ----

static int ripper_lead(float dt, V3 T, int has, float d, float speed, V3 *to)
{
    double now = now_s();
    float t = (float)(now - act_at), r = rnd(0, 1);
    int a = act;
    horde_host(dt);
    if (a == A_ARRIVE) {
        pos = (V3){ 0, home.y, t < RIP_WALK ? lerpf(-560, RIP_OUT, t / RIP_WALK) : RIP_OUT };
        yaw = 0;
        return -1;
    }
    pos.y = gy;
    if (rip_stage == 0) {                                    // the wall is open: its titans come
        int players = 0;
        for (int i = 0; i < people_n; i++) players += people[i].has_mod && people[i].seen && !in_arena(people[i].head);
        rip_stage = 1;
        rip_need = (int)clampf(6 + 2 * players, 8, 16);
        rip_next_spawn = now;
        rip_next_throw = now + 9;
        frost_announce("The Wall Ripper waits outside, and its titans come in through the hole! Cut their glowing napes");
    }
    if (rip_stage == 1) {
        pos = (V3){ 0, gy, RIP_OUT };
        yaw = 0;
        if (a >= 0) return -1;
        if (rip_kills >= rip_need) {                         // enough: now it is angry
            rip_stage = 2;
            rip_next_spawn = now + 14;
            horde_send();
            frost_announce("The Wall Ripper is ANGRY! The whole town shakes, and it comes in. Tear its slabs off: one hook in a slab, the other in a tower of rubble");
            *to = pos;
            return A_6;
        }
        if (has && now > rip_next_throw) { rip_next_throw = now + 9; *to = (V3){ T.x, floor_at(T, T.y - 1.6f), T.z }; return A_1; }       // where they stand: on the ground, a roof or the wall
        return -1;
    }
    if (a < 0 && has && d > 6) yaw = yaw_of(vsub(T, pos));
    for (int k = 0; k < 4; k++) if (health[k] <= 0 && now > rip_back[k]) {       // it slams a new piece of the wall on the wound
        health[k] = 1;
        send_state(1);
        char s[80];
        snprintf(s, sizeof s, "The Wall Ripper covers its %s again", slab_names[k]);
        frost_announce(s);
    }
    int left = (int)(health[CORE] * 4ll / (most(CORE) > 0 ? most(CORE) : 1)), step = left >= 3 ? 0 : 3 - left;      // 1, 2, 3: under three quarters, half, a quarter
    if (step > rip_regrown && health[CORE] > 0 && (a < 0 || a == A_HURT)) {      // the quake again: it tears new stone out of the wall
        rip_regrown = step;
        for (int k = 0; k < 4; k++) health[k] = 1;
        for (int k = 0; k < 2 + step; k++) horde_spawn();
        frost_announce(step == 3 ? "The Wall Ripper is nearly beaten: it is faster now, and all its slabs are back!" : "The Wall Ripper tears new slabs out of the wall, and more of its titans come in!");
        *to = pos;
        return A_6;
    }
    if (a == A_4) {
        rip_plan(pos);
        if (ALT) {                                           // the run
            pos = vlerp(rip_from, rip_end, clamp01((t - 1.5f) / 2.6f));
            yaw = yaw_of(vsub(rip_end, rip_from));
            if (t > 5.2f) { last_act = A_4; act = -1; next_attack = now + 1.2; send_state(1); }
        } else if (rip_pick >= 0) {                          // the leap to the bridge; then it turns to where it throws
            pos = vlerp(rip_from, rip_stand, smooth(t / 1.4f));
            yaw = t < 2.6f ? yaw_of(vsub(rip_bridge_at(rip_pick), pos)) : yaw_of(vsub(aim, pos));
        }
        return -1;
    }
    if (a >= 0) return -1;
    if (pos.z < -398) { walk_to((V3){ 0, gy, -390 }, 17, dt); yaw = 0; return -1; }       // through the hole first
    if (next_attack > now + (rip_regrown >= 2 ? .5 : 1.2)) next_attack = now + (rip_regrown >= 2 ? .5 : 1.2);
    if (!(has && now > next_attack)) {
        if (has && d > 55) { walk_to(T, 10 * speed, dt); pos.x = clampf(pos.x, -300, 300); pos.z = clampf(pos.z, -395, 380); }
        return -1;
    }
    *to = (V3){ T.x, floor_at(T, T.y - 1.6f), T.z };                  // where they stand: on the ground, a roof or the wall
    if (last_act != A_4 && d > 60 && r < .3f) return A_4;
    if (last_act != A_5 && d > 30 && r < .45f) return A_5;
    if (d < 70) return last_act != A_2 && r < .72f ? A_2 : A_3;
    if (d < 120) return last_act != A_3 && r < .75f ? A_3 : A_1;
    return last_act != A_1 ? A_1 : A_5;
}

// ---- everyone: what its acts look and sound like ----

static void quake_wave(V3 p, int n, float speed, float size) { for (int i = 0; i < n; i++) beast_bit(M_BDUST, vup(p, 2), vmul(ahead(i * 360.f / n), speed), 2.2f, size, size * 1.6f, 0); }
static void shake_hands(float much, float time) { buzz(0, much, time); buzz(1, much, time); }

static void ripper_acting(V3 head, int have)
{
    double now = now_s();
    float t = (float)(now - act_at);
    V3 none = { 1, 1, 1 }, gap = { 0, home.y, -447 }, chest = vup(shown, K->middle), feet = { shown.x, gy, shown.z }, mouth = vadd(vup(shown, K->top * .9f), vmul(ahead(facing), 12));
    if (act != A_4) drop(&rip_prop);
    rip_plan(shown);
    if (act != A_ARRIVE && hdist(shown, rip_was) > .12f && now > next_step) {       // its steps
        float near = have ? clamp01(1 - hdist(head, shown) / 400) : 0;
        next_step = now + .85;
        sfx("ripstep", feet, 1, 500, .8f);
        dust(feet, 34);
        quake_wave(feet, 10, 26, 8);
        shake_hands(.3f + .5f * near, .2f);
    }
    rip_was = shown;
    if (act < 0 && now > rip_growl) { rip_growl = now + rnd(6, 11); sfx("ripgrowl", mouth, 1, 500, rnd(.9f, 1.1f)); }
    if (act == A_ARRIVE) {
        if (cue(0, 0)) sfx("quake", gap, 1, 600, .8f);
        if (t < RIP_WALK && now > next_step) { next_step = now + 1.05; sfx("ripstep", gap, 1, 600, .7f); shake_hands(.5f, .15f); for (int i = 0; i < 6; i++) dust((V3){ rnd(-60, 60), home.y + rnd(0, 80), -446 }, 10); }
        if (cue(1, RIP_WALK)) { sfx("slam", gap, 1, 600, .5f); sfx("tear", gap, 1, 700, 1); for (int i = 0; i < 10; i++) dust((V3){ rnd(-8, 8), home.y + i * 9, -446 }, 14); }
        if (t > RIP_WALK && t < RIP_TEAR && now > next_dust) { next_dust = now + .22; V3 p = { rnd(-6, 6), home.y + rnd(0, 90), -446 }; dust(p, 12); burst(M_BROCK, p, 3, 14, 2.5f); sfx("break", p, .8f, 400, rnd(.4f, .7f)); }
        if (cue(2, RIP_TEAR)) { sfx("riproar", gap, 1, 800, 1.1f); sfx("tear", gap, 1, 800, .8f); shake_hands(1, .6f); }
        if (cue(4, RIP_TEAR + 2.4f)) sfx("tear", gap, 1, 800, .7f);
        if (t > RIP_TEAR && t < RIP_OPEN + .5f && now > next_dust) {      // stones fall out of the tear
            float wide = 13 + 38 * smooth((t - RIP_TEAR) / (RIP_OPEN - RIP_TEAR));
            next_dust = now + .1;
            for (int s = -1; s <= 1; s += 2) { V3 p = { s * wide, home.y + rnd(5, 88), rnd(-462, -448) }; beast_bit(rr() < .5f ? M_BROCK : M_LUMP, p, (V3){ -s * rnd(2, 10), rnd(-2, 6), rnd(2, 14) }, 3, rnd(2.5f, 6), .02f, 1); dust(p, 13); }
            if (rr() < .3f) sfx("rumble", gap, .9f, 500, rnd(.5f, .9f));
        }
        if (cue(5, RIP_OPEN)) { sfx("crash", gap, 1, 800, .8f); shake_hands(1, .5f); if (am_host) frost_announce("The houses are about to fly, and they kill! Get up on the wall, or high above the roofs"); }
        if (cue(3, RIP_IN)) {                                // the roar that throws the houses
            sfx("riproar", vup(gap, 60), 1, 1000, .9f);
            shake_hands(1, 1.2f);
            quake_wave(gap, 30, 70, 14);
            if (am_host) frost_announce("The Wall Ripper roars through the hole, and every house flies away! Some pile up into towers of rubble");
        }
        return;
    }
    if (act == A_HURT) {                                     // a slab was torn off: it is pulled towards the tower
        if (cue(0, 0)) { sfx("riproar", mouth, .9f, 500, 1.5f); burst(M_BROCK, chest, 18, 22, 4); shake_hands(.8f, .4f); }
        if (cue(1, .8f) && vdist(aim, shown) < 600) { burst(M_BROCK, aim, 20, 26, 4); burst(M_LUMP, aim, 6, 18, 3); dust(aim, 44); sfx("crash", aim, .9f, 400, 1.4f); }
    } else if (act == A_ROAR) {
        if (cue(0, .6f)) { sfx("riproar", mouth, 1, 700, 1); shake_hands(1, .8f); quake_wave(feet, 16, 45, 12); }
    } else if (act == A_6) {                                 // the quake: the whole town shakes, and everything that was thrown hops
        if (cue(0, .4f)) { sfx("riproar", mouth, 1, 1200, .85f); quake_wave(feet, 24, 60, 14); }
        if (cue(1, 1)) { rip_shake(now); sfx_me("quake", 1); sfx("crash", feet, 1, 900, .6f); shake_hands(1, 3); quake_wave(feet, 30, 90, 16); }
        if (cue(2, 2.6f)) { sfx("riproar", mouth, 1, 1200, 1.1f); for (int i = 0; i < 4; i++) if (health[i] > 0) burst(M_BROCK, spot_at_(i), 10, 14, 3); }
        if (t > 1 && t < 4.2f && now > next_dust) {          // dust and stones come down everywhere
            next_dust = now + .08;
            V3 me = have ? head : feet, p = { me.x + rnd(-60, 60), me.y + rnd(20, 60), me.z + rnd(-60, 60) };
            beast_bit(rand() % 5 < 3 ? M_BROCK : M_BDUST, p, (V3){ rnd(-2, 2), -18, rnd(-2, 2) }, 2.5f, rnd(.6f, 2.2f), .02f, 1);
            beast_bit(M_BROCK, vadd(rip_tower_top(rand() % RIP_TOWERS), vmul(rball(), 12)), (V3){ rnd(-6, 6), -4, rnd(-6, 6) }, 3, rnd(1.5f, 3.5f), .02f, 1);
            if (rand() % 3 == 0) dust((V3){ me.x + rnd(-90, 90), gy + 1, me.z + rnd(-90, 90) }, 12);
        }
    } else if (act == A_1 && !ALT) {                         // it throws houses: they land where you stand, on the ground, on a roof or on the wall
        if (cue(0, .7f)) {
            sfx("slabrip", chest, 1, 400, 1.2f);
            for (int i = 0; i < 9 + rip_regrown * 3; i++) {
                float w = rr() * 2 * PI, far_ = i ? 12 + rr() * 34 : 0;
                V3 b = { aim.x + sinf(w) * far_, aim.y, aim.z + cosf(w) * far_ };
                b.y = floor_at(b, aim.y);
                hazard(H_SHOT, M_FLYHOUSE, vup(shown, 62), b, now + i * .16, now + 2.6 + i * .16, 0, 10, 60, (V3){ 11, 11, 11 }, M_BMARK, 0);
            }
        }
    } else if (act == A_1) {                                 // it roars at the sky, and rocks come down
        if (cue(0, .3f)) { sfx("riproar", mouth, 1, 700, 1.3f); quake_wave(feet, 12, 40, 10); }
        if (cue(1, .9f)) for (int i = 0; i < 12 + rip_regrown * 2; i++) {
            float w = rr() * 2 * PI, far_ = i < 2 ? 0 : 14 + rr() * 60;
            V3 b = { aim.x + sinf(w) * far_, aim.y, aim.z + cosf(w) * far_ }, a_ = { b.x + rr() * 40 - 20, b.y + 240, b.z + rr() * 40 - 20 };
            b.y = floor_at(b, aim.y);
            hazard(H_SHOT, M_LUMP, a_, b, now + i * .22, now + 2 + i * .22, 0, 12, 0, (V3){ 8, 8, 8 }, M_BMARK, 0);
        }
    } else if (act == A_2 && !ALT) {                         // it stamps: be off the ground
        if (cue(0, 0)) { hazard(H_ZONE, 0, feet, shown, now, act_at + 1.7, act_at + 2, 75, 9, none, M_BMARK, 0); sfx("rumble", shown, 1, 300, .6f); }
        if (cue(1, 1.7f)) { sfx("crash", shown, 1, 600, 1.1f); shake_hands(1, .4f); quake_wave(feet, 20, 50, 12); }
    } else if (act == A_2) {                                 // both fists on the ground, three times: a ring runs out each time. Be above it
        for (int i = 0; i < 3; i++) if (cue(i, 1.3f + i * .75f)) {
            hazard(H_RING, 0, feet, feet, now, now, now + 4, 42, 4, none, 0, 0);
            for (int k = 0; k < 28; k++) beast_bit(M_BDUST, vup(feet, 1), vmul(ahead(k * 360.f / 28), 42), 4, 7, 9, 0);
            sfx("crash", feet, 1, 600, 1.2f + i * .15f);
            shake_hands(1, .3f);
        }
    } else if (act == A_3 && !ALT) {                         // its claws sweep over the ground in front of it
        if (cue(0, .2f)) {
            float mid = yaw_of(vsub(aim, shown));
            for (int i = 0; i < 9; i++) { V3 p = vadd(feet, vmul(ahead(mid - 64 + i * 16), 50 + (i % 2) * 22)); p.y = aim.y; zone(0, p, act_at + 1.5 + i * .07, .3f, 15, 34, none, M_BMARK); }
        }
        if (cue(1, 1.5f)) { sfx("slam", shown, 1, 400, .9f); sfx("throw", shown, 1, 300, .5f); dust(vadd(shown, vmul(ahead(facing), 50)), 30); }
    } else if (act == A_3) {                                 // the fire in its chest: it sweeps over the ground from one side to the other
        float mid = yaw_of(vsub(aim, shown));
        if (cue(0, .2f)) {
            sfx("flame", chest, 1, 500, .8f);
            for (int i = 0; i < 11; i++) for (int k = 0; k < 3; k++) { V3 p = vadd(feet, vmul(ahead(mid - 55 + i * 11), 42 + k * 30)); p.y = aim.y; zone(0, p, act_at + 1.2 + i * .16, .4f, 14, 16, none, M_BMARK); }
        }
        if (cue(1, 1.9f)) sfx("flame", chest, 1, 500, 1);
        if (t > 1.1f && t < 3.1f) {
            float w = mid - 55 + clamp01((t - 1.2f) / 1.76f) * 110;
            for (int i = 0; i < 2; i++) { V3 to_ = vadd(feet, vmul(ahead(w + rnd(-4, 4)), rnd(40, 105))); beast_bit(rand() % 3 ? M_BURST : M_FIREBALL, chest, vmul(vsub(to_, chest), 1.4f), .7f, rnd(3, 6), 9, 0); }
        }
    } else if (act == A_4 && ALT) {                          // it runs you down: get out of its way, or very high up
        float far_ = hypotf(rip_end.x - rip_from.x, rip_end.z - rip_from.z);
        if (cue(0, 0)) {
            int n = (int)(far_ / 34) + 1;
            if (n > 13) n = 13;
            sfx("riproar", mouth, 1, 900, 1.25f);
            for (int i = 0; i <= n; i++) { V3 p = vlerp(rip_from, rip_end, i / (float)n); double when = act_at + 1.5 + 2.6 * i / n; hazard(H_ZONE, 0, p, p, now, when - .15, when + .5, 30, 62, none, M_BMARK, 0); }
        }
        if (t < 1.5f && now > next_dust) { next_dust = now + .12; dust(vadd(feet, vmul(ahead(facing + 180), 14)), 18); burst(M_BROCK, feet, 2, 14, 2.5f); }       // it paws the ground
        if (cue(1, 1.5f)) { sfx("crash", feet, 1, 800, 1); sfx("ripgrowl", mouth, 1, 700, 1.4f); shake_hands(1, .5f); quake_wave(feet, 16, 50, 12); }
        if (t > 1.5f && t < 4.2f && now > next_dust) { next_dust = now + .07; dust(vadd(feet, vmul(rball(), 16)), 26); beast_bit(M_BROCK, feet, vup(vmul(rball(), 22), 14), 1.6f, rnd(1.5f, 3.5f), .02f, 1); shake_hands(.6f, .1f); }
        if (cue(2, 4.1f)) { sfx("crash", feet, 1, 800, .8f); quake_wave(feet, 24, 70, 14); shake_hands(1, .5f); }
    } else if (act == A_4 && rip_pick >= 0) {                // it leaps to a bridge of the map, tears it out with its towers, jumps, and throws it down
        V3 b0 = rip_bridge_at(rip_pick);
        float jump = t > 2.6f && t < 4.5f ? sinf(clamp01((t - 2.6f) / 1.9f) * PI) : 0;
        V3 hands = vup(vadd(shown, vmul(ahead(facing), 6)), K->top + 4 + 2.2f * K->scale * jump);
        if (cue(0, 0)) { sfx("riproar", mouth, 1, 900, 1.2f); sfx("launch", feet, 1, 500, .5f); quake_wave(feet, 16, 50, 12); }
        if (cue(1, 1.4f)) { sfx("crash", feet, 1, 800, .9f); sfx("tear", b0, 1, 700, 1.2f); shake_hands(1, .4f); quake_wave(feet, 20, 60, 14); }
        if (t > 1.4f && t < 2.3f && now > next_dust) { next_dust = now + .08; dust(vadd(b0, vmul(rball(), 22)), 16); burst(M_BROCK, vadd(b0, vmul(rball(), 20)), 2, 16, 3); }
        if (t >= 1.6f && t < 3.6f) rip_bridge_put(rip_pick, t < 2.4f ? vlerp(b0, hands, smooth((t - 1.6f) / .8f)) : hands, qturn(10 * sinf(t * 5), facing + 90, 8 * cosf(t * 4)));
        if (cue(2, 2.6f)) { sfx("riproar", mouth, 1, 800, 1.2f); quake_wave(feet, 20, 50, 12); sfx("launch", feet, 1, 400, .5f); }
        if (cue(3, 3.6f)) { rip_flung = hands; hazard(H_SHOT, M_LUMP, hands, aim, now, now + 1.3, 0, 72, 0, (V3){ .01f, .01f, .01f }, M_BMARK, 0); sfx("throw", hands, 1, 600, .4f); }
        if (t >= 3.6f && t < 4.9f) rip_bridge_put(rip_pick, vlerp(rip_flung, aim, (t - 3.6f) / 1.3f), qturn(t * 300, facing + 90, t * 140));
        if (cue(4, 4.5f)) { sfx("ripstep", feet, 1, 600, .6f); quake_wave(feet, 20, 50, 12); shake_hands(.8f, .3f); }
        if (cue(5, 4.9f)) { rip_bridge_broke(rip_pick); big_landing(); }
    } else if (act == A_4) {                                 // no bridge is left: it tears a keep out of the ground, jumps, and throws it down
        V3 hands = vup(vadd(shown, vmul(ahead(facing), 6)), K->top + 18 + (t > 2 && t < 3.9f ? 2.2f * K->scale * sinf(clamp01((t - 2) / 1.9f) * PI) : 0));
        if (cue(0, 0)) { sfx("tear", feet, 1, 600, 1.2f); sfx("rumble", feet, 1, 400, .7f); }
        if (t < 1.2f && now > next_dust) { next_dust = now + .1; dust(vadd(feet, vmul(rball(), 20)), 16); burst(M_BROCK, vadd(feet, vmul(ahead(facing), 18)), 2, 16, 3); }
        if (cue(1, 1.2f)) { void *go = simple_thing(M_RIPCASTLE); rip_prop = go ? il2_hold(go) : 0; if (go) game_scale(go_transform(go), (V3){ 22, 22, 22 }); sfx("crash", feet, 1, 600, 1.3f); burst(M_LUMP, vadd(feet, vmul(ahead(facing), 18)), 10, 22, 4); shake_hands(.8f, .3f); }
        if (t >= 1.2f && t < 3) { void *tr = go_transform(il2_held(rip_prop)); if (tr) game_place(tr, t < 2 ? vlerp(vup(vadd(feet, vmul(ahead(facing), 22)), 10), hands, smooth((t - 1.2f) / .8f)) : hands, qturn(8 * sinf(t * 5), facing, 6 * cosf(t * 4))); }
        if (cue(2, 2)) { sfx("riproar", mouth, 1, 800, 1.2f); quake_wave(feet, 20, 50, 12); sfx("launch", feet, 1, 400, .5f); }
        if (cue(3, 3)) { drop(&rip_prop); hazard(H_SHOT, M_RIPCASTLE, hands, aim, now, now + 1.3, 0, 72, 0, (V3){ 22, 22, 22 }, M_BMARK, 0); sfx("throw", hands, 1, 600, .4f); }
        if (cue(4, 3.9f)) { sfx("ripstep", feet, 1, 600, .6f); quake_wave(feet, 20, 50, 12); shake_hands(.8f, .3f); }
        if (cue(5, 4.3f)) big_landing();
    } else if (act == A_5) {                                 // both hands on the ground, and spikes of rock shoot out, row after row
        float mid = yaw_of(vsub(aim, shown));
        if (cue(0, 0)) sfx("ripgrowl", mouth, 1, 500, 1.3f);
        if (cue(1, 1.1f)) {
            int rows = 5 + (rip_regrown >= 2 ? 2 : 0);
            sfx("crash", feet, 1, 700, 1); sfx_me("quake", .5f);
            shake_hands(1, .5f);
            quake_wave(feet, 16, 50, 12);
            for (int i = 0; i < rows; i++) for (int k = 0; k < 7; k++) {
                V3 p = vadd(feet, vmul(ahead(mid + (i - (rows - 1) * .5f) * 17 + rr() * 5 - 2.5f), 34 + k * 22));
                float high = 22 + rr() * 12;
                p.y = aim.y;
                zone(M_EARTHSPIKE, p, now + .5 + k * .14, 1.1f, 9, high, (V3){ 17, high, 17 }, M_BMARK);
            }
            for (int i = 0; i < 6; i++) { V3 p = vadd(aim, vmul(ahead(i * 60 + rr() * 30), i ? 16 : 0)); zone(M_EARTHSPIKE, p, now + 1.7 + i * .06, 1.1f, 9, 30, (V3){ 17, 30, 17 }, M_BMARK); }
        }
    }
}

/// Everyone, every frame: the wall and the houses, its slabs, its titans, and my own hooks.
static void ripper_tick(void)
{
    double now = now_s();
    float age = (float)(now - born), dt = 1 / 72.f;
    static double last;
    if (last > 0 && now - last < .2) dt = (float)(now - last);
    last = now;
    rip_drive(clamp01((age - RIP_TEAR) / (RIP_OPEN - RIP_TEAR)), age >= RIP_IN ? born + RIP_IN : 0);
    horde_tick(dt);
    for (int i = 0; i < 4; i++) {
        int is = health[i] > 0;
        void *g = P("5678"[i]);
        if (had[i] != is) {
            V3 c = spot_at_(i);
            had[i] = is;
            sfx(is ? "slam" : "slabrip", c, 1, 400, is ? .5f : 1);
            burst(M_BROCK, c, 14, 18, 3);
            if (!is) {                                       // it flies to the tower that pulled it off
                int pulled = act == A_HURT && now - act_at < 1.5 && vdist(aim, c) > 20 && vdist(aim, c) < 600;
                V3 way = pulled ? vsub(aim, c) : vadd(vmul(vunit(vsub(c, vup(shown, K->middle))), 16), (V3){ 0, 6, 0 });
                beast_bit(M_WALLSLAB, c, pulled ? vup(vmul(way, 1 / .8f), 4) : way, pulled ? .8f : 4, 14, .02f, !pulled);
                for (int k = 0; k < 6; k++) beast_bit(M_BROCK, vadd(c, vmul(rball(), 4)), vadd(vmul(way, pulled ? rnd(.5f, 1) / .8f : 1), vmul(rball(), 6)), 1.6f, rnd(1.5f, 3), .02f, 1);
            }
        }
        if (g && is != shown_legs[i]) { shown_legs[i] = is; const char *q = strchr(K->groups, "5678"[i]); if (q) go_show(il2_held(part[q - K->groups]), is); }
    }
    V3 l, r;                                                 // my hooks: one in a slab, the other in a tower of rubble
    int both = act != A_ARRIVE && rip_stage == 2 && hooks_at(&l, &r), slab = -1, tower = -1;
    if (both) {
        int tl = rip_tower(l), tr_ = rip_tower(r);
        for (int k = 0; k < 4 && slab < 0; k++) {
            if (health[k] <= 0) continue;
            if (vdist(l, spot_at_(k)) < 13 && tr_ >= 0) { slab = k; tower = tr_; }
            else if (vdist(r, spot_at_(k)) < 13 && tl >= 0) { slab = k; tower = tl; }
            else if (vdist(l, spot_at_(k)) < 13 && vdist(r, spot_at_(k)) < 13) word("Both hooks are in the slab. Put one of them into a tower of rubble: then it tears off");
        }
    }
    if (slab < 0) { if (rip_latch >= 0 && rip_hold > .4f) tell("A hook came loose: one stays in the slab, the other in the tower"); rip_latch = -1; rip_hold = 0; return; }
    if (slab != rip_latch || tower != rip_tower_) { rip_latch = slab; rip_tower_ = tower; rip_hold = 0; sfx_me("tink", .6f); }
    if (rip_hold < 0) return;                                // it is on its way already
    rip_hold += dt;
    shake_hands(.4f + .5f * clamp01(rip_hold / RIP_HOLD), .1f);
    if (now > rip_strain) { rip_strain = now + 1.5; sfx_me("strain", .8f); }
    if (now > rip_said) {
        V3 c = spot_at_(slab);
        rip_said = now + .35;
        tell("The slab on its %s is tearing off... %d%%", slab_names[slab], (int)(clamp01(rip_hold / RIP_HOLD) * 100));
        burst(M_BROCK, c, 3, 9, 1.5f);
        burst(M_BSPARK, c, 2, 8, 1);
        dust(vlerp(c, rip_tower_top(tower), .08f), 8);
    }
    if (rip_hold < RIP_HOLD) return;
    say_hit(300 + slab + 10 * tower, 1);
    rip_hold = -1;
}

static void ripper_limbs(float t, float w, float *sl, float *sr, float *el, float *er, float *zl, float *zr, float *hl, float *hr, float *kl, float *kr, float *pitch, float *roll, float *lift, float *head)
{
    if (act == A_ARRIVE) {
        if (t > RIP_WALK && t < RIP_OPEN) {                  // its claws are in the wall, and it pulls it apart
            float pull = smooth((t - RIP_TEAR) / (RIP_OPEN - RIP_TEAR));
            *sl = *sr = -95; *el = *er = -18 - 30 * pull; *zl = 8 - 62 * pull; *zr = -8 + 62 * pull; *pitch = 10 - 14 * pull + (t < RIP_TEAR ? 2 * sinf(t * 14) : 0); *head = -6;
        } else if (t >= RIP_IN) { float k = smooth((t - RIP_IN) / .5f) * (1 - smooth((t - RIP_IN - 2.2f) / .7f)); *sl = *sr = -40 * k; *zl = -60 * k; *zr = 60 * k; *el = *er = -30 * k; *pitch = 16 * k; *head = -20 * k; }
    }
    else if (act == A_HURT) {                                // pulled towards the tower that took the slab
        V3 way = vsub(aim, shown), right = ahead(facing + 90), fwd = ahead(facing);
        float side = clampf((way.x * right.x + way.z * right.z) / 60, -1, 1), front = clampf((way.x * fwd.x + way.z * fwd.z) / 60, -1, 1), k = smooth(t / .25f) * (1 - smooth((t - .9f) / 1.6f)), shake = sinf(t * 16) * (1 - clamp01(t / 2.4f));
        *roll = -26 * side * k + 4 * shake; *pitch = 22 * front * k + 5 * shake; *sl = -50 * k - 20; *sr = -50 * k - 20; *zl = -50 * k; *zr = 50 * k; *el = *er = -60; *head = 16 * k; *hl = -12 * k * (side > 0); *hr = -12 * k * (side < 0);
    }
    else if (act == A_ROAR) { float k = smooth(t / .6f) * (1 - smooth((t - 4) / .8f)); *sl = *sr = -40 * k; *zl = -60 * k; *zr = 60 * k; *el = *er = -30 * k; *pitch = -14 * k; *head = -28 * k; }
    else if (act == A_6) {                                   // arms wide, head back, and then both fists down
        float k = smooth(t / .5f) * (1 - smooth((t - .8f) / .2f)), slam = smooth((t - .85f) / .15f) * (1 - smooth((t - 2.2f) / .5f)), again = smooth((t - 2.6f) / .5f) * (1 - smooth((t - 5) / .8f)), tremble = (t > 1 && t < 4.4f) ? sinf(t * 31) : 0;
        *sl = *sr = -150 * k - 30 * slam - 40 * again; *zl = -30 * k - 60 * again; *zr = 30 * k + 60 * again; *el = *er = -20 - 40 * slam - 30 * again; *pitch = -16 * k + 34 * slam - 16 * again + 1.5f * tremble; *head = -24 * k + 10 * slam - 30 * again; *kl = *kr = 30 * slam; *hl = *hr = -24 * slam; *lift = -.1f * slam; *roll = 1.5f * tremble;
    }
    else if (act == A_1 && !ALT) { float up = smooth(t / .6f) * (t < .9f), down = clamp01((t - .9f) / .2f) * (t < 2); *sl = *sr = -170 * up - 40 * down; *el = *er = -30 * up; *pitch = -10 * up + 18 * down; }
    else if (act == A_1) { float k = smooth(t / .4f) * (1 - smooth((t - 2.4f) / .8f)); *sl = *sr = -150 * k; *zl = -34 * k; *zr = 34 * k; *el = *er = -14 * k; *pitch = -18 * k; *head = -34 * k; }
    else if (act == A_2 && !ALT) { float up = smooth(t / 1.2f) * (t < 1.6f), down = clamp01((t - 1.6f) / .12f) * (t < 2.4f); *hr = -70 * up; *kr = 80 * up; *pitch = -6 * up + 10 * down; *roll = -5 * up; *sl = *sr = -20 * down; }
    else if (act == A_2) {                                   // both fists, three times
        float beat = t < 1.3f ? t / 1.3f : fmodf(t - 1.3f, .75f) / .75f, up = t < 1.3f ? smooth(beat / .8f) : t < 2.9f ? smooth((beat - .15f) / .6f) : 0, down = t < 3.4f ? 1 - up : smooth((4 - t) / .6f);
        *sl = *sr = -160 * up - 28 * down; *el = *er = -30 * up - 20 * down; *pitch = -10 * up + 36 * down; *kl = *kr = 34 * down; *hl = *hr = -30 * down; *lift = -.12f * down; *head = 12 * down;
    }
    else if (act == A_3 && !ALT) { float back = smooth(t / 1.2f) * (t < 1.4f), sweep = clamp01((t - 1.4f) / .5f) * (t < 2.6f); *sr = -70 * (back + sweep); *zr = 70 * back - 80 * sweep; *er = -15; *pitch = 22 * (back + sweep); *roll = 10 * back - 14 * sweep; *sl = -20; }
    else if (act == A_3) {                                   // it leans forward, arms back, and turns its chest from one side to the other
        float k = smooth(t / .9f) * (1 - smooth((t - 3.1f) / .6f)), turn_ = clamp01((t - 1.2f) / 1.76f) * 2 - 1;
        *pitch = 30 * k; *sl = *sr = 50 * k; *zl = -30 * k; *zr = 30 * k; *el = *er = -30 * k; *head = -22 * k; *roll = -12 * turn_ * k; *kl = *kr = 16 * k; *hl = *hr = -14 * k;
    }
    else if (act == A_4 && ALT) {                            // head down, arms back, and it runs
        float k = smooth(t / 1.2f) * (1 - smooth((t - 4.2f) / .8f)), run = t > 1.5f && t < 4.1f, paw = t < 1.5f ? fmaxf(0, sinf(t * 9)) : 0, s_ = sinf(t * 11);
        *pitch = 34 * k; *head = -26 * k; *sl = *sr = 60 * k; *zl = -24 * k; *zr = 24 * k; *el = *er = -50 * k;
        *hl = -38 * s_ * run - 10 * k; *hr = 38 * s_ * run - 10 * k - 40 * paw; *kl = 30 * run + 24 * fmaxf(0, s_) * run; *kr = 30 * run + 24 * fmaxf(0, -s_) * run + 60 * paw; *lift = .08f * fabsf(s_) * run; *roll = 3 * s_ * run;
    }
    else if (act == A_4) {                                   // (the leap to the bridge,) down to the ground, up with it, the jump, the throw
        float leap = rip_pick >= 0 && t < 1.4f ? sinf(t / 1.4f * PI) : 0;
        if (rip_pick >= 0) t -= .6f;
        float down = smooth(t / .6f) * (1 - smooth((t - 1.2f) / .7f)), hold = smooth((t - 1.3f) / .7f) * (1 - smooth((t - 3) / .15f)), jump = t > 2 && t < 3.9f ? sinf(clamp01((t - 2) / 1.9f) * PI) : 0, thrown_ = smooth((t - 3) / .15f) * (1 - smooth((t - 3.6f) / .8f)), land = smooth((t - 3.8f) / .12f) * (1 - smooth((t - 4.2f) / 1.2f));
        float crouch = smooth((t - 1.6f) / .4f) * (1 - smooth((t - 2) / .12f));
        *pitch = 42 * down - 10 * hold + 30 * thrown_ + 10 * land; *sl = *sr = -60 * down - 172 * hold - 60 * thrown_; *el = *er = -30 * down - 10 * hold; *zl = -14 * hold; *zr = 14 * hold;
        *kl = *kr = 50 * down + 46 * crouch + 44 * land - 20 * jump; *hl = *hr = -44 * down - 40 * crouch - 38 * land + 10 * jump; *lift = 2.2f * jump - .16f * (down + crouch + land) + 1.1f * leap; *head = -10 * hold + 16 * thrown_;
    }
    else if (act == A_5) {                                   // both arms up, and down on the ground
        float up = smooth(t / .8f) * (1 - smooth((t - .95f) / .14f)), down = smooth((t - .95f) / .14f) * (1 - smooth((t - 3.2f) / .9f)), tremble = t > 1.1f && t < 3 ? sinf(t * 34) : 0;
        *sl = *sr = -165 * up - 24 * down; *zl = -12 * up; *zr = 12 * up; *el = *er = -20 * up - 16 * down; *pitch = -14 * up + 40 * down + tremble; *kl = *kr = 40 * down; *hl = *hr = -36 * down; *lift = -.14f * down; *head = 14 * down;
    }
    else if (rip_stage == 1) { *pitch = 6 + 2 * sinf(w * .4f); *sl = *sr = -10; *el = *er = -24; *head = 8 * sinf(w * .25f); }       // it waits outside, bent forward, and looks in through the hole
}
