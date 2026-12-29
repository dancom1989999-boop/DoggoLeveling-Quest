// The new look of Shiganshina: new pictures for everything that stands there, made by us (tools/paint.py and townpack.py). Only what you see changes, and only for you:
// every shape you walk on, hook or break stays the game's own. So it works on every server and with every boss, also while the Wall Ripper tears the wall and throws
// the houses: he takes them as they are. Part of forest.c. The same as Town.cs of the PC version.
DATA(towntex_bin, "towntex.bin");
DATA(townwall_pak, "townwall.pak");
typedef struct { const char *mat, *pic; int kinds; } TownSwap;          // a material of the game, our picture for it. More than one kind: a house gets one by its place
static const TownSwap town_swaps[] = {
    { "House_01_LOD1", "house01_", 2 }, { "House_02_LOD1", "house02_", 2 }, { "House_03_LOD1", "house03_", 2 }, { "House_05_LOD1", "house05_", 2 }, { "House_06_LOD1", "house06_", 2 },
    { "House_07_LOD1", "house07_", 2 }, { "House_09_LOD1", "house09_", 2 }, { "House_10_LOD1", "house10_", 2 }, { "House_11_LOD1", "house11_", 2 },
    { "House_04_LOD1", "house04_", 1 }, { "House_08_LOD1", "house08_", 1 }, { "House_13_LOD1", "house13_", 1 }, { "Castle", "castle_", 1 }, { "Bridge", "bridge_", 1 }, { "Tower2", "tower_", 1 } };
#define TOWN_SWAPS (int)(sizeof town_swaps / sizeof *town_swaps)
static const struct { const char *old, *pic; float size; } town_ground[] = { { "Dirt04", "dirt", 7 }, { "grass01", "grass", 6 }, { "cobblestone_floor_03_diff_2k", "cobble", 6 }, { "coast_sand_rocks_02_diff_2k", "dirt", 8 }, { "GrassShigOuter", "grass", 7 } };
#define TOWN_GROUND 5
#define TOWN_THINGS 1500
#define TOWN_MINE 40
static struct { uint32_t rend, old; signed char what, mine; } town_r[TOWN_THINGS];      // what: which line of the table; mine: which of my materials it has now, -1 none
static struct { uint32_t layer, pic; float size[3]; } town_l[12];
static uint32_t town_tex[TOWN_MINE], town_mat[TOWN_MINE], town_go, town_mesh, town_old[2];
static int town_n, town_ln, town_mn, town_tn, town_step, town_up, town_done, town_tried, town_read;
static double town_next;
static char town_where[60];
static void *m_town_name, *m_town_set, *m_town_data, *m_town_layers, *m_town_get, *m_town_put, *m_town_size, *m_town_resize, *m_town_scale;

int town_looks(void) { return pr_option("set_town_look", 1) == 1; }
void town_next_look(void)
{
    int on = !town_looks();
    pr_put("set_town_look", on ? 1 : 2);
    town_next = 0; town_tried = 0;
    note(on ? "The new look of Shiganshina: ON, for you alone" : "The new look of Shiganshina: off");
}
const char *town_status(void) { return !town_looks() ? "Off" : town_up ? town_done ? "ON" : "Being painted.." : "ON, in Shiganshina"; }

static void *town_pic(const char *name)
{
    const unsigned char *p = towntex_bin;
    int32_t many, h[5];
    memcpy(&many, p, 4);
    p += 4;
    for (; many > 0; many--) {
        memcpy(h, p + 12, 20);
        if (!strncmp((const char *)p, name, 12)) break;
        p += 32 + (h[4] + 3) / 4 * 4;
    }
    unsigned char *d = many > 0 && town_tn < TOWN_MINE ? malloc(h[3]) : 0;
    void *t = 0;
    if (d && unpack(p + 32, h[4], d, h[3])) {
        int w = h[0], bytes = h[3];
        for (int k = coarse(); k > 0; k--) { bytes -= w * w / 2; w /= 2; }
        t = texture_small(d + h[3] - bytes, bytes, w, w, h[2]);
        slant(t);
        if (t) town_tex[town_tn++] = il2_hold(t);
    }
    free(d);
    return t;
}

