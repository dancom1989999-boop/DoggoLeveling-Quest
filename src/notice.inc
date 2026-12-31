// The messages you see while you play, and the chat. Part of menu.c. The same as Notice.cs of the PC mod: which ones are left out, the colours
// and what a chat message may hold have to stay the same in both.

// ---- which ones are needed ----

static int notice_small(const char *s)
{
    static const char *const small[] = {
        "In his eyes!", "Its eyes! It", "Reloaded: ", "Lucky! +", "the forest goes on behind", "Welcome to ", " died: ", "does not see the wall torn", "night sky can't be shown",
        "The wall can't be torn open on", " is in your clan too", "Checkpoint ", " finished the ", "heart in the pot", "You are healthy already", "You now use", "Back to your own",
        " follows you now", "Your pet went home", "You wear the ", "only the better look", "The better look on its own", "Graphics: ", "you fight with: ", "Your paint gun is ", "The shield is ",
        "is being loaded in the background", "Better bosses: ", "Bosses come out of the ground here", "Back to the game's place", "Normal bosses", "Hard bosses: ", "Three new challenges", "Only old titans: " };
    int n = (int)strlen(s), k = n;
    if (strstr(s, "Go to ")) return 0;                       // it says what to do
    while (k > 0 && ((s[k - 1] >= '0' && s[k - 1] <= '9') || s[k - 1] == ',')) k--;
    if (k < n && k > 1 && s[k - 1] == ' ' && (s[k - 2] == '!' || (k == 5 && !strncmp(s, "Rune", 4)))) return 1;      // the number of a hit
    if (*s == '+' || (n > 4 && !strcmp(s + n - 4, ": on")) || (n > 5 && !strcmp(s + n - 5, ": off"))) return 1;
    if (strstr(s, " knocked out ") && strncmp(s, "You ", 4)) return 1;
    for (unsigned i = 0; i < sizeof small / sizeof *small; i++) if (strstr(s, small[i])) return 1;
    return 0;
}
static int only_digits(const char *s);
/// Without the tips only results come: levels, rewards, who won, that something is locked, and in a game what its players have to know.
static int notice_result(const char *s)
{
    static const char *const results[] = { "Level ", "level ", "beaten", " won", "won ", "cleared", "Your best", "New best", "best time", "award", "STRIKE", "gave you", "coins", "You are out", "You got ", "got you", "locked", "don't count", "admin", "Welcome back", "The time is over", "has left", "are off until", "work again", "quest done", "brought you here", "could not", "Wave ", "The horde" };
    if (only_digits(s) || ((games_on() || games_unfair() || inside() || race_on()) && !frost_here())) return 1;
    for (unsigned i = 0; i < sizeof results / sizeof *results; i++) if (strstr(s, results[i])) return 1;
    return 0;
}
int notice_wanted(const char *s) { return (pr_get("set_tips") == 1 || notice_result(s)) && (pr_get("set_small") == 1 || !notice_small(s)); }
/// And a sentence that says which button to press or where to go is left out of those too, also in a game: "Your turn! Take the ball with a grip button" is only "Your turn!" then.
/// 0: nothing is left of it.
int notice_rest(char *s)
{
    static const char *const how[] = { "rigger", " grip", "thumbstick", " flare", "Menu: ", "menu, Play", "Stand at", "Stand on", "Cut ", "Buy ", "Bring ", "Jump from", "Gold = ", "Don't fall", "run into the ball", "hit the ball", "Touch it", "pistol" };
    char left[200], one[200];
    int from = 0, o = 0;
    if (pr_get("set_tips") == 1) return 1;
    *left = 0;
    for (int i = 0; s[i]; i++) {
        if (s[i + 1] && !(s[i + 1] == ' ' && (s[i] == '.' || s[i] == '!' || s[i] == '?'))) continue;
        while (s[from] == ' ') from++;
        snprintf(one, sizeof one, "%.*s", i + 1 - from, s + from);
        from = i + 1;
        int bad = 0;
        for (unsigned k = 0; k < sizeof how / sizeof *how; k++) if (strstr(one, how[k])) bad = 1;
        if (!bad) o += snprintf(left + o, sizeof left - o, "%s%s", o ? " " : "", one);
    }
    strcpy(s, left);                                         // it only gets shorter
    return *s != 0;
}

// ---- the cards ----

static struct { char text[200], same[200]; double until; } cards[3];
static int card_n, cards_new, chat_new;

