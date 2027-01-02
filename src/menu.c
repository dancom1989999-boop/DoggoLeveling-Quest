// The menu: a board in front of you, drawn by the mod itself (board.c). What is on its pages is in pages.inc, the messages and the chat are in notice.inc.
// On the left the groups, on top the pages of the group you are in, then what you can press, and on the right what the thing you are on is.
#include "titanlooks.h"
#include "creeps.h"
#include "looks.h"
#include "board.h"
#include "ape.h"
#include "eren.h"
#include "jaw.h"
#include "colossal.h"
#include "rod.h"
#include "ymir.h"
#include "founder.h"
#include "flares.h"
#include "maps.h"
#include "bosspak.h"
#include "menu.h"
#include "elo.h"
#include "admin.h"
#include "arena.h"
#include "forest.h"
#include "sky.h"
#include "arms.h"
#include "config.h"
#include "dungeon.h"
#include "extra.h"
#include "fair.h"
#include "frost.h"
#include "solo.h"
#include "kit.h"
#include "game.h"
#include "games.h"
#include "il2.h"
#include "models.h"
#include "net.h"
#include "pets.h"
#include "players.h"
#include "records.h"
#include "update.h"
#include "progress.h"
#include "quality.h"
#include "party.h"
#include "races.h"
#include "sfx.h"
#include "skins.h"
#include "spears.h"
#include "titans.h"
#include "smile.h"
#include "weapons.h"
#include "wear.h"
#include "cloak.h"
#include "world.h"
#include "vec.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define X_BUTTON 0x4                     // OVRInput.Button.Three: X, whichever controllers are active
#define Y_BUTTON 0x8
#define STICK 0x8000                     // the left stick, pressed in
#define RSTICK 0x800000
#define UP 0x10000                       // the left stick, pushed
#define DOWN 0x20000
#define LEFT 0x40000
#define RIGHT 0x80000
#define RUP 0x1000000                    // the right one
#define RDOWN 0x2000000
#define HOLD .6                          // seconds

// The colours: the cloth of a cloak, paper, brass, and the flares.
#define CLOTH 0x16231EFF
#define DEEP  0x0E1814FF
#define CARD  0x22362DFF
#define TILE  0x294037FF
#define EDGE  0x3A5549FF
#define PAPER 0xF2E8D0FF
#define SHEET 0xEBDDB8FF                 // what you are on turns into a sheet of paper
#define INK   0x1A241FFF
#define INK2  0x59624FFF
#define QUIET 0xA9B9AAFF
#define BRASS 0xE3B450FF
#define GREEN_ 0x8AD073FF
#define RED_  0xEC7C62FF
#define BLUE_ 0x86C1E2FF
#define PURPLE 0xC39BEEFF
#define ORANGE 0xF0A650FF
#define GOLD "#E3B450"                   // the same for inside of a text
#define GREEN "#8AD073"
#define GREY "#A9B9AA"
#define BLUE "#86C1E2"
#define RED "#EC7C62"

#define WIDE 1980.f                      // millimetres
#define HIGH 1290.f
#define TOP 118.f                        // the strip at the top
#define SIDE 292.f                       // the groups on the left
#define FOOT 78.f                        // the line at the bottom
#define LX 322.f                         // the list
#define LW 1010.f
#define RX 1372.f                        // what it is, on the right
#define RW 578.f
#define FULLW (RX + RW - LX)
#define LOW (HIGH - FOOT - 14)
#define AWAY 1.5f

// The pages, in groups. Left and right walk through all of them.
enum { HOME, PLAY, ELO, JOIN, GAME_SET, DUNGEON, ARENAS, RACES, BOSS, BOSS_MORE, TIMES, TROPHIES, BETTER_BOSSES, LEVELS, FOREST, TRAINING, UTGARD, TOWN, CAVERN, SHOP, FIGHT_PERKS, REWARD_PERKS, PET_PAGE, BLADES, HANDLES, GRIPS, STYLE, PAINTGUNS, GEAR,
    QUEST_PAGE, AWARDS, STATS, FRIENDS, ADD_FRIEND, MY_CLAN, ALL_CLANS, GIVE_COINS, SETTINGS, UPDATES, CHAT, QUICK, TUTORIAL, BOSS_HOW, GAME_HOW, PAGES };
static const char *const titles[PAGES] = { "Home", "All games", "Ranked race", "Join a game", "Rules", "Dungeon", "Places", "Races", "All bosses", "Options", "Boss times", "Trophies", "Better bosses and titans", "All maps", "Titan Forest", "Training", "Utgard", "Shiganshina", "Crystal Caverns", "Weapons", "Fight perks", "Reward perks",
    "Pets", "Blades", "Handles", "Grips", "Style", "Paint guns", "Dungeon gear", "Quests and skills", "Awards", "Stats", "Friends", "Add a friend", "My clan", "All clans", "Give coins", "Settings", "Updates", "Chat", "Quick messages", "Tutorial", "Beat the bosses", "Play the games" };
#define GROUPS 10
static const char *const group_names[GROUPS] = { "Home", "Play", "Bosses", "Maps", "Shop", "Me", "Friends", "Settings", "Chat", "Tutorial" };
static const short group_pics[GROUPS] = { P_I_HOME, P_I_PLAY, P_I_BOSS, P_I_MAPS, P_I_SHOP, P_I_ME, P_I_PEOPLE, P_I_SETTINGS, P_I_CHAT, P_I_BOOK };
static const int first_of[GROUPS + 1] = { HOME, PLAY, BOSS, LEVELS, SHOP, QUEST_PAGE, FRIENDS, SETTINGS, CHAT, TUTORIAL, PAGES };
static int group_of(int p) { int g = 0; while (g < GROUPS - 1 && p >= first_of[g + 1]) g++; return g; }
static int last_in[GROUPS], last_row[PAGES];                 // the page you had open in each group, and the thing you were on: going back is one press
/// To another group: the page you had there. To the group you are in: its first page.
static int group_page(int g, int now) { int p = last_in[g]; return g == group_of(now) || p < first_of[g] || p >= first_of[g + 1] ? first_of[g] : p; }
void menu_forget(void) { memset(last_in, 0, sizeof last_in); memset(last_row, 0, sizeof last_row); }
static int on_bar;                                           // the stick is on the groups on the left

static void *m_set_parent, *m_parent, *m_set_rot, *m_get_rot, *m_cam, *t_pc, *f_linear, *f_turn, *m_find, *f_eye, *t_cam, *m_ray, *f_game_menu, *f_toggle, *m_toggle, *m_on, *s_lhook, *s_rhook;
static uint32_t h_pc, h_beam;
static Board board, cursor;
static int open, page, row, ready, was_linear, was_turn, sure = -1, pointing;
static double pointed_at;                                    // a board that went away with its level must not keep the triggers
static double held_since[6], next_draw, note_until;
static char note_text[200];
static float scroll, scroll_to, scale_ = 1;

int menu_open(void) { return open; }
/// The switch "Stick drift" in the settings: pushing a stick does nothing while the menu is open.
int menu_at_friends(void) { return open && page >= FRIENDS && page <= ALL_CLANS; }
static int drift(void) { return pr_get("set_drift") == 1; }

void note(const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    vsnprintf(note_text, sizeof note_text, fmt, a);
    va_end(a);
    note_until = now_s() + 5;
    next_draw = 0;
}
void not_host(const char *what) { note("%s%s", in_room ? "Only the host can " : "You are in no server. Host one first, then you can ", what); }

