// Crystal Caverns, both kinds of it: the new look of the two halls (rock with depth, moss, wet stone, crystals of many colours that light the rock beside them, water,
// mist, rays and drops), for you alone; and Deep Caverns, which the host switches: the same map with many more caves around it and five more levels below it, twenty halls and
// 25 km of tunnels down to 450 metres, joined to the old halls by ten openings and two chimneys. Each lies in a file of its own, made by tools/cave. The deeper, the darker.
// The light is painted on the corners, so there is no lamp that costs time. What you can't see from the room you are in is not drawn, and what lies deep and far away is not
// even in the memory: it is made when you come near. Part of forest.c, after townmap.inc. The same as Cave.cs of
// the PC version, but for the ways of titans: this game cannot work out new ones, so with a Quest as the host titans stay in the old halls.
// cave_pak is 0 with an older Doggo Maps: then town.inc paints the old way
typedef struct { unsigned char which, mat, hard, sides; float mid[3], fine, size; int32_t vn, tn; } CvPiece;      // which: 0 both, 1 only the look, 2 only Deep Caverns
typedef struct { char what[4]; int32_t n, rooms, words, fills, steps, body, shut; float low[3], room; int32_t x, y, z, none2; float at[3], step; int32_t nx, ny, nz, layout; } CvHead;
enum { CV_ROCK, CV_FLOOR, CV_GEM, CV_WATER, CV_BRICK, CV_PLANKS, CV_AIR, CV_MATS };
static const char *const cv_pics[CV_MATS] = { "cave_rock", "cave_floor", "cave_gem", "cave_water", "cave_brick", "cave_planks", "cave_air" };
#define CV_LAYOUT 3                                              // which Deep Caverns these are, the same as Cave.Layout: players with others don't share them. "dgCave" = 1 was how it was said before, "dgDeep" has the number now
#define CV_PIECES 1900
#define CV_FILLS 96
#define CV_BOXES 6                                               // boxes that fill up: always at the stations nearest to me
#define CV_JOBS 6
static unsigned char *cv_raw;                                    // the file, unpacked
static const CvHead *cv_h;
static const CvPiece *cv_piece;
static const float *cv_fill;
static const unsigned char *cv_see, *cv_table, *cv_can;
static int cv_at[CV_PIECES];
static struct { uint32_t go, mesh, rend, solid; signed char ready, seen; } cv_p[CV_PIECES];
typedef struct { int piece, state; V3 *v; float *uv, *c; int *t; V3 lo, hi; } CvJob;      // state: 0 free, 1 wanted, 2 ready. lo, hi: the box it lies in
static V3 cv_lo[CV_PIECES], cv_hi[CV_PIECES];
static CvJob cv_job[CV_JOBS];
static pthread_mutex_t cv_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv_wake = PTHREAD_COND_INITIALIZER;
static volatile int cv_ask_read, cv_was_read;                    // 0 not yet, 1 there, -1 broken
static const float *cv_box;                                      // of each piece, in deep.pak only: where it lies, known before it is made
static float cv_far[CV_PIECES];                                  // how far away each piece is
static double cv_used[CV_PIECES];
static signed char cv_need[CV_PIECES];
static uint32_t cv_mat[CV_MATS], cv_tex[CV_MATS], cv_gone[3], cv_wall, cv_off[300], cv_drops, cv_drops_mesh, cv_fills[CV_BOXES], cv_level, cv_sun;
static int cv_fill_at[CV_BOXES];
static V3 cv_level_at, cv_level_size;
static float cv_dim = 1, cv_sun_was;
static int cv_off_n;                                             // what the game would let you bump into where there is nothing to see now
static int cv_other, cv_up, cv_shown, cv_says = -1, cv_bad, cv_room = -1, cv_mat_n, cv_lit;      // cv_up: 0 nothing, 1 the look, 2 Deep Caverns
static double cv_next, cv_began, cv_look, cv_lost;
static V3 cv_good;
static float cv_was[9];                                          // the mist and the light of the map
static char cv_where[60];

static int cv_which(void) { int w = !cave_pak || !maps_in() ? 0 : in_room ? cv_says : pr_get("set_deep_cave"); return (w == 2 && !cave3_pak) || (w == 1 && !deep_pak) || w < 0 || w > 2 ? 0 : w; }      // 0 off, 1 Deep Caverns, 2 Ember Caverns
int  cave_deep(void) { return cv_which() == 1; }
int  cave_ember(void) { return cv_which() == 2; }
int  cave_blue(void) { return cave4_pak && maps_in() && pr_get("set_cave_blue") == 1; }      // the old map in blue crystal, for me alone
int  cave_deep_can(void) { return deep_pak != 0; }
int  cave_deep_here(void) { return (cv_up == 2 || cv_up == 3) && cv_shown; }
static int cv_map(void) { return strstr(map_name(), "CrystalCaves") != 0; }
static int cv_want(void) { return !cave_pak || !cv_map() ? 0 : cave_ember() ? 3 : cave_deep() ? 2 : cave_blue() ? 4 : cave_looks() ? 1 : 0; }
const char *cave_deep_status(void) { return !maps_in() ? "Needs Doggo Maps" : !deep_pak ? "Needs a newer Doggo Maps" : !cave_deep() ? cv_other ? "The host has other ones: one of you needs the newest Doggo Maps" : "Off" : cv_bad ? "It could not be built" : cave_deep_here() || !cv_map() ? "ON" : "Being built"; }
const char *cave_ember_status(void) { return !maps_in() ? "Needs Doggo Maps" : !cave3_pak ? "Needs a newer Doggo Maps" : !cave_ember() ? "Off" : cv_bad ? "It could not be built" : cave_deep_here() || !cv_map() ? "ON" : "Being built"; }
static void cv_tell(int to) { room_put("dgCave", net_int(to == 2 ? 2 : 0), "dgDeep", net_int(to == 1 ? CV_LAYOUT : 0)); }
static void cv_choose(int which)
{
    if (maps_need()) return;
    if (which == 2 ? !cave3_pak : !deep_pak) { note("%s Caverns need a newer Doggo Maps", which == 2 ? "Ember" : "Deep"); return; }
    if (!forest_mine()) { note("Only the host can switch the map. You can use the new look"); return; }
    int to = cv_which() == which ? 0 : which;
    pr_put("set_deep_cave", to);
    if (in_room) { cv_tell(to); cv_says = to; }
    cv_next = 0; cv_bad = 0;
    note("%s Caverns: %s%s", which == 2 ? "Ember" : "Deep", to ? "ON" : "off", to && !cv_map() ? ". Go to the map Crystal Caverns to see them" : "");
}
const char *cave_blue_status(void) { return !maps_in() ? "Needs Doggo Maps" : !cave4_pak ? "Needs a newer Doggo Maps" : !cave_blue() ? "Off" : cv_which() ? "ON, when the other caves are off" : cv_bad ? "It could not be painted" : "ON"; }
void cave_blue_switch(void)
{
    if (maps_need()) return;
    if (!cave4_pak) { note("Blue crystals need a newer Doggo Maps"); return; }
    pr_put("set_cave_blue", !cave_blue());
    cv_next = 0; cv_bad = 0;
    note("Blue crystals: %s%s", cave_blue() ? "ON" : "off", cave_blue() && !cv_map() ? ". You see them on the map Crystal Caverns" : "");
}
static const char *cv_pic(int i) { return i == CV_GEM && cv_up == 4 ? "cave_blue" : cv_pics[i]; }
void cave_deep_switch(void) { cv_choose(1); }
void cave_ember_switch(void) { cv_choose(2); }
static void cv_ask(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + .5;
    void *v = in_room ? room_prop("dgCave") : 0;
    int n = il2_is(v, "Int32") ? UNBOX(v, int32_t) : -1;
    v = in_room ? room_prop("dgDeep") : 0;
    int d = il2_is(v, "Int32") ? UNBOX(v, int32_t) : 0;
    cv_other = n == 1 || (n <= 0 && d > 0 && d != CV_LAYOUT);    // an older mod has the old Deep Caverns on, or a newer one others: their walls are not mine
    cv_says = n == 2 ? 2 : cv_other ? 0 : d == CV_LAYOUT ? 1 : n;
    if (cv_says < 0 && am_host && in_room && cave_pak && ((pr_get("set_deep_cave") == 1 && deep_pak) || (pr_get("set_deep_cave") == 2 && cave3_pak))) { cv_says = pr_get("set_deep_cave"); cv_tell(cv_says); }      // a new server, and the host has it on
}

