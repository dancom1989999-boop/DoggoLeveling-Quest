// The new Shiganshina: tall gates with a crowned sun, the headquarters of the Garrison with its clock tower, six churches, watch towers, stone bridges, boats on
// the canal, a home with a garden near the inner gate, houses you can walk into, stalls, carts, barrels, lamps, trees, and a wood on the hills outside.
// Made from our Blender map by tools/town/townmap.py. The host switches it, and everybody with the mod sees it. The game's houses stay where they are, but for the
// few that ours replace, and the streets stay free, so titans walk as before. While the Wall Ripper is there it all sinks into the ground, and the game's own
// houses stand in their places again, so he has all of them. Part of forest.c, after town.inc. The same as TownMap.cs of the PC version.
DATA(townmap_pak, "townmap.pak");
typedef struct { float mid[3], fine; int32_t vn, sn; } TmForm;
typedef struct { float at[3], far; int32_t flags, first, n; } TmPiece;
typedef struct { int32_t form; float at[3], turn, size; } TmPut;
#define TM_PIECES 460
#define TM_FORMS 140
#define TM_OLD 60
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
static uint32_t tm_mat, tm_tex;
static int tm_olds, tm_up, tm_hid, tm_says = -1, tm_bad;
static float tm_low;
static double tm_next, tm_time;
static char tm_where[60];

int  town_map_wanted(void) { return in_room ? tm_says == 1 : pr_get("set_town_map") == 1; }
static int tm_here(void) { return town_map_wanted() && strstr(map_name(), "Shiganshina") != 0; }
const char *town_map_status(void) { return !town_map_wanted() ? "Off" : tm_bad ? "It could not be built" : tm_up && rip_wall_open() ? "Under the ground" : "ON"; }
void town_map_switch(void)
{
    if (!forest_mine()) { note("Only the host can switch the new Shiganshina. You can use the new look"); return; }
    int on = !town_map_wanted();
    pr_put("set_town_map", on);
    if (in_room) { room_put("dgTown", net_int(on), 0, 0); tm_says = on; }
    tm_next = 0; tm_bad = 0;
    note("The new Shiganshina: %s%s", on ? "ON" : "off", on && !strstr(map_name(), "Shiganshina") ? ". Go to that map to see it" : "");
}
static void tm_ask(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + .5;
    void *v = in_room ? room_prop("dgTown") : 0;
    tm_says = il2_is(v, "Int32") ? UNBOX(v, int32_t) == 1 : -1;
    if (tm_says < 0 && am_host && in_room && pr_get("set_town_map") == 1) { room_put("dgTown", net_int(1), 0, 0); tm_says = 1; }      // a new server, and the host has it on
}

static float tm_num(const unsigned char *d, int n, int rows, int row, int i) { return (short)(d[row * n + i] | d[(rows + row) * n + i] << 8); }
static int tm_read(void)
{
    if (tm_raw) return 1;
    int32_t raw;
    memcpy(&raw, townmap_pak, 4);
    unsigned char *d = malloc(raw);
    if (!d || !unpack(townmap_pak + 4, 1 << 24, d, raw)) { free(d); return 0; }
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
        at += o->vn * 10 + o->sn * 6;
    }
    for (int i = 0; i < tm_n[2]; i++) {
        const TmPiece *q = &tm_piece[i];
        tm_wide[i] = 0;
        for (int k = q->first; k < q->first + q->n; k++) { const TmPut *u = &tm_put[k]; tm_wide[i] = fmaxf(tm_wide[i], (q->n == 1 ? 0 : hypotf(u->at[0] - q->at[0], u->at[2] - q->at[2])) + tm_size[u->form] * u->size); }
    }
    tm_raw = d;
    return 1;
}

