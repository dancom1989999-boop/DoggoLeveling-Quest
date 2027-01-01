// The new look of Shiganshina and Crystal Caverns: new pictures for everything that stands there, made by us (tools/paint.py and townpack.py). Only what you see changes, and only for you:
// every shape you walk on, hook or break stays the game's own. So it works on every server and with every boss, also while the Wall Ripper tears the wall and throws
// the houses: he takes them as they are. Part of forest.c. The same as Town.cs of the PC version.
static const unsigned char *towntex_bin;
static const unsigned char *townwall_pak;
static const unsigned char *crystals_pak;
typedef struct { const char *mat, *pic; int kinds; } TownSwap;          // a material of the game, our picture for it. More than one kind: a house gets one by its place
static const TownSwap town_swaps[] = {
    { "House_01_LOD1", "house01_", 2 }, { "House_02_LOD1", "house02_", 2 }, { "House_03_LOD1", "house03_", 2 }, { "House_05_LOD1", "house05_", 2 }, { "House_06_LOD1", "house06_", 2 },
    { "House_07_LOD1", "house07_", 2 }, { "House_09_LOD1", "house09_", 2 }, { "House_10_LOD1", "house10_", 2 }, { "House_11_LOD1", "house11_", 2 },
    { "House_04_LOD1", "house04_", 1 }, { "House_08_LOD1", "house08_", 1 }, { "House_13_LOD1", "house13_", 1 }, { "Castle", "castle_", 1 }, { "Bridge", "bridge_", 1 }, { "Tower2", "tower_", 1 } };
#define TOWN_SWAPS (int)(sizeof town_swaps / sizeof *town_swaps)
static const struct { const char *old, *pic; float size; } town_ground[] = { { "Dirt04", "dirt", 7 }, { "grass01", "grass", 6 }, { "cobblestone_floor_03_diff_2k", "cobble", 6 }, { "coast_sand_rocks_02_diff_2k", "dirt", 8 }, { "GrassShigOuter", "grass", 7 },
    { "Floor", "cave_floor", 15 }, { "ColumnFloor001", "cave_floor", 15 } };
#define TOWN_GROUND 5
static const struct { const char *mat, *pic; float repeat; } cave_swaps[] = { { "Wall", "cave_rock", 23 }, { "Floor", "cave_floor", 6 }, { "Brick", "cave_brick", 9 }, { "Trapdoor", "cave_planks", 5 }, { "Wood", "cave_planks", 6 } };
#define CAVE_SWAPS 5
#define CAVE_THINGS 120
#define CAVE_PIECES 64
static struct { uint32_t rend, old; } cave_r[CAVE_THINGS];             // things with more than one material
static uint32_t cave_go[CAVE_PIECES], cave_mesh[CAVE_PIECES];
static int cave_n, cave_pieces;
static unsigned char *cave_raw;
#define TOWN_THINGS 1500
#define TOWN_MINE 40
static struct { uint32_t rend, old; signed char what, mine; } town_r[TOWN_THINGS];      // what: which line of the table; mine: which of my materials it has now, -1 none
static struct { uint32_t layer, pic; float size[3]; } town_l[12];
static int town_lit;
static double town_began;
static uint32_t town_tex[TOWN_MINE], town_mat[TOWN_MINE], town_go, town_mesh, town_old[2];
static int town_n, town_ln, town_mn, town_tn, town_step, town_up, town_done, town_tried, town_read;
static double town_next;
static char town_where[60];
static void *m_town_name, *m_town_set, *m_town_data, *m_town_layers, *m_town_get, *m_town_put, *m_town_size, *m_town_resize, *m_town_scale, *m_town_all, *m_town_put_all;