// ---- the file ----
static const unsigned char *cv_src;                              // the file that is read: cave.pak for the look, deep.pak, or cave3.pak for Ember Caverns
static int cv_read(void)
{
    if (cv_raw) return 1;
    int32_t raw;
    memcpy(&raw, cv_src, 4);
    unsigned char *d = malloc(raw);
    if (!d || !unpack(cv_src + 4, 1 << 24, d, raw)) { free(d); return 0; }
    const CvHead *h = (const CvHead *)d;
    int two = !memcmp(h->what, "CAV2", 4);
    if ((memcmp(h->what, "CAV1", 4) && !two) || (two && h->layout != CV_LAYOUT) || h->n > CV_PIECES || h->n < 1 || h->fills > CV_FILLS) { free(d); return 0; }
    cv_piece = (const CvPiece *)(h + 1);
    cv_fill = (const float *)(cv_piece + h->n);
    cv_box = two ? cv_fill + h->fills * 4 + h->steps * 7 + h->shut * 7 : 0;
    cv_see = (const unsigned char *)(two ? cv_box + h->n * 6 : cv_fill + h->fills * 4 + h->steps * 7);
    cv_table = cv_see + h->rooms * h->words * 4;
    cv_can = cv_table + h->x * h->y * h->z * 2;
    int at = (int)(cv_can - d) + (h->nx * h->ny * h->nz + 7) / 8;
    for (int i = 0; i < h->n; i++) { cv_at[i] = at; at += cv_piece[i].vn * (cv_piece[i].sides ? 10 : 13) + cv_piece[i].tn * 6; }
    if (at != raw) { free(d); return 0; }
    for (int i = 0; two && i < h->n; i++) { const float *b = cv_box + i * 6; cv_lo[i] = (V3){ b[0], b[1], b[2] }; cv_hi[i] = (V3){ b[3], b[4], b[5] }; }
    cv_h = h;
    cv_raw = d;
    return 1;
}
#define CV_NUM(n, rows, row) (short)(d[(row) * (n) + i] | d[((rows) + (row)) * (n) + i] << 8)
/// All the numbers of a piece, on another core. Every number is how far it is from the one before; the picture lies on rock from one of three sides.
static void cv_make(CvJob *j)
{
    const CvPiece *q = &cv_piece[j->piece];
    const unsigned char *d = cv_raw + cv_at[j->piece];
    int n = q->vn, tn = q->tn * 3;
    V3 *v = j->v = malloc(n * sizeof *v);
    float *uv = j->uv = malloc(n * 2 * sizeof *uv), *c = j->c = malloc(n * 3 * sizeof *c);
    int *t = j->t = malloc(tn * sizeof *t);
    if (!v || !uv || !c || !t) { free(j->v); j->v = 0; return; }
    short x = 0, y = 0, z = 0;
    for (int i = 0; i < n; i++) {
        x = (short)(x + CV_NUM(n, 3, 0)); y = (short)(y + CV_NUM(n, 3, 1)); z = (short)(z + CV_NUM(n, 3, 2));
        v[i] = (V3){ x / q->fine, y / q->fine, z / q->fine };
        if (!i) j->lo = j->hi = v[0];
        else {
            if (v[i].x < j->lo.x) j->lo.x = v[i].x; if (v[i].y < j->lo.y) j->lo.y = v[i].y; if (v[i].z < j->lo.z) j->lo.z = v[i].z;
            if (v[i].x > j->hi.x) j->hi.x = v[i].x; if (v[i].y > j->hi.y) j->hi.y = v[i].y; if (v[i].z > j->hi.z) j->hi.z = v[i].z;
        }
    }
    d += 6 * n;
    if (q->sides) {
        for (int i = 0; i < n; i++) { float a = (v[i].x + q->mid[0]) / q->size, b = (v[i].y + q->mid[1]) / q->size, e = (v[i].z + q->mid[2]) / q->size; uv[i * 2] = d[i] ? a : e; uv[i * 2 + 1] = d[i] == 1 ? e : b; }
        d += n;
    } else {
        float s = q->mat == CV_AIR ? 16384 : 1024;
        x = y = 0;
        for (int i = 0; i < n; i++) { x = (short)(x + CV_NUM(n, 2, 0)); y = (short)(y + CV_NUM(n, 2, 1)); uv[i * 2] = x / s; uv[i * 2 + 1] = y / s; }
        d += 4 * n;
    }
    unsigned char k[3] = { 0, 0, 0 };
    for (int i = 0; i < n; i++) for (int a = 0; a < 3; a++) { k[a] = (unsigned char)(k[a] + d[a * n + i]); c[i * 3 + a] = k[a] / 255.f; }
    d += 3 * n;
    for (int i = 0, newest = 0; i < tn; i++) {                   // how far behind the newest corner
        int id = newest - (d[i] | d[tn + i] << 8);
        if (id < 0) id = 0;
        if (id == newest) newest++;
        t[i] = id < n ? id : 0;
    }
}
static void cv_free(CvJob *j) { free(j->v); free(j->uv); free(j->c); free(j->t); memset(j, 0, sizeof *j); }
static void *cv_worker(void *none)
{
    (void)none;
    for (;;) {
        CvJob *j = 0;
        pthread_mutex_lock(&cv_lock);
        for (;;) {
            if (cv_ask_read && !cv_was_read) break;
            for (int i = 0; i < CV_JOBS && !j; i++) if (cv_job[i].state == 1) j = &cv_job[i];
            if (j) break;
            pthread_cond_wait(&cv_wake, &cv_lock);
        }
        pthread_mutex_unlock(&cv_lock);
        if (!j) { int good = cv_read() ? 1 : -1; pthread_mutex_lock(&cv_lock); cv_was_read = good; pthread_mutex_unlock(&cv_lock); continue; }
        cv_make(j);
        pthread_mutex_lock(&cv_lock);
        j->state = 2;
        pthread_mutex_unlock(&cv_lock);
    }
    return 0;
}
static int cv_ready(void)                                        // 1: the file is there, 0: not yet, -1: it is broken
{
    static int runs;
    if (!runs) { pthread_t p; runs = pthread_create(&p, 0, cv_worker, 0) ? -1 : 1; if (runs > 0) pthread_detach(p); }
    if (runs < 0) return -1;
    pthread_mutex_lock(&cv_lock);
    if (!cv_ask_read) { cv_ask_read = 1; pthread_cond_signal(&cv_wake); }
    int r = cv_was_read;
    pthread_mutex_unlock(&cv_lock);
    return r;
}

