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
int notice_wanted(const char *s) { return pr_get("set_small") == 1 || !notice_small(s); }

// ---- the cards ----

static struct { char text[200], same[200]; double until; } cards[3];
static int card_n;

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
    cards[i].until = now_s() + (only_digits(s) ? 1.1 : fmin(7, fmax(2.5, 1.8 + strlen(s) * .05)));
}

static int any_of(const char *s, const char *const *of) { for (; *of; of++) if (strstr(s, *of)) return 1; return 0; }
/// The first sentence large and in colour, the rest small below it.
static int card_text(char *o, int size, const char *s)
{
    static const char *const good[] = { "coins", "Level ", "beaten", "won", "cleared", "Your best", "New best", "award", "STRIKE", "gave you", 0 };
    static const char *const bad[] = { "Careful", "don't count", "You are out", "are off until", "stuck", "slow", "got you", "less", "lose", "Empty", "Outside", "outside", "escaping", "Roots! ", "Get off", "You are down", "can't", "Back to the door", "locked", 0 };
    const char *colour = any_of(s, bad) ? "#FF7A6B" : any_of(s, good) ? GOLD : BLUE;
    int n = (int)strlen(s), cut = -1;
    if (only_digits(s)) return snprintf(o, size, "<size=220%%><b><color=%s>%s</color></b></size>", colour, s);
    for (int i = 4; i < n - 4 && i < 70; i++) if ((s[i] == '!' || s[i] == '.' || s[i] == '?') && s[i + 1] == ' ') { cut = i; break; }
    if (cut < 0) return snprintf(o, size, "<b><color=%s>%s</color></b>", colour, s);
    return snprintf(o, size, "<b><color=%s>%.*s</color></b>\n<size=78%%><color=#E6EAF0>%s</color></size>", colour, cut + 1, s, s + cut + 2);
}

// ---- a panel in front of your eyes ----

typedef struct { V3 at; float wide, size; int left; uint32_t root, text, back, edge; int age; V3 mid, half; char shown[1400]; } Panel;      // at: from your eyes, the middle of its top edge
static Panel panel_card = { .at = { 0, .25f, 1.15f }, .wide = .72f, .size = .36f }, panel_chat = { .at = { -.34f, -.17f, 1.1f }, .wide = .5f, .size = .27f, .left = 1 };

static void panel_drop(Panel *p)
{
    void *root = il2_held(p->root), *a[] = { root };
    if (il2_alive(root)) il2_call(m_destroy, 0, a);
    il2_drop(p->root); il2_drop(p->text); il2_drop(p->back); il2_drop(p->edge);
    p->root = p->text = p->back = p->edge = 0;
    p->shown[0] = 0;
}

/// Drawn after everything else, so no wall or titan hides it.
static void panel_over(void *text, int order)
{
    static void *m_mat, *m_float, *m_setmat;
    if (!m_mat) {
        void *tmp = il2_class("TMPro", "TextMeshPro");
        m_mat = il2_method(tmp, "get_fontMaterial", 0, 0); m_setmat = il2_method(tmp, "set_fontMaterial", 1, 0);
        m_float = il2_method(il2_class("UnityEngine", "Material"), "SetFloat", 2, "String,Single");
    }
    int up = 30 + order;
    void *a[] = { &up };
    if (m_order) il2_call(m_order, text, a);
    void *mat = m_mat ? il2_call(m_mat, text, 0) : 0;
    if (!il2_alive(mat)) return;
    float always = 8;
    void *f[] = { il2_str("unity_GUIZTestMode"), &always }, *s[] = { mat };
    uint32_t keep = il2_hold(mat);
    material_queue(mat, 4000 + order);
    if (m_float) il2_call(m_float, mat, f);
    if (m_setmat) il2_call(m_setmat, text, s);
    il2_drop(keep);
}

