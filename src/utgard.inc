// The better Utgard map, in two kinds. "The old keep": the game's own castle with our pictures, furniture and surroundings. "Greywatch": a bigger fortress of our own
// in its place. Part of forest.c, after camp.inc: the same pack format, the same shapes. Forest, camp and this one are never there together.
// You start on a tower, 65 metres up. So the game's castle only goes when the new floor under that place is solid, and it comes back before ours goes.
static const unsigned char *utgard_pak;
static const unsigned char *utgardtex_bin;
static const unsigned char *utgard_shade;                        // the light on its houses: tools/campshade.cpp wrote it, with the direction of the moon
#define UT_FLOOR 65.08f                                      // the top of the tower where everybody starts
#define UT_PICTURES 11                                       // the houses, the ground, then these nine: every one belongs to one material of the game's castle
static const char *const ut_part[UT_PICTURES - 2] = { "Tower1", "Tower2", "CastleRuinsBottom", "CastleRuinsTop", "Barn", "Bridge", "Stairs", "Staricase", "Door" };
static const V3 ut_start = { 38.2f, UT_FLOOR, 176.8f };
static Layout ut_layout[2];                                  // around the old keep, Greywatch
static const Layout *ut_l;
static const float *ut_reach;
static Way ut_hills;
static struct { uint32_t mat, old; } ut_skin[UT_PICTURES - 2];
static uint32_t ut_tex[UT_PICTURES], ut_ground, ut_castle;
static int ut_first, ut_n, ut_first_was, ut_n_was, ut_see_next, ut_read_, ut_says = -1, ut_tried, ut_look_tried, ut_look, ut_skins, ut_hidden, ut_full, ut_home, ut_told, ut_coarse, ut_fresh, ut_circle_n_was, ut_solid_n_was;
static float *ut_circle_was;
static const float *ut_solid_was, *ut_reach_was;
static double ut_next, ut_look_next, ut_push, ut_home_until, ut_check;
static const char *ut_why = "", *ut_look_why = "";

// ---- who wants what ----
static int utgard_map(void) { return strstr(map_name(), "UtgardKeep") != 0; }
static int ut_kind(int v) { return v == 1 || v == 2 ? v : 0; }
int utgard_wanted(void) { return !maps_in() ? 0 : ut_kind(in_room ? ut_says : (int)pr_get("set_utgard")); }
int utgard_shown(void) { return utgard_up; }
int utgard_looks(void) { return maps_in() && pr_get("set_utgard_look") == 1; }
const char *utgard_status(void)
{
    int w = utgard_wanted();
    return !maps_in() ? "Needs Doggo Maps" : !w ? forest_mine() ? "Off" : "Off (the host decides)" : utgard_up == w ? ut_full ? w == 2 ? "Greywatch" : "The old keep" : "Being built.." : *ut_why ? ut_why : utgard_map() ? "Being built.." : w == 2 ? "Greywatch, go to that map" : "The old keep, go to that map";
}
const char *utgard_look_status(void) { return !utgard_looks() ? "Off" : utgard_wanted() ? "Not needed now" : ut_look ? "ON" : utgard_map() && *ut_look_why ? ut_look_why : "ON, on that map"; }
void utgard_switch(void)                                     // off, the old keep, Greywatch
{
    if (maps_need()) return;
    if (!forest_mine()) { note("Only the host can switch this map. You can use the better look"); return; }
    int to = (utgard_wanted() + 1) % 3;
    pr_put("set_utgard", to);
    if (in_room) { room_put("dgUtgard", net_int(to), 0, 0); ut_says = to; }
    ut_next = 0; ut_tried = 0;
    note("%s%s", !to ? "The better Utgard: off" : to == 1 ? "The old keep: ON" : "Greywatch: ON", to && !utgard_map() ? ". Go to the Utgard map to see it" : "");
}
void utgard_next_look(void)
{
    if (maps_need()) return;
    int on = !utgard_looks();
    pr_put("set_utgard_look", on);
    ut_look_next = 0; ut_look_tried = 0;
    note(on ? "Utgard: only the better look, for you alone" : "The better look on its own: off");
}
static void ut_ask(void)
{
    static double next;
    if (now_s() < next) return;
    next = now_s() + .5;
    void *v = in_room ? room_prop("dgUtgard") : 0;
    ut_says = il2_is(v, "Int32") ? ut_kind(UNBOX(v, int32_t)) : -1;
    int mine = ut_kind((int)pr_get("set_utgard"));
    if (ut_says < 0 && am_host && in_room && mine) { room_put("dgUtgard", net_int(mine), 0, 0); ut_says = mine; }      // a new server, and the host has it on
}

