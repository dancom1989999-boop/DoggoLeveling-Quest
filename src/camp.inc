// Foxwood Camp: the better Training map. An own camp in the woods around the game's field: barracks, a mess hall, stables, a smithy, tall frames to swing
// through, a course of beams, walls, nets and ropes. The middle stays open: tools/camp.py keeps everything away from the places of the bosses, from where
// titans begin, and from the line of the female titan. Part of forest.c: it uses the same shapes, pictures and materials. The two are never there together.
static const unsigned char *camp_pak;
static const unsigned char *camp_shade;                             // the light on its houses: tools/campshade.cpp wrote it
typedef struct { float x, z; int vn, tn; const float *v; const int32_t *t; uint32_t go, mesh; int shown; V3 seen; } Way;
#define WAYS 90
typedef struct { Ent *list; Way *way; const float *circle, *trees; int n, ways, circles, tree_n; } Layout;
static Layout camp_layout[2];                               // the whole one, the small one
static struct { uint32_t mat; int first, n; } camp_look;     // the material of the leaves; its shapes begin here
static Ent *camp;
static Way *camp_way, camp_hills;
static const float *camp_reach, *camp_circle, *camp_trees;
static float *forest_circle_was;
static const float *forest_solid_was;
static int camp_n, camp_ways, camp_circles, camp_tree_n, camp_tried, camp_says = -1, circle_n_was, solid_n_was;
static uint32_t camp_ground, camp_far, camp_mist[2], camp_plain, camp_glow[4];      // below what stands in the mist, and what is added to it; without light; lamps at night in four strengths
static int camp_all, camp_next_ent;                         // everything is built
static double camp_next, camp_push;
static const char *camp_why = "", *look_why = "";
static int look_up, look_tried;
static double look_next;

static const unsigned char *camp_mesh_at(const unsigned char *p, Way *w, int wide)
{
    int32_t n[2];
    memcpy(n, p, 8);
    w->vn = n[0]; w->tn = n[1]; w->v = (const float *)(p + 8); w->t = (const int32_t *)(p + 8 + n[0] * wide * 4);
    return p + 8 + n[0] * wide * 4 + n[1] * 4;
}
static const unsigned char *camp_layout_at(const unsigned char *p, Layout *l, int first)
{
    int32_t n, houses, refills;
    const unsigned char *a = p; memcpy(&houses, a, 4); p += 4 + houses * 20;
    const unsigned char *b = p; memcpy(&refills, b, 4); p += 4 + refills * 16;
    l->list = calloc(houses + refills, sizeof *l->list); l->way = calloc(WAYS, sizeof *l->way);
    if (!l->list || !l->way) { free(l->list); free(l->way); *l = (Layout){ 0 }; return 0; }
    for (int i = 0; i < houses; i++) { const float *f = (const float *)(a + 4 + i * 20); l->list[l->n++] = (Ent){ E_HOUSE, (unsigned char)(first + *(const int32_t *)f), 0, -1, { f[1], f[2], f[3] }, f[4], 0, 0, 0 }; }
    for (int i = 0; i < refills; i++) { const float *f = (const float *)(b + 4 + i * 16); l->list[l->n++] = (Ent){ E_REFILL, 0, 0, -1, { f[0], f[1], f[2] }, f[3], 0, 0, 0 }; }
    memcpy(&l->circles, p, 4); l->circle = (const float *)(p + 4); p += 4 + l->circles * 16;
    memcpy(&l->tree_n, p, 4); l->trees = (const float *)(p + 4); p += 4 + l->tree_n * 16;
    memcpy(&n, p, 4); p += 4;
    for (int i = 0; i < n; i++) {
        Way w = { 0 };
        memcpy(&w.x, p, 4); memcpy(&w.z, p + 4, 4);
        p = camp_mesh_at(p + 8, &w, 6);
        if (l->ways < WAYS) l->way[l->ways++] = w;
    }
    return p;
}
static void camp_pick(int size)                             // 1 the whole one, 2 the small one
{
    const Layout *l = &camp_layout[size == 2];
    camp = l->list; camp_n = l->n; camp_way = l->way; camp_ways = l->ways; camp_circle = l->circle; camp_circles = l->circles; camp_trees = l->trees; camp_tree_n = l->tree_n;
}
static int camp_read(void)
{
    const unsigned char *p = camp_pak + 4;
    int32_t n, h[4], z[2];
    if (camp_layout[1].list) return 1;
    if (camp_layout[0].list) return 0;
    memcpy(&n, p, 4); p += 4;
    int first = 0;
    while (first < MODELS && shape[first].name) first++;     // after the ones of the forest
    if (first + n > MODELS) return 0;
    camp_look.first = first; camp_look.n = n;
    for (int i = 0; i < n; i++) {
        float step;
        memcpy(h, p + 12, 16); memcpy(&step, p + 28, 4); memcpy(z, p + 32, 8);
        shape[first + i] = (Shape){ (const char *)p, p + 40, 0, step, h[0], h[1], h[2], h[3] & 0xffff, z[0], z[1], 0, 0, 0, 0, 0, (h[3] >> 16) * 3 };
        p += 40 + (z[1] + 3) / 4 * 4;
    }
    camp_reach = (const float *)p; p += n * 4;
    for (int i = 0; i < 2; i++) if (!(p = camp_layout_at(p, &camp_layout[i], first))) return 0;
    camp_mesh_at(p, &camp_hills, 6);
    return 1;
}