int town_looks(void) { return maps_in() && pr_option("set_town_look", 1) == 1; }
int cave_looks(void) { return maps_in() && pr_option("set_cave_look", 1) == 1; }
static void town_flip(const char *key, int on, const char *name)
{
    if (maps_need()) return;
    pr_put(key, on ? 1 : 2);
    town_next = 0; town_tried = 0;
    note("The new look of %s: %s", name, on ? "ON, for you alone" : "off");
}
void town_next_look(void) { town_flip("set_town_look", !town_looks(), "Shiganshina"); }
static const unsigned char *cave_pak, *cave3_pak, *cave4_pak, *deep_pak;
void cave_next_look(void) { if (cave_deep() || cave_ember()) { note("This map brings its own look with it"); return; } town_flip("set_cave_look", !cave_looks(), "Crystal Caverns"); }
static const char *look_status(int on, const char *map) { return !maps_in() ? "Needs Doggo Maps" : !on ? "Off" : town_up && !town_done && strstr(map_name(), map) ? "Being painted.." : "ON"; }
const char *town_status(void) { return look_status(town_looks(), "Shiganshina"); }
const char *cave_status(void) { return cave_deep() || cave_ember() ? "ON, with that map" : look_status(cave_looks(), "CrystalCaves"); }

static const unsigned char *town_where_pic(const char *name, int32_t *h)
{
    const unsigned char *p = towntex_bin;
    int32_t many;
    memcpy(&many, p, 4);
    p += 4;
    for (; many > 0; many--) {
        memcpy(h, p + 12, 20);
        if (!strncmp((const char *)p, name, 12)) return p + 32;
        p += 32 + (h[4] + 3) / 4 * 4;
    }
    return 0;
}
static void town_ahead(const char *name) { int32_t h[5]; const unsigned char *p = town_where_pic(name, h); if (p) ahead_ask(p, h[4], h[3]); }
static void *town_pic(const char *name)
{
    int32_t h[5];
    const unsigned char *p = town_where_pic(name, h);
    unsigned char *d = p && town_tn < TOWN_MINE ? unpacked(p, h[4], h[3]) : 0;
    void *t = 0;
    if (d) {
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

static void town_ready(void)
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
        m_town_all = il2_method(re, "get_sharedMaterials", 0, 0);
        m_town_put_all = il2_method(re, "set_sharedMaterials", 1, 0);
    }
}