static int only_digits(const char *s) { for (; *s; s++) if (!strchr("0123456789.,:", *s)) return 0; return 1; }
void notice_add(const char *s)
{
    char same[200];
    int n = 0, i = 0;
    if (!*s) return;
    for (const char *p = s; *p && n < 199; p++) { int d = strchr("0123456789.,:", *p) != 0; if (!d) same[n++] = *p; else if (!n || same[n - 1] != '#') same[n++] = '#'; }
    same[n] = 0;
    while (i < card_n && strcmp(cards[i].same, same)) i++;
    if (i == card_n) {
        if (card_n == 3) { memmove(cards, cards + 1, sizeof *cards * 2); card_n--; }
        i = card_n++;
        strcpy(cards[i].same, same);
    }
    snprintf(cards[i].text, sizeof cards[i].text, "%s", s);
    cards_new = 1;
    cards[i].until = now_s() + (only_digits(s) ? 1.1 : fmin(7, fmax(2.5, 1.8 + strlen(s) * .05)));
}

static int any_of(const char *s, const char *const *of) { for (; *of; of++) if (strstr(s, *of)) return 1; return 0; }
static uint32_t fade(uint32_t c, float a) { return (c & 0xFFFFFF00) | (uint32_t)((c & 255) * clamp01(a)); }
#define CARDS_W 780.f
#define CARDS_H 520.f
/// One card: the first sentence in colour, the rest below it. y: its top. Returns how high it is.
static float card_draw(float y, const char *s, float a)
{
    static const char *const good[] = { "coins", "Level ", "beaten", "won", "cleared", "Your best", "New best", "award", "STRIKE", "gave you", "is ready", 0 };
    static const char *const bad[] = { "Careful", "don't count", "You are out", "are off until", "stuck", "slow", "got you", "less", "lose", "Empty", "Outside", "outside", "escaping", "Roots! ", "Get off", "You are down", "can't", "Back to the door", "locked", 0 };
    int is_bad = any_of(s, bad), is_good = !is_bad && any_of(s, good), n = (int)strlen(s), cut = -1;
    uint32_t c = is_bad ? RED_ : is_good ? BRASS : BLUE_;
    if (only_digits(s)) {                                    // a countdown: only the number
        board_shade(CARDS_W / 2 - 70, y + 20, 140, 90, 130, fade(0x00000088, a));
        board_mid(CARDS_W / 2, y + 108, 120, F_HEAD, fade(c, a), s);
        return 130;
    }
    for (int i = 4; i < n - 4 && i < 80; i++) if ((s[i] == '!' || s[i] == '.' || s[i] == '?') && s[i + 1] == ' ') { cut = i; break; }
    char first[200];
    snprintf(first, sizeof first, "%.*s", cut < 0 ? n : cut + 1, s);
    const char *more = cut < 0 ? "" : s + cut + 2;
    float most = CARDS_W - 110, w1 = fminf(board_wide(first, 33, F_BOLD), most), w2 = *more ? fminf(board_wide(more, 27, F_TEXT), most) : 0, w = fmaxf(w1, w2) + 2;
    float h1 = board_words(0, 0, w, 33, 40, F_BOLD, 0, first, 0), h2 = *more ? board_words(0, 0, w, 27, 35, F_TEXT, 0, more, 0) : 0, h = h1 + h2 + 28, x = (CARDS_W - w - 98) / 2;
    board_box(x, y, w + 98, h, 14, fade(0x101A16E0, a));
    board_box(x, y + 10, 6, h - 20, 3, fade(c, a));
    board_pic(is_bad ? P_I_WARN : is_good ? strstr(s, "coins") ? P_COIN : P_I_TROPHY : P_I_BELL, x + 22, y + 14, 36, 36, is_good && strstr(s, "coins") ? fade(0xFFFFFFFF, a) : fade(c, a));
    board_words(x + 76, y + 13, w, 33, 40, F_BOLD, fade(c, a), first, 1);
    if (*more) board_words(x + 76, y + 13 + h1, w, 27, 35, F_TEXT, fade(PAPER, a), more, 1);
    return h;
}

// ---- something in front of your eyes that goes with your head; nothing hides it ----

typedef struct { V3 at; float w, h; Board b; int bare; } Panel;      // at: from your eyes, the middle of its top edge
static Panel panel_card = { .at = { 0, .27f, 1.15f }, .w = CARDS_W, .h = CARDS_H }, panel_chat = { .at = { -.36f, -.15f, 1.1f }, .w = 620, .h = 330 };

