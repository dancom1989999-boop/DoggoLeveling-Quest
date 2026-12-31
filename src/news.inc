// The window about a new version. Part of menu.c. It opens by itself the moment there is one, whatever you are doing, and stays until you have pressed Update now or
// Not now: what is new, what you can take, what happens then. While it is loaded it shows how far it is, and at the end that the game must be started again. The same as News.cs of the PC mod.

#define NW 1260.f
static Board news;
static int news_at, news_n, news_seen_ready;
static float news_scale = 1, news_high;
static double news_draw, news_calm;
static struct { float x, y, w, h; void (*press)(void); int part; } news_hot[6];
enum { N_NONE, N_ASK, N_LOAD, N_READY, N_TROUBLE };
static int news_kind(void) { return update_asks() ? N_ASK : update_percent(0) >= 0 || update_percent(1) >= 0 || update_percent(2) >= 0 ? N_LOAD : *update_trouble() ? N_TROUBLE : update_is_ready(0) || update_is_ready(1) || update_is_ready(2) ? N_READY : N_NONE; }
static int news_has(int i) { return i == 1 ? maps_in() : i == 2 ? bosspak_in() : 1; }      // is this part on the headset already

static void news_away(void)
{
    if (news_on) pointer_away();
    news_on = 0;
    board_gone(&news);
}
static void news_done(void) { update_seen(); news_away(); }
static void news_later(void) { update_not_now(); news_away(); }
static void news_take(void) { update_get(); news_draw = 0; }
static void news_button(float x, float y, float w, float h, const char *text, int pic, int strong, void (*press)(void))
{
    int i = news_n, lit = news_at == i;
    if (i >= 6) return;
    news_hot[i].x = x; news_hot[i].y = y; news_hot[i].w = w; news_hot[i].h = h; news_hot[i].press = press; news_hot[i].part = -1;
    news_n++;
    board_box(x, y, w, h, 16, lit ? SHEET : strong ? 0x4C8F3BFF : 0x2F463BFF);
    float n = board_wide(text, 40, F_BOLD) + 54, at = x + (w - n) / 2;
    board_pic(pic, at, y + h / 2 - 19, 38, 38, lit ? INK : strong ? 0xFFFFFFFF : BRASS);
    board_text(at + 54, y + h / 2 + 14, 40, F_BOLD, lit ? INK : 0xFFFFFFFF, text);
}
/// One step of what happens next: its number, and what it is.
static float news_step(float x, float y, float w, int n, const char *text)
{
    char s[4];
    snprintf(s, sizeof s, "%d", n);
    board_box(x, y, 42, 42, 21, 0x3A5549FF);
    board_mid(x + 21, y + 31, 28, F_BOLD, PAPER, s);
    float h = board_words(x + 60, y + 2, w - 60, 29, 38, F_TEXT, PAPER, text, 1);
    return y + fmaxf(h + 10, 52);
}

