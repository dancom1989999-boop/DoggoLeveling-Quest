// The Smiling Titan: no boss, but one of the game's own titans that looks and acts differently, and very rarely. The host's game makes a titan as always; about one of 150 may be her, by a rule everybody
// can work out from its number and the room. The host says which one really is (never two at once, ten minutes between them) in the room's "dgSmile", so everybody with the mod sees the same one, also who
// comes later. Without the mod she is a normal titan. Her skeleton, hits, nape and moves are the game's own: only her skin, her speed and her timing are ours.
// Made from "Aot Smiling Titan rig" by Prime Slayer3D (Sketchfab, CC BY 4.0), changed. The same as Smile.cs of the PC mod: same numbers.
#include "smile.h"
#include "ahead.h"
#include "game.h"
#include "games.h"
#include "menu.h"
#include "models.h"
#include "mountain.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "quality.h"
#include "sfx.h"
#include "titans.h"
#include "vec.h"
#include <string.h>

#ifndef SRC
#define SRC "src"
#endif
#define DATA(name, file) __asm__(".section .rodata\n.balign 4\n.global " #name "\n.hidden " #name "\n" #name ":\n.incbin \"" SRC "/" file "\"\n.global " #name "_end\n.hidden " #name "_end\n" #name "_end:\n.balign 4\n.previous\n"); extern const unsigned char name[], name##_end[]
DATA(smile_pak, "smile.pak");
DATA(smiletex_bin, "smiletex.bin");

#define KEY "dgSmile"
#define OFF_KEY "dgNoSmile"
#define HUM "smilehum"
enum { ONE_OF = 150, BONES = 63, CORNERS = 3894, PARTS = 3, DRAWN = 3, SEEN = 128, ALL = 60 };      // CORNERS: of the game's own body, so that nothing else is ever dressed
#define BETWEEN 600
#define CALM 3.2f                                            // metres a second
#define QUICK 14.f
#define NATURAL 5.5f                                         // how fast the game's steps are at "Multiplier" 1
#define NEAR_ 12.f
#define STILL_FOR .9f
#define QUICK_FOR 1.7
#define REST_FOR 5.
#define HUM_FAR 60.f
#define HUM_FOR 3.f
#define NO_SPEED .013f                                       // mine, not the game's: 0 or 1 is how the game itself stops one

typedef struct { V3 v; signed char n[4], t[4]; unsigned short uv[2]; unsigned char b[4], w[4]; } Vert;
typedef struct { void *type, *agent, *skin, *anim, *quarry, *ground, *walk, *run, *turn, *attack, *walks, *over, *busy[5]; } Kind;
static Kind kinds[2];                                        // in a server, alone
static void *m_get_speed, *m_speed, *m_angular, *m_get_angular, *m_on, *m_scale, *m_float, *m_anim_speed, *m_clip, *m_bones, *m_mesh, *m_count, *m_name;
static void *k_mesh, *k_v3, *k_v2, *k_v4, *k_bw, *k_m4, *k_int, *k_mat, *m_new, *m_sv, *m_sn, *m_su, *m_stg, *m_sbw, *m_sbp, *m_sub, *m_tri, *m_bounds, *m_smesh, *m_smats;
static uint32_t mesh_, look_mat[PARTS], look_tex[PARTS];
static int broken, verts_n;
static const float *binds;
static const Vert *verts;
static struct { const uint16_t *t; int n; } tris[PARTS];

static int unpack(void)
{
    const unsigned char *p = smile_pak;
    if (memcmp(p, "SML1", 4) || ((const int *)p)[1] != BONES) return 0;
    verts_n = ((const int *)p)[2];
    p += 12;
    binds = (const float *)p; p += BONES * 48;
    verts = (const Vert *)p; p += verts_n * sizeof(Vert);
    for (int k = 0; k < PARTS; k++) { tris[k].n = *(const int *)p; tris[k].t = (const uint16_t *)(p + 4); p += 4 + (tris[k].n + tris[k].n % 2) * 2; }
    return p == smile_pak_end;
}