static void cv_drop(int i) { gone(&cv_p[i].go); gone(&cv_p[i].solid); gone(&cv_p[i].mesh); il2_drop(cv_p[i].rend); cv_p[i].rend = 0; cv_p[i].ready = cv_p[i].seen = 0; }
static void cv_draw(int i, int on)
{
    unsigned char b = on != 0;
    void *a[] = { &b }, *r = il2_held(cv_p[i].rend);
    if (cv_p[i].seen == on || !il2_alive(r)) return;
    cv_p[i].seen = (signed char)on;
    il2_call(m_rend_on, r, a);
}
static int cv_build(CvJob *j)                                    // the numbers become a thing in the game
{
    int g = j->piece;
    const CvPiece *q = &cv_piece[g];
    V3 at = { q->mid[0], q->mid[1], q->mid[2] };
    void *m = j->v ? mesh_raw(j->v, 0, j->uv, q->vn, j->t, q->tn * 3) : 0;
    if (!m) return 0;
    cv_p[g].mesh = il2_hold(m);
    if (!cv_box) { cv_lo[g] = (V3){ j->lo.x + at.x, j->lo.y + at.y, j->lo.z + at.z }; cv_hi[g] = (V3){ j->hi.x + at.x, j->hi.y + at.y, j->hi.z + at.z }; }
    if (cv_lit) corner_light(m, j->c, q->vn);
    void *o = thing("DoggoLeveling_Cave", 0, at, m, il2_held(cv_mat[q->mat])), *r = o ? comp(o, t_rend) : 0;
    if (!r) return 0;
    cv_p[g].go = il2_hold(o);
    cv_p[g].rend = il2_hold(r);
    cv_p[g].seen = 1;
    cv_draw(g, 0);                                               // all of them at once, when the last one is there
    if (q->hard) { void *so = rip_solid(m, at); if (!so) return 0; cv_p[g].solid = il2_hold(so); }
    only_once(m);
    cv_p[g].ready = 1;
    return 1;
}

static int cv_coat(int i)
{
    int k = town_tn;                                             // the picture is mine, not the look's: it must stay when the look goes
    void *t = town_pic(cv_pic(i)), *m;
    if (town_tn > k) { town_tn = k; il2_drop(town_tex[k]); town_tex[k] = 0; }
    if (!t) { say("the caverns: no picture %s", cv_pic(i)); return 0; }
    cv_tex[i] = il2_hold(t);
    m = shaded() ? corner_material(t, 1, 1, 1, i == CV_AIR) : 0;
    if (i != CV_AIR) cv_lit = m != 0;
    if (m && i == CV_AIR) material_queue(m, 3000);
    if (!m && i != CV_AIR) m = picture_material(t, 2000);
    if (m) cv_mat[i] = il2_hold(m);
    return m || i == CV_AIR;
}

// The mist and the light of the whole map: the game itself never changes them, so the engine is asked directly.
static void *cv_eng(const char *name) { char s[64]; snprintf(s, sizeof s, "UnityEngine.RenderSettings::%s", name); return il2_engine(s); }
static void cv_air(int ours)
{
    void *gd = cv_eng("get_fogDensity"), *sd = cv_eng("set_fogDensity"), *gf = cv_eng("get_fogColor_Injected"), *sf = cv_eng("set_fogColor_Injected"), *gl = cv_eng("get_ambientLight_Injected"), *sl = cv_eng("set_ambientLight_Injected");
    float fog[4] = { .030f, .062f, .095f, 1 }, light[4] = { .46f, .55f, .70f, 1 };
    if (cv_up == 3) { fog[0] = .105f; fog[1] = .060f; fog[2] = .045f; light[0] = .72f; light[1] = .56f; light[2] = .48f; }
    if (!gd || !sd || !gf || !sf || !gl || !sl) return;
    if (ours) { cv_was[0] = ((float (*)(void))gd)(); ((void (*)(float *))gf)(cv_was + 1); ((void (*)(float *))gl)(cv_was + 5); }
    ((void (*)(float))sd)(ours ? .0026f : cv_was[0]);
    ((void (*)(float *))sf)(ours ? fog : cv_was + 1);
    ((void (*)(float *))sl)(ours ? light : cv_was + 5);
}