static int town_kind(V3 p, int kinds) { return kinds < 2 ? 0 : (((int)floorf(p.x * .37f + .5f) * 7 + (int)floorf(p.z * .41f + .5f) * 13) & 1023) % kinds; }
static int town_text(void *t, char *s, int room)
{
    int n = 0;
    if (il2_is(t, "String")) { const uint16_t *u = (const uint16_t *)((char *)t + 2 * sizeof(void *) + 4); for (; n < UNBOX(t, int32_t) && n < room - 1; n++) s[n] = (char)u[n]; }
    s[n] = 0;
    return n;
}

static void town_look(void)                                  // everything that gets a new picture
{
    if (!m_town_name) {
        void *ob = il2_class("UnityEngine", "Object"), *re = il2_class("UnityEngine", "Renderer"), *td = il2_class("UnityEngine", "TerrainData"), *tl = il2_class("UnityEngine", "TerrainLayer");
        m_town_name = il2_method(ob, "get_name", 0, 0);
        m_town_set = il2_method(re, "set_sharedMaterial", 1, 0);
        m_town_scale = il2_method(il2_class("UnityEngine", "Material"), "set_mainTextureScale", 1, 0);
        m_town_data = il2_method(il2_class("UnityEngine", "Terrain"), "get_terrainData", 0, 0);
        m_town_layers = il2_method_or(td, "get_terrainLayers", 0, "UnityEngine.TerrainData::get_terrainLayers", IC_GETO);
        m_town_get = il2_method_or(tl, "get_diffuseTexture", 0, "UnityEngine.TerrainLayer::get_diffuseTexture", IC_GETO);
        m_town_put = il2_method_or(tl, "set_diffuseTexture", 1, "UnityEngine.TerrainLayer::set_diffuseTexture", IC_SETO);
        m_town_size = il2_method_or(tl, "get_tileSize", 0, "UnityEngine.TerrainLayer::get_tileSize_Injected", IC_GETV3);
        m_town_resize = il2_method_or(tl, "set_tileSize", 1, "UnityEngine.TerrainLayer::set_tileSize_Injected", IC_SETV3);
    }
    void *a[] = { t_rend }, *all = m_objects && t_rend && m_mat && m_town_name && m_town_set ? il2_call(m_objects, 0, a) : 0;
    uint32_t keep = all ? il2_hold(all) : 0;
    for (int i = 0; i < il2_count(all) && town_n < TOWN_THINGS; i++) {
        char s[40];
        void *r = il2_items(all)[i], *m = il2_alive(r) ? il2_call(m_mat, r, 0) : 0;
        if (!il2_alive(m) || !town_text(il2_call(m_town_name, m, 0), s, sizeof s)) continue;
        char *e = strstr(s, " (Inst");
        if (e) *e = 0;
        for (int k = 0; k < TOWN_SWAPS; k++) if (!strcmp(s, town_swaps[k].mat)) {
            town_r[town_n].rend = il2_hold(r); town_r[town_n].old = il2_hold(m); town_r[town_n].what = (signed char)k; town_r[town_n].mine = -1;
            town_n++;
            break;
        }
    }
    il2_drop(keep);
}

static void town_floor(int g)
{
    void *all = m_terrains && m_town_data && m_town_layers && m_town_get && m_town_put && m_town_size && m_town_resize ? il2_call(m_terrains, 0, 0) : 0, *pic = 0;
    uint32_t keep = all ? il2_hold(all) : 0;
    for (int i = 0; i < il2_count(all); i++) {
        void *t = il2_items(all)[i], *d = il2_alive(t) ? il2_call(m_town_data, t, 0) : 0, *ls = il2_alive(d) ? il2_call(m_town_layers, d, 0) : 0;
        uint32_t keep2 = ls ? il2_hold(ls) : 0;
        for (int k = 0; k < il2_count(ls) && town_ln < 12; k++) {
            char s[48];
            void *l = il2_items(ls)[k], *old = il2_alive(l) ? il2_call(m_town_get, l, 0) : 0, *size;
            if (!il2_alive(old) || !town_text(il2_call(m_town_name, old, 0), s, sizeof s) || strcmp(s, town_ground[g].old)) continue;
            if (!pic && !(pic = town_pic(town_ground[g].pic))) break;
            if (!(size = il2_call(m_town_size, l, 0))) continue;
            memcpy(town_l[town_ln].size, &UNBOX(size, V3), 12);
            town_l[town_ln].layer = il2_hold(l); town_l[town_ln].pic = il2_hold(old);
            town_ln++;
            V3 to = { town_ground[g].size, town_ground[g].size, 0 };
            void *b[] = { pic }, *c[] = { &to };
            il2_call(m_town_put, l, b);
            il2_call(m_town_resize, l, c);
        }
        il2_drop(keep2);
    }
    il2_drop(keep);
}

