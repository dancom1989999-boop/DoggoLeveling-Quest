#include "looks.h"
#include "ape.h"
#include "eren.h"
#include "maps.h"
#include "menu.h"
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
#include "titans.h"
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
#define HOLD .6                          // seconds

#define WIDE 2.f                         // metres: the whole board
#define HIGH 1.36f
#define SIDE .52f                        // the list of pages on the left
#define HEAD .25f                         // the strip at the top: coins, level and the groups
#define FOOT .09f                        // the strip at the bottom: what the buttons do
#define PANELS 5
#define MARKS 2                          // two that move: behind the line you are on, and behind the page in the list
#define TABS (GROUPS + 3)                // what the pointer can press besides the lines: the groups, Close, and up and down in long lists
#define CLOSE GROUPS
#define UP_ (GROUPS + 1)
#define DOWN_ (GROUPS + 2)
#define AWAY 1.7f

#define GOLD "#FFC83D"
#define GREEN "#7CE38B"
#define GREY "#9AA4B2"
#define BLUE "#6BC5FF"

// The pages, in groups. Left and right walk through all of them; on the top line they jump a whole group.
enum { HOME, PLAY, JOIN, GAME_SET, DUNGEON, ARENAS, RACES, BOSS, BOSS_MORE, TROPHIES, BETTER_BOSSES, LEVELS, FOREST, TRAINING, UTGARD, TOWN, CAVERN, SHOP, FIGHT_PERKS, REWARD_PERKS, PET_PAGE, BLADES, CLOAKS, CAPES, HANDLES, GRIPS, STYLE, PAINTGUNS, GEAR,
    QUEST_PAGE, AWARDS, STATS, FRIENDS, SETTINGS, UPDATES, CHAT, QUICK, PAGES };
static const char *const titles[PAGES] = { "Home", "All games", "Join a game", "Game settings", "Dungeon", "Places", "Races", "Bosses", "Boss options", "Trophies and times", "Better bosses", "Better levels", "Titan Forest", "Training", "Utgard", "Shiganshina", "Crystal Caverns", "Weapons", "Fight perks", "Reward perks",
    "Pets", "Blades", "Cloak shapes", "Cloak designs", "Handles", "Grips", "Style", "Paint guns", "Dungeon shop", "Quests and skills", "Awards", "Stats", "Clan and gifts", "Settings", "Updates", "Chat", "Quick messages" };
#define GROUPS 8
static const char *const group_names[GROUPS] = { "Home", "Play", "Bosses", "Maps", "Shop", "Me", "Settings", "Chat" };
static const int first_of[GROUPS + 1] = { HOME, PLAY, BOSS, LEVELS, SHOP, QUEST_PAGE, SETTINGS, CHAT, PAGES };
static int group_of(int p) { int g = 0; while (g < GROUPS - 1 && p >= first_of[g + 1]) g++; return g; }
static int last_in[GROUPS], last_row[PAGES];                 // the page you had open in each group, and the line you were on: going back is one press
/// To another group: the page you had there. To the group you are in: its first page.
static int group_page(int g, int now) { int p = last_in[g]; return g == group_of(now) || p < first_of[g] || p >= first_of[g + 1] ? first_of[g] : p; }
void menu_forget(void) { memset(last_in, 0, sizeof last_in); memset(last_row, 0, sizeof last_row); }
static int on_bar;                                           // the cursor is on the line with the groups

static void *k_go, *m_go, *m_add, *t_tmp, *m_tr_go, *m_tr, *m_parent, *m_set_parent, *m_pos, *m_set_pos, *m_forward, *m_set_rot;
static void *m_set_lpos, *m_set_scale, *m_cam, *m_text, *m_size, *m_align, *m_wrap, *m_colour, *m_rect, *m_bounds, *m_order, *m_destroy;
static void *m_get_rot, *m_info, *m_value, *f_count, *f_lines, *f_top, *f_bottom;
static void *t_pc, *f_linear, *m_find, *f_eye, *t_cam;
static uint32_t h_board, h_text, h_head, h_side, h_foot, h_back[PANELS + TABS + MARKS], h_tab[TABS], h_pc, h_beam, h_dot;
static int open, page, row, ready, back_done[PANELS + TABS + MARKS], was_linear, sure, mark_open;
static double held_since[4], next_draw, note_until;
static char note_text[160], shown[4000], shown_head[900], shown_side[900], shown_foot[400], shown_tab[TABS][40];
static int tab_look[TABS], over_tab, pointing;                // how each button looks now, the one the pointer is on, and if it is on the board at all
#define ROWS 400
static int row_line[ROWS], row_end[ROWS], row_from[ROWS], lines_out;  // the lines of the page that belong to each row
typedef struct { float top[64], low[64]; int n, age; } Lines;  // where each line of a text is, on the board
static Lines text_lines, side_lines;

int menu_open(void) { return open; }

void note(const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    vsnprintf(note_text, sizeof note_text, fmt, a);
    va_end(a);
    note_until = now_s() + 5;
    next_draw = 0;
}

void menu_init(void)
{
    void *tr = il2_class("UnityEngine", "Transform"), *tmp = il2_class("TMPro", "TextMeshPro"), *object = il2_class("UnityEngine", "Object");
    void *pc = il2_class("", "OVRPlayerController");
    k_go = il2_class("UnityEngine", "GameObject");
    m_go = il2_method(k_go, ".ctor", 1, "String");
    m_add = il2_method(k_go, "AddComponent", 1, "Type");
    m_tr_go = il2_method(k_go, "get_transform", 0, 0);
    m_tr = il2_method(il2_class("UnityEngine", "Component"), "get_transform", 0, 0);
    m_parent = il2_method(tr, "get_parent", 0, 0);
    m_set_parent = il2_method(tr, "SetParent", 2, "Transform");
    m_pos = il2_method(tr, "get_position", 0, 0);
    m_set_pos = il2_method(tr, "set_position", 1, 0);
    m_forward = il2_method(tr, "get_forward", 0, 0);
    m_set_rot = il2_method(tr, "set_rotation", 1, 0);
    m_set_lpos = il2_method(tr, "set_localPosition", 1, 0);
    m_set_scale = il2_method(tr, "set_localScale", 1, 0);
    m_cam = il2_method(il2_class("UnityEngine", "Camera"), "get_main", 0, 0);
    t_cam = il2_held(il2_hold(il2_type(il2_class("UnityEngine", "Camera"))));
    f_eye = il2_field(il2_class("", "PlayerManager"), "centerEyeAnchor");
    m_text = il2_method(tmp, "set_text", 1, "String");
    m_size = il2_method(tmp, "set_fontSize", 1, 0);
    m_align = il2_method(tmp, "set_alignment", 1, 0);
    m_wrap = il2_method(tmp, "set_enableWordWrapping", 1, 0);
    m_colour = il2_method(tmp, "set_color", 1, 0);
    m_bounds = il2_method(tmp, "get_textBounds", 0, 0);
    m_order = il2_method(tmp, "set_sortingOrder", 1, 0);
    m_rect = il2_method(il2_class("UnityEngine", "RectTransform"), "set_sizeDelta", 1, 0);
    m_get_rot = il2_method(tr, "get_rotation", 0, 0);
    void *info = il2_class("TMPro", "TMP_TextInfo"), *line = il2_class("TMPro", "TMP_LineInfo");
    m_info = il2_method(tmp, "get_textInfo", 0, 0);
    m_value = il2_method(il2_class("System", "Array"), "GetValue", 1, "Int32");
    f_count = il2_field(info, "lineCount"); f_lines = il2_field(info, "lineInfo");
    f_top = il2_field(line, "ascender"); f_bottom = il2_field(line, "descender");
    m_destroy = il2_method(object, "Destroy", 1, "Object");
    m_find = il2_method(object, "FindObjectsOfType", 1, "Type");
    t_tmp = il2_held(il2_hold(il2_type(tmp)));
    t_pc = il2_held(il2_hold(il2_type(pc)));
    f_linear = il2_field(pc, "EnableLinearMovement");
    ready = k_go && m_go && m_add && m_tr_go && m_tr && m_parent && m_set_parent && m_pos && m_set_pos && m_forward && m_set_rot && m_set_lpos
        && m_cam && m_text && m_size && m_rect && t_tmp;
    if (!ready) say("the menu can't be shown: something of the game is missing, see above");
}

#define button game_button

// ---- the board ----

static void *new_object(const char *name)
{
    void *go = il2_new(k_go);
    if (!go) return 0;
    void *a[] = { il2_str(name) };
    il2_call(m_go, go, a);
    return il2_alive(go) ? go : 0;
}

/// A text on the board: w wide and h high, with its middle at x, y.
static void *new_text(const char *name, void *board, float size, float w, float h, float x, float y, float z)
{
    void *go = new_object(name);
    if (!go) return 0;
    void *add[] = { t_tmp }, *text = il2_call(m_add, go, add);
    if (!il2_alive(text)) return 0;
    void *tr = il2_call(m_tr, text, 0);
    unsigned char no = 0;
    void *p[] = { board, &no };
    il2_call(m_set_parent, tr, p);
    V3 at = { x, y, z };
    struct { float x, y; } box = { w, h };
    int left = 257;
    void *a1[] = { &at }, *a2[] = { &box }, *a3[] = { &size }, *a4[] = { &left }, *a5[] = { &no };
    il2_call(m_set_lpos, tr, a1);
    il2_call(m_rect, tr, a2);
    il2_call(m_size, text, a3);
    il2_call(m_align, text, a4);
    il2_call(m_wrap, text, a5);
    return text;
}

static void hold_still(int on)
{
    if (on) {
        void *a[] = { t_pc }, *arr = t_pc ? il2_call(m_find, 0, a) : 0;
        void *pc = arr && *(uint32_t *)((char *)arr + 3 * sizeof(void *)) > 0 ? *(void **)((char *)arr + 4 * sizeof(void *)) : 0;
        if (!il2_alive(pc) || !f_linear) return;
        h_pc = il2_hold(pc);
        was_linear = il2_bool(pc, f_linear);
        il2_set_bool(pc, f_linear, 0);
        return;
    }
    void *pc = il2_held(h_pc);
    if (il2_alive(pc) && was_linear) il2_set_bool(pc, f_linear, 1);
    il2_drop(h_pc);
    h_pc = 0;
}

static void pointer_away(void);
static void close_menu(void)
{
    void *board = il2_held(h_board), *a[] = { board };
    if (il2_alive(board)) il2_call(m_destroy, 0, a);
    il2_drop(h_board); il2_drop(h_text); il2_drop(h_head); il2_drop(h_side); il2_drop(h_foot);
    for (int i = 0; i < PANELS + TABS + MARKS; i++) { il2_drop(h_back[i]); h_back[i] = 0; }
    for (int i = 0; i < TABS; i++) { il2_drop(h_tab[i]); h_tab[i] = 0; }
    pointer_away();
    h_board = h_text = h_head = h_side = h_foot = 0;
    hold_still(0);
    open = 0;
    pr_save(1);
}

/// Where your eyes are: the game's main camera, or else the player's own, or else any camera there is.
static void *eyes(void)
{
    void *cam = il2_call(m_cam, 0, 0), *go;
    if (il2_alive(cam)) return il2_call(m_tr, cam, 0);
    go = il2_ref(game_player(), f_eye);
    if (il2_alive(go)) return il2_call(m_tr_go, go, 0);
    void *a[] = { t_cam }, *all = t_cam ? il2_call(m_find, 0, a) : 0;
    for (int i = 0; i < il2_count(all); i++) if (il2_alive(il2_items(all)[i])) return il2_call(m_tr, il2_items(all)[i], 0);
    return 0;
}

/// The board and its strips: where the middle is, how wide and high, how far behind the text, and the colour.
static const struct { float x, y, w, h, z, colour[4]; } panels[PANELS] = {
    { 0, 0, WIDE, HIGH, .034f, { .035f, .05f, .085f, .96f } },                                                       // the board
    { 0, HIGH / 2 - HEAD / 2, WIDE, HEAD, .03f, { .09f, .13f, .21f, .97f } },                                      // the strip at the top
    { -WIDE / 2 + SIDE / 2, (FOOT - HEAD) / 2, SIDE, HIGH - HEAD - FOOT, .03f, { .07f, .10f, .16f, .97f } },      // the list of pages
    { 0, HIGH / 2 - HEAD, WIDE, .008f, .026f, { 1, .78f, .24f, 1 } },                                              // a gold line under the top strip
    { 0, -HIGH / 2 + FOOT / 2, WIDE, FOOT, .03f, { .035f, .05f, .08f, .97f } } };                                  // the strip at the bottom

/// The buttons: where the middle is, how wide and high.
static void tab_place(int i, float *x, float *y, float *w, float *h)
{
    if (i < GROUPS) { *w = (WIDE - .06f) / GROUPS; *x = -WIDE / 2 + .03f + *w * (i + .5f); *w -= .014f; *y = HIGH / 2 - .185f; *h = .092f; return; }
    *w = i == CLOSE ? .22f : .16f; *h = .085f;
    *x = WIDE / 2 - (i == CLOSE ? .14f : .11f);
    *y = i == CLOSE ? HIGH / 2 - .068f : i == UP_ ? HIGH / 2 - HEAD - .075f : -HIGH / 2 + FOOT + .075f;
}

