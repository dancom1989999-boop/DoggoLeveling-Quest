// The armour of the game's own Armoured Titan: plates on his legs and his nape, cut out of his own body. A thunder spear breaks those of a leg, then blades cut behind his knee until
// he goes down. Three spears break the plates of his nape while he is down, and then blades kill him. He stays the game's own, over the game's own messages, so players without the
// mod see him too, just without the plates.
// Two wear it: the Armoured Titan of Fight for Shiganshina (shigan.c leads that one, and this file is a part of it), and the hard Armoured Titan: the host has switched him to hard
// in the menu, Bosses, and calls him with the game's black flare. That one is led here, at the end: he comes and goes as the game wants, and he does not run through houses.
// The same numbers and messages as Plates.cs of the PC mod: change them only in both. The host counts.
#include "solo.h"

#define MUSCLE 900.f                                         // alone,
#define MUSCLE_MORE 300.f                                    // and for every place more in the server
#define NAPE 1800.f
#define NAPE_MORE 900.f
#define NAPE_STANDS .4f
#define NAPE_SPEARS 3
#define DOWN_FOR 12.5f
#define LEG_REACH 3.5f
#define NAPE_REACH 4.5f
#define HEARS 30.f
#define B_WINS 7.f                                           // the hard one: so long he lies there,
#define B_SILENT 12.f                                        // so long without a word from the host and it is over,
#define B_LOOKS .25                                          // so often the host looks for him
#define B_NUMBERS 12
enum { NONE, GAME, BOSS };                                   // who leads him: nobody, Fight for Shiganshina, or he is the hard one of the black flare

// ---- how it stands. The host's numbers; everybody else has them from his messages ----
static int mode, legs, nape_n, view, leg_hit[2];             // legs: 1 2: the plates of this leg are off
static double down_until, next_repeat, next_clang, next_find;
static float nape_left, muscle[2];
static uint32_t arm_h, dressed;
#define PLATES 24
static struct { uint32_t go; int part, red; V3 at, way, spin; Q4 q; double until; } plates[PLATES];     // part: 0 1 the legs, 2 3 4 the nape. red: the muscle under it, that stays. until: it falls
static int plates_n;
// the hard one
static int state, b_run, ended, b_soon, mine, found;         // state: FIGHTS or BEATEN, as the phases of the game. mine: I lead him
static double state_at, b_heard, b_next_send, b_next_full, next_look;
static uint32_t known;                                       // the one the game has called: it is decided once, when he comes

static int extra_(void) { return frost_slots() - 1; }
static float muscle_all(void) { return MUSCLE + MUSCLE_MORE * extra_(); }
static float nape_all(void) { return NAPE + NAPE_MORE * extra_(); }
static int leg_spears(void) { return 1 + extra_() / 4; }
static int down(void) { return now_s() < down_until; }
// what the game says: see shigan.c
static int game_fights(void);
static int game_holds(void);
static void game_told(int sure);
static void game_beaten(void);
static void boss_send(int sure);
static void boss_beaten(void);
/// Spears and cuts count now.
static int fights(void) { return mode == GAME ? game_fights() : mode == BOSS && state == FIGHTS; }
/// What has changed goes to everybody: at once, or with the next numbers.
static void told(int sure) { if (mode == GAME) game_told(sure); else if (sure) boss_send(1); else b_soon = 1; }
static void spear_hit(int part);

// ---- the game's own Armoured Titan ----

