// The pages Friends, Add a friend, My clan and All clans. Part of menu.c. What they show comes from online.c. The same as FriendPages.cs of the PC mod.
#include "online.h"

static Online on_;                                           // as it was when the page was drawn: what you press is what you saw
#define SHARED "What others see:\n\n- <b>Your friends</b>: your name, level, kills, awards, if you are online, and the server and map you are in. A private server only as \"private server\".\n- <b>Everyone</b>, if you are in a clan: your name, level and kills, and when you last played, in the list of clans.\n- <b>The list of servers</b>, if you are in a clan: that somebody of your clan is in that server. Not who.\n- <b>The maker of this mod</b>: your name, level, kills, awards, and if you are online.\n\nNothing else is sent. You can switch it off or delete it here at any time."
#define YELLOW(s) "<color=" GOLD ">" s "</color>"

/// It is not switched on, or there is no connection: the page says so, and that is all of it.
static int closed(const char *title)
{
    online_lock(); on_ = online; online_free();
    if (!online_on()) {
        words("Friends and clans work over the internet, also when you are in different servers. They are off until you switch them on.");
        thing_to(online_switch, "Switch on friends and clans"); face(P_I_PEOPLE); loud(); tip("%s", SHARED); does("Press to switch it on");
        about(P_I_PEOPLE, title, "%s", SHARED);
        return 1;
    }
    if (*on_.problem || on_.trouble) words(YELLOW("%s"), *on_.problem ? on_.problem : "No connection to the friends and clans. It tries again by itself.");
    if (on_.known) return 0;
    if (!on_.trouble && !*on_.problem) words("Loading...");
    about(P_I_PEOPLE, title, "%s", SHARED);
    return 1;
}
static const char *ago(double when)
{
    static char s[40];
    double m = (online_time() - when) / 60000;
    if (when <= 0) return "never";
    int n = m < 1 ? 1 : m < 60 ? (int)m : m < 1440 ? (int)(m / 60) : (int)(m / 1440);
    snprintf(s, sizeof s, "%d %s%s ago", n, m < 60 ? "minute" : m < 1440 ? "hour" : "day", n == 1 ? "" : "s");
    return s;
}
static const char *where_is(const Mate *m)
{
    static char s[200];
    if (!online_is_on(m)) snprintf(s, sizeof s, "Last here %s", ago(m->seen));
    else if (!*m->room) snprintf(s, sizeof s, "In no server");
    else if (!strcmp(m->room, "private")) snprintf(s, sizeof s, "In a private server, %s", m->map);
    else snprintf(s, sizeof s, "In server %s, %s", m->room, m->map);
    return s;
}
static const char *on_off(const Mate *m) { return online_is_on(m) ? "<color=" GREEN ">online</color>" : "offline"; }
static const char *big(long long v) { return num(v > 2000000000 ? 2000000000 : (int)v); }