static void town_look(void)                                  // everything that gets a new picture
{
    town_ready();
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
    if (p.z <= 55) s = fabsf(n.x) > .7f ? (p.x > 0 ? 1 : -1) * (392 * PI / 2 + 55 - p.z) : p.x;      // it runs on into the half circle: no stones are torn where they meet
    else { float a = atan2f(p.x, p.z - 55); s = fabsf(cosf(a) * tx - sinf(a) * tz) > .707f ? a * 392 : hypotf(p.x, p.z - 55); }
    uv[0] = s / 28; uv[1] = p.y / 28;
}
/// The light on a corner of the wall: the game paints its own only on its own things. The sun stands nearly above. Half as bright as meant (corner_light).
void town_tint(V3 p, V3 n, float *rgb)
{
    float v = .68f + .10f * n.y + .07f * n.x + .05f * n.z + .27f * fmaxf(0, n.y * .985f - n.x * .11f - n.z * .13f) - .16f * clamp01(1 - p.y / 26);
    float w = sinf(p.x * .071f + p.z * .043f + 1.3f * sinf(p.z * .031f)) + sinf(p.z * .089f - p.x * .037f + 1.7f * sinf(p.x * .023f)), q = sinf(p.x * .19f + p.z * .23f + p.y * .11f);      // stains, never twice the same
    v *= 1 + .055f * w + .045f * q;
    float g = clamp01(.35f * sinf(p.x * .047f - p.z * .059f + 2) + .25f * q + .35f - p.y / 60) * .3f;
    rgb[0] = v * .5f * (1 - .24f * g); rgb[1] = v * .495f; rgb[2] = v * .485f * (1 - .3f * g);
}
void town_light(void *mesh, const V3 *v, const V3 *n, V3 at, int vn)
{
    float *c = town_lit && il2_alive(mesh) ? malloc(vn * 3 * sizeof *c) : 0;
    if (!c) return;
    for (int i = 0; i < vn; i++) town_tint(vadd(v[i], at), n[i], c + i * 3);
    corner_light(mesh, c, vn);
    free(c);
}
int town_wall(void) { return il2_alive(il2_held(town_go)); }
void town_show(int on) { if (town_wall()) go_show(il2_held(town_go), on); }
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
    int houses_solid = 0;                                    // an older doggomaps.pak has no such houses
    { int32_t many; memcpy(&many, townwall_pak, 4); houses_solid = many > 11896 * 18; }
    void *r1 = comp(find("Walls"), t_rend), *r2 = comp(find("Brick"), t_rend), *like = r1 ? il2_call(m_mat, r1, 0) : 0, *pic = town_pic("wall"), *mat = pic && shaded() ? corner_material(pic, 1, 1, 1, 0) : 0;
    town_lit = mat != 0;
    if (!mat && il2_alive(like)) mat = material_like(like);
    if (mat) town_mat[0] = il2_hold(mat);
    if (!r1 || !r2 || !pic || !mat) return;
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
        if (!town_lit) {
            material_picture_only(mat, pic);
            float one[2] = { 1, 1 }; void *a[] = { one };
            if (m_town_scale) il2_call(m_town_scale, mat, a);
            material_tint(mat, .66f, .65f, .62f, 1);
        }
        void *m = mesh_raw(v, n, uv, vn, t, vn);
        town_light(m, v, n, (V3){ 0, 0, 0 }, vn);
        void *o = m ? thing("DoggoLeveling_TownWall", 0, (V3){ 0, 0, 0 }, m, mat) : 0;
        if (m) town_mesh = il2_hold(m);
        static const float houses[10][6] = { /* the stone houses around the two river tunnels, from tools/town/gatehouse.py: middle and half size */
            { -319.07f, 15.75f, 310.30f, 1.77f, 15.75f, 19.70f }, { -291.43f, 15.75f, 310.30f, 1.77f, 15.75f, 19.70f }, { -305.25f, 31.00f, 309.75f, 16.70f, 2.70f, 20.25f }, { -318.55f, 26.00f, 310.30f, 2.30f, 5.50f, 19.70f }, { -291.95f, 26.00f, 310.30f, 2.30f, 5.50f, 19.70f },
            { -283.07f, 15.75f, 346.30f, 1.77f, 15.75f, 17.70f }, { -255.43f, 15.75f, 346.30f, 1.77f, 15.75f, 17.70f }, { -269.25f, 31.00f, 345.75f, 16.70f, 2.70f, 18.25f }, { -282.55f, 26.00f, 346.30f, 2.30f, 5.50f, 17.70f }, { -255.95f, 26.00f, 346.30f, 2.30f, 5.50f, 17.70f } };
        for (int i = 0; o && i < 10 && houses_solid; i++) {
            const float *h = houses[i];
            void *c = thing("wall", go_transform(o), (V3){ h[0], h[1], h[2] }, 0, 0);
            if (c) { game_scale(go_transform(c), (V3){ h[3] * 2, h[4] * 2, h[5] * 2 }); game_add(c, t_box); }
        }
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

