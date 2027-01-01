// The new Shiganshina: tall gates with a crowned sun, the headquarters of the Garrison with its clock tower, six churches, watch towers, stone bridges, boats on
// the canal, a home with a garden near the inner gate, houses you can walk into, stalls, carts, barrels, lamps, trees, and a wood on the hills outside.
// Made from our Blender map by tools/town/townmap.py. The host switches it, and everybody with the mod sees it. The game's houses stay where they are, but for the
// few that ours replace, and the streets stay free, so titans walk as before. While the Wall Ripper is there it all sinks into the ground, and the game's own
// houses stand in their places again, so he has all of them. Part of forest.c, after town.inc. The same as TownMap.cs of the PC version.
static const unsigned char *townmap_pak;
static const unsigned char *oldmap_pak;                          // the Shiganshina of the old game (0.3)
// Every building is there up to three times (tools/lodpack.py): the simplest one always, a better one over it when you come closer, and all of it from close by. The one under it is not drawn meanwhile.
typedef struct { float mid[3], fine; int32_t vn, tn, sn; } TmForm;                  // corners, numbers of the triangles, corners of what you stand on
typedef struct { float at[3], far; int32_t under, first, n; } TmPiece;               // under: the simpler one of the same thing, from 1 on; 0 = none
typedef struct { int32_t form; float at[3], turn, size; } TmPut;
#define TM_PIECES 1100
#define TM_FORMS 220
#define TM_OLD 60
#define TM_FILLS 40
static unsigned char *tm_raw;                                // the file, unpacked: how many of each, the houses that go, the forms, the pieces, what stands in each, then the corners
static const float *tm_gone_at;
static const TmForm *tm_form;
static const TmPiece *tm_piece;
static const TmPut *tm_put;
static int32_t tm_n[4];                                      // houses that go, forms, pieces, things
static int tm_at[TM_FORMS];                                  // where the corners of a form begin
static float tm_size[TM_FORMS], tm_wide[TM_PIECES];
static struct { uint32_t go, mesh, solid, solid_mesh; } tm_p[TM_PIECES];
static struct { uint32_t rend, col; } tm_old[TM_OLD];
static unsigned char tm_over[TM_PIECES];                     // a better one is there: this one is not drawn
static float tm_low;
static uint32_t tm_mat, tm_tex;
static int tm_lit, tm_olds, tm_up, tm_hid, tm_says = -1, tm_bad;
static const float *tm_fill_at;                               // where gas and blades are: x, y, z, turn
static int tm_fill_n;
static uint32_t tm_fill[TM_FILLS], tm_fill_old;             // ours, and the game's own, which would stand in the walls of our churches
static const unsigned char *tm_tail;                          // only the old map: where you arrive, where titans begin, what they go round, the earth of the streets
static double tm_next, tm_time, tm_began;
// Beside the game, on another core: first the file is unpacked, then the numbers of the pieces that are wanted are worked out. The game itself only hands them to the graphics chip.
typedef struct { int piece, state, n, tn, sn; V3 *v, *nn, *s; float *uv, *c; int *t; } TmJob;      // state: 0 free, 1 wanted, 2 ready
#define TM_JOBS 6
static TmJob tm_job[TM_JOBS];
static int tm_which;                                         // the file that is unpacked: 1 the new map, 2 the old one
static volatile int tm_ask_read, tm_was_read;       // 0 not yet, 1 there, -1 broken
static pthread_mutex_t tm_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t tm_wake = PTHREAD_COND_INITIALIZER;
static char tm_where[60];