static int panel_make(Panel *p)
{
    void *eye = eyes(), *r = eye && m_get_rot ? il2_call(m_get_rot, eye, 0) : 0, *go = r ? new_object("DoggoLeveling_Messages") : 0;
    if (!go) return 0;
    Q4 turn = UNBOX(r, Q4), rot = qmul(turn, qlook(p->at));
    V3 at = vadd(game_pos(eye), qrot(turn, p->at));
    p->root = il2_hold(go);
    void *tr = il2_call(m_tr_go, go, 0);
    unsigned char yes = 1;
    void *a1[] = { &at }, *a2[] = { &rot }, *a3[] = { eye, &yes };
    il2_call(m_set_pos, tr, a1);
    il2_call(m_set_rot, tr, a2);
    // the texts first, so that they are turned the same way; then it goes with your head
    void *t[3];
    for (int i = 0; i < 3; i++) {
        t[i] = new_text("Text", tr, i ? 1 : p->size, i ? 1 : p->wide, i ? 1 : .5f, 0, i ? 0 : -.25f, i == 0 ? 0 : i == 1 ? .012f : .011f);
        if (!t[i]) { panel_drop(p); return 0; }
        void *own = il2_call(m_tr, t[i], 0), *a[] = { &rot };
        il2_call(m_set_rot, own, a);
        *(i == 0 ? &p->text : i == 1 ? &p->back : &p->edge) = il2_hold(t[i]);
        panel_over(t[i], i == 0 ? 3 : i == 1 ? 1 : 2);
    }
    int align = p->left ? 257 : 258;                         // from the top: left, or in the middle
    void *a4[] = { &align }, *a5[] = { &yes }, *stroke[] = { il2_str("|") };
    il2_call(m_align, t[0], a4);
    il2_call(m_wrap, t[0], a5);
    il2_call(m_text, t[1], stroke);
    il2_call(m_text, t[2], stroke);
    il2_call(m_set_parent, tr, a3);
    p->half.x = 0;
    p->age = 0;
    return 1;
}

static void panel_colour(uint32_t h, float r, float g, float b, float a) { float c[4] = { r, g, b, a }; void *t = il2_held(h), *x[] = { c }; if (il2_alive(t)) il2_call(m_colour, t, x); }
static void panel_box(const Panel *p, uint32_t h, float x, float y, float w, float tall, float z)
{
    void *t = il2_held(h), *tr = il2_alive(t) ? il2_call(m_tr, t, 0) : 0;
    V3 s = { w / p->half.x, tall / p->half.y, 1 }, at = { x - p->mid.x * s.x, y - p->mid.y * s.y, z };
    void *a1[] = { &s }, *a2[] = { &at };
    if (!tr) return;
    il2_call(m_set_scale, tr, a1);
    il2_call(m_set_lpos, tr, a2);
}
typedef struct { V3 mid, half; } Bounds;
static int panel_bounds(uint32_t h, Bounds *b)
{
    void *t = il2_held(h), *r = il2_alive(t) && m_bounds ? il2_call(m_bounds, t, 0) : 0;
    if (!r) return 0;
    *b = UNBOX(r, Bounds);
    return b->half.x > .0001f && b->half.y > .0001f && b->half.x < 10 && b->half.y < 10;
}

static void panel_put(Panel *p, const char *s, float alpha)
{
    if (p->root && !il2_alive(il2_held(p->root))) { il2_drop(p->root); il2_drop(p->text); il2_drop(p->back); il2_drop(p->edge); p->root = p->text = p->back = p->edge = 0; p->shown[0] = 0; }      // another level was loaded
    if (!*s) { if (p->root) panel_drop(p); return; }
    if (!p->root && !panel_make(p)) return;
    if (strcmp(s, p->shown)) {
        snprintf(p->shown, sizeof p->shown, "%s", s);
        void *text = il2_held(p->text), *a[] = { il2_str(s) };
        if (il2_alive(text)) il2_call(m_text, text, a);
        p->age = 0;
    }
    if (p->age < 4) p->age++;                                // the game works out how large the text is a moment later
    Bounds b;
    if (p->age == 3) {
        if (p->half.x <= 0 && panel_bounds(p->back, &b)) { p->mid = b.mid; p->half = b.half; }
        if (p->half.x > 0 && panel_bounds(p->text, &b)) {
            float w = fminf(b.half.x, p->wide) + .022f, h = fminf(b.half.y, .3f) + .014f, x = b.mid.x, y = b.mid.y - .25f;
            panel_box(p, p->back, x, y, w, h, .012f);
            if (p->left) panel_box(p, p->edge, x - w - .003f, y, .003f, h, .011f); else panel_box(p, p->edge, x, y - h - .002f, w, .002f, .011f);
        } else p->age = 1;                                   // not yet
    }
    float there = p->half.x > 0 ? alpha : 0;
    panel_colour(p->text, 1, 1, 1, alpha);
    panel_colour(p->back, .04f, .06f, .10f, .86f * there);
    panel_colour(p->edge, 1, .78f, .24f, there);
}

