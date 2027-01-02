#include "frost.h"
#include "help.h"
#include "flares.h"
#include "arena.h"
#include "hooks.h"
#include "world.h"
#include "il2.h"
#include "progress.h"
#include "menu.h"
#include "game.h"
#include <math.h>

static void *k_ldash, *k_rdash;
static void *k_pc, *k_hooks, *k_wait, *f_scale, *f_jumping, *f_jump_down, *m_move, *f_controller, *f_range, *f_speed;
static void *s_lgas, *s_rgas, *s_lempty, *s_rempty, *s_lblade, *s_rblade, *s_lbroken, *s_rbroken, *s_grabbed, *s_killed, *s_lhook, *s_rhook;
static float step_dt;
static double next_blade;
static int left_dry, right_dry;

void help_init(void)
{
    void *v = il2_class("", "StaticVariables");
    k_pc = il2_class("", "OVRPlayerController");
    k_hooks = il2_class("", "GrapplingHook");
    k_wait = il2_class("UnityEngine", "WaitForSeconds");
    k_ldash = il2_inner(k_pc, "<LeftAirJump>");
    k_rdash = il2_inner(k_pc, "<RightAirJump>");
    f_scale = il2_field(k_pc, "MoveScaleMultiplier");
    f_jumping = il2_field(k_pc, "jumping");
    f_jump_down = il2_field(k_pc, "jumpLerpDown");
    f_controller = il2_field(k_pc, "Controller");
    m_move = il2_method(il2_class("UnityEngine", "CharacterController"), "Move", 1, 0);
    f_range = il2_field(k_hooks, "maxHookDistance");
    f_speed = il2_field(k_hooks, "playerTravelSpeed");
    s_lgas = il2_field(v, "leftGas");            s_rgas = il2_field(v, "rightGas");
    s_lempty = il2_field(v, "outOfLeftGas");     s_rempty = il2_field(v, "outOfRightGas");
    s_lblade = il2_field(v, "leftBladeHealth");  s_rblade = il2_field(v, "rightBladeHealth");
    s_lbroken = il2_field(v, "leftBladeEmpty");  s_rbroken = il2_field(v, "rightBladeEmpty");
    s_lhook = il2_field(v, "leftHooked");        s_rhook = il2_field(v, "rightHooked");
    s_grabbed = il2_field(v, "grabbed");         s_killed = il2_field(v, "killed");
}

// ---- gas and blades ----

// The game marks an empty tank and only a refill station takes that off, so gas added here would be useless.
// The mark goes once there is enough for a short boost, not sooner, or the boost would only stutter.
static void one_tank(void *gas, void *empty, int *dry, float amount)
{
    if (!gas || !empty) return;
    float g = il2_sfloat(gas);
    if (g <= 0) *dry = 1;
    if (g < 200) il2_ssetf(gas, g = fminf(200, fmaxf(0, g) + amount));
    if (!*dry || g < 8) return;
    *dry = 0;
    unsigned char no = 0;
    il2_sset(empty, &no);
}
void add_gas(float amount) { one_tank(s_lgas, s_lempty, &left_dry, amount); one_tank(s_rgas, s_rempty, &right_dry, amount); }

static void one_blade(void *health, void *broken)
{
    int h = il2_sint(health);
    if (!health || il2_sbool(broken) || h <= 0 || h >= 6) return;
    h++;
    il2_sset(health, &h);
}
void repair_blades(void) { one_blade(s_lblade, s_lbroken); one_blade(s_rblade, s_rbroken); }

void help_tick(float dt)
{
    step_dt = dt;
    int gas = pr_perk("gas"), blade = pr_perk("blade");
    if (gas) add_gas(gas * .6f * dt);
    if (blade && now_s() > next_blade) { next_blade = now_s() + 40. / blade; repair_blades(); }
}

// ---- hooks ----