static int tm_mine(void) { int v = pr_get("set_town_map"); return v == 1 || v == 2 ? v : 0; }
static int tm_wants(void) { return !maps_in() ? 0 : in_room ? tm_says == 1 || tm_says == 2 ? tm_says : 0 : tm_mine(); }      // 0 today's map, 1 the new one, 2 the one of the old game
int  town_map_wanted(void) { return tm_wants() == 1; }
static int tm_here(void) { return tm_wants() && strstr(map_name(), "Shiganshina") != 0; }
int  town_old_here(void) { return tm_wants() == 2 && tm_here(); }
const char *town_old_status(void) { return !maps_in() ? "Needs Doggo Maps" : tm_wants() != 2 ? "Off" : tm_bad ? "It could not be built" : tm_up && tm_hid ? "ON" : tm_here() ? "Being built" : "On, in Shiganshina"; }
const char *town_map_status(void) { return !maps_in() ? "Needs Doggo Maps" : !town_map_wanted() ? "Off" : tm_bad ? "It could not be built" : tm_up && rip_wall_open() ? "Under the ground" : "ON"; }
static void tm_choose(int to)
{
    if (!forest_mine()) { note("Only the host can switch the map. You can use the new look"); return; }
    if (to == 2 && rip_wall_open()) { note("Not while the Wall Ripper is here"); return; }
    int was = tm_wants();
    pr_put("set_town_map", to);
    if (in_room) { room_put("dgTown", net_int(to), 0, 0); tm_says = to; }
    tm_next = 0; tm_bad = 0;
    note("The %s Shiganshina: %s%s", (to ? to : was) == 2 ? "old" : "new", to ? "ON" : "off", to && !strstr(map_name(), "Shiganshina") ? ". Go to that map to see it" : "");
}
void town_map_switch(void) { if (maps_need()) return; tm_choose(tm_wants() == 1 ? 0 : 1); }
void town_old_switch(void) { if (maps_need()) return; tm_choose(tm_wants() == 2 ? 0 : 2); }
static void tm_ask(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + .5;
    void *v = in_room ? room_prop("dgTown") : 0;
    tm_says = il2_is(v, "Int32") ? UNBOX(v, int32_t) : -1;
    if (tm_says < 0 && am_host && in_room && tm_mine()) { tm_says = tm_mine(); room_put("dgTown", net_int(tm_says), 0, 0); }      // a new server, and the host has it on
}

static float tm_num(const unsigned char *d, int n, int rows, int row, int i) { return (short)(d[row * n + i] | d[(rows + row) * n + i] << 8); }
static int tm_read(void)
{
    if (tm_raw) return 1;
    int32_t raw;
    const unsigned char *pak = tm_which == 2 ? oldmap_pak : townmap_pak;
    memcpy(&raw, pak, 4);
    unsigned char *d = malloc(raw);
    if (!d || !unpack(pak + 4, 1 << 24, d, raw)) { free(d); return 0; }
    memcpy(tm_n, d, 16);
    if (tm_n[1] > TM_FORMS || tm_n[2] > TM_PIECES) { free(d); return 0; }
    tm_gone_at = (const float *)(d + 16);
    tm_form = (const TmForm *)(tm_gone_at + tm_n[0] * 2);
    tm_piece = (const TmPiece *)(tm_form + tm_n[1]);
    tm_put = (const TmPut *)(tm_piece + tm_n[2]);
    int at = (int)((const unsigned char *)(tm_put + tm_n[3]) - d);
    for (int f = 0; f < tm_n[1]; f++) {
        const TmForm *o = &tm_form[f];
        float most = 0;
        tm_at[f] = at;
        for (int i = 0; i < o->vn; i++) { float x = tm_num(d + at, o->vn, 5, 0, i), y = tm_num(d + at, o->vn, 5, 1, i), z = tm_num(d + at, o->vn, 5, 2, i); most = fmaxf(most, x * x + y * y + z * z); }
        tm_size[f] = sqrtf(most) / o->fine;
        at += o->vn * 11 + o->tn * 2 + o->sn * 6;
    }
    if (at + 4 <= raw) { int32_t n; memcpy(&n, d + at, 4); free((void *)tm_fill_at); tm_fill_n = 0; tm_fill_at = malloc(n * 16 + 16); if (tm_fill_at) { memcpy((void *)tm_fill_at, d + at + 4, n * 16); tm_fill_n = n < TM_FILLS ? n : TM_FILLS; } at += 4 + n * 16; }
    tm_tail = at + 24 <= raw ? d + at : 0;
    for (int i = 0; i < tm_n[2]; i++) {
        const TmPiece *q = &tm_piece[i];
        tm_wide[i] = 0;
        for (int k = q->first; k < q->first + q->n; k++) { const TmPut *u = &tm_put[k]; tm_wide[i] = fmaxf(tm_wide[i], (q->n == 1 ? 0 : hypotf(u->at[0] - q->at[0], u->at[2] - q->at[2])) + tm_size[u->form] * u->size); }
    }
    tm_raw = d;
    return 1;
}