static void tm_drop(int i) { gone(&tm_p[i].go); gone(&tm_p[i].mesh); gone(&tm_p[i].solid); gone(&tm_p[i].solid_mesh); }
static void tm_build(int g)
{
    const TmPiece *q = &tm_piece[g];
    int n = 0, sn = 0, a = 0, b = 0;
    for (int k = q->first; k < q->first + q->n; k++) { n += tm_form[tm_put[k].form].vn; sn += tm_form[tm_put[k].form].sn; }
    int most = n > sn ? n : sn;
    V3 *v = malloc(n * sizeof *v), *nn = malloc(most * sizeof *nn), *s = malloc((sn + 1) * sizeof *s);
    float *uv = calloc(most, 2 * sizeof *uv);
    int *t = malloc(most * sizeof *t);
    if (v && nn && s && uv && t) {
        for (int i = 0; i < most; i++) t[i] = i;
        for (int k = q->first; k < q->first + q->n; k++) {
            const TmPut *u = &tm_put[k];
            const TmForm *f = &tm_form[u->form];
            const unsigned char *d = tm_raw + tm_at[u->form];
            float c = cosf(u->turn) * u->size, e = sinf(u->turn) * u->size;
            for (int part = 0; part < 2; part++) {
                int many = part ? f->sn : f->vn, rows = part ? 3 : 5;
                for (int i = 0; i < many; i++) {
                    float x = tm_num(d, many, rows, 0, i) / f->fine + f->mid[0], y = tm_num(d, many, rows, 1, i) / f->fine + f->mid[1], z = tm_num(d, many, rows, 2, i) / f->fine + f->mid[2];
                    V3 w = { x * c - z * e + u->at[0] - q->at[0], y * u->size + u->at[1] - q->at[1], x * e + z * c + u->at[2] - q->at[2] };
                    if (part) s[b++] = w; else { v[a] = w; uv[a * 2] = tm_num(d, many, rows, 3, i) / 32767; uv[a * 2 + 1] = tm_num(d, many, rows, 4, i) / 32767; a++; }
                }
                d += many * rows * 2;
            }
        }
        for (int i = 0; i + 2 < n; i += 3) { V3 f = vcross(vsub(v[i + 1], v[i]), vsub(v[i + 2], v[i])); nn[i] = nn[i + 1] = nn[i + 2] = vlen(f) > 1e-9f ? vunit(f) : (V3){ 0, 1, 0 }; }
        V3 at = { q->at[0], q->at[1] - tm_low, q->at[2] };
        void *m = mesh_raw(v, nn, uv, n, t, n), *o = m ? thing("DoggoLeveling_Town", 0, at, m, il2_held(tm_mat)) : 0;
        if (m) tm_p[g].mesh = il2_hold(m);
        if (o) tm_p[g].go = il2_hold(o);
        if (o && sn > 2) {
            for (int i = 0; i < sn; i++) nn[i] = (V3){ 0, 1, 0 };
            memset(uv, 0, sn * 2 * sizeof *uv);
            void *sm = mesh_raw(s, nn, uv, sn, t, sn), *so = sm ? rip_solid(sm, at) : 0;
            if (sm) tm_p[g].solid_mesh = il2_hold(sm);
            if (so) tm_p[g].solid = il2_hold(so);
        }
        if (!o) tm_p[g].go = 0;
    }
    free(v); free(nn); free(s); free(uv); free(t);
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
    for (int i = 0; i < TM_PIECES; i++) tm_drop(i);
    if (tm_hid) tm_hide(0);
    tm_forget();
    gone(&tm_mat); gone(&tm_tex);
    free(tm_raw); tm_raw = 0;
    tm_up = tm_hid = 0; tm_low = 0;
}
static void tm_place(int i)
{
    V3 p = { tm_piece[i].at[0], tm_piece[i].at[1] - tm_low, tm_piece[i].at[2] };
    void *a = il2_held(tm_p[i].go), *b = il2_held(tm_p[i].solid);
    if (il2_alive(a)) { game_place(go_transform(a), p, qturn(0, 0, 0)); go_show(a, tm_low < 130); }
    if (il2_alive(b)) { game_place(go_transform(b), p, qturn(0, 0, 0)); go_show(b, tm_low < 130); }
}

static void town_map_tick(void)
{
    const char *map = map_name();
    double now = now_s();
    float dt = (float)(now - tm_time);
    tm_time = now;
    tm_ask();
    if (strcmp(tm_where, map)) { tm_down(); snprintf(tm_where, sizeof tm_where, "%s", map); tm_bad = 0; tm_next = now + 1.5; }
    if (tm_up) {                                             // the Wall Ripper: everything of ours goes into the ground, and the game's own houses are his
        int open = rip_wall_open();
        if (open && tm_hid) tm_hide(0);
        if (tm_low != (open ? 130 : 0)) { tm_low = open ? fminf(130, tm_low + fminf(dt, .1f) * (12 + tm_low * .6f)) : 0; for (int i = 0; i < tm_n[2]; i++) if (tm_p[i].go) tm_place(i); }
        if (open) return;
        if (!tm_hid) tm_hide(1);
    }
    if (now < tm_next) return;
    tm_next = now + .06;
    if (!tm_here()) { if (tm_up) tm_down(); tm_next = now + .5; return; }
    V3 me;
    if (tm_bad || !my_place(&me)) return;
    if (!tm_up) {
        if (rip_wall_open()) return;
        if (!tm_raw) { if (!tm_read()) { tm_bad = 1; say("the new Shiganshina: the file could not be read"); } return; }
        town_ready();
        void *like = mat_on(find("Castle")), *t, *m;
        if (town_up && town_n) for (int i = 0; i < town_n; i++) if (!strcmp(town_swaps[(int)town_r[i].what].mat, "Castle") && il2_alive(il2_held(town_r[i].old))) like = il2_held(town_r[i].old);
        int k = town_tn;                                     // the picture is mine, not the look's: it must stay when the look goes
        t = town_pic("town_sheet");
        if (town_tn > k) { town_tn = k; il2_drop(town_tex[k]); town_tex[k] = 0; }
        if (t) tm_tex = il2_hold(t);
        m = t && il2_alive(like) ? material_like(like) : 0;
        if (!m) { tm_down(); tm_bad = 1; say("the new Shiganshina: no castle or no picture"); return; }
        tm_mat = il2_hold(m);
        material_picture_only(m, t);
        material_map(m, "_BumpMap", 0);
        float one[2] = { 1, 1 }; void *a[] = { one };
        if (m_town_scale) il2_call(m_town_scale, m, a);
        tm_find();
        tm_up = 1;
        tm_hide(1);
        return;
    }
    if (tm_p[0].mesh && !il2_alive(il2_held(tm_p[0].go)) && tm_p[0].go) { tm_down(); tm_next = now + 1.5; return; }      // the same map once more
    float full = quality() > 1 ? 1 : .7f, least = 1e9f;
    int best = -1;
    for (int i = 0; i < tm_n[2]; i++) {
        float far = tm_piece[i].far > 800 ? tm_piece[i].far : tm_piece[i].far * full, d = fmaxf(0, hypotf(tm_piece[i].at[0] - me.x, tm_piece[i].at[2] - me.z) - tm_wide[i]);
        if (tm_p[i].go) { if (d > far + 40) tm_drop(i); continue; }
        if (d < far && d < least) { least = d; best = i; }
    }
    if (best >= 0) tm_build(best); else tm_next = now + .3;  // the closest first, one at a time
}