static void news_draw_all(void)
{
    static const char *const part_[3] = { "DoggoLeveling", "Doggo Maps", "Doggo Bosses" };
    static const int part_pic[3] = { P_I_PAW, P_I_MAPS, P_I_BOSS };
    char s[200];
    int kind = news_kind(), parts = update_offered(0) + update_offered(1) + update_offered(2), only = update_offered(0) ? 0 : update_offered(1) ? update_offered(2) ? 3 : 1 : 2;      // only: what is offered without the mod. 1 the maps, 2 the bosses, 3 both
    int choose = parts > 1, fresh = !update_offered(0), was = update_is_ready(1) && update_is_ready(2) ? 3 : update_is_ready(1) ? 1 : 2;
    for (int i = 1; i < 3; i++) if (update_offered(i)) { if (!news_has(i)) choose = 1; else fresh = 0; }      // fresh: only parts that were not here at all, they start by themselves
    for (int pass = 0; pass < 2; pass++) {                   // first how high it is, then for real
        float x = 56, w = NW - 112, y = 46, h = news_high;
        news_n = 0;
        board_start();
        if (pass) {
            board_shade(20, 30, NW - 40, h - 40, 120, 0x00000090);
            board_box(0, 0, NW, h, 34, 0x8A6532FF);
            board_box(6, 6, NW - 12, h - 12, 29, CLOTH);
            board_box(6, 6, NW - 12, 132, 29, DEEP);
            board_box(6, 80, NW - 12, 58, 0, DEEP);
        }
        board_pic(kind == N_READY ? P_I_CHECK : kind == N_TROUBLE ? P_I_WARN : P_I_GET, x, y, 58, 58, kind == N_READY ? GREEN_ : kind == N_TROUBLE ? RED_ : BRASS);
        board_text(x + 80, y + 48, 64, F_HEAD, PAPER, kind == N_READY ? update_is_ready(0) ? "The new version is here" : was == 1 ? "The new maps are here" : was == 2 ? "Doggo Bosses is here" : "Doggo Maps and Bosses are here" : kind == N_LOAD ? "It is on its way" : kind == N_TROUBLE ? "It could not be loaded" : !only ? "A new version is out" : only == 1 ? maps_in() ? "New maps are out" : "The better maps are ready for you" : only == 2 ? bosspak_in() ? "New Doggo Bosses is out" : "Doggo Bosses is ready for you" : "Something new is out");
        y = 172;
        if (kind == N_ASK) {
            if (update_offered(0)) {
                float e = board_text(x, y + 34, 34, F_TEXT, QUIET, "You have " MOD_VERSION) + 20;
                board_pic(P_I_ARROW, e, y + 10, 30, 30, BRASS);
                snprintf(s, sizeof s, "you get %s", update_new(0));
                board_text(e + 50, y + 34, 34, F_BOLD, GREEN_, s);
                y += 66;
            }
            const char *n = update_news();
            if (*n) {
                board_text(x, y + 36, 46, F_HEAD, PAPER, "What is new");
                y += 54;
                for (int i = 0; i < 6 && *n && *n != '\n'; i++) {     // plain text only
                    char line[180] = "- ";
                    int k = 2;
                    for (; *n && *n != '\n'; n++) if (k < (int)sizeof line - 1 && *n != '<' && *n != '>') line[k++] = *n;
                    line[k] = 0;
                    if (*n) n++;
                    y += board_words(x, y, w, 30, 39, F_TEXT, PAPER, line, 1) + 6;
                }
                y += 10;
            }
            if (choose) {
                board_text(x, y + 36, 46, F_HEAD, PAPER, "What you want");
                y += 54;
                for (int i = 0; i < 3; i++) {
                    if (!update_offered(i)) continue;
                    int k = news_n, lit = news_at == k;
                    news_hot[k].x = x; news_hot[k].y = y; news_hot[k].w = w; news_hot[k].h = 84; news_hot[k].press = 0; news_hot[k].part = i;
                    news_n++;
                    board_box(x, y, w, 84, 14, lit ? SHEET : CARD);
                    board_pic(part_pic[i], x + 22, y + 22, 40, 40, lit ? INK : BRASS);
                    snprintf(s, sizeof s, "%s %s", part_[i], update_new(i));
                    float e = board_text(x + 84, y + 54, 35, F_TEXT, lit ? INK : PAPER, s);
                    snprintf(s, sizeof s, i == 1 && !maps_in() ? "%d MB, five better maps" : i == 2 && !bosspak_in() ? "%d MB, the bosses that come with a flare" : "%d MB", update_mb(i));
                    board_text(e + 22, y + 53, 28, F_TEXT, lit ? INK2 : QUIET, s);
                    toggle(x + w - 22, y + 42, update_ticked(i), lit);
                    y += 94;
                }
                y += 10;
            }
            board_text(x, y + 36, 46, F_HEAD, PAPER, "What happens then");
            y += 58;
            int mb = 0;
            for (int i = 0; i < 3; i++) if (update_offered(i) && update_ticked(i)) mb += update_mb(i);
            snprintf(s, sizeof s, "It loads %d MB while you go on playing.", mb);
            y = news_step(x, y, w, 1, s);
            y = news_step(x, y, w, 2, "A window like this one tells you when it is ready.");
            y = news_step(x, y, w, 3, !fresh ? "Close the game and start it again: that is all. Your level, coins and settings stay." : only == 1 ? "The maps start by themselves. You switch them on in the menu, under Maps." : only == 2 ? "The bosses are there by themselves. The host calls them with a flare, or in the menu, under Bosses." : "Both are there by themselves: the maps in the menu under Maps, the bosses under Bosses.");
            y += 16;
            news_button(x, y, w * .58f, 100, "Update now", P_I_GET, 1, news_take);
            news_button(x + w * .58f + 16, y, w * .42f - 16, 100, "Not now", P_I_CLOSE, 0, news_later);
            y += 116;
            board_text(x, y + 26, 26, F_TEXT, QUIET, "Not now: it asks again the next time you start the game. You find it in Settings, Updates.");
            y += 50;
        } else if (kind == N_LOAD) {
            for (int i = 0; i < 3; i++) {
                int p = update_percent(i), done = update_is_ready(i);
                if (p < 0 && !done && !(i && update_ticked(i))) continue;
                board_text(x, y + 36, 36, F_TEXT, PAPER, part_[i]);
                if (done) snprintf(s, sizeof s, "ready"); else if (p < 0) snprintf(s, sizeof s, "comes after it"); else snprintf(s, sizeof s, "%d%%", p);
                board_right(x + w, y + 36, 36, F_BOLD, done ? GREEN_ : BRASS, s);
                bar(x, y + 56, w, 20, done ? 1 : p / 100.f, CARD, done ? GREEN_ : BRASS);
                y += 104;
            }
            y += board_words(x, y, w, 30, 39, F_TEXT, QUIET, "You can close this window and go on playing. It opens again when everything is ready. If you leave the game before that, it goes on where it stopped.", 1) + 26;
            news_button(x, y, w, 96, "Go on playing", P_I_CHECK, 1, news_away);
            y += 116;
        } else {
            char why[420];
            snprintf(why, sizeof why, "%s\n\nLook if your internet works. It tries again by itself in a quarter of an hour, and goes on where it stopped.", update_trouble());
            y += board_words(x, y, w, 34, 44, F_TEXT, PAPER, kind == N_TROUBLE ? why : update_is_ready(0) ? "Close the game and start it again, and you have it. Until then everything goes on as it was." : update_came() == 1 ? "You can use them right now: switch them on in the menu, under Maps." : update_came() == 2 ? "You can call them right now: with a flare, or in the menu, under Bosses." : update_came() ? "You can use them right now: the maps in the menu under Maps, the bosses under Bosses." : was == 1 ? "The new maps are there the next time you start the game." : "It is there the next time you start the game.", 1) + 26;
            news_button(x, y, w, 96, "All right", P_I_CHECK, 1, news_done);
            y += 116;
        }
        news_high = y + 6;
    }
    board_show(&news, "DoggoLeveling_News", NW, news_high, 510, 0);
}

