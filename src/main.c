// DoggoLeveling for the standalone Quest version of Attack on Quest 0.5.0, for Treyo's AoQ-Modloader (v1.4.0 or newer).
// Levels, XP, coins, perks, challenges and awards for your titan kills, with its own menu: hold X on the left controller.
// A shop with the boomerang and the thunder spears. Kills with help are kept off the leaderboards (fair.c).
#include "elo.h"
#include "gamehud.h"
#include "gamesave.h"
#include "titanlooks.h"
#include "creeps.h"
#include "bosspak.h"
#include "admin.h"
#include "arena.h"
#include "config.h"
#include "fair.h"
#include "flares.h"
#include "game.h"
#include "forest.h"
#include "extra.h"
#include "frost.h"
#include "beasts.h"
#include "games.h"
#include "tidy.h"
#include "looks.h"
#include "female.h"
#include "help.h"
#include "hooks.h"
#include "il2.h"
#include "menu.h"
#include "models.h"
#include "quality.h"
#include "mountain.h"
#include "ape.h"
#include "maps.h"
#include "eren.h"
#include "jaw.h"
#include "colossal.h"
#include "rod.h"
#include "ymir.h"
#include "founder.h"
#include "rebels.h"
#include "net.h"
#include "pets.h"
#include "players.h"
#include "races.h"
#include "sfx.h"
#include "titans.h"
#include "smile.h"
#include "skins.h"
#include "spears.h"
#include "weapons.h"
#include "avatar.h"
#include "wear.h"
#include "ways.h"
#include "world.h"
#include "modapi.h"
#include "records.h"
#include "update.h"
#include "online.h"
#include "progress.h"
#include "inlineHook.h"
#include <android/log.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define VERSION MOD_VERSION
#define DATA "/sdcard/DCIM/AoQMods/DoggoLeveling"
#define DYING 5

// ---- log, time, text ----

/// Also in a file, so a player without adb can send it.
void say(const char *fmt, ...)
{
    static int lines;
    char s[400];
    va_list a;
    va_start(a, fmt);
    vsnprintf(s, sizeof s, fmt, a);
    va_end(a);
    __android_log_print(ANDROID_LOG_INFO, "DoggoLeveling", "%s", s);
    if (lines >= 400) return;
    FILE *f = fopen(DATA "/log.txt", lines++ ? "a" : "w");
    if (!f) return;
    fprintf(f, "%s\n", s);
    fclose(f);
}