/// Shows what was drawn since board_start. The first time it is put in its place.
static void panel_show(Panel *p, const char *name)
{
    int there = board_there(&p->b);
    void *go = board_show(&p->b, name, p->w, p->h, 600, 1);
    if (there || !go) return;
    void *eye = eyes(), *r = eye ? il2_call(m_get_rot, eye, 0) : 0;
    if (!r) { board_gone(&p->b); return; }
    Q4 turn = UNBOX(r, Q4), look = qlook(p->at);
    V3 low = qrot(look, (V3){ 0, -p->h / 2000, 0 });
    void *tr = go_transform(il2_held(p->b.go));
    game_place(tr, vadd(game_pos(eye), qrot(turn, vadd(p->at, low))), qmul(turn, look));
    unsigned char yes = 1;
    void *a[] = { eye, &yes };
    il2_call(m_set_parent, tr, a);
}
static void panel_gone(Panel *p) { if (p->b.go) board_gone(&p->b); }

// ---- the chat ----

#define CHAT_LONG 100
static struct { char who[24], text[CHAT_LONG + 1]; double at; int mine; } chat_all[12];
static int chat_n, muted[32], muted_n, was_room;
static char draft[CHAT_LONG + 1];
static double next_chat;
static const char *const quick[] = { "Hello!", "Yes", "No", "Thanks!", "Help me!", "Follow me", "Wait for me", "Let's fight a boss", "Let's play a game", "Behind you!", "Good job!", "I have to go, bye!" };
#define QUICKS 12
static const char *const keys[4] = { "1234567890", "QWERTYUIOP", "ASDFGHJKL'", "ZXCVBNM,.?" };

int chat_on(void) { return pr_get("set_nochat") != 1; }
static int is_muted(int actor) { for (int i = 0; i < muted_n; i++) if (muted[i] == actor) return i + 1; return 0; }
static void chat_mute(int actor) { int k = is_muted(actor); if (k) muted[k - 1] = muted[--muted_n]; else if (muted_n < 32) muted[muted_n++] = actor; }
static int chat_readers(void) { int n = 0; for (int i = 0; i < people_n; i++) n += !people[i].mine && people[i].has_mod; return n; }

static void chat_keep(const char *who, const char *s, int mine)
{
    if (chat_n == 12) { memmove(chat_all, chat_all + 1, sizeof *chat_all * 11); chat_n--; }
    snprintf(chat_all[chat_n].who, sizeof chat_all[0].who, "%s", who);
    snprintf(chat_all[chat_n].text, sizeof chat_all[0].text, "%s", s);
    chat_all[chat_n].at = now_s();
    chat_all[chat_n++].mine = mine;
    chat_new = 1;
    next_draw = 0;
}

/// Plain letters only, no tags and no line breaks.
static void chat_plain(const char *s, char *o, int size)
{
    int n = 0;
    for (; *s && n < size - 1; s++) if (*s >= 32 && *s < 127 && *s != '<' && *s != '>' && *s != '\\' && !(*s == ' ' && (!n || o[n - 1] == ' '))) o[n++] = *s;
    while (n && o[n - 1] == ' ') n--;
    o[n] = 0;
}

// Every message has a number, and "hi", which everybody says every few seconds, tells how many I have written. Whoever is missing one asks for it:
// so nobody misses a message, also not somebody who came in later, or whose game was still loading the level.
#define CHAT_KEPT 8
static char my_said[CHAT_KEPT][CHAT_LONG + 1];               // number k is in place k % 8
static int my_count;
static struct { int actor, last; unsigned have; } chat_got[32];      // have: bit 0 is the last one, bit 1 the one before it
int chat_sent(void) { return my_count; }
int chat_tail(void) { return my_count > CHAT_KEPT ? my_count - CHAT_KEPT + 1 : my_count > 0; }
static int got_of(int from)
{
    static int next;
    for (int i = 0; i < 32; i++) if (chat_got[i].actor == from) return i;
    int i = next++ % 32;
    chat_got[i].actor = from; chat_got[i].last = 0; chat_got[i].have = 0;
    return i;
}
static int chat_have(int i, int k) { int d = chat_got[i].last - k; return d >= 0 && (d > 31 || chat_got[i].have >> d & 1); }
void chat_hi(int from, int count, int tail)
{
    if (!chat_on() || count <= 0 || tail <= 0 || is_muted(from) || !net_allowed(from, NET_CHATHI, 2)) return;
    int i = got_of(from);
    for (int k = tail > count - CHAT_KEPT + 1 ? tail : count - CHAT_KEPT + 1; k <= count; k++) if (!chat_have(i, k)) { net_msg(1, from, "chatmiss", "i", k); return; }
}
void chat_asked(int from, int first)
{
    if (!chat_on() || !net_allowed(from, NET_CHATMISS, 3)) return;
    for (int k = chat_tail(); k > 0 && k <= my_count; k++) if (k >= first) net_msg(1, from, "chat", "si", my_said[k % CHAT_KEPT], k);
}