// ---- the wall: the game's picture lies on it in all directions, ours has stones, so it gets a new way to lie on it ----
/// Where this corner is in the picture of the wall: along the wall, and up. One picture covers 28 m; the wall is straight up to z 55, then a half circle.
void town_lay(V3 p, V3 n, float *uv)
{
    if (fabsf(n.y) > .7f) { uv[0] = p.x / 28; uv[1] = p.z / 28; return; }
    float s, l = hypotf(n.x, n.z), tx = -n.z / l, tz = n.x / l;
    if (p.z <= 55) s = fabsf(n.x) > .7f ? p.z : p.x;
    else { float a = atan2f(p.x, p.z - 55); s = fabsf(cosf(a) * tx - sinf(a) * tz) > .6f ? a * 392 : hypotf(p.x, p.z - 55); }
    uv[0] = s / 28; uv[1] = p.y / 28;
}
int town_wall(void) { return il2_alive(il2_held(town_go)); }
/// A piece of the wall for the Wall Ripper gets our stone.
void town_dress(void *piece)
{
    void *r = town_wall() ? comp(piece, t_rend) : 0, *a[] = { il2_held(town_mat[0]) };
    if (!r || !il2_alive(a[0])) return;
    il2_call(m_town_set, r, a);
    shown(piece, 1);
}
/// The game's wall is not drawn while ours is. While the Wall Ripper has it in pieces, his pieces are drawn instead.
void town_watch(void)
{
    static int torn_ = -1;
    if (!town_wall()) { torn_ = -1; return; }
    int torn = rip_wall_open();
    if (torn != torn_) { torn_ = torn; go_show(il2_held(town_go), !torn); }
    for (int i = 0; i < 2; i++) { unsigned char no = 0; void *a[] = { &no }, *r = il2_held(town_old[i]); if (il2_alive(r)) il2_call(m_rend_on, r, a); }
}

static void town_build_wall(void)
{
    void *r1 = comp(find("Walls"), t_rend), *r2 = comp(find("Brick"), t_rend), *like = r1 ? il2_call(m_mat, r1, 0) : 0, *mat = il2_alive(like) ? material_like(like) : 0, *pic = mat ? town_pic("wall") : 0;
    if (mat) town_mat[0] = il2_hold(mat);
    if (!r1 || !r2 || !pic) return;
    int32_t raw;
    memcpy(&raw, townwall_pak, 4);
    int vn = raw / 6;
    short *d = malloc(raw);
    V3 *v = malloc(vn * sizeof *v), *n = malloc(vn * sizeof *n);
    float *uv = malloc(vn * 2 * sizeof *uv);
    int *t = malloc(vn * sizeof *t);
    if (d && v && n && uv && t && unpack(townwall_pak + 4, (int)(1 << 20), (unsigned char *)d, raw)) {
        for (int i = 0; i < vn; i++) { v[i] = (V3){ d[i * 3] / 64.f, d[i * 3 + 1] / 64.f, d[i * 3 + 2] / 64.f }; t[i] = i; }
        for (int i = 0; i + 2 < vn; i += 3) {
            V3 f = vcross(vsub(v[i + 1], v[i]), vsub(v[i + 2], v[i]));
            f = vlen(f) > 1e-9f ? vunit(f) : (V3){ 0, 1, 0 };
            for (int k = i; k < i + 3; k++) { n[k] = f; town_lay(v[k], f, uv + k * 2); }
        }
        material_picture_only(mat, pic);
        float one[2] = { 1, 1 }; void *a[] = { one };
        if (m_town_scale) il2_call(m_town_scale, mat, a);
        material_tint(mat, .86f, .85f, .83f, 1);
        void *m = mesh_raw(v, n, uv, vn, t, vn), *o = m ? thing("DoggoLeveling_TownWall", 0, (V3){ 0, 0, 0 }, m, mat) : 0;
        if (m) town_mesh = il2_hold(m);
        if (o) { town_go = il2_hold(o); town_old[0] = il2_hold(r1); town_old[1] = il2_hold(r2); }
    }
    free(d); free(v); free(n); free(uv); free(t);
    town_watch();
}