static void *k_arm, *f_agent, *f_charging, *f_falling, *f_sight, *f_search, *f_target, *f_nape, *f_blood, *m_speed, *m_updp, *m_updr, *m_warp, *m_enabled, *m_on, *m_play, *m_rot, *m_kids, *m_name, *t_tr, *t_box, *t_arm;
static void *arm(void) { void *a = il2_held(arm_h); return il2_alive(a) ? a : 0; }
static int is(void *c) { return mode != NONE && view && c && c == arm(); }
static void set_bool(void *o, void *m, int v) { unsigned char b = v != 0; void *a[] = { &b }; if (il2_alive(o) && m) il2_call(m, o, a); }
/// A bone of him, or 0.
static void *bone(const char *name)
{
    unsigned char yes = 1;
    char want[40];
    void *a[] = { t_tr, &yes }, *l = arm() && m_kids ? il2_call(m_kids, arm(), a) : 0;
    snprintf(want, sizeof want, "mixamorig:%s", name);
    for (int i = 0; i < il2_count(l); i++) { void *t = il2_items(l)[i], *n = il2_alive(t) ? il2_call(m_name, t, 0) : 0; if (n && il2_text_is(n, want)) return t; }
    return 0;
}
// the bones are asked for once and kept
static uint32_t bones[5];                                    // the left and the right shin, the left and the right foot, the back
static const char *const bone_names[5] = { "LeftLeg", "RightLeg", "LeftFoot", "RightFoot", "Spine2" };
static void *bone_(int i) { void *t = il2_held(bones[i]); if (il2_alive(t)) return t; il2_drop(bones[i]); t = bone(bone_names[i]); bones[i] = t ? il2_hold(t) : 0; return t; }
static void *nape_go(void) { void *a = arm(), *n = a ? il2_ref(a, f_nape) : 0; return il2_alive(n) ? n : 0; }

static void clang(void *tr, const char *words)
{
    double t = now_s();
    V3 p, me;
    if (!tr || t < next_clang) return;
    next_clang = t + .25;
    p = game_pos(tr);
    if (my_head(&me, 0)) { V3 w = vsub(me, p); p = vadd(p, vmul(vunit(w), fminf(1.6f, vlen(w)))); }
    sfx("tink", p, 1, 12, rnd(.7f, 1));
    for (int i = 0; i < 8; i++) air_add(&(Air){ AIR_STAR, 1, p, vmul(vunit(rball()), 6), .5f, .12f, .02f, 5, .5f, 9, 0xFFD070FF });
    buzz(0, .7f, .08f); buzz(1, .7f, .08f);
    if (t > next_repeat) { next_repeat = t + 3; tell("%s", words); }
}
static void cut_leg(int leg, float amount);
static void cut_nape(float amount);
static void breaks(int seen);
static void spear_from(int from, int part, V3 at);

static void (*old_update)(void *, void *), (*old_tree)(void *, void *), (*old_dismiss)(void *, void *), (*old_leg)(void *, int, int, void *), (*old_leg_rpc)(void *, int, int, void *), (*old_nape)(void *, int, void *), (*old_nape_rpc)(void *, int, void *), (*old_knock)(void *, int, void *);
/// His own head waits while the game moves him or while he is down.
static void on_update(void *s, void *m) { if (is(s) && am_host && ((mode == GAME && game_holds()) || down())) return; old_update(s, m); }
static void on_tree(void *s, void *m) { if (!is(s)) old_tree(s, m); }
/// In the game he stays until it is over. The hard one of the flare goes when the game sends him away.
static void on_dismiss(void *s, void *m) { if (!is(s) || mode != GAME) old_dismiss(s, m); }
static void on_leg(void *s, int leg, int amount, void *m)
{
    if (is(s) && leg >= 0 && leg <= 1 && !(legs >> leg & 1)) { clang(bone_(leg), "His legs are armoured. Use a thunder spear"); return; }
    old_leg(s, leg, amount, m);                              // the game's own way: the number, the sound and the message to the host
}
static void on_leg_rpc(void *s, int leg, int amount, void *m)
{
    if (!is(s)) { old_leg_rpc(s, leg, amount, m); return; }
    if (am_host && fights() && !down() && leg >= 0 && leg <= 1 && amount > 0 && legs >> leg & 1) cut_leg(leg, amount);
}
static void on_nape(void *s, int amount, void *m)
{
    if (is(s) && nape_n < NAPE_SPEARS) { void *n = nape_go(); clang(n ? go_transform(n) : 0, down() ? "Armour. Thunder spears break it" : "His nape is armoured. Bring him down first"); return; }
    old_nape(s, amount, m);
}
static void on_nape_rpc(void *s, int amount, void *m)
{
    if (!is(s)) { old_nape_rpc(s, amount, m); return; }
    if (nape_n < NAPE_SPEARS) return;
    void *b = il2_ref(s, f_blood);
    if (il2_alive(b) && m_play) il2_call(m_play, b, 0);
    if (am_host && fights() && amount > 0) cut_nape(amount);
}
/// He goes down, for everyone: his nape can be reached.
static void on_knock(void *s, int leg, void *m)
{
    if (is(s)) { void *n = nape_go(); down_until = now_s() + DOWN_FOR; if (n) go_show(n, 1); }
    old_knock(s, leg, m);
}