static void tm_free(TmJob *j) { free(j->v); free(j->nn); free(j->s); free(j->uv); free(j->c); free(j->t); memset(j, 0, sizeof *j); }
static V3 tm_keep;                                           // here something of another part of the mod stands for a while: our building on this ground is away
static int tm_keeps;
static int tm_kept(int i) { return tm_keeps && tm_piece && fabsf(tm_piece[i].at[0] - tm_keep.x) < 5 && fabsf(tm_piece[i].at[2] - tm_keep.z) < 5; }
static int tm_seen(int i) { return tm_low < 130 && !tm_over[i] && !tm_kept(i); }
static void tm_under(int i, int over)                        // the simpler one of this thing goes, or comes back
{
    int u = tm_n[2] > i && tm_piece ? tm_piece[i].under - 1 : -1;
    if (u < 0) return;
    tm_over[u] = (unsigned char)over;
    void *o = il2_held(tm_p[u].go);
    if (il2_alive(o)) go_show(o, tm_seen(u));
}
static void tm_drop(int i) { if (tm_p[i].go) tm_under(i, 0); gone(&tm_p[i].go); gone(&tm_p[i].mesh); gone(&tm_p[i].solid); gone(&tm_p[i].solid_mesh); }
static void tm_make(TmJob *j)
{
    const TmPiece *q = &tm_piece[j->piece];
    int n = 0, tn = 0, sn = 0, a = 0, b = 0, e_ = 0;
    for (int k = q->first; k < q->first + q->n; k++) { n += tm_form[tm_put[k].form].vn; tn += tm_form[tm_put[k].form].tn; sn += tm_form[tm_put[k].form].sn; }
    int most = n > sn ? n : sn;
    j->n = n; j->tn = tn; j->sn = sn;
    V3 *v = j->v = malloc(n * sizeof *v), *nn = j->nn = malloc(most * sizeof *nn), *s = j->s = malloc((sn + 1) * sizeof *s);
    float *uv = j->uv = calloc(most, 2 * sizeof *uv), *lit = j->c = malloc(n * 3 * sizeof *lit);
    int *t = j->t = malloc((tn > sn ? tn : sn) * sizeof *t);
    if (!v || !nn || !s || !uv || !t || !lit) { j->n = 0; return; }
    for (int k = q->first; k < q->first + q->n; k++) {
        const TmPut *u = &tm_put[k];
        const TmForm *f = &tm_form[u->form];
        const unsigned char *d = tm_raw + tm_at[u->form];
        float c = cosf(u->turn) * u->size, e = sinf(u->turn) * u->size;
        int before = a;
        for (int part = 0; part < 2; part++) {
            int many = part ? f->sn : f->vn, rows = part ? 3 : 5;
            for (int i = 0; i < many; i++) {
                float x = tm_num(d, many, rows, 0, i) / f->fine + f->mid[0], y = tm_num(d, many, rows, 1, i) / f->fine + f->mid[1], z = tm_num(d, many, rows, 2, i) / f->fine + f->mid[2];
                V3 w = { x * c - z * e + u->at[0] - q->at[0], y * u->size + u->at[1] - q->at[1], x * e + z * c + u->at[2] - q->at[2] };
                if (part) { s[b++] = w; continue; }
                float l = d[many * 10 + i] / 255.f * .6f;    // up to 1.2 times the picture, and half as bright as meant
                lit[a * 3] = l; lit[a * 3 + 1] = l * .98f; lit[a * 3 + 2] = l * .95f;
                v[a] = w; uv[a * 2] = tm_num(d, many, rows, 3, i) / 32767; uv[a * 2 + 1] = tm_num(d, many, rows, 4, i) / 32767;
                a++;
            }
            if (part) break;
            d += many * 11;
            for (int i = 0, newest = 0; i < f->tn; i++) {    // how far behind the newest corner
                int id = newest - (d[i] | d[f->tn + i] << 8);
                if (id < 0) id = 0;
                if (id == newest) newest++;
                t[e_++] = before + id;
            }
            d += f->tn * 2;
        }
    }
    for (int i = 0; i + 2 < tn; i += 3) { V3 f = vcross(vsub(v[t[i + 1]], v[t[i]]), vsub(v[t[i + 2]], v[t[i]])); nn[t[i]] = nn[t[i + 1]] = nn[t[i + 2]] = vlen(f) > 1e-9f ? vunit(f) : (V3){ 0, 1, 0 }; }      // only corners of the same flat side are shared
}
static void *tm_worker(void *none)
{
    (void)none;
    for (;;) {
        TmJob *j = 0;
        pthread_mutex_lock(&tm_lock);
        for (;;) {
            if (tm_ask_read && !tm_was_read) break;
            for (int i = 0; i < TM_JOBS && !j; i++) if (tm_job[i].state == 1) j = &tm_job[i];
            if (j) break;
            pthread_cond_wait(&tm_wake, &tm_lock);
        }
        pthread_mutex_unlock(&tm_lock);
        if (!j) { tm_was_read = tm_read() ? 1 : -1; continue; }
        tm_make(j);
        pthread_mutex_lock(&tm_lock);
        j->state = 2;
        pthread_mutex_unlock(&tm_lock);
    }
    return 0;
}
/// Asks for the file to be unpacked: already in the menu, when the new map is wanted. 1: it is there, 0: not yet, -1: it is broken.
static int tm_ready(void)
{
    if (tm_which != tm_wants()) {                            // the other file: first everybody lets go of this one
        if (tm_which && tm_ask_read && !tm_was_read) return 0;
        for (int i = 0; i < TM_JOBS; i++) if (tm_job[i].state) {
            pthread_mutex_lock(&tm_lock); int done = tm_job[i].state == 2; pthread_mutex_unlock(&tm_lock);
            if (!done) return 0;
            tm_free(&tm_job[i]);
        }
        pthread_mutex_lock(&tm_lock);
        free(tm_raw); tm_raw = 0; tm_ask_read = tm_was_read = 0; tm_which = tm_wants(); tm_fill_n = 0; tm_tail = 0; memset(tm_n, 0, sizeof tm_n);
        pthread_mutex_unlock(&tm_lock);
    }
    static int runs;
    if (!runs) { pthread_t p; runs = pthread_create(&p, 0, tm_worker, 0) ? -1 : 1; if (runs > 0) pthread_detach(p); }
    if (runs < 0) { if (!tm_was_read) tm_was_read = tm_read() ? 1 : -1; return tm_was_read; }
    if (!tm_ask_read) { pthread_mutex_lock(&tm_lock); tm_ask_read = 1; pthread_cond_signal(&tm_wake); pthread_mutex_unlock(&tm_lock); }
    return tm_was_read;
}
static void tm_build(TmJob *j)                               // the numbers become a thing in the game
{
    int g = j->piece, n = j->n, sn = j->sn;
    if (n < 3) return;
    const TmPiece *q = &tm_piece[g];
    V3 at = { q->at[0], q->at[1] - tm_low, q->at[2] };
    void *m = mesh_raw(j->v, j->nn, j->uv, n, j->t, j->tn);
    if (m) { tm_p[g].mesh = il2_hold(m); if (tm_lit) corner_light(m, j->c, n); only_once(m); }      // the graphics chip has it now: not a second time in the memory
    void *o = m ? thing("DoggoLeveling_Town", 0, at, m, il2_held(tm_mat)) : 0;
    if (o) { tm_p[g].go = il2_hold(o); tm_under(g, 1); go_show(o, tm_seen(g)); }
    if (!o || sn < 3) return;
    for (int i = 0; i < sn; i++) { j->nn[i] = (V3){ 0, 1, 0 }; j->t[i] = i; }
    void *sm = mesh_raw(j->s, j->nn, j->uv, sn, j->t, sn), *so = sm ? rip_solid(sm, at) : 0;
    if (sm) tm_p[g].solid_mesh = il2_hold(sm);
    if (so) { tm_p[g].solid = il2_hold(so); if (tm_kept(g)) go_show(so, 0); }
}
void town_gate(int stands)
{
    static int gone_;
    if (stands && !gone_) return;
    gone_ = !stands;
    for (int g = 0; tm_up && g < tm_n[2]; g++) {
        const TmPiece *q = &tm_piece[g];
        if (fabsf(q->at[0]) > 20 || fabsf(q->at[2] - 455) > 20) continue;
        void *o = il2_held(tm_p[g].go), *s = il2_held(tm_p[g].solid);
        if (il2_alive(o)) go_show(o, stands && tm_seen(g));
        if (il2_alive(s)) go_show(s, stands && !tm_kept(g));
    }
}
/// Our building here goes while something else stands on its ground, with all its finer copies, and comes back afterwards.
void town_keep(V3 at, int away)
{
    if (tm_keeps == (away != 0) && (!away || (tm_keep.x == at.x && tm_keep.z == at.z))) return;
    int was = tm_keeps;
    V3 old = tm_keep;
    tm_keep = at; tm_keeps = away != 0;
    for (int g = 0; tm_up && tm_piece && g < tm_n[2]; g++) {
        const TmPiece *q = &tm_piece[g];
        int here = fabsf(q->at[0] - at.x) < 5 && fabsf(q->at[2] - at.z) < 5, there = was && fabsf(q->at[0] - old.x) < 5 && fabsf(q->at[2] - old.z) < 5;
        if (!here && !there) continue;
        void *o = il2_held(tm_p[g].go), *so = il2_held(tm_p[g].solid);
        if (il2_alive(o)) go_show(o, tm_seen(g));
        if (il2_alive(so)) go_show(so, tm_low < 130 && !tm_kept(g));
    }
}
static int tm_wanted(int g) { for (int i = 0; i < TM_JOBS; i++) if (tm_job[i].state && tm_job[i].piece == g) return 1; return 0; }