// ---- Crystal Caverns: many things there share one shape with several materials, and every pillar becomes a crystal of its own round the same trunk ----
static void cave_paint(int k)
{
    static void *k_mat;
    if (!k_mat) k_mat = il2_class("UnityEngine", "Material");
    void *a[] = { t_rend }, *all = m_objects && t_rend && m_town_all && m_town_put_all ? il2_call(m_objects, 0, a) : 0;
    uint32_t keep = all ? il2_hold(all) : 0;
    void *mat = 0;
    for (int i = 0; i < il2_count(all); i++) {
        void *r = il2_items(all)[i], *ms = il2_alive(r) ? il2_call(m_town_all, r, 0) : 0, *fresh = 0;
        int n = il2_count(ms), j = 0;
        if (n < 1 || n > 32) continue;
        uint32_t keep_ms = il2_hold(ms), keep_new = 0;
        for (int m = 0; m < n; m++) {
            char s[40];
            void *was = il2_items(ms)[m];
            if (!il2_alive(was) || !town_text(il2_call(m_town_name, was, 0), s, sizeof s)) continue;
            char *e = strstr(s, " (Inst");
            if (e) *e = 0;
            if (strcmp(s, cave_swaps[k].mat)) continue;
            if (!mat) {
                void *pic = town_pic(cave_swaps[k].pic), *base = k == 1 && il2_alive(il2_held(town_mat[1])) ? il2_held(town_mat[1]) : was;      // the floor's own material shines like water with a picture that has no alpha
                mat = pic && town_mn < TOWN_MINE ? material_like(base) : 0;
                if (!mat) { il2_drop(keep_ms); il2_drop(keep_new); il2_drop(keep); return; }
                town_mat[town_mn++] = il2_hold(mat);
                material_picture_only(mat, pic);
                material_map(mat, "_BumpMap", 0);
                float size[2] = { cave_swaps[k].repeat, cave_swaps[k].repeat }; void *b[] = { size };
                if (m_town_scale) il2_call(m_town_scale, mat, b);
            }
            if (!fresh) {
                if (!(fresh = il2_array(k_mat, n))) break;
                keep_new = il2_hold(fresh);
                for (int x = 0; x < n; x++) il2_items(fresh)[x] = il2_items(ms)[x];
            }
            il2_items(fresh)[m] = mat;
        }
        if (fresh) {
            while (j < cave_n && il2_held(cave_r[j].rend) != r) j++;
            if (j == cave_n && cave_n < CAVE_THINGS) { cave_r[j].rend = il2_hold(r); cave_r[j].old = il2_hold(ms); cave_n++; }
            void *b[] = { fresh };
            if (j < cave_n) il2_call(m_town_put_all, r, b);
        }
        il2_drop(keep_ms); il2_drop(keep_new);
    }
    il2_drop(keep);
}

/// One crystal piece. The pack: how many, then place and corners of each, then for each x, y, z and the picture, first all low halves and then all high halves.
static int cave_piece(int g)
{
    int32_t many, n, at;
    float c[3];
    memcpy(&many, cave_raw, 4);
    if (g >= many || g >= CAVE_PIECES) return 0;
    at = 4 + many * 16;
    for (int i = 0; i < g; i++) { memcpy(&n, cave_raw + 4 + i * 16 + 12, 4); at += n * 10; }
    memcpy(c, cave_raw + 4 + g * 16, 12);
    memcpy(&n, cave_raw + 4 + g * 16 + 12, 4);
    const unsigned char *d = cave_raw + at;
    V3 *v = malloc(n * sizeof *v), *nn = malloc(n * sizeof *nn);
    float *uv = malloc(n * 2 * sizeof *uv);
    int *t = malloc(n * sizeof *t);
    if (v && nn && uv && t) {
#define PART(p, i) (float)(short)(d[(p) * n + (i)] | d[(5 + (p)) * n + (i)] << 8)
        for (int i = 0; i < n; i++) { v[i] = (V3){ PART(0, i) / 256, PART(1, i) / 256, PART(2, i) / 256 }; uv[i * 2] = PART(3, i) / 2048; uv[i * 2 + 1] = PART(4, i) / 2048; t[i] = i; }
#undef PART
        for (int i = 0; i + 2 < n; i += 3) { V3 f = vcross(vsub(v[i + 1], v[i]), vsub(v[i + 2], v[i])); nn[i] = nn[i + 1] = nn[i + 2] = vlen(f) > 1e-9f ? vunit(f) : (V3){ 0, 1, 0 }; }
        void *m = mesh_raw(v, nn, uv, n, t, n), *o = m ? thing("DoggoLeveling_Crystals", 0, (V3){ c[0], c[1], c[2] }, m, il2_held(town_mat[0])) : 0;
        if (m) cave_mesh[g] = il2_hold(m);
        if (o) { cave_go[g] = il2_hold(o); go_show(o, 0); }  // all of them at once, when the last one is there
    }
    free(v); free(nn); free(uv); free(t);
    return g + 1 < many;
}