// ---- it gets darker on the way down: the mist, and the light on everything that moves. The rock has it painted on. The same curve as in Cave.cs and deepmesh.py ----
#define CV_DARK .05f                                             // what is left of the light at the very bottom
#define CV_MIST .0026f
#define CV_MIST_DEEP .0062f
#define CV_DROPS 30
static float cv_drops_c[CV_DROPS * 48], cv_drops_dim = 1;
static float cv_dim_at(float y) { float d = clamp01((-4 - y) / 586); return CV_DARK + (1 - CV_DARK) * powf(1 - d, 2.2f); }
static void cv_shine(float v)
{
    static void (*set)(void *, float);                       // the game's own code has no method for it any more
    void *o = il2_held(cv_sun);
    if (!set) set = (void (*)(void *, float))il2_engine("UnityEngine.Light::set_intensity");
    if (set && il2_alive(o)) set(o, v);
}
static void cv_deeper(float y)
{
    static void *t_light, *get;
    float d = cv_up == 2 ? cv_dim_at(y) : 1;
    if (fabsf(d - cv_dim) < .004f && (d < 1 || cv_dim >= 1)) return;
    if (cv_dim >= 1) {
        if (!t_light) { void *k = il2_class("UnityEngine", "Light"); if (k) { t_light = il2_held(il2_hold(il2_type(k))); get = il2_method(k, "get_intensity", 0, 0); } }
        void *go = t_light && get ? find("Environment/Directional Light") : 0, *l = go ? comp(go, t_light) : 0, *v = l ? il2_call(get, l, 0) : 0;
        if (v) { cv_sun = il2_hold(l); cv_sun_was = UNBOX(v, float); }
    }
    cv_dim = d;
    void *sd = cv_eng("set_fogDensity"), *sf = cv_eng("set_fogColor_Injected"), *sl = cv_eng("set_ambientLight_Injected");
    float fog[4] = { .030f * d, .062f * d, .095f * d, 1 }, k = .12f + .88f * d, light[4] = { .46f * k, .55f * k, .70f * k, 1 };
    if (sd) ((void (*)(float))sd)(CV_MIST_DEEP + (CV_MIST - CV_MIST_DEEP) * (d - CV_DARK) / (1 - CV_DARK));
    if (sf) ((void (*)(float *))sf)(fog);
    if (sl) ((void (*)(float *))sl)(light);
    if (cv_sun) { cv_shine(cv_sun_was * d); if (d >= 1) forget(&cv_sun); }
    void *m = il2_held(cv_drops_mesh);
    if (!il2_alive(m) || (fabsf(d - cv_drops_dim) < .06f && d < 1)) return;      // the drops shine by themselves: darker too, in a few steps
    cv_drops_dim = d;
    for (int i = 0; i < CV_DROPS * 16; i++) { cv_drops_c[i * 3] = .23f * d * d; cv_drops_c[i * 3 + 1] = .30f * d * d; cv_drops_c[i * 3 + 2] = .35f * d * d; }
    corner_light(m, cv_drops_c, CV_DROPS * 16);
}

// ---- deeper than the game allows: it takes back to the start whoever leaves a box that ends at the ground ----
#define CV_LOWEST -690.f
static void cv_wider(int on)
{
    void *o = il2_held(cv_level), *tr;
    if (on) {
        o = find("ReloadLevel");
        void *s = o && m_scale ? il2_call(m_scale, go_transform(o), 0) : 0;
        if (!s) return;
        cv_level_size = UNBOX(s, V3);
        cv_level_at = game_pos(go_transform(o));
        cv_level = il2_hold(o);
    }
    if (!il2_alive(o) || !(tr = go_transform(o))) { forget(&cv_level); return; }
    float top = cv_level_at.y + cv_level_size.y / 2;
    game_scale(tr, on ? (V3){ cv_level_size.x, top - CV_LOWEST, cv_level_size.z } : cv_level_size);
    game_place(tr, on ? (V3){ cv_level_at.x, (top + CV_LOWEST) / 2, cv_level_at.z } : cv_level_at, qturn(0, 0, 0));
    if (!on) forget(&cv_level);
}

/// The same box as the game's, unseen: what you see is an outpost of ours, in the file. There are few boxes, and they are always at the stations nearest to me.
static void cv_stations(void)
{
    void *from = find("Refills/Box-Refill"), *q = from ? il2_call(m_turn, go_transform(from), 0) : 0;
    Q4 turn = q ? UNBOX(q, Q4) : qturn(0, 0, 0);
    uint32_t h = from ? il2_hold(from) : 0;
    for (int i = 0; q && i < CV_BOXES && i < cv_h->fills; i++) {
        void *o = cloned(h, (V3){ 0, -660, 0 }, 0, turn), *ot = o ? go_transform(o) : 0;
        cv_fill_at[i] = -1;
        if (!ot) continue;
        cv_fills[i] = il2_hold(o);
        shown(o, 0);
        void *n = il2_call(m_children, ot, 0);
        for (int k = 0, m = n ? UNBOX(n, int32_t) : 0; k < m; k++) { void *a[] = { &k }, *c = il2_call(m_child, ot, a), *g = il2_alive(c) ? il2_call(m_go, c, 0) : 0; go_show(g, 0); }
        game_scale(ot, (V3){ 36, 18, 36 });
    }
    il2_drop(h);
}
static int cv_in(const int *l, int n, int v) { for (int i = 0; i < n; i++) if (l[i] == v) return 1; return 0; }
static void cv_nearest(V3 me)
{
    int near_[CV_BOXES];
    for (int i = 0; i < CV_BOXES; i++) {                         // the nearest station that no box before this one has
        float d = 1e9f;
        near_[i] = -1;
        for (int k = 0; k < cv_h->fills; k++) {
            float x = cv_fill[k * 4] - me.x, y = cv_fill[k * 4 + 1] - me.y, z = cv_fill[k * 4 + 2] - me.z, e = x * x + y * y + z * z;
            if (e < d && !cv_in(near_, i, k)) { d = e; near_[i] = k; }
        }
    }
    for (int i = 0; i < CV_BOXES; i++) {                         // who stands right already stays: a box is not moved for nothing
        if (near_[i] < 0 || cv_in(cv_fill_at, CV_BOXES, near_[i])) continue;
        for (int k = 0; k < CV_BOXES; k++) {
            void *o = il2_held(cv_fills[k]);
            if (!il2_alive(o) || (cv_fill_at[k] >= 0 && cv_in(near_, CV_BOXES, cv_fill_at[k]))) continue;
            const float *f = cv_fill + near_[i] * 4;
            void *tr = go_transform(o), *q = il2_call(m_turn, tr, 0);
            cv_fill_at[k] = near_[i];
            if (q) game_place(tr, (V3){ f[0], f[1] + .9f, f[2] }, UNBOX(q, Q4));
            break;
        }
    }
}