static void tm_fills(int ours)
{
    void *old = il2_held(tm_fill_old);
    if (!il2_alive(old)) { il2_drop(tm_fill_old); old = find("Refills"); tm_fill_old = old ? il2_hold(old) : 0; }
    if (!old || !tm_fill_n) return;
    if (ours && !tm_fill[0]) {
        void *from = find("Refills/Box-Refill"), *q = from ? il2_call(m_turn, go_transform(from), 0) : 0;
        Q4 turn = q ? UNBOX(q, Q4) : qturn(0, 0, 0);
        uint32_t h = from ? il2_hold(from) : 0;
        for (int i = 0; q && i < tm_fill_n; i++) {           // the same box as the game's, unseen: what you see is a stand of ours
            void *o = cloned(h, (V3){ tm_fill_at[i * 4], tm_fill_at[i * 4 + 1] + .9f, tm_fill_at[i * 4 + 2] }, 0, turn), *ot = o ? go_transform(o) : 0;
            if (!ot) continue;
            tm_fill[i] = il2_hold(o);
            shown(o, 0);
            void *n = il2_call(m_children, ot, 0);
            for (int k = 0, m = n ? UNBOX(n, int32_t) : 0; k < m; k++) { void *a[] = { &k }, *c = il2_call(m_child, ot, a), *g = il2_alive(c) ? il2_call(m_go, c, 0) : 0; go_show(g, 0); }
            game_scale(ot, (V3){ 18, 18, 18 });
        }
        il2_drop(h);
    }
    for (int i = 0; i < tm_fill_n; i++) { void *o = il2_held(tm_fill[i]); if (il2_alive(o)) go_show(o, ours); }
    go_show(old, !ours);
}
// ---- the map of the old game: everything of today's goes, and you and the places of the titans come along. Titans keep the ways of today, because this game cannot work out new ones ----
static uint32_t tm_root, tm_spawn, tm_begin[12], tm_floor[2], tm_floor_mesh[2], tm_floor_mat[2];
static V3 tm_spawn_was, tm_begin_was[12];
static int tm_arrive, tm_away;
static double tm_move, tm_move_ends;