static void want_yes(int i) { online_do(ON_ACCEPT, on_.wants[i].uid); }
static void want_no(int i) { online_do(ON_DECLINE, on_.wants[i].uid); }
static void want_block(int i) { online_do(ON_BLOCK, on_.wants[i].uid); }
static void friend_end(int i) { online_do(ON_UNFRIEND, on_.friends[i].uid); }
static void all_away(void) { online_do(ON_DELETE, 0); note("One moment.."); }
static void friends_page(void)
{
    if (closed("Friends")) return;
    words("Your friend code:  " YELLOW("<b>%s</b>") "   Tell it to your friends.", on_.code);
    if (on_.want_n) {
        head("They want to be your friend");
        tiles(3, 74);
        for (int i = 0; i < on_.want_n; i++) {
            thing_n(want_yes, i, "%s", on_.wants[i].name); face(P_I_CHECK); tint_(GREEN_); tip("You see each other's stats, and where the other one plays."); does("Press to say yes");
            thing_n(want_no, i, "No"); face(P_I_CLOSE); called("No to %s", on_.wants[i].name); does("Press to say no");
            thing_n(want_block, i, "Block"); face(P_I_STOP); tint_(RED_); called("Block %s", on_.wants[i].name); tip("This player can never ask you again."); again("Press again to block");
        }
        tiles(1, 0);
    }
    if (pal_seconds() >= 0 || pal_places_n) head("Go to them");
    if (pal_seconds() >= 0) { thing_to(pal_stay, "Stay here"); face(P_I_STOP); tint_(RED_); value("joining in %d", pal_seconds()); }
    for (int i = 0; i < pal_places_n; i++) { thing_n(pal_go, i, "Join %s", pal_places[i].who); face(P_I_ENTER); value("%d of %d%s", pal_places[i].players, pal_places[i].max, pal_places[i].full ? ", full" : ""); loud(); }
    int n = 0;
    for (int i = 0; i < on_.friend_n; i++) n += online_is_on(&on_.friends[i]);
    if (on_.friend_n) head("Friends: %d of %d online", n, on_.friend_n); else { head("Friends"); words("You have no friends here yet. Add one with a code, or someone who is in your server."); }
    for (int i = 0; i < on_.friend_n; i++) {
        const Mate *f = &on_.friends[i];
        thing_n(friend_end, i, "%s", f->name); face(P_I_ME); tint_(online_is_on(f) ? GREEN_ : QUIET); value("%s", on_off(f)); sub("%s", where_is(f));
        char l[24], k[24];
        snprintf(l, sizeof l, "%s", num(f->level)); snprintf(k, sizeof k, "%s", num(f->kills));
        tip("%s\n\n%s\n\n- Level " YELLOW("%s") "\n- Titans killed " YELLOW("%s") "\n- Awards " YELLOW("%d"), on_off(f), where_is(f), l, k, f->awards);
        does("Press to end the friendship"); again("Press again: not friends any more");
    }
    thing_n(to_page, ADD_FRIEND, "Add a friend"); face(P_I_PLUS); loud(); does("Press to open the page");
    head("About you");
    thing_to(pal_auto_flip, "Join friends and my clan by itself"); face(P_I_ENTER); turned(pal_auto()); tip("On the page with the servers you go to a friend, or to somebody of your clan, after five seconds. Open this menu to stay.\n\nOnly servers in your region that are in the list of the game and not full.");
    thing_to(online_place_switch, "My friends and clan find me"); face(P_I_HERE); turned(online_place()); tip("On: your friends see your server and your map, and your clan sees in which server somebody of it is, so they can join you.\n\nOff: they only see that you are online.");
    thing_to(online_switch, "Switch friends and clans off"); face(P_I_HIDE); tip("You are offline for everyone. Your friends and your clan stay, for when you switch it on again."); again("Press again to switch it off");
    thing_to(all_away, "Delete everything about me"); face(P_I_TRASH); tint_(RED_); tip("Out of the database: your name, stats, friends, and you leave your clan. Your level and coins stay. It can't be undone."); again("Press again to delete it");
    about(P_I_PEOPLE, "Friends", "Point at a friend to see the stats.\n\n%s", SHARED);
}