/// Drops that fall from the ceiling around you: one thin shape that slides down, and begins again after 40 metres, where it looks the same.
static void cv_rain(void)
{
    enum { ONE = CV_DROPS, VN = ONE * 16, TN = ONE * 24 };
    static V3 v[VN];
    static float uv[VN * 2], c[VN * 3];
    static int t[TN];
    unsigned s = 4;
    int a = 0, b = 0;
    if (!il2_alive(il2_held(cv_mat[CV_AIR]))) return;
#define RND() ((s = s * 1103515245u + 12345u) >> 16 & 1023) / 1023.f
    for (int i = 0; i < ONE; i++) {
        float x = RND() * 48 - 24, z = RND() * 48 - 24, y = RND() * 40, w = i * 1.7f, p = cosf(w) * .018f, q = sinf(w) * .018f;
        for (int k = 0; k < 4; k++) {
            static const int f[2][6] = { { 0, 1, 2, 0, 2, 3 }, { 0, 2, 1, 0, 3, 2 } };
            float h = y + k / 2 * 40 - 20;
            for (int m = 0; m < 6; m++) t[b++] = a + f[k & 1][m];
            for (int m = 0; m < 4; m++, a++) {
                int side = m == 1 || m == 2 ? 1 : -1, up = m > 1;
                v[a] = (V3){ x + p * side, h + up * .75f, z + q * side };
                uv[a * 2] = side > 0 ? .4f : .1f; uv[a * 2 + 1] = up ? .9f : .1f;
                c[a * 3] = .23f; c[a * 3 + 1] = .30f; c[a * 3 + 2] = .35f;
            }
        }
    }
#undef RND
    void *m = mesh_raw(v, 0, uv, VN, t, TN), *o;
    if (!m) return;
    cv_drops_mesh = il2_hold(m); cv_drops_dim = 1;
    corner_light(m, c, VN);
    if ((o = thing("DoggoLeveling_Drops", 0, (V3){ 0, 0, 0 }, m, il2_held(cv_mat[CV_AIR])))) cv_drops = il2_hold(o);
}