/// The light on the corners of a house of the camp: a low yellow sun, a lot of light from the sky, and lamps. The numbers are those of the PC version.
static int camp_light(const Shape *s, const V3 *v, const V3 *n, float *rgb)
{
    static const float deep[3] = { .30f, .29f, .28f }, sky[3] = { .54f, .54f, .55f }, sun[3] = { .70f, .65f, .52f }, lamp[3] = { .9f, .58f, .28f };
    int which = (int)(s - shape) - camp_look.first, h[3];
    if (!camp_look.n || which < 0 || which >= camp_look.n) return 0;
    const unsigned char *p = camp_shade + 8;
    int32_t many;
    memcpy(&many, camp_shade + 4, 4);
    unsigned char *raw = 0;
    if (many == camp_look.n) {
        for (int i = 0; i < which; i++) { memcpy(h, p, 12); p += 12 + (h[2] + 3) / 4 * 4; }
        memcpy(h, p, 12);
        if (h[0] == s->vn && h[1] == s->vn * 3 && (raw = malloc(h[1])) && !unpack(p + 12, h[2], raw, h[1])) { free(raw); raw = 0; }
    }
    unsigned char at[3] = { 0, 0, 0 };
    for (int i = 0; i < s->vn; i++, rgb += 3) {
        float open, lit, warm = 0;
        if (raw) { for (int q = 0; q < 3; q++) at[q] = (unsigned char)(at[q] + raw[q * s->vn + i]); open = at[0] / 252.f; lit = at[1] / 252.f; warm = at[2] / 252.f; }
        else { open = .55f + .32f * n[i].y - .1f * clamp01(1 - v[i].y / 2); lit = .26f * hypotf(n[i].x, n[i].z) + .56f * fmaxf(0, n[i].y); }      // the file is of another camp.pak: simple light
        for (int q = 0; q < 3; q++) rgb[q] = .5f * (deep[q] + sky[q] * open + sun[q] * lit + lamp[q] * warm);
    }
    free(raw);
    return 1;
}