// ---- what is in the files ----
static int utgard_clear(void) { return utgard_up != 0; }
static int ut_read(void)
{
    const unsigned char *p = utgard_pak + 4;
    int32_t n, h[4], z[2];
    if (ut_read_) return ut_read_ > 0;
    ut_read_ = -1;
    memcpy(&n, p, 4); p += 4;
    while (ut_first < MODELS && shape[ut_first].name) ut_first++;      // after the ones of the forest and the camp
    if (ut_first + n > MODELS) return 0;
    ut_n = n;
    for (int i = 0; i < n; i++) {
        float step;
        memcpy(h, p + 12, 16); memcpy(&step, p + 28, 4); memcpy(z, p + 32, 8);
        shape[ut_first + i] = (Shape){ (const char *)p, p + 40, 0, step, h[0], h[1], h[2], h[3] & 0xffff, z[0], z[1], 0, 0, 0, 0, 0, (h[3] >> 16) * 3 };
        p += 40 + (z[1] + 3) / 4 * 4;
    }
    ut_reach = (const float *)p; p += n * 4;
    for (int i = 0; i < 2; i++) if (!(p = camp_layout_at(p, &ut_layout[i], ut_first))) return 0;
    camp_mesh_at(p, &ut_hills, 6);
    ut_read_ = 1;
    return 1;
}
/// The light on the corners of its houses: a cold moon from one side, some light from the sky, and warm lamps. The numbers are those of the PC version.
static int ut_light(const Shape *s, const V3 *v, const V3 *n, float *rgb)
{
    int which = (int)(s - shape) - ut_first, h[3], many;
    if (ut_read_ < 1 || which < 0 || which >= ut_n) return 0;
    const unsigned char *p = utgard_shade + 8;
    unsigned char *raw = 0, at[3] = { 0, 0, 0 };
    memcpy(&many, utgard_shade + 4, 4);
    if (many == ut_n) {
        for (int i = 0; i < which; i++) { memcpy(h, p, 12); p += 12 + (h[2] + 3) / 4 * 4; }
        memcpy(h, p, 12);
        if (h[0] == s->vn && h[1] == s->vn * 3 && (raw = malloc(h[1])) && !unpack(p + 12, h[2], raw, h[1])) { free(raw); raw = 0; }
    }
    for (int i = 0; i < s->vn; i++, rgb += 3) {
        float open, lit, warm = 0;
        if (raw) { for (int q = 0; q < 3; q++) at[q] = (unsigned char)(at[q] + raw[q * s->vn + i]); open = at[0] / 252.f; lit = at[1] / 252.f; warm = at[2] / 252.f; }
        else { open = .55f + .32f * n[i].y - .1f * clamp01(1 - v[i].y / 2); lit = .26f * hypotf(n[i].x, n[i].z) + .41f * fmaxf(0, n[i].y); }      // the file is of another utgard.pak: simple light
        float l = .133f + .475f * open + .225f * lit;        // as dark as the old castle at night: by day the sky makes everything brighter
        rgb[0] = fminf(1, .5f * (l * .94f + warm)); rgb[1] = fminf(1, .5f * (l * .98f + warm * .64f)); rgb[2] = fminf(1, .5f * (l * 1.08f + warm * .30f));
    }
    free(raw);
    return 1;
}
static void ut_ahead(int i)
{
    const unsigned char *p = utgardtex_bin;
    int32_t h[5];
    memcpy(h, p, 20);
    for (int k = 0; k < i; k++) { p += 20 + (h[4] + 3) / 4 * 4; memcpy(h, p, 20); }
    ahead_ask(p + 20, h[4], h[3]);
}
/// One picture. They are only in memory while you are on this map.
static int ut_picture(int i)
{
    if (il2_alive(il2_held(ut_tex[i]))) return 1;
    const unsigned char *p = utgardtex_bin;
    int32_t h[5];
    memcpy(h, p, 20);
    for (int k = 0; k < i; k++) { p += 20 + (h[4] + 3) / 4 * 4; memcpy(h, p, 20); }
    int w = h[0], bytes = h[3];
    unsigned char *d = unpacked(p + 20, h[4], h[3]);
    void *t = 0;
    if (d) {
        for (int k = coarse(); k > 0; k--) { bytes -= h[2] == 47 ? w * w : w * w / 2; w /= 2; }
        t = texture_small(d + h[3] - bytes, bytes, w, w, h[2]);
    }
    free(d);
    forget(&ut_tex[i]); ut_tex[i] = t ? il2_hold(t) : 0;
    slant(t);
    return t != 0;
}