static void *cv_col_on(void) { static void *m; if (!m) m = il2_method(il2_class("UnityEngine", "Collider"), "set_enabled", 1, 0); return m; }
static void cv_take_off(void *c)
{
    unsigned char no = 0;
    void *a[] = { &no };
    if (!il2_alive(c) || !cv_col_on() || cv_off_n >= 300) return;
    cv_off[cv_off_n++] = il2_hold(c);
    il2_call(cv_col_on(), c, a);
}
static void cv_show(void)
{
    static const char *const old[] = { "Walls", "Columns1", "Columns2" };
    unsigned char no = 0;
    void *a[] = { &no };
    cv_shown = 1;
    for (int i = 0; i < 3; i++) { void *r = comp(find(old[i]), t_rend); if (r) { cv_gone[i] = il2_hold(r); il2_call(m_rend_on, r, a); } }
    tm_field(0);                                                 // still there to stand on
    for (int i = 1; i < 3 && cv_up != 4; i++) cv_take_off(comp(find(old[i]), t_meshcol));      // our pillars are solid themselves, up to the last branch
    if (cv_up == 3 && m_objects) {                               // the middle of its pillars
        static void *cap;
        if (!cap) cap = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "CapsuleCollider"))));
        void *a2[] = { cap }, *all = cap ? il2_call(m_objects, 0, a2) : 0;
        for (int i = 0, n = all ? (int)il2_count(all) : 0; i < n; i++) {
            void *c = il2_items(all)[i], *go = il2_alive(c) ? il2_call(m_go, c, 0) : 0;
            void *sc = go && m_scale ? il2_call(m_scale, go_transform(go), 0) : 0;
            if (sc && UNBOX(sc, V3).y > 50) cv_take_off(c);      // nothing else on this map is so tall
        }
    }
    if (cv_up == 2) {
        void *w = comp(find("Walls"), t_meshcol);
        if (w && cv_col_on()) { cv_wall = il2_hold(w); il2_call(cv_col_on(), w, a); }      // now the openings are open
        static void *t_ground;                                   // the game's flat ground lies through the whole map: our floors carry instead
        void *g = find("Environment/CrystalCavesTerrain"), *k = t_ground ? 0 : il2_class("UnityEngine", "TerrainCollider");
        if (k) t_ground = il2_held(il2_hold(il2_type(k)));
        if (g) { cv_take_off(comp(g, t_meshcol)); if (t_ground) cv_take_off(comp(g, t_ground)); }
        cv_wider(1);
        cv_stations();
    }
    cv_air(1);
    cv_dim = 1;
    cv_rain();
    cv_room = -1; cv_look = 0;
}
static int cv_in_halls(V3 p) { return p.y > -1 && p.y < 112 && (hypotf(p.x + 1, p.z + 27) < 252 || hypotf(p.x, p.z - 596) < 252 || (fabsf(p.x) < 19 && p.z > 200 && p.z < 340)); }
// ---- the secret cinema: a film of 112 pictures, 7 a second, all on one sheet. The same as in Cave.cs; everyone sees the same moment, by the clock of the server ----
static uint32_t cv_film, cv_film_mesh, cv_film_mat, cv_film_tex;
static int cv_film_i = -1, cv_film_bad;
static const V3 cv_screen = { -53.094f, -585.009f, 589.940f }, cv_looks = { 0.925f, -0.000f, -0.380f };
static int cv_film_up(void)
{
    int k = town_tn;
    void *t = town_pic("cave_film"), *m = t ? picture_material(t, 2000) : 0;
    if (town_tn > k) { town_tn = k; il2_drop(town_tex[k]); town_tex[k] = 0; }
    if (!m) return 0;
    V3 side = vmul((V3){ cv_looks.z, 0, -cv_looks.x }, 8.80f), up = { 0, 4.95f, 0 }, v[4] = { vsub(side, up), vadd(side, up), vsub(up, side), vsub(vmul(side, -1), up) };
    const float w = 254 / 2048.f, h = 142 / 2048.f, uv[8] = { 0, 0, 0, h, w, h, w, 0 };      // one picture, without its very edge
    const int tr[6] = { 0, 1, 2, 0, 2, 3 };
    void *mesh = mesh_raw(v, 0, uv, 4, tr, 6), *o = mesh ? thing("DoggoLeveling_Film", 0, vadd(cv_screen, vmul(cv_looks, .05f)), mesh, m) : 0;
    if (!o) return 0;
    cv_film_tex = il2_hold(t); cv_film_mat = il2_hold(m); cv_film_mesh = il2_hold(mesh); cv_film = il2_hold(o);
    return 1;
}
static double room_time(void) { static void *m; if (!m) m = il2_method(il2_class("Photon.Pun", "PhotonNetwork"), "get_Time", 0, 0); void *v = m ? il2_call(m, 0, 0) : 0; return v ? UNBOX(v, double) : now_s(); }
static void cv_film_off(void) { gone(&cv_film); gone(&cv_film_mesh); gone(&cv_film_mat); gone(&cv_film_tex); cv_film_i = -1; }
static void cv_play(V3 me, void *shift)
{
    if (cv_up != 2 || vdist(me, cv_screen) > 60) { if (cv_film) cv_film_off(); return; }      // four megabytes: only while I am near
    if (!cv_film) { if (cv_film_bad || !cv_film_up()) { cv_film_bad = 1; return; } }
    double now = in_room ? room_time() : now_s();
    int i = (int)fmod(now * 7, 112);
    if (i == cv_film_i || i < 0) return;
    if (!i) sfx("cavefilm", cv_screen, .9f, 14, 1);
    cv_film_i = i;
    float h[2] = { (i % 8 * 256 + 1) / 2048.f, 1 - ((i / 8 + 1) * 144 - 1) / 2048.f };
    void *a[] = { h }, *m = il2_held(cv_film_mat);
    if (shift && il2_alive(m)) il2_call(shift, m, a);
}
static void cv_down(void)
{
    if (!cv_up) return;
    unsigned char yes = 1;
    void *a[] = { &yes }, *w = il2_held(cv_wall);
    int here = 0;                                                // not when another level is there already
    for (int i = 0; i < 3; i++) { void *r = il2_held(cv_gone[i]); if (il2_alive(r)) { here = 1; il2_call(m_rend_on, r, a); } forget(&cv_gone[i]); }
    if (il2_alive(w) && cv_col_on()) il2_call(cv_col_on(), w, a);
    forget(&cv_wall);
    for (int i = 0; i < cv_off_n; i++) { void *c = il2_held(cv_off[i]); if (il2_alive(c) && cv_col_on()) il2_call(cv_col_on(), c, a); forget(&cv_off[i]); }
    cv_off_n = 0;
    if (here) {
        V3 me;
        void *s = find("PlayerSpawn");
        tm_field(1);
        cv_air(0);
        if (cv_up == 2 && s && my_place(&me) && !inside() && !cv_in_halls(me) && me.y < 250) teleport(game_pos(go_transform(s)), 1);      // the new caves close: whoever is in them stands at the start again
    }
    if (here) cv_wider(0);                                       // after that: who leaves the box is taken back by the game
    else forget(&cv_level);
    if (cv_sun) { cv_shine(cv_sun_was); forget(&cv_sun); }
    cv_dim = 1;
    for (int i = 0; i < CV_BOXES; i++) gone(&cv_fills[i]);
    gone(&cv_drops); gone(&cv_drops_mesh); cv_film_off(); cv_film_bad = 0;
    for (int i = 0; i < CV_PIECES; i++) if (cv_p[i].go || cv_p[i].mesh) cv_drop(i);
    for (int i = 0; i < CV_MATS; i++) { gone(&cv_mat[i]); gone(&cv_tex[i]); }
    cv_up = cv_shown = cv_mat_n = 0; cv_room = -1; cv_lost = 0;
}