static int cavern(void)
{
    int k = town_step++;
    if (k == 0) { town_ready(); town_mn = 1; return 0; }
    if (--k < CAVE_SWAPS) { cave_paint(k); return 0; }
    if (cave_pak) return 1;                                  // all else is in a file of its own now: cave.inc. What is below is for a Doggo Maps before 1.85.0
    k -= CAVE_SWAPS;
    if (k < 2) { town_floor(TOWN_GROUND + k); return 0; }
    if (k == 2) {
        void *r = comp(find("Columns1"), t_rend), *ms = r && m_town_all ? il2_call(m_town_all, r, 0) : 0, *like = il2_count(ms) ? il2_items(ms)[il2_count(ms) - 1] : 0;
        void *mat = il2_alive(like) ? material_like(like) : 0, *pic;
        if (!mat) return 1;
        town_mat[0] = il2_hold(mat);
        if (!(pic = town_pic("cave_crystal"))) return 1;
        material_picture_only(mat, pic);
        material_map(mat, "_BumpMap", 0);
        if ((pic = town_pic("cave_glow"))) material_map(mat, "_EmissionMap", pic);
        float one[2] = { 1, 1 }; void *a[] = { one };
        if (m_town_scale) il2_call(m_town_scale, mat, a);
        int32_t raw;
        memcpy(&raw, crystals_pak, 4);
        if (!(cave_raw = unpacked(crystals_pak + 4, 1 << 24, raw))) return 1;
        return 0;
    }
    if (cave_raw && cave_piece(cave_pieces++)) return 0;
    free(cave_raw); cave_raw = 0;
    int there = 0;
    for (int i = 0; i < cave_pieces && i < CAVE_PIECES; i++) { void *o = il2_held(cave_go[i]); if (il2_alive(o)) { go_show(o, 1); there++; } }
    if (there < cave_pieces) { for (int i = 0; i < CAVE_PIECES; i++) { gone(&cave_go[i]); gone(&cave_mesh[i]); } say("the new crystals: %d of %d, so the old ones stay", there, cave_pieces); cave_pieces = 0; return 1; }
    static const char *const old[] = { "Columns1", "Columns2" };
    for (int i = 0; i < 2; i++) { unsigned char no = 0; void *a[] = { &no }, *r = comp(find(old[i]), t_rend); if (r) { town_old[i] = il2_hold(r); il2_call(m_rend_on, r, a); } }
    return 1;
}

static void town_down(void)
{
    for (int i = 0; i < cave_n; i++) {
        void *r = il2_held(cave_r[i].rend), *old = il2_held(cave_r[i].old), *a[] = { old };
        if (il2_alive(r) && old) il2_call(m_town_put_all, r, a);
        il2_drop(cave_r[i].rend); il2_drop(cave_r[i].old);
    }
    for (int i = 0; i < CAVE_PIECES; i++) { gone(&cave_go[i]); gone(&cave_mesh[i]); }
    free(cave_raw); cave_raw = 0; cave_n = cave_pieces = 0;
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
    if (strcmp(town_where, map)) { town_down(); snprintf(town_where, sizeof town_where, "%s", map); town_tried = 0; town_next = now_s() + .3; town_began = now_s(); }
    if (now_s() < town_next) return;
    int cave = strstr(map, "CrystalCaves") != 0, want = cave ? cave_looks() || cave_deep() || cave_ember() || cave_blue() : strstr(map, "Shiganshina") && !town_old_here() && (town_looks() || town_map_wanted());
    if (town_up && !want) { if (rip_wall_open()) return; town_down(); }          // not while the wall is in pieces
    if (!want) { town_next = now_s() + .5; return; }
    if (town_done) { town_next = now_s() + .3; if ((town_n && !il2_alive(il2_held(town_r[0].rend))) || (cave_n && !il2_alive(il2_held(cave_r[0].rend)))) { town_down(); town_next = now_s() + 1.5; return; } town_watch(); return; }      // the same map once more
    V3 at;
    if (rip_wall_open() || !my_place(&at)) { town_next = now_s() + 1; return; }
    double t0 = now_s(), most = t0 - town_began < 6 ? .012 : .004;      // while the map is just there nobody minds, later nothing may stutter
    town_next = 0;
    town_up = 1;
    int over = 0;
    while (!over && now_s() - t0 < most) over = cave ? cavern() : town_paint();
    if (over) { town_done = 1; if (!town_n && !cave_n) say("the new look of %s: nothing to paint was found", map); }
}