void menu_init(void)
{
    void *tr = il2_class("UnityEngine", "Transform"), *object = il2_class("UnityEngine", "Object"), *pc = il2_class("", "OVRPlayerController");
    m_parent = il2_method(tr, "get_parent", 0, 0);
    m_set_parent = il2_method(tr, "SetParent", 2, "Transform");
    m_set_rot = il2_method(tr, "set_rotation", 1, 0);
    m_get_rot = il2_method(tr, "get_rotation", 0, 0);
    m_cam = il2_method(il2_class("UnityEngine", "Camera"), "get_main", 0, 0);
    t_cam = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "Camera"))));
    f_eye = il2_field(il2_class("", "PlayerManager"), "centerEyeAnchor");
    m_find = il2_method(object, "FindObjectsOfType", 1, "Type");
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32");
    t_pc = il2_held(il2_hold(il2_type(pc)));
    f_linear = il2_field(pc, "EnableLinearMovement");
    f_turn = il2_field(pc, "EnableRotation");
    f_game_menu = il2_field(pc, "nonInteractMenu");
    f_toggle = il2_field(pc, "menuToggle");
    m_toggle = il2_method(pc, "MenuToggle", 0, 0);
    m_on = il2_method(il2_class("UnityEngine", "GameObject"), "get_activeSelf", 0, 0);
    void *v = il2_class("", "StaticVariables");
    s_lhook = il2_field(v, "leftHooked");
    s_rhook = il2_field(v, "rightHooked");
    ready = m_parent && m_set_parent && m_set_rot && m_get_rot && m_cam;
    if (!ready) say("the menu can't be shown: something of the game is missing, see above");
}

#define button game_button

// ---- the board in the world ----

/// The part of the game that walks and has the game's own menu. It is looked for once in each level.
static void *walker(void)
{
    void *pc = il2_held(h_pc);
    if (il2_alive(pc)) return pc;
    void *a[] = { t_pc }, *arr = t_pc ? il2_call(m_find, 0, a) : 0;
    il2_drop(h_pc);
    pc = il2_count(arr) > 0 ? il2_items(arr)[0] : 0;
    h_pc = il2_alive(pc) ? il2_hold(pc) : 0;
    return h_pc ? pc : 0;
}
static void hold_still(int on)
{
    void *pc = on ? walker() : il2_held(h_pc);
    if (!il2_alive(pc) || !f_linear) return;
    if (on) { was_linear = il2_bool(pc, f_linear); il2_set_bool(pc, f_linear, 0); }
    else if (was_linear) il2_set_bool(pc, f_linear, 1);
}
/// While the stick is the menu's, the game does not count down its slide and its jump any more: it does that in its walking. So a slide that was on
/// when the menu opened would never end, and a jump would leave you hanging. The same countdown as the game's, every frame the menu is open.
static void run_out(float dt)
{
    static void *s_down, *s_up, *s_back, *s_att, *s_grab, *f_jdown, *f_jback, *f_jumping, *f_noslide, *m_ground, *t_body, *m_part_of;
    static int looked;
    void *pc = il2_held(h_pc);
    if (!looked++) {
        void *v = il2_class("", "StaticVariables"), *k = il2_class("", "OVRPlayerController"), *cc = il2_class("UnityEngine", "CharacterController");
        il2_wake(v);
        s_down = il2_field(v, "airJumpLerpDown"); s_up = il2_field(v, "airJumpLerpUp"); s_back = il2_field(v, "jumpBack"); s_att = il2_field(v, "attached"); s_grab = il2_field(v, "grabbed");
        f_jdown = il2_field(k, "jumpLerpDown"); f_jback = il2_field(k, "jumpLerpBack"); f_jumping = il2_field(k, "jumping"); f_noslide = il2_field(k, "disableSliding");
        m_ground = cc ? il2_method(cc, "get_isGrounded", 0, 0) : 0; t_body = cc ? il2_held(il2_hold(il2_type(cc))) : 0;
        m_part_of = il2_method(il2_class("UnityEngine", "Component"), "GetComponent", 1, "Type");
    }
    if (!il2_alive(pc) || !f_linear || il2_bool(pc, f_linear) || dt <= 0 || dt > .2f) return;
    if (s_up) il2_ssetf(s_up, fminf(1, il2_sfloat(s_up) + dt));
    if (f_jdown) {
        float d; il2_get(pc, f_jdown, &d);
        if (d > -1) d -= dt; else { d = -1; if (f_jumping) il2_set_bool(pc, f_jumping, 0); if (s_back) { unsigned char no = 0; il2_sset(s_back, &no); } }
        il2_set(pc, f_jdown, &d);
    }
    if (f_jback) { float d; il2_get(pc, f_jback, &d); d = fmaxf(0, d - dt); il2_set(pc, f_jback, &d); }
    int ground = 0;
    if (m_ground && t_body && m_part_of) { void *a[] = { t_body }, *body = il2_call(m_part_of, pc, a), *r = il2_alive(body) ? il2_call(m_ground, body, 0) : 0; ground = r && UNBOX(r, unsigned char); }
    if (s_down) il2_ssetf(s_down, fmaxf(0, il2_sfloat(s_down) - (ground ? .7f : .1f) * dt));      // on the ground it comes to rest in about a second and a half: you are reading. The game: 0.1
    if (s_down && ((s_att && il2_sbool(s_att)) || (s_grab && il2_sbool(s_grab)) || (ground && f_noslide && il2_bool(pc, f_noslide)))) il2_ssetf(s_down, 0);
}
/// With "Stick drift" on the right stick does not turn you either. Every frame, because the game switches it on again when a roll is over.
static void no_turning(int yes)
{
    void *pc = il2_held(h_pc);
    if (!f_turn || !il2_alive(pc)) { was_turn = 0; return; }
    if (yes ? !il2_bool(pc, f_turn) : !was_turn) return;
    was_turn = yes;
    il2_set_bool(pc, f_turn, !yes);
}
/// The menu of the game is open.
static int game_menu(void)
{
    void *pc = il2_held(h_pc), *go = il2_alive(pc) && f_game_menu ? il2_ref(pc, f_game_menu) : 0, *r = il2_alive(go) && m_on ? il2_call(m_on, go, 0) : 0;
    return r && UNBOX(r, unsigned char);
}
static void shut_game_menu(void)
{
    void *pc = walker();
    if (!pc || !game_menu() || !f_toggle || !m_toggle) return;
    il2_set_bool(pc, f_toggle, 1);
    il2_call(m_toggle, pc, 0);
}

static void pointer_away(void), show_row(void);
static void close_menu(void)
{
    pointer_away();
    board_gone(&board);
    board_gone(&cursor);
    hold_still(0);
    no_turning(0);
    quality_sharp(0);
    open = 0;
    pr_save(1);
}

/// Where your eyes are: the game's main camera, or else the player's own, or else any camera there is.
static void *eyes(void)
{
    void *cam = il2_call(m_cam, 0, 0), *go;
    if (il2_alive(cam)) return game_transform(cam);
    go = il2_ref(game_player(), f_eye);
    if (il2_alive(go)) return go_transform(go);
    void *a[] = { t_cam }, *all = t_cam ? il2_call(m_find, 0, a) : 0;
    for (int i = 0; i < il2_count(all); i++) if (il2_alive(il2_items(all)[i])) return game_transform(il2_items(all)[i]);
    return 0;
}

/// How much room there is in front of you: with a wall close by the board comes closer, and is as much smaller.
static float room_ahead(V3 from, Q4 turn)
{
    float near = AWAY;
    for (int i = 0; i < 9 && m_ray; i++) {                   // its middle, corners and sides
        V3 to = qrot(turn, (V3){ (i % 3 - 1) * WIDE / 2200, (i / 3 - 1) * HIGH / 2200, AWAY });
        float far = vlen(to), hit[16] = { 0 };
        int layers = -1 & ~(1 << 2) & ~(1 << 8), no_triggers = 1;       // not what rays never see, and not me
        V3 way = vunit(to);
        void *a[] = { &from, &way, hit, &far, &layers, &no_triggers }, *r = il2_call(m_ray, 0, a);
        if (r && UNBOX(r, unsigned char) && hit[7] > .25f) near = fminf(near, AWAY * hit[7] / far);
    }
    return fmaxf(near, AWAY * .7f);                          // never small and right in your face: rather a bit into the wall
}