static int cv_room_at(V3 p)
{
    int x = (int)floorf((p.x - cv_h->low[0]) / cv_h->room), y = (int)floorf((p.y - cv_h->low[1]) / cv_h->room), z = (int)floorf((p.z - cv_h->low[2]) / cv_h->room);
    if (x < 0 || y < 0 || z < 0 || x >= cv_h->x || y >= cv_h->y || z >= cv_h->z) return -1;
    const unsigned char *t = cv_table + ((x * cv_h->y + y) * cv_h->z + z) * 2;
    int r = t[0] | t[1] << 8;
    return r == 0xffff ? -1 : r;
}
static int cv_can_be(V3 p)                                       // is there any cave at all
{
    int x = (int)floorf((p.x - cv_h->at[0]) / cv_h->step), y = (int)floorf((p.y - cv_h->at[1]) / cv_h->step), z = (int)floorf((p.z - cv_h->at[2]) / cv_h->step);
    if (x < 0 || y < 0 || z < 0 || x >= cv_h->nx || y >= cv_h->ny || z >= cv_h->nz) return 0;
    int i = (x * cv_h->ny + y) * cv_h->nz + z;
    return cv_can[i / 8] >> (i & 7) & 1;
}
// ---- the way between the two halls: the game's own, a straight tunnel along z, 18 metres wide and 30 high. The file knows what is seen from each room of 32 metres,
// but through this tunnel you look 600 metres far into the other hall, on a line that few of its rooms have (and in two of the three files none: there the tunnel was
// rock). So that is worked out here, for where the eye is right now: a piece of the other side is drawn when a straight line from the eye to its box fits through the
// tunnel. Nothing else of the other hall is: away from that line it costs what it did. (Pieces are wide and lie through each other, so a finer test than the box draws
// no less.) The same numbers as Cave.cs. ----
#define CV_TUN_A 237.f
#define CV_TUN_B 326.f
#define CV_TUN_L -13.f                                           // a little more than the walls: -9.6..9, 6..36.5
#define CV_TUN_R 13.f
#define CV_TUN_LOW 2.5f
#define CV_TUN_HIGH 41.f
typedef struct { int any, far; float z, x, y, xa, xb, ya, yb, fxa, fxb, fya, fyb; } CvSight;      // looking one way: how steep a line may be to the side and upwards, into the tunnel and out of its far end
static CvSight cv_ahead, cv_back;
static CvSight cv_aim(float z, float x, float y, float near, float far)
{
    CvSight s = { 0, 0, z, x, y, -1e6f, 1e6f, -1e6f, 1e6f, 0, 0, 0, 0 };
    if (z >= far) return s;                                      // behind it: the file knows this side
    if (z > near) { if (x < CV_TUN_L || x > CV_TUN_R || y < CV_TUN_LOW || y > CV_TUN_HIGH) return s; }      // beside the tunnel, in rock or in another cave
    else { float d = fmaxf(near - z, .01f); s.xa = (CV_TUN_L - x) / d; s.xb = (CV_TUN_R - x) / d; s.ya = (CV_TUN_LOW - y) / d; s.yb = (CV_TUN_HIGH - y) / d; }
    float e = fmaxf(far - z, .01f);
    s.fxa = fmaxf(s.xa, (CV_TUN_L - x) / e); s.fxb = fminf(s.xb, (CV_TUN_R - x) / e); s.fya = fmaxf(s.ya, (CV_TUN_LOW - y) / e); s.fyb = fminf(s.yb, (CV_TUN_HIGH - y) / e);
    s.any = 1; s.far = s.fxa <= s.fxb && s.fya <= s.fyb;
    return s;
}
static void cv_cut(float a, float b, float *lo, float *hi) { if (a > 1e-7f) *hi = fminf(*hi, b / a); else if (a < -1e-7f) *lo = fmaxf(*lo, b / a); else if (b < 0) *hi = *lo - 1; }      // leaves of lo..hi only where a * d is at most b
static int cv_reach(const CvSight *s, float xa, float xb, float ya, float yb, float d0, float d1, float x0, float x1, float y0, float y1)      // is there a line from the eye, no steeper than allowed, that ends in this box at a depth of d0..d1
{
    if (d0 > d1 || x0 > x1 || y0 > y1) return 0;
    cv_cut(xa, x1 - s->x, &d0, &d1); cv_cut(-xb, s->x - x0, &d0, &d1); cv_cut(ya, y1 - s->y, &d0, &d1); cv_cut(-yb, s->y - y0, &d0, &d1);
    return d0 <= d1;
}
static int cv_through(const CvSight *s, float z0, float z1, V3 lo, V3 hi, float near, float far)
{
    if (!s->any) return 0;
    if (cv_reach(s, s->xa, s->xb, s->ya, s->yb, fmaxf(z0, fmaxf(near, s->z)) - s->z, fminf(z1, far) - s->z, fmaxf(lo.x, CV_TUN_L), fminf(hi.x, CV_TUN_R), fmaxf(lo.y, CV_TUN_LOW), fminf(hi.y, CV_TUN_HIGH))) return 1;      // what lies in the tunnel itself
    return s->far && cv_reach(s, s->fxa, s->fxb, s->fya, s->fyb, fmaxf(z0, far) - s->z, z1 - s->z, lo.x, hi.x, lo.y, hi.y);      // and behind its far end
}
static int cv_sees(int i) { return cv_hi[i].y > 0 && (cv_through(&cv_ahead, cv_lo[i].z, cv_hi[i].z, cv_lo[i], cv_hi[i], CV_TUN_A, CV_TUN_B) || cv_through(&cv_back, -cv_hi[i].z, -cv_lo[i].z, cv_lo[i], cv_hi[i], -CV_TUN_B, -CV_TUN_A)); }
// ---- what has to be there: the old caves always, like the halls; of what lies deeper only what is seen from here or is near. The rest is made when I come closer, on the other core,
// and taken away again when I am gone. ----
#define CV_NEAR 130.f                                            // metres from me to the box of a piece
#define CV_GONE 210.f
#define CV_TOUCH 14.f                                            // this near it must be there at once, whatever it costs: I would fall through
static int cv_mine(int i) { int w = cv_piece[i].which; return !w || w == cv_up; }
static void cv_wants(V3 me, const unsigned char *see)
{
    double now = now_s();
    for (int i = 0; i < cv_h->n; i++) {
        if (!cv_mine(i)) { cv_need[i] = 0; continue; }
        if (!cv_box) { cv_need[i] = 1; cv_far[i] = 0; continue; }
        float x = fmaxf(0, fmaxf(cv_lo[i].x - me.x, me.x - cv_hi[i].x)), y = fmaxf(0, fmaxf(cv_lo[i].y - me.y, me.y - cv_hi[i].y)), z = fmaxf(0, fmaxf(cv_lo[i].z - me.z, me.z - cv_hi[i].z));
        float d = cv_far[i] = sqrtf(x * x + y * y + z * z);
        cv_need[i] = cv_hi[i].y > -1 || d < CV_NEAR || (see && (see[i / 8] >> (i & 7) & 1));
        if (cv_need[i]) cv_used[i] = now;
        else if (cv_p[i].ready && d > CV_GONE && now - cv_used[i] > 5) cv_drop(i);
    }
}
static int cv_at_once(void)                                      // I was taken somewhere else: the ground under me first
{
    for (int i = 0; i < cv_h->n; i++) {
        if (!cv_need[i] || cv_p[i].ready || !cv_piece[i].hard || cv_far[i] > CV_TOUCH) continue;
        CvJob j = { 0 };
        j.piece = i;
        cv_make(&j);
        int ok = cv_build(&j);
        cv_free(&j);
        if (!ok) return 0;
    }
    return 1;
}
static int cv_fetch(float most)                                  // how many are still missing, or -1. most: seconds for it in this frame
{
    double now = now_s();
    int left = 0, busy = 0;
    for (int i = 0; i < CV_JOBS; i++) {                          // what is ready becomes part of the game: a little each time
        CvJob *j = &cv_job[i];
        if (!j->state) continue;
        busy++;
        pthread_mutex_lock(&cv_lock);
        int ready = j->state == 2;
        pthread_mutex_unlock(&cv_lock);
        if (!ready || now_s() - now > most) continue;
        int ok = 1;
        if (!cv_p[j->piece].ready && cv_need[j->piece]) ok = cv_build(j);
        cv_free(j);
        busy--;
        if (!ok) return -1;
    }
    for (int turn = busy; turn <= CV_JOBS; turn++) {             // the nearest first
        int best = -1, i = 0;
        left = 0;
        for (int k = 0; k < cv_h->n; k++) {
            if (!cv_need[k] || cv_p[k].ready) continue;
            left++;
            if (best >= 0 && cv_far[k] >= cv_far[best]) continue;
            int mine = 0;
            for (int q = 0; q < CV_JOBS; q++) if (cv_job[q].state && cv_job[q].piece == k) mine = 1;
            if (!mine) best = k;
        }
        while (i < CV_JOBS && cv_job[i].state) i++;
        if (best < 0 || i == CV_JOBS) break;
        pthread_mutex_lock(&cv_lock);
        cv_job[i].piece = best;
        cv_job[i].state = 1;
        pthread_cond_signal(&cv_wake);
        pthread_mutex_unlock(&cv_lock);
    }
    return left;
}
/// What is seen from here, the water, the drops, and a way back for whoever is where nobody can be.
static void cv_stay(V3 me)
{
    static void *m_shift;
    double now = now_s();
    float s = (float)fmod(now, 1000), h[2] = { fmodf(s * .013f, 1), fmodf(s * .008f, 1) };
    void *w = il2_held(cv_mat[CV_WATER]), *a[] = { h }, *o = il2_held(cv_drops);
    if (!m_shift) m_shift = il2_method(il2_class("UnityEngine", "Material"), "set_mainTextureOffset", 1, 0);
    if (m_shift && il2_alive(w)) il2_call(m_shift, w, a);
    if (il2_alive(o)) game_place(go_transform(o), (V3){ roundf(me.x / 12) * 12, roundf(me.y / 40) * 40 + 20 - fmodf(s * 15, 40), roundf(me.z / 12) * 12 }, qturn(0, 0, 0));
    cv_play(me, m_shift);
    if (cv_box && cv_fetch(.004f) < 0) { cv_bad = 1; cv_down(); say("the caverns: a piece could not be built"); return; }
    if (now < cv_look) return;
    cv_look = now + .06;
    V3 eye = me;
    Q4 turn;
    if (!my_eyes(&eye, &turn)) eye = me;
    int r = cv_room_at(eye);
    if (r < 0) r = cv_room;                                      // between two rooms: what the last one saw
    cv_room = r;
    cv_ahead = cv_aim(eye.z, eye.x, eye.y, CV_TUN_A, CV_TUN_B); cv_back = cv_aim(-eye.z, eye.x, eye.y, -CV_TUN_B, -CV_TUN_A);
    const unsigned char *see = r >= 0 ? cv_see + r * cv_h->words * 4 : 0;
    int away = inside() || me.y > 250;
    if (cv_box) { cv_wants(me, away ? 0 : see); if (!away && !cv_at_once()) { cv_bad = 1; cv_down(); say("the caverns: a piece could not be built"); return; } }
    for (int i = 0; i < cv_h->n; i++) {
        if (!cv_p[i].ready) continue;
        int on = !see || (see[i / 8] >> (i & 7) & 1) || cv_sees(i);
        if (cv_p[i].seen != on) cv_draw(i, on);
    }
    if (cv_up != 2) return;
    cv_deeper(away ? 0 : eye.y);
    static double box_next;
    if (!away && (now > box_next || box_next > now + 1)) { box_next = now + .5; cv_nearest(me); }
    if (away) { cv_lost = 0; return; }
    if (cv_can_be(vup(me, 1))) { float y; cv_lost = 0; if (ground(vup(me, .3f), 3, me.y, &y)) cv_good = me; return; }
    if (!cv_lost) { cv_lost = now; return; }
    if (now - cv_lost < 1.5 || (!cv_good.x && !cv_good.z)) return;
    if (teleport(vup(cv_good, .5f), 1)) cv_lost = 0;
}