// ---- who wears it ----

/// Nobody leads him any more: the plates are gone, and he is the game's own again.
static void plates_clear(void)
{
    while (plates_n) drop(&plates[--plates_n].go);
    for (int i = 0; i < 5; i++) { il2_drop(bones[i]); bones[i] = 0; }
    il2_drop(arm_h); il2_drop(dressed); arm_h = dressed = 0;
    mode = NONE; legs = nape_n = view = leg_hit[0] = leg_hit[1] = 0; muscle[0] = muscle[1] = 0;
    down_until = b_next_send = b_next_full = 0; state = mine = 0;
}
/// From now on somebody leads him: all plates are on.
static void plates_start(int m) { plates_clear(); mode = m; nape_left = nape_all(); }
/// For the menu: what to do now. How many letters.
static int plates_line(char *s, size_t size)
{
    int n;
    if (down()) return nape_n < NAPE_SPEARS ? snprintf(s, size, "He is down! %d spears at his nape: %d/%d", NAPE_SPEARS, nape_n, NAPE_SPEARS) : snprintf(s, size, "Cut his nape!");
    if (!legs) return snprintf(s, size, "Break the armour of his legs with thunder spears");
    n = snprintf(s, size, "Cut behind his %s: %d%%", legs == 3 ? "knees" : legs == 1 ? "left knee" : "right knee", (int)(100 * fmaxf(muscle[0], muscle[1]) / muscle_all()));
    if (nape_n) n += snprintf(s + n, size - n, ". Nape %d/%d", nape_n, NAPE_SPEARS);
    return n;
}

// ---- the host: what counts ----

/// A thunder spear of mine went off here. 1: he wears his plates, and the usual rules for the Armoured Titan are off.
static int plates_blast(V3 at)
{
    if (mode == NONE) return 0;
    if (!arm() || !fights()) return 1;
    int part = -1;
    float best = NAPE_REACH;
    void *n = nape_go();
    if (n && vdist(game_pos(go_transform(n)), at) < best) { best = vdist(game_pos(go_transform(n)), at); part = 2; }
    for (int k = 0; k < 2; k++) {
        void *b = bone_(k), *e = bone_(k + 2);
        if (!b || !e) continue;
        V3 a = game_pos(b), l = vsub(game_pos(e), a);
        float d = vdist(at, vadd(a, vmul(l, clamp01(vdot(vsub(at, a), l) / fmaxf(.01f, vdot(l, l))))));
        if (d < LEG_REACH && d < best) { best = d; part = k; }
    }
    if (part < 0) return 1;
    if (part == 2 && !down()) tell("His nape only breaks while he is down. Cut behind his knees");
    else if (part < 2 && legs >> part & 1) tell("The armour of this leg is off. Cut behind his knee with your blades");
    else if (am_host) spear_hit(part); else net_msg(1, 0, mode == GAME ? "shig" : "armh", "iiv", 1, part, at);
    return 1;
}
static void spear_hit(int part)
{
    char s[120];
    if (!fights()) return;
    if (part < 2) {
        if (legs >> part & 1) return;
        if (++leg_hit[part] >= leg_spears()) { legs |= 1 << part; breaks(1); snprintf(s, sizeof s, "The armour of his %s leg is off! Cut behind his knee", part ? "right" : "left"); }
        else snprintf(s, sizeof s, "His leg armour cracks: %d/%d", leg_hit[part], leg_spears());
    } else {
        if (!down() || nape_n >= NAPE_SPEARS) return;
        nape_n++; breaks(1);
        if (nape_n < NAPE_SPEARS) snprintf(s, sizeof s, "His nape armour: %d/%d", nape_n, NAPE_SPEARS); else snprintf(s, sizeof s, "His nape is open! Cut it!");
    }
    frost_announce(s);
    told(1);
}
/// A spear from somebody else, as he says: only near him, and not too many.
static void spear_from(int from, int part, V3 at)
{
    if (part >= 0 && part <= 2 && vfine(at) && arm() && vdist(at, game_pos(game_transform(arm()))) < HEARS && net_few(from, NET_SHIGAN, 4, .6)) spear_hit(part);
}
static void cut_leg(int leg, float amount)
{
    muscle[leg] += amount; told(0);
    if (muscle[leg] < muscle_all()) return;
    muscle[0] = muscle[1] = 0;
    down_until = now_s() + DOWN_FOR;
    il2_set_bool(arm(), f_falling, 1);
    void *a[] = { net_int(leg) };
    photon_rpc(arm(), "KnockDown_RPC", 0, a, 1);
    frost_announce(nape_n < NAPE_SPEARS ? "He is down! Thunder spears at his nape" : "He is down! Cut his nape!");
    told(1);
}
static void cut_nape(float amount)
{
    nape_left -= amount * (down() ? 1 : NAPE_STANDS); told(0);
    if (nape_left > 0) return;
    nape_left = 0;
    photon_rpc(arm(), "ArmouredKilled_RPC", 0, 0, 0);        // the game's own end of him, with its own reward
    if (mode == GAME) game_beaten(); else boss_beaten();
}

