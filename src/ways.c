// The bosses walk with the game's own movement: it plans a way over the ground its titans walk on, and they follow it from corner to corner (ways_corner).
// On top of that the Beast Titan doesn't walk through walls: he looks along the way he wants to go, and takes the free way that is closest to it. The same as Ways.cs of the PC mod.
// What stops him: the edge of where the game's own titans can walk, and everything solid at the height of his knees and his chest. Titans, players and he himself don't.
#include "ways.h"
#include "ape.h"
#include "forest.h"
#include "game.h"
#include "il2.h"
#include "progress.h"
#include "titans.h"
#include "vec.h"

#define LOOK 14.f
#define BODY 2.2f
static void *m_edge, *m_plan, *m_corners, *m_state, *k_path;
#define SLOTS 10
int ways_who;                                                // each of those who walk this way has his own: 0 the Beast Titan, 4 the Attack Titan, 5 the Jaw Titan, 6 the Colossal Titan
static float held_[SLOTS];
static double next_[SLOTS];
static int side_[SLOTS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, loose_[SLOTS];
#define held held_[ways_who]
#define next next_[ways_who]
#define side side_[ways_who]
#define loose loose_[ways_who]

void ways_init(void) { m_edge = il2_method(il2_class("UnityEngine.AI", "NavMesh"), "Raycast", 4, "Vector3,Vector3");
    k_path = il2_class("UnityEngine.AI", "NavMeshPath");
    m_plan = il2_method(il2_class("UnityEngine.AI", "NavMesh"), "CalculatePath", 4, "Vector3,Vector3");
    m_state = il2_method(k_path, "get_status", 0, 0);
    m_corners = il2_method_or(k_path, "GetCornersNonAlloc", 1, "UnityEngine.AI.NavMeshPath::GetCornersNonAlloc", IC_FILL);
}

// ---- the game's own way there ----
#define CORNERS 48
static float near2(V3 a, V3 b) { return hypotf(a.x - b.x, a.z - b.z); }
static int plan(int slot, V3 from, V3 to, V3 *corner)
{
    static uint32_t paths[SLOTS], arr;
    if (!m_plan || !m_corners || !m_state) return 0;
    void *p = paths[slot] ? il2_held(paths[slot]) : 0, *list = arr ? il2_held(arr) : 0;
    if (!p) {
        void *ctor = il2_method(k_path, ".ctor", 0, 0);
        if (!ctor || !(p = il2_new(k_path))) return 0;
        il2_call(ctor, p, 0);
        paths[slot] = il2_hold(p);
    }
    if (!list) { list = il2_array(il2_class("UnityEngine", "Vector3"), CORNERS); if (!list) return 0; arr = il2_hold(list); }
    int all = -1;
    void *a[] = { &from, &to, &all, p }, *r = il2_call(m_plan, 0, a), *st = r && UNBOX(r, unsigned char) ? il2_call(m_state, p, 0) : 0;
    if (!st || UNBOX(st, int32_t) == 2) return 0;            // 0 the whole way, 1 a part of it, 2 none
    void *b[] = { list }, *cn = il2_call(m_corners, p, b);
    int n = cn ? UNBOX(cn, int32_t) : 0;
    V3 *c = (V3 *)il2_items(list);
    if (n > CORNERS) n = CORNERS;
    for (int i = 1; i < n - 1; i++) if (near2(c[i], from) > 4) { *corner = c[i]; return isfinite(c[i].x + c[i].z); }
    if (n < 2 || !UNBOX(st, int32_t)) return 0;              // only the last bit is left: straight to it
    *corner = c[n - 1];
    return isfinite(corner->x + corner->z) && near2(*corner, from) > 4;
}
int ways_ground(V3 p)
{
    static uint32_t path;
    int mine = walk_ground(p);
    if (mine >= 0) return mine;
    void *o = path ? il2_held(path) : 0, *ctor;
    if (!m_plan || !m_state) return 1;
    if (!o) { if (!(ctor = il2_method(k_path, ".ctor", 0, 0)) || !(o = il2_new(k_path))) return 1; il2_call(ctor, o, 0); path = il2_hold(o); }
    int all = -1;
    V3 to = { p.x + 1, p.y, p.z };
    void *a[] = { &p, &to, &all, o }, *r = il2_call(m_plan, 0, a);
    return r && UNBOX(r, unsigned char);
}
V3 ways_corner(int slot, V3 from, V3 to)
{
    static V3 corner[SLOTS], goal[SLOTS];
    static double again[SLOTS];
    static int planned[SLOTS];
    double t = now_s();
    if (t >= again[slot] || near2(to, goal[slot]) > 10 || (planned[slot] && near2(from, corner[slot]) < 3)) {
        again[slot] = t + .5;
        goal[slot] = to;
        planned[slot] = walk_on() ? walk_corner(from, to, &corner[slot]) : plan(slot, from, to, &corner[slot]);
    }
    return planned[slot] ? (V3){ corner[slot].x, to.y, corner[slot].z } : to;
}
void ways_clear(void) { next = 0; loose = 0; }

static V3 ahead(float yaw) { return (V3){ sinf(yaw * PI / 180), 0, cosf(yaw * PI / 180) }; }
/// The edge of the ground titans walk on. Nothing to say about it where there is none.
static int edge(V3 from, V3 to)
{
    if (!m_edge) return 0;
    float hit[16] = { 0 };                                   // a NavMeshHit: place, direction, how far, mask, is there one
    int all = -1;
    void *a[] = { &from, &to, hit, &all }, *r = il2_call(m_edge, 0, a);
    return r && UNBOX(r, unsigned char) && isfinite(hit[0]) && isfinite(hit[6]) && hit[6] < 1e5f && hypotf(hit[0] - from.x, hit[2] - from.z) > .02f;
}
static int is_free(V3 p, float yaw, float far, float wide)
{
    V3 way = ahead(yaw), across = vmul((V3){ way.z, 0, -way.x }, wide);
    if (edge(p, vadd(p, vmul(way, far)))) return 0;
    int n = wide > 0;
    for (int i = -n; i <= n; i++) for (int h = 0; h < 2; h++) {
        V3 a = vup(vadd(p, vmul(across, i)), h ? 9 : 3);
        if (titans_wall(a, vadd(a, vmul(way, far)))) return 0;
    }
    return 1;
}

float ways_steer(V3 p, V3 to, int *around)
{
    V3 line = { to.x - p.x, 0, to.z - p.z };
    float want = yaw_of(line), far = clampf(vlen(line), 5, LOOK);
    double t = now_s();
    if (t < next) { *around = fabsf(angle_to(held, want)) > 12; return held; }
    next = t + .3;
    loose = 0;
    for (int w = 0; w < 2; w++) for (int k = 0; k < 9; k++) for (int s = 0; s < (k ? 2 : 1); s++) {
        int which = s ? -side : side;
        float a = want + which * k * 20.f;
        if (!is_free(p, a, w ? 5 : far, w ? 1.2f : 3.2f)) continue;
        if (k) side = which;                                 // stay on this side of it
        held = a;
        *around = k > 0;
        return a;
    }
    loose = 1;                                               // he stands in something already: out of it, whatever the way
    held = want;
    *around = 0;
    return want;
}

V3 ways_step(V3 from, V3 to)
{
    V3 line = { to.x - from.x, 0, to.z - from.z };
    float far = vlen(line);
    if (far < 1e-4f || loose) return to;
    float yaw = yaw_of(line);
    if (is_free(from, yaw, far + BODY, 0)) return to;
    static const float along[] = { 35, -35, 65, -65 };
    for (int i = 0; i < 4; i++) if (is_free(from, yaw + along[i], far + BODY, 0)) {      // along the wall
        V3 p = vadd(from, vmul(ahead(yaw + along[i]), far * cosf(along[i] * PI / 180)));
        p.y = to.y;
        return p;
    }
    return (V3){ from.x, to.y, from.z };
}
float ways_steer_for(int who, V3 p, V3 to) { int was = ways_who, around; ways_who = who; float a = ways_steer(p, to, &around); ways_who = was; return a; }
V3 ways_step_for(int who, V3 from, V3 to) { int was = ways_who; ways_who = who; V3 p = ways_step(from, to); ways_who = was; return p; }
