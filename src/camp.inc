// Foxwood Camp: the better Training map. An own camp in the woods around the game's field: barracks, a mess hall, stables, a smithy, tall frames to swing
// through, a course of beams, walls, nets and ropes. The middle stays open: tools/camp.py keeps everything away from the places of the bosses, from where
// titans begin, and from the line of the female titan. Part of forest.c: it uses the same shapes, pictures and materials. The two are never there together.
DATA(camp_pak, "camp.pak");
typedef struct { float x, z; int vn, tn; const float *v; const int32_t *t; uint32_t go, mesh; int shown; } Way;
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
static uint32_t camp_ground, camp_far;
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
        shape[first + i] = (Shape){ (const char *)p, p + 40, 0, step, h[0], h[1], h[2], h[3], z[0], z[1], 0, 0 };
        p += 40 + (z[1] + 3) / 4 * 4;
    }
    camp_reach = (const float *)p; p += n * 4;
    for (int i = 0; i < 2; i++) if (!(p = camp_layout_at(p, &camp_layout[i], first))) return 0;
    camp_mesh_at(p, &camp_hills, 6);
    return 1;
}

static int camp_map(void) { return strstr(map_name(), "Training") != 0; }
/// 0 off, 1 the whole one, 2 the small one.
static int camp_size(int v) { return v == 1 || v == 2 ? v : 0; }
int camp_wanted(void) { return camp_size(in_room ? camp_says : (int)pr_get("set_camp")); }
int camp_shown(void) { return camp_up; }
const char *camp_status(void)
{
    int w = camp_wanted();
    return !w ? forest_mine() ? "Off" : "Off (the host decides)" : camp_up == w ? w == 2 ? "Small" : "Whole" : *camp_why ? camp_why : w == 2 ? "Small, go to Training" : "Whole, go to Training";
}
void camp_switch(void)                                      // off, small, whole
{
    if (!forest_mine()) { note("Only the host can switch Foxwood Camp. You can use the better look"); return; }
    static const int after[] = { 2, 0, 1 };
    int to = after[camp_wanted()];
    pr_put("set_camp", to);
    if (in_room) { room_put("dgCamp", net_int(to), 0, 0); camp_says = to; }
    camp_next = 0; camp_tried = 0;
    note("Foxwood Camp: %s%s", !to ? "off" : to == 2 ? "the small one" : "the whole one", to && !camp_map() ? ". Go to the Training map to see it" : "");
}
int camp_looks(void) { return pr_get("set_camp_look") == 1; }
const char *camp_look_status(void) { return !camp_looks() ? "Off" : camp_up ? "Not needed now" : look_up ? "ON" : camp_map() && *look_why ? look_why : "ON, on that map"; }
void camp_next_look(void)
{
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
            if (o) { w->go = il2_hold(o); w->shown = 1; }
        }
    }
    free(v); free(n); free(uv); free(c);
}
/// The better look: other pictures for the trees of the map and a new meadow over the old ground. It needs nobody else.
static void look_clear(void) { undo_look(); gone(&mats[1]); look_up = 0; }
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
    stronger(plain, .80f, .78f, .70f);                      // the game's own colour is a strong brown
    if (!floor_go[0]) { look_why = "The meadow could not be made"; return -1; }
    look_up = 1;
    look_why = "";
    return 1;
}
static void camp_lose(Ent *e) { gone(&e->go); e->state = 0; e->boxes = 0; }
static void camp_clear(void)
{
    for (int i = 0; i < camp_n; i++) camp_lose(&camp[i]);
    for (int i = camp_look.first; i < camp_look.first + camp_look.n; i++) { gone(&shape[i].mesh); gone(&shape[i].lamps); free(shape[i].box); shape[i].box = 0; }
    gone(&shape[refill_shape].mesh); gone(&shape[refill_shape].lamps);
    for (int i = 0; i < camp_ways; i++) { gone(&camp_way[i].go); gone(&camp_way[i].mesh); camp_way[i].shown = 0; }
    gone(&camp_hills.go); gone(&camp_hills.mesh);
    gone(&camp_ground); gone(&camp_far); gone(&camp_look.mat);
    gone(&mats[2]); gone(&mats[3]);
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
    void *h = material_like(plain), *l = material_like(plain), *g = material_like(leaf);
    if (h) { mats[2] = il2_hold(h); material_picture_only(h, il2_held(tex[2])); material_tint(h, .80f, .86f, .84f, 1); }      // the light here is yellow from the sun and a bit red from the side
    if (l) { mats[3] = il2_hold(l); material_picture_only(l, il2_held(tex[2])); material_tint(l, 1.5f, 1.5f, 1.4f, 1); }
    if (g) { camp_look.mat = il2_hold(g); material_picture_only(g, il2_held(tex[1])); }
    if (!h || !l || !g) { camp_why = "Its materials could not be made"; return -1; }
    void *r = find("Refills/Box-Refill");
    if (!r) r = find("Box-Refill");
    if (r) refill_go = il2_hold(r);
    for (int i = 0; i < camp_ways; i++) camp_flat(&camp_way[i], &camp_ground, 1, .05f);
    camp_flat(&camp_hills, &camp_far, 0, 0);
    forest_circle_was = circle; circle_n_was = circle_n; forest_solid_was = solid; solid_n_was = solid_n;
    circle = (float *)camp_circle; circle_n = camp_circles; solid = camp_trees; solid_n = camp_tree_n;
    camp_up = size;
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
static void camp_stream(V3 me)
{
    static const float f[] = { .55f, .75f, 1, 1, 1.15f, 1.3f };
    Ent *best = 0;
    float near = 1e9f;
    int lost = 0;
    for (int i = 0; i < camp_n; i++) {
        Ent *e = &camp[i];
        float d = flat(me, e->at.x, e->at.z), r = e->kind == E_REFILL ? 330 : camp_reach[e->what - camp_look.first];
        if (r < 300) r *= f[quality()];
        if (e->state) { if (d > r + 40 && lost < 2) { camp_lose(e); lost++; continue; } }
        if (e->state != 2 && d < r && d < near) { near = d; best = e; }
    }
    if (best) camp_make(best);
    for (int i = 0; i < camp_ways; i++) {                    // the mist does not dim them, so from far away they are not there
        Way *w = &camp_way[i];
        int want = flat(me, w->x, w->z) < 210;
        if (w->go && want != w->shown) { w->shown = want; go_show(il2_held(w->go), want); }
    }
    void *o = il2_held(camp_hills.go);
    if (il2_alive(o)) game_place(go_transform(o), (V3){ me.x, 0, me.z }, (Q4){ 0, 0, 0, 1 });      // always equally far away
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