static int camp_map(void) { return strstr(map_name(), "Training") != 0; }
/// 0 off, 1 the whole one, 2 the small one.
static int camp_size(int v) { return v == 1 || v == 2 ? v : 0; }
int camp_wanted(void) { return !maps_in() ? 0 : camp_size(in_room ? camp_says : (int)pr_get("set_camp")); }
int camp_shown(void) { return camp_up; }
const char *camp_status(void)
{
    int w = camp_wanted();
    return !maps_in() ? "Needs Doggo Maps" : !w ? forest_mine() ? "Off" : "Off (the host decides)" : camp_up == w ? w == 2 ? "Small" : "Whole" : *camp_why ? camp_why : w == 2 ? "Small, go to Training" : "Whole, go to Training";
}
void camp_switch(void)                                      // off, small, whole
{
    if (maps_need()) return;
    if (!forest_mine()) { note("Only the host can switch Foxwood Camp. You can use the better look"); return; }
    static const int after[] = { 2, 0, 1 };
    int to = after[camp_wanted()];
    pr_put("set_camp", to);
    if (in_room) { room_put("dgCamp", net_int(to), 0, 0); camp_says = to; }
    camp_next = 0; camp_tried = 0;
    note("Foxwood Camp: %s%s", !to ? "off" : to == 2 ? "the small one" : "the whole one", to && !camp_map() ? ". Go to the Training map to see it" : "");
}
int camp_looks(void) { return maps_in() && pr_get("set_camp_look") == 1; }
const char *camp_look_status(void) { return !camp_looks() ? "Off" : camp_up ? "Not needed now" : look_up ? "ON" : camp_map() && *look_why ? look_why : "ON, on that map"; }
void camp_next_look(void)
{
    if (maps_need()) return;
    int on = !camp_looks();
    pr_put("set_camp_look", on);
    look_next = 0; look_tried = 0;
    note(on ? "Training: only the better look, for you alone" : "The better look on its own: off");
}
static void camp_ask(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + .5;
    void *v = in_room ? room_prop("dgCamp") : 0;
    camp_says = il2_is(v, "Int32") ? camp_size(UNBOX(v, int32_t)) : -1;
    int mine = camp_size((int)pr_get("set_camp"));
    if (camp_says < 0 && am_host && in_room && mine) { room_put("dgCamp", net_int(mine), 0, 0); camp_says = mine; }      // a new server, and the host has it on
}