static void tm_ground(void)
{
    static const float grass[12] = { -500, -500, -500, 500, 500, 500, -500, -500, 500, 500, 500, -500 };
    int32_t titans, blocks, earth;
    const unsigned char *p = tm_tail + 16;
    memcpy(&titans, p, 4); p += 4 + titans * 8;
    memcpy(&blocks, p, 4); p += 4 + blocks * 20;
    memcpy(&earth, p, 4); p += 4;
    for (int k = 0; k < 2; k++) {
        int n = k ? earth : 6, was = town_tn;
        void *t = town_pic(k ? "old_dirt" : "old_grass"), *m = t && shaded() ? corner_material(t, 1, 1, 1, 0) : 0;
        int lit = m != 0;
        if (!m && t) m = picture_material(t, 2000);
        if (town_tn > was) { town_tn = was; il2_drop(town_tex[was]); town_tex[was] = 0; }
        V3 *v = malloc(n * sizeof *v), *nn = malloc(n * sizeof *nn);
        float *uv = malloc(n * 8), *c = malloc(n * 12);
        int *id = malloc(n * sizeof *id);
        for (int i = 0; i < n && v && nn && uv && c && id; i++) {
            float q[2];
            if (k) memcpy(q, p + i * 8, 8); else { q[0] = grass[i * 2]; q[1] = grass[i * 2 + 1]; }
            v[i] = (V3){ q[0], .03f + k * .05f, q[1] }; nn[i] = (V3){ 0, 1, 0 }; uv[i * 2] = q[0] / 2; uv[i * 2 + 1] = q[1] / 2; id[i] = i;
            c[i * 3] = c[i * 3 + 1] = c[i * 3 + 2] = .5f;
        }
        void *me = m && v && nn && uv && c && id ? mesh_raw(v, nn, uv, n, id, n) : 0;
        if (me) {
            tm_floor_mesh[k] = il2_hold(me); tm_floor_mat[k] = il2_hold(m);
            if (lit) corner_light(me, c, n);
            void *o = thing("DoggoLeveling_OldGround", 0, (V3){ 0, 0, 0 }, me, m);
            if (o) tm_floor[k] = il2_hold(o);
        }
        free(v); free(nn); free(uv); free(c); free(id);
    }
}
static void tm_field(int on)                                 // the ground of today: not drawn, but still there to stand on
{
    unsigned char b = on != 0;
    void *all = m_terrains && m_agent_set_on ? il2_call(m_terrains, 0, 0) : 0, *a[] = { &b };
    for (int i = 0; i < il2_count(all); i++) if (il2_alive(il2_items(all)[i])) il2_call(m_agent_set_on, il2_items(all)[i], a);
}
static void tm_swap(int ours)
{
    void *root = il2_held(tm_root);
    Q4 back = qturn(0, 180, 0);
    if (ours && tm_tail) {
        if (!il2_alive(root)) { il2_drop(tm_root); root = find("New Shiganshina"); tm_root = root ? il2_hold(root) : 0; }
        if (root) go_show(root, 0);
        tm_field(0);
        if (!tm_floor[0]) tm_ground(); else for (int k = 0; k < 2; k++) if (il2_alive(il2_held(tm_floor[k]))) go_show(il2_held(tm_floor[k]), 1);
        float at[4];
        memcpy(at, tm_tail, 16);
        if (!il2_alive(il2_held(tm_spawn))) { void *s = find("PlayerSpawn"); il2_drop(tm_spawn); tm_spawn = s ? il2_hold(s) : 0; if (s) tm_spawn_was = game_pos(go_transform(s)); }
        if (tm_spawn) game_place(go_transform(il2_held(tm_spawn)), (V3){ at[0], at[1], at[2] }, back);
        int32_t n;
        memcpy(&n, tm_tail + 16, 4);
        for (int i = 0; i < 12 && i < n; i++) {
            char name[40];
            float q[2];
            memcpy(q, tm_tail + 20 + i * 8, 8);
            snprintf(name, sizeof name, "TitanTransforms/Titan%d", i + 1);
            void *o = il2_held(tm_begin[i]);
            if (!il2_alive(o)) { il2_drop(tm_begin[i]); o = find(name); tm_begin[i] = o ? il2_hold(o) : 0; if (o) tm_begin_was[i] = game_pos(go_transform(o)); }
            if (o) game_place(go_transform(o), (V3){ q[0], tm_begin_was[i].y, q[1] }, back);
        }
        tm_arrive = 1; tm_away = 0;
    } else if (!ours) {
        if (il2_alive(root)) { go_show(root, 1); tm_field(1); }
        for (int k = 0; k < 2; k++) if (il2_alive(il2_held(tm_floor[k]))) go_show(il2_held(tm_floor[k]), 0);
        for (int i = 0; i < 12; i++) if (il2_alive(il2_held(tm_begin[i]))) game_place(go_transform(il2_held(tm_begin[i])), tm_begin_was[i], back);
        if (il2_alive(il2_held(tm_spawn))) { game_place(go_transform(il2_held(tm_spawn)), tm_spawn_was, back); tm_arrive = tm_away = 1; }
    }
    tm_move = 0; tm_move_ends = now_s() + 20;
}
static void tm_go(void)                                      // everybody to where this map begins, a step apart
{
    if (!tm_arrive || now_s() < tm_move) return;
    tm_move = now_s() + .3;
    if (now_s() > tm_move_ends || !strstr(map_name(), "Shiganshina")) { tm_arrive = 0; return; }
    V3 to = tm_spawn_was;
    float y, at[4];
    if (!tm_away) { if (!tm_tail) return; memcpy(at, tm_tail, 16); to = (V3){ at[0], at[1], at[2] }; }
    if (in_room) to.x += (my_actor % 9 - 4) * 1.2f;
    if (!ground(vup(to, 2), 8, to.y - 6, &y)) return;
    to.y = y;
    if (teleport(to, 1)) tm_arrive = 0;
}
// ---- the old titans (NetworkTitan): only on the old map, and only the host's game makes them ----
static int tm_titans_now(void) { return pr_get("set_old_titans") == 1 && town_old_here() && tm_up && tm_hid && in_room && am_host; }
const char *town_titans_status(void) { return pr_get("set_old_titans") != 1 ? "Off" : tm_titans_now() ? "ON" : !town_old_here() ? "On the old map" : !in_room ? "In a server" : "Host decides"; }
void town_titans_switch(void)
{
    if (maps_need()) return;
    if (!forest_mine()) { note("Only the host can switch this"); return; }
    int on = pr_get("set_old_titans") != 1;
    pr_put("set_old_titans", on);
    note("Only old titans: %s%s", on ? "ON" : "off", on && !town_old_here() ? ". They come on the old Shiganshina" : "");
}
static int tm_many(const char *what)
{
    void *k = il2_class("", what), *a[] = { k ? il2_type(k) : 0 }, *all = a[0] && m_objects ? il2_call(m_objects, 0, a) : 0;
    return all ? il2_count(all) : 0;
}
int town_old_titan(V3 *at)
{
    if (!tm_titans_now() || !tm_tail) return 0;
    void *a[] = { t_spawner }, *by = t_spawner && m_objects ? il2_call(m_objects, 0, a) : 0;
    int most = by && f_max && il2_count(by) > 0 ? il2_int(il2_items(by)[0], f_max) : 12;
    if (tm_many("NetworkEnemyController") + tm_many("TitanAI_Multi") >= most) return -1;
    int32_t n;
    float q[2];
    memcpy(&n, tm_tail + 16, 4);
    static int turn;
    turn = (turn + 5) % (n > 0 ? n : 1);
    memcpy(q, tm_tail + 20 + turn * 8, 8);
    *at = (V3){ q[0], 0, q[1] };
    return 1;
}
static int tm_all(void)                                      // does every big piece stand, with what you stand on
{
    for (int i = 0; i < tm_n[2]; i++) if (tm_piece[i].far > 800 && !tm_p[i].go) return 0;
    return tm_n[2] > 0;
}
static void tm_hide(int yes)
{
    unsigned char on = !yes;
    void *a[] = { &on };
    static void *m_col_on;
    if (!m_col_on) m_col_on = il2_method(il2_class("UnityEngine", "Collider"), "set_enabled", 1, 0);
    tm_hid = yes;
    for (int i = 0; i < tm_olds; i++) {
        void *r = il2_held(tm_old[i].rend), *c = il2_held(tm_old[i].col);
        if (il2_alive(r)) il2_call(m_rend_on, r, a);
        if (il2_alive(c) && m_col_on) il2_call(m_col_on, c, a);
    }
    tm_fills(yes);
    if (tm_which == 2 || tm_root) tm_swap(yes);
}
static void tm_forget(void) { for (int i = 0; i < tm_olds; i++) { il2_drop(tm_old[i].rend); il2_drop(tm_old[i].col); } tm_olds = 0; }
static void tm_find(void)
{
    void *a[] = { t_meshcol }, *all = m_objects && t_meshcol && m_town_name ? il2_call(m_objects, 0, a) : 0;
    uint32_t keep = all ? il2_hold(all) : 0;
    tm_forget();
    for (int i = 0; i < il2_count(all) && tm_olds < TM_OLD; i++) {
        char s[24];
        void *c = il2_items(all)[i], *tr = il2_alive(c) ? go_transform(c) : 0;
        if (!tr || !town_text(il2_call(m_town_name, c, 0), s, sizeof s)) continue;
        int gone_ = !strcmp(s, "Castle");
        if (!gone_ && strncmp(s, "House", 5)) continue;
        V3 p = game_pos(tr);
        for (int k = 0; k < tm_n[0]; k++) gone_ |= fabsf(tm_gone_at[k * 2] - p.x) < .4f && fabsf(tm_gone_at[k * 2 + 1] - p.z) < .4f;
        if (!gone_) continue;
        void *r = comp(il2_call(m_go, c, 0), t_rend);
        tm_old[tm_olds].col = il2_hold(c);
        tm_old[tm_olds++].rend = r ? il2_hold(r) : 0;
    }
    il2_drop(keep);
}