/// In front of your eyes, upright, and it moves along with you. down: so much lower than your eyes.
static int place_board(Board *b, float away, float down, float *scale)
{
    void *eye = eyes(), *tr = go_transform(il2_held(b->go));
    if (!eye || !tr) return 0;
    V3 at = game_pos(eye), to = game_forward(eye);
    float l = sqrtf(to.x * to.x + to.z * to.z);
    if (l < .01f) { to.x = 0; to.z = 1; l = 1; }
    float half = atan2f(to.x / l, to.z / l) / 2;
    Q4 turn = { 0, sinf(half), 0, cosf(half) };
    uint32_t h_eye = il2_hold(eye);
    away *= room_ahead(at, turn) / AWAY;
    *scale = away / AWAY;
    tr = go_transform(il2_held(b->go));
    game_scale(tr, (V3){ *scale, *scale, *scale });
    game_place(tr, vadd(at, qrot(turn, (V3){ 0, -down * *scale, away })), turn);
    void *space = il2_call(m_parent, il2_held(h_eye), 0);
    unsigned char yes = 1;
    void *a[] = { space, &yes };
    if (il2_alive(space)) il2_call(m_set_parent, tr, a);
    il2_drop(h_eye);
    return 1;
}

static void draw(void);
static void open_menu(void)
{
    if (!eyes()) { say("the menu could not be opened: there is no camera"); return; }
    shut_game_menu();
    open = 1;                                                // from here on close_menu cleans up
    on_bar = 0;
    sure = -1;
    note_until = 0;
    if (page == CHAT) row = 0;                               // not on the keys, or the stick would only choose letters
    scroll = scroll_to = 0;
    draw();
    show_row();
    scroll = scroll_to;
    next_draw = 0;
    if (!place_board(&board, AWAY, .05f, &scale_)) { say("the menu could not be drawn"); close_menu(); return; }
    hold_still(1);
    quality_sharp(1);
    static int times;
    if (!times++) say("the menu is open");
}

// ---- what is on a page ----

enum { K_ROW, K_TILE, K_KEY, K_HEAD, K_TEXT, K_FACT, K_BAR };
enum { S_NONE, S_PRICE, S_MINE, S_ON, S_NOT };               // what you have of it: a price, it is yours, it is in use, not yet
typedef struct {
    unsigned char kind, sw, state, loud, across, still, right;      // right: it stands on the right side, where otherwise the explanation is. sw: 1 off, 2 on. loud: a button that does something big. still: nothing happens when you press it
    short pic, line;
    int name, value, sub, tip, does, again, title, cost, arg;     // the words: places in the pool, 0 = none. title: on the right side, if it is not the name
    uint32_t tint;
    void (*press)(void), (*press_n)(int);
    float part, x, y, w, h;                                  // part: a bar, 0 to 1, below 0 = none
} Thing;
#define MANY 420
static Thing things[MANY];
static short focus[MANY];                                    // those that you can be on, in order
static int item_n, focus_n, pool_n, tile_across, tile_kind, plain_page;
static float tile_high, all_high;
static char pool[60000];
static int about_pic, about_title, about_text;               // the right side while nothing explains itself

static int keep(const char *fmt, va_list a)
{
    int room = (int)sizeof pool - pool_n, n = room > 8 ? vsnprintf(pool + pool_n, room, fmt, a) : -1, at = pool_n;
    if (n < 0) return 0;
    if (n > room - 1) n = room - 1;
    pool_n += n + 1;
    return at;
}
#define KEEP(to) do { va_list a_; va_start(a_, fmt); to = keep(fmt, a_); va_end(a_); } while (0)
static int beside_, list_row;                                // from here on things stand on the right side; where you were on the left, when you are on the right
#define RIGHT_LINE 10000
static Thing *add(int kind)
{
    static Thing spare;
    Thing *t = item_n < MANY ? &things[item_n++] : &spare;
    memset(t, 0, sizeof *t);
    t->kind = (unsigned char)kind; t->pic = -1; t->part = -1; t->across = 1; t->right = (unsigned char)beside_;
    return t;
}
static Thing *last(void) { return item_n ? &things[item_n - 1] : &things[0]; }