/// Flat colours that need no light: the ways, and the mountains far away. The mist does not reach them.
static void camp_flat(Way *w, uint32_t *mat, int picture, float y)
{
    V3 *v = malloc(w->vn * sizeof *v), *n = malloc(w->vn * sizeof *n);
    float *uv = calloc(w->vn * 2, sizeof *uv), *c = malloc(w->vn * 4 * sizeof *c);
    if (!il2_alive(il2_held(*mat))) {
        void *m = shader_material("Sprites/Default");
        forget(mat); *mat = m ? il2_hold(m) : 0;
        if (m && picture) material_picture_only(m, il2_held(tex[4]));
        if (m) material_queue(m, picture ? 2606 : 2550);     // after everything solid and after the sky
    }
    if (v && n && uv && c && il2_alive(il2_held(*mat))) {
        for (int i = 0; i < w->vn; i++) {
            const float *f = w->v + i * 6;
            v[i] = (V3){ f[0] - w->x, 0, f[2] - w->z }; n[i] = (V3){ 0, 1, 0 };
            if (picture) { uv[i * 2] = f[3]; uv[i * 2 + 1] = f[4]; c[i * 4] = .80f; c[i * 4 + 1] = .78f; c[i * 4 + 2] = .70f; c[i * 4 + 3] = f[5]; }
            else { v[i].y = f[1]; memcpy(c + i * 4, f + 3, 12); c[i * 4 + 3] = 1; }
        }
        void *m = mesh_raw(v, n, uv, w->vn, w->t, w->tn);
        if (m) {
            w->mesh = il2_hold(m);
            mesh_colours(m, c, w->vn);
            void *o = thing("DoggoLeveling_Ground", 0, (V3){ w->x, y, w->z }, m, il2_held(*mat));
            if (o) { w->go = il2_hold(o); w->shown = 1; w->seen = (V3){ 0, -9, 0 }; }
        }
    }
    free(v); free(n); free(uv); free(c);
}
/// The highest tops would be behind the end of what can be seen, and the stars before them.
/// The game's eyes end at about 1000 m. The mountains stand up to 1300 m from the far corner of the map, so here the eyes see further. Put back when the map goes.
#define FAR_SEE 1800.f
static uint32_t far_cam; static float far_was, far_next;
static void *m_cam_main, *m_far_get, *m_far_set;
static void near_again(void)
{
    void *c = far_cam ? il2_held(far_cam) : 0;
    if (il2_alive(c) && m_far_set) { void *v = il2_call(m_far_get, c, 0); if (v && UNBOX(v, float) == FAR_SEE) { float f = far_was; void *a[] = { &f }; il2_call(m_far_set, c, a); } }
    if (far_cam) il2_drop(far_cam);
    far_cam = 0;
}
static void see_far(void)
{
    if (now_s() < far_next) return;
    far_next = now_s() + .25f;
    if (!m_cam_main) { void *k = il2_class("UnityEngine", "Camera"); m_cam_main = il2_method(k, "get_main", 0, 0); m_far_get = il2_method(k, "get_farClipPlane", 0, 0); m_far_set = il2_method(k, "set_farClipPlane", 1, 0); }
    if (!m_cam_main || !m_far_get || !m_far_set) return;
    void *c = il2_call(m_cam_main, 0, 0), *v = il2_alive(c) ? il2_call(m_far_get, c, 0) : 0;
    if (!v || UNBOX(v, float) >= FAR_SEE) return;
    if (!far_cam || il2_held(far_cam) != c) { near_again(); far_cam = il2_hold(c); far_was = UNBOX(v, float); }
    float f = FAR_SEE; void *a[] = { &f };
    il2_call(m_far_set, c, a);
}
static void hills_nearer(const Way *w) { void *o = il2_held(w->go); if (il2_alive(o)) game_place(go_transform(o), (V3){ -10, 0, 65 }, (Q4){ 0, 0, 0, 1 }); }      // wide around the middle of the map, and they stay there: see_far lets the eyes reach them from every corner
/// The better look: other pictures for the trees of the map and a new meadow over the old ground. It needs nobody else.
static struct { uint32_t mat, old; } other_shader;
/// The game's trunks here have their light in a picture of their own, but their material knows no colour. This one of the game's shaders knows both.
static void trunks_brighter(void *mat, float r, float g, float b)
{
    void *k = il2_class("UnityEngine", "Material"), *get = il2_method(k, "get_shader", 0, 0), *set = il2_method(k, "set_shader", 1, 0), *old = get && set ? il2_call(get, mat, 0) : 0;
    void *m = il2_alive(old) ? shader_material("Legacy Shaders/Diffuse") : 0, *sh = m ? il2_call(get, m, 0) : 0, *a[] = { sh };
    if (il2_alive(sh)) {
        other_shader.mat = il2_hold(mat); other_shader.old = il2_hold(old);
        il2_call(set, mat, a);
        material_tint(mat, r, g, b, 1);
    }
    if (m) game_destroy(m);
}
static void look_clear(void)
{
    void *m = il2_held(other_shader.mat), *a[] = { il2_held(other_shader.old) };
    if (il2_alive(m) && il2_alive(a[0])) il2_call(il2_method(il2_class("UnityEngine", "Material"), "set_shader", 1, 0), m, a);
    forget(&other_shader.mat); forget(&other_shader.old);
    undo_look(); gone(&mats[1]); gone(&mats[4]); look_up = 0;
}
static int look_build(void)
{
    void *pm = game_player(), *scene = pm ? il2_ref(pm, f_scene) : 0;
    if (!il2_alive(scene)) return 0;
    pictures(0, 2); pictures(5, 6);
    void *plain = mat_on(find("TallTreeTrunk")), *leaf = mat_on(find("TallTreeLeaves"));
    if (!il2_alive(il2_held(tex[0])) || !il2_alive(il2_held(tex[1])) || !il2_alive(il2_held(tex[5]))) { look_why = "Its pictures could not be made on this device"; return -1; }
    if (!plain || !leaf) { look_why = "Waiting for the trees of this map"; return 0; }
    swap("TallTreeTrunk", tex_on(plain), 0);
    swap("TallTreeLeaves", tex_on(leaf), 1);
    meadow(plain);
    trunks_brighter(plain, 2.4f, 2.4f, 2.7f);                // our picture is much darker than the one these trunks had
    if (!floor_go[0]) { look_why = "The meadow could not be made"; return -1; }
    look_up = 1;
    look_why = "";
    return 1;
}
static void camp_clear(void)
{
    near_again();
    if (camp_up) sky_place(0);
    for (int i = 0; i < camp_n; i++) ent_gone(&camp[i]);
    for (int i = camp_look.first; i < camp_look.first + camp_look.n; i++) { gone(&shape[i].mesh); gone(&shape[i].lamps); free(shape[i].box); free(shape[i].open); shape[i].box = 0; shape[i].open = 0; }
    gone(&shape[refill_shape].mesh); gone(&shape[refill_shape].lamps);
    for (int i = 0; i < camp_ways; i++) { gone(&camp_way[i].go); gone(&camp_way[i].mesh); camp_way[i].shown = 0; }
    gone(&camp_hills.go); gone(&camp_hills.mesh);
    gone(&camp_ground); gone(&camp_far); gone(&camp_look.mat);
    gone(&mats[2]); gone(&mats[3]); gone(&camp_mist[0]); gone(&camp_mist[1]); gone(&camp_plain);
    for (int i = 0; i < 4; i++) gone(&camp_glow[i]);
    camp_all = camp_next_ent = 0;
    forget(&refill_go);
    if (camp_up) { circle = forest_circle_was; circle_n = circle_n_was; solid = forest_solid_was; solid_n = solid_n_was; }
    camp_up = 0;
}
static int camp_build(int size)
{
    void *pm = game_player(), *scene = pm ? il2_ref(pm, f_scene) : 0;
    if (!il2_alive(scene)) return 0;
    if (!camp_read()) { camp_why = "It could not be read"; return -1; }
    camp_pick(size);
    pictures(1, 3); pictures(4, 5);
    void *plain = mat_on(find("TallTreeTrunk")), *leaf = mat_on(find("TallTreeLeaves"));
    if (!il2_alive(il2_held(tex[1])) || !il2_alive(il2_held(tex[2])) || !il2_alive(il2_held(tex[4]))) { camp_why = "Its pictures could not be made on this device"; return -1; }
    if (!plain || !leaf) { camp_why = "Waiting for the trees of this map"; return 0; }
    void *h = shaded_material(il2_held(tex[2]), 1, 1, 1), *l = picture_material(il2_held(tex[2]), 2000), *g = material_like(leaf);
    if (h) mats[2] = il2_hold(h);
    if (l) mats[3] = il2_hold(l);                            // lamps by day: the picture and the mist
    if (shaded()) {                                          // what stands in the mist: a black shape that knows the mist, and the lit one added to it. Deep in the mist: only the picture
        static const unsigned char black[16] = { 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255 };
        void *add = corner_material(il2_held(tex[2]), 1, 1, 1, 1), *low, *t, *deep;
        if (add) camp_mist[0] = il2_hold(add);
        if ((low = add ? shader_material("Unlit/Texture") : 0)) camp_mist[1] = il2_hold(low);
        if (low && (t = texture_raw(black, 2, 2, 1))) { material_picture_only(low, t); material_queue(low, 2000); }
        if ((deep = low ? picture_material(il2_held(tex[2]), 2000) : 0)) camp_plain = il2_hold(deep);
    }
    for (int i = 0; i < 4; i++) {                            // lamps at night: no mist colours them, so they get weaker with the distance
        void *m = shader_material("Sprites/Default");
        if (!m) break;
        camp_glow[i] = il2_hold(m); material_picture_only(m, il2_held(tex[2])); material_queue(m, 3700);
        material_tint(m, 1.45f, 1.25f, .95f, (const float[]){ 1, .7f, .4f, .18f }[i]);
    }
    if (g) { camp_look.mat = il2_hold(g); material_picture_only(g, il2_held(tex[1])); }
    if (!h || !l || !g) { camp_why = "Its materials could not be made"; return -1; }
    void *r = find("Refills/Box-Refill");
    if (!r) r = find("Box-Refill");
    if (r) refill_go = il2_hold(r);
    for (int i = 0; i < camp_ways; i++) camp_flat(&camp_way[i], &camp_ground, 1, .05f);
    camp_flat(&camp_hills, &camp_far, 0, 0);
    hills_nearer(&camp_hills);
    forest_circle_was = circle; circle_n_was = circle_n; forest_solid_was = solid; solid_n_was = solid_n;
    circle = (float *)camp_circle; circle_n = camp_circles; solid = camp_trees; solid_n = camp_tree_n;
    camp_up = size;
    camp_all = 0;
    sky_place(2);
    sky_far(il2_held(camp_hills.go), il2_held(camp_hills.mesh), il2_held(camp_far));
    camp_why = "";
    say("Foxwood Camp stands: size %d, %d things, %d circles", size, camp_n, camp_circles);
    tell("Welcome to Foxwood Camp. The road west leads to the houses");
    return 1;
}
static void camp_make(Ent *e)
{
    const Shape *s = &shape[e->what];
    if (e->kind != E_HOUSE || strncmp(s->name, "leaves", 6)) { built(e); return; }
    void *o = thing("DoggoLeveling_Leaves", 0, e->at, shape_mesh(&shape[e->what]), il2_held(camp_look.mat));
    e->state = 2;
    if (!o) return;
    e->go = il2_hold(o);
    tr_turn(go_transform(o), qturn(0, e->yaw, 0));
}
#define MIST 300.f                                           // from here on there is only mist
/// No mist reaches the ways, so they get thinner the way the ground gets misty: they are never suddenly there.
static void way_fade(Way *w, V3 me)
{
    float *c = malloc(w->vn * 4 * sizeof *c), most = 0;
    if (!c) return;
    for (int i = 0; i < w->vn; i++) {
        const float *f = w->v + i * 6;
        float a = f[5] * clamp01((MIST - hypotf(f[0] - me.x, f[2] - me.z)) / 280);
        c[i * 4] = .80f; c[i * 4 + 1] = .78f; c[i * 4 + 2] = .70f; c[i * 4 + 3] = a;
        most = fmaxf(most, a);
    }
    int want = most > .004f;
    if (want) mesh_colours(il2_held(w->mesh), c, w->vn);
    if (want != w->shown) { w->shown = want; go_show(il2_held(w->go), want); }
    w->seen = me;
    free(c);
}
static void ways_tick(V3 me)
{
    static int next;
    for (int i = 0, done = 0; i < camp_ways && done < 3; i++) {
        Way *w = &camp_way[next = (next + 1) % camp_ways];
        if (!w->go || (w->seen.y > -1 && hypotf(w->seen.x - me.x, w->seen.z - me.z) < 3)) continue;
        way_fade(w, me);
        done++;
    }
}
/// How far away things of this shape can be told from the mist. The low ones have only the misty ground behind them; high ones stand against the sky and are always drawn, but not on the two lowest levels.
static int utgard_clear(void);
static float camp_seen(const Ent *e) { (void)e; return quality() < 2 ? 380 : 1e9f; }      // the whole map is always there, also what stands deep in the mist. Only the two lowest levels leave that out
/// Everything stands. What still changes: what the mist hides, how much of the mist is on it, and its lamps at night.
static void camp_see(Ent *e, int i, V3 me)
{
    void *go = il2_held(e->go), *lamp = il2_held(e->look);
    if (e->state != 2 || !go) return;
    int leaves = e->kind == E_HOUSE && !strncmp(shape[e->what].name, "leaves", 6);
    float d = flat(me, e->at.x, e->at.z);
    int far = d > camp_seen(e) + (e->far ? 0 : 20);
    if (e->few) few_see(e, d, me, far);
    if (far != e->far) { e->far = far; shown(go, !far); go_show(lamp, !far); if (far && e->under) go_show(il2_held(e->under), 0); if (!far) e->mist = -1; }
    if (far) return;
    if (!leaves && camp_plain) {                             // near: one shape. In the mist: two. Deep in the mist: one again
        int deep = e->mist == 2 ? d > 235 : d > 250, mist = deep ? 2 : d > (utgard_clear() ? e->mist == 1 ? 62 : 70 : e->mist == 1 ? 42 : 50);      // the mist of Utgard begins further away
        if (mist != e->mist) {
            e->mist = mist;
            paint_on(go, il2_held(mist == 2 ? camp_plain : mist ? camp_mist[0] : mats[2]));
            if (mist == 1 && !e->under) { void *u = thing("mist", go_transform(go), (V3){ 0, 0, 0 }, il2_held(shape[e->kind == E_REFILL ? refill_shape : e->what].mesh), il2_held(camp_mist[1])); e->under = u ? il2_hold(u) : 0; }
            if (e->under) go_show(il2_held(e->under), mist == 1);
        }
    }
    if (lamp && camp_glow[3]) {                              // in the evening one after the other is lit
        int lit = sky_dark() < .2f + (i * 37 % 40) * .01f + (e->lit ? -.05f : 0) ? 0 : d < 120 ? 1 : d < 190 ? 2 : d < 260 ? 3 : 4;
        if (lit != e->lit) { e->lit = lit; paint_on(lamp, il2_held(lit ? camp_glow[lit - 1] : mats[3])); }
    }
}
static void camp_stream(V3 me)
{
    double began = now_s();
    if (!camp_all) shapes_ahead(camp, camp_n, me);
    for (int steps = 0; !camp_all;) {                        // the whole camp as soon as it stands, the nearest first
        Ent *best = 0;
        float near = 1e9f;
        for (int i = 0; i < camp_n; i++) { float d = flat(me, camp[i].at.x, camp[i].at.z); if (camp[i].state != 2 && d < near) { near = d; best = &camp[i]; } }
        if (!best) { camp_all = 1; say("the whole camp is there"); break; }
        if (best->state || !shape_open(&shape[best->kind == E_REFILL ? refill_shape : best->what])) { camp_make(best); if (best->state == 2) camp_see(best, (int)(best - camp), me); }
        if (enough(began, &steps)) break;
    }
    for (int k = 0; k < 48 && k < camp_n; k++) { camp_next_ent = (camp_next_ent + 1) % camp_n; camp_see(&camp[camp_next_ent], camp_next_ent, me); }
    ways_tick(me);
    see_far();
}
static void camp_again(void)
{
    if (camp_up) { camp_clear(); camp_next = now_s() + .3; }
    if (look_up) { look_clear(); look_next = 0; }
}