static void tm_down(void)
{
    for (int i = TM_PIECES - 1; i >= 0; i--) tm_drop(i);
    memset(tm_over, 0, sizeof tm_over);
    if (tm_hid) tm_hide(0);
    for (int i = 0; i < TM_FILLS; i++) gone(&tm_fill[i]);
    il2_drop(tm_fill_old); tm_fill_old = 0;
    for (int k = 0; k < 2; k++) { gone(&tm_floor[k]); gone(&tm_floor_mesh[k]); gone(&tm_floor_mat[k]); }
    for (int i = 0; i < 12; i++) { il2_drop(tm_begin[i]); tm_begin[i] = 0; }
    il2_drop(tm_root); il2_drop(tm_spawn); tm_root = tm_spawn = 0;
    tm_forget();
    gone(&tm_mat); gone(&tm_tex);
    for (int i = 0; i < TM_JOBS; i++) if (tm_job[i].state == 2) tm_free(&tm_job[i]);      // one that is still at work is used the next time
    tm_up = tm_hid = 0; tm_low = 0;
}
static void tm_place(int i)
{
    V3 p = { tm_piece[i].at[0], tm_piece[i].at[1] - tm_low, tm_piece[i].at[2] };
    void *a = il2_held(tm_p[i].go), *b = il2_held(tm_p[i].solid);
    if (il2_alive(a)) { game_place(go_transform(a), p, qturn(0, 0, 0)); go_show(a, tm_seen(i)); }
    if (il2_alive(b)) { game_place(go_transform(b), p, qturn(0, 0, 0)); go_show(b, tm_low < 130 && !tm_kept(i)); }
}