// ---- what everybody sees ----

static void find(void)
{
    static void *m_get;
    unsigned char yes = 1;
    if (!view || arm() || now_s() < next_find) return;
    next_find = now_s() + .5;
    if (!m_get) m_get = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponentInChildren", 2, "Type");
    void *go = photon_find(view), *c[] = { t_arm, &yes }, *a = il2_alive(go) && m_get ? il2_call(m_get, go, c) : 0;
    il2_drop(arm_h);
    arm_h = il2_alive(a) ? il2_hold(a) : 0;
    if (arm_h) found = 1;
}
// His armour: cut out of his own body by tools/shigan_plates.py, in segments, and the red muscle under it. Each piece is a part of one of his bones.
__asm__(".section .rodata\n.balign 4\n.global armour_bin\n.hidden armour_bin\narmour_bin:\n.incbin \"" SRC "/armour.bin\"\n.balign 4\n.previous\n");
extern const unsigned char armour_bin[];
static struct { int bone, red, part; V3 mid; uint32_t mesh; } shapes[PLATES];
static int shapes_n;
static uint32_t skin;
static int shapes_ready(void)
{
    static int bad;
    uint32_t head[2], colours[24];
    if (bad || !models_ready()) return 0;
    int have = shapes_n && il2_alive(il2_held(skin));
    for (int i = 0; i < shapes_n && have; i++) have = il2_alive(il2_held(shapes[i].mesh));
    if (have) return 1;
    for (int i = 0; i < shapes_n; i++) drop(&shapes[i].mesh);      // other graphics, or the first time
    drop(&skin); shapes_n = 0; bad = 1;
    const unsigned char *p = armour_bin;
    if (memcmp(p, "DGA1", 4)) return 0;
    memcpy(head, p + 4, sizeof head); p += 12;
    int cn = head[0], pn = head[1];
    if (cn < 1 || cn > 24 || pn < 1 || pn > PLATES) return 0;
    memcpy(colours, p, 4 * cn); p += 4 * cn;
    void *mat = material_of(colours, cn, 0);
    if (!mat) { bad = 0; return 0; }
    skin = il2_hold(mat);
    for (int k = 0; k < pn; k++) {
        int32_t a[3], c[2];
        float m[3];
        memcpy(a, p, 12); memcpy(m, p + 12, 12); memcpy(c, p + 24, 8); p += 32;
        int vn = c[0], tn = c[1];
        if (a[0] < 0 || a[0] > 2 || vn < 3 || vn > 3000 || tn < 3 || tn > 9000) return 0;
        V3 *v = malloc(vn * sizeof *v), *nn = malloc(vn * sizeof *nn);
        float *uv = malloc(vn * 2 * sizeof *uv);
        int *t = malloc(tn * sizeof *t);
        const unsigned char *q = p + 6 * vn, *col = q + 3 * vn, *tri = col + vn;
        void *mesh = 0;
        if (v && nn && uv && t) {
            for (int i = 0; i < vn; i++) {
                int16_t x[3];
                memcpy(x, p + 6 * i, 6);
                v[i] = (V3){ x[0] / 8192.f, x[1] / 8192.f, x[2] / 8192.f };
                nn[i] = (V3){ (signed char)q[3 * i] / 127.f, (signed char)q[3 * i + 1] / 127.f, (signed char)q[3 * i + 2] / 127.f };
                uv[2 * i] = (col[i] + .5f) / cn; uv[2 * i + 1] = .7f;
            }
            for (int i = 0; i < tn; i++) { uint16_t x; memcpy(&x, tri + 2 * i, 2); t[i] = x; }
            mesh = mesh_raw(v, nn, uv, vn, t, tn);
        }
        free(v); free(nn); free(uv); free(t);
        if (!mesh) return 0;
        shapes[shapes_n].bone = a[0]; shapes[shapes_n].red = a[1] == 1; shapes[shapes_n].part = a[2]; shapes[shapes_n].mid = (V3){ m[0], m[1], m[2] }; shapes[shapes_n++].mesh = il2_hold(mesh);
        p = tri + 2 * tn;
    }
    bad = 0;
    return 1;
}
static void dress(void)
{
    static const int on[3] = { 0, 1, 4 };
    void *a = arm();
    if (!a || il2_held(dressed) == a || !shapes_ready()) return;
    il2_drop(dressed); dressed = il2_hold(a);
    while (plates_n) drop(&plates[--plates_n].go);
    for (int i = 0; i < shapes_n; i++) {
        int part = shapes[i].part;
        void *b = bone_(on[shapes[i].bone]);
        if (!b || (!shapes[i].red && (part < 2 ? legs >> part & 1 : part - 2 < nape_n))) continue;      // it is off already
        void *go = thing("DoggoLeveling_Plate", b, shapes[i].mid, il2_held(shapes[i].mesh), il2_held(skin)), *tr = go_transform(go);
        if (!tr) continue;
        tr_local(tr, shapes[i].mid); tr_turn(tr, qturn(0, 0, 0));
        memset(&plates[plates_n], 0, sizeof *plates);
        plates[plates_n].go = il2_hold(go); plates[plates_n].part = part; plates[plates_n++].red = shapes[i].red;
    }
}
static int solid_plates(void) { int n = 0; for (int i = 0; i < plates_n; i++) n += !plates[i].red && !plates[i].until; return n; }
/// Armour that is broken comes off in its segments and falls.
static void breaks(int seen)
{
    int n = 0;
    for (int i = plates_n - 1; i >= 0; i--) {
        int part = plates[i].part;
        if (plates[i].red || plates[i].until > 0 || (part < 2 ? !(legs >> part & 1) : part - 2 >= nape_n)) continue;
        void *go = il2_held(plates[i].go), *tr = il2_alive(go) ? go_transform(go) : 0;
        if (!tr || !seen) { drop(&plates[i].go); plates[i] = plates[--plates_n]; continue; }
        void *r = m_rot ? il2_call(m_rot, tr, 0) : 0, *b = bone_(part < 2 ? part : 4);
        V3 at = game_pos(tr), away = b ? vsub(at, game_pos(b)) : (V3){ 0, 0, 0 };
        away.y = 0;
        plates[i].at = at; plates[i].q = r ? UNBOX(r, Q4) : qturn(0, 0, 0);
        static void *m_loose;                                // off his bone, and it stays where it is
        unsigned char stay = 1;
        void *l[] = { 0, &stay };
        if (!m_loose) m_loose = il2_method(il2_class("UnityEngine", "Transform"), "SetParent", 2, 0);
        if (m_loose) il2_call(m_loose, tr, l);
        plates[i].way = vup(vmul(vunit(away), rnd(3, 7)), rnd(1, 5)); plates[i].spin = vmul(vunit(rball()), rnd(90, 320)); plates[i].until = now_s() + rnd(2.6f, 3.6f);
        if (n++) continue;
        air_add(&(Air){ AIR_GLOW, 1, at, { 0, 0, 0 }, .25f, 3, 5, 0, 0, 0, 0xFFE0A0C0 });
        for (int k = 0; k < 4; k++) beast_bit(M_BROCK, at, vup(vmul(rball(), 8), 5), 1.6f, rnd(.2f, .5f), .05f, 1);
        sfx("crash", at, 1, 40, 1.3f); sfx("tink", at, 1, 30, .55f);
    }
}
/// They fall, jump once more and lie there for a moment.
static void falls(float dt)
{
    for (int i = plates_n - 1; i >= 0; i--) {
        if (plates[i].until <= 0) continue;
        void *go = il2_held(plates[i].go);
        if (!il2_alive(go) || now_s() > plates[i].until) { drop(&plates[i].go); plates[i] = plates[--plates_n]; continue; }
        V3 *w = &plates[i].way, *at = &plates[i].at, s = plates[i].spin;
        w->y -= 16 * dt; *at = vadd(*at, vmul(*w, dt));
        if (at->y < .4f && w->y < 0) { at->y = .4f; *w = (V3){ w->x * .4f, w->y * -.25f, w->z * .4f }; plates[i].spin = vmul(s, .35f); }
        plates[i].q = qmul(qturn(s.x * dt, s.y * dt, s.z * dt), plates[i].q);
        game_place(go_transform(go), *at, plates[i].q);
    }
}