// ---- the chat ----

#define CHAT_LONG 100
static struct { char who[24], text[CHAT_LONG + 1]; double at; int mine; } chat_all[12];
static int chat_n, muted[32], muted_n, was_room, key_at;
static char draft[CHAT_LONG + 1];
static double next_chat;
static const char *const quick[] = { "Hello!", "Yes", "No", "Thanks!", "Help me!", "Follow me", "Wait for me", "Let's fight a boss", "Let's play a game", "Behind you!", "Good job!", "I have to go, bye!" };
#define QUICKS 12
static const char *const keys[4] = { "1234567890", "QWERTYUIOP", "ASDFGHJKL'", "ZXCVBNM,.?" };
#define KEY_ROWS 5                                           // the four, and: space, back, clear
#define KEY_FROM .03f                                        // of the width of the text
#define KEY_STEP .094f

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

static int chat_write(const char *raw)
{
    char s[CHAT_LONG + 1];
    chat_plain(raw, s, sizeof s);
    if (!*s) { note("Write something first"); return 0; }
    if (!chat_on()) { note("The chat is off"); return 0; }
    if (!in_room || !chat_readers()) { note("Nobody here has DoggoLeveling, so nobody can read it"); return 0; }
    if (now_s() < next_chat) { note("Not so fast"); return 0; }
    next_chat = now_s() + 1.5;
    net_msg(1, 0, "chat", "s", s);
    chat_keep("You", s, 1);
    return 1;
}

void chat_heard(int from, void *text)
{
    char raw[202], s[CHAT_LONG + 1], who[24];
    if (!chat_on() || is_muted(from) || !net_allowed(from, NET_CHAT, 1)) return;
    text_plain(text, raw, sizeof raw);
    chat_plain(raw, s, sizeof s);
    if (!*s) return;
    chat_plain(person_name(from), who, 21);
    chat_keep(*who ? who : "Player", s, 0);
    if (open && page != CHAT) note("%s: %s", *who ? who : "Player", s);
}

static int chat_line(char *o, int size, int i) { return snprintf(o, size, "<b><color=%s>%s</color></b>  %s", chat_all[i].mine ? GREEN : BLUE, chat_all[i].who, chat_all[i].text); }

static void chat_page(void)
{
    for (int i = chat_n > 4 ? chat_n - 4 : 0; i < chat_n; i++) {      // a long one goes on in the next line
        const char *c = chat_all[i].text;
        int cut = 52 - (int)strlen(chat_all[i].who), n = (int)strlen(c);
        if (n > cut) { int k = cut; while (k > 20 && c[k] != ' ') k--; if (c[k] == ' ') cut = k; }
        put("<b><color=%s>%s</color></b>  %.*s\n", chat_all[i].mine ? GREEN : BLUE, chat_all[i].who, cut, c);
        if (n > cut) put("    %s\n", c + cut + (c[cut] == ' '));
    }
    if (!chat_n) put("<color=" GREY ">No messages yet</color>\n");
    if (!in_room) put("<size=80%%><color=" GREY ">You are in no server.</color></size>\n\n");
    else put("<size=80%%><color=" GREY ">%d other player(s) here can read this. Only players with DoggoLeveling can.</color></size>\n\n", chat_readers());
    choice();
    put("<color=" GOLD "><b>Send:</b></color>  %s%s<color=" GREY ">_</color>\n\n", strlen(draft) > 50 ? ".." : "", strlen(draft) > 50 ? draft + strlen(draft) - 48 : draft);
    for (int r = 0; r < KEY_ROWS; r++) {
        choice();
        int on = rows - 1 == row && !on_bar;
        put("<size=125%%>");
        if (r < 4) for (int i = 0; i < 10; i++) put(on && i == key_at ? "<pos=%.1f%%><color=" GOLD "><b>%c</b></color>" : "<pos=%.1f%%>%c", (KEY_FROM + KEY_STEP * i) * 100, keys[r][i]);
        else { static const char *const what[3] = { "Space", "Delete", "Clear" }; int k = key_at < 4 ? 0 : key_at < 7 ? 1 : 2; for (int i = 0; i < 3; i++) put(on && i == k ? "<pos=%.1f%%><color=" GOLD "><b>%s</b></color>" : "<pos=%.1f%%>%s", (KEY_FROM + KEY_STEP * (i == 0 ? 0 : i == 1 ? 4 : 7)) * 100, what[i]); }
        put("</size>\n");
    }
}