void smile_init(void)
{
    static const char *const busy[5] = { "pickingUp", "kneeling", "eyesHit", "leftGrab", "rightGrab" };
    for (int i = 0; i < 2; i++) {
        void *k = il2_class("", i ? "TitanAI" : "TitanAI_Multi");
        Kind *q = &kinds[i];
        *q = (Kind){ .type = k, .agent = il2_field(k, "agent"), .skin = il2_field(k, "titanMesh"), .anim = il2_field(k, "anim"), .quarry = i ? 0 : il2_field(k, "playerPosTarget"), .ground = i ? 0 : il2_field(k, "groundPosTarget"),
            .walk = il2_field(k, "walkSpeed"), .run = il2_field(k, "runSpeed"), .turn = il2_field(k, "turnSpeed"), .attack = il2_field(k, "attacking"), .walks = il2_field(k, "walkAnimationClip"), .over = il2_field(k, "animatorOverrideController") };
        for (int j = 0; j < 5; j++) q->busy[j] = il2_field(k, busy[j]);
    }
    void *ag = il2_class("UnityEngine.AI", "NavMeshAgent"), *an = il2_class("UnityEngine", "Animator"), *smr = il2_class("UnityEngine", "SkinnedMeshRenderer"), *re = il2_class("UnityEngine", "Renderer"), *me = k_mesh = il2_class("UnityEngine", "Mesh");
    m_get_speed = il2_method(ag, "get_speed", 0, 0); m_speed = il2_method(ag, "set_speed", 1, 0); m_angular = il2_method(ag, "set_angularSpeed", 1, 0); m_get_angular = il2_method(ag, "get_angularSpeed", 0, 0);
    m_on = il2_method(il2_class("UnityEngine", "Behaviour"), "get_enabled", 0, 0); m_scale = il2_method(il2_class("UnityEngine", "Transform"), "get_lossyScale", 0, 0);
    m_float = il2_method(an, "SetFloat", 2, "String,Single"); m_anim_speed = il2_method(an, "set_speed", 1, 0);
    m_clip = il2_method(il2_class("UnityEngine", "AnimatorOverrideController"), "set_Item", 2, "String,AnimationClip");
    m_name = il2_method(il2_class("UnityEngine", "Object"), "get_name", 0, 0);
    k_v3 = il2_class("UnityEngine", "Vector3"); k_v2 = il2_class("UnityEngine", "Vector2"); k_v4 = il2_class("UnityEngine", "Vector4"); k_bw = il2_class("UnityEngine", "BoneWeight"); k_m4 = il2_class("UnityEngine", "Matrix4x4");
    k_int = il2_class("System", "Int32"); k_mat = il2_class("UnityEngine", "Material");
    m_new = il2_method(me, ".ctor", 0, 0); m_sv = il2_method(me, "set_vertices", 1, 0); m_sn = il2_method(me, "set_normals", 1, 0); m_su = il2_method(me, "set_uv", 1, 0); m_stg = il2_method(me, "set_tangents", 1, 0);
    m_sbw = il2_method(me, "set_boneWeights", 1, 0); m_sbp = il2_method(me, "set_bindposes", 1, 0); m_sub = il2_method(me, "set_subMeshCount", 1, 0); m_tri = il2_method(me, "SetTriangles", 2, "Int32[],Int32"); m_bounds = il2_method(me, "set_bounds", 1, 0);
    m_count = il2_method(me, "get_vertexCount", 0, 0); m_mesh = il2_method(smr, "get_sharedMesh", 0, 0); m_smesh = il2_method(smr, "set_sharedMesh", 1, 0); m_bones = il2_method(smr, "get_bones", 0, 0); m_smats = il2_method(re, "set_sharedMaterials", 1, 0);
    ahead_file(smile_pak, smile_pak_end - smile_pak);
    ahead_file(smiletex_bin, smiletex_bin_end - smiletex_bin);
    broken = !(unpack() && k_mesh && k_v3 && k_v2 && k_v4 && k_bw && k_m4 && k_int && k_mat && m_new && m_sv && m_sn && m_su && m_stg && m_sbw && m_sbp && m_sub && m_tri && m_bounds && m_count && m_mesh && m_smesh && m_bones && m_smats);
    if (broken) say("the Smiling Titan: something is missing in this version of the game, she looks like the others");
}