double now_s(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

const char *num(int v)
{
    static char out[8][20];
    static int at;
    char raw[16], *o = out[at = (at + 1) % 8], *p = o;
    snprintf(raw, sizeof raw, "%d", v < 0 ? -v : v);
    int n = (int)strlen(raw);
    if (v < 0) *p++ = '-';
    for (int i = 0; i < n; i++) {
        if (i && (n - i) % 3 == 0) *p++ = ',';
        *p++ = raw[i];
    }
    *p = 0;
    return o;
}

// ---- the game ----

typedef struct { void *klass, *type, *trigger, *dead, *abnormal; int crawler, solo; } Kind;
static Kind kinds[4];
static void *k_pm, *k_static;
static void *f_player;
static void *t_awards, *f_canvas, *f_text, *m_find, *m_active, *m_set_active, *m_set_text, *m_invoke;
static void *s_lforce, *s_rforce, *s_lhook, *s_rhook, *s_lgas, *s_rgas, *s_lblade, *s_rblade;

// ---- small things the other files use ----

static void *k_go, *m_new, *m_add, *m_destroy, *m_tr, *m_pos, *m_set_pos, *m_forward, *m_set_rot, *m_set_both, *m_scale, *m_get, *m_die[4];

static void game_init(void)
{
    void *tr = il2_class("UnityEngine", "Transform");
    k_go = il2_class("UnityEngine", "GameObject");
    m_new = il2_method(k_go, ".ctor", 1, "String");
    m_add = il2_method(k_go, "AddComponent", 1, "Type");
    m_destroy = il2_method(il2_class("UnityEngine", "Object"), "Destroy", 1, "Object");
    m_tr = il2_method(il2_class("UnityEngine", "Component"), "get_transform", 0, 0);
    m_pos = il2_method(tr, "get_position", 0, 0);
    m_set_pos = il2_method(tr, "set_position", 1, 0);
    m_forward = il2_method(tr, "get_forward", 0, 0);
    m_set_rot = il2_method(tr, "set_rotation", 1, 0);
    m_set_both = il2_method(tr, "SetPositionAndRotation", 2, 0);
    m_scale = il2_method(tr, "set_localScale", 1, 0);
    m_get = il2_method(il2_class("", "OVRInput"), "Get", 2, "Button");
}

void *game_make(const char *name)
{
    void *go = il2_new(k_go), *a[] = { il2_str(name) };
    if (go) il2_call(m_new, go, a);
    return il2_alive(go) ? go : 0;
}
void *game_add(void *go, void *type) { void *a[] = { type }; return type ? il2_call(m_add, go, a) : 0; }
void game_destroy(void *o) { void *a[] = { o }; il2_call(m_destroy, 0, a); }
void *game_transform(void *c) { return il2_alive(c) ? il2_call(m_tr, c, 0) : 0; }
static V3 v3(void *m, void *tr) { void *r = il2_alive(tr) ? il2_call(m, tr, 0) : 0; return r ? UNBOX(r, V3) : (V3){ 0, 0, 0 }; }
V3 game_pos(void *tr) { return v3(m_pos, tr); }
V3 game_forward(void *tr) { return v3(m_forward, tr); }
void game_place(void *tr, V3 at, Q4 turn) { void *a[] = { &at, &turn }; if (m_set_both) { il2_call(m_set_both, tr, a); return; } il2_call(m_set_pos, tr, a); il2_call(m_set_rot, tr, a + 1); }
void game_scale(void *tr, V3 s) { void *a[] = { &s }; il2_call(m_scale, tr, a); }
int game_button(int b)
{
    int any = (int)0x80000000;
    void *a[] = { &b, &any }, *r = b ? il2_call(m_get, 0, a) : 0;
    return r && UNBOX(r, unsigned char);
}

/// The player's things, only there in a level.
static int awake;
static void *player(void) { void *p = awake ? il2_sref(f_player) : 0; return il2_alive(p) ? p : 0; }

void *game_player(void) { return player(); }

/// Something that comes only once: also for who has the tips off.
void tell_sure(const char *s)
{
#ifdef NOTICE_SEEN
    void notice_seen(const char *s); notice_seen(s);
#endif
    if (menu_open()) note("%s", s); else notice_add(s);
}
void tell(const char *fmt, ...)
{
    char s[200];
    va_list a;
    va_start(a, fmt);
    vsnprintf(s, sizeof s, fmt, a);
    va_end(a);
#ifdef NOTICE_SEEN
    void notice_seen(const char *s); notice_seen(s);         // for the tests
#endif
    if (!notice_wanted(s) || !notice_rest(s)) return;
    if (menu_open()) note("%s", s); else notice_add(s);
}

// An award shows like the game's own achievements: its pop-up, with the name, for 4 seconds. They take turns.
static char waiting[8][48];
static int wait_n;
static double next_popup;

void award_popup(const char *name)
{
    if (wait_n < 8) snprintf(waiting[wait_n++], sizeof waiting[0], "%s", name);
}

static void popup_tick(void)
{
    if (!wait_n || now_s() < next_popup) return;
    next_popup = now_s() + .5;
    if (!player()) return;
    char name[48];
    strcpy(name, waiting[0]);
    void *arg[] = { t_awards }, *arr = t_awards ? il2_call(m_find, 0, arg) : 0, *game = 0;
    if (arr && *(uint32_t *)((char *)arr + 3 * sizeof(void *)) > 0) game = *(void **)((char *)arr + 4 * sizeof(void *));
    void *canvas = il2_alive(game) ? il2_ref(game, f_canvas) : 0, *text = canvas ? il2_ref(game, f_text) : 0;
    int nice = il2_alive(canvas) && il2_alive(text) && m_set_text && m_set_active && m_invoke;
    if (nice) {
        void *on = il2_call(m_active, canvas, 0);
        if (on && UNBOX(on, unsigned char)) return;             // one of the game's own is on screen
    }
    memmove(waiting[0], waiting[1], sizeof waiting[0] * --wait_n);
    next_popup = now_s() + 4.5;
    if (!nice) { tell("Award: %s", name); return; }
    unsigned char yes = 1;
    float four = 4;
    void *a_text[] = { il2_str(name) }, *a_on[] = { &yes }, *a_off[] = { il2_str("CancelImage"), &four };
    il2_call(m_set_text, text, a_text);
    il2_call(m_set_active, canvas, a_on);
    il2_call(m_invoke, game, a_off);
}

static int dead(const Kind *k, void *t) { return k->solo ? il2_int(t, k->trigger) == DYING : il2_bool(t, k->dead); }

static const char *thrown;               // what makes this kill, 0 = blades

int game_titans(void **out, int max)
{
    int n = 0;
    for (int k = 0; k < 4; k++) {
        void *arr = all_of(kinds[k].type, in_room ? 1.5f : .5f);      // in a room every new one is announced
        for (int i = 0; i < il2_count(arr) && n < max; i++) {
            void *t = il2_items(arr)[i];
            if (il2_alive(t) && !dead(&kinds[k], t)) out[n++] = t;
        }
    }
    return n;
}

/// With the game's normal kill credit, through its own function.
int game_cut(void *t, const char *by)
{
    if ((mods_locked() && strcmp(by, "spear")) || titans_hidden()) return 0;
    if (mountain_is(t)) return 0;
    for (int k = 0; k < 4; k++) {
        if (il2_class_of(t) != kinds[k].klass || !il2_alive(t) || dead(&kinds[k], t)) continue;
        int dying = DYING;
        void *a[] = { &dying };
        thrown = by;
        fair_throwing(1);
        il2_call(m_die[k], t, a);
        fair_throwing(0);
        thrown = 0;
        return dead(&kinds[k], t);
    }
    return 0;
}

static void killed(const Kind *k, void *t)
{
    float l = il2_sfloat(s_lforce), r = il2_sfloat(s_rforce), f = l > r ? l : r;
    KillInfo i = {
        .crawler = k->crawler, .solo = k->solo, .smile = smile_is(t),
        .abnormal = !k->crawler && il2_bool(t, k->abnormal),
        .force = thrown ? 0 : f > 0 && f < 1e6f ? (int)(f + .5f) : f > 0 ? 1000000 : 0,
        .thrown = thrown,
        .hooked = !thrown && il2_sbool(s_lhook) && il2_sbool(s_rhook),
        .dry = !thrown && s_lgas && s_rgas && il2_sfloat(s_lgas) <= 0 && il2_sfloat(s_rgas) <= 0,
        .worn = !thrown && (il2_sint(s_lblade) == 1 || il2_sint(s_rblade) == 1),
    };
    static int first;
    if (!first++) say("first kill counted (force %d)", i.force);
    pr_kill(&i);
    float tall;
    V3 nape = titan_nape(t, &tall);
    extra_kill(nape, tall);
}

// ---- hooks ----

#define HOOKS(X) X(0) X(1) X(2) X(3)

// The killer's own game calls TriggerDetected(5). Another mod can stop it, so look before and after.
#define TITAN(n) \
    static void (*old_titan##n)(void *, int, void *); \
    static void on_titan##n(void *self, int what, void *m) \
    { \
        if (awake && !titans_notice(self, what)) return; \
        int was = what != DYING || !awake || dead(&kinds[n], self); \
        old_titan##n(self, what, m); \
        if (!was && dead(&kinds[n], self)) killed(&kinds[n], self); \
    }
HOOKS(TITAN)

static void (*old_timer)(void *, void *);
static void on_timer(void *self, void *m) { old_timer(self, m); if (player()) records_timer(self); }
static void (*old_boss_on)(void *, int, void *), (*old_boss_off)(void *, int, void *);
static void on_boss_on(void *self, int which, void *m) { old_boss_on(self, which, m); pr_boss(); }
static void on_boss_off(void *self, int which, void *m) { old_boss_off(self, which, m); pr_boss(); }

static void (*old_reset)(void *, void *), (*old_load)(void *, void *);
static void on_reset(void *self, void *m) { old_reset(self, m); pr_death(); }
static void on_load(void *self, void *m) { old_load(self, m); pr_death(); }

static void (*old_frame)(void *, void *);
static void on_frame(void *self, void *m)
{
    old_frame(self, m);
    static int frames;
    if (!frames++) { il2_wake(k_pm); il2_wake(k_static); awake = 1; say("running"); fair_start(); }
    static double last;
    double now = now_s();
    float dt = last > 0 && now - last < .1 ? (float)(now - last) : .0139f;
    last = now;
    if (frames == 200) quality_level();
    map_frame(1);
    config_tick();
    menu_tick();
    popup_tick();
    update_tick();
    online_tick();
    bosspak_tick();
    if (player()) {
        players_tick();
        fair_tick();
        if (!menu_open()) {
            help_tick(dt);
            weapons_tick(dt);
        }
        spears_tick(dt);
        records_tick();
        female_tick();
        looks_tick();
        titanlooks_tick();
        tidy_tick();
        extra_tick(dt);
        creeps_tick(dt);
        pets_tick(dt);
        skins_tick();
        avatar_tick();
        wear_tick();
        titans_tick(dt);
        smile_tick();
        flares_tick();
        frost_tick(dt);
        arena_tick(dt);
        games_tick(dt);
        races_tick();
        admin_tick();
        buzz_tick();
        elo_tick(dt);
        hud_tick(dt);
        gs_tick();
        notice_tick();
    }
    players_tell();
    lists_tick();
    map_frame(0);
    pr_tick();
    pr_save(0);
}

int hook(void *klass, const char *name, int args, void *mine, void *old)
{
    void *m = il2_method(klass, name, args, 0), *code = m ? *(void **)m : 0;       // a method starts with where its code is
    if (!code) { say("NOT hooked: %s", name); return 0; }
    int e = registerInlineHook((uint32_t)code, (uint32_t)mine, (uint32_t **)old);
    if (!e) e = inlineHook((uint32_t)code);
    if (e) say("NOT hooked: %s (error %d)", name, e);
    return !e;
}

__attribute__((constructor, visibility("default"))) void lib_main(void)
{
    mkdir(AOQMM_FILES_DIR, 0755);
    mkdir(DATA, 0755);
    say("DoggoLeveling " VERSION " for Quest");
    aoqmm_register("libdoggoleveling.so", "DoggoLeveling", VERSION, "Doggo", "Levels, shop, pets, games, races and bosses. Hold X for the menu, or choose Configure and switch on OpenMenu.");
    if (!il2_init()) { say("this game version can't be used"); return; }

    static const char *const names[] = { "TitanAI_Multi", "CrawlerAIMulti", "TitanAI", "CrawlerAI" };
    static void *const mine[] = { on_titan0, on_titan1, on_titan2, on_titan3 };
    static void *const old[] = { &old_titan0, &old_titan1, &old_titan2, &old_titan3 };
    for (int i = 0; i < 4; i++) {
        Kind *k = &kinds[i];
        k->crawler = i & 1;
        k->solo = i > 1;
        k->klass = il2_class("", names[i]);
        k->type = il2_held(il2_hold(il2_type(k->klass)));
        m_die[i] = il2_method(k->klass, "TriggerDetected", 1, 0);
        if (k->solo) k->trigger = il2_field(k->klass, "trigger"); else k->dead = il2_field(k->klass, "titanKilled");
        if (!k->crawler) k->abnormal = il2_field(k->klass, "abnormal");
    }

    void *go = il2_class("UnityEngine", "GameObject"), *object = il2_class("UnityEngine", "Object");
    void *behaviour = il2_class("UnityEngine", "MonoBehaviour"), *tmp = il2_class("TMPro", "TMP_Text");
    void *pm = il2_class("", "PlayerManager"), *sp = il2_class("", "ScorePopup"), *ach = il2_class("", "Achievements");
    k_pm = pm;
    f_player = il2_field(pm, "instance");
    t_awards = il2_type(ach);
    f_canvas = il2_field(ach, "AchievementCanvas");
    f_text = il2_field(ach, "achievementText");
    m_find = il2_method(object, "FindObjectsOfType", 1, "Type");
    m_active = il2_method(go, "get_activeSelf", 0, 0);
    m_set_active = il2_method(go, "SetActive", 1, "Boolean");
    m_set_text = il2_method(tmp, "set_text", 1, "String");
    m_invoke = il2_method(behaviour, "Invoke", 2, "String");
    void *v = il2_class("", "StaticVariables");
    k_static = v;
    s_lforce = il2_field(v, "leftForce");      s_rforce = il2_field(v, "rightForce");
    s_lhook = il2_field(v, "leftHooked");      s_rhook = il2_field(v, "rightHooked");
    s_lgas = il2_field(v, "leftGas");          s_rgas = il2_field(v, "rightGas");
    s_lblade = il2_field(v, "leftBladeHealth"); s_rblade = il2_field(v, "rightBladeHealth");
    t_awards = t_awards ? il2_held(il2_hold(t_awards)) : 0;
    game_init();
    fair_init();
    help_init();
    weapons_init();
    net_init();
    models_init();
    quality_init();
    players_init();
    skins_init();
    world_init();
    bosspak_open();
    sfx_init();
    wear_init();
    avatar_init();
    arena_init();
    games_init();
    frost_init();
    beasts_init();
    mountain_init();
    rebels_init();
    maps_open();
    flares_init();
    ape_init();
    eren_init();
    jaw_init();
    colossal_init();
    rod_init();
    ymir_init();
    founder_init();
    looks_init();
    titanlooks_init();
    female_init();
    ways_init();
    titans_init();
    smile_init();
    elo_init();
    menu_init();
    pr_load(DATA);
    config_start();

    // Nothing is hooked before everything above is ready.
    int n = 0;
    for (int i = 0; i < 4; i++) n += hook(kinds[i].klass, "TriggerDetected", 1, mine[i], old[i]);
    void *timer = il2_class("", "Timer"), *scene = il2_class("", "LoadCurrentScene");
    n += hook(timer, "OnlineBossKill", 1, on_boss_on, &old_boss_on);
    n += hook(timer, "OfflineBossKill", 1, on_boss_off, &old_boss_off);
    n += hook(timer, "Update", 0, on_timer, &old_timer);
    n += hook(scene, "ResetPlayer", 0, on_reset, &old_reset);
    n += hook(scene, "LoadCurrent", 0, on_load, &old_load);
    n += hook(il2_class("", "OVRManager"), "Update", 0, on_frame, &old_frame);
    n += pals_start() + spears_start() + help_start() + net_start() + mountain_start() + titans_start() + games_hook() + avatar_start() + walk_start();
    say("%d of 25 hooks are in", n);
    say("menu: %s, or Mods, Configure Mods, DoggoLeveling, OpenMenu in the loader's menu", config_buttons() == 2 ? "hold Y" : config_buttons() == 3 ? "press both sticks" : "hold X or press both sticks");
}