static void camp_tick(void)
{
    static char was[60];
    if (strcmp(was, map_name())) {
        if (camp_up) camp_clear();
        if (look_up) look_clear();
        snprintf(was, sizeof was, "%s", map_name());
        camp_tried = look_tried = 0; camp_next = look_next = now_s() + 1; camp_why = look_why = "";
    }
    if (camp_up && !il2_alive(il2_held(camp_hills.go))) { camp_clear(); camp_next = now_s() + 1; camp_tried = 0; }      // the same map once more
    if (look_up && !il2_alive(il2_held(floor_go[0]))) { look_clear(); look_next = now_s() + .8; look_tried = 0; }
    camp_ask();
    int want = camp_map() ? camp_wanted() : 0, look = camp_map() && (want || camp_looks());
    static int last_want;
    if (want != last_want) { last_want = want; camp_tried = look_tried = 0; }      // the host has changed it: try again
    if (camp_up && camp_up != want) { camp_clear(); if (!want) tell("Foxwood Camp is off"); camp_next = now_s() + .2; return; }
    if (look_up && !look) look_clear();
    V3 me;
    if (!my_place(&me)) return;
    if (look && !look_up && !up && look_tried <= 5 && now_s() >= look_next) {
        look_next = now_s() + 1.5;
        int r = look_build();
        if (r <= 0) { if (r < 0) look_tried++; look_clear(); if (look_tried > 5 && !want) tell("The better look: %s", look_why); }
        return;                                              // the camp comes after it
    }
    if (!camp_up) {
        if (!want || up || now_s() < camp_next || camp_tried > 5 || !(look_up || look_tried)) return;
        camp_next = now_s() + 1.5;
        int r = camp_build(want);
        if (r <= 0) { if (r < 0) camp_tried++; camp_clear(); if (camp_tried > 5) tell("Foxwood Camp: %s", camp_why); }
        return;
    }
    camp_stream(me);
    if ((am_host || !in_room) && now_s() >= camp_push) { camp_push = now_s() + .08; lead_titans(); }      // the houses are solid for titans, too
}