static int yes(void *r) { return r && UNBOX(r, unsigned char); }
static void put_float(void *m, void *o, float v) { void *a[] = { &v }; if (m && il2_alive(o)) il2_call(m, o, a); }
static float ask_float(void *m, void *o, float or_) { void *r = m && il2_alive(o) ? il2_call(m, o, 0) : 0; return r ? UNBOX(r, float) : or_; }
static float get_float(void *o, void *f, float or_) { float v = or_; if (o && f) il2_get(o, f, &v); return v; }
static void *part(void *o, void *f) { void *r = f ? il2_ref(o, f) : 0; return il2_alive(r) ? r : 0; }
static int theirs(void) { return in_room && !am_host; }

// ---- which one it is ----

static struct { void *o; uint32_t hold; const Kind *k; double born, next_try, next_call, next_hum, next_see, phase_at; float set, steps; int phase, dressed, slow, turned, stopped, voice; } her;
static int chosen, ruled, told, missing_on;                  // chosen: her number, 0 = there is none. ruled: I decide here. told: this round
static double next_, next_look, missing;                     // next_: the host makes no other one before that
static struct { void *o; int id; } looked[SEEN];             // titans I have already decided about
static int looked_at, drawn[DRAWN], drawn_n;

int smile_on(void) { return theirs() ? !room_flag(OFF_KEY) : !pr_get("off_smile"); }
void smile_next_on(void)
{
    if (theirs()) { note("The host of the server decides that"); return; }
    pr_put("off_smile", !pr_get("off_smile"));
    next_look = 0;
}

static const Kind *kind_of(void *o) { void *c = il2_class_of(o); return c && c == kinds[0].type ? &kinds[0] : c && c == kinds[1].type ? &kinds[1] : 0; }
static int number_of(void *o) { const Kind *k = kind_of(o); return !k ? 0 : k == &kinds[0] ? photon_id(o) : (int)(((uintptr_t)o >> 4) % 1000000) + 1; }
static uint32_t room_number(void)
{
    void *s = in_room ? room_name() : 0;
    uint32_t h = 2166136261u;
    if (!s) return h;
    int n = UNBOX(s, int32_t);
    const uint16_t *c = (const uint16_t *)((char *)s + 2 * sizeof(void *) + 4);
    for (int i = 0; i < n && i < 1000; i++) h = (h ^ c[i]) * 16777619u;
    return h;
}
/// The rule: about one of 150 may be her. The same for everybody in the room.
static int rule(int id)
{
    if (!id) return 0;
    uint32_t n = (uint32_t)id ^ room_number();
    for (int i = 0; i < 2; i++) { n ^= n >> 16; n *= 0x45D9F3Bu; }
    n ^= n >> 16;
    return n % ONE_OF == 7;
}
int smile_could(void *o) { return o && kind_of(o) && smile_on() && !mountain_is(o) && rule(number_of(o)); }
int smile_is(void *o) { return o && her.o == o; }

static void leave(void)
{
    if (!her.o) return;
    if (her.voice >= 0) sfx_stop(her.voice, HUM);
    void *o = il2_held(her.hold);
    if (il2_alive(o)) put_float(m_anim_speed, part(o, her.k->anim), 1);      // she falls as fast as the others
    il2_drop(her.hold);
    memset(&her, 0, sizeof her);
    her.voice = -1;
}
static void publish(int id) { chosen = id; if (in_room && am_host) room_put(KEY, net_int(id), 0, 0); }
static int fresh(void *o, int id)
{
    for (int i = 0; i < SEEN; i++) if (looked[i].o == o && looked[i].id == id) return 0;
    looked[looked_at].o = o; looked[looked_at].id = id;
    looked_at = (looked_at + 1) % SEEN;
    return 1;
}