static void open_menu(void)
{
    void *eye = eyes();
    void *p = eye ? il2_call(m_pos, eye, 0) : 0, *f = eye ? il2_call(m_forward, eye, 0) : 0;
    void *go = p && f ? new_object("DoggoLeveling") : 0;
    if (!go) { say("the menu could not be opened (camera %d, position %d)", eye != 0, p != 0); return; }
    h_board = il2_hold(go);
    open = 1;                                                    // from here on close_menu cleans up
    V3 at = UNBOX(p, V3), to = UNBOX(f, V3);
    float l = sqrtf(to.x * to.x + to.z * to.z);
    if (l < .01f) { to.x = 0; to.z = 1; l = 1; }
    to.x /= l; to.z /= l;
    float turn = atan2f(to.x, to.z) / 2;
    Q4 rot = { 0, sinf(turn), 0, cosf(turn) };
    at.x += to.x * AWAY; at.z += to.z * AWAY; at.y -= .05f;
    void *tr = il2_call(m_tr_go, go, 0), *space = il2_call(m_parent, eye, 0);
    unsigned char yes = 1;
    void *a1[] = { &at }, *a2[] = { &rot }, *a3[] = { space, &yes };
    il2_call(m_set_pos, tr, a1);
    il2_call(m_set_rot, tr, a2);
    if (il2_alive(space)) il2_call(m_set_parent, tr, a3);        // it moves along with you
    float mid = (FOOT - HEAD) / 2, tall = HIGH - HEAD - FOOT;
    void *text = new_text("Text", tr, .4f, WIDE - SIDE - .1f, tall - .06f, SIDE / 2, mid, 0);
    void *head = new_text("Head", tr, .46f, WIDE - .1f, .1f, 0, HIGH / 2 - .075f, 0), *side = new_text("Side", tr, .33f, SIDE - .07f, tall - .06f, -WIDE / 2 + SIDE / 2, mid, 0);
    void *foot = new_text("Foot", tr, .3f, WIDE - .1f, FOOT - .03f, 0, -HIGH / 2 + FOOT / 2, 0);
    if (!text || !head || !side || !foot) { say("the menu's text could not be made"); close_menu(); return; }
    h_text = il2_hold(text); h_head = il2_hold(head); h_side = il2_hold(side); h_foot = il2_hold(foot);

    for (int i = 0; i < TABS; i++) {
        float x, y, w, h;
        tab_place(i, &x, &y, &w, &h);
        void *t = new_text("Tab", tr, .34f, w, h, x, y, 0);
        int middle = 514;
        void *c[] = { &middle };
        if (t) { il2_call(m_align, t, c); h_tab[i] = il2_hold(t); }
        shown_tab[i][0] = 0;
        tab_look[i] = -1;
    }

    // The dark board, its strips and the buttons are each one very wide "|", because the game's own text always shows right in both eyes.
    for (int i = 0; i < PANELS + TABS + MARKS; i++) {
        static const float none[4] = { 0, 0, 0, 0 };
        void *back = new_text("Back", tr, 1, 1, 1, 0, 0, i < PANELS ? panels[i].z : i < PANELS + TABS ? .022f : .026f);
        if (!back) continue;
        int behind = i == 0 ? -3 : i < PANELS ? -2 : -1;
        void *b1[] = { il2_str("|") }, *b2[] = { (void *)(i < PANELS ? panels[i].colour : none) }, *b3[] = { &behind };
        il2_call(m_text, back, b1);
        il2_call(m_colour, back, b2);
        if (m_order) il2_call(m_order, back, b3);
        h_back[i] = il2_hold(back);
        back_done[i] = 0;
    }
    text_lines.n = side_lines.n = 0;
    over_tab = -1;
    if (page == CHAT) row = 0;                               // not on the keys, or the stick would only choose letters
    shown[0] = shown_head[0] = shown_side[0] = shown_foot[0] = 0;
    sure = 0;
    next_draw = 0;
    note_until = 0;
    hold_still(1);
    static int times;
    if (!times++) say("the menu is open");
}

static V3 mark_mid[MARKS], mark_half[MARKS];
static float mark_y[MARKS], mark_h[MARKS], mark_a[MARKS];
/// Once the game has made each "|": stretch it to the size of its strip.
static void size_back(void)
{
    if (!m_bounds || !m_set_scale) return;
    for (int i = 0; i < PANELS + TABS + MARKS; i++) {
        void *back = il2_held(h_back[i]);
        if (back_done[i] || !il2_alive(back)) continue;
        void *b = il2_call(m_bounds, back, 0);
        if (!b) continue;
        struct { V3 mid, half; } q = UNBOX(b, __typeof__(q));
        if (!(q.half.x > .0001f && q.half.y > .0001f && q.half.x < 10 && q.half.y < 10)) continue;
        if (i >= PANELS + TABS) { mark_mid[i - PANELS - TABS] = q.mid; mark_half[i - PANELS - TABS] = q.half; back_done[i] = 1; continue; }
        float x, y, w, h, z;
        if (i < PANELS) { x = panels[i].x; y = panels[i].y; w = panels[i].w; h = panels[i].h; z = panels[i].z; } else { tab_place(i - PANELS, &x, &y, &w, &h); z = .022f; }
        V3 scale = { w / 2 / q.half.x, h / 2 / q.half.y, 1 }, at = { x - q.mid.x * scale.x, y - q.mid.y * scale.y, z };
        void *tr = il2_call(m_tr, back, 0), *a1[] = { &scale }, *a2[] = { &at };
        il2_call(m_set_scale, tr, a1);
        il2_call(m_set_lpos, tr, a2);
        back_done[i] = 1;
    }
}

// ---- what is on it ----

static char out[4000];
static int len, rows;