static void town_map_tick(void)
{
    const char *map = map_name();
    double now = now_s();
    float dt = (float)(now - tm_time);
    tm_time = now;
    tm_ask();
    tm_go();
    if (strcmp(tm_where, map)) { tm_down(); tm_arrive = 0; snprintf(tm_where, sizeof tm_where, "%s", map); tm_bad = 0; tm_next = now + .3; tm_began = now; }
    if (tm_up && tm_which != tm_wants()) { tm_down(); tm_next = 0; tm_began = now; }
    if (tm_up) {                                             // the Wall Ripper: everything of ours goes into the ground, and the game's own houses are his
        int open = rip_wall_open();
        if (open && tm_hid) tm_hide(0);
        if (tm_low != (open ? 130 : 0)) { tm_low = open ? fminf(130, tm_low + fminf(dt, .1f) * (12 + tm_low * .6f)) : 0; for (int i = 0; i < tm_n[2]; i++) if (tm_p[i].go) tm_place(i); }
        if (open) return;
        if (!tm_hid && (tm_which != 2 || tm_all())) tm_hide(1);
    }
    if (now < tm_next) return;
    tm_next = now + .06;
    if (!tm_here()) { if (tm_wants()) tm_ready(); if (tm_up) tm_down(); tm_next = now + .5; return; }
    V3 me;
    if (tm_bad || !my_place(&me)) return;
    if (!tm_up) {
        if (rip_wall_open()) return;
        int there = tm_ready();
        if (there < 0) { tm_bad = 1; say("the new Shiganshina: the file could not be read"); }
        if (there <= 0) return;
        town_ready();
        void *t, *m;
        int k = town_tn;                                     // the picture is mine, not the look's: it must stay when the look goes
        t = town_pic(tm_which == 2 ? "old_sheet" : "town_sheet");
        if (town_tn > k) { town_tn = k; il2_drop(town_tex[k]); town_tex[k] = 0; }
        if (t) tm_tex = il2_hold(t);
        m = t && shaded() ? corner_material(t, 1, 1, 1, 0) : 0;
        tm_lit = m != 0;
        if (!m && t) m = picture_material(t, 2000);
        if (!m) { tm_down(); tm_bad = 1; say("the new Shiganshina: no material or no picture"); return; }
        tm_mat = il2_hold(m);
        if (tm_which == 1) tm_find();
        tm_up = 1;
        if (tm_which == 1) tm_hide(1);
        return;
    }
    if (tm_p[0].mesh && !il2_alive(il2_held(tm_p[0].go)) && tm_p[0].go) { tm_down(); tm_next = now + 1.5; return; }      // the same map once more
    int early = now - tm_began < 15;
    tm_next = early ? 0 : now + .06;
    float full = quality() > 1 ? 1 : .7f;
    int busy = 0;
    for (int i = 0; i < TM_JOBS; i++) {                      // what is ready becomes part of the game: a little each time
        TmJob *j = &tm_job[i];
        if (!j->state) continue;
        busy++;
        pthread_mutex_lock(&tm_lock);
        int ready = j->state == 2;
        pthread_mutex_unlock(&tm_lock);
        if (!ready || now_s() - now > (early ? .010 : .004)) continue;
        if (!tm_p[j->piece].go) tm_build(j);
        tm_free(j);
        busy--;
    }
    for (int i = 0; i < TM_JOBS && busy < (early ? TM_JOBS : 2); i++) {      // and the closest ones that are missing are worked out
        if (tm_job[i].state) continue;
        float least = 1e9f;
        int best = -1;
        for (int k = 0; k < tm_n[2]; k++) {
            float far = tm_piece[k].far > 800 ? tm_piece[k].far : tm_piece[k].far * full, d = fmaxf(0, hypotf(tm_piece[k].at[0] - me.x, tm_piece[k].at[2] - me.z) - tm_wide[k]);
            int u = tm_piece[k].under - 1;
            if (tm_p[k].go) { if (d > far + (u >= 0 ? 7 : 40) || (u >= 0 && !tm_p[u].go)) tm_drop(k); continue; }
            if (u >= 0 && !tm_p[u].go) continue;             // first the simple one, then the better one over it
            if (d < far && d < least && !tm_wanted(k)) { least = d; best = k; }
        }
        if (best < 0) { if (!busy) { tm_next = now + .3; tm_began = now - 15; } break; }
        pthread_mutex_lock(&tm_lock);
        tm_job[i].piece = best;
        tm_job[i].state = 1;
        pthread_cond_signal(&tm_wake);
        pthread_mutex_unlock(&tm_lock);
        busy++;
    }
}