/// The page the letters are on: is this row one of the keys?
static int key_row(void) { return page == CHAT && !on_bar && row >= 1 && row <= KEY_ROWS; }
/// Which key of the row the pointer is on: x on the board.
static int key_under(float x)
{
    float w = WIDE - SIDE - .1f, part = (x - (SIDE / 2 - w / 2)) / w;
    int k = (int)floorf((part - KEY_FROM + .028f) / KEY_STEP);
    return k < 0 ? 0 : k > 9 ? 9 : k;
}
static void key_press(void)
{
    int n = (int)strlen(draft);
    if (row == 0) { if (chat_write(draft)) *draft = 0; return; }
    if (row == KEY_ROWS) {
        if (key_at >= 7) { *draft = 0; return; }
        if (key_at >= 4) { if (n) draft[n - 1] = 0; return; }
    }
    if (n >= CHAT_LONG) { note("That is as long as it can be"); return; }
    char c = row == KEY_ROWS ? ' ' : keys[row - 1][key_at];
    int start = n == 0 || (n > 1 && draft[n - 1] == ' ' && strchr(".?", draft[n - 2]));
    if (c >= 'A' && c <= 'Z' && !start) c += 32;             // a capital only at the start of a sentence
    draft[n] = c;
    draft[n + 1] = 0;
}

static void quick_page(void)
{
    choice();
    put("Chat<pos=55%%>%s\n", chat_on() ? "<color=" GREEN ">On</color>" : "<color=" GREY ">Off</color>");
    choice();
    put("Small messages too<pos=55%%>%s\n\n", pr_get("set_small") == 1 ? "<color=" GREEN ">On</color>" : "<color=" GREY ">Off</color>");
    for (int i = 0; i < QUICKS; i++) { choice(); put("%s\n", quick[i]); }
    put("\n<size=80%%><color=" GREY ">Never tell anyone your real name, address, school or passwords.\nMute whoever annoys you:</color></size>\n");
    for (int i = 0; i < people_n; i++) if (!people[i].mine && people[i].has_mod) { char who[24]; chat_plain(person_name(people[i].actor), who, 21); choice(); put("%s<pos=55%%>%s\n", who, is_muted(people[i].actor) ? "<color=#FF7A6B>Muted</color>" : "<color=" GREEN ">You hear them</color>"); }
}
static void quick_choose(void)
{
    if (row == 0) { pr_put("set_nochat", chat_on()); return; }
    if (row == 1) { pr_put("set_small", pr_get("set_small") != 1); return; }
    if (row < 2 + QUICKS) { chat_write(quick[row - 2]); return; }
    int k = row - 2 - QUICKS;
    for (int i = 0; i < people_n; i++) if (!people[i].mine && people[i].has_mod && !k--) { chat_mute(people[i].actor); return; }
}

void notice_tick(void)
{
    static char t[1400];
    double now = now_s(), left = 0;
    int n = 0;
    if (!ready) return;
    if (was_room && !in_room) { chat_n = muted_n = 0; }
    was_room = in_room;
    for (int i = 0; i < card_n;) if (cards[i].until <= now) { memmove(cards + i, cards + i + 1, sizeof *cards * (card_n - i - 1)); card_n--; } else i++;
    t[0] = 0;
    int hidden = open || !game_player();
    if (!hidden) for (int i = 0; i < card_n; i++) { if (n) n += snprintf(t + n, sizeof t - n, "\n<size=30%%> </size>\n"); n += card_text(t + n, sizeof t - n, cards[i].text); left = fmax(left, cards[i].until - now); }
    panel_put(&panel_card, t, (float)fmin(1, left / .4));
    t[0] = 0; n = 0; left = 0;
    if (!hidden && chat_on()) for (int i = chat_n > 4 ? chat_n - 4 : 0; i < chat_n; i++) {
        double l = chat_all[i].at + 9 - now;
        if (l <= 0) continue;
        if (n) n += snprintf(t + n, sizeof t - n, "\n");
        n += chat_line(t + n, sizeof t - n, i);
        left = fmax(left, l);
    }
    panel_put(&panel_chat, t, (float)fmin(1, left / .6));
}