// ---- the better look: it needs nobody else ----
/// Moor grass and stones over the old ground, which is flat here everywhere, with a sheet over it that makes it brighter in some places, like the meadow of the camp.
static void ut_moor(void)
{
    enum { SIDE = 96, VN = SIDE * SIDE * 4, TN = SIDE * SIDE * 6 };
    const float big = 24;
    void *g = picture_material(il2_held(ut_tex[1]), 2000);
    if (!g) return;
    ut_ground = il2_hold(g);
    V3 *v = malloc(VN * sizeof *v), *n = malloc(VN * sizeof *n);
    float *uv = malloc(VN * 2 * sizeof *uv), *c = malloc(VN * 3 * sizeof *c);
    int *t = malloc(TN * sizeof *t), a = 0, b = 0;
    if (v && n && uv && c && t) {
        for (int i = 0; i < SIDE * SIDE; i++) {
            int o = a, f[6] = { o, o + 1, o + 2, o, o + 2, o + 3 };
            for (int k = 0; k < 4; k++, a++) {               // every square has its own corners: the headset is not exact enough for big numbers in pictures
                int up_ = k == 1 || k == 2, x = i % SIDE + (k > 1), z = i / SIDE + up_;
                float l = .30f * clamp01((.6f * bumps(x * .36f, z * .36f) + .4f * bumps(x * .9f + 9, z * .9f + 4)) * 1.6f - .4f), warm = bumps(x * .58f + 7, z * .58f), heath = clamp01(bumps(x * .25f + 3, z * .25f + 50) * 2.4f - 1.1f);      // heath: long patches of heather
                v[a] = (V3){ (x - SIDE / 2) * big + 72, 0, (z - SIDE / 2) * big + 120 }; n[a] = (V3){ 0, 1, 0 };
                uv[a * 2] = (k > 1) + .4f * bumps(x * .47f + 3, z * .47f) + .4f * bumps(x * .19f + 5, z * .19f + 77); uv[a * 2 + 1] = up_ + .4f * bumps(x * .47f, z * .47f + 21) + .4f * bumps(x * .19f + 40, z * .19f + 12);
                c[a * 3] = l * (.86f + .28f * warm) * (1 + .12f * heath); c[a * 3 + 1] = l * (1 - .1f * heath); c[a * 3 + 2] = l * (1 - .16f * warm) * (1 + .06f * heath);
            }
            memcpy(t + b, f, sizeof f); b += 6;
        }
        void *m = mesh_raw(v, n, uv, VN, t, TN), *o = m ? thing("DoggoLeveling_Floor", 0, (V3){ 0, 0, 0 }, m, g) : 0;
        if (m) floor_mesh[0] = il2_hold(m);
        if (o) floor_go[0] = il2_hold(o);
        void *k = o ? corner_material(il2_held(ut_tex[1]), .5f, .5f, .5f, 1) : 0, *w = k ? white_picture() : 0, *m2 = w ? mesh_raw(v, n, uv, VN, t, TN) : 0;
        if (m2) {                                            // what is there x (1 + corner). In the mist it does nothing
            material_picture_only(k, w); mat_number(k, "_SrcBlend", 2); material_queue(k, 2450);
            floor_mesh[1] = il2_hold(m2); mats[4] = il2_hold(k);
            corner_light(m2, c, VN);
            void *o2 = thing("DoggoLeveling_Floor", 0, (V3){ 0, .03f, 0 }, m2, k);
            if (o2) floor_go[1] = il2_hold(o2);
        }
    }
    free(v); free(n); free(uv); free(c); free(t);
    no_terrain();                                            // what you stand on stays, only its look goes
}
/// The plain grass of the game goes on for kilometres around its ground, just below it.
static void ut_outer(int on) { static uint32_t h; if (!on) { void *o = find("OuterGrass"); forget(&h); h = o ? il2_hold(o) : 0; } shown(il2_held(h), on); }
static void ut_look_clear(void) { ut_outer(1); look_clear(); gone(&ut_ground); ut_look = ut_fresh = 0; }
static int ut_look_build(void)
{
    void *pm = game_player(), *scene = pm ? il2_ref(pm, f_scene) : 0;
    if (!il2_alive(scene)) return 0;
    pictures(0, 2);
    if (!ut_picture(1) || !il2_alive(il2_held(tex[0])) || !il2_alive(il2_held(tex[1]))) { ut_look_why = "Its pictures could not be made on this device"; return -1; }
    void *plain = mat_on(find("TallTreeTrunk")), *leaf = mat_on(find("TallTreeLeaves"));
    if (!plain || !leaf) { ut_look_why = "Waiting for the trees of this map"; return 0; }
    void *castle = find("UtgardTower_Baked");
    ut_outer(0);
    if (castle) { forget(&ut_castle); ut_castle = il2_hold(castle); }
    swap("TallTreeTrunk", tex_on(plain), 0);
    swap("TallTreeLeaves", tex_on(leaf), 1);
    ut_moor();
    trunks_brighter(plain, 1.5f, 1.5f, 1.7f);                // as on Training: our picture is much darker
    if (!floor_go[0]) { ut_look_why = "The ground could not be made"; return -1; }
    ut_look = 1; ut_look_why = "";
    ut_coarse = coarse();
    return 1;
}
/// Our pictures on the game's castle, one after the other. Greywatch does not need them.
static void ut_skin_one(void)
{
    char s[60];
    int i = ut_skins++;
    snprintf(s, sizeof s, "UtgardTower_Baked/%s", ut_part[i]);
    void *m = mat_on(find(s)), *old = tex_on(m);
    if (!m || !old || !ut_picture(i + 2)) return;            // then this part stays as it was
    ut_skin[i].mat = il2_hold(m); ut_skin[i].old = il2_hold(old);
    material_picture_only(m, il2_held(ut_tex[i + 2]));
}
static void ut_skins_off(void)
{
    for (int i = 0; i < UT_PICTURES - 2; i++) {
        void *m = il2_held(ut_skin[i].mat), *t = il2_held(ut_skin[i].old);
        if (il2_alive(m) && il2_alive(t)) material_picture_only(m, t);
        forget(&ut_skin[i].mat); forget(&ut_skin[i].old);
        gone(&ut_tex[i + 2]);
    }
    ut_skins = 0;
}