static void look(double now)
{
    int rules = !theirs(), told_ = 0;
    void *p = in_room ? room_prop(KEY) : 0, *all[ALL], *found = 0;
    if (il2_is(p, "Int32")) told_ = UNBOX(p, int32_t);
    if (!rules) { chosen = told_ && rule(told_) ? told_ : 0; ruled = 0; }
    else if (!ruled) {                                       // from now on it is me: the one that is there stays
        ruled = 1;
        if (in_room) { chosen = told_; if (told_) next_ = fmax(next_, now + BETWEEN); }
    }
    if (in_room && am_host && room_flag(OFF_KEY) == smile_on()) room_put(OFF_KEY, net_bool(!smile_on()), 0, 0);
    int n = game_titans(all, ALL);
    for (int i = 0; i < n; i++) {
        if (!kind_of(all[i])) continue;
        int id = number_of(all[i]), new_ = fresh(all[i], id);
        if (rules && new_ && !chosen && now >= next_ && smile_could(all[i])) { publish(id); next_ = now + BETWEEN; }
        if (chosen && id == chosen && !mountain_is(all[i])) found = all[i];
    }
    if (!found) {
        leave();
        if (!chosen || !missing_on) { missing = now; missing_on = chosen != 0; }
        else if (rules && now > missing + 2) publish(0);     // dead or gone. Her number may come again, so it is taken back
        return;
    }
    missing_on = 0;
    if (her.o == found) return;
    leave();
    her.o = found; her.hold = il2_hold(found); her.k = kind_of(found); her.born = now; her.next_hum = now + 8; her.steps = -1; her.voice = -1;
    drawn_n = 0;
    say("the Smiling Titan is here: titan %d", chosen);
}

// ---- her body: our skin on the game's bones ----