/// asked: from the menu. Otherwise it opens by itself.
static void news_open(int asked)
{
    if (!news_kind() || !eyes()) return;
    if (open) close_menu();
    if (asked || update_asks()) { update_window(); shut_game_menu(); }
    news_at = -1;
    news_draw_all();
    if (!place_board(&news, AWAY, .02f, &news_scale)) { board_gone(&news); return; }
    news_on = 1;
    news_draw = 0;
    sfx_me("beep", .3f);
}

/// The menu of the game is open from the first second in the level the game starts with. Only one that you have opened yourself is in the way: it was shut before.
static int own_game_menu(void)
{
    static void *level;
    static int was_shut;
    void *pc = walker();                                     // another level has another one
    if (pc != level) { level = pc; was_shut = 0; }
    if (!game_menu()) { was_shut = 1; return 0; }
    return was_shut;
}

/// It waits for an answer: nothing else closes it, and no menu opens over it.
static int news_must(void) { return news_on && update_asks(); }
/// In front of you again, when you have turned away from it or it is far off.
static void news_follow(double now)
{
    static double lost;
    void *eye = eyes(), *tr = go_transform(il2_held(news.go));
    if (!eye || !tr) return;
    V3 e = game_pos(eye), f = game_forward(eye), b = game_pos(tr);
    V3 to = vsub(b, e);
    float far = vlen(to);
    f.y = to.y = 0;
    int gone = far > 3 || vdot(vunit(f), vunit(to)) < .42f;
    if (!gone) { lost = 0; return; }
    if (!lost) lost = now;
    if (now - lost < .7) return;
    lost = 0;
    place_board(&news, AWAY, .02f, &news_scale);
}

static void news_tick(double now, int tap)
{
    static int was_ready;
    static V3 stood;
    int kind = news_kind(), done = kind == N_READY || kind == N_TROUBLE, must = update_asks(), dead = dead_or_grabbed();
    int busy = !must && (dead || games_on() || frost_here() || ape_here() || bosses_rushing() || race_on());
    if (!done) was_ready = news_seen_ready = 0;
    int wants = must || (done && !was_ready && !news_seen_ready);
    if (!must && (news_on || wants)) busy = busy || own_game_menu();
    if (news_on) {
        if (!board_there(&news) || busy || open || !news_kind()) { news_away(); return; }      // another level, or a fight. As long as it needs an answer it comes again at once
        if (must) news_follow(now);
        float x, y;
        int click, at = -1;
        if (aim(&news, news_scale, &x, &y, &click)) {
            for (int i = 0; i < news_n; i++) if (inside_(x, y, news_hot[i].x, news_hot[i].y, news_hot[i].w, news_hot[i].h)) at = i;
            if (at != news_at) { news_at = at; news_draw = 0; }
            if (click && at >= 0) {
                sfx_me("beep", .3f);
                if (news_hot[at].press) news_hot[at].press(); else update_flip(news_hot[at].part);
                news_draw = 0;
                if (!news_on) return;
            }
        }
        if (tap && done) { news_done(); return; }
        if (now >= news_draw) { news_draw_all(); news_draw = now + .5; }
        return;
    }
    static double next_try;
    if (!wants || busy || dead || !game_player()) { news_calm = 0; return; }
    if (must) { if (now >= next_try) { next_try = now + 1; news_open(0); } return; }      // at once, whatever you are doing
    if (open) { news_calm = 0; return; }
    V3 at;                                                   // not while you fly or run. Whether you are on the ground can't be asked: in the levels for one player the game does not know it
    if (!my_place(&at)) return;
    if (!news_calm || vdist(at, stood) > 1.2f) { news_calm = now; stood = at; }
    if (now - news_calm < 2) return;
    was_ready = news_seen_ready = 1;
    news_open(0);
}