static void cave_tick(void)
{
    if (!cave_pak) return;
    const char *map = map_name();
    double now = now_s();
    cv_ask();
    if (strcmp(cv_where, map)) { cv_down(); snprintf(cv_where, sizeof cv_where, "%s", map); cv_bad = 0; cv_next = now + .3; cv_began = now; memset(&cv_good, 0, sizeof cv_good); }
    if (cv_shown && cv_gone[0] && !il2_alive(il2_held(cv_gone[0]))) { cv_down(); cv_next = now + 1; cv_began = now; }      // the same level was loaded once more
    V3 me;
    if (!my_place(&me)) return;
    if (cv_shown) cv_stay(me);
    if (now < cv_next) return;
    int want = cv_want();
    if (cv_up && want != cv_up) { cv_down(); cv_began = now; }
    if (!want || cv_bad) { cv_next = now + .4; return; }
    if (cv_shown) { cv_next = now + .4; return; }
    cv_next = 0;
    if (!cv_up) { town_ready(); cv_up = want; }
    const unsigned char *src = cv_up == 2 ? deep_pak : cv_up == 3 ? cave3_pak : cv_up == 4 ? cave4_pak : cave_pak;
    if (cv_src != src) {                                         // the other file: first the other core must be done with the old one
        pthread_mutex_lock(&cv_lock);
        int still = cv_ask_read && !cv_was_read;
        for (int i = 0; i < CV_JOBS; i++) still |= cv_job[i].state == 1;
        if (!still) { for (int i = 0; i < CV_JOBS; i++) cv_free(&cv_job[i]); free(cv_raw); cv_raw = 0; cv_h = 0; cv_ask_read = cv_was_read = 0; cv_src = src; }
        pthread_mutex_unlock(&cv_lock);
        if (still) return;
    }
    int there = cv_ready();
    if (there < 0) { cv_down(); cv_bad = 1; say("the caverns: the file could not be read"); return; }
    if (cv_mat_n < CV_MATS) { if (cv_coat(cv_mat_n)) cv_mat_n++; else { cv_down(); cv_bad = 1; } return; }
    if (!there) return;
    int r = cv_box ? cv_room_at(me) : -1;
    cv_wants(me, r >= 0 ? cv_see + r * cv_h->words * 4 : 0);
    int left = cv_fetch(now - cv_began < 15 ? .010f : .004f);
    if (left < 0) { cv_down(); cv_bad = 1; say("the caverns: a piece could not be built"); return; }
    if (!left) cv_show();
}