static int chat_write(const char *raw)
{
    char s[CHAT_LONG + 1];
    chat_plain(raw, s, sizeof s);
    if (!*s) { note("Write something first"); return 0; }
    if (!chat_on()) { note("The chat is off"); return 0; }
    if (!in_room) { note("You are in no server, so nobody can read it"); return 0; }
    if (now_s() < next_chat) { note("Not so fast"); return 0; }
    next_chat = now_s() + 1.5;
    my_count++;
    snprintf(my_said[my_count % CHAT_KEPT], sizeof my_said[0], "%s", s);
    net_msg(1, 0, "chat", "si", s, my_count);
    chat_keep("You", s, 1);
    if (!chat_readers()) note("Nobody here has DoggoLeveling yet. Who joins with it still gets your message");
    return 1;
}

void chat_heard(int from, void *text, int number)
{
    char raw[202], s[CHAT_LONG + 1], who[24];
    if (!chat_on() || is_muted(from)) return;
    if (number > 0) {
        int i = got_of(from);
        if (chat_have(i, number)) return;                    // I have that one
        if (number > chat_got[i].last) { int d = number - chat_got[i].last; chat_got[i].have = (d > 31 ? 0 : chat_got[i].have << d) | 1; chat_got[i].last = number; }
        else chat_got[i].have |= 1u << (chat_got[i].last - number);
    }
    if (!net_few(from, NET_CHAT, 10, 8)) return;
    text_plain(text, raw, sizeof raw);
    chat_plain(raw, s, sizeof s);
    if (!*s) snprintf(s, sizeof s, "(letters that can't be shown here)");
    chat_plain(person_name(from), who, 21);
    if (!*who) snprintf(who, sizeof who, "Player %d", from);
    chat_keep(who, s, 0);
    if (open && page != CHAT) note("%s: %s", who, s);
}

static void key_press(int k)
{
    int n = (int)strlen(draft);
    if (k == 1000) { *draft = 0; return; }                   // clear, delete
    if (k == 1001) { if (n) draft[n - 1] = 0; return; }
    if (n >= CHAT_LONG) { note("That is as long as it can be"); return; }
    int start = n == 0 || (n > 1 && draft[n - 1] == ' ' && strchr(".?", draft[n - 2]));
    if (k >= 'A' && k <= 'Z' && !start) k += 32;             // a capital only at the start of a sentence
    draft[n] = (char)k;
    draft[n + 1] = 0;
}
static void chat_send(void) { if (chat_write(draft)) *draft = 0; }
static void chat_page(void)
{
    for (int i = chat_n > 5 ? chat_n - 5 : 0; i < chat_n; i++) words("<b><color=%s>%s</color></b>  <color=#F2E8D0>%s</color>", chat_all[i].mine ? GREEN : BLUE, chat_all[i].who, chat_all[i].text);
    if (!chat_n) words("No messages yet.");
    thing_to(chat_send, "%s_", strlen(draft) > 52 ? draft + strlen(draft) - 50 : draft); face(P_I_SEND); value("Send"); if (*draft) loud(); does("Press to send it");
    tiles(10, 80);
    for (int r = 0; r < 4; r++) for (int i = 0; i < 10; i++) { thing_n(key_press, keys[r][i], "%c", keys[r][i]); last()->kind = K_KEY; does("Press for this letter"); }
    tiles(3, 80);
    thing_n(key_press, ' ', "Space"); last()->kind = K_KEY; does("Press for a space");
    thing_n(key_press, 1001, "Delete"); last()->kind = K_KEY; does("Press to take the last letter away");
    thing_n(key_press, 1000, "Clear"); last()->kind = K_KEY; does("Press to take all of it away");
    tiles(1, 0);
    about(P_I_CHAT, "Chat", "%s%d other player%s here can read this. Only players with DoggoLeveling can.\n\nNever tell anyone your real name, address, school or passwords. You can mute people on the page Quick messages.", in_room ? "" : "You are in no server.\n\n", chat_readers(), chat_readers() == 1 ? "" : "s");
}