static char typed[CODE_LONG + 1];
static void code_ask(void) { online_do(ON_ADD, typed); if (strlen(typed) == CODE_LONG) *typed = 0; }
static void code_key(int c) { int n = (int)strlen(typed); if (c == 1) { if (n) typed[n - 1] = 0; } else if (n < CODE_LONG) { typed[n] = (char)c; typed[n + 1] = 0; } }
static void near_ask(int i) { if (i < people_n && online_real(people[i].code)) online_do(ON_ADD, people[i].code); }
static void add_page(void)
{
    if (closed("Add a friend")) return;
    int any = 0;
    for (int i = 0; i < people_n && in_room; i++) {
        if (people[i].mine || !online_real(people[i].code)) continue;
        if (!any++) head("In your server");
        char who[100];
        online_nice(person_name(people[i].actor), who, sizeof who);
        thing_n(near_ask, i, "%s", who); face(P_I_PLUS); does("Press to ask");
    }
    head("With a friend code");
    char line[CODE_LONG + 1] = "______";
    memcpy(line, typed, strlen(typed));
    thing_to(code_ask, "%s", line); face(P_I_SEND); value("Ask"); called("Friend code"); does("Press to ask"); if (strlen(typed) == CODE_LONG) loud();
    tiles(9, 80);
    for (const char *c = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ"; *c; c++) { thing_n(code_key, *c, "%c", *c); last()->kind = K_KEY; does("Press for this one"); }
    thing_n(code_key, 1, "<"); last()->kind = K_KEY; called("Delete"); does("Press to take the last one away");
    tiles(1, 0);
    about(P_I_PLUS, "Add a friend", "Your own code is " YELLOW("<b>%s</b>") ".\n\nType in the code of your friend. You are friends when your friend says yes.%s", on_.code, any ? "" : "\n\nPlayers in your server who use this too stand here by themselves.");
}

// ---- clans ----

static int new_tag[4], tag_set;
static void tag_next(int i) { new_tag[i] = (new_tag[i] + 1) % 27; }
static void tag_back(int i) { new_tag[i] = (new_tag[i] + 26) % 27; }
static const char *tag_now(void) { static char t[5]; int n = 0; for (int i = 0; i < 4; i++) if (new_tag[i]) t[n++] = (char)('A' + new_tag[i] - 1); t[n] = 0; return t; }
static void clan_make(void) { online_do(ON_MAKE, tag_now()); }
static void clan_ask_back(void) { online_do(ON_ASK_NO_MORE, 0); }
static void new_clan(void)
{
    if (!tag_set) { const char *l = online_letters(); int n = (int)strlen(l); tag_set = 1; for (int i = 0; i < 4; i++) new_tag[i] = i < n ? l[i] - 'A' + 1 : 0; }
    if (*on_.asked) { words("You asked to join " YELLOW("%s") ". Its leader has to say yes.", on_.asked); thing_to(clan_ask_back, "Take it back"); face(P_I_CLOSE); }
    thing_n(to_page, ALL_CLANS, "Join a clan"); face(P_I_PEOPLE); loud(); does("Press to see all clans");
    head("Or make your own");
    tiles(4, 96);
    for (int i = 0; i < 4; i++) { thing_n(tag_next, i, "%c", new_tag[i] ? 'A' + new_tag[i] - 1 : '-'); last()->kind = K_KEY; called("Letter %d", i + 1); tip("The name has 2 to 4 letters. Nobody else can have the same one."); does("Press for the next letter"); }
    for (int i = 0; i < 4; i++) { thing_n(tag_back, i, "back"); last()->kind = K_KEY; called("Letter %d", i + 1); does("Press for the letter before"); }
    tiles(1, 0);
    if (online_fits(tag_now())) { thing_to(clan_make, "Make the clan %s", tag_now()); face(P_I_FLAG); tint_(GREEN_); does("Press to make it"); }
    about(P_I_PEOPLE, "My clan", "You are in no clan.\n\nAsk to join one, or make your own. Its letters stand above your head, and what all of you kill in a week counts together.");
}
static void join_yes(int i) { online_do(ON_LET_IN, on_.joins[i].uid); }
static void join_no(int i) { online_do(ON_REFUSE, on_.joins[i].uid); }
static void mate_out(int i) { online_do(ON_KICK, on_.mates[i].uid); }
static void mate_leads(int i) { online_do(ON_LEAD, on_.mates[i].uid); }
static void clan_out(void) { online_do(ON_LEAVE, 0); }
static void clan_page(void)
{
    if (closed("My clan")) {
        if (!online_on() && *clan_tag()) { words("You still wear the letters [%s] from before. Switch this on and make the clan, so nobody else can take the name.", clan_tag()); thing_to(clan_leave, "Take the letters off"); face(P_I_LEAVE); }
        return;
    }
    if (!*on_.clan) { new_clan(); return; }
    int boss = !strcmp(on_.owner, on_.uid), all = 0, sum = clan_kills(&all);
    const char *chief = "nobody";
    for (int i = 0; i < on_.mate_n; i++) if (!strcmp(on_.mates[i].uid, on_.owner)) chief = on_.mates[i].name;
    head("Clan %s", on_.clan);
    fact("Players", "%d, %d online", on_.all_n, on_.all_on);
    fact("Leader", "%s", chief);
    fact("Titans killed by all of you", "%s", big(on_.all_kills));
    fact("Level of all together", "%s", big(on_.all_level));
    head("This week");
    fact("Titans killed together", "%s", num(sum)); part(sum / (float)clan_goals[2]);
    for (int i = 0; i < 3; i++) { char s[40]; snprintf(s, sizeof s, "%s titans", num(clan_goals[i])); fact(s, clan_got(i) ? "<color=" GREEN ">%s coins</color>" : "%s coins", num(clan_coins[i])); }
    if (on_.join_n) {
        head("They want to join");
        tiles(2, 74);
        for (int i = 0; i < on_.join_n; i++) {
            thing_n(join_yes, i, "%s", on_.joins[i].name); face(P_I_CHECK); tint_(GREEN_); value("level %s", num(on_.joins[i].level)); does("Press to let this player in");
            thing_n(join_no, i, "No"); face(P_I_CLOSE); called("No to %s", on_.joins[i].name); does("Press to say no");
        }
        tiles(1, 0);
    }
    head("Who is in it");
    for (int i = 0; i < on_.mate_n; i++) {
        const Mate *p = &on_.mates[i];
        int mine = !strcmp(p->uid, on_.uid), now = online_is_on(p);
        char l[24], k[24], w[24], a[60];
        snprintf(l, sizeof l, "%s", num(p->level)); snprintf(k, sizeof k, "%s", num(p->kills)); snprintf(w, sizeof w, "%s", num(p->week == week_is() ? p->weekkills : 0));
        if (now) snprintf(a, sizeof a, "<color=" GREEN ">Online</color>"); else snprintf(a, sizeof a, "Last here %s", ago(p->seen));
        thing_n(boss && !mine ? mate_out : 0, i, "%s%s", p->name, mine ? " (you)" : ""); face(!strcmp(p->uid, on_.owner) ? P_I_CROWN : P_I_ME); tint_(now ? GREEN_ : QUIET); value("%s", on_off(p)); sub("Level %s, %s titans", l, k);
        tip("%s\n\n- Level " YELLOW("%s") "\n- Titans killed " YELLOW("%s") "\n- This week " YELLOW("%s"), a, l, k, w);
        if (!boss || mine) { last()->still = 1; continue; }
        does("Press to send this player out"); again("Press again: out of the clan");
        if (on_.all_n <= 12) { thing_n(mate_leads, i, "Make %s the leader", p->name); face(P_I_CROWN); again("Press again to hand the clan over"); }
    }
    thing_to(clan_out, "Leave the clan"); face(P_I_LEAVE); tint_(RED_); tip("%s", !boss ? "You can ask to join again later." : on_.all_n > 1 ? "The one with the most kills leads it then." : "You are the last one: the clan ends, and its name is free again."); again("Press again to leave it");
    about(P_I_PEOPLE, "My clan", "What all of you kill in a week counts together, also in different servers.%s", boss ? "\n\nYou lead it: you let players in, and you can send them out." : "");
}
static void band_ask(int i) { online_do(ON_ASK_IN, on_.bands[i].tag); }
static void clans_again(void) { online_fresh_clans(1); }
static void clans_page(void)
{
    if (closed("All clans")) return;
    online_fresh_clans(0);
    if (!on_.band_n) words("There is no clan yet. Make the first one on the page My clan.");
    for (int i = 0; i < on_.band_n; i++) {
        const Band *b = &on_.bands[i];
        int mine = !strcmp(b->tag, on_.clan), asked = !strcmp(b->tag, on_.asked), no = mine || asked || *on_.clan;
        int here = thing_n(no ? 0 : band_ask, i, "%d.  %s", i + 1, b->tag);
        face(P_I_FLAG); tint_(mine ? GREEN_ : BLUE_); called("Clan %s", b->tag); sub("%s titans this week", num(b->weekly));
        if (mine) value("your clan"); else if (asked) value("asked"); else value("%d player%s", b->n, b->n == 1 ? "" : "s");
        if (no) last()->still = 1; else { does("Press to ask if you can join"); again("Press again to ask"); }
        if (!here) { tip("Leader: %s", b->chief); continue; }      // all of it only for the one you are on
        char t[2600], w[24];
        snprintf(w, sizeof w, "%s", num(b->weekly));
        int n = snprintf(t, sizeof t, "- Leader: %s\n- Players: %d, %d online\n- Titans this week: " YELLOW("%s") "\n- Titans in all: " YELLOW("%s") "\n\nWho is in it:\n", b->chief, b->n, b->on, w, big(b->kills));
        for (int k = 0; k < b->names && n < (int)sizeof t - 200; k++) n += snprintf(t + n, sizeof t - n, b->who[k].on ? "\n- <color=" GREEN ">%s</color>, level %s" : "\n- %s, level %s", b->who[k].name, num(b->who[k].level));
        if (b->n > b->names && n < (int)sizeof t - 60) snprintf(t + n, sizeof t - n, "\n- and %d more", b->n - b->names);
        tip("%s", t);
    }
    thing_to(clans_again, "Look again"); face(P_I_AGAIN);
    about(P_I_FLAG, "All clans", "The one that killed the most titans this week is first. Point at a clan to see who is in it.");
}