// ---- nobody falls ----
/// The highest solid thing of ours below this place, from the boxes themselves: all of them, or only this one's. in: is the place itself inside one? 0 = nothing there.
static int ut_solid(const Ent *only, V3 p, float down, float *y, int *in)
{
    int found = 0;
    if (in) *in = 0;
    for (int i = 0; ut_l && i < ut_l->n; i++) {
        const Ent *e = &ut_l->list[i];
        const Shape *s = &shape[e->what];
        if (e->kind != E_HOUSE || !e->go || !s->box || (only && e != only)) continue;
        V3 me = qrot(qturn(0, -e->yaw, 0), vsub(p, e->at));   // as the building sees it: down stays down
        for (int k = 0; k < e->boxes; k++) {
            const float *b = s->box + k * 10;
            V3 o = { me.x - b[0], me.y - b[1], me.z - b[2] };
            if (o.x * o.x + o.z * o.z > b[3] * b[3] + b[4] * b[4] + b[5] * b[5]) continue;
            Q4 q = { -b[6], -b[7], -b[8], b[9] };
            V3 d = qrot(q, (V3){ 0, -1, 0 });
            float t0 = -1e9f, t1 = 1e9f;
            o = qrot(q, o);
            for (int c = 0; c < 3; c++) {
                float at = (&o.x)[c], way = (&d.x)[c], half = b[3 + c];
                if (fabsf(way) < 1e-5f) { if (fabsf(at) > half) t1 = -2e9f; continue; }
                float u = (-half - at) / way, w = (half - at) / way;
                t0 = fmaxf(t0, fminf(u, w)); t1 = fminf(t1, fmaxf(u, w));
            }
            if (t1 < t0 || t1 < 0) continue;
            if (t0 < 0) { if (in) *in = 1; continue; }
            if (t0 <= down && (!found || p.y - t0 > *y)) { *y = p.y - t0; found = 1; }
        }
    }
    return found;
}
/// To the top of the tower: the new one, or the game's own. Everybody a step apart.
static void ut_bring(void) { ut_home = 1; ut_home_until = now_s() + 20; }
static void ut_bring_tick(void)
{
    if (!ut_home) return;
    float y = UT_FLOOR, a = my_actor * 2.4f, r = in_room && my_actor > 0 ? 1.3f : 0;
    V3 to = { ut_start.x + cosf(a) * r, UT_FLOOR, ut_start.z + sinf(a) * r };
    if (ut_hidden && !ut_solid(0, vup(to, 1.6f), 6, &y, 0)) { to = ut_start; if (!ut_solid(0, vup(to, 1.6f), 6, &y, 0)) y = UT_FLOOR; }
    to.y = y;
    if (teleport(to, 1) || now_s() > ut_home_until) ut_home = 0;      // held by a titan: as soon as it lets go
}
static float ut_below(V3 me) { float y; return ground(vup(me, .4f), 130, me.y - 1, &y) ? y : -1000; }
/// The game's castle goes or comes back. Whoever stood on what is gone now, or stands inside of what came, is brought to the start.
static void ut_castle_show(int on, V3 me)
{
    void *o = il2_held(ut_castle);
    V3 a, b;
    if (!il2_alive(o)) return;
    float was = ut_below(me);
    go_show(o, on);
    ut_hidden = !on;
    int inside_ = 0;
    float y;
    if (!on) ut_solid(0, me, 1, &y, &inside_);
    if (on ? me.x > 15 && me.x < 125 && me.z > 20 && me.z < 225 && me.y < UT_FLOOR - 1 : inside_ || ut_below(me) < was - 1) ut_bring();
    else if (hooks_at(&a, &b)) teleport(me, 0);              // they may hold on to what is gone: let go
    ut_check = now_s() + .3;
}
/// A plain platform, only for when the pack has no floor at the start.
static void ut_platform(void)
{
    static const float f[6][3] = { { 0, 1, 0 }, { 0, -1, 0 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    V3 v[24], n[24], half = { 9, .5f, 9 };
    float uv[48];
    int t[36];
    for (int i = 0; i < 6; i++) {
        V3 d = { f[i][0], f[i][1], f[i][2] }, u = fabsf(d.y) > .5f ? (V3){ 1, 0, 0 } : (V3){ 0, 1, 0 }, w = vcross(d, u);
        for (int k = 0; k < 4; k++) {
            float p = k == 1 || k == 2 ? 1 : -1, q = k > 1 ? 1 : -1;
            V3 c = vadd(d, vadd(vmul(u, p), vmul(w, q)));
            v[i * 4 + k] = (V3){ c.x * half.x, c.y * half.y, c.z * half.z }; n[i * 4 + k] = d;
            uv[(i * 4 + k) * 2] = .125f + p * .11f; uv[(i * 4 + k) * 2 + 1] = .625f + q * .11f;
        }
        int o = i * 4, g[6] = { o, o + 1, o + 2, o, o + 2, o + 3 };
        memcpy(t + i * 6, g, sizeof g);
    }
    void *m = mesh_raw(v, n, uv, 24, t, 36), *o = m ? thing("DoggoLeveling_House", 0, (V3){ ut_start.x, UT_FLOOR - .5f, ut_start.z }, m, il2_held(mats[2])) : 0, *c = o ? thing("wall", go_transform(o), (V3){ 0, 0, 0 }, 0, 0) : 0;
    if (!c) return;
    game_scale(go_transform(c), vmul(half, 2)); game_add(c, t_box);
    refill_looks[refill_look_n++] = il2_hold(o); refill_looks[refill_look_n++] = il2_hold(m);      // taken away with the rest
}

// ---- the way around the walls of Greywatch ----
/// Its wall is a ring with one gate: turning to the shorter side at every stone would never lead around it. So whoever has a wall in its way is told the next place on the
/// real way, from a coarse map of squares that knows how far each one is from the goal, and the step it has just made straight ahead is turned that way.
/// touch: only when it stands against something, for titans, who mostly find their own way.
static V3 ut_through(V3 *who, V3 goal, float wide, float step, int touch)
{
    enum { W = 58, H = 72, N = W * H, X0 = -34, Z0 = -14, KEEP = 4, WALL = 40 };
    static struct { int goal; unsigned short far[N]; } map[KEEP];
    static unsigned char cost[3][N];                         // for three widths: 1 free, 4 close to a wall, WALL in one
    static const float *of;
    static int at;
    static const float wides[3] = { 2.2f, 5, 7 };
    V3 p = *who;
    int w = wide < 3 ? 0 : wide < 5.5f ? 1 : 2, k = 0;
    if (p.y > 25) return goal;
    if (of != circle) {
        of = circle;
        for (int i = 0; i < KEEP; i++) map[i].goal = -1;
        memset(cost, 1, sizeof cost);
        for (int j = 0; j < 3; j++) for (int i = 0; i < circle_n; i++) {
            const float *c = circle + i * 4;
            float r = c[2] + wides[j] + 2;
            for (int z = (int)((c[1] - r - Z0) / 4); z <= (int)((c[1] + r - Z0) / 4) + 1; z++) for (int x = (int)((c[0] - r - X0) / 4); x <= (int)((c[0] + r - X0) / 4) + 1; x++) {
                if (x < 0 || z < 0 || x >= W || z >= H) continue;
                float d = hypotf(X0 + x * 4 + 2 - c[0], Z0 + z * 4 + 2 - c[1]) - r;
                unsigned char v = d < -2 ? WALL : d < 0 ? 4 : 1, *o = &cost[j][z * W + x];
                if (v > *o) *o = v;
            }
        }
    }
    const unsigned char *much = cost[w];
    int x = (int)floorf((p.x - X0) / 4), z = (int)floorf((p.z - Z0) / 4), stop = 0;
    if (x < 0 || z < 0 || x >= W || z >= H) return goal;
    if (touch) { for (int i = 0; i < circle_n && !stop; i++) stop = p.y <= circle[i * 4 + 3] && hypotf(p.x - circle[i * 4], p.z - circle[i * 4 + 1]) < circle[i * 4 + 2] + wide + .5f; }
    else {                                                   // is there a wall between it and the goal?
        float far_ = flat(p, goal.x, goal.z);
        for (float s = 0; s < far_ && !stop; s += 2) { int a = (int)floorf((lerpf(p.x, goal.x, s / far_) - X0) / 4), b = (int)floorf((lerpf(p.z, goal.z, s / far_) - Z0) / 4); stop = a >= 0 && b >= 0 && a < W && b < H && much[b * W + a] > 1; }
    }
    if (!stop) return goal;
    int g = (int)clampf((goal.z - Z0) / 4, 0, H - 1) * W + (int)clampf((goal.x - X0) / 4, 0, W - 1);
    while (k < KEEP && map[k].goal != w * N + g) k++;
    if (k == KEEP) {
        static short next[N];                                // a ring: a square may come more than once, but it is in there only once at a time
        static unsigned char in[N];
        int a = 0, n = 1;
        k = at = (at + 1) % KEEP;
        map[k].goal = w * N + g;
        unsigned short *f = map[k].far;
        for (int i = 0; i < N; i++) f[i] = 65535;
        memset(in, 0, sizeof in);
        f[g] = 0; next[0] = (short)g; in[g] = 1;
        while (n) {
            int c = next[a], cx = c % W, cz = c / W;
            a = (a + 1) % N; n--; in[c] = 0;
            for (int dz = -1; dz < 2; dz++) for (int dx = -1; dx < 2; dx++) {
                int o = c + dz * W + dx;
                if ((!dx && !dz) || cx + dx < 0 || cz + dz < 0 || cx + dx >= W || cz + dz >= H) continue;
                int v = f[c] + much[o] * (dx && dz ? 7 : 5);
                if (v >= f[o] || v > 65000) continue;
                f[o] = (unsigned short)v;
                if (!in[o]) { in[o] = 1; next[(a + n++) % N] = (short)o; }
            }
        }
    }
    const unsigned short *f = map[k].far;
    int c = z * W + x;
    for (int i = 0; i < 2; i++) {                            // two squares further on
        int best = c;
        for (int dz = -1; dz < 2; dz++) for (int dx = -1; dx < 2; dx++) { int nx = c % W + dx, o = c + dz * W + dx; if (nx >= 0 && nx < W && o >= 0 && o < N && f[o] < f[best]) best = o; }
        c = best;
    }
    if (c == g) return goal;
    V3 to = { X0 + c % W * 4 + 2, p.y, Z0 + c / W * 4 + 2 }, d = vsub(goal, p), e = vsub(to, p);
    d.y = 0;
    if (vlen(d) > .1f && vlen(e) > .1f) *who = vadd(p, vmul(vsub(vunit(e), vunit(d)), step));
    return to;
}

// ---- the whole map ----
/// The game's castle first, then everything of ours goes.
static void ut_clear(int same_level)
{
    V3 me = { 0, 0, 0 };
    int here = same_level && my_place(&me);
    if (ut_hidden) { if (here) ut_castle_show(1, me); else if (same_level) go_show(il2_held(ut_castle), 1); }
    float was = here ? ut_below(me) : 0;
    ut_hidden = ut_full = 0;
    for (int i = 0; ut_l && i < ut_l->n; i++) { Ent *e = &ut_l->list[i]; if (e->go) go_show(il2_held(e->go), 0); ent_gone(e); }      // off first: what is taken away stays solid until the end of the frame
    for (int i = ut_first; i < ut_first + ut_n; i++) { gone(&shape[i].mesh); gone(&shape[i].lamps); gone(&shape[i].small); free(shape[i].box); free(shape[i].open); shape[i].box = 0; shape[i].open = 0; }
    for (int i = 0; ut_l && i < ut_l->ways; i++) { gone(&ut_l->way[i].go); gone(&ut_l->way[i].mesh); ut_l->way[i].shown = 0; }
    if (ut_l) {
        for (int i = 0; i < refill_look_n; i++) gone(&refill_looks[i]);
        refill_look_n = 0;
        gone(&shape[refill_shape].mesh); gone(&shape[refill_shape].lamps);
        gone(&mats[2]); gone(&mats[3]); forget(&refill_go);
        gone(&camp_mist[0]); gone(&camp_mist[1]); gone(&camp_plain); gone(&camp_ground); gone(&camp_far); gone(&camp_look.mat);
        for (int i = 0; i < 4; i++) gone(&camp_glow[i]);
        camp_look.first = ut_first_was; camp_look.n = ut_n_was; camp_reach = ut_reach_was; camp_ways = 0;
    }
    gone(&ut_hills.go); gone(&ut_hills.mesh);
    near_again();
    gone(&ut_tex[0]);
    if (utgard_up) { circle = ut_circle_was; circle_n = ut_circle_n_was; solid = ut_solid_was; solid_n = ut_solid_n_was; sky_place(0); }
    utgard_up = 0; ut_l = 0;
    if (here && ut_below(me) < was - 1) ut_bring();          // I stood on a roof of ours
}
/// The houses of the camp have what we need, and the two maps are never there together: near, one shape; in the mist a black one that knows the mist, and the lit one
/// added to it; deep in the mist only the picture. And the lamps at night.
static void ut_paints(void *picture)
{
    static const unsigned char black[16] = { 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255 };
    void *add = shaded() ? corner_material(picture, 1, 1, 1, 1) : 0, *low = add ? shader_material("Unlit/Texture") : 0, *t, *deep = low ? picture_material(picture, 2000) : 0;
    if (add) camp_mist[0] = il2_hold(add);
    if (low) camp_mist[1] = il2_hold(low);
    if (low && (t = texture_raw(black, 2, 2, 1))) { material_picture_only(low, t); material_queue(low, 2000); }
    if (deep) camp_plain = il2_hold(deep);
    for (int i = 0; i < 4; i++) {
        void *m = shader_material("Sprites/Default");
        if (!m) break;
        camp_glow[i] = il2_hold(m); material_picture_only(m, picture); material_queue(m, 3700);
        material_tint(m, 1.45f, 1.25f, .95f, (const float[]){ 1, .7f, .4f, .18f }[i]);
    }
}
static int ut_build(int kind)
{
    if (!ut_read()) { ut_why = "It could not be read"; return -1; }
    pictures(4, 5);
    if (!ut_picture(0) || !il2_alive(il2_held(tex[4]))) { ut_why = "Its pictures could not be made on this device"; return -1; }
    void *plain = mat_on(find("TallTreeTrunk")), *leaf = mat_on(find("TallTreeLeaves"));
    if (!plain || !leaf) { ut_why = "Waiting for the trees of this map"; return 0; }
    if (kind == 2 && !il2_alive(il2_held(ut_castle))) { ut_why = "The castle of this map was not found"; return -1; }
    ut_l = &ut_layout[kind - 1];
    ut_first_was = camp_look.first; ut_n_was = camp_look.n; ut_reach_was = camp_reach;      // what the camp needs again later
    camp_look.first = ut_first; camp_look.n = 0; camp_reach = ut_reach; camp_way = ut_l->way; camp_ways = ut_l->ways;
    void *h = shaded_material(il2_held(ut_tex[0]), 1, 1, 1), *l = picture_material(il2_held(ut_tex[0]), 2000), *g = material_like(leaf);
    if (h) mats[2] = il2_hold(h);
    if (l) mats[3] = il2_hold(l);
    if (g) { camp_look.mat = il2_hold(g); material_picture_only(g, il2_held(tex[1])); }
    if (!h || !l || !g) { ut_why = "Its materials could not be made"; return -1; }
    void *r = find("Refills/Box-Refill");
    if (!r) r = find("Box-Refill");
    if (r) refill_go = il2_hold(r);
    ut_paints(il2_held(ut_tex[0]));
    for (int i = 0; i < camp_ways; i++) camp_flat(&camp_way[i], &camp_ground, 1, .05f);
    material_tint(il2_held(camp_ground), .42f, .43f, .48f, 1);      // as dark as everything here
    camp_flat(&ut_hills, &camp_far, 0, 0);
    { void *o = il2_held(ut_hills.go); if (il2_alive(o)) game_place(go_transform(o), (V3){ 68, 0, 124 }, (Q4){ 0, 0, 0, 1 }); }      // around the middle of the map, and there they stay: see_far lets the eyes reach them
    ut_circle_was = circle; ut_circle_n_was = circle_n; ut_solid_was = solid; ut_solid_n_was = solid_n;
    circle = (float *)ut_l->circle; circle_n = ut_l->circles; solid = ut_l->trees; solid_n = ut_l->tree_n;
    utgard_up = kind; ut_full = 0;
    sky_place(3);
    sky_far(il2_held(ut_hills.go), il2_held(ut_hills.mesh), il2_held(camp_far));
    ut_why = "";
    say("the better Utgard: kind %d, %d things, %d circles", kind, ut_l->n, ut_l->circles);
    return 1;
}
static float ut_far_off(const Ent *e, V3 me) { return flat(me, e->at.x, e->at.z); }
/// Everything, the nearest first, a few milliseconds of every picture. It stays there as long as the map stands.
static void ut_make_some(V3 me)
{
    double began = now_s();
    int steps = 0;
    int old = utgard_up == 2 && !ut_hidden;                  // the game's castle still stands: first of all the floor at the start
    V3 from = old ? ut_start : me;
    shapes_ahead(ut_l->list, ut_l->n, from);
    do {
        Ent *best = 0;
        float near = 1e9f, y;
        for (int i = 0; i < ut_l->n; i++) {
            Ent *e = &ut_l->list[i];
            float d = e->state == 1 ? -1 : ut_far_off(e, from);      // what was begun first
            if (e->state != 2 && d < near && (!old || (e->kind == E_HOUSE && d < 80))) { near = d; best = e; }
        }
        if (!best) {
            if (!old) { ut_full = 1; if (ut_told != utgard_up) tell(utgard_up == 2 ? "Welcome to Greywatch" : "Welcome to the old keep"); ut_told = utgard_up; return; }
            ut_platform();                                   // no floor there in the pack
            ut_castle_show(0, me);
            return;
        }
        if (!best->state && shape_open(&shape[best->kind == E_REFILL ? refill_shape : best->what])) continue;      // unpacking is a step of its own
        camp_make(best);
        if (best->state != 2) continue;
        camp_see(best, (int)(best - ut_l->list), me);
        if (old && ut_solid(best, vup(ut_start, 1.2f), 2.4f, &y, 0)) { ut_castle_show(0, me); return; }
        int in = 0;
        if (!old && best->kind == E_HOUSE && ut_far_off(best, me) < 90) { ut_solid(best, me, 1, &y, &in); if (in) ut_bring(); }      // it was built around me
    } while (!enough(began, &steps));
}
static void utgard_again(void)                               // other graphics
{
    for (int i = 0; i < UT_PICTURES; i++) slant(il2_held(ut_tex[i]));
    if (utgard_up) sky_again();
    ut_fresh = ut_look;                                      // also in the same size: the ones shared with the forest may be new
}
/// The pictures in another size. Everything stays where it is, nobody loses the floor.
static void ut_pictures_again(void)
{
    static const int all[] = { 0, 1, 4 };
    int same = ut_coarse == coarse();
    ut_coarse = coarse(); ut_fresh = 0;
    for (int i = 0; i < 3; i++) if (i < 2 || ut_l) pictures(all[i], all[i] + 1);
    for (int i = 0; i < swap_n; i++) material_picture_only(il2_held(swaps[i].mat), il2_held(tex[swaps[i].to]));
    if (ut_l) { material_picture_only(il2_held(camp_look.mat), il2_held(tex[1])); material_picture_only(il2_held(camp_ground), il2_held(tex[4])); }
    for (int i = 0; i < UT_PICTURES && !same; i++) {
        uint32_t old = ut_tex[i];
        if (!old) continue;
        ut_tex[i] = 0;
        if (!ut_picture(i)) { ut_tex[i] = old; continue; }
        void *t = il2_held(ut_tex[i]);
        if (i == 0) { uint32_t on[] = { mats[2], mats[3], camp_mist[0], camp_plain, camp_glow[0], camp_glow[1], camp_glow[2], camp_glow[3] }; for (int k = 0; k < 8; k++) material_picture_only(il2_held(on[k]), t); }
        else material_picture_only(il2_held(i == 1 ? ut_ground : ut_skin[i - 2].mat), t);
        gone(&old);
    }
}
static void ut_all_clear(int same_level)
{
    if (utgard_up || ut_l) ut_clear(same_level);
    ut_skins_off();
    if (ut_look) { ut_look_clear(); gone(&tex[0]); gone(&tex[1]); gone(&tex[4]); }      // the forest and the camp make them again when they need them
    gone(&ut_tex[1]);
    forget(&ut_castle);
}

static void utgard_tick(void)
{
    static char was[60];
    if (strcmp(was, map_name())) {
        ut_all_clear(0);
        snprintf(was, sizeof was, "%s", map_name());
        ut_tried = ut_look_tried = ut_home = ut_told = 0; ut_next = ut_look_next = now_s() + 1; ut_why = ut_look_why = "";
    }
    if (ut_look && (!il2_alive(il2_held(floor_go[0])) || (ut_castle && !il2_alive(il2_held(ut_castle))))) { ut_all_clear(0); ut_next = ut_look_next = now_s() + .8; ut_tried = ut_look_tried = ut_home = 0; }      // the same map once more
    ut_ask();
    int want = utgard_map() ? utgard_wanted() : 0, look = utgard_map() && (want || utgard_looks());
    static int last_want;
    if (want != last_want) { last_want = want; ut_tried = ut_look_tried = 0; }
    ut_bring_tick();
    V3 me;
    if (utgard_up && utgard_up != want) { ut_clear(1); if (!want) tell("The better Utgard is off"); ut_next = now_s() + .2; return; }
    if (ut_look && !look) { ut_all_clear(1); return; }
    if (!look || up || camp_up || look_up || !my_place(&me)) return;
    if (!ut_look) {
        if (ut_look_tried > 5 || now_s() < ut_look_next) return;
        ut_look_next = now_s() + 1.5;
        int r = ut_look_build();
        if (r <= 0) { if (r < 0) { ut_look_tried++; ut_look_clear(); } if (ut_look_tried > 5) tell("The better look: %s", ut_look_why); }
        return;                                              // one big thing in a frame
    }
    if (ut_fresh) { ut_pictures_again(); return; }
    if (want == 2 && ut_skins && ut_hidden) ut_skins_off();      // nobody sees them now
    if (want != 2 && ut_skins < UT_PICTURES - 2) { ut_skin_one(); if (ut_skins < UT_PICTURES - 2 || !want) return; }
    if (!utgard_up) {
        if (!want || now_s() < ut_next || ut_tried > 5) return;
        ut_next = now_s() + 1.5;
        int r = ut_build(want);
        if (r <= 0) { if (r < 0) ut_tried++; ut_clear(1); if (ut_tried > 5) tell("The better Utgard: %s", ut_why); }
        return;
    }
    if (!ut_full) ut_make_some(me);
    if (ut_check && now_s() > ut_check) { ut_check = 0; if (ut_hidden && me.y < UT_FLOOR - 4 && ut_below(me) < -900) ut_bring(); }
    for (int k = 0; k < 48 && k < ut_l->n; k++) { ut_see_next = (ut_see_next + 1) % ut_l->n; camp_see(&ut_l->list[ut_see_next], ut_see_next, me); }
    ways_tick(me);
    see_far();
    if ((am_host || !in_room) && now_s() >= ut_push) { ut_push = now_s() + .08; lead_titans(); }      // the walls are solid for titans, too
}