static void give(void *mesh, void *method, void *array) { void *a[] = { array }; if (array) il2_call(method, mesh, a); }
static void *skin_mesh(void)
{
    void *m = il2_held(mesh_), *arr;
    if (il2_alive(m)) return m;
    if (!(m = il2_new(k_mesh))) return 0;
    uint32_t h = il2_hold(m);
    int n = verts_n, parts = PARTS;
    il2_call(m_new, m, 0);
    if ((arr = il2_array(k_v3, n))) { V3 *v = (V3 *)il2_items(arr); for (int i = 0; i < n; i++) v[i] = verts[i].v; give(m, m_sv, arr); }
    if ((arr = il2_array(k_v3, n))) { V3 *v = (V3 *)il2_items(arr); for (int i = 0; i < n; i++) v[i] = vunit((V3){ verts[i].n[0], verts[i].n[1], verts[i].n[2] }); give(m, m_sn, arr); }
    if ((arr = il2_array(k_v2, n))) { float *v = (float *)il2_items(arr); for (int i = 0; i < n; i++) { v[i * 2] = verts[i].uv[0] / 65535.f; v[i * 2 + 1] = verts[i].uv[1] / 65535.f; } give(m, m_su, arr); }
    if ((arr = il2_array(k_v4, n))) { float *v = (float *)il2_items(arr); for (int i = 0; i < n; i++) { V3 t = vunit((V3){ verts[i].t[0], verts[i].t[1], verts[i].t[2] }); memcpy(v + i * 4, &t, 12); v[i * 4 + 3] = verts[i].t[3] < 0 ? -1 : 1; } give(m, m_stg, arr); }
    if ((arr = il2_array(k_bw, n))) {
        struct { float w[4]; int b[4]; } *v = (void *)il2_items(arr);
        for (int i = 0; i < n; i++) for (int k = 0; k < 4; k++) { v[i].w[k] = verts[i].w[k] / 255.f; v[i].b[k] = verts[i].b[k]; }
        bw_sort(il2_items(arr), n); give(m, m_sbw, arr);
    }
    if ((arr = il2_array(k_m4, BONES))) {
        float *f = (float *)il2_items(arr);                  // column after column
        for (int i = 0; i < BONES; i++, f += 16) for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) f[c * 4 + r] = r == 3 ? c == 3 : binds[i * 12 + r * 4 + c];
        give(m, m_sbp, arr);
    }
    void *a[] = { &parts };
    il2_call(m_sub, m, a);
    for (int k = 0; k < PARTS; k++) if ((arr = il2_array(k_int, tris[k].n))) { int *t = (int *)il2_items(arr); for (int i = 0; i < tris[k].n; i++) t[i] = tris[k].t[i]; void *b[] = { arr, &k }; il2_call(m_tri, m, b); }
    float box[6] = { 0, 3.9f, .2f, 3.6f, 4.1f, 1.2f };
    void *b[] = { box };
    il2_call(m_bounds, m, b);
    m = il2_held(h);
    if (!il2_alive(m)) { il2_drop(h); return 0; }
    il2_drop(mesh_);
    mesh_ = h;                                               // it stays: the next one wears it too
    return m;
}
/// One picture at a time, so the game never stops for them. 0 = not all of them yet.
static int painted(void)
{
    for (int i = 0; i < PARTS; i++) {
        if (il2_alive(il2_held(look_mat[i]))) continue;
        const unsigned char *p = smiletex_bin;
        for (int k = 0; k < i; k++) p += 16 + ((const int *)p)[3];
        const int *h = (const int *)p;
        void *t = il2_held(look_tex[i]), *m, *base;
        if (!il2_alive(t)) {
            if (!(t = texture_small(p + 16, h[3], h[0], h[1], h[2]))) return 0;
            texture_slant(t, 4);
            il2_drop(look_tex[i]);
            look_tex[i] = il2_hold(t);
        }
        int lit = (m = shader_material("Standard")) != 0;
        if (!m && (!(base = paint_of(M_BSPARK)) || !(m = material_like(base)))) return 0;
        uint32_t keep = il2_hold(m);
        material_picture(m, il2_held(look_tex[i]), 0, 1);
        if (lit) {
            static void *m_shine;
            float shine = .3f;
            if (!m_shine) m_shine = il2_method(k_mat, "SetFloat", 2, "String,Single");
            void *a[] = { il2_str("_Glossiness"), &shine };
            if (m_shine) il2_call(m_shine, m, a);
        }
        il2_drop(look_mat[i]);
        look_mat[i] = keep;
        return i == PARTS - 1;
    }
    return 1;
}
static void dress(void)
{
    void *r = part(her.o, her.k->skin), *old = r ? il2_call(m_mesh, r, 0) : 0;
    if (broken) { her.dressed = 1; return; }
    if (!il2_alive(old)) return;
    void *n = il2_call(m_count, old, 0);
    if (!n || UNBOX(n, int32_t) != CORNERS || il2_count(il2_call(m_bones, r, 0)) != BONES) { her.dressed = 1; say("titans are built differently in this version: the Smiling Titan looks like the others"); return; }
    if (!painted()) return;
    void *m = skin_mesh(), *l = m ? il2_array(k_mat, PARTS) : 0;
    if (!l) return;
    for (int k = 0; k < PARTS; k++) il2_items(l)[k] = il2_held(look_mat[k]);
    void *a[] = { l }, *b[] = { il2_held(mesh_) };
    il2_call(m_smesh, r, b); il2_call(m_smats, r, a);
    her.dressed = 1;
    // abnormals run wildly: she walks also when the game made her one
    void *over = part(her.o, her.k->over), *walks = her.k->walks ? il2_ref(her.o, her.k->walks) : 0;
    int w = il2_count(walks);
    if (over && w > 0 && m_clip) { void *c[] = { il2_str("Run_Normal"), il2_items(walks)[chosen % w] }; if (il2_alive(c[1])) il2_call(m_clip, over, c); }
}