static void (*old_move)(void *, void *);
/// In the games where you fight, nobody jumps: or the walls of the zombies cost nothing.
static void no_jump(void *self)
{
    int k = arena_kind();
    unsigned char no = 0;
    if (f_jumping && (A_FIGHTS(k) || k == A_PAINT || k == A_FLAGS || k == A_COLOS || k == A_FORT || k == A_VILLAGE) && inside() && il2_bool(self, f_jumping)) il2_set(self, f_jumping, &no);
}
static void on_move(void *self, void *m)
{
    float run = pr_run() * frost_slow() * ctf_run(), was = 1;
    no_jump(self);
    if (run == 1 || !f_scale) { old_move(self, m); }
    else {                                       // only while the game works out your movement
        il2_get(self, f_scale, &was);
        float now = was * run;
        il2_set(self, f_scale, &now);
        old_move(self, m);
        il2_set(self, f_scale, &was);
    }
    no_jump(self);
    int jump = pr_perk("jump");
    if (!jump || !il2_bool(self, f_jumping) || il2_sbool(s_grabbed) || il2_sbool(s_killed)) return;
    void *body = il2_ref(self, f_controller);
    float down = 0;
    il2_get(self, f_jump_down, &down);
    V3 up = { 0, down * 8 * .15f * jump * step_dt, 0 };
    void *a[] = { &up };
    if (il2_alive(body) && up.y > 0 && up.y < 2) il2_call(m_move, body, a);
}

static void (*old_cables)(void *, void *);
static void on_cables(void *self, void *m)
{
    static void *known;
    static int normal, range;
    if (menu_pulled()) return;                   // that pull was for the menu: no hook flies until it is let go
    int far = pr_perk("range"), reel = pr_perk("reel");
    if (f_range) {
        if (known != self) { known = self; normal = range = il2_int(self, f_range); }
        int want = (int)(normal * (1 + .1f * far) + .5f);
        if (want != range) { range = want; il2_set(self, f_range, &want); }
    }
    float before = 0, after = 0;
    if (reel) il2_get(self, f_speed, &before);
    old_cables(self, m);
    if (!reel || !f_speed) return;
    il2_get(self, f_speed, &after);
    int l = il2_sbool(s_lhook), r = il2_sbool(s_rhook);
    if (!l && !r) return;
    // While the hooks pull, the game moves the speed a bit closer to 24 (both) or 18 (one). It should get closer to more.
    float top = l && r ? 24 : 18, part = (after - before) / (top - before);
    if (fabsf(top - before) < .01f) part = step_dt; else if (!(part > 0 && part < .25f && fabsf(part - step_dt) < .02f)) return;
    after += top * .06f * reel * part;
    il2_set(self, f_speed, &after);
}

// The wait between two air dashes is made as WaitForSeconds(1.6). As a stored number that is 0x3FCCCCCD.
// Crawlers wait 1.6 seconds too, so this only counts while the game works on an air dash.
static int dashing;
static void (*old_wait)(void *, uint32_t, void *);
static void on_wait(void *self, uint32_t seconds, void *m)
{
    if (dashing && seconds == 0x3FCCCCCDu) {
        union { float f; uint32_t u; } v = { .f = 1.6f * (1 - .1f * pr_perk("dash")) };
        seconds = v.u;
    }
    old_wait(self, seconds, m);
}
static int (*old_ldash)(void *, void *), (*old_rdash)(void *, void *);
static int on_ldash(void *self, void *m) { dashing++; int r = old_ldash(self, m); dashing--; return r; }
static int on_rdash(void *self, void *m) { dashing++; int r = old_rdash(self, m); dashing--; return r; }

static void (*old_gun)(void *, void *), (*old_gun1)(void *, void *);
static void *f_can, *f_can1;
/// The flare gun, in a server and alone: the same. When it was loaded before and is not after, it has shot just now.
static void gun_(void *self, void *m, void (*old)(void *, void *), void *can)
{
    if (menu_pulled()) return;
    int was = can && il2_bool(self, can);
    old(self, m);
    if (was && il2_alive(self) && !il2_bool(self, can)) flares_shot(self);
}
static void on_gun(void *self, void *m) { gun_(self, m, old_gun, f_can); }
static void on_gun1(void *self, void *m) { gun_(self, m, old_gun1, f_can1); }

int help_start(void)
{
    f_can = il2_field(il2_class("", "NetworkFlareGun"), "canFire"); f_can1 = il2_field(il2_class("", "FireFlare"), "canFire");
    hook(il2_class("", "NetworkFlareGun"), "Update", 0, on_gun, &old_gun);
    hook(il2_class("", "FireFlare"), "Update", 0, on_gun1, &old_gun1);
    int n = hook(k_pc, "UpdateMovement", 0, on_move, &old_move);
    n += hook(k_hooks, "Update", 0, on_cables, &old_cables);
    n += hook(k_ldash, "MoveNext", 0, on_ldash, &old_ldash);
    n += hook(k_rdash, "MoveNext", 0, on_rdash, &old_rdash);
    n += hook(k_wait, ".ctor", 1, on_wait, &old_wait);
    return n;
}