/// From here on the things to press stand next to each other: so many across, this high. 1, 0 = rows again.
static void tiles(int across, float high) { tile_across = across; tile_high = high; tile_kind = across < 2 ? K_ROW : high > 100 ? K_TILE : K_ROW; }
/// One thing that you can press. The functions below say more about the last one. Returns 1 if you are on it.
static int item(void (*press)(void), void (*press_n)(int), int arg)
{
    Thing *t = add(tile_kind);
    t->press = press; t->press_n = press_n; t->arg = arg;
    t->across = (unsigned char)(tile_across > 1 ? tile_across : 1);
    t->h = tile_high;
    if (focus_n < MANY) focus[focus_n++] = (short)(item_n - 1);
    return focus_n - 1 == row && !on_bar;
}
static int thing_to(void (*press)(void), const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static int thing_to(void (*press)(void), const char *fmt, ...) { int on = item(press, 0, 0); KEEP(last()->name); return on; }
static int thing_n(void (*press)(int), int arg, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
static int thing_n(void (*press)(int), int arg, const char *fmt, ...) { int on = item(0, press, arg); KEEP(last()->name); return on; }
static void value(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void value(const char *fmt, ...) { KEEP(last()->value); }
static void sub(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void sub(const char *fmt, ...) { KEEP(last()->sub); }
static void tip(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void tip(const char *fmt, ...) { KEEP(last()->tip); }
static void does(const char *fmt, ...) __attribute__((format(printf, 1, 2)));      // what pressing it does
static void does(const char *fmt, ...) { KEEP(last()->does); }
static void again(const char *fmt, ...) __attribute__((format(printf, 1, 2)));     // it asks once more before it does it, with these words
static void again(const char *fmt, ...) { KEEP(last()->again); }
static void called(const char *fmt, ...) __attribute__((format(printf, 1, 2)));    // what it is called on the right side
static void called(const char *fmt, ...) { KEEP(last()->title); }
static void turned(int on) { last()->sw = on ? 2 : 1; }                            // a switch
static void price(int coins) { last()->state = S_PRICE; last()->cost = coins; }
static void state(int s) { last()->state = (unsigned char)s; }
static void face(int pic) { last()->pic = (short)pic; }
static void tint_(uint32_t rgba) { last()->tint = rgba; }
static void loud(void) { last()->loud = 1; }
static void part(float p) { last()->part = p < 0 ? 0 : p > 1 ? 1 : p; }
static void head(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void head(const char *fmt, ...) { add(K_HEAD); KEEP(last()->name); }
static void words(const char *fmt, ...) __attribute__((format(printf, 1, 2)));     // a few lines to read
static void words(const char *fmt, ...) { add(K_TEXT); KEEP(last()->name); }
static void fact(const char *name, const char *fmt, ...) __attribute__((format(printf, 2, 3)));     // a line with a name and what it is
static void fact(const char *name, const char *fmt, ...) { Thing *t = add(K_FACT); int n = pool_n; snprintf(pool + n, sizeof pool - n, "%s", name); pool_n += (int)strlen(pool + n) + 1; t->name = n; KEEP(t->value); }
static void about(int pic, const char *title, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
static void about(int pic, const char *title, const char *fmt, ...) { about_pic = pic; about_title = pool_n; snprintf(pool + pool_n, sizeof pool - pool_n, "%s", title); pool_n += (int)strlen(title) + 1; KEEP(about_text); }

static void beside(void) { beside_ = 1; tiles(1, 0); }
static void to_page(int p) { page = p; row = 0; on_bar = 0; scroll = scroll_to = 0; sure = -1; next_draw = 0; }
static void news_open(int asked);
static int news_on;                                          // the update window is open

#include "friends.inc"
#include "pages.inc"
#include "notice.inc"

// ---- where everything is ----

#define GAP 9.f
static float list_wide(void) { return plain_page ? FULLW : LW; }
static float tabs_low;                                       // where the pages of the group end
static struct { float x, y, w, h; int page; } tabs[16];
static int tab_n;
static void lay_tabs(void)
{
    int g = group_of(page);
    float x = LX - 6, y = TOP + 18;
    tab_n = 0;
    if (first_of[g + 1] - first_of[g] < 2) { tabs_low = y; return; }      // one page: nothing to choose
    for (int p = first_of[g]; p < first_of[g + 1] && tab_n < 16; p++) {
        float w = board_wide(titles[p], 31, F_BOLD) + 40;
        if (x + w > RX + RW + 6) { x = LX - 6; y += 62; }
        tabs[tab_n].x = x; tabs[tab_n].y = y; tabs[tab_n].w = w; tabs[tab_n].h = 56; tabs[tab_n++].page = p;
        x += w + 8;
    }
    tabs_low = y + 56 + 18;
}

#define SIDE_PIC 190.f
static void lay_right(void)
{
    float wide = RW - 28, off = RX + 14 - LX, high = 0;
    float y = tabs_low + 14 + SIDE_PIC + 82 + board_words(0, 0, RW - 52, 26, 34, F_TEXT, 0, about_text ? pool + about_text : "", 0) + 14;
    int col = 0, line = RIGHT_LINE - 1, across = 0;
    for (int i = 0; i < item_n; i++) {
        Thing *t = &things[i];
        if (!t->right) continue;
        int free_ = t->kind <= K_KEY;
        if (!free_ || t->across != across || col >= across) { if (col) y += high + 7; col = 0; high = 0; across = free_ ? t->across : 0; if (free_) line++; }
        if (free_) {
            float w = (wide - 7 * (t->across - 1)) / t->across;
            t->x = off + (w + 7) * col; t->y = y; t->w = w; t->line = (short)line;
            if (t->h < 1) t->h = 62;
            if (t->h > high) high = t->h;
            col++;
            continue;
        }
        t->x = off; t->y = y; t->w = wide; t->line = -1;
        t->h = t->kind == K_HEAD ? 44 : t->kind == K_TEXT ? board_words(0, 0, wide - 20, 27, 36, F_TEXT, 0, pool + t->name, 0) + 4 : 40;
        y += t->h + 4;
    }
}
static void lay_out(void)
{
    if (beside_) lay_right();
    float y = 0, wide = list_wide(), high = 0;
    int col = 0, line = -1, across = 0;
    for (int i = 0; i < item_n; i++) {
        Thing *t = &things[i];
        if (t->right) continue;
        int free_ = t->kind <= K_KEY;
        if (!free_ || t->across != across || col >= across) { if (col) y += high + GAP; col = 0; high = 0; across = free_ ? t->across : 0; if (free_) line++; }
        if (free_) {
            float w = (wide - GAP * (t->across - 1)) / t->across;
            t->x = (w + GAP) * col; t->y = y; t->w = w; t->line = (short)line;
            if (t->h < 1) t->h = t->sub ? 98 : 74;
            if (t->h > high) high = t->h;
            col++;
            continue;
        }
        t->x = 0; t->y = y; t->w = wide; t->line = -1;
        if (t->kind == K_HEAD) { if (i) { y += 16; t->y = y; } t->h = 46; }
        else if (t->kind == K_TEXT) t->h = board_words(0, 0, wide - 20, 27, 36, F_TEXT, 0, pool + t->name, 0) + 4;
        else if (t->kind == K_FACT) t->h = t->part >= 0 ? 52 : 40;
        y += t->h + (t->kind == K_FACT ? 4 : GAP);
    }
    if (col) y += high;
    all_high = y;
}
static float see_top(void) { return tabs_low; }
static float see_high(void) { return LOW - tabs_low; }
static void keep_in(void) { float most = all_high - see_high(); if (most < 0) most = 0; if (scroll_to > most) scroll_to = most; if (scroll_to < 0) scroll_to = 0; if (scroll > most) scroll = most; if (scroll < 0) scroll = 0; }
/// The thing you are on is in sight, with what stands above it.
static void show_row(void)
{
    if (row < 0 || row >= focus_n || things[focus[row]].right) return;
    const Thing *t = &things[focus[row]];
    float top = t->y, low = t->y + t->h;
    int i = focus[row];
    while (i > 0 && (things[i - 1].kind > K_KEY || things[i - 1].line == t->line)) { i--; if (things[i].y < top) top = things[i].y; }
    if (low - top > see_high() * .7f) top = t->y;
    if (top - 12 < scroll_to) scroll_to = top - 12;
    if (low + 12 > scroll_to + see_high()) scroll_to = low + 12 - see_high();
    keep_in();
}

// ---- drawing ----

static const char *word(int at) { return at > 0 ? pool + at : ""; }
static void coins_right(float right, float mid, float size, int coins, uint32_t c)
{
    board_pic(P_COIN, right - size * 1.15f, mid - size * .575f, size * 1.15f, size * 1.15f, 0xFFFFFFFF);
    board_right(right - size * 1.35f, mid + size * .35f, size, F_BOLD, c, num(coins));
}
static void bar(float x, float y, float w, float h, float p, uint32_t back, uint32_t c)
{
    board_box(x, y, w, h, h / 2, back);
    if (p > 0) board_box(x, y, fmaxf(h, w * clamp01(p)), h, h / 2, c);
}
static void toggle(float right, float mid, int on, int lit)
{
    float w = 112, h = 48, x = right - w, y = mid - h / 2;
    board_box(x, y, w, h, h / 2, on ? 0x5DA648FF : lit ? 0xB9AE8CFF : 0x3B4F45FF);
    board_box(on ? x + w - h + 5 : x + 5, y + 5, h - 10, h - 10, (h - 10) / 2, on ? 0xFFFFFFFF : lit ? 0xF6EFDCFF : 0xB8C4B6FF);
    board_mid(on ? x + (w - h) / 2 + 8 : x + h + (w - h) / 2 - 8, mid + 9, 26, F_BOLD, on ? 0xFFFFFFFF : lit ? INK2 : 0xC3CEC0FF, on ? "On" : "Off");
}
/// What stands at the right end of a row, or on a tile: a switch, a price, that it is yours. Returns where it starts.
static float ending(const Thing *t, float right, float mid, float size, int lit)
{
    if (t->sw) { toggle(right, mid, t->sw == 2, lit); return right - 124; }
    if (t->state == S_PRICE) { coins_right(right, mid, size, t->cost, lit ? 0x7A4E06FF : BRASS); return right - size * 1.6f - board_wide(num(t->cost), size, F_BOLD); }
    if (t->state == S_ON) { board_box(right - 40, mid - 20, 40, 40, 20, 0x5DA648FF); board_pic(P_I_CHECK, right - 32, mid - 12, 24, 24, 0xFFFFFFFF); right -= 52; }
    const char *s = t->value ? word(t->value) : t->state == S_MINE ? "Yours" : t->state == S_ON ? "On" : "";
    if (!*s) return right;
    uint32_t c = lit ? INK : t->state == S_ON ? GREEN_ : t->state == S_MINE || t->state == S_NOT ? QUIET : BRASS;
    return board_right(right, mid + size * .35f, size, F_TEXT, c, s) - 14;
}

static void draw_item(int i, float y0)
{
    Thing *t = &things[i];
    float x = LX + t->x, y = y0 + t->y, w = t->w, h = t->h, mid = y + h / 2;
    if (y > LOW || y + h < see_top()) return;
    int lit = !on_bar && row < focus_n && focus[row] == i, ask = sure >= 0 && focus[sure] == i && t->again;
    const char *name = ask ? word(t->again) : word(t->name);
    uint32_t c = lit ? INK : PAPER, quiet = lit ? INK2 : QUIET;
    switch (t->kind) {
    case K_HEAD: board_text(x + 4, y + 36, 45, F_HEAD, PAPER, name); return;
    case K_TEXT: board_words(x + 6, y + 2, w - 20, 27, 36, F_TEXT, QUIET, name, 1); return;
    case K_FACT:
        board_text(x + 6, y + 30, 30, F_TEXT, PAPER, name);
        board_right(x + w - 10, y + 30, 30, F_BOLD, BRASS, word(t->value));
        if (t->part >= 0) bar(x + 6, y + 41, w - 16, 7, t->part, CARD, t->part >= 1 ? GREEN_ : BRASS);
        return;
    case K_KEY:
        board_box(x, y, w, h, 12, lit ? SHEET : CARD);
        if (t->pic >= 0) board_pic(t->pic, x + w / 2 - 20, mid - 20, 40, 40, c); else board_mid(x + w / 2, mid + 14, 40, F_BOLD, c, name);
        return;
    }
    uint32_t back = ask ? 0xB5452FFF : lit ? SHEET : t->loud ? 0x2F5A3DFF : t->kind == K_TILE ? TILE : CARD;
    if (ask) { c = PAPER; quiet = PAPER; lit = 0; }
    board_plain(lit || ask);
    if (t->kind == K_ROW) {
        float left = x + 24, right = x + w - 22;
        board_box(x, y, w, h, 13, back);
        if (t->pic >= 0) {
            int icon = t->pic >= P_I_FIRST && t->pic <= P_I_LAST;
            float s = icon ? 40 : h - 14;
            board_pic(t->pic, x + 14 + (icon ? 6 : 0), mid - s / 2, s, s, icon ? lit ? INK : t->tint ? t->tint : BRASS : 0xFFFFFFFF);
            left = x + 14 + (icon ? 6 : 0) + s + 18;
        } else if (t->tint) { board_box(x + 18, mid - 19, 38, 38, 10, t->tint); left = x + 72; }
        right = ending(t, right, mid, 33, lit);
        float size = board_fit(name, 35, t->loud ? F_BOLD : F_TEXT, right - left);
        if (t->sub) { board_text(left, y + 42, size, F_TEXT, c, name); board_text(left, y + 78, board_fit(word(t->sub), 26, F_TEXT, right - left), F_TEXT, quiet, word(t->sub)); }
        else board_text(left, mid + size * .35f, size, t->loud ? F_BOLD : F_TEXT, c, name);
        if (t->part >= 0) bar(x + 14, y + h - 9, w - 28, 5, t->part, lit ? 0xC9BC95FF : 0x16231EFF, t->part >= 1 ? GREEN_ : lit ? 0x9A6A12FF : BRASS);
    } else {
        int icon = t->pic >= P_I_FIRST && t->pic <= P_I_LAST, wide_ = t->pic >= P_MAP_FIRST && t->pic <= P_MAP_LAST, blade = t->pic >= P_BLADE_FIRST && t->pic <= P_BLADE_LAST, boss = t->pic >= P_BOSS_FIRST && t->pic <= P_BOSS_LAST, cape = (t->pic >= P_CAPE_FIRST && t->pic <= P_CAPE_LAST) || (t->pic >= P_SKIN_FIRST && t->pic <= P_SKIN_LAST);
        int has = t->sw || t->state || t->value;
        float under = has ? 84 : 48, pic = h - under - 8;
        board_box(x, y, w, h, 16, back);
        if (wide_ || cape) board_fill(t->pic, x + 8, y + 8, w - 16, pic, 0xFFFFFFFF);
        else {
            board_box(x + 8, y + 8, w - 16, pic, 10, lit ? 0xD9C99CFF : boss ? 0x4A6B5CFF : 0x38544AFF);
            if (blade) board_turned(t->pic, x + w / 2, y + 8 + pic / 2, fminf(w - 26, pic * 2.f), 24, 0xFFFFFFFF);
            else if (icon) { float s = fminf(72, pic - 16); board_pic(t->pic, x + w / 2 - s / 2, y + 8 + pic / 2 - s / 2, s, s, lit ? INK : t->tint ? t->tint : BRASS); }
            else if (t->pic >= 0) board_pic(t->pic, x + 8, y + 8 + (boss ? 6 : 4), w - 16, pic - (boss ? 6 : 8), 0xFFFFFFFF);
            else if (t->tint) board_box(x + w / 2 - pic * .3f, y + 8 + pic * .2f, pic * .6f, pic * .6f, 14, t->tint);
            else { char one[2] = { *name == '-' ? name[1] : *name, 0 }; board_mid(x + w / 2, y + 8 + pic / 2 + 22, 66, F_HEAD, lit ? INK2 : BRASS, one); }
        }
        if (t->state == S_ON) { board_box(x + w - 48, y + 14, 34, 34, 17, 0x5DA648FF); board_pic(P_I_CHECK, x + w - 41, y + 21, 20, 20, 0xFFFFFFFF); }
        float size = board_fit(name, 28, F_TEXT, w - 16), ny = y + h - under + 32;
        board_mid(x + w / 2, ny, size, F_TEXT, c, name);
        if (t->sw) toggle(x + w / 2 + 56, ny + 32, t->sw == 2, lit);
        else if (t->state == S_PRICE) { float n = board_wide(num(t->cost), 27, F_BOLD) + 38; coins_right(x + w / 2 + n / 2, ny + 27, 27, t->cost, lit ? 0x7A4E06FF : BRASS); }
        else if (has) { const char *s = t->value ? word(t->value) : t->state == S_ON ? "On" : "Yours"; board_mid(x + w / 2, ny + 36, board_fit(s, 26, F_TEXT, w - 16), F_TEXT, lit ? INK2 : t->state == S_ON ? GREEN_ : QUIET, s); }
        if (t->part >= 0) bar(x + 14, y + h - 9, w - 28, 5, t->part, lit ? 0xC9BC95FF : 0x16231EFF, t->part >= 1 ? GREEN_ : BRASS);
    }
    board_plain(0);
}

/// The right side when there is something to press on it: the picture and the name of what it is about, and its things below.
static void draw_right(void)
{
    float x = RX, w = RW, y = tabs_low;
    board_box(x, y, w, LOW - y, 20, DEEP);
    y += 14;
    board_box(x + 14, y, w - 28, SIDE_PIC, 14, 0x3A564AFF);
    board_glow(x + w / 2 - 270, y + 6, 540, SIDE_PIC - 12, 0x8FB39BA0);
    if (about_pic >= 0) board_pic(about_pic, x + 14, y + 6, w - 28, SIDE_PIC - 6, 0xFFFFFFFF);
    y += SIDE_PIC;
    board_plain(1);
    board_text(x + 26, y + 62, board_fit(word(about_title), 54, F_HEAD, w - 52), F_HEAD, PAPER, word(about_title));
    board_plain(0);
    board_clip(tabs_low, LOW);
    board_words(x + 26, y + 82, w - 52, 26, 34, F_TEXT, 0xD5DCCBFF, word(about_text), 1);
    for (int i = 0; i < item_n; i++) if (things[i].right) draw_item(i, 0);
    board_clip(-1e9f, 1e9f);
}

/// The right side: what the thing you are on is, what it costs, and what a press does.
static void draw_side(void)
{
    const Thing *t = !on_bar && row >= 0 && row < focus_n ? &things[focus[row]] : 0;
    float x = RX, y = tabs_low, w = RW, low = LOW, in = x + 26, iw = w - 52;
    board_box(x, y, w, low - y, 20, DEEP);
    int own = t && (t->tip || t->state || t->pic > P_I_LAST), pic = own ? t->pic : about_pic;      // it explains itself, or the page is explained
    const char *title = word(own ? t->title ? t->title : t->name : about_title), *text = word(own ? t->tip : about_text);
    int icon = pic >= P_I_FIRST && pic <= P_I_LAST, big = pic >= 0 && !icon, wide_ = pic >= P_MAP_FIRST && pic <= P_MAP_LAST, blade = pic >= P_BLADE_FIRST && pic <= P_BLADE_LAST, skin = pic >= P_SKIN_FIRST && pic <= P_SKIN_LAST;
    y += 14;
    if (own && pic < 0 && t->tint && t->kind == K_TILE) { board_box(x + 14, y, w - 28, 160, 14, t->tint); y += 160; }
    if (big) {
        int cape = pic >= P_CAPE_FIRST && pic <= P_CAPE_LAST;
        float ph = wide_ ? (w - 28) * 9 / 16 : cape ? 360 : low - y > 800 ? 320 : 290;
        if (!wide_) ph = fmaxf(150, fminf(ph, low - (t && !t->still ? 76 : 14) - y - 92 - board_words(0, 0, iw, 28, 37, F_TEXT, 0, text, 0)));      // a long text gets the room of the picture
        if (wide_) board_fill(pic, x + 14, y, w - 28, ph, 0xFFFFFFFF);
        else {
            board_box(x + 14, y, w - 28, ph, 14, 0x3A564AFF);
            board_glow(x + w / 2 - 270, y + 6, 540, ph - 12, 0x8FB39BA0);
            if (blade) board_turned(pic, x + w / 2, y + ph / 2, w * .78f, 18, 0xFFFFFFFF);
            else if (skin) board_pic(pic, x + 14, y + 40, w - 28, ph - 80, 0xFFFFFFFF);
            else board_pic(pic, x + 14, y + 8, w - 28, ph - 8, 0xFFFFFFFF);
        }
        y += ph;
    }
    board_plain(1);
    float left = in;
    if (icon) { board_pic(pic, in, y + 22, 50, 50, own && t->tint ? t->tint : BRASS); left = in + 66; }
    float size = board_fit(title, 58, F_HEAD, x + w - 26 - left);
    board_text(left, y + 64, size, F_HEAD, PAPER, title);
    board_plain(0);
    y += 92;
    if (own) {
        if (t->state == S_PRICE) {
            float n = board_wide(num(t->cost), 36, F_BOLD);
            int have = pr_get("coins");
            coins_right(in + n + 50, y + 16, 36, t->cost, BRASS);
            char s[60];
            if (have < t->cost) snprintf(s, sizeof s, "%s more to go", num(t->cost - have)); else snprintf(s, sizeof s, "you have %s", num(have));
            board_text(in + n + 68, y + 28, 27, F_TEXT, have < t->cost ? RED_ : QUIET, s);
            y += 50;
        } else if ((t->state == S_ON || t->state == S_MINE) && strcmp(word(t->value), " ")) { board_text(in, y + 26, 30, F_BOLD, t->state == S_ON ? GREEN_ : QUIET, t->value ? word(t->value) : t->state == S_ON ? "On" : "Yours"); y += 48; }
        if (t->part >= 0) { bar(in, y + 4, iw, 14, t->part, CARD, t->part >= 1 ? GREEN_ : BRASS); y += 36; }
    }
    if (page == HOME && !own) y = home_side(in, y, iw);
    board_clip(tabs_low, low - (t && !t->still ? 76 : 14));
    float room = low - (t && !t->still ? 76 : 14) - y, letters = 28;      // and if that is not enough, smaller letters
    while (letters > 23 && board_words(0, 0, iw, letters, letters * 37 / 28, F_TEXT, 0, text, 0) > room) letters--;
    board_words(in, y, iw, letters, letters * 37 / 28, F_TEXT, 0xD5DCCBFF, text, 1);
    board_clip(tabs_low, low);
    if (t && !t->still) {
        const char *d = t->does ? word(t->does) : t->again ? "Press twice" : t->sw ? t->sw == 2 ? "Press to switch it off" : "Press to switch it on" : t->state == S_PRICE ? "Press to buy it" : t->state == S_ON ? "Press to take it off" : t->state == S_MINE ? "Press to use it" : "Press to do it";
        board_box(x + 14, low - 66, w - 28, 52, 12, 0x1B2B24FF);
        board_pic(P_I_HAND, in - 2, low - 55, 28, 30, BRASS);
        board_text(in + 40, low - 31, board_fit(d, 28, F_TEXT, iw - 44), F_TEXT, PAPER, d);
    }
    board_clip(-1e9f, 1e9f);
}

static int over_group = -1, over_tab = -1, over_close, over_arrow;      // what the pointer is on, besides the things of the page
static void draw(void)
{
    char s[200];
    int g = group_of(page);
    // what is on the page
    item_n = focus_n = tile_across = tile_kind = plain_page = beside_ = about_title = about_text = 0;
    tile_high = 0;
    about_pic = -1;
    pool_n = 1;
    pages[page]();
    if (row >= focus_n) row = focus_n ? focus_n - 1 : 0;
    if (sure >= focus_n || sure != row) sure = -1;
    lay_tabs();
    lay_out();
    keep_in();

    board_dye(pr_get("set_dye"), pr_get("set_shine"));
    board_start();
    board_shade(20, 30, WIDE - 40, HIGH - 40, 120, 0x00000090);
    board_box(0, 0, WIDE, HIGH, 34, 0x6B4F2CFF);             // the strap around it
    board_box(5, 5, WIDE - 10, HIGH - 10, 30, DEEP);
    board_box(SIDE, TOP, WIDE - SIDE - 5, HIGH - TOP - 5, 28, CLOTH);
    board_box(SIDE, TOP, 60, 60, 0, CLOTH);
    board_box(WIDE - 65, TOP, 60, 60, 0, CLOTH);
    board_box(SIDE, HIGH - 65, 60, 60, 0, CLOTH);
    // the strip at the top: whose menu it is, your level, your coins
    board_pic(P_I_PAW, 30, 28, 56, 56, BRASS);
    float x = board_text(104, 77, 56, F_HEAD, PAPER, "DoggoLeveling") + 14;
    board_text(x, 77, 26, F_TEXT, QUIET, MOD_VERSION);
    int l = pr_level(), from = pr_from(l), to = pr_from(l + 1), xp = pr_get("xp"), stars = prestige();
    x = 640;
    snprintf(s, sizeof s, "Level %d", l);
    float e = board_text(x, 58, 34, F_BOLD, PAPER, s) + 14;
    board_text(e, 58, 28, F_TEXT, QUIET, pr_title());
    for (int i = 0; i < stars && i < 10; i++) board_pic(P_I_STAR, x + 420 + i * -26, 33, 22, 22, PURPLE);
    bar(x, 76, 440, 14, to > from ? (xp - from) / (float)(to - from) : 1, 0x2A3E35FF, BLUE_);
    snprintf(s, sizeof s, "%s of %s XP", num(xp - from), num(to - from));
    board_text(x + 456, 91, 25, F_TEXT, QUIET, s);
    coins_right(WIDE - 142, 59, 42, pr_get("coins"), BRASS);
    board_box(WIDE - 104, 23, 74, 72, 16, over_close ? SHEET : 0x2A3E35FF);
    board_pic(P_I_CLOSE, WIDE - 84, 42, 34, 34, over_close ? INK : PAPER);
    // the groups
    for (int i = 0; i < GROUPS; i++) {
        float y = TOP + 16 + i * 106;
        int here = i == g, lit = over_group == i || (on_bar && here), news = group_pics[i] == P_I_SETTINGS && update_asks();
        if (lit) board_box(16, y, SIDE - 32, 94, 16, SHEET); else if (here) { board_box(16, y, SIDE - 16 + 20, 94, 16, CLOTH); board_box(16, y + 14, 7, 66, 3, BRASS); }
        board_pic(group_pics[i], 44, y + 25, 44, 44, lit ? INK : here ? BRASS : 0x8FA294FF);
        board_text(108, y + 59, 36, here ? F_BOLD : F_TEXT, lit ? INK : here ? PAPER : 0xC2CDBFFF, group_names[i]);
        if (news) board_box(82, y + 16, 20, 20, 10, RED_);
    }
    snprintf(s, sizeof s, "%s", in_room ? am_host ? "You are the host" : "In a server" : "Playing alone");
    board_mid(SIDE / 2, HIGH - 34, 25, F_TEXT, 0x8FA294FF, s);
    // the pages of the group
    for (int i = 0; i < tab_n; i++) {
        int here = tabs[i].page == page, lit = over_tab == i;
        if (lit) board_box(tabs[i].x, tabs[i].y, tabs[i].w, tabs[i].h, 12, SHEET); else if (here) board_box(tabs[i].x, tabs[i].y, tabs[i].w, tabs[i].h, 12, 0x31493EFF);
        board_mid(tabs[i].x + tabs[i].w / 2, tabs[i].y + 39, 31, here ? F_BOLD : F_TEXT, lit ? INK : here ? PAPER : QUIET, titles[tabs[i].page]);
        if (here && !lit) board_box(tabs[i].x + 20, tabs[i].y + 50, tabs[i].w - 40, 4, 2, BRASS);
    }
    // the page
    board_clip(tabs_low, LOW);
    for (int i = 0; i < item_n; i++) if (!things[i].right) draw_item(i, tabs_low - scroll);
    board_clip(-1e9f, 1e9f);
    if (all_high > see_high() + 1) {                         // more than fits: how far down you are, and two arrows
        float bx = LX + list_wide() + 11, by = tabs_low + 40, bh = see_high() - 80, k = see_high() / all_high;
        if (plain_page) bx = RX + RW + 4;
        board_box(bx, by, 9, bh, 4, DEEP);
        board_box(bx, by + bh * scroll / all_high, 9, bh * k, 4, 0x6F877AFF);
        board_pic(P_I_UP, bx - 9, tabs_low + 4, 27, 27, over_arrow == 1 ? SHEET : scroll > 1 ? BRASS : 0x4A5F54FF);
        board_pic(P_I_DOWN, bx - 9, LOW - 31, 27, 27, over_arrow == 2 ? SHEET : scroll < all_high - see_high() - 1 ? BRASS : 0x4A5F54FF);
    }
    if (beside_) draw_right(); else if (!plain_page) draw_side();
    // the line at the bottom: a message, or what the buttons do
    float fy = HIGH - 30;
    if (now_s() < note_until) { board_pic(P_I_BELL, LX, fy - 27, 32, 32, BRASS); board_text(LX + 46, fy, board_fit(note_text, 32, F_BOLD, WIDE - LX - 80), F_BOLD, BRASS, note_text); }
    else {
        int how = config_buttons();
        const char *close_ = how == 2 ? "Hold Y" : how == 3 ? "Both sticks in" : "Hold X", *k[][2] = { { "Trigger", "press" }, { "Left stick", "move, turn pages" }, { "X", "press" }, { "Right stick", "scroll" }, { how == 2 ? 0 : "Y", "the groups on the left" }, { close_, "close" } },
            *const d[][2] = { { "Point and pull the trigger", "press" }, { "Hold it on an arrow", "scroll" }, { "X", "press" }, { 0, 0 }, { how == 2 ? 0 : "Y", "next page" }, { close_, "close" } };      // the sticks do nothing
        float hx = LX;
        if (drift()) memcpy(k, d, sizeof k);
        for (unsigned i = 0; i < sizeof k / sizeof *k; i++) { if (!k[i][0]) continue; hx = board_text(hx, fy, 26, F_BOLD, 0xC9D2C4FF, k[i][0]) + 9; hx = board_text(hx, fy, 26, F_TEXT, 0x8FA294FF, k[i][1]) + 30; }
    }
    board_show(&board, "DoggoLeveling", WIDE, HIGH, 500, 0);
}

// ---- moving around ----

static void press(void)
{
    if (on_bar || row < 0 || row >= focus_n) return;         // nothing to press there
    const Thing t = things[focus[row]];
    if (t.again && sure != row) { sure = row; next_draw = 0; return; }
    sure = -1;
    if (t.press) t.press(); else if (t.press_n) t.press_n(t.arg);
    next_draw = 0;
}

/// Pushing the stick counts once, and again and again while you keep it there.
static int pushed(int i, int b, double now)
{
    if (!button(b)) { held_since[i] = 0; return 0; }
    if (held_since[i] == 0) { held_since[i] = now + .35; return 1; }
    if (now < held_since[i]) return 0;
    held_since[i] = now + .09;
    return 1;
}

/// Up and down go to the next line, to what is closest there. Left and right go to the neighbour; 0 = there is none.
static int step_line(int way)
{
    if (!focus_n) return 0;
    const Thing *me = &things[focus[row]];
    if (!me->right) list_row = row;
    int want = me->line + way, best = -1;
    float mid = me->x + me->w / 2, far = 1e9f;
    if (want < 0) return 0;
    for (int i = 0; i < focus_n; i++) { const Thing *t = &things[focus[i]]; float d = fabsf(t->x + t->w / 2 - mid); if (t->line == want && d < far) { far = d; best = i; } }
    if (best < 0 && me->right) return 1;                     // the right side ends here
    if (best < 0) best = way > 0 ? 0 : focus_n - 1;          // down from the last line: the first
    row = best;
    return 1;
}
static int step_side(int way)
{
    int to = row + way;
    if (beside_ && focus_n) {                                // from the list to the right side and back
        int there = things[focus[row]].right, first = 0, same = to >= 0 && to < focus_n && things[focus[to]].line == things[focus[row]].line;
        while (first < focus_n && !things[focus[first]].right) first++;
        if (!same && !there && way > 0 && first < focus_n) { list_row = row; row = first; return 1; }
        if (!same && there && way < 0) { row = list_row < first ? list_row : first ? first - 1 : 0; return 1; }
    }
    if (!focus_n || to < 0 || to >= focus_n || things[focus[to]].line != things[focus[row]].line) return 0;
    row = to;
    return 1;
}
static void turn_to(int p) { last_row[page] = row; page = p; row = last_row[page]; scroll = scroll_to = 0; sure = -1; next_draw = -1; }

// ---- the pointer ----

static void pointer_away(void)
{
    void *a = il2_held(h_beam), *b = il2_held(cursor.go);
    if (il2_alive(a)) game_destroy(a);
    il2_drop(h_beam);
    h_beam = 0;
    if (il2_alive(b)) board_gone(&cursor);
    pointing = 0;
    if (over_group >= 0 || over_tab >= 0 || over_close || over_arrow) next_draw = 0;
    over_group = over_tab = -1; over_close = over_arrow = 0;
}
/// The trigger was pulled for one of our boards: no hook and no flare flies until it is let go.
int menu_pulled(void)
{
    static int held;
    int pull = button(0x2000) || button(0x200000);
    if (!pull) held = 0; else if (pointing && now_s() - pointed_at < .1 && !il2_sbool(s_lhook) && !il2_sbool(s_rhook)) held = 1;
    return held;
}

static uint32_t beam(void)
{
    static uint32_t h_mesh, h_mat;                           // made once
    if (!models_ready()) return 0;
    void *mesh = il2_held(h_mesh), *mat = il2_held(h_mat);
    if (!il2_alive(mesh) || !il2_alive(mat)) {
        uint32_t colour = 0xE3B450;
        mesh_start();
        mesh_box((V3){ 0, 0, .5f }, (V3){ .0014f, .0014f, .5f }, qturn(0, 0, 0), 0, 1);
        il2_drop(h_mesh); il2_drop(h_mat);
        mesh = mesh_done();
        h_mesh = mesh ? il2_hold(mesh) : 0;
        mat = mesh ? material_of(&colour, 1, 0) : 0;
        h_mat = mat ? il2_hold(mat) : 0;
    }
    return mat ? il2_hold(thing("DoggoLeveling_Pointer", 0, (V3){ 0, 0, 0 }, il2_held(h_mesh), mat)) : 0;
}

static int aim_pull;                                          // the trigger of the hand that points is pulled
static int inside_(float x, float y, float bx, float by, float w, float h) { return x >= bx && x < bx + w && y >= by && y < by + h; }
/// A beam from your hand to a board, and a dot where it meets it. x, y: there, in millimetres. 0 = the hand points somewhere else.
static int aim(Board *to, float scale, float *x, float *y, int *click)
{
    static int hand = 1, was[2];
    int pull[2] = { button(0x2000), button(0x200000) };
    *click = 0;
    for (int i = 0; i < 2; i++) { if (pull[i] && !was[i]) { *click = hand == i; hand = i; } was[i] = pull[i]; }      // the other hand: first it takes the beam
    aim_pull = pull[hand];
    void *tr = go_transform(il2_held(to->go)), *r = tr ? il2_call(m_get_rot, tr, 0) : 0;
    V3 at;
    Q4 turn;
    if (!r || !hand_at(hand, &at, &turn)) { pointer_away(); return 0; }
    Q4 q = UNBOX(r, Q4), back = { -q.x, -q.y, -q.z, q.w };
    V3 mid = game_pos(tr), way = qrot(turn, (V3){ 0, 0, 1 }), o = qrot(back, vsub(at, mid)), d = qrot(back, way);
    float t = d.z > .05f ? -o.z / d.z : -1;
    *x = (o.x + d.x * t) / scale * 1000 + to->w / 2;
    *y = to->h / 2 - (o.y + d.y * t) / scale * 1000;
    if (t < 0 || t > 6 || *x < -20 || *y < -20 || *x > to->w + 20 || *y > to->h + 20) { pointer_away(); return 0; }
    pointing = 1; pointed_at = now_s();
    int fresh = !il2_alive(il2_held(h_beam));
    if (fresh) { il2_drop(h_beam); h_beam = beam(); }
    void *b = go_transform(il2_held(h_beam));
    if (fresh && b) { void *space = il2_call(m_parent, tr, 0); unsigned char yes = 1; void *pa[] = { space, &yes }; if (il2_alive(space)) il2_call(m_set_parent, b, pa); }      // a part of what you move with, like the board: it does not lag behind while you move
    if (b) { game_place(b, at, turn); game_scale(b, (V3){ 1, 1, t }); }
    if (!board_there(&cursor)) {
        board_start();
        board_box(0, 0, 26, 26, 13, 0x1A241FFF);
        board_box(4, 4, 18, 18, 9, BRASS);
        board_show(&cursor, "DoggoLeveling_Pointer", 26, 26, 520, 0);
        void *fresh_dot = go_transform(il2_held(cursor.go)), *space = il2_call(m_parent, tr, 0); unsigned char yes = 1; void *pa[] = { space, &yes };
        if (fresh_dot && il2_alive(space)) il2_call(m_set_parent, fresh_dot, pa);
    }
    void *dot = go_transform(il2_held(cursor.go));
    if (dot) { game_place(dot, vadd(at, vmul(way, t - .004f)), q); game_scale(dot, (V3){ scale, scale, scale }); }
    return 1;
}

/// What the beam is on lights up, and the trigger presses it. An arrow scrolls on as long as the trigger is held. Without the sticks X does the same as the trigger: tap goes to 0 when it was for something besides the page.
static void pointer(double now, float dt, int *tap)
{
    static float last_x, last_y;
    static double roll_from;
    float x, y;
    int click;
    if (!aim(&board, scale_, &x, &y, &click)) return;
    int moved = click || drift() || fabsf(x - last_x) + fabsf(y - last_y) > 12, og = -1, ot = -1, oc, oa = 0;      // the hand rests: then the stick decides
    if (moved) { last_x = x; last_y = y; }
    oc = inside_(x, y, WIDE - 112, 14, 100, 92);
    if (x < SIDE && y > TOP + 10) { int i = (int)((y - TOP - 16) / 106); if (i >= 0 && i < GROUPS) og = i; }
    for (int i = 0; i < tab_n; i++) if (inside_(x, y, tabs[i].x - 4, tabs[i].y - 3, tabs[i].w + 8, tabs[i].h + 6)) ot = i;
    if (all_high > see_high() + 1) { float bx = plain_page ? RX + RW + 4 : LX + list_wide() + 11; if (x > bx - 22 && x < bx + 34) oa = inside_(x, y, bx - 22, tabs_low - 10, 56, 90) ? 1 : inside_(x, y, bx - 22, LOW - 80, 56, 96) ? 2 : 0; }
    if (og != over_group || ot != over_tab || oc != over_close || oa != over_arrow) { if (next_draw > 0) next_draw = 0; over_group = og; over_tab = ot; over_close = oc; over_arrow = oa; }
    if (!aim_pull || !oa) roll_from = 0; else if (roll_from && now > roll_from) { scroll_to += (oa == 1 ? -1 : 1) * dt * 1900; keep_in(); }
    if (*tap && drift() && (oc || og >= 0 || ot >= 0 || oa)) click = 1, *tap = 0;
    if (click && (oc || og >= 0 || ot >= 0 || oa)) {
        sfx_me("beep", .2f);
        if (oc) { close_menu(); return; }
        if (oa) { scroll_to += (oa == 1 ? -1 : 1) * see_high() * .75f; keep_in(); roll_from = now + .4; return; }
        on_bar = 0;
        turn_to(og >= 0 ? group_page(og, page) : tabs[ot].page);
        return;
    }
    if (!moved || oc || og >= 0 || ot >= 0 || oa || y < tabs_low || y > LOW) return;
    for (int i = 0; i < focus_n; i++) {
        const Thing *it = &things[focus[i]];
        if (!inside_(x, it->right ? y : y + scroll - tabs_low, LX + it->x - 4, it->y - 4, it->w + 8, it->h + 8)) continue;
        if (i != row || on_bar) { row = i; on_bar = 0; next_draw = 0; }
        if (click) { sfx_me("beep", .2f); press(); }
        return;
    }
}

#include "news.inc"

void menu_tick(void)
{
    if (!ready) return;
    double now = now_s();
    static int x_was, seen;
    static double held, was;
    float dt = (float)(now - was);
    was = now;
    int how = config_buttons(), x = button(X_BUTTON), tap = 0, sticks = how != 1 && how != 2 && button(STICK) && button(RSTICK);
    int want = sticks || (how == 2 ? button(Y_BUTTON) : how != 3 && x);
    if (x && !seen) { seen = 1; say("the X button works"); }
    if (!want) { if (x_was && !x && held >= 0 && held < 1e17) tap = 1; held = 0; }
    else if (held == 0) held = now;
    else if (held > 0 && held < 1e17 && now - held >= HOLD) {
        held = 1e18;                                             // done with this press
        if (open) close_menu(); else if (news_must()) sfx_me("pop", .3f); else { news_away(); open_menu(); }
    }
    if ((how == 2 || how == 3) && x_was && !x) tap = 1;
    x_was = x;
    news_tick(now, tap);
    menu_pulled();                                               // it has to see when the trigger is let go
    if (config_open) { config_open = 0; if (!open && !news_must()) open_menu(); }   // from the loader's own menu
    if (!open) return;
    if (!board_there(&board) || game_menu()) { close_menu(); return; }      // another level was loaded, or the menu of the game was opened

    int off = drift(), go = 0, step = 0, roll = 0;
    no_turning(off);
    run_out(dt);
    if (off) on_bar = 0; else { go = pushed(1, RIGHT, now) - pushed(0, LEFT, now); step = pushed(3, DOWN, now) - pushed(2, UP, now); roll = pushed(5, RDOWN, now) - pushed(4, RUP, now); }
    static int y_was;
    int y = how != 2 && button(Y_BUTTON), top = y && !y_was;
    y_was = y;
    if (go || step || top) { sure = -1; next_draw = next_draw < 0 ? -1 : 0; sfx_me("pop", .12f); }
    if (top && off) turn_to((page + 1) % PAGES);                 // Y without the sticks: the next page
    else if (top) on_bar = !on_bar;                              // Y: to the groups and back
    else if (on_bar) {                                           // there up and down go to the next group, left and right back to the page
        if (step) turn_to(group_page((group_of(page) + step + GROUPS) % GROUPS, page));
        else if (go) on_bar = 0;
    }
    else if (step) { if (!step_line(step) && step < 0) on_bar = 1; show_row(); }
    else if (go && !step_side(go)) turn_to((page + go + PAGES) % PAGES);
    if (roll) { scroll_to += roll * 230; keep_in(); }
    if (next_draw < 0) { draw(); next_draw = now + .5; if (row) show_row(); scroll = scroll_to; }      // another page: at once, so that the pointer knows where things are
    pointer(now, dt, &tap);
    if (!open) return;
    if (tap && !on_bar) { sfx_me("beep", .2f); press(); if (!open) return; }
    last_in[group_of(page)] = page;
    if (page != CHAT) last_row[page] = row;
    if (fabsf(scroll_to - scroll) > .5f) { scroll += (scroll_to - scroll) * (1 - expf(-dt * 16)); if (fabsf(scroll_to - scroll) < 1) scroll = scroll_to; next_draw = next_draw < 0 ? -1 : 0; }
    if (now < next_draw) return;
    draw();
    next_draw = now + .5;
}