// ---- how she acts ----

enum { WALKS, STILL, GRABS, RESTS };
static void *quarry(void) { return part(her.o, her.k->quarry); }
static int busy(void) { for (int i = 0; i < 5; i++) if (her.k->busy[i] && il2_bool(her.o, her.k->busy[i])) return 1; return 0; }      // it reaches down, holds somebody, kneels or can't see: that is the game's
static void phase_(int to, double now) { her.phase = to; her.phase_at = now; }

/// "Multiplier" is how fast her steps are, and only them. The whole animator is quicker while she grabs, so her hands are too.
static void pace(float steps)
{
    static float all_was;
    void *an = part(her.o, her.k->anim);
    if (!an) return;
    float all = her.phase == GRABS && m_anim_speed ? 1.7f : 1;
    if (all != all_was || her.steps < 0) put_float(m_anim_speed, an, all_was = all);
    steps = clampf(steps / all, .02f, 1.5f);
    if (steps == her.steps) return;
    her.steps = steps;
    void *a[] = { il2_str("Multiplier"), &steps };
    if (m_float) il2_call(m_float, an, a);
}
static void move(float want, int busy_)
{
    void *a = part(her.o, her.k->agent);
    if (!a || !yes(il2_call(m_on, a, 0))) return;
    if (!her.slow) {                                         // whatever the game tells her from now on, she walks
        float v = CALM;
        her.slow = 1;
        if (her.k->walk) il2_set(her.o, her.k->walk, &v);
        if (her.k->run) il2_set(her.o, her.k->run, &v);
    }
    int quick = her.phase == GRABS && !busy_;
    float going = ask_float(m_get_speed, a, CALM), turns = m_get_angular ? ask_float(m_get_angular, a, 50) : going > .05f ? 50 : 0;      // this game has no get_angularSpeed: standing still = the game holds her
    if (her.turned && !quick) { her.turned = 0; if (turns > 1) put_float(m_angular, a, get_float(her.o, her.k->turn, 50)); }      // 0 = the game holds her
    if (busy_ || (going <= 1.5f && fabsf(going - her.set) > .001f)) { her.set = -1; return; }      // the game stands her still
    if (her.phase == STILL) want = NO_SPEED;                 // the game can't stop one on the Quest, but it can make it go at no speed at all
    if (quick && !her.turned && turns > 1) { her.turned = 1; put_float(m_angular, a, 240); }
    if (going != want) put_float(m_speed, a, want);
    her.set = want;
}
/// Everybody works it out by himself from where the player is that she is after; the host moves her.
static void act(double now, int have, V3 head)
{
    if (now - her.born < 9) return;                          // she is still arriving
    V3 at = game_pos(game_transform(her.o));
    void *q = quarry();
    int after = q || (!her.k->quarry && have && her.k->attack && il2_bool(her.o, her.k->attack)), busy_ = busy();
    V3 goal = q ? game_pos(q) : head;
    float far = after ? hypotf(goal.x - at.x, goal.z - at.z) : 1e9f;
    double since = now - her.phase_at;
    if (her.phase == WALKS && after && !busy_ && far < NEAR_ && fabsf(goal.y - at.y) < 25) phase_(STILL, now);
    else if (her.phase == STILL && since > STILL_FOR) phase_(GRABS, now);
    else if (her.phase == GRABS && since > QUICK_FOR) phase_(RESTS, now);
    else if (her.phase == RESTS && since > REST_FOR) phase_(WALKS, now);
    float want = her.phase == STILL ? 0 : her.phase == GRABS ? QUICK : CALM;
    pace(want / NATURAL);
    if (!theirs()) move(want, busy_);
}
/// For the host: up to three normal titans that are after nobody go where she goes.
static void call(void)
{
    void *q = quarry(), *g = part(her.o, her.k->ground), *all[ALL];
    if (!q || !g || drawn_n >= DRAWN || !m_name) return;
    V3 at = game_pos(game_transform(her.o));
    int n = game_titans(all, ALL);
    for (int i = 0; i < n && drawn_n < DRAWN; i++) {
        void *t = all[i];
        if (t == her.o || kind_of(t) != &kinds[0] || mountain_is(t) || titan_super(t) || part(t, kinds[0].quarry)) continue;
        int id = photon_id(t), had = 0;
        for (int k = 0; k < drawn_n; k++) had |= drawn[k] == id;
        void *skin = part(t, kinds[0].skin);
        V3 p = game_pos(game_transform(t));
        if (had || hypotf(p.x - at.x, p.z - at.z) > 45 || !skin) continue;
        static void *m_seen;
        if (!m_seen) m_seen = il2_method(il2_class("UnityEngine", "Renderer"), "get_enabled", 0, 0);
        if (!m_seen || !yes(il2_call(m_seen, skin, 0))) continue;      // not before it has come
        void *a[] = { il2_call(m_name, g, 0), il2_call(m_name, q, 0) };
        if (!a[0] || !a[1]) return;
        drawn[drawn_n++] = id;
        photon_rpc(t, "TargetDetected_RPC", 0, a, 2);        // the game's own message: it has seen him
    }
}