/// One thing at a time, so nothing stutters. 1: there is nothing left to do.
static int town_paint(void)
{
    if (!town_read) { town_read = 1; town_mn = 1; town_look(); return 0; }
    int all = 0;
    for (int i = 0; i < TOWN_SWAPS; i++) for (int k = 0; k < town_swaps[i].kinds; k++) {
        if (all++ != town_step) continue;
        town_step++;
        char s[16];
        int my = -1;
        for (int j = 0; j < town_n; j++) {
            void *r = town_r[j].what == i ? il2_held(town_r[j].rend) : 0, *tr = il2_alive(r) ? go_transform(r) : 0;
            if (!tr || town_kind(game_pos(tr), town_swaps[i].kinds) != k) continue;
            if (my < 0) {
                snprintf(s, sizeof s, "%s%d", town_swaps[i].pic, k);
                void *pic = town_mn < TOWN_MINE ? town_pic(s) : 0, *mat = pic ? material_like(il2_held(town_r[j].old)) : 0;
                if (!mat) return 0;
                material_picture_only(mat, pic);
                my = town_mn++;
                town_mat[my] = il2_hold(mat);
            }
            void *a[] = { il2_held(town_mat[my]) };
            il2_call(m_town_set, r, a);
            town_r[j].mine = (signed char)my;
        }
        return 0;
    }
    if (town_step - all < TOWN_GROUND) { town_floor(town_step++ - all); return 0; }
    town_build_wall();
    return 1;
}

static void town_down(void)
{
    for (int i = 0; i < town_n; i++) {
        void *r = il2_held(town_r[i].rend), *old = il2_held(town_r[i].old), *a[] = { old };
        if (town_r[i].mine >= 0 && il2_alive(r) && il2_alive(old)) il2_call(m_town_set, r, a);
        il2_drop(town_r[i].rend); il2_drop(town_r[i].old);
    }
    for (int i = 0; i < town_ln; i++) {
        void *l = il2_held(town_l[i].layer), *a[] = { il2_held(town_l[i].pic) }, *b[] = { town_l[i].size };
        if (il2_alive(l) && il2_alive(a[0])) { il2_call(m_town_put, l, a); il2_call(m_town_resize, l, b); }
        il2_drop(town_l[i].layer); il2_drop(town_l[i].pic);
    }
    gone(&town_go); gone(&town_mesh);
    for (int i = 0; i < 2; i++) { unsigned char yes = 1; void *a[] = { &yes }, *r = il2_held(town_old[i]); if (il2_alive(r)) il2_call(m_rend_on, r, a); forget(&town_old[i]); }
    for (int i = 0; i < TOWN_MINE; i++) { gone(&town_mat[i]); gone(&town_tex[i]); }
    town_n = town_ln = town_mn = town_tn = town_step = town_up = town_done = town_read = 0;
}

static void town_tick(void)
{
    const char *map = map_name();
    if (strcmp(town_where, map)) { town_down(); snprintf(town_where, sizeof town_where, "%s", map); town_tried = 0; town_next = now_s() + 1.5; }
    if (now_s() < town_next) return;
    int want = town_looks() && strstr(map, "Shiganshina") != 0;
    if (town_up && !want) { if (rip_wall_open()) return; town_down(); }          // not while the wall is in pieces
    if (!want) { town_next = now_s() + .5; return; }
    if (town_done) { town_next = now_s() + .3; if (town_n && !il2_alive(il2_held(town_r[0].rend))) { town_down(); town_next = now_s() + 1.5; return; } town_watch(); return; }      // the same map once more
    V3 at;
    if (rip_wall_open() || !my_place(&at)) { town_next = now_s() + 1; return; }
    town_next = now_s() + .08;
    town_up = 1;
    if (town_paint()) { town_done = 1; if (!town_n) say("the new look of Shiganshina: nothing to paint was found"); }
}