static void put(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void put(const char *fmt, ...)
{
    if (len >= (int)sizeof out - 1) return;
    va_list a;
    va_start(a, fmt);
    int n = vsnprintf(out + len, sizeof out - len, fmt, a), from = len;
    va_end(a);
    len += n;
    if (len > (int)sizeof out - 1) len = sizeof out - 1;
    for (int i = from; i < len; i++) lines_out += out[i] == '\n';
    char *end = mark_open ? strchr(out + from, '\n') : 0;    // the line you are on is lit up, to its end
    if (end && len + 7 < (int)sizeof out - 1) { memmove(end + 7, end, out + len - end + 1); memcpy(end, "</mark>", 7); len += 7; mark_open = 0; }
}

/// A bar of 40 strokes.
static void bar(float part, const char *colour)
{
    int n = (int)(part * 40 + .5f);
    if (n < 0) n = 0;
    if (n > 40) n = 40;
    put("<color=%s>%.*s</color><color=#3A4558>%.*s</color>", colour, n, "||||||||||||||||||||||||||||||||||||||||", 40 - n, "||||||||||||||||||||||||||||||||||||||||");
}

/// Starts a line you can choose. Returns if you are on it.
static int choice(void)
{
    if (rows < ROWS) { row_line[rows] = lines_out; row_from[rows] = len; }
    int me = rows++ == row && !on_bar;
    if (me) { put("<color=" BLUE "><b>> </b></color>"); }
    else put("<color=#00000000>> </color>");
    return me;
}

/// A line that does something when you choose it.
static void (*todo[90])(void);
static void action(void (*what)(void), const char *text)
{
    choice();
    if (rows <= 90) todo[rows - 1] = what;
    put("%s\n", text);
}

static void setting(void (*what)(void), const char *name, const char *value);
static void quick_rows(void);
static const char *number(int n);
static int quick_game(void);
static void home(void)
{
    if (admin_asking() || admin_active()) {
        put("<color=" GOLD ">%s %s</color>\n", admin_name(), admin_asking() ? "asks to be your admin. They could change your\ncoins, level, stats and awards until one of you leaves." : admin_owner() ? "made this mod and is here as admin.\nYou see everything they change." : "is your admin and can change your levels.");
        if (admin_asking()) { action(admin_allow, "Yes, allow it"); action(admin_deny, "No"); } else if (!admin_owner()) action(admin_stop, "Stop that");
        put("\n");
    }
    int l = pr_level(), from = pr_from(l), to = pr_from(l + 1), xp = pr_get("xp");
    put("<size=140%%><b>Level %d</b></size>  <color=" GREY ">%s</color>\n", l, pr_title());
    bar((xp - from) / (float)(to - from), BLUE);
    put("  %s / %s XP\n\n", num(xp - from), num(to - from));
    quick_rows();
    int say_ = !in_room || am_host;                          // the titans of this server, or of my own game
    put("<b>Titans</b>  <size=80%%><color=" GREY ">%s</color></size>\n", say_ ? "in the servers you host, and when you play alone" : "the host decides here");
    setting(titans_next_come, "Titans come", titans_come() ? "<color=" GREEN ">On</color>" : "<color=#FF7A6B>Off</color>");
    if (!on_bar && rows - 1 == row) put("<size=80%%><color=" GREY ">Off = the game makes no new ones. Those that are there stay until they are killed.</color></size>\n");
    setting(titans_next_mad, "Super Abnormals", titans_mad() ? "<color=" GREEN ">On</color>" : "<color=#FF7A6B>Off</color>");
    if (!on_bar && rows - 1 == row) put("<size=80%%><color=" GREY ">Off = new titans are never the mad ones.</color></size>\n");
    put("\n");
    char left[24], text[100];
    pr_time_left(left, sizeof left);
    put("<b>Challenges</b>  <color=" GREY ">+200 XP and +%d coins each, new ones in %s</color>\n", pr_task_coins(), left);
    for (int i = 0; i < 3; i++) {
        int have, goal, done;
        pr_task(i, text, sizeof text, &have, &goal, &done);
        if (done) put("<color=" GREEN ">Done</color>  %s\n", text); else put("<color=" GOLD ">%s / %s</color>  %s\n", num(have), num(goal), text);
    }
    put("\n");
    char s[70];
    snprintf(s, sizeof s, "New challenges now  <color=" GOLD ">%d coins</color>", pr_refresh_cost());
    action(pr_refresh, s);
}

static void lock_word(void) { if (mods_locked()) put("<color=#FF7A6B>LOCKED. %s.</color>\n\n", mods_lock_text()); }
static void shop(void)
{
    lock_word();
    static const struct { const char *key, *name, *text; } w[] = {
        { "own_boomerang", "Boomerang", "Flies out, cuts napes on the way and comes back to your hand." },
        { "own_spear", "Thunder spears", "Explodes when it hits a titan and kills every titan close by.\nAlso hurts the Armoured and the Warhammer Titan." }
    };
    for (int i = 0; i < 2; i++) {
        choice();
        put("<b>%s</b><pos=55%%>", w[i].name);
        if (pr_get(w[i].key) == 1) put("<color=" GREEN ">Yours</color>\n"); else put("<color=" GOLD ">%s coins</color>\n", num(WEAPON_COST));
        put("<size=85%%>%s</size>\n<size=85%%><color=" GREY ">Fire: ", w[i].text);
        if (weapon_button(i, 1)[0] != 'N') put("hold %s and press ", weapon_button(i, 1));
        put("%s</color></size>\n\n", weapon_button(i, 0));
    }
    put("<color=#FF9F45>Kills with these don't count for the leaderboard.</color>\n");
    if (!fair_ready()) put("<color=#FF7A6B>They are off: %s</color>\n", fair_why());
}

static void perk_page(int from, int to)
{
    lock_word();
    if (from) put("<color=" GREY ">These don't change anything for the leaderboard.</color>\n");
    else put("<color=#FF9F45>While these are on, your kills don't count for the leaderboard.</color>\n");
    int on = -1;
    for (int i = from; i < to; i++) {
        int have = pr_owned(i);
        if (choice()) on = i;
        put("%s<pos=45%%>%d / %d<pos=65%%>", perks[i].name, have, MAXPERK);
        if (have >= MAXPERK) put("<color=" GREEN ">Top level</color>\n"); else put("<color=" GOLD ">%d coins</color>\n", pr_cost(have + 1));
    }
    choice();
    put("Remove all perks<pos=45%%><color=" GREY ">you get the coins back</color>\n");
    if (on >= 0) put("%s", perks[on].text);
}

// ---- long lists: only the lines around where you are ----

#define SHOW 13
static void skip_row(void) { if (rows < ROWS) row_line[rows] = -1; rows++; }      // a line of a long list that you don't see now
static int list_n, list_before, list_first, list_page = -1;
/// n lines, and so many rows come before them. The part you see only moves when you walk out of it, so the pointer has something to hold on to.
static void list(int n, int before)
{
    int at = row - before;
    if (list_page != page) { list_page = page; list_first = 0; }
    list_n = n;
    list_before = before;
    if (at >= 0 && at < list_first) list_first = at;
    if (at >= list_first + SHOW) list_first = at - SHOW + 1;
    if (list_first > n - SHOW) list_first = n - SHOW;
    if (list_first < 0) list_first = 0;
}

static void setting(void (*what)(void), const char *name, const char *value);
#define PET_ROWS 2                                           // the lines above the list
static void pet_page(void)
{
    char s[60];
    put("<color=" GREY ">They follow you. Everyone with this mod sees your pet where you see it.</color>\n\n");
    snprintf(s, sizeof s, "%s  <size=80%%>%d degrees</size>", pet_side(pet_angle()), pet_angle());
    setting(pet_next_angle, "Where it stays around me", s);
    snprintf(s, sizeof s, "%d%%", pet_percent());
    setting(pet_next_size, "How big it is", s);
    put("\n");
    list(PETS, PET_ROWS);
    for (int i = 0; i < PETS; i++) {
        const Model *m = &models[i];
        if (i < list_first || i >= list_first + SHOW) { skip_row(); continue; }
        choice();
        put("%s<pos=45%%>", m->name);
        if (pet_worn() == i) put("<color=" GREEN ">With you</color>\n");
        else if (pet_have(i)) put("Yours\n");
        else if (m->need) put("<color=" GREY ">for %d awards</color>\n", m->need);
        else put("<color=" GOLD ">%s coins</color>\n", num(m->price));
    }
}

static int skin_at(int grips, int k)                         // the k-th handle or grip
{
    for (int i = 0; i < skin_count; i++) if (skins[i].grip == grips && !k--) return i;
    return -1;
}

static void skin_page(int grips)
{
    put("<color=" GREY ">%s</color>\n\n", grips ? "For the grip of your blades. Named handles cover the grip too." : "250 coins each. The last one that you chose is on your blades.");
    int n = 0;
    for (int i = 0; i < skin_count; i++) n += skins[i].grip == grips;
    list(n, 0);
    for (int k = 0; k < n; k++) {
        if (k < list_first || k >= list_first + SHOW) { skip_row(); continue; }
        int i = skin_at(grips, k);
        char hex[8];
        snprintf(hex, sizeof hex, "#%06X", skins[i].colour ? skins[i].colour : 0xFFFFFF);
        choice();
        put("<color=%s>%s</color><pos=50%%>%s\n", hex, skins[i].name, skin_worn(i) ? "<color=" GREEN ">On</color>" : skin_have(i) ? "Yours" : "<color=" GOLD ">250 coins</color>");
    }
}

static const char *design_worn(void) { for (int i = 0; i < wear_count; i++) if (wears[i].cape && wear_worn(i)) return wears[i].name; return "the game's own"; }
static void cloak_now(void) { put("Shape: <color=" GOLD ">%s</color>     Design: <color=" GOLD ">%s</color>\n", cloak_worn() ? cloaks[cloak_worn() - 1].name : "the game's own", design_worn()); }

/// First the shape, then what is on it: the page after this one.
static void cloak_page(void)
{
    cloak_now();
    put("<size=85%%><color=" GREY ">Pick a shape, then a design on the next page. Every design fits on every shape.\nIt is on your back: others with this mod see it, you don't.</color></size>\n\n");
    int on = 0;
    if (choice()) on = -1;
    put("Pick a design for it<pos=50%%><color=" GREY ">next page</color>\n");
    if (choice()) on = -2;
    put("The game's own shape<pos=50%%>%s\n", cloak_worn() ? "Yours" : "<color=" GREEN ">On</color>");
    for (int i = 0; i < cloak_count; i++) {
        if (choice()) on = i + 1;
        put("%s<pos=50%%>", cloaks[i].name);
        if (cloak_worn() == i + 1) put("<color=" GREEN ">On</color>\n"); else if (cloak_have(i)) put("Yours\n"); else put("<color=" GOLD ">%s coins</color>\n", num(cloaks[i].price));
    }
    put("\n<color=" GREY ">%s</color>\n", on > 0 ? cloaks[on - 1].text : " ");
}

static void wear_page(int capes)
{
    if (capes) cloak_now();
    put("<color=" GREY ">%s</color>\n\n", capes ? "Players with this mod see each other's. Some can't be bought:\nthey are a reward from the maker of the mod." : "For your blades, and the spare ones at your hips. Players with this mod see them.");
    int n = 0, k = 0;
    for (int i = 0; i < wear_count; i++) n += wears[i].cape == capes && wear_shown(i);
    list(n, 0);
    for (int i = 0; i < wear_count; i++) {
        if (wears[i].cape != capes || !wear_shown(i)) continue;
        if (k++ < list_first || k > list_first + SHOW) { skip_row(); continue; }
        choice();
        put("<color=#%06X>%s</color><pos=50%%>", wears[i].colour, wears[i].name);
        if (wear_worn(i)) put("<color=" GREEN ">On</color>\n"); else if (wear_have(i)) put("Yours\n"); else put("<color=" GOLD ">%s coins</color>\n", num(wears[i].price));
    }
}

static void place_here(void) { frost_set_place(1); }
static void place_back(void) { frost_set_place(0); }
static const char *const boss_texts[BOSSES] = {
    "Break its 7 ice plates, then cut the glowing core in its nape.",
    "One of the game's own titans, 60 metres tall, with a forest on its back.\nCut the 4 knots of roots on its elbows and knees, then its nape.\nLet go of it when the sap lights up!",
    "He slams the ground and nine jungle trees shoot up. He swings through them and throws bananas.\nCut the 4 golden rings on his wrists and ankles, then the red jewel in his crown.\nBe in the air when he lands or beats his chest.",
    "A giant bird. It dives, shoots feathers, calls lightning and blows you away.\nCut both wings, its tail and its crest, then the storm stone on its back.",
    "It swims under the ground: watch the dust. It bursts out under you and makes sinkholes.\nCut its 4 glowing rings when it is out, then the purple stone on its tail.",
    "A giant spider. Her webs make you slow, then she jumps on you.\nCut her 4 legs with the red bands, then the red mark on her back.",
    "Your blades do nothing to it. It spits barrels of powder with a burning fuse: hit a barrel, and it flies back\ninto its mouth. The harder you hit, the more it hurts. Be quick, or the barrel blows up where it lies.",
    "It burns, so nothing can cut it. Stand behind one of the pillars of ice: it dives at you, crashes into the ice\nand its fire goes out. Then cut the stone on its back while it lies on the ground.",
    "A memory game: its five runes light up one after the other. When it goes down on its knees, cut them\nin the same order. Three times: first 3 runes, then 4, then 5. A wrong one and it starts over.",
    "A duel: blades go through him. Stay close when he lifts his sword, and swing hard when it says NOW!\nThen you can cut him. Later there are four of him: only the real one has a shadow. Cut that one.",
    "Only in Shiganshina. It tears the back wall in two and waits outside: first cut the glowing napes of its titans.\nThen it comes in. ONE hook into a slab on it, the OTHER into a tower of rubble, and hold on: the slab tears off.\nCut the wound under it before it is covered again.",
    "Only in the Better Titan Forest: he sleeps in the giant house. Then press Take me there.\nAxe: cut the glowing notch in both his boots, then BOTH hooks into him and pull him over.\nChainsaw: cut open his three red cans of fuel, then hit the saw: sparks set him on fire.\nIf he gets up again: pull the trees with a glowing ring down on him, with both hooks.",
    "Only on Training, in Foxwood Camp. She gives a speech, points at one of you, and all her soldiers come.\nOne cut or one bullet each: your flare gun is a pistol now. Then she fights herself: jump away from her lunge,\nor shoot the three buckles off her coat. Hit her while she staggers.",
    "The real one of the game, in every version. On a normal map. Or shoot a <color=#C08A55>brown flare</color> (B changes the colour): he comes\n3 seconds later, and a green flare sends him away. A cut of 1,000 takes off an arm or a leg. When his health is gone\nhe calls four titans: kill them, then beat him once more. What you cut off grows back. With both legs off he is down:\nonly his nape counts, and first you must cut off the hand he holds over it.\nClose he slams, sweeps and snatches. Far away he throws rocks, rubble, and his own arms and legs.\n<color=#8C94A6>Model, textures, animations and voice by the makers of Attack on Quest, used with their permission.</color>",
    "A boxer, 22 metres tall, with fists and feet. On a normal map, or shoot a <color=#FFC83C>golden flare</color> (B changes the colour): he comes\n3 seconds later, and a green one sends him away. <b>First:</b> every cut takes his balance, his legs most of all. When he falls\nonly his nape counts. <b>Then he burns:</b> his great blows and your cuts make him too hot. He breaks down, and only his\nglowing back counts. His fists on the ground throw you back, a shoulder charge comes from far away.\n<color=#8C94A6>Model, textures, animations and sounds by the makers of Attack on Quest, used with their permission.</color>" };
static int boss_pick;
static void boss_two(void) { if (boss_pick < 2) note("Pick another one: the second is the Frost Titan"); else bosses_pair(boss_pick); }
static void setting(void (*what)(void), const char *name, const char *value);
static void boss_third(void) { pr_put("set_jack3", (pr_get("set_jack3") + 1) % 3); }
static void ape_come(void) { ape_order(APE_COME); }
static void ape_slams(void) { ape_order(APE_SLAM); }
static void ape_grabs(void) { ape_order(APE_GRAB); }
static void ape_sweeps(void) { ape_order(APE_SWEEP); }
static void ape_throws(void) { ape_order(APE_THROW); }
static void eren_come(void) { eren_order(EREN_COME); }
static void eren_punch(void) { eren_order(EREN_HOOK); }
static void eren_kick(void) { eren_order(EREN_KICK); }
static void eren_jump(void) { eren_order(EREN_JUMP); }
static void eren_stomp(void) { eren_order(EREN_STOMP); }
static void eren_combo(void) { eren_order(EREN_COMBO); }
static void eren_charge(void) { eren_order(EREN_CHARGE); }
static void eren_hammer(void) { eren_order(EREN_HAMMER); }
static void timer_colour(void) { records_next_colour(0); }
static void kills_colour(void) { records_next_colour(1); }

static void stop_game(void) { games_stop("Game stopped"); }
static void next_minutes(void) { int m = pr_option("set_minutes", 5); pr_put("set_minutes", m >= 20 ? 3 : m >= 10 ? m + 5 : m >= 5 ? 10 : 5); }
static void flag_guns(void) { pr_put("set_flag_guns", !pr_get("set_flag_guns")); }
static void paint_map(void) { pr_put("set_paint_fort", !pr_get("set_paint_fort")); }
static void plain_guns(void) { pr_put("set_plain_guns", !pr_get("set_plain_guns")); }
static void next_hill(void) { int v = pr_option("set_hill_points", 40); pr_put("set_hill_points", v >= 120 ? 20 : v + 20); }
static void next_kills(void) { int v = pr_option("set_kill_goal", 10); pr_put("set_kill_goal", v >= 50 ? 5 : v >= 20 ? v + 10 : v + 5); }
enum { G_WAVES, G_HORDE, G_SIZES, G_RUSH, G_TAG, G_HIDE, G_FLAGS, G_FIGHT, G_TEAMS, G_BALL, G_PAINT, G_DUNGEON, G_HILL, G_POTATO, G_RACE, G_LAVA, G_ZOMBIES, G_CASTLE, G_ROYALE, G_GUNS, G_PROPS, G_FOOTBALL, G_VOLLEY, G_BOWLING, G_PARK };
static void next_course(void) { pr_put("set_park", (pr_option("set_park", 0) + 1) % 4); }
// ---- a table of things to press: up to three next to each other in a line ----

#define COLS 3
#define COL_FROM .17f                                        // of the width of the text; before it stands what kind they are
#define COL_STEP .28f
static short cell_at[90][COLS];                              // what each place of a line is, -1 = nothing. A line without any is a normal one
static int col;
static int cells_in(int r) { int n = 0; if (r >= 0 && r < 90) while (n < COLS && cell_at[r][n] >= 0) n++; return n; }
/// The one you are on, or -1.
static int cell_now(void) { int n = on_bar ? 0 : cells_in(row); return n ? cell_at[row][col < n ? col : n - 1] : -1; }
static int grid_row(void) { return !on_bar && cells_in(row) > 0; }
/// Which place of the line the pointer is on: x on the board.
static int col_under(float x) { float w = WIDE - SIDE - .1f; int c = (int)floorf(((x - (SIDE / 2 - w / 2)) / w - COL_FROM + .015f) / COL_STEP); return c < 0 ? 0 : c >= COLS ? COLS - 1 : c; }
/// One line of the table. name: what a thing is called; colour: how it is written.
static void cells(const char *kind, const int *what, int n, const char *(*name)(int), const char *(*colour)(int), void (*press)(void))
{
    action(press, "");
    len--; lines_out--;                                      // its names go on in the same line
    out[len] = 0;
    int r = rows - 1, me = r == row && !on_bar;
    put("<size=80%%><color=" GREY ">%s</color></size>", kind);
    for (int i = 0; i < n && i < COLS; i++) {
        int on = me && i == (col < n ? col : n - 1);
        if (r < 90) cell_at[r][i] = (short)what[i];
        put(on ? "<pos=%.0f%%><b>%s%s</color></b>" : "<pos=%.0f%%>%s%s</color>", (COL_FROM + COL_STEP * i) * 100, on ? "<color=#FFFFFF>" : colour(what[i]), name(what[i]));
    }
    put("\n");
}

/// What is on right now, the same on every page of the games: how it stands, and the way in and out.
static void now_card(void)
{
    if (games_on()) { put("<color=" GREEN "><b>ON NOW</b></color>  %s\n", games_status()); if (!in_room || am_host) action(stop_game, "<color=#FF7A6B>Stop the game</color>"); }
    else put("<color=" GREY ">%s</color>\n", !in_room ? "You are in no server. Host one first, it can be a private one." : am_host ? "No game is on. Press one to start it." : "No game is on. Only the host can start one.");
    if (inside()) action(arena_leave, "Go back to the map"); else if (arena_kind()) action(arena_enter, "Go to the place that is open");
    put("\n");
}

static const char *game_name_(int g) { return game_names[g]; }
static const char *game_colour(int g) { return g == quick_game() ? "<color=" GOLD ">" : "<color=#DCE3EC>"; }
static void cell_start(void) { int g = cell_now(); if (g < 0) return; pr_put("set_lastgame", g); games_start(g); }
/// Every game there is, on one page. The one you are on is explained below.
static void play_page(void)
{
    static const struct { const char *kind; int n, g[COLS]; } list[] = {
        { "Together", 3, { G_DUNGEON, G_ZOMBIES, G_CASTLE } },
        { "Against", 3, { G_TAG, G_HIDE, G_ROYALE } }, { "", 3, { G_FIGHT, G_TEAMS, G_HILL } }, { "", 3, { G_POTATO, G_RACE, G_LAVA } },
        { "Shooting", 3, { G_PAINT, G_GUNS, G_PROPS } }, { "", 1, { G_FLAGS } },
        { "Sports", 3, { G_BALL, G_FOOTBALL, G_VOLLEY } }, { "", 2, { G_BOWLING, G_PARK } },
        { "Titans", 3, { G_WAVES, G_HORDE, G_SIZES } }, { "", 1, { G_RUSH } } };
    now_card();
    for (unsigned i = 0; i < sizeof list / sizeof *list; i++) cells(list[i].kind, list[i].g, list[i].n, game_name_, game_colour, cell_start);
    int g = cell_now();
    if (g < 0) g = quick_game();
    int alone = g <= G_RUSH || g == G_DUNGEON || g == G_ZOMBIES || g == G_CASTLE || (g >= G_FOOTBALL && g <= G_PARK);
    const char *where = g == G_DUNGEON ? "in the dungeon" : g == G_ZOMBIES ? "on the graveyard" : g == G_CASTLE ? "in the castle" : g == G_HILL ? "in the colosseum" : g == G_FLAGS ? "in the flag arena" : g == G_PAINT ? (pr_get("set_paint_fort") ? "in the paintball fort" : "on the paintball field")
        : g == G_GUNS ? "on the paintball field" : g == G_PROPS ? "in the village" : g == G_BALL ? "in the gym" : g >= G_FOOTBALL && g <= G_BOWLING ? "in the sports hall" : g == G_PARK ? "on the parkour" : "on the normal map";
    put("\n<size=115%%><b><color=" GOLD ">%s</color></b></size>   <size=85%%><color=" BLUE ">%s, %s</color></size>\n<size=85%%>%s</size>\n", game_names[g], alone ? "also alone" : "2 players or more", where, game_texts[g]);
    if (g <= G_RUSH) put("<size=80%%><color=" GREY ">Works for everyone in the server, also without the mod.</color></size>\n"); else put("<size=80%%><color=" GREY ">Everyone needs DoggoLeveling. Minutes, points and maps: Game settings.</color></size>\n");
}

static void game_set_page(void)
{
    static const char *const courses[4] = { "Another one each time", "Easy", "Medium", "Hard" };
    char s[24];
    put("<color=" GREY ">For the games you host.</color>\n\n<b>All games</b>\n");
    snprintf(s, sizeof s, "%d minutes", pr_option("set_minutes", 5));
    setting(next_minutes, "Length of a game", s);
    put("\n<b>Against each other</b>\n");
    setting(next_hill, "King of the hill: points to win", number(pr_option("set_hill_points", 40)));
    setting(next_kills, "Kill race: kills to win", number(pr_option("set_kill_goal", 10)));
    put("\n<b>Shooting</b>\n");
    setting(paint_map, "Paintball map", pr_get("set_paint_fort") ? "The fort" : "The field");
    setting(plain_guns, "Everyone uses the Marker", pr_get("set_plain_guns") ? "Yes" : "No");
    setting(flag_guns, "Paint guns in capture the flag", pr_get("set_flag_guns") ? "Yes" : "No");
    put("\n<b>Sports</b>\n");
    setting(next_course, "Parkour race: which course", courses[pr_option("set_park", 0) & 3]);
    put("<size=85%%><color=" GREY ">Your parkour times: %s</color></size>\n", park_text());
    put("\n<size=85%%><color=" GREY ">Paint guns: right trigger shoots, right grip reloads. Pick or buy yours in the shop.</color></size>\n");
}

/// Home: a game and a boss without looking for their pages. It remembers the last ones.
static int quick_game(void) { int g = pr_get("set_lastgame"); return g < 0 || g >= GAMES ? 0 : g; }
static int quick_boss(void) { int b = pr_get("set_lastboss"); return b < 0 || b >= BOSSES ? 0 : b; }
static void quick_next(void) { pr_put("set_lastgame", (quick_game() + 1) % GAMES); }
static void quick_start(void) { games_start(quick_game()); }
static void quick_next_boss(void) { boss_pick = (quick_boss() + 1) % BOSSES; pr_put("set_lastboss", boss_pick); }
static void quick_call(void) { boss_pick = quick_boss(); frost_summon(boss_pick); }
static void quick_rows(void)
{
    put("<b>Quick start</b>\n");
    if (games_on()) { put("<size=85%%><color=" GREY ">%s</color></size>\n", games_status()); action(stop_game, "<color=#FF7A6B>Stop the game</color>"); }
    else { setting(quick_next, "Game", game_names[quick_game()]); action(quick_start, "    Start this game"); }
    if (inside()) action(arena_leave, "Go back to the map"); else if (arena_kind()) action(arena_enter, "Go to the place that is open");
    if (frost_here() || ape_here()) { action(frost_go, "Go to the boss"); action(frost_dismiss, "<color=#FF7A6B>Send the boss away</color>"); }
    else { setting(quick_next_boss, "Boss", boss_name(quick_boss())); action(quick_call, "    Summon this boss"); }
    put("\n");
}

static void setting(void (*what)(void), const char *name, const char *value)
{ char s[220]; snprintf(s, sizeof s, "%s<pos=55%%><color=" GOLD ">%s</color>", name, value); action(what, s); }
static const char *number(int n) { static char s[4][16]; static int k; k = (k + 1) & 3; snprintf(s[k], sizeof s[k], "%d", n); return s[k]; }


static void join_red(void) { games_choose(0); }
static void go_boss(void) { if (inside()) arena_leave(); frost_go(); }
static void boss_more_page(void)
{
    char s[160];
    put("<b>Two at once</b>\n");
    action(boss_two, "Summon the Frost Titan together with the one you picked last");
    put("<size=85%%><color=" GREY ">That is: %s. Both have a bit less health, and you get the reward for both.</color></size>\n\n<b>Boss rush</b>\n", boss_name(boss_pick));
    int best = pr_get("rush_best");
    if (best) snprintf(s, sizeof s, "Start: nine bosses against the clock. Your best: %d:%02d", best / 60, best % 60); else snprintf(s, sizeof s, "Start: nine bosses against the clock");
    if (!bosses_rushing()) action(bosses_rush, s); else action(frost_dismiss, "<color=#FF7A6B>Stop the boss rush</color>");
    static const char *const third[] = { "By chance (1 of 5)", "Always", "Never" };
    int v = pr_get("set_jack3");
    put("\n<b>Where they come</b>\n");
    action(place_here, "Here, where I stand");
    action(place_back, "At the game's own place");
    action(frost_go, "Take me there");
    put("<size=85%%><color=" GREY ">%s</color></size>\n\n<b>The lumberjack</b>\n", frost_where());
    setting(boss_third, "His third phase", third[v < 0 || v > 2 ? 0 : v]);
    put("\n<b>The clock on your handle</b>\n");
    snprintf(s, sizeof s, "<color=%s>%s</color>", records_colour_code(0), records_colour(0));
    setting(timer_colour, "Colour of the timer", s);
    snprintf(s, sizeof s, "<color=%s>%s</color>", records_colour_code(1), records_colour(1));
    setting(kills_colour, "Colour of the kills", s);
}
static void trophy_page(void)
{
    put("<size=85%%><color=" GREY ">A gold star: without dying. Purple: on hard. No time in the boss rush, with two at once, or if you came later.</color></size>\n\n");
    for (int i = 0; i < BOSSES; i++) {
        char k[24];
        snprintf(k, sizeof k, "hard_%s", boss_stats[i]);
        int n = pr_get(boss_stats[i]), h = pr_get(k);
        put("<color=%s>%s</color><pos=30%%>", h ? "#C58AFF" : n ? GOLD : GREY, boss_name(i));
        if (n) put("%d x", n); else put("<color=" GREY ">not yet</color>");
        if (h) put("  <color=#C58AFF>%d hard</color>", h);
        put("<pos=50%%><size=80%%>%s</size>\n", records_line(i));
    }
}

static const char *boss_name_(int i) { return boss_name(i); }
static const char *boss_colour(int i) { char k[24]; snprintf(k, sizeof k, "hard_%s", boss_stats[i]); return pr_get(k) ? "<color=#C58AFF>" : pr_get(boss_stats[i]) ? "<color=" GOLD ">" : "<color=#DCE3EC>"; }
static void cell_summon(void) { int b = cell_now(); if (b < 0) return; boss_pick = b; pr_put("set_lastboss", b); frost_summon(b); }
/// All bosses on one page. The one you are on is explained below, with your best time.
static void boss_page(void)
{
    static const struct { const char *kind; int n, b[COLS]; } list[] = { { "Titans", 3, { 0, 1, 13 } }, { "", 1, { 14 } }, { "Giants", 3, { 2, 8, 9 } }, { "Beasts", 3, { 3, 4, 5 } }, { "", 2, { 6, 7 } }, { "One map", 3, { 10, 11, 12 } } };
    int here = frost_here() || ape_here() || bosses_rushing();
    char s[120];
    if (here) {
        put("<color=" GREEN "><b>HERE NOW</b></color>  %s\n", frost_status());
        action(go_boss, "Take me to it");
        action(frost_dismiss, "<color=#FF7A6B>Send it away</color>");
        if (ape_here()) { action(ape_come, "Tell him: come to me"); action(ape_slams, "Tell him: slam the ground"); action(ape_sweeps, "Tell him: swing your arms"); action(ape_grabs, "Tell him: snatch upwards"); action(ape_throws, "Tell him: throw something"); }
        if (eren_here()) { action(eren_come, "Tell him: come to me"); action(eren_punch, "Tell him: punch"); action(eren_combo, "Tell him: jab, cross and hook"); action(eren_charge, "Tell him: shoulder charge"); action(eren_hammer, "Tell him: both fists into the ground"); action(eren_kick, "Tell him: spinning kick"); action(eren_jump, "Tell him: flying kick"); action(eren_stomp, "Tell him: stomp"); }
    } else put("<color=" GREY ">%s</color>\n", !in_room ? "You are in no server. Host one first, it can be a private one." : am_host ? "Press a boss to summon it." : "Only the host can summon a boss.");
    put("\n");
    for (unsigned i = 0; i < sizeof list / sizeof *list; i++) cells(list[i].kind, list[i].b, list[i].n, boss_name_, boss_colour, cell_summon);
    snprintf(s, sizeof s, "%s", bosses_hard() ? "<color=#FF7A6B>On</color>: twice the health, faster" : "Off");
    setting(bosses_next_hard, "Hard version", s);
    int b = cell_now(), up = frost_which();
    if (b < 0) b = here && up >= 0 && up < BOSSES ? up : quick_boss();
    const char *line = records_line(b);
    int n = pr_get(boss_stats[b]);
    put("\n<size=115%%><b><color=" GOLD ">%s</color></b></size>   <size=85%%><color=" BLUE ">", boss_name(b));
    if (n) put("beaten %d x   %s", n, line); else put("not beaten yet");
    put("</color></size>\n<size=85%%>%s</size>\n", boss_texts[b]);
    put("<size=80%%><color=" GREY ">5 minutes. Each time he kills somebody costs %s. One hit and you are dead.\nReward for everyone with the mod: %s</color></size>\n", b == B_APE ? "1 minute" : "30 seconds", bosses_hard() ? "5,000 coins and 7,000 XP, and a purple trophy" : "2,000 coins and 3,000 XP");
}

static void open_park(void) { arena_open(A_PARKOUR); }
static void open_lobby(void) { arena_open(A_LOBBY); }
static void open_village(void) { arena_open(A_VILLAGE); }
static void open_gym(void) { arena_open(A_GYM); }
static void open_paint(void) { arena_open(A_PAINT); }
static void open_flags(void) { arena_open(A_FLAGS); }
static void open_colos(void) { arena_open(A_COLOS); }
static void open_fort(void) { arena_open(A_FORT); }
static void gun_page(void)
{
    put("Your gun on the paintball maps. Others see which one you hold.\n\n");
    for (int i = 0; i < PAINT_GUNS; i++) {
        choice();
        put("<b>%s</b><pos=50%%>", paint_guns[i].name);
        if (pr_get("paint_gun") == i && paint_gun_owned(i)) put("<color=" GREEN ">In your hand</color>\n"); else if (paint_gun_owned(i)) put("Yours\n"); else put("<color=" GOLD ">%s coins</color>\n", num(paint_guns[i].price));
        if (rows - 1 == row) put("<size=85%%><color=" GREY ">%s</color></size>\n", paint_guns[i].about);
    }
    put("\n<size=85%%><color=" GREY ">Right trigger shoots, right grip reloads. The host of a game can decide\nthat everyone uses the Marker.</color></size>\n");
}
static void start_dungeon(void) { games_start(11); }
static void dungeon_page(void)
{
    static const char *const hard[3] = { "Easy", "Normal", "Nightmare" }, *const record[3] = { "dg_best_easy", "dg_best_normal", "dg_best_nightmare" };
    int next = pr_option("set_dg_hard", 2) - 1;
    put("<size=90%%>%s</size>\n", dungeon_status());
    if (games_on()) action(stop_game, "<color=#FF7A6B>Stop the game</color>");
    if (inside()) action(arena_leave, "Go back to the map"); else if (arena_kind()) action(arena_enter, "Go in");
    put("\n");
    if (!dungeon_on()) {                                     // the host, also alone
        action(start_dungeon, "<b>Start the dungeon</b>");
    }
    char s[90];
    snprintf(s, sizeof s, "Difficulty<pos=50%%><color=" GOLD ">%s</color>", hard[next < 0 || next > 2 ? 1 : next]);
    action(dungeon_next_hard, s);
    snprintf(s, sizeof s, "My class<pos=50%%><color=" GOLD ">%s</color>", class_names[arms_class()]);
    action(arms_next_class, s);
    if (rows - 1 == row) put("<size=85%%><color=" GREY ">%s</color></size>\n", class_texts[arms_class()]);
    put("\n<b>Best room</b>  easy %d, normal %d, nightmare %d   <b>Best wave</b>  zombies %d, castle %d\n", pr_get(record[0]), pr_get(record[1]), pr_get(record[2]), pr_get("zombie_best"), pr_get("castle_best"));
    put("\n<size=85%%><color=" GREY ">30 rooms, with a dragon at the end. Every third room has a boss, and then the\nmerchant comes. Every 5 rooms it looks different: jungle, ice, lava.\nTouch a <b>chest</b> to open it: everyone finds their own things.\nWatch out for spikes, swinging axes, cracked floors and pools.\n<b>Left trigger</b>: potion, bomb or knife. <b>Hold the left grip</b> to take it, let go to throw.\nHold a potion to your mouth. Everyone needs 1.31.</color></size>\n");
}

static void gear_page(void)
{
    put("What you fight with in the dungeon.\n\n");
    for (int i = 0; i < ARMS; i++) {
        choice();
        put("<b>%s</b><pos=50%%>", arms[i].name);
        if (arms_mine() == i) put("<color=" GREEN ">In your hand</color>\n"); else if (arms_owned(i)) put("Yours\n"); else put("<color=" GOLD ">%s coins</color>\n", num(arms[i].price));
        if (rows - 1 == row) put("<size=85%%><color=" GREY ">%s</color></size>\n", arms[i].about);
    }
    int m = arms_mine();                                     // the upgrade of what is in your hand
    choice();
    put("<b>%s</b>, for the %s<pos=70%%>", arms_ups[m].name, m ? arms[m].name : "blades");
    if (arms_up(m)) put("<color=" GREEN ">Yours</color>\n"); else put("<color=" GOLD ">%s coins</color>\n", num(arms_ups[m].price));
    if (rows - 1 == row) put("<size=85%%><color=" GREY ">%s Take another weapon to see its upgrade.</color></size>\n", arms_ups[m].about);
    choice();
    put("<b>Shield</b><pos=50%%>");
    if (arms_shield() == 2) put("<color=" GREEN ">On your arm</color>\n"); else if (arms_shield()) put("Yours\n"); else put("<color=" GOLD ">%s coins</color>\n", num(SHIELD_PRICE));
    if (rows - 1 == row) put("<size=85%%><color=" GREY ">On your left arm, with the sword, the hammer or a staff. Hold it towards a hit to block it.</color></size>\n");
    choice();
    put("<b>Armour</b>  %d of 3<pos=50%%>", arms_armour());
    if (arms_armour() < 3) put("<color=" GOLD ">%s coins</color>\n", num(arms_armour_price())); else put("<color=" GREEN ">All of it</color>\n");
    if (rows - 1 == row) put("<size=85%%><color=" GREY ">1 more health in the dungeon for each. You start with 3.</color></size>\n");
    for (int i = 0; i < ITEMS; i++) {
        choice();
        put("<b>%s</b>  %d of %d<pos=50%%><color=" GOLD ">%d for %s coins</color>\n", items[i].name, arms_items(i), items[i].most, items[i].n, num(items[i].price));
        if (rows - 1 == row) put("<size=85%%><color=" GREY ">%s</color></size>\n", items[i].about);
    }
    put("\n<size=85%%><color=" GREY ">The boomerang and the thunder spears work in the dungeon too.</color></size>\n");
}
static void arena_page(void)
{
    put("%s\n\n", arena_status());
    if (arena_kind() && !inside()) action(arena_enter, "Go in");
    if (inside()) action(arena_leave, "Go back to the map");
    if (arena_kind() && in_room) action(arena_bring, "Bring everyone in");
    if (arena_kind()) action(arena_close, "Close it");
    if (arena_kind() != A_GYM) action(open_gym, "Open the <b>gym</b>: basketball");
    if (arena_kind() != A_PAINT) action(open_paint, "Open the <b>paintball map</b>");
    if (arena_kind() != A_FLAGS) action(open_flags, "Open the <b>flag arena</b>");
    if (arena_kind() != A_FORT) action(open_fort, "Open the <b>paintball fort</b>");
    if (arena_kind() != A_VILLAGE) action(open_village, "Open the <b>prop hunt village</b>: walk around in it");
    if (arena_kind() != A_COLOS) action(open_colos, "Open the <b>colosseum</b>");
    if (arena_kind() != A_PARKOUR) action(open_park, "Open the <b>parkour</b>, to run alone");
    if (arena_kind() != A_LOBBY) action(open_lobby, "Open the <b>lobby</b>: shooting range and your trophies");
    put("\n<size=85%%><color=" GREY ">Shooting range: your best is %d. The sports hall, the graveyard and the castle open with their games.</color></size>", range_best());
    put("\n<size=85%%><color=" GREY ">They float high above the level. In a server the host opens them.\nGym: hold a grip button near a ball, let go to throw it.\nPaintball: right trigger shoots, right grip reloads. A hit knocks\nthe other player out for 3 seconds.\n%s</color></size>\n", arena_paints() ? paint_best() : "");
}

static void join_blue(void) { games_choose(1); }
static void join_any(void) { games_choose(-1); }
/// For everybody: what is on, my team, and the way to where it is.
static void join_page(void)
{
    static const char *const name[3] = { "Any team", "Red", "Blue" };
    put("%s\n\n<b>My team</b>  <color=" GOLD ">%s</color>  <size=80%%><color=" GREY ">now, and in every new game with teams</color></size>\n", games_teams_text(), name[games_pick() + 1]);
    action(join_red, "Join <color=#FF6B60><b>Red</b></color>");
    action(join_blue, "Join <color=#6BA8FF><b>Blue</b></color>");
    action(join_any, "Join any team");
    put("<size=80%%><color=" GREY ">You are brought to your side. A team that has more players already is full.</color></size>\n\n<b>Places</b>  <size=80%%>%s</size>\n", arena_status());
    if (arena_kind() && !inside()) action(arena_enter, "Go to the place that is open");
    if (inside()) action(arena_leave, "Go back to the map");
    if (frost_here()) action(go_boss, "Go to the boss");
    if (arena_kind() && in_room && am_host) action(arena_bring, "Bring everyone in");
    if (in_room && !am_host) { put("<size=80%%><color=" GREY ">The host opens the places and starts the games.</color></size>\n"); return; }
    if (arena_kind() != A_GYM) action(open_gym, "Open the gym");
    if (arena_kind() != A_PAINT) action(open_paint, "Open the paintball map");
    if (arena_kind() != A_FORT) action(open_fort, "Open the paintball fort");
    if (arena_kind() != A_VILLAGE) action(open_village, "Open the prop hunt village");
    if (arena_kind() != A_FLAGS) action(open_flags, "Open the flag arena");
    if (arena_kind() != A_COLOS) action(open_colos, "Open the colosseum");
    if (arena_kind() != A_PARKOUR) action(open_park, "Open the parkour");
    if (arena_kind() != A_LOBBY) action(open_lobby, "Open the lobby");
}

#define MINE(name) mine ? name : "<color=" GREY ">" name "</color>"
static void looks_page(void)
{
    int mine = !in_room || am_host;
    put("The bosses of the game with rounder and richer bodies, new pictures and,\nfor the Warhammer Titan, new weapons.\n\n");
    setting(looks_switch_all, MINE("<b>Better bosses, for everyone</b>"), looks_all() ? mine ? "ON" : "ON (the host decides)" : mine ? "Off" : "Off (the host decides)");
    setting(looks_switch_mine, "Better bosses, only for me", looks_mine() ? "ON" : "Off");
    put("\n%s\n", looks_status());
    put("\n<size=85%%><color=" GREY ">Armoured Titan, Female Titan, Warhammer Titan with hammer, spear, sword and whip, and the\nBeast Titan. Only how they look changes: they are just as strong and as fast.\nMade from the models of Attack on Quest, with the permission of its makers.</color></size>\n");
}

static void open_forest(void) { page = FOREST; row = 0; next_draw = 0; }
static void open_training(void) { page = TRAINING; row = 0; next_draw = 0; }
static void open_utgard(void) { page = UTGARD; row = 0; next_draw = 0; }
static void open_cavern(void) { page = CAVERN; row = 0; next_draw = 0; }
static void open_town(void) { page = TOWN; row = 0; next_draw = 0; }
static void birds_switch(void) { pr_put("off_birds", pr_get("off_birds") != 1); }
static void hoppers_switch(void) { pr_put("off_hoppers", pr_get("off_hoppers") != 1); }
static void level_page(void)
{
    put("Maps of the game, made better. Each one has its own page.\n\n");
    setting(open_forest, "<b>Titan Forest</b>", forest_here() == 2 ? "ON" : forest_here() == 1 ? "Better look" : forest_wanted() ? "ON, go to that map" : "Off");
    setting(open_training, "<b>Training: Foxwood Camp</b>", camp_status());
    setting(open_utgard, "<b>Utgard</b>", utgard_wanted() ? utgard_status() : utgard_looks() ? "Better look" : "Off");
    setting(open_town, "<b>Shiganshina</b>", town_map_wanted() ? town_map_status() : town_looks() ? "Better look" : "Off");
    setting(open_cavern, "<b>Crystal Caverns</b>", cave_status());
    put("\n<size=85%%><color=" GREY ">Only the host of a server can switch a whole map, and everyone with the mod sees it.\nThe better look you can always use for yourself.</color></size>\n");
}
static void nature(void)
{
    setting(birds_switch, "Birds", pr_get("off_birds") != 1 ? "ON" : "Off");
    setting(hoppers_switch, "Grasshoppers", pr_get("off_hoppers") != 1 ? "ON" : "Off");
}
static void forest_page(void)
{
    char s[24];
    int mine = forest_mine();
    setting(forest_switch, MINE("<b>Better Titan Forest</b>"), forest_status());
    setting(forest_next_look, "Only the better look, for me", !forest_looks() ? "Off" : forest_here() == 2 ? "Not needed now" : forest_here() ? "ON" : "ON, on that map");
    snprintf(s, sizeof s, "%d", forest_limit());
    setting(forest_next_limit, MINE("Titans at once"), mine ? s : "The host decides");
    setting(sky_next, MINE("Day and night"), sky_status());
    nature();
    put("\n<size=85%%><color=" GREY ">The forest goes on far behind its old edge: villages, mills, towers, ruins, one giant house,\nrefill stations, birds, crickets, and nights with lamps and fireflies. A day takes 14 minutes.\nTitans walk around in all of it. If it gets slow, choose fewer of them.\n\n%s\n\"Only the better look\" changes just the trees, the leaves and the floor, and only you see it.\nIt works on every server, also when the host does not have the mod.</color></size>\n", mine ? "You decide here. In a server everyone with the mod sees what you switch on." : "Only the host of this server can switch the forest, its titans and its nights.");
}

static void training_page(void)
{
    int mine = forest_mine();
    setting(camp_switch, MINE("<b>Foxwood Camp</b>"), camp_status());
    setting(camp_next_look, "Only the better look, for me", camp_look_status());
    setting(sky_next, MINE("Day and night"), sky_status());
    nature();
    put("\n<size=85%%><color=" GREY ">A camp in the woods around the field: barracks, a mess hall, stables, a smithy, frames to swing\nthrough and a course of beams, walls and nets. At night its lamps are lit, under stars and a moon.\nIt comes in two sizes. If the whole one gets slow, take the small one.\n\n%s\n\"Only the better look\" changes just the trees and the meadow, and only you see it.\nIt works on every server, also when the host does not have the mod.</color></size>\n", mine ? "You decide here. In a server everyone with the mod sees what you switch on." : "Only the host of this server can switch the camp and its nights.");
}
static void town_page(void)
{
    int mine = forest_mine();
    setting(town_map_switch, MINE("<b>The new Shiganshina</b>"), town_map_status());
    setting(town_old_switch, MINE("<b>The old Shiganshina</b>, of AoQ 0.3"), town_old_status());
    setting(town_titans_switch, MINE("<b>Only old titans</b>, on the old map"), town_titans_status());
    setting(town_next_look, "Only the new look, for me", town_status());
    put("\n<size=85%%><color=" GREY ">The old Shiganshina is the map as it was in the old game: 190 houses, the castle, the river and a wall of\n135 m. When a Quest is the host, titans there still walk the ways of today's streets, so some go through houses.</color></size>\n");
    put("\n<size=85%%><color=" GREY ">Tall gates with a crowned sun, the headquarters with its clock tower, six churches, watch towers, stone\nbridges, boats, a home with a garden near the inner gate, 14 houses along the main street to walk into,\nstalls, carts, lamps, trees, and woods outside. While the Wall Ripper is here it sinks into the ground.</color></size>\n");
    put("\n<size=85%%><color=" GREY ">Beams, windows, doors, tiles and stone for all 1,277 houses, the wall, the gates, the headquarters\nand the bridges, and new streets. Only for you, on every server. Every shape stays the game's own,\nso nothing plays differently, and the Wall Ripper throws the houses just the same.</color></size>\n");
}
static void cavern_page(void)
{
    setting(cave_next_look, "<b>The new crystals</b>", cave_status());
    put("\n<size=85%%><color=" GREY ">236 crystals with smaller ones growing around them, and dark rock with fine blue veins.\nYou hook and hit the same pillars as always. The small crystals are only there to look at.\nOnly for you, on every server.</color></size>\n");
}
static void utgard_page(void)
{
    int mine = forest_mine();
    setting(utgard_switch, MINE("<b>The map</b>"), utgard_status());
    setting(utgard_next_look, "Only the better look, for me", utgard_look_status());
    setting(sky_next, MINE("Day and night"), sky_status());
    nature();
    put("\n<size=85%%><color=" GREY ">The old keep: the castle you know, with new stone, furniture and a wild moor around it.\nGreywatch: a much bigger fortress in its place, with walls, halls and towers to swing through.\nWhen the map changes under your feet, you are brought to the top of the tower.\n\n%s\n\"Only the better look\" changes just the pictures and the ground, and only you see it.\nIt works on every server, also when the host does not have the mod.</color></size>\n", mine ? "You decide here. In a server everyone with the mod sees what you switch on." : "Only the host of this server can switch the map and its nights.");
}

static void race_alone(void) { race_start(0); }
static void race_all(void) { race_start(1); }
static void race_page(void)
{
    put("%s\nYour course on this map: %s\n\n", race_status(), race_course());
    if (race_on()) action(race_leave, "Leave the race");
    if (race_can_end()) action(race_end_all, "End the race for everyone");
    action(race_add, "Add a checkpoint where I stand");
    action(race_remove, "Remove the last checkpoint");
    action(race_rings, "<b>Rings in the air</b>: a new course for your hooks");
    action(race_show, race_shown() ? "Hide my checkpoints" : "Show my checkpoints");
    action(race_alone, "Race alone");
    action(race_all, "Start a race for everyone");
    action(race_delete, "Delete the course");
    put("\n<size=85%%><color=" GREY ">Players with DoggoLeveling see each other's checkpoints and times.\nGreen is the next one.</color></size>\n");
}

#define PER 9
static void award_page(void)
{
    rows = (award_count + PER - 1) / PER;                        // here a "row" is a page of awards
    int start = row * PER;
    put("%d of %d unlocked   <color=" GREY ">page %d of %d, stick up and down</color>\n", pr_awards_got(), award_count, row + 1, rows);
    int group = -1;
    for (int i = start; i < start + PER && i < award_count; i++) {
        const Award *a = &awards[i];
        if (a->group != group) put("<color=" BLUE "><b>%s</b></color>\n", groups[group = a->group]);
        int got = pr_award_got(a), v = pr_award_value(a), g = pr_award_goal(a);
        put("<color=%s>%s</color><pos=36%%><size=70%%>%s</size><pos=84%%>", got ? GREEN : "#FFFFFF", a->name, a->how);
        if (got) put("<color=" GREEN ">Done</color>\n");
        else if (g > 1) put("<size=80%%>%s / %s</size>\n", num(v < g ? v : g), num(g));
        else put("<color=" GOLD "><size=80%%>+%s</size></color>\n", num(a->coins));
    }
}

static void stat_page(void)
{
    static const struct { const char *name, *key; } s[] = {
        { "Titans killed", "kills" }, { "Normal titans", "normals" }, { "Abnormals", "abnormals" }, { "Crawlers", "crawlers" },
        { "Bosses", "bosses" }, { "Solo kills", "solo" }, { "Multiplayer kills", "online" }, { "Best force", "best_force" },
        { "Most kills in one life", "best_life" }, { "Best combo", "best_combo" }, { "Most kills in 2 minutes", "best_rush" },
        { "Most kills in one day", "best_day" }, { "Challenges done", "challenges" }, { "Coins earned", "earned" }, { "Coins spent", "spent" }
    };
    for (unsigned i = 0; i < sizeof s / sizeof *s; i++) put("%s<pos=55%%><b>%s</b>\n", s[i].name, num(pr_get(s[i].key)));
    put("\n<size=80%%><color=" GREY "><b>Coins:</b> a titan %d, crawler 12, abnormal 15, +%d for a hard cut, +1 for each kill in a row (up to %d).\n"
        "A boss: %s for every player in the server. Dungeon: %d to %d a room for everyone in it, three times that\nwith a mini boss. "
        "Winning a game %d, a new level %d, awards 100 to 5,000.</color></size>\n",
        KILL_COINS, HARD_COINS, COMBO_COINS, num(WIN_BOSS_COINS), pr_room_coins(1), pr_room_coins(20), WIN_GAME_COINS, LEVEL_COINS);
}

static void quest_page(void)
{
    char s[120];
    put("<b>Today</b>\n");
    for (int i = 0; i < QUESTS; i++) {
        int have, goal, done;
        quest_text(i, s, sizeof s, &have, &goal, &done);
        if (i == 3) put("<b>This week</b>\n");
        put("%s<pos=62%%>%s%d of %d</color><pos=80%%><color=" GOLD ">%s</color>\n", s, done ? "<color=" GREEN ">" : "<color=" GREY ">", have, goal, num(quest_coins(i)));
    }
    put("\n<b>Skills</b>  <size=85%%>%d points to spend. One for every 2 levels, 25 for each prestige</size>\n", skill_points() < 0 ? 0 : skill_points());
    for (int t = 0; t < TREES; t++) {
        int n = skill(t);
        choice();
        put("<b>%s</b><pos=40%%>", tree_names[t]);
        for (int i = 0; i < NODES; i++) put(i < n ? "<color=" GOLD ">O</color> " : "<color=" GREY ">o</color> ");
        if (n < NODES) put("<pos=60%%>next: %d points\n", n + 1); else put("<pos=60%%><color=" GREEN ">All of it</color>\n");
        put("<size=80%%><color=" GREY ">%s</color></size>\n", node_texts[t][n < NODES ? n : NODES - 1]);
    }
    choice();
    put("Take all skill points back\n");
    choice();
    put(sure ? "<color=#FF7A6B>Again to go back to level 1</color>\n" : "<b>Prestige</b>  %d of %d stars\n", prestige(), PRESTIGE_MOST);
    put("<size=80%%><color=" GREY ">From level %d: your level starts at 1 again, and you get 10%% more coins and XP for ever,\n10,000 coins, 25 skill points and a star that others see. You keep everything else.</color></size>\n", PRESTIGE_LEVEL);
}
static void quest_choose(int was)
{
    if (row < TREES) skill_buy(row);
    else if (row == TREES) skill_reset();
    else if (pr_level() < PRESTIGE_LEVEL || was) prestige_up();
    else sure = 1;
}

static int style_kind;
static void style_page(void)
{
    static const char *const kinds[LOOKS] = { "Hats", "Trails", "Kill effects", "Titles" };
    choice();
    put("Show<pos=30%%><color=" GOLD ">%s</color>\n\n", kinds[style_kind]);
    for (int i = 1; i < look_n[style_kind]; i++) {
        const Look *l = &looks[style_kind][i];
        choice();
        put("%s<pos=50%%>", l->name);
        if (look_worn(style_kind) == i) put("<color=" GREEN ">On</color>\n"); else if (look_have(style_kind, i)) put("Yours\n"); else if (l->stat) put("<color=" GREY ">%s of %s</color>\n", num(pr_get(l->stat)), num(l->goal)); else put("<color=" GOLD ">%s coins</color>\n", num(l->price));
    }
    put("\n<size=80%%><color=" GREY ">Players with DoggoLeveling 1.32 see your hat, your trail, your kill effect and your title.\nYou see your own trail and kill effect. Titles cost nothing: you earn them.</color></size>\n");
}
static void style_choose(void) { if (!row) style_kind = (style_kind + 1) % LOOKS; else look_use(style_kind, row); }

static int gift_pick, gift_size;
static const int gift_sizes[4] = { 100, 500, 1000, 5000 };
static int friends(int *out) { int n = 0; for (int i = 0; i < people_n; i++) if (!people[i].mine) out[n++] = people[i].actor; return n; }
static void friend_page(void)
{
    int who[24], n = friends(who), in;
    int sum = clan_kills(&in);
    put("<b>Clan</b>  <size=85%%>choose 2 to 4 letters. Everyone with the same letters is one clan</size>\n");
    for (int i = 0; i < 4; i++) { choice(); int c = pr_get(i == 0 ? "clan_l0" : i == 1 ? "clan_l1" : i == 2 ? "clan_l2" : "clan_l3"); put("Letter %d<pos=30%%><color=" GOLD ">%c</color>\n", i + 1, c >= 1 && c <= 26 ? 'A' + c - 1 : '-'); }
    choice();
    put("Leave the clan\n");
    if (*clan_tag()) {
        put("[%s] killed %s titans together this week, %d player%s\n<size=85%%>", clan_tag(), num(sum), in, in == 1 ? "" : "s");
        for (int i = 0; i < 3; i++) put("%s%s titans: %s coins</color>   ", clan_got(i) ? "<color=" GREEN ">" : "<color=" GREY ">", num(clan_goals[i]), num(clan_coins[i]));
        put("</size>\n<size=80%%><color=" GREY ">You hear how much the others did when you are in the same server.</color></size>\n");
    }
    put("\n<b>Give coins</b>\n");
    choice();
    put("To<pos=30%%><color=" GOLD ">%s</color>\n", n ? person_name(who[gift_pick % n]) : "nobody is here");
    choice();
    put("How much<pos=30%%><color=" GOLD ">%s</color>\n", num(gift_sizes[gift_size]));
    choice();
    put(sure ? "<color=#FF7A6B>Again to give them</color>\n" : "Give them\n");
}
static void friend_choose(int was)
{
    int who[24], n = friends(who);
    if (row < 4) clan_letter(row);
    else if (row == 4) clan_leave();
    else if (row == 5) gift_pick++;
    else if (row == 6) gift_size = (gift_size + 1) % 4;
    else if (!n) note("Nobody is here");
    else if (was) gift(who[gift_pick % n], gift_sizes[gift_size]);
    else sure = 1;
}

static void settings(void)
{
    choice();
    put("Messages while you play<pos=55%%>%s\n", pr_messages() ? "<color=" GREEN ">On</color>" : "<color=" GREY ">Off</color>");
    choice();
    put("Use my fighting perks<pos=55%%>%s\n", !fair_ready() ? "<color=#FF7A6B>Not possible</color>" : pr_fight_wanted() && mods_locked() ? "<color=#FF7A6B>On, but locked now</color>" : pr_fight_wanted() ? "<color=" GREEN ">On</color>" : "<color=" GREY ">Off</color>");
    static const char *const what[] = { "Boomerang: press", "Boomerang: hold", "Spears: press", "Spears: hold" };
    for (int i = 0; i < 4; i++) { choice(); put("%s<pos=55%%>%s\n", what[i], weapon_button(i / 2, i % 2)); }
    choice();
    put("Graphics<pos=55%%><color=" GOLD ">%s</color>\n", quality_names[quality()]);
    if (rows - 1 == row) put("<size=85%%><color=" GREY ">%s</color></size>\n", quality_texts[quality()]);
    choice();
    put(sure ? "<color=#FF7A6B>Choose this again to reset everything</color>\n" : "Reset everything\n");
    choice();
    put("Look for new versions by itself<pos=55%%>%s\n<size=85%%><color=" GREY ">%s</color></size>\n", update_on() ? "<color=" GREEN ">On</color>" : "<color=" GREY ">Off</color>", update_status());
    choice();
    put("<b>Updates and Doggo Maps</b>\n");
    put("\nLeaderboard: %s\n", fair_ready() ? fair_status() : "your kills count");
    put("\n<color=" GREY ">Your save is in DCIM/AoQMods/DoggoLeveling.\nIt has the same format as the one of the PC mod.</color>\n");
}

static void flip_mod(void) { update_flip(0); }
static void flip_maps(void) { update_flip(1); }
static void get_it(void) { update_get(); if (!update_asks()) note("It is loaded in the background. You can go on playing"); }
static void not_now(void) { update_not_now(); close_menu(); }
/// What is new, with a box to tick for each part. It opens by itself when there is something new.
static void updates_page(void)
{
    static const char *const name[2] = { "DoggoLeveling", "Doggo Maps" };
    static void (*const flip[2])(void) = { flip_mod, flip_maps };
    char s[260];
    if (!update_asks()) {
        put("DoggoLeveling<pos=40%%><color=" GOLD ">%s</color>\nDoggo Maps<pos=40%%><color=" GOLD ">%s</color>\n\n", update_status(), update_maps_status());
        action(update_look, "Look for something new");
        put("\n<size=85%%><color=" GREY ">Doggo Maps are the better Titan Forest, Foxwood Camp, Utgard, Greywatch, the new and the old Shiganshina\nand Crystal Caverns. The rest of the mod works without them.</color></size>\n");
        return;
    }
    put("<color=" GREEN "><b>Something new is out.</b></color> Tick what you want.\n\n");
    for (int i = 0; i < 2; i++) if (update_offered(i)) {
        int new_ = i && !maps_in();
        snprintf(s, sizeof s, "<color=%s><b>[%s]</b></color>  <b>%s</b> %s<pos=55%%><size=85%%><color=" GREY ">%d MB, %s%s</color></size>", update_ticked(i) ? GREEN : GREY, update_ticked(i) ? "X" : "  ", name[i], update_new(i), update_mb(i),
            new_ ? "the better maps" : "you have ", new_ ? "" : i ? maps_version() : MOD_VERSION);
        action(flip[i], s);
    }
    const char *n = update_news();
    if (*n) put("\n<b>What is new</b>\n");
    for (int i = 0; i < 6 && *n && *n != '\n'; i++) {         // plain text only
        char line[100];
        int k = 0;
        for (; *n && *n != '\n'; n++) if (k < (int)sizeof line - 1 && *n != '<' && *n != '>') line[k++] = *n;
        line[k] = 0;
        if (*n) n++;
        put("<size=88%%><color=" BLUE ">-</color> %s</size>\n", line);
    }
    put("\n");
    action(get_it, "<color=" GREEN "><b>Get what is ticked</b></color>");
    action(not_now, "<color=#FF7A6B>Not now</color>");
}
static void chat_page(void);
static void quick_page(void);
static int key_row(void), key_under(float x), key_at_(int set);
static void key_press(void), quick_choose(void);

/// One of the small texts of the board: only sent to the game when it changed.
static void show_text(uint32_t h, char *was, size_t room, const char *now_)
{
    if (!strcmp(was, now_)) return;
    snprintf(was, room, "%s", now_);
    void *text = il2_held(h), *a[] = { il2_str(now_) };
    if (il2_alive(text)) il2_call(m_text, text, a);
}

static void draw_tabs(void)
{
    static const float looks[4][4] = { { 0, 0, 0, 0 }, { .14f, .19f, .29f, .97f }, { .46f, .35f, .10f, 1 }, { .16f, .40f, .60f, 1 } };      // not there, a button, the group you are in, the one you point at
    int g = group_of(page);
    for (int i = 0; i < TABS; i++) {
        int there = i <= CLOSE || (i == UP_ ? list_n > SHOW && list_first > 0 : list_n > SHOW && list_first < list_n - SHOW);
        int look = !there ? 0 : over_tab == i || (on_bar && i == g) ? 3 : i == g ? 2 : 1;
        char t[60] = "";
        const char *name = i < GROUPS ? group_names[i] : i == CLOSE ? "Close" : i == UP_ ? "Up" : "Down";
        if (there) snprintf(t, sizeof t, look == 3 ? "<b>%s</b>" : look == 2 ? "<b><color=" GOLD ">%s</color></b>" : "<color=#C4CCD8>%s</color>", name);
        show_text(h_tab[i], shown_tab[i], sizeof shown_tab[i], t);
        void *back = il2_held(h_back[PANELS + i]);
        if (tab_look[i] == look || !il2_alive(back)) continue;
        tab_look[i] = look;
        void *a[] = { (void *)looks[look] };
        il2_call(m_colour, back, a);
    }
}

static void draw(void)
{
    char t[900];
    int g = group_of(page), n = 0;
    // the strip at the top: what you have, and a button for each group
    snprintf(t, sizeof t, "<b><color=" GOLD ">DoggoLeveling</color></b>  <size=65%%><color=" GREY ">" MOD_VERSION "</color></size><pos=46%%>Level %d<pos=62%%><color=" GOLD ">%s coins</color>", pr_level(), num(pr_get("coins")));
    show_text(h_head, shown_head, sizeof shown_head, t);
    // the list on the left: the pages of this group
    n = snprintf(t, sizeof t, "<size=80%%><color=" GREY ">%s</color></size>\n", group_names[g]);
    for (int p = first_of[g]; p < first_of[g + 1] && n < (int)sizeof t - 120; p++)
        n += snprintf(t + n, sizeof t - n, p == page ? "<b><color=" GOLD ">%s</color></b>\n" : "<color=#C4CCD8>%s</color>\n", titles[p]);
    if (first_of[g + 1] - first_of[g] > 1) snprintf(t + n, sizeof t - n, "\n<size=75%%><color=#5A6472>stick left, right:\nthe next page</color></size>");
    if (strcmp(shown_side, t)) side_lines.n = side_lines.age = 0;
    show_text(h_side, shown_side, sizeof shown_side, t);
    // the strip at the bottom
    if (now_s() < note_until) snprintf(t, sizeof t, "<color=" GOLD ">%s</color>", note_text);
    else snprintf(t, sizeof t, "<color=" GREY ">Point and pull the trigger: choose    Stick: move and turn pages    Tap X: choose    %sHold %s: close</color>", config_buttons() == 2 ? "" : "Tap Y: top row    ", config_buttons() == 2 ? "Y" : config_buttons() == 3 ? "both sticks" : "X");
    show_text(h_foot, shown_foot, sizeof shown_foot, t);
    // the page itself
    len = rows = mark_open = lines_out = list_n = 0;
    memset(todo, 0, sizeof todo);
    memset(cell_at, -1, sizeof cell_at);
    put("<size=120%%><b><u>%s</u></b></size>\n\n", titles[page]);
    if (page == HOME) home();
    else if (page == PLAY) play_page();
    else if (page == JOIN) join_page();
    else if (page == GAME_SET) game_set_page();
    else if (page == BOSS_MORE) boss_more_page();
    else if (page == TROPHIES) trophy_page();
    else if (page == ARENAS) arena_page();
    else if (page == LEVELS) level_page();
    else if (page == FOREST) forest_page();
    else if (page == TRAINING) training_page();
    else if (page == UTGARD) utgard_page();
    else if (page == TOWN) town_page();
    else if (page == CAVERN) cavern_page();
    else if (page == PAINTGUNS) gun_page();
    else if (page == DUNGEON) dungeon_page();
    else if (page == GEAR) gear_page();
    else if (page == RACES) race_page();
    else if (page == QUEST_PAGE) quest_page();
    else if (page == STYLE) style_page();
    else if (page == FRIENDS) friend_page();
    else if (page == CLOAKS) cloak_page();
    else if (page == BLADES || page == CAPES) wear_page(page == CAPES);
    else if (page == SHOP) shop();
    else if (page == PET_PAGE) pet_page();
    else if (page == HANDLES || page == GRIPS) skin_page(page == GRIPS);
    else if (page == BOSS) boss_page();
    else if (page == BETTER_BOSSES) looks_page();
    else if (page == FIGHT_PERKS) perk_page(0, FIGHT);
    else if (page == REWARD_PERKS) perk_page(FIGHT, PERKS);
    else if (page == AWARDS) award_page();
    else if (page == STATS) stat_page();
    else if (page == CHAT) chat_page();
    else if (page == QUICK) quick_page();
    else if (page == UPDATES) updates_page();
    else settings();
    if (mark_open) put("</mark>");
    mark_open = 0;
    for (int i = 0; i < rows && i < ROWS; i++) {             // how many lines belong to each row: up to the next one or an empty line
        if (page == AWARDS || row_line[i] < 0) { row_line[i] = -1; continue; }
        int to = len;
        for (int j = i + 1; j < rows && j < ROWS; j++) if (row_line[j] >= 0) { to = row_from[j]; break; }
        row_end[i] = row_line[i];
        for (int p = row_from[i]; p + 1 < to && !(out[p] == '\n' && out[p + 1] == '\n'); p++) if (out[p] == '\n') row_end[i]++;
    }
    draw_tabs();
    if (row >= rows && rows > 0 && !on_bar) { row = rows - 1; next_draw = 0; }      // the page got shorter
    if (!strcmp(out, shown)) return;
    strcpy(shown, out);
    static int was_page, was_lines;                          // the same lines, only another one lit up: they are where they were
    if (was_page != page || was_lines != lines_out) text_lines.n = 0;
    was_page = page;
    was_lines = lines_out;
    text_lines.age = 0;
    void *text = il2_held(h_text), *a[] = { il2_str(out) };
    il2_call(m_text, text, a);
}

static void choose(void)
{
    int was = sure;
    sure = 0;
    if (on_bar) return;                                      // nothing to choose up there
    if (row < 90 && todo[row]) { todo[row](); return; }
    if (page == SHOP) {
        if (pr_get(row ? "own_spear" : "own_boomerang") == 1) note("You own it already");
        else if (row) pr_buy_weapon("own_spear", "The thunder spears are", "Fire them with the buttons shown here");
        else pr_buy_weapon("own_boomerang", "The boomerang is", "Throw it with the buttons shown here");
    }
    else if (page == CHAT) key_press();
    else if (page == QUICK) quick_choose();
    else if (page == PET_PAGE) { if (row >= PET_ROWS) pet_use(row - PET_ROWS); }
    else if (page == QUEST_PAGE) quest_choose(was);
    else if (page == STYLE) style_choose();
    else if (page == FRIENDS) friend_choose(was);
    else if (page == PAINTGUNS) paint_gun_use(row);
    else if (page == GEAR) { if (row < ARMS) arms_use(row); else if (row == ARMS) arms_buy_up(arms_mine()); else if (row == ARMS + 1) arms_use_shield(); else if (row == ARMS + 2) arms_buy_armour(); else arms_buy_item(row - ARMS - 3); }
    else if (page == HANDLES || page == GRIPS) skin_use(skin_at(page == GRIPS, row));
    else if (page == CLOAKS) { if (!row) { page = CAPES; next_draw = 0; } else cloak_use(row - 2); }
    else if (page == BLADES || page == CAPES) { int k = row; for (int i = 0; i < wear_count; i++) if (wears[i].cape == (page == CAPES) && wear_shown(i) && !k--) { wear_use(i); break; } }
    else if (page == FIGHT_PERKS) { if (row < FIGHT) pr_buy(row); else pr_remove_perks(); }
    else if (page == REWARD_PERKS) { if (FIGHT + row < PERKS) pr_buy(FIGHT + row); else pr_remove_perks(); }
    else if (page == SETTINGS && row == 0) pr_set_messages(!pr_messages());
    else if (page == SETTINGS && row == 1) {
        if (!fair_ready()) note("Not possible: %s", fair_why());
        else pr_set_fight(!pr_fight_wanted());
    }
    else if (page == SETTINGS && row < 6) weapon_next_button((row - 2) / 2, (row - 2) % 2);
    else if (page == SETTINGS && row == 6) quality_set((quality() + 1) % QUALITIES);
    else if (page == SETTINGS && row == 8) update_switch();
    else if (page == SETTINGS && row == 9) { page = UPDATES; row = 0; next_draw = 0; }
    else if (page == SETTINGS) { if (was) pr_reset(); else sure = 1; }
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

// ---- the pointer ----

/// Where every line of a text is now, from its top. The game works that out a moment after the text has changed.
static void read_lines(uint32_t h, float mid, float tall, Lines *l)
{
    void *text = il2_held(h), *info = il2_alive(text) ? il2_call(m_info, text, 0) : 0, *arr = info ? il2_ref(info, f_lines) : 0;
    int n = info ? il2_int(info, f_count) : 0;
    if (!arr || !m_value || !f_top || !f_bottom) return;
    if (n > 64) n = 64;
    uint32_t keep = il2_hold(arr);
    float up = 0;
    for (int i = 0; i < n; i++) {
        void *a[] = { &i }, *one = il2_call(m_value, il2_held(keep), a);
        float t = 0, b = 0;
        if (!one) { n = i; break; }
        il2_get(one, f_top, &t);
        il2_get(one, f_bottom, &b);
        if (!i) up = mid + tall / 2 - t;                     // the first line is at the top of its place
        l->top[i] = t + up;
        l->low[i] = b + up;
    }
    il2_drop(keep);
    l->n = n;
}
static int line_at(const Lines *l, float y)
{
    int best = -1;
    float far = .03f;                                        // in between two lines: the nearest
    for (int i = 0; i < l->n; i++) { float d = y > l->top[i] ? y - l->top[i] : y < l->low[i] ? l->low[i] - y : 0; if (d < far) { far = d; best = i; } }
    return best;
}

static void pointer_away(void)
{
    void *a = il2_held(h_beam), *b = il2_held(h_dot);
    if (il2_alive(a)) game_destroy(a);
    if (il2_alive(b)) game_destroy(b);
    il2_drop(h_beam); il2_drop(h_dot);
    h_beam = h_dot = 0;
    pointing = 0;
}
static uint32_t bit(V3 at, V3 half, uint32_t colour)
{
    if (!models_ready()) return 0;
    mesh_start();
    mesh_box(at, half, qturn(0, 0, 0), 0, 1);
    void *mesh = mesh_done(), *mat = mesh ? material_of(&colour, 1, 0) : 0;
    return mat ? il2_hold(thing("DoggoLeveling_Pointer", 0, (V3){ 0, 0, 0 }, mesh, mat)) : 0;
}
int menu_points(void) { return open && pointing; }

/// A beam from your hand to the board. What it is on lights up, and the trigger presses it.
static void pointer(void)
{
    static int hand = 1, was[2];
    static float last_x, last_y;
    int pull[2] = { game_button(0x2000), game_button(0x200000) }, click = 0;
    for (int i = 0; i < 2; i++) { if (pull[i] && !was[i]) { click = hand == i; hand = i; } was[i] = pull[i]; }      // the other hand: first it takes the beam
    void *tr = go_transform(il2_held(h_board)), *r = tr && m_get_rot ? il2_call(m_get_rot, tr, 0) : 0;
    V3 at;
    Q4 turn;
    if (!r || !hand_at(hand, &at, &turn)) { pointer_away(); return; }
    Q4 q = UNBOX(r, Q4), back = { -q.x, -q.y, -q.z, q.w };
    V3 way = qrot(turn, (V3){ 0, 0, 1 }), o = qrot(back, vsub(at, game_pos(tr))), d = qrot(back, way);
    float t = d.z > .05f ? -o.z / d.z : -1, x = o.x + d.x * t, y = o.y + d.y * t;
    int over = over_tab;
    if (t < 0 || t > 6 || fabsf(x) > WIDE / 2 || fabsf(y) > HIGH / 2) { if (pointing) next_draw = 0; pointer_away(); over_tab = -1; return; }
    pointing = 1;
    if (!il2_alive(il2_held(h_beam))) { il2_drop(h_beam); h_beam = bit((V3){ 0, 0, .5f }, (V3){ .0016f, .0016f, .5f }, 0x6BC5FF); }
    if (!il2_alive(il2_held(h_dot))) { il2_drop(h_dot); h_dot = bit((V3){ 0, 0, 0 }, (V3){ .008f, .008f, .003f }, 0xFFC83D); }
    void *beam = go_transform(il2_held(h_beam)), *dot = go_transform(il2_held(h_dot));
    if (beam) { game_place(beam, at, turn); game_scale(beam, (V3){ 1, 1, t }); }
    if (dot) game_place(dot, vadd(at, vmul(way, t - .012f)), q);

    int moved = click || fabsf(x - last_x) + fabsf(y - last_y) > .014f;      // the hand rests: then the stick decides
    if (moved) { last_x = x; last_y = y; }
    over_tab = -1;
    for (int i = 0; i < TABS; i++) {
        float bx, by, bw, bh;
        tab_place(i, &bx, &by, &bw, &bh);
        if (tab_look[i] > 0 && fabsf(x - bx) < bw / 2 && fabsf(y - by) < bh / 2) over_tab = i;
    }
    if (over_tab != over) next_draw = 0;
    if (over_tab >= 0) {
        if (!click) return;
        sfx_me("beep", .2f);
        sure = 0;
        next_draw = 0;
        if (over_tab == CLOSE) { close_menu(); return; }
        if (over_tab < GROUPS) { page = group_page(over_tab, page); row = last_row[page]; on_bar = 0; return; }
        list_first += over_tab == UP_ ? -(SHOW - 2) : SHOW - 2;
        if (list_first > list_n - SHOW) list_first = list_n - SHOW;
        if (list_first < 0) list_first = 0;
        row = list_before + list_first + (over_tab == UP_ ? 0 : SHOW - 1);
        return;
    }
    float mid = (FOOT - HEAD) / 2, tall = HIGH - HEAD - FOOT - .06f;
    static int late;                                         // a pull that came before the new page was measured: it counts a moment later
    if (click && !text_lines.n) late = 12;
    if (late && --late && text_lines.n && !click) { click = moved = 1; late = 0; }
    if (!moved || y > HIGH / 2 - HEAD || y < -HIGH / 2 + FOOT) return;
    if (x < -WIDE / 2 + SIDE) {                              // the list of pages: its first line is the name of the group
        int g = group_of(page), i = line_at(&side_lines, y) - 1;
        if (click && i >= 0 && first_of[g] + i < first_of[g + 1]) { page = first_of[g] + i; row = 0; on_bar = 0; sure = 0; next_draw = 0; sfx_me("beep", .2f); }
        return;
    }
    if (page == AWARDS) { if (click && rows > 0) { row = (row + 1) % rows; next_draw = 0; sfx_me("beep", .2f); } return; }
    int line = line_at(&text_lines, y), on = -1;
    for (int i = 0; i < rows && i < ROWS && line >= 0; i++) if (row_line[i] >= 0 && line >= row_line[i] && line <= row_end[i]) on = i;
    if (on < 0) return;
    if (cells_in(on) > 0) { int c = col_under(x), n = cells_in(on); if (c >= n) c = n - 1; if (c != col) { col = c; next_draw = 0; } }
    if (page == CHAT && on >= 1 && key_at_(-1) != key_under(x)) { key_at_(key_under(x)); next_draw = 0; }
    if (on != row || on_bar) { row = on; on_bar = 0; sure = 0; next_draw = 0; }
    if (click) { sfx_me("beep", .2f); choose(); next_draw = 0; }
}

/// The two bars glide to where they belong. The game says where each line is a moment after the text has changed.
static void marks(double now)
{
    static double was;
    float dt = (float)(now - was), k = dt > .2f ? 1 : 1 - expf(-dt * 22);
    was = now;
    int g = group_of(page), side = page - first_of[g] + 1;
    for (int i = 0; i < MARKS; i++) {
        const Lines *l = i ? &side_lines : &text_lines;
        int a = i ? side : row < ROWS && row < rows ? row_line[row] : -1, b = i ? side : a >= 0 ? row_end[row] : -1, there = !(i == 0 && on_bar) && a >= 0 && b >= a && b < l->n;
        void *back = il2_held(h_back[PANELS + TABS + i]), *tr = il2_alive(back) && back_done[PANELS + TABS + i] ? il2_call(m_tr, back, 0) : 0;
        if (!tr) continue;
        if (there) {
            float y = (l->top[a] + l->low[b]) / 2, h = (l->top[a] - l->low[b]) / 2 + .006f, s = mark_a[i] < .1f ? 1 : k;      // it was not there: right away
            mark_y[i] += (y - mark_y[i]) * s; mark_h[i] += (h - mark_h[i]) * s;
        }
        float want = there ? 1 : l->n ? 0 : mark_a[i];       // not measured yet: it stays where it is
        mark_a[i] += (want - mark_a[i]) * k;
        float x = i ? -WIDE / 2 + SIDE / 2 : SIDE / 2, w = i ? SIDE / 2 - .02f : (WIDE - SIDE) / 2 - .025f;
        static float bar_x, bar_w;                           // in the table only behind the one you are on
        int n = i ? 0 : cells_in(row);
        if (n) { float wide = WIDE - SIDE - .1f; x = SIDE / 2 - wide / 2 + wide * (COL_FROM + COL_STEP * ((col < n ? col : n - 1) + .46f)); w = wide * COL_STEP / 2 - .004f; }
        if (!i) { float g_ = mark_a[0] < .1f || !bar_w ? 1 : k; bar_x += (x - bar_x) * g_; bar_w += (w - bar_w) * g_; x = bar_x; w = bar_w; }
        V3 size = { w / mark_half[i].x, fmaxf(mark_h[i], .001f) / mark_half[i].y, 1 }, at = { x - mark_mid[i].x * size.x, mark_y[i] - mark_mid[i].y * size.y, .024f };
        float c[2][4] = { { .13f, .33f, .52f, .85f * mark_a[i] }, { .42f, .32f, .09f, .8f * mark_a[i] } };
        void *a1[] = { &size }, *a2[] = { &at }, *a3[] = { c[i] };
        il2_call(m_set_scale, tr, a1);
        il2_call(m_set_lpos, tr, a2);
        il2_call(m_colour, back, a3);
    }
}

void menu_tick(void)
{
    if (!ready) return;
    double now = now_s();
    static int with_stick, x_was, seen;                          // left stick click + X fires a spear, so that is not for the menu
    static double held;
    int how = config_buttons(), x = button(X_BUTTON), tap = 0, sticks = how != 1 && how != 2 && button(STICK) && button(RSTICK);
    int want = sticks || (how == 2 ? button(Y_BUTTON) : how != 3 && x);
    if (x && !seen) { seen = 1; say("the X button works"); }
    if (x && !open && button(STICK) && !sticks) with_stick = 1;
    if (!x) with_stick = 0;
    if (with_stick) held = -1;
    else if (!want) { if (x_was && !x && held >= 0 && held < 1e17) tap = 1; held = 0; }
    else if (held == 0) held = now;
    else if (held > 0 && held < 1e17 && now - held >= HOLD) {
        held = 1e18;                                             // done with this press
        if (open) close_menu(); else open_menu();
    }
    if ((how == 2 || how == 3) && x_was && !x) tap = 1;
    x_was = x;
    static double tried_;
    if (update_asks() && !open && !in_room && now > tried_ && !dead_or_grabbed()) {      // not in the middle of a fight with others
        tried_ = now + 2;
        if (il2_alive(eyes()) && update_window()) { open_menu(); if (open) { page = UPDATES; row = on_bar = 0; sfx_me("beep", .3f); } }
    }
    static int told_;
    if (!update_asks()) told_ = 0; else if (in_room && !told_) { told_ = 1; note("Something new is out. See the menu: Settings, Updates"); }
    if (config_open) { config_open = 0; if (!open) open_menu(); }   // from the loader's own menu
    if (!open) return;
    if (!il2_alive(il2_held(h_board)) || !il2_alive(il2_held(h_text))) { close_menu(); return; }      // another level was loaded

    int go = pushed(1, RIGHT, now) - pushed(0, LEFT, now), step = pushed(3, DOWN, now) - pushed(2, UP, now), before = page;
    static int y_was;
    int y = how != 2 && button(Y_BUTTON), top = y && !y_was;
    y_was = y;
    if (go || step || top) { sure = 0; next_draw = 0; sfx_me("pop", .12f); }
    if (top) on_bar = !on_bar;                               // Y: to the top row and back
    else if (on_bar) {                                       // on the top row: a whole group at a time
        if (go) page = group_page((group_of(page) + go + GROUPS) % GROUPS, page);
        else if (step) { on_bar = 0; if (step < 0 && rows > 0) row = rows - 1; }
    }
    else if (go && grid_row() && (go > 0 ? col < cells_in(row) - 1 : col > 0 && cells_in(row) > 1)) { if (col >= cells_in(row)) col = cells_in(row) - 1; col += go; }      // in the table: the one next to it
    else if (go && key_row()) key_at_((key_at_(-1) + go + 10) % 10);      // on the keys: the next letter
    else if (go) page = (page + go + PAGES) % PAGES;
    else if (step) { if (row + step < 0) on_bar = 1; else if (row + step >= rows) row = 0; else row += step; }      // up from the first line: the top row. Down from the last: the first
    if (page != before) { row = last_row[page]; col = 0; }
    float mid_ = (FOOT - HEAD) / 2, tall_ = HIGH - HEAD - FOOT - .06f;
    if (text_lines.age++ == 3 || (!text_lines.n && text_lines.age > 3)) read_lines(h_text, mid_, tall_, &text_lines);
    if (side_lines.age++ > 2 && !side_lines.n) read_lines(h_side, mid_, tall_, &side_lines);
    pointer();
    if (!open) return;
    if (tap && !on_bar) sfx_me("beep", .2f);
    if (tap) { choose(); next_draw = 0; }
    last_in[group_of(page)] = page;
    if (page != CHAT) last_row[page] = row;
    size_back();
    marks(now);
    if (now < next_draw) return;
    draw();
    next_draw = now + .5;
}

#include "notice.inc"
static int key_at_(int set) { if (set >= 0) key_at = set; return key_at; }