// ---- what you hear and what you are told ----

static V3 face(void) { void *tr = game_transform(her.o), *s = il2_call(m_scale, tr, 0); return vup(game_pos(tr), 7.1f * (s ? UNBOX(s, V3).y : 2)); }
static int in_sight(V3 head)
{
    static void *m_seen;
    V3 eye, to = vsub(face(), head);
    Q4 turn;
    float far = vlen(to);
    void *skin = part(her.o, her.k->skin);
    if (!m_seen) m_seen = il2_method(il2_class("UnityEngine", "Renderer"), "get_enabled", 0, 0);
    if (far > 90 || !skin || !m_seen || !yes(il2_call(m_seen, skin, 0)) || !my_eyes(&eye, &turn) || vdot(qrot(turn, (V3){ 0, 0, 1 }), vunit(to)) < .8f) return 0;
    return !titans_wall(head, vadd(head, vmul(vunit(to), fmaxf(far - 4, .1f))));
}

void smile_tick(void)
{
    double now = now_s();
    if (!game_player()) { leave(); chosen = ruled = told = missing_on = drawn_n = 0; memset(looked, 0, sizeof looked); next_look = 0; return; }      // between two levels
    if (now > next_look) { next_look = now + .5; look(now); }
    if (!her.o) return;
    if (!il2_alive(her.o)) { leave(); return; }
    if (!her.dressed && now - her.born > .8 && now > her.next_try) { her.next_try = now + .25; dress(); }
    V3 head;
    int have = my_head(&head, 0);
    act(now, have, head);
    if (in_room && am_host && now > her.next_call) { her.next_call = now + 2; call(); }
    if (!have || titans_hidden()) { if (her.voice >= 0) sfx_stop(her.voice, HUM); her.voice = -1; return; }
    V3 f = face();
    float far = vdist(head, f);
    if (her.voice >= 0) sfx_follow(her.voice, HUM, f);
    if (far < HUM_FAR && now > her.next_hum) {
        float pitch = rnd(.96f, 1.03f);
        her.next_hum = now + HUM_FOR / pitch + rnd(.3f, 1.6f);
        her.voice = sfx(HUM, f, .15f + .5f * (1 - far / HUM_FAR), 12, pitch);
    }
    if (told || now < her.next_see) return;
    her.next_see = now + .3;
    if (!in_sight(head)) return;
    told = 1;
    tell_sure("The Smiling Titan is here");
}