static void chat_switch(void) { pr_put("set_nochat", chat_on()); }
static void small_switch(void) { pr_put("set_small", pr_get("set_small") != 1); }
static void quick_say(int i) { chat_write(quick[i]); }
static void quick_page(void)
{
    tiles(2, 74);
    for (int i = 0; i < QUICKS; i++) { thing_n(quick_say, i, "%s", quick[i]); face(P_I_MESSAGE); does("Press to say it"); }
    tiles(1, 0);
    head("What you see");
    thing_to(chat_switch, "Chat"); face(P_I_CHAT); turned(chat_on());
    thing_to(small_switch, "Small messages too"); face(P_I_BELL); turned(pr_get("set_small") == 1); tip("Off: the ones that most people don't need are left out.");
    int any = 0;
    for (int i = 0; i < people_n; i++) if (!people[i].mine && people[i].has_mod) {
        char who[24];
        if (!any++) head("Who you hear");
        chat_plain(person_name(people[i].actor), who, 21);
        thing_n(chat_mute, people[i].actor, "%s", who); face(is_muted(people[i].actor) ? P_I_MUTE : P_I_ME); turned(!is_muted(people[i].actor)); does(is_muted(people[i].actor) ? "Press to hear them again" : "Press to mute them");
    }
    about(P_I_MESSAGE, "Quick messages", "Say something without typing it.\n\nNever tell anyone your real name, address, school or passwords. Mute whoever annoys you.");
}

void notice_tick(void)
{
    static int cards_were, lines_were;
    double now = now_s();
    if (!ready) return;
    damage_tick(0);
    if (was_room && !in_room) { chat_n = muted_n = my_count = 0; memset(chat_got, 0, sizeof chat_got); }
    was_room = in_room;
    for (int i = 0; i < card_n;) if (cards[i].until <= now) { memmove(cards + i, cards + i + 1, sizeof *cards * (card_n - i - 1)); card_n--; } else i++;
    int hidden = open || news_on || !game_player(), lines = 0;
    double left = 0;
    for (int i = 0; i < card_n; i++) left = fmax(left, cards[i].until - now);
    if (hidden || !card_n) { if (cards_were) panel_gone(&panel_card); cards_were = 0; }
    else if (cards_new || left < .4 || !cards_were || !board_there(&panel_card.b)) {      // only when it changes, and while it goes
        float y = 0;
        board_start();
        for (int i = 0; i < card_n; i++) y += card_draw(y, cards[i].text, (float)fmin(1, (cards[i].until - now) / .4)) + 10;
        panel_show(&panel_card, "DoggoLeveling_Messages");
        cards_were = 1;
        cards_new = 0;
    }
    left = 0;
    if (hidden) for (int i = chat_n > 4 ? chat_n - 4 : 0; i < chat_n; i++) if (chat_all[i].at + 9 > now) chat_all[i].at = now;      // what came while a menu was open is still there when it closes
    if (!hidden && chat_on()) for (int i = chat_n > 4 ? chat_n - 4 : 0; i < chat_n; i++) { double l = chat_all[i].at + 9 - now; if (l > 0) { lines++; left = fmax(left, l); } }
    if (!lines) { if (lines_were) panel_gone(&panel_chat); lines_were = 0; return; }
    if (lines == lines_were && left > .6 && !chat_new && board_there(&panel_chat.b)) return;
    lines_were = lines; chat_new = 0;
    float a = (float)fmin(1, left / .6), y = 14, w = panel_chat.w - 40;
    char s[300];
    for (int pass = 0; pass < 2; pass++) {                   // first how high it is
        float all = y;
        y = 14;
        board_start();
        if (pass) board_box(0, 0, panel_chat.w, all + 8, 14, fade(0x101A16D0, a));
        for (int i = chat_n > 4 ? chat_n - 4 : 0; i < chat_n; i++) {
            if (chat_all[i].at + 9 <= now) continue;
            snprintf(s, sizeof s, "<b><color=%s%02X>%s</color></b>  %s", chat_all[i].mine ? GREEN : BLUE, (int)(255 * a), chat_all[i].who, chat_all[i].text);
            y += board_words(20, y, w, 26, 34, F_TEXT, fade(PAPER, a), s, 1) + 4;
        }
    }
    panel_show(&panel_chat, "DoggoLeveling_Messages");
}