// ---- the hard Armoured Titan: the host's black flare calls him, and the switch in the menu is on ----

int shigan_hard(void) { return mode == BOSS; }
/// For the menu: he is here, and what to do now.
const char *shigan_hard_status(void)
{
    static char s[160];
    if (mode != BOSS) return "";
    if (state == BEATEN) return "The Armoured Titan is beaten!";
    plates_line(s, sizeof s);
    return s;
}
static void boss_send(int sure)
{
    double t = now_s();
    b_soon = 0; b_next_send = t + .25;
    float f[B_NUMBERS] = { b_run, state, (float)(t - state_at), legs | (down() ? 4 : 0), leg_hit[0], leg_hit[1], muscle[0], muscle[1], nape_n, nape_left / nape_all(), view, down_until > t ? (float)(down_until - t) : 0 };
    net_msg(sure, 0, "armh", "iF", 0, f, B_NUMBERS);
}
/// The host: has the game called him? Then he wears his plates, if the switch is on.
static void look(void)
{
    static void *f_his, *f_dying, *m_get;
    double t = now_s();
    unsigned char yes = 1;
    if (t < next_look) return;
    next_look = t + B_LOOKS;
    if (!f_his) { f_his = il2_field(il2_class("", "PlayerManager"), "armouredTitan"); f_dying = il2_field(k_arm, "dying"); m_get = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponentInChildren", 2, "Type"); }
    void *pm = game_player(), *go = pm && f_his ? il2_ref(pm, f_his) : 0;
    if (!il2_alive(go)) { il2_drop(known); known = 0; return; }
    if (il2_held(known) == go) return;
    il2_drop(known); known = il2_hold(go);
    if (!am_host || solo_on() || mode != NONE || phase != OFF || !hard_of(HARD_ARMOURED)) return;
    void *c[] = { t_arm, &yes }, *a = m_get ? il2_call(m_get, go, c) : 0;
    if (!il2_alive(a) || il2_bool(a, f_dying)) return;
    plates_start(BOSS);
    arm_h = il2_hold(a); view = photon_id(a);
    b_run = 1 + rand() % ((1 << 20) - 1); state = FIGHTS; state_at = t; mine = found = 1;
    spears_refill();
    frost_announce("The Armoured Titan wears his armour! Spears at his legs, then cut behind his knee");
    boss_send(1);
}
static void boss_beaten(void)
{
    state = BEATEN; state_at = now_s();
    pr_put("hard_armoured", pr_get("hard_armoured") + 1);
    frost_announce("The Armoured Titan is beaten!");
    boss_send(1);
}
/// Over for me. for_good: the host has said so, or he is gone: nothing that is still on its way brings it back.
static void boss_over(int for_good)
{
    if (for_good) ended = b_run;
    plates_clear();
    spears_refill();                                         // those who have their own keep them, and full
}
/// He is gone, or another game begins: over for everybody.
static void plates_end(void)
{
    if (mode != BOSS) return;
    if (am_host && mine) net_msg(1, 0, "armh", "ii", 2, 0);
    boss_over(1);
}
static int plates_message(int from, int host, void **d, int n)
{
    if (n < 3 || !il2_is(d[1], "Int32")) return 1;
    int op = UNBOX(d[1], int32_t);
    double t = now_s();
    if (op == 0 && host && !am_host && il2_is(d[2], "Single[]") && il2_count(d[2]) >= B_NUMBERS) {
        float f[B_NUMBERS];
        memcpy(f, il2_items(d[2]), sizeof f);
        for (int i = 0; i < B_NUMBERS; i++) if (!isfinite(f[i]) || fabsf(f[i]) > 1e9f) return 1;
        int s = (int)f[1], r = (int)f[0], bits = (int)f[3];
        if (mode == GAME || phase != OFF || (s != FIGHTS && s != BEATEN) || r == ended || !r) return 1;
        int fresh = mode != BOSS || r != b_run;
        if (fresh) { plates_start(BOSS); b_run = r; found = 0; spears_refill(); }
        int was_legs = legs, was_nape = nape_n, was = fresh ? 0 : state;
        if (s != state || fabsf((float)(t - state_at) - f[2]) > 1) state_at = t - fmaxf(0, f[2]);
        state = s; legs = bits & 3;
        leg_hit[0] = (int)f[4]; leg_hit[1] = (int)f[5]; muscle[0] = f[6]; muscle[1] = f[7]; nape_n = (int)clampf(f[8], 0, NAPE_SPEARS); nape_left = f[9]; view = (int)f[10];
        down_until = f[11] > 0 ? t + f[11] : 0;
        b_heard = t;
        if (was_legs != legs || was_nape != nape_n) breaks(!fresh);
        if (fresh && s == FIGHTS) tell("The Armoured Titan wears his armour. You have thunder spears at your hips");
        if (s == BEATEN && was == FIGHTS) pr_put("hard_armoured", pr_get("hard_armoured") + 1);      // I was in the fight
    } else if (op == 1 && am_host && mode == BOSS && n > 3 && il2_is(d[2], "Int32") && il2_is(d[3], "Vector3")) spear_from(from, UNBOX(d[2], int32_t), UNBOX(d[3], V3));
    else if (op == 2 && host && !am_host && mode == BOSS) boss_over(1);
    return 1;
}
/// Every frame, for the hard one: the host leads him, the others listen.
static void plates_tick(float dt)
{
    double t = now_s();
    if (!in_room || !game_player()) { il2_drop(known); known = 0; if (mode == BOSS) plates_clear(); return; }
    look();
    if (mode != BOSS || dt <= 0) return;
    find(); dress(); falls(dt > .1f ? .1f : dt);
    if (am_host) {
        if (!mine || (found && !arm()) || (state == BEATEN && t - state_at > B_WINS)) { plates_end(); return; }      // I am the new host, he has escaped or he is dead
        if (t > b_next_full) { b_next_full = t + 2; boss_send(1); } else if (b_soon || t > b_next_send) boss_send(b_soon);
    } else if (found && !arm()) boss_over(1);
    else if (t - b_heard > B_SILENT) boss_over(0);
}
