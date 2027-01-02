// The pages of the menu. Part of menu.c. Each one says what is on it, in order; where it goes and how it looks is up to menu.c.

static const uint32_t kind_tints[5] = { GREEN_, RED_, BLUE_, ORANGE, PURPLE };      // together, against each other, shooting, sports, titans
enum { G_WAVES, G_HORDE, G_SIZES, G_RUSH, G_TAG, G_HIDE, G_FLAGS, G_FIGHT, G_BALL, G_PAINT, G_DUNGEON, G_RACE, G_LAVA, G_ZOMBIES, G_CASTLE, G_ROYALE, G_PROPS, G_FOOTBALL, G_VOLLEY, G_BOWLING, G_PARK, G_TOWN,
    G_TEAMS = 100, G_HILL, G_POTATO, G_GUNS };      // these four are gone: nobody can start them any more
static const short game_pics[GAMES] = { P_I_SHIELD, P_I_CROWD, P_I_SIZES, P_I_WATCH, P_I_RUN, P_I_HIDE, P_I_FLAG, P_I_BLADE, P_I_BALL, P_I_SPLAT, P_I_DUNGEON, P_I_SKULL2, P_I_VOLCANO, P_I_GHOST, P_I_CASTLE, P_I_CHUTE, P_I_BOX, P_I_FOOTBALL, P_I_VOLLEY, P_I_BOWLING, P_I_STAIRS, P_I_WARN };
static const unsigned char game_kinds[GAMES] = { 4, 4, 4, 4, 1, 1, 2, 1, 3, 2, 0, 1, 1, 0, 0, 1, 2, 3, 3, 3, 3, 0 };

static int boss_pick;
static const char *const boss_texts[BOSSES];
static int quick_game(void) { int g = pr_get("set_lastgame"); return g < 0 || g >= GAMES ? 0 : g; }
static int quick_boss(void) { int b = pr_get("set_lastboss"); return b < 0 || b >= BOSSES ? 0 : b >= B_GIANTS ? giant_now() : b; }
static void quick_next(void) { pr_put("set_lastgame", (quick_game() + 1) % GAMES); }
static void quick_start(void) { games_start(quick_game()); }
static void quick_next_boss(void) { boss_pick = quick_boss() >= B_GIANTS ? 0 : quick_boss() + 1; pr_put("set_lastboss", boss_pick); }
static void quick_call(void) { boss_pick = quick_boss(); frost_summon(boss_pick); }
static void stop_game(void) { games_stop("Game stopped"); }
static void go_boss(void) { if (inside()) arena_leave(); frost_go(); }
static const char *nice(const char *s) { static char t[4][80]; static int k; k = (k + 1) & 3; snprintf(t[k], 80, "%s", s); if (t[k][0] == 'O' && t[k][1] == 'N') t[k][1] = 'n'; else if (*t[k] >= 'a' && *t[k] <= 'z') *t[k] -= 32; return t[k]; }      // On, not ON
static int i_decide(void) { return !in_room || am_host; }

static const char *game_where(int g)
{
    return g == G_TOWN ? "on Shiganshina" : g == G_DUNGEON ? "in the dungeon" : g == G_ZOMBIES ? "on the graveyard" : g == G_CASTLE ? "in the castle" : g == G_FIGHT ? "in the colosseum" : g == G_FLAGS ? "in the flag arena" : g == G_PAINT ? pr_get("set_paint_fort") ? "in the paintball fort" : "on the paintball field"
        : g == G_GUNS ? "on the paintball field" : g == G_PROPS ? "in the village" : g == G_BALL ? "in the gym" : g >= G_FOOTBALL && g <= G_BOWLING ? "in the sports hall" : g == G_PARK ? "on the parkour" : "on the normal map";
}
static int game_alone(int g) { return g <= G_RUSH || g == G_DUNGEON || g == G_ZOMBIES || g == G_CASTLE || (g >= G_FOOTBALL && g <= G_TOWN); }
static void game_tip(int g)
{
    tip("%s\n\n<color=" BLUE ">%s, %s.</color>\n\n%s", game_texts[g], game_alone(g) ? "Alone or with others" : "2 players or more", game_where(g),
        g <= G_RUSH ? "Works for everyone in the server, also without the mod." : "Everyone who plays needs DoggoLeveling.");
}
static const char *boss_time(int i) { return records_line(i); }

/// What is going on right now, and the way in and out: on every page of the games.
static void now_there(void)
{
    if (games_on() || games_any()) { words("<color=" GREEN "><b>On now</b></color>  %s", games_on() ? games_status() : games_teams_text()); if (i_decide()) { thing_to(stop_game, "Stop the game"); face(P_I_STOP); tint_(RED_); does("Press to stop it for everyone"); } }
    if (inside()) { thing_to(arena_leave, "Go back to the map"); face(P_I_LEAVE); does("Press to go back"); }
    else if (arena_kind()) { thing_to(arena_enter, "Go to the place that is open"); face(P_I_ENTER); does("Press to go there"); }
}
#include "shigan.h"
static void boss_there(void)
{
    if (shigan_hard()) words("<color=" GREEN "><b>Here now</b></color>  Armoured Titan, hard. %s", shigan_hard_status());
    if (!frost_here() && !ape_here() && !bosses_rushing()) return;
    words("<color=" GREEN "><b>Here now</b></color>  %s", frost_status());
    tiles(2, 74);
    thing_to(go_boss, "Take me to it"); face(P_I_HERE); does("Press to go there");
    if (i_decide()) { thing_to(frost_dismiss, "Send it away"); face(P_I_STOP); tint_(RED_); does("Press to end the fight"); }
    tiles(1, 0);
}

// ---- Home ----

static void home_page(void)
{
    if (admin_asking() || admin_active()) {
        words("<color=" GOLD ">%s %s</color>", admin_name(), admin_asking() ? "asks to be your admin. They could change your coins, level, stats and awards until one of you leaves." : admin_owner() ? "made this mod and is here as admin. You see everything they change." : "is your admin and can change your levels.");
        tiles(2, 74);
        if (admin_asking()) { thing_to(admin_allow, "Yes, allow it"); face(P_I_CHECK); thing_to(admin_deny, "No"); face(P_I_CLOSE); } else if (!admin_owner()) { thing_to(admin_stop, "Stop that"); face(P_I_STOP); }
        tiles(1, 0);
    }
    if (elo_asked() || elo_on()) { thing_n(to_page, ELO, elo_asked() ? "Somebody asks you for a ranked race" : "The ranked race"); face(P_I_RANK); loud(); does("Press to open the page"); }
    now_there();
    boss_there();
    if (!i_decide()) { thing_n(to_page, JOIN, "My team, and where to go"); face(P_I_PEOPLE); tip("The host of this server starts the games and calls the bosses. Here you pick your team, and go to where something is on."); does("Press to open the page"); }
    else if (!games_on() && !frost_here() && !ape_here()) {
        int g = quick_game(), b = quick_boss();
        head("Start something");
        tiles(2, 214);
        thing_to(quick_start, "%s", game_names[g]); face(game_pics[g]); tint_(kind_tints[game_kinds[g]]); value("start this game"); game_tip(g); does("Press to start it");
        thing_to(quick_call, "%s", boss_name(b)); face(P_BOSS_FROST + b); value("call this boss"); tip("%s", boss_texts[b]); does("Press to call it");
        tiles(2, 74);
        thing_to(quick_next, "Another game"); face(P_I_AGAIN); does("Press for the next one"); 
        thing_to(quick_next_boss, "Another boss"); face(P_I_AGAIN); does("Press for the next one");
        tiles(1, 0);
    }
    char left[24], text[100];
    pr_time_left(left, sizeof left);
    head("Challenges of today");
    for (int i = 0; i < 3; i++) {
        int have, goal, done;
        pr_task(i, text, sizeof text, &have, &goal, &done);
        fact(text, done ? "done" : "%s of %s   <color=" GOLD ">+%d</color>", num(have), num(goal), pr_task_pay(i));
        part(goal > 0 ? done ? 1 : have / (float)goal : 0);
    }
    thing_to(pr_refresh, "Three new ones now"); face(P_I_AGAIN); price(pr_refresh_cost());
    tip("A challenge gives 250 to 650 coins and as much XP: the harder, the more. All three together give %d on top.\n\nNew ones come by themselves in %s.", W_SWEEP, left); does("Press to swap them");
    head("Titans");
    int may = i_decide();
    thing_to(titans_next_come, "New titans come"); face(P_I_BOSS); turned(titans_come());
    tip("Off: the game makes no new titans. Those that are there stay until they are killed.\n\n%s", may ? "It counts in the servers you host, and when you play alone." : "The host decides about it here.");
    thing_to(smile_next_on, "Smiling Titan"); face(P_I_FACE); turned(smile_on());
    tip("Very rarely one of the titans is the Smiling Titan. She walks slowly, always smiles, and grabs suddenly.\n\nOff: she never comes.\n\n<color=#8C94A6>Model by Prime Slayer3D, CC BY 4.0, changed.</color>%s", may ? "" : "\n\nThe host decides about it here.");
    thing_to(titans_next_mad, "Super abnormals among them"); face(P_I_FACE); turned(titans_mad());
    tip("Titans that act weird: they dance, crawl backwards and run at you in circles.\n\nOff: no new titan is one of them.%s", may ? "" : "\n\nThe host decides about it here.");
    about(P_I_ME, "You", "%s", "");
}
/// The right side of Home: you.
static float home_side(float x, float y, float w)
{
    char s[80];
    static const struct { const char *name, *key; } what[] = { { "Titans killed", "kills" }, { "Bosses beaten", "all_bosses" }, { "Most kills in one life", "best_life" }, { "Best force", "best_force" } };
    if (prestige()) { snprintf(s, sizeof s, "Prestige %d", prestige()); board_pic(P_I_STAR, x, y + 2, 26, 26, PURPLE); board_text(x + 38, y + 26, 30, F_BOLD, PURPLE, s); y += 46; }
    if (*clan_tag()) { snprintf(s, sizeof s, "Clan [%s]", clan_tag()); board_text(x, y + 26, 30, F_BOLD, BLUE_, s); y += 46; }
    for (unsigned i = 0; i < sizeof what / sizeof *what; i++) { board_text(x, y + 28, 29, F_TEXT, QUIET, what[i].name); board_right(x + w, y + 28, 30, F_BOLD, PAPER, num(pr_get(what[i].key))); y += 44; }
    board_text(x, y + 28, 29, F_TEXT, QUIET, "Awards");
    snprintf(s, sizeof s, "%d of %d", pr_awards_got(), award_count);
    board_right(x + w, y + 28, 30, F_BOLD, PAPER, s);
    return y + 66;
}

// ---- Play ----

static void game_go(int g) { pr_put("set_lastgame", g); games_start(g); }
static void play_page(void)
{
    static const unsigned char order[GAMES] = { G_DUNGEON, G_ZOMBIES, G_CASTLE, G_TOWN, G_WAVES, G_HORDE, G_SIZES, G_RUSH, G_TAG, G_HIDE, G_ROYALE, G_FIGHT, G_RACE, G_LAVA, G_PAINT, G_PROPS, G_FLAGS, G_BALL, G_FOOTBALL, G_VOLLEY, G_BOWLING, G_PARK };
    now_there();
    if (!games_on() && (!in_room || !am_host)) words("%s", !in_room ? "Games are played in a server. Host one first, it can be a private one." : "Only the host can start a game.");
    tiles(5, 184);
    for (int i = 0; i < GAMES; i++) { int g = order[i]; thing_n(game_go, g, "%s", game_names[g]); face(game_pics[g]); tint_(kind_tints[game_kinds[g]]); game_tip(g); does("Press to start it"); }
    about(P_I_PLAY, "Games", "Point at a game to see what it is, and pull the trigger to start it for everyone in your server.\n\n- <color=" GREEN ">Together</color>\n- <color=" RED ">Against each other</color>\n- <color=" BLUE ">Shooting</color>\n- <color=#F0A650>Sports</color>\n- <color=#C39BEE>Titans</color>");
}

// ---- the ranked race ----

static void elo_yes(void) { elo_answer(1); }
static void elo_no(void) { elo_answer(0); }
static void elo_page(void)
{
    if (elo_asked()) {
        words("<color=" GOLD ">%s</color>", elo_ask_text());
        tiles(2, 74);
        thing_to(elo_yes, "Yes, I race"); face(P_I_CHECK); loud(); does("Press to say yes");
        thing_to(elo_no, "No"); face(P_I_CLOSE); does("Press to say no");
        tiles(1, 0);
    }
    fact("Your Elo", "<b>%d</b>   %s", elo_points(), elo_record());
    about(P_I_RANK, "Ranked race", "Two players, one map: who has enough kills first wins points from the other.\n\n- The titans from before go away, and after 5 seconds new ones come\n- No Super Abnormals, no Smiling Titan, no bosses\n- Only your blades count, and perks do nothing\n- The more the other one has, and the clearer you win, the more you get\n- Who leaves has lost\n\n<color=#8C94A6>10 x (loser's Elo / winner's Elo) x e^(difference / 100)</color>");
    if (elo_on()) {
        words("<color=" GREEN "><b>On now</b></color>  %s", elo_status());
        if (elo_mine() || (elo_waiting() && am_host)) { thing_to(elo_give_up, elo_waiting() ? "Call it off" : "Give up"); face(P_I_STOP); tint_(RED_); again("Press again: you lose"); does("Press to end it"); }
        return;
    }
    head("The race");
    thing_to(elo_next_map, "Map"); face(P_I_MAPS); value("%s", elo_maps[elo_map()]); tip("When he says yes, this map is loaded for everybody in the server."); does("Press for the next choice");
    thing_to(elo_next_goal, "Kills to win"); face(P_I_SKULL2); value("%d", elo_goal()); tip("100 is the real thing. With fewer kills it counts as well."); does("Press for the next choice");
    head("Ask somebody");
    if (!in_room) words("You are in no server. Host one, and let the other one join. It can be a private one.");
    else if (!am_host) words("Only the host can ask for a race, because it clears the map. Ask him, or host a server yourself.");
    else if (people_n < 2) words("Nobody else is here yet.");
    for (int i = 0; i < people_n && in_room; i++) {
        int a = people[i].actor, e = elo_of(a), g = elo_goal();
        if (people[i].mine) continue;
        thing_n(elo_ask, a, "%s", person_name(a)); face(P_I_SWORDS);
        if (!e) { value("needs the newest version"); continue; }
        if (elo_asked_him(a)) value("asked..."); else value("Elo %d", e);
        sub("You win: about +%d.  You lose: about -%d.%s", elo_change(elo_points(), e, g, g * 4 / 5), elo_change(e, elo_points(), g, g * 4 / 5), elo_cheats(a) ? "  Cheat mods are loaded." : ""); does("Press to ask");
    }
}

static void join_side(int s) { games_choose(s); }
static void open_place(int k) { arena_open(k); }
static const struct { int kind; const char *name; short pic; const char *text; } places_[] = {
    { A_GYM, "Gym", P_I_BALL, "Basketball. Hold a grip button near a ball to take it, let go to throw it." },
    { A_PAINT, "Paintball field", P_I_SPLAT, "Right trigger shoots, right grip reloads. A hit knocks the other player out for 3 seconds." },
    { A_FORT, "Paintball fort", P_I_SHIELD, "A second paintball map, with walls and towers." },
    { A_VILLAGE, "Prop hunt village", P_I_VILLAGE, "Houses, a barn, a tower and a maze, to walk around in." },
    { A_FLAGS, "Flag arena", P_I_FLAG, "Where capture the flag is played." },
    { A_COLOS, "Colosseum", P_I_ARENA, "A round arena with a hill in the middle, for blade fights." },
    { A_PARKOUR, "Parkour", P_I_STAIRS, "Three courses to run alone. The parkour race uses them too." },
    { A_LOBBY, "Lobby", P_I_TARGET, "A shooting range, and your trophies on the wall." } };
#define PLACES ((int)(sizeof places_ / sizeof *places_))
static void place_tiles(void)
{
    tiles(4, 150);
    for (int i = 0; i < PLACES; i++) {
        int here = arena_kind() == places_[i].kind;
        if (here) thing_to(inside() ? arena_leave : arena_enter, "%s", places_[i].name); else thing_n(open_place, places_[i].kind, "%s", places_[i].name);
        face(places_[i].pic);
        if (here) { state(S_ON); value(inside() ? "you are in it" : "open"); }
        tip("%s%s", places_[i].text, here ? "" : "\n\nIt floats high above the map. In a server the host opens it.");
        does(here ? inside() ? "Press to go back to the map" : "Press to go in" : "Press to open it");
    }
    tiles(1, 0);
}
static void join_page(void)
{
    static const char *const name[3] = { "Any team", "Red", "Blue" };
    static const uint32_t c[3] = { QUIET, 0xF0695EFF, 0x6BA8FFFF };
    now_there();
    if (i_decide() || !games_any()) words("%s", games_teams_text());
    head("My team");
    tiles(3, 74);
    for (int i = 0; i < 3; i++) { thing_n(join_side, i - 1, "%s", name[i]); tint_(c[i]); if (games_pick() == i - 1) { state(S_ON); value(" "); } tip("Now, and in every new game with teams. You are brought to your side. A team that has more players already is full."); does("Press to join"); }
    tiles(1, 0);
    head("Places");
    if (frost_here()) { thing_to(go_boss, "Go to the boss"); face(P_I_HERE); does("Press to go there"); }
    if (in_room && !am_host) words("The host opens the places and starts the games.");
    else { if (arena_kind() && in_room) { thing_to(arena_bring, "Bring everyone in"); face(P_I_BRING); does("Press to bring them"); } place_tiles(); }
    about(P_I_PEOPLE, "Join a game", "Pick your team here, and go to where the game is.%s", am_host || !in_room ? "" : "\n\nThe host of this server starts the games.");
}
static void arena_page(void)
{
    words("%s", arena_status());
    if (arena_kind()) {
        tiles(inside() || !in_room ? 2 : 3, 74);
        thing_to(inside() ? arena_leave : arena_enter, inside() ? "Back to the map" : "Go in"); face(inside() ? P_I_LEAVE : P_I_ENTER);
        if (in_room) { thing_to(arena_bring, "Bring all in"); face(P_I_BRING); }
        thing_to(arena_close, "Close it"); face(P_I_CLOSE); tint_(RED_);
        tiles(1, 0);
    }
    place_tiles();
    char s[400];
    snprintf(s, sizeof s, "They float high above the map, and everyone with the mod can go in. The sports hall, the graveyard and the castle open with their games.\n\nYour best on the shooting range: %d.%s%s", range_best(), arena_paints() ? "\n\n" : "", arena_paints() ? paint_best() : "");
    about(P_I_ARENA, "Places", "%s", s);
}

static void next_minutes(void) { int m = pr_option("set_minutes", 5); pr_put("set_minutes", m >= 20 ? 3 : m >= 10 ? m + 5 : m >= 5 ? 10 : 5); }
static void flag_guns(void) { pr_put("set_flag_guns", !pr_get("set_flag_guns")); }
static void paint_map(void) { pr_put("set_paint_fort", !pr_get("set_paint_fort")); }
static void plain_guns(void) { pr_put("set_plain_guns", !pr_get("set_plain_guns")); }
static void next_kills(void) { int v = pr_option("set_kill_goal", 10); pr_put("set_kill_goal", v >= 50 ? 5 : v >= 20 ? v + 10 : v + 5); }
static void next_course(void) { pr_put("set_park", (pr_option("set_park", 0) + 1) % 4); }
static void game_set_page(void)
{
    static const char *const courses[4] = { "Another one each time", "Easy", "Medium", "Hard" };
    head("All games");
    thing_to(next_minutes, "Length of a game"); face(P_I_CLOCK); value("%d minutes", pr_option("set_minutes", 5)); does("Press for the next choice");
    head("Against each other");
    thing_to(next_kills, "Kill race: kills to win"); face(P_I_SKULL2); value("%d", pr_option("set_kill_goal", 10)); does("Press for the next choice");
    head("Shooting");
    thing_to(paint_map, "Paintball map"); face(P_I_SPLAT); value(pr_get("set_paint_fort") ? "The fort" : "The field"); does("Press for the other one");
    thing_to(plain_guns, "Everyone uses the Marker"); face(P_I_GUN); turned(pr_get("set_plain_guns")); tip("On: nobody uses the paint guns from the shop, so everyone has the same.");
    thing_to(flag_guns, "Paint guns in capture the flag"); face(P_I_FLAG); turned(pr_get("set_flag_guns")); tip("On: you can knock the others out with paint, not only by touching them.");
    head("Sports");
    thing_to(next_course, "Parkour race: which course"); face(P_I_STAIRS); value("%s", courses[pr_option("set_park", 0) & 3]); tip("Your times: %s", park_text()); does("Press for the next choice");
    about(P_I_SETTINGS, "Rules", "For the games you host.\n\nPaint guns: the right trigger shoots, the right grip reloads. Pick or buy yours in the shop.");
}

static void start_dungeon(void) { games_start(G_DUNGEON); }
static void dungeon_page(void)
{
    static const char *const hard[3] = { "Easy", "Normal", "Nightmare" }, *const record[3] = { "dg_best_easy", "dg_best_normal", "dg_best_nightmare" };
    int next = pr_option("set_dg_hard", 2) - 1;
    words("%s", dungeon_status());
    now_there();
    if (!dungeon_on()) { thing_to(start_dungeon, "Start the dungeon"); face(P_I_DUNGEON); loud(); does("Press to start it"); }
    thing_to(dungeon_next_hard, "Difficulty"); face(P_I_SKULL2); value("%s", hard[next < 0 || next > 2 ? 1 : next]); does("Press for the next choice");
    thing_to(arms_next_class, "My class"); face(P_I_ID); value("%s", class_names[arms_class()]); tip("%s", class_texts[arms_class()]); does("Press for the next one");
    head("Your best");
    for (int i = 0; i < 3; i++) fact(hard[i], "room %d", pr_get(record[i]));
    fact("Zombies", "wave %d", pr_get("zombie_best"));
    fact("Protect the castle", "wave %d", pr_get("castle_best"));
    about(P_CHEST, "Dungeon", "30 rooms, with a dragon at the end. Every third room has a boss, and then the merchant comes.\n\n- Touch a chest to open it: everyone finds their own things\n- Watch out for spikes, swinging axes, cracked floors and pools\n- <b>Left trigger</b>: potion, bomb or knife. Hold the <b>left grip</b> to take it, let go to throw\n- Hold a potion to your mouth to drink it");
}

static void race_alone(void) { race_start(0); }
static void race_all(void) { race_start(1); }
static void race_page(void)
{
    words("%s", race_status());
    if (race_on()) { thing_to(race_leave, "Leave the race"); face(P_I_LEAVE); }
    if (race_can_end()) { thing_to(race_end_all, "End the race for everyone"); face(P_I_STOP); tint_(RED_); }
    tiles(2, 74);
    thing_to(race_alone, "Race alone"); face(P_I_RUN); loud(); does("Press to start");
    thing_to(race_all, "Race with everyone"); face(P_I_FINISH); loud(); does("Press to start");
    tiles(1, 0);
    head("Your course on this map");
    fact("Checkpoints", "%s", race_course());
    tiles(2, 74);
    thing_to(race_add, "Add one where I stand"); face(P_I_PLUS); does("Press to add it");
    thing_to(race_remove, "Remove the last one"); face(P_I_MINUS); does("Press to remove it");
    thing_to(race_rings, "Rings in the air"); face(P_I_RING); tip("A new course for your hooks, made for you: rings between the trees and houses."); does("Press to make one");
    thing_to(race_show, race_shown() ? "Hide my checkpoints" : "Show my checkpoints"); face(race_shown() ? P_I_HIDE : P_I_EYE);
    tiles(1, 0);
    thing_to(race_delete, "Delete the course"); face(P_I_TRASH); tint_(RED_); again("Press again to delete it");
    about(P_I_FINISH, "Races", "Make a course of checkpoints, and race it alone or with everyone who has DoggoLeveling. They see each other's checkpoints and times.\n\nGreen is the next one.");
}

// ---- Bosses ----

static const char *const boss_texts[BOSSES] = {
    "Break its 7 ice plates, then cut the glowing core in its nape.",
    "One of the game's own titans, 60 metres tall, with a forest on its back.\n\nCut the 4 knots of roots on its elbows and knees, then its nape. Let go of it when the sap lights up!",
    "He slams the ground and nine jungle trees shoot up. He swings through them and throws bananas.\n\nCut the 4 golden rings on his wrists and ankles, then the red jewel in his crown. Be in the air when he lands or beats his chest.",
    "A giant bird. It dives, shoots feathers, calls lightning and blows you away.\n\nCut both wings, its tail and its crest, then the storm stone on its back.",
    "It swims under the ground: watch the dust. It bursts out under you and makes sinkholes.\n\nCut its 4 glowing rings when it is out, then the purple stone on its tail.",
    "A giant spider. Her webs make you slow, then she jumps on you.\n\nCut her 4 legs with the red bands, then the red mark on her back.",
    "Your blades do nothing to it. It spits barrels of powder with a burning fuse: hit a barrel, and it flies back into its mouth. The harder you hit, the more it hurts.\n\nBe quick, or the barrel blows up where it lies.",
    "It burns, so nothing can cut it. Stand behind one of the pillars of ice: it dives at you, crashes into the ice and its fire goes out.\n\nThen cut the stone on its back while it lies on the ground.",
    "A memory game: its five runes light up one after the other. When it goes down on its knees, cut them in the same order.\n\nThree times: first 3 runes, then 4, then 5. A wrong one and it starts over.",
    "A duel: blades go through him. Stay close when he lifts his sword, and swing hard when it says NOW! Then you can cut him.\n\nLater there are four of him: only the real one has a shadow. Cut that one.",
    "<color=" BLUE ">Only in Shiganshina.</color> It tears the back wall in two and waits outside: first cut the glowing napes of its titans. Then it comes in.\n\nONE hook into a slab on it, the OTHER into a tower of rubble, and hold on: the slab tears off. Cut the wound under it before it is covered again.",
    "<color=" BLUE ">Only in the Better Titan Forest.</color> He sleeps in the giant house. Press Take me to it.\n\n- Axe: cut the glowing notch in both his boots, then BOTH hooks into him and pull him over\n- Chainsaw: cut open his three red cans of fuel, then hit the saw: sparks set him on fire\n- If he gets up again: pull the trees with a glowing ring down on him, with both hooks",
    "<color=" BLUE ">Only on Training, in Foxwood Camp.</color> The bell rings, everyone comes out of the houses, and she gives a speech. Then all her soldiers come. Each has a health bar: two or three cuts or two bullets, or one cut of 1,000. Your flare gun is a pistol now.\n\nThen she fights herself: jump away from her lunge, or shoot the three buckles off her coat. Hit her while she staggers.",
    "The real one of the game. Or shoot a <color=#C08A55>brown flare</color> (B changes the colour): he comes 3 seconds later, and a green flare sends him away.\n\nA cut of 1,000 takes off an arm or a leg. When his health is gone he calls four titans: kill them, then beat him once more. What you cut off grows back. With both legs off he is down: only his nape counts, and first you must cut off the hand he holds over it.\n\n<color=#8C94A6>Model, animations and voice by the makers of Attack on Quest, used with their permission.</color>",
    "A boxer, 22 metres tall. Or shoot a <color=#FFC83C>golden flare</color> (B changes the colour). A green one sends him away.\n\n- <b>1.</b> Cut his legs until he falls\n- <b>2. Crystal</b> on his calves, ankles and nape: 3 hits of 1,100 or more open a leg, then cut it 5 to 10 times, quickly. He does not limp: he gets wilder. Then the other leg, and he falls. One hit of 1,100 or more breaks his nape. If it is weaker he stands up: cut a leg 3 times, or hit his nape with 1,100\n- <b>3. Berserk:</b> lines glow on his body. He is much faster and hits 3 to 6 times in a row: six fists, a great leap, a bite, the back of his fist, a rock. 5,000 damage to his legs, and 1,500 more for each other player, brings him down: cut his glowing back, below the nape\n- <b>A minute without a hit</b> makes him slow, until somebody hits him\n\n<color=#8C94A6>Made by the makers of Attack on Quest, used with their permission.</color>",
    "Two titans, and the host chooses who comes: on the page Bosses, at the side. Or shoot a <color=#3C96FF>blue flare</color>.\n\n- <b>Porco</b> climbs, leaps and bites. His mask is too hard. Cut him while he hangs or flies, and he falls\n- <b>Falco</b> flies and dives. Cut his wings, and he crashes\n\nThen only the nape counts.\n\n<color=#8C94A6>Models by HiGuys920, CC BY 4.0, changed.</color>",
    "107 metres tall. Call him here, or with a <color=#FF5CA8>pink flare</color>. Stay away: he comes with an explosion.\n\nHook on to him and cut his nape. Or cut his ankles: he falls on his knees, and your cuts do much more.\n\n- <b>Steam</b> and gusts, often: get off him, or you burn\n- <b>His feet and fists</b> make waves over the ground, and rocks rain down: stay in the air\n- <b>In Shiganshina</b> he tears houses out of the town and throws them: get out of the orange circle on the ground\n- <b>He glows:</b> 5 seconds, then he explodes. Get 60 metres away\n- <b>His last attack:</b> smoke hides him. After 10 seconds it glows orange, 10 seconds later all of it explodes. Get more than 130 metres away! Then he is on his knees: finish him.\n\n<color=#8C94A6>Model by Falah3D, CC BY 4.0, changed.</color>",
    "The burning giant. Call him here, or with an <color=#FF6A10>orange flare</color>.\n\nLand on his back and cut his nape. The air near him burns: keep moving.\n\n- <b>His arms</b> sweep and slam: a wave runs over the ground\n- <b>He shakes:</b> jump off\n- <b>He rises up:</b> hit his open belly. Enough hits, and he falls and lies still\n- <b>In Shiganshina</b> he hangs on the wall, right of the gate. Blades do next to nothing there: throw the <b>barrels</b> on the wall at him, with the grip\n- <b>At 75%, or after 3 minutes,</b> he breaks the wall. Now cuts on his nape count in full. When nobody hits him he heals. A barrel from a roof makes him weak for 12 seconds\n- <b>When nearly every home is gone,</b> the town has fallen and nobody gets a reward\n- <b>At the end</b> he swells and glows, and bursts: get far away\n\n<color=#8C94A6>Model by Lightning McQueen productions, CC BY 4.0, changed.</color>",
    "80 metres tall and silent. Call her here, or with an <color=#FF6A10>orange flare</color>: the host chooses which of the three comes, on the page Bosses, at the side.\n\nHook on to her and cut her nape. Or cut her ankles: she goes down on her knees.\n\n- <b>Her hand on the ground glows:</b> spikes of bone shoot up. Be in the air! You can hook on to them while they stand\n- <b>Spears</b> of bone fly at those who are far away\n- <b>A plate of bone</b> over her nape: break it, or cut her ankles\n- <b>Her scream</b> throws you back\n\nAt half of her health the spikes come twice.\n\n<color=#8C94A6>Model by HiGuys920, CC BY 4.0, changed.</color>",
    "260 metres long, and he walks on his ribs. Call him here, or with an <color=#FF6A10>orange flare</color>: the host chooses which of the three comes, on the page Bosses, at the side.\n\nHook on to his ribs, climb up on his spine and run along it to his nape, behind the head. Or cut the ribs of one side: he sinks down on that side.\n\n- <b>Ribs</b> lift and stab down in a row\n- <b>Spikes</b> stand up along his spine: a warning runs along, then jump\n- <b>Splinters of bone</b> rain down on the marked places\n- <b>His head</b> sweeps over the ground in front of him\n\n<color=#8C94A6>Model by HiGuys920, CC BY 4.0, changed.</color>" };
static void boss_call(int b) { boss_pick = b; pr_put("set_lastboss", b); frost_summon(b); }
static const char *boss_pays(int i) { static char t[60]; snprintf(t, sizeof t, "%s coins and XP%s", num(worth_boss(i) * (hard_of(i) ? 2 : 1)), hard_of(i) ? ", and a purple trophy" : ""); return t; }
static int boss_hard_n(int i) { char k[24]; snprintf(k, sizeof k, "hard_%s", boss_stats[i]); return pr_get(k); }
static void boss_order(int o) { if (o < 100) ape_order(o); else eren_order(o - 100); }
static void boss_choose(int i) { boss_pick = i; pr_put("set_lastboss", i); }
static void boss_call_it(void) { boss_call(boss_pick); }
static void boss_two(void);
static void boss_hardness(int on) { hard_set(boss_pick, on); }
static void boss_third(void);
static void boss_away(void) { if (boss_pick >= B_APE) frost_dismiss_one(boss_pick); else frost_dismiss(); }
static void boss_how(void) { int k = boss_pick; to_page(BOSS_HOW); row = k; }
static void jaw_choose(int i) { if (jaw_picked() != i) jaw_next(); }
static const char *const third_[] = { "By chance", "Always", "Never" };
static const char *const flare_names[] = { "Brown flare", "Golden flare", "Blue flare", "Pink flare", "Orange flare" };
static void boss_page(void)
{
    static const struct { int order; const char *text; } ape[] = { { APE_COME, "Come to me" }, { APE_SLAM, "Slam" }, { APE_SWEEP, "Swing" }, { APE_GRAB, "Snatch" }, { APE_THROW, "Throw" } },
        eren[] = { { 100 + EREN_COME, "Come" }, { 100 + EREN_HOOK, "Punch" }, { 100 + EREN_COMBO, "Punch x3" }, { 100 + EREN_CHARGE, "Charge" }, { 100 + EREN_HAMMER, "Hammer" }, { 100 + EREN_KICK, "Spin kick" }, { 100 + EREN_JUMP, "Fly kick" }, { 100 + EREN_STOMP, "Stomp" }, { 100 + EREN_POUND, "Six fists" }, { 100 + EREN_LEAP, "Leap" }, { 100 + EREN_BITE, "Bite" }, { 100 + EREN_BACKFIST, "Backfist" }, { 100 + EREN_HURL, "Rock" }, { 100 + EREN_ROAR, "Scream" } };
    int any = frost_here() || ape_here() || bosses_rushing(), c = boss_pick = quick_boss(), won = pr_get(boss_stats[c]);
    boss_there();
    if (c >= B_APE && !bosspak_in()) words("Doggo Bosses is not here yet, and the %s needs it. You can get it in Settings, Updates.", boss_name(c));
    if (kit_many() && i_decide()) words("Those who come with a flare can be here together. Choose one more and call it.");
    if (!any && !am_host && !solo_can()) words("%s", !in_room ? "Go to a map first." : "Only the host can call a boss.");
    tiles(5, 226);
    for (int at = 0; at <= B_GIANTS; at++) {                 // the three giants share one place
        int i = at == B_GIANTS ? giant_now() : at, n = pr_get(boss_stats[i]), h = boss_hard_n(i);
        thing_n(boss_choose, i, "%s", boss_name(i));
        face(P_BOSS_FROST + i);
        if (n) value(h ? "<color=#C39BEE>beaten on hard</color>" : "<color=" GOLD ">beaten %d x</color>", n); else value("not beaten yet");
        if (i == c) state(S_ON);
    }
    // what you have chosen, on the right side
    about(P_BOSS_FROST + c, boss_name(c), "%s, %d minutes.\n%s%s%s%s", boss_pays(c), c >= B_COLOSSAL ? 12 : c == B_EREN ? 7 : 5, c == B_EREN ? "Hard: he goes berserk." : c == B_JAW ? "Normal: he roars before he leaps at you. Hard: much faster, and he leaps to where you are going." : c == B_COLOSSAL ? "Normal: half the health, less steam. Hard: far bigger explosions, much more smoke." : c > B_COLOSSAL ? "Hard: twice the health, faster, and less warning." : "Hard: twice the health, faster.", won && *boss_time(c) ? "\n<color=" GOLD ">Your best: </color>" : "", won ? boss_time(c) : "", "");
    beside();
    unsigned char list[BOSSES] = { 0 };
    frost_list(list);
    int here = list[c];
    tiles(here && i_decide() ? 2 : 1, 0);
    thing_to(boss_call_it, here ? "Call it again" : "Call it"); face(P_I_BELL); loud();
    if (here && i_decide()) { thing_to(boss_away, "Send it away"); face(P_I_STOP); tint_(RED_); }
    tiles(1, 0);
    if (c == B_JAW) { tiles(2, 0); thing_n(jaw_choose, 0, "Porco"); turned(!jaw_picked()); thing_n(jaw_choose, 1, "Falco"); turned(jaw_picked()); tiles(1, 0); }
    if (c >= B_GIANTS) { tiles(3, 0); for (int i = 0; i < 3; i++) { thing_n(giant_pick, i, "%s", giants[i]); turned(giant() == i); } tiles(1, 0); }
    if (c == 11) { int v = pr_get("set_jack3"); thing_to(boss_third, "His third phase"); face(P_I_TREE); value("%s", third_[v < 0 || v > 2 ? 0 : v]); }
    tiles(2, 0); thing_n(boss_hardness, 0, "Normal"); face(P_I_SWORDS); turned(!hard_of(c)); thing_n(boss_hardness, 1, "Hard"); face(P_I_FIRE); turned(hard_of(c)); tiles(1, 0);
    if (c >= B_APE) { int f = c > B_GIANTS ? B_GIANTS - B_APE : c - B_APE; thing_n(flare_flip, f, "%s", flare_names[f]); face(P_I_AIM); turned(flare_ticked(f)); }
    else if (c >= 2) { thing_to(boss_two, "Call it with the Frost Titan"); face(P_I_PEOPLE); }
    thing_to(boss_how, "How to beat it"); face(P_I_BOOK);
    if (i_decide() && here && c == B_APE) { head("Tell him"); tiles(2, 54); for (unsigned i = 0; i < sizeof ape / sizeof *ape; i++) thing_n(boss_order, ape[i].order, "%s", ape[i].text); }
    if (i_decide() && here && c == B_EREN) { head("Tell him"); tiles(3, 50); for (unsigned i = 0; i < sizeof eren / sizeof *eren; i++) thing_n(boss_order, eren[i].order, "%s", eren[i].text); }
}

static void boss_two(void) { if (boss_pick < 2) note("Pick another one: the second is the Frost Titan"); else bosses_pair(boss_pick); }
static void boss_third(void) { pr_put("set_jack3", (pr_get("set_jack3") + 1) % 3); }
static void timer_colour(void) { records_next_colour(0); }
static void kills_colour(void) { records_next_colour(1); }
static void place_here(void) { frost_set_place(1); }
static void place_back(void) { frost_set_place(0); }
#define HARD_ARMOURED_TEXT "The game's own Armoured Titan, called by the host's black flare. Hard: he wears his armour, as in Fight for Shiganshina. Break the plates of a leg with thunder spears, cut behind his knee until he goes down, put 3 spears in his nape, then cut it. Everyone with the mod gets thunder spears while he is here."
static void armoured_flip(void) { hard_set_armoured(!hard_of(HARD_ARMOURED)); }
static void boss_more_page(void)
{
    int armoured = pr_get("hard_armoured");
    int best = pr_get("rush_best");
    head("More than one");
    thing_to(boss_two, "The Frost Titan and one more"); face(P_I_PEOPLE); tip("Two at once: the Frost Titan, and the one you chose on the page All bosses (%s). Both have a bit less health, and each gives half of its reward.", boss_name(boss_pick)); does("Press to call them");
    if (!bosses_rushing()) thing_to(bosses_rush, "Boss rush"); else thing_to(frost_dismiss, "Stop the boss rush");
    face(P_I_WATCH); tip("Nine bosses against the clock, with less than half of their health.\n\nEach gives half of its reward, and at the end %s more.", num(W_RUSH));
    if (best) value("best %d:%02d", best / 60, best % 60);
    does(bosses_rushing() ? "Press to stop it" : "Press to start it");
    head("The game's Armoured Titan");
    thing_to(armoured_flip, "Hard: with his armour"); face(P_I_SHIELD); turned(hard_of(HARD_ARMOURED)); tip("%s%s", HARD_ARMOURED_TEXT, i_decide() ? "" : "\n\nThe host decides about this one."); does("Press to switch it");
    if (armoured) value("<color=#C39BEE>%d x beaten</color>", armoured);
    head("Where they come");
    tiles(2, 74);
    thing_to(place_here, "Here, where I stand"); face(P_I_HERE);
    thing_to(place_back, "The game's own place"); face(P_I_AGAIN);
    tiles(1, 0);
    thing_to(frost_go, "Take me there"); face(P_I_ENTER); tip("%s", frost_where()); does("Press to go there");
    head("The clock on your handle");
    tiles(2, 74);
    thing_to(timer_colour, "Timer"); face(P_I_CLOCK); value("<color=%s>%s</color>", records_colour_code(0), records_colour(0)); does("Press for the next colour");
    thing_to(kills_colour, "Kills"); face(P_I_SKULL2); value("<color=%s>%s</color>", records_colour_code(1), records_colour(1)); does("Press for the next colour");
    tiles(1, 0);
    about(P_I_SETTINGS, "Options", "How and where the bosses come, and the colours of the clock on your handle.");
}
static int times_boss = -1;
static void times_choose(int b) { times_boss = b; }
static void times_page(void)
{
    if (times_boss < 0) times_boss = quick_boss();
    if (*records_last()) words("<color=" GOLD ">Last fight</color>  %s", records_last());
    tiles(5, 226);
    for (int i = 0; i < BOSSES; i++) {
        int worlds;
        const char *best = records_best(i, &worlds);
        thing_n(times_choose, i, "%s", boss_name(i));
        face(P_BOSS_FROST + i);
        if (!*best) value("no time yet"); else value(worlds ? "<color=#7CE36A>record %s</color>" : "<color=" GOLD ">%s</color>", best);
        if (i == times_boss) state(S_ON);
    }
    about(P_BOSS_FROST + times_boss, boss_name(times_boss), "%s", "");
    beside();
    for (int k = 0; k < 4; k++) {
        const char *who;
        int star, mine, b, w = records_way(times_boss, k, &b, &star, &who, &mine);
        words("<color=" GOLD "><b>%s, %s</b></color>", k > 1 ? "Hard" : "Normal", k & 1 ? "together" : "alone");
        if (b) fact("You", "%s%s", records_as_time(b), star ? " *" : ""); else fact("You", "<color=#8C94A6>none yet</color>");
        if (w) fact("World", "%s  <color=%s>%s</color>", who, mine ? "#7CE36A" : "#6BC5FF", records_as_time(w)); else fact("World", "<color=#8C94A6>none yet</color>");
    }
    words("<color=#8C94A6>* without dying. World records go from player to player when you meet in a server.</color>");
}
static void trophy_page(void)
{
    tiles(5, 226);
    for (int i = 0; i < BOSSES; i++) {
        int n = pr_get(boss_stats[i]), h = boss_hard_n(i);
        thing_to(0, "%s", boss_name(i));
        last()->still = 1;
        face(P_BOSS_FROST + i);
        if (!n) value("not yet"); else value(h ? "<color=#C39BEE>%d x, %d hard</color>" : "<color=" GOLD ">%d x</color>", n, h);
        tip(n ? "Beaten %d times, %d of them on hard.\n\n<color=" GOLD ">Best times</color>\n\n%s" : "Not beaten yet.", n, h, *boss_time(i) ? boss_time(i) : "none yet");
    }
    int armoured = pr_get("hard_armoured");
    thing_to(0, "Armoured Titan");
    last()->still = 1;
    face(P_I_SHIELD);
    if (!armoured) value("not on hard yet"); else value("<color=#C39BEE>%d x hard</color>", armoured);
    if (armoured) tip("The game's own, with his armour: beaten %d times.", armoured); else tip("The game's own, with his armour: not beaten yet.\n\nSwitch him to hard on the page Options.");
    about(P_TROPHY, "Trophies", "Your best time for each boss.\n\nA gold star: without dying. Purple: on hard.\n\nThere is no time in the boss rush or with two at once.");
}
static void looks_page(void)
{
    int mine = i_decide();
    const char *host = mine ? "" : "\n\nThe host decides about this one.";
    thing_to(looks_switch_all, "Better bosses, for everyone"); face(P_I_PEOPLE); turned(looks_all()); tip("The bosses of the game. Everyone with the mod in your server sees them. %s%s", looks_status(), host);
    thing_to(looks_switch_mine, "Better bosses, only for me"); face(P_I_EYE); turned(looks_mine()); tip("Only you see them, on every server.");
    thing_to(titanlooks_switch_all, "Better titans, for everyone"); face(P_I_PEOPLE); turned(titanlooks_all()); tip("The normal titans, the abnormal ones and the crawlers: new skin, muscles, faces and hair. %s\n\nWhat you can hit stays exactly the same, so nobody has an advantage.%s", titanlooks_status(), host);
    thing_to(titanlooks_switch_mine, "Better titans, only for me"); face(P_I_EYE); turned(titanlooks_mine()); tip("Only you see them, on every server.");
    about(P_BOSS_BEAST, "Better bosses", "The bosses of the game with rounder and richer bodies and new pictures. The Warhammer Titan has a new hammer, spear, sword and whip.\n\nOnly how they look changes: they are just as strong and as fast.\n\n<color=#8C94A6>Made from the models of Attack on Quest, with the permission of its makers.</color>");
}

// ---- Maps ----

static void birds_switch(void) { pr_put("off_birds", pr_get("off_birds") != 1); }
static void hoppers_switch(void) { pr_put("off_hoppers", pr_get("off_hoppers") != 1); }
/// On the page of all maps and on that of the caves: you find it without going through the caves first.
static void monsters(void)
{
    thing_to(creeps_switch, "Cave monsters, for me"); face(P_I_GHOST); turned(creeps_on()); tip("Deep Caverns, from 70 metres below the old halls on: you are not alone down there.\n\nOff: none come for you, you don't see or hear those of others, and they can't hurt you. Every player chooses for himself.\n\nOn: something follows you on the way you came, and stands still while you look at it. Stations and the secret rooms are safe. 150 coins if you kill one.");
}
static void level_page(void)
{
    static const struct { int page; const char *name; short pic; const char *text; } m[] = {
        { FOREST, "Titan Forest", P_MAP_FOREST, "The forest goes on far behind its old edge: villages, mills, towers, ruins and one giant house." },
        { TRAINING, "Training: Foxwood Camp", P_MAP_CAMP, "A camp in the woods around the field: barracks, stables, a smithy, and frames to swing through." },
        { UTGARD, "Utgard", P_MAP_UTGARD, "The old keep with new stone, or Greywatch: a much bigger fortress in its place." },
        { TOWN, "Shiganshina", P_MAP_TOWN, "New houses, gates, churches, towers and bridges. Or the old map of AoQ 0.3." },
        { CAVERN, "Crystal Caverns", P_MAP_CAVE, "Glowing crystals in many colours, or Deep Caverns with many more caves." } };
    if (!maps_in()) words("Doggo Maps is not here yet. You can get it in Settings, Updates.");
    tiles(2, 250);
    for (int i = 0; i < 5; i++) {
        const char *s = i == 0 ? forest_here() == 2 ? "on" : forest_here() == 1 ? "better look" : forest_wanted() ? "on, go to that map" : "off" : i == 1 ? camp_status() : i == 2 ? utgard_wanted() ? utgard_status() : utgard_looks() ? "better look" : "off" : i == 3 ? town_map_wanted() ? town_map_status() : town_looks() ? "better look" : "off" : cave_deep() ? "Deep Caverns" : cave_ember() ? "Ember Caverns" : cave_blue() ? "Blue crystals" : cave_status();
        thing_n(to_page, m[i].page, "%s", m[i].name); face(m[i].pic); value("%s", nice(s)); tip("%s", m[i].text); does("Press to open its page");
    }
    tiles(1, 0);
    monsters();
    about(P_I_MAPS, "Maps", "Maps of the game, made better.\n\nOnly the host of a server can switch a whole map, and everyone with the mod sees it. The better look you can always use for yourself.");
}
static void nature(void)
{
    tiles(2, 74);
    thing_to(birds_switch, "Birds"); face(P_I_BIRD); turned(pr_get("off_birds") != 1);
    thing_to(hoppers_switch, "Grasshoppers"); face(P_I_BUG); turned(pr_get("off_hoppers") != 1);
    tiles(1, 0);
}
static const char *who_decides(int mine) { return mine ? "You decide here. In a server everyone with the mod sees what you switch on." : "Only the host of this server can switch it."; }
#define ONLY_LOOK "Changes just how things look, and only you see it. It works on every server, also when the host does not have the mod."
static void forest_page(void)
{
    int mine = forest_mine();
    thing_to(forest_switch, "Better Titan Forest"); face(P_I_TREE); turned(forest_here() == 2 || forest_wanted()); sub("%s", nice(forest_status())); tip("%s", who_decides(mine));
    thing_to(forest_next_look, "Only the better look, for me"); face(P_I_EYE); turned(forest_looks()); if (forest_looks()) sub("%s", forest_here() == 2 ? "Not needed now: the whole map is on" : forest_here() ? "You see it now" : "On that map"); tip("The trees, the leaves and the floor.\n\n" ONLY_LOOK);
    thing_to(forest_next_limit, "Titans at once"); face(P_I_BOSS); if (mine) value("%d", forest_limit()); else value("the host decides"); tip("If it gets slow, choose fewer of them. Titans walk around in all of the forest."); does("Press for the next choice");
    thing_to(sky_next, "Day and night"); face(P_I_NIGHT); value("%s", nice(sky_status())); tip("A day takes 14 minutes. At night there are lamps and fireflies."); does("Press for the next choice");
    nature();
    about(P_MAP_FOREST, "Titan Forest", "The forest goes on far behind its old edge: villages, mills, towers, ruins, one giant house, refill stations, birds, crickets, and nights with lamps and fireflies.\n\n%s", who_decides(mine));
}
static void training_page(void)
{
    int mine = forest_mine();
    thing_to(camp_switch, "Foxwood Camp"); face(P_I_CAMP); value("%s", nice(camp_status())); tip("The camp with all its houses.\n\n%s", who_decides(mine)); does("Press for the next choice");
    thing_to(camp_next_look, "Only the better look, for me"); face(P_I_EYE); value("%s", nice(camp_look_status())); tip("The trees and the meadow.\n\n" ONLY_LOOK); does("Press for the next choice");
    thing_to(sky_next, "Day and night"); face(P_I_NIGHT); value("%s", nice(sky_status())); tip("At night the lamps of the camp are lit, under stars and a moon."); does("Press for the next choice");
    nature();
    about(P_MAP_CAMP, "Foxwood Camp", "A camp in the woods around the field: barracks, a mess hall, stables, a smithy, frames to swing through and a course of beams, walls and nets.\n\n%s", who_decides(mine));
}
static void town_page(void)
{
    int mine = forest_mine();
    thing_to(town_map_switch, "The new Shiganshina"); face(P_I_TOWN); value("%s", nice(town_map_status())); tip("Tall gates with a crowned sun, the headquarters with its clock tower, six churches, watch towers, stone bridges, boats, 14 houses to walk into, stalls, carts, lamps and trees.\n\nWhile the Wall Ripper is here it sinks into the ground.\n\n%s", who_decides(mine)); does("Press for the next choice");
    thing_to(town_old_switch, "The old Shiganshina"); face(P_MAP_OLDTOWN); value("%s", nice(town_old_status())); tip("The map as it was in AoQ 0.3: 190 houses, the castle, the river and a wall of 135 m.\n\nWhen a Quest is the host, titans there still walk the ways of today's streets, so some go through houses."); does("Press for the next choice");
    thing_to(town_titans_switch, "Only old titans"); face(P_I_BOSS); value("%s", nice(town_titans_status())); tip("On the old map: only the titans that game had."); does("Press for the next choice");
    thing_to(town_next_look, "Only the new look, for me"); face(P_I_EYE); value("%s", nice(town_status())); tip("Beams, windows, doors, tiles and stone for all 1,277 houses, the wall, the gates and the bridges, and new streets. Every shape stays the game's own.\n\n" ONLY_LOOK); does("Press for the next choice");
    about(P_MAP_TOWN, "Shiganshina", "%s", who_decides(mine));
}
static void cavern_page(void)
{
    int mine = forest_mine();
    thing_to(cave_deep_switch, "Deep Caverns"); face(P_MAP_CAVE); value("%s", nice(cave_deep_status())); tip("The same map with many more caves: 23 halls, two deep shafts and 28 km of tunnels, 590 m down. The deeper you go, the darker it gets. Look for lanterns: there you get gas and blades. Not every lantern is one.\n\nFive secret rooms are hidden down there. Look for a paw on the floor, and trust no wall.\n\nPlayers without the mod don't have these caves: they see you inside the rock, and they can't follow you.\n\nTitans stay in the upper caves, and come into them only when a PC is the host.\n\n%s", who_decides(mine)); does("Press for the next choice");
    monsters();
    thing_to(cave_ember_switch, "Ember Caverns"); face(P_I_FIRE); value("%s", nice(cave_ember_status())); tip("Another cave, as big as the two halls you know. Thick columns of rock instead of the crystal forest, a ring of stone hanging in the middle of each hall, bridges high up, ledges along the walls, and amber and rose crystals.\n\nPlayers without the mod still see and hit the old map, so play it with people who have the mod.\n\n%s", who_decides(mine)); does("Press for the next choice");
    thing_to(cave_blue_switch, "Blue crystals, for me"); face(P_I_GEM); value("%s", nice(cave_blue_status())); tip("The map exactly as the game has it, every pillar, wall and floor, with new rock and clear blue crystal that has cracks and light inside. You hook and hit what you see, because the shapes are the game's own.\n\n" ONLY_LOOK); does("Press for the next choice");
    thing_to(cave_next_look, "Many colours, for me"); face(P_I_GEM); value("%s", nice(cave_status())); tip("The two halls you know, with new rock, moss, water, and 236 glowing crystals in many colours.\n\n" ONLY_LOOK); does("Press for the next choice");
    about(P_MAP_CAVE, "Crystal Caverns", "You can hook and hit every crystal that is longer than your arm.");
}
static void utgard_page(void)
{
    int mine = forest_mine();
    thing_to(utgard_switch, "The map"); face(P_I_CASTLE); value("%s", nice(utgard_status())); tip("- The old keep: the castle you know, with new stone, furniture and a wild moor around it\n- Greywatch: a much bigger fortress in its place, with walls, halls and towers to swing through\n\nWhen the map changes under your feet, you are brought to the top of the tower.\n\n%s", who_decides(mine)); does("Press for the next choice");
    thing_to(utgard_next_look, "Only the better look, for me"); face(P_I_EYE); value("%s", nice(utgard_look_status())); tip("The stone and the ground.\n\n" ONLY_LOOK); does("Press for the next choice");
    thing_to(sky_next, "Day and night"); face(P_I_NIGHT); value("%s", nice(sky_status())); does("Press for the next choice");
    nature();
    about(P_MAP_UTGARD, "Utgard", "The old keep with a wild moor around it, or Greywatch, a fortress to swing through.\n\n%s", who_decides(mine));
}

// ---- Shop ----

static void lock_word(void) { if (mods_locked()) words("<color=" RED "><b>Locked.</b> %s.</color>", mods_lock_text()); }
static void buy_weapon(int i)
{
    if (pr_get(i ? "own_spear" : "own_boomerang") == 1) note("You own it already");
    else if (i) pr_buy_weapon("own_spear", "The thunder spears are", "They hang at your hips: press the grip with a hand at them", W_SPEARS);
    else pr_buy_weapon("own_boomerang", "The boomerang is", "Throw it with the buttons shown here", W_BOOMERANG);
}
static void weapon_next(int k) { weapon_next_button(k / 2, k % 2); }
static void shop(void)
{
    static const struct { const char *key, *name, *text; short pic; } w[2] = {
        { "own_boomerang", "Boomerang", "Flies out, cuts napes on the way and comes back to your hand.", P_I_BOOMERANG },
        { "own_spear", "Thunder spears", "They hang at your hips, 3 on each side. Press the grip with a hand at them: that hand takes one, and it hangs under its handle. Your blades stay. Press the grip of that hand twice to fire. Pull that hand back and it explodes, also while it flies. For the next one, reach to your hip again. A refill station fills them with your gas and blades, and when you die you have all six again.\n\nThe spear flies to the reticle of that hand and sticks. It only hurts near the nape.", P_I_ROCKET } };
    lock_word();
    for (int i = 0; i < 2; i++) {
        int have = pr_get(w[i].key) == 1;
        head("%s", w[i].name);
        thing_n(buy_weapon, i, have ? "You have it" : "Buy it"); face(w[i].pic); called("%s", w[i].name); if (have) state(S_MINE); else price(i ? W_SPEARS : W_BOOMERANG);
        tip("%s\n\n<color=#F0A650>Kills with it count for your own total, but not for the world leaderboard.</color>", w[i].text); if (have) does(i ? "It is yours" : "It is yours. Fire it with the buttons below");
        if (i) {
            int level = spears_range_level();
            if (!have) continue;
            thing_to(spears_switch, "Use them"); face(P_I_ROCKET); turned(spears_used()); tip("Off: no thunder spears hang at your hips. You keep them, and the longer cord too.\n\nFight for Shiganshina and the hard Armoured Titan still lend them to you.");
            thing_to(spears_buy_range, "Longer cord"); face(P_I_ROCKET); sub("Level %d of 5. Your spears fly %d m now", level, spears_range()); part(level / 5.f);
            if (level >= 5) { state(S_MINE); value("%d m", spears_range()); } else price(2000);
            tip("A thunder spear explodes by itself at the end of its cord. Each of the five levels makes the cord 10 metres longer: 110 m without, 160 m with all of them.\n\nYou have level %d of 5: %d m.", level, spears_range());
            does(level >= 5 ? "You have all of it" : "Press for level %d: %d m", level + 1, spears_range() + 10);
            continue;
        }
        tiles(2, 74);
        thing_n(weapon_next, i * 2, "Press"); face(P_I_HAND); value("%s", weapon_button(i, 0)); tip("The button that fires it."); does("Press for the next button");
        thing_n(weapon_next, i * 2 + 1, "Hold"); face(P_I_FIST); value("%s", weapon_button(i, 1)); tip("The button you hold meanwhile, so that it never goes off by accident."); does("Press for the next button");
        tiles(1, 0);
    }
    if (!fair_ready()) words("<color=" RED ">They are off: %s</color>", fair_why());
    about(P_I_ROCKET, "Weapons", "For the fight against titans. Buy them once, and they are yours for good.\n\n<color=#F0A650>Kills with these count for your own total, but not for the world leaderboard.</color>");
}

static const short perk_pics[PERKS] = { P_I_RUN, P_I_JUMP, P_I_BOLT, P_I_HOOK, P_I_RULER, P_I_WIND, P_I_GAS, P_I_HEART, P_I_BLADE, P_I_SPARK, P_I_HAND, P_I_ARROW, P_I_SWAP, P_I_GRAD, P_I_SACK, P_I_CLOVER, P_I_BOSS, P_I_TASKS, P_I_TAGS, P_I_WATCH };
static void perk_page(int from, int to)
{
    lock_word();
    for (int i = from; i < to; i++) {
        int have = pr_owned(i);
        thing_n(pr_buy, i, "%s", perks[i].name); face(perk_pics[i]); sub("%s", perks[i].text);
        part(have / (float)MAXPERK);
        int need = have >= MAXPERK ? 0 : pr_needs(i);
        if (have >= MAXPERK) { state(S_MINE); value("all of it"); } else if (need) { state(S_NOT); value("level %d", need); } else price(worth_perk(have + 1));
        tip("%s.\n\nYou have level %d of %d.", perks[i].text, have, MAXPERK);
        if (need) does("You need level %d for the next one. You are level %d", need, pr_level()); else does(have >= MAXPERK ? "You have all of it" : have ? "Press for level %d" : "Press to buy it", have + 1);
    }
    thing_to(pr_remove_perks, "Give all perks back"); face(P_I_AGAIN); tint_(RED_); tip("You get back what they cost you."); again("Press again to give them back");
    about(from ? P_I_SACK : P_I_FIST, from ? "Reward perks" : "Fight perks", from ? "More coins and XP. They don't change anything for the leaderboard.\n\nThe five levels of a perk open with your own level: 1, 5, 10, 20 and 30." : "They make you faster and stronger.\n\nThe five levels of a perk open with your own level: 1, 5, 10, 20 and 30.\n\n<color=#F0A650>While these are on, your kills don't count for the leaderboard.</color> You can switch them off in Settings.");
}
static void fight_page(void) { perk_page(0, FIGHT); }
static void reward_page(void) { perk_page(FIGHT, PERKS); }

static int pet_face(int i)                                    // its picture on the board. The small bosses have the picture of the big ones
{
    if (i < PETS) return board_named("pet_", models[i].id);
    const char *b = boss_stats[i - PETS];
    int p = board_named("boss_", !strcmp(b, "widow") ? "spider" : !strcmp(b, "ember") ? "dragon" : !strcmp(b, "ape") ? "beast" : !strcmp(b, "eren") ? "attack" : b);
    return p >= 0 ? p : P_I_PAW;
}
static void pet_page(void)
{
    tiles(2, 74);
    thing_to(pet_next_angle, "Place"); face(P_I_HERE); value("%s", pet_side(pet_angle())); does("Press for the next place");
    thing_to(pet_next_size, "Size"); face(P_I_SIZES); value("%d%%", pet_percent()); does("Press for the next size");
    tiles(5, 190);
    for (int i = 0; i < pets_n; i++) {
        const Model *m = &models[i < PETS ? i : 0];
        thing_n(pet_use, i, "%s", pet_name(i)); face(pet_face(i));
        if (pet_worn() == i) { state(S_ON); value("with you"); does("Press to send it home"); } else if (pet_have(i)) { state(S_MINE); does("Press to call it"); } else if (i >= PETS) { state(S_NOT); value("%d of %d", pet_wins(i), PET_WINS); does("Beat it %d times on hard: %d of %d", PET_WINS, pet_wins(i), PET_WINS); } else if (m->need) { state(S_NOT); value("%d awards", m->need); does("You get it for %d awards", m->need); } else price(m->price);
    }
    about(pet_worn() >= 0 ? pet_face(pet_worn()) : P_I_PAW, "Pets", "They follow you, and everyone with this mod sees your pet where you see it.\n\nThey only look nice: they don't fight.\n\nBeat a boss 5 times on hard and you get a small one of it.");
}
static void skin_page(int grips)
{
    tiles(5, 160);
    for (int i = 0; i < skin_count; i++) {
        if (skins[i].grip != grips || (skin_reward(i) && !skin_have(i))) continue;      // not a reward that you don't have
        int p = board_named("skin_", skins[i].id);
        thing_n(skin_use, i, "%s", skins[i].name);
        if (p >= 0) face(p); else if (skins[i].colour) tint_((uint32_t)skins[i].colour << 8 | 255);
        if (skin_worn(i)) state(S_ON); else if (skin_have(i)) state(S_MINE); else price(skin_price(i));
    }
    about(P_I_GRIP, grips ? "Grips" : "Handles", grips ? "For the grip of your blades. Handles with a name on them cover the grip too." : "For the handles of your blades. The last one that you chose is on them.");
}
static void handle_page(void) { skin_page(0); }
static void grip_page(void) { skin_page(1); }

static void blade_page(void)
{
    int on = -1;
    tiles(5, 176);
    for (int i = 0; i < wear_count; i++) {
        if (wears[i].cape || !wear_shown(i)) continue;
        int p = board_named("blade_", wears[i].id);
        thing_n(wear_use, i, "%s", wears[i].name); face(p);
        if (wear_worn(i)) { state(S_ON); on = p; } else if (wear_have(i)) state(S_MINE); else price(wears[i].price);
    }
    about(on >= 0 ? on : P_I_BLADE, "Blades", "For your blades, and the spare ones at your hips. Players with this mod see them.");
}

static void style_use(int k) { look_use(k / 100, k % 100); }
static void style_page(void)
{
    static const char *const kinds[LOOKS] = { "Hats", "Trails", "Kill effects", "Titles" };
    static const short pics_[LOOKS] = { P_I_HAT, P_I_WIND, P_I_SPARK, P_I_MEDAL };
    static const char *const texts[LOOKS] = { "Others see it on your head.", "It follows you while you fly.", "It bursts out of a titan that you kill.", "It stands above your name." };
    for (int k = L_HAT + 1; k < LOOKS; k++) {
        head("%s", kinds[k]);
        tiles(k == L_TITLE ? 2 : 5, k == L_TITLE ? 74 : 160);
        for (int i = 1; i < look_n[k]; i++) {
            const Look *l = &looks[k][i];
            if (look_given(l) && !look_have(k, i)) continue;     // a reward that you don't have
            int p = k == L_HAT ? board_named("hat_", l->id) : -1;
            thing_n(style_use, k * 100 + i, "%s", l->name); face(p >= 0 ? p : pics_[k]); tip("%s", texts[k]);
            if (look_worn(k) == i) state(S_ON); else if (look_have(k, i)) state(S_MINE); else if (l->stat) { state(S_NOT); value("%s of %s", num(pr_get(l->stat)), num(l->goal)); part(l->goal ? pr_get(l->stat) / (float)l->goal : 0); does("You earn it"); } else price(l->price);
        }
        tiles(1, 0);
    }
    about(P_I_SPARK, "Style", "Trails, kill effects and titles. Players with DoggoLeveling see them.\n\nTitles cost nothing: you earn them.");
}

static void gun_page(void)
{
    static const short p[PAINT_GUNS] = { P_GUN_MARKER, P_GUN_PISTOL, P_GUN_SHOTGUN, P_GUN_RIFLE, P_GUN_SNIPER };
    tiles(3, 220);
    for (int i = 0; i < PAINT_GUNS; i++) {
        thing_n(paint_gun_use, i, "%s", paint_guns[i].name); face(p[i]); tip("%s", paint_guns[i].about);
        if (pr_get("paint_gun") == i && paint_gun_owned(i)) { state(S_ON); value("in your hand"); does("You use this one"); } else if (paint_gun_owned(i)) state(S_MINE); else price(paint_guns[i].price);
    }
    tiles(1, 0);
    about(P_GUN_MARKER, "Paint guns", "Your gun on the paintball maps. Others see which one you hold.\n\nThe right trigger shoots, the right grip reloads. The host of a game can decide that everyone uses the Marker.");
}
static void gear_up(void) { arms_buy_up(arms_mine()); }
static void gear_page(void)
{
    static const short p[ARMS] = { P_I_BLADE, P_ARM_SWORD, P_ARM_HAMMER, P_ARM_BOW, P_ARM_FIRE, P_ARM_ICE, P_ARM_STORM, P_ARM_HEAL }, q[ITEMS] = { P_ITEM_POTION, P_ITEM_BOMB, P_ITEM_KNIFE };
    int m = arms_mine();
    head("Weapons");
    tiles(4, 196);
    for (int i = 0; i < ARMS; i++) { thing_n(arms_use, i, "%s", arms[i].name); face(p[i]); tip("%s", arms[i].about); if (m == i) { state(S_ON); value("in your hand"); does("You fight with it"); } else if (arms_owned(i)) state(S_MINE); else price(arms[i].price); }
    tiles(1, 0);
    thing_to(gear_up, "%s", arms_ups[m].name); face(P_I_HAMMER); sub("The upgrade for the %s", m ? arms[m].name : "blades"); tip("%s\n\nTake another weapon to see its upgrade.", arms_ups[m].about); if (arms_up(m)) state(S_MINE); else price(arms_ups[m].price); if (arms_up(m)) does("You have it");
    head("To protect you");
    tiles(2, 98);
    thing_to(arms_use_shield, "Shield"); face(P_ARM_SHIELD); tip("On your left arm, with the sword, the hammer or a staff. Hold it towards a hit to block it."); if (arms_shield() == 2) { state(S_ON); value("on your arm"); } else if (arms_shield()) state(S_MINE); else price(SHIELD_PRICE);
    thing_to(arms_buy_armour, "Armour %d of 3", arms_armour()); face(P_I_SHIELD); tip("1 more health in the dungeon for each. You start with 3."); if (arms_armour() < 3) price(arms_armour_price()); else { state(S_MINE); value("all of it"); does("You have all of it"); }
    head("To use up");
    tiles(3, 176);
    for (int i = 0; i < ITEMS; i++) { thing_n(arms_buy_item, i, "%s: %d of %d", items[i].name, arms_items(i), items[i].most); face(q[i]); tip("%s\n\nYou get %d for this price.", items[i].about, items[i].n); price(items[i].price); }
    tiles(1, 0);
    about(P_ARM_SWORD, "Dungeon gear", "What you fight with in the dungeon. The boomerang and the thunder spears work there too.");
}

// ---- Me ----

static void skill_up(int t) { skill_buy(t); }
static void quest_page(void)
{
    static const short p[TREES] = { P_I_FIST, P_I_HEART, P_I_SACK };
    char s[120];
    head("Quests of today");
    for (int i = 0; i < QUESTS; i++) {
        int have, goal, done;
        quest_text(i, s, sizeof s, &have, &goal, &done);
        if (i == 3) head("Quest of this week");
        fact(s, done ? "done" : "%d of %d   <color=" GOLD ">+%s</color>", have, goal, num(quest_coins(i)));
        part(goal > 0 ? have / (float)goal : 0);
    }
    head("Skills");
    for (int t = 0; t < TREES; t++) {
        int n = skill(t);
        thing_n(skill_up, t, "%s", tree_names[t]); face(p[t]); part(n / (float)NODES); sub("%s", node_texts[t][n < NODES ? n : NODES - 1]);
        if (n < NODES) value("%d point%s", n + 1, n ? "s" : ""); else { state(S_MINE); value("all of it"); }
        tip("Step %d of %d. The next one: %s.\n\nYou have <color=" GOLD ">%d points</color> to spend: one for every 2 levels, and 25 for each prestige.", n, NODES, node_texts[t][n < NODES ? n : NODES - 1], skill_points() < 0 ? 0 : skill_points()); does(n < NODES ? "Press to learn it" : "You have all of it");
    }
    thing_to(skill_reset, "Take all skill points back"); face(P_I_AGAIN); again("Press again to take them back");
    head("Prestige");
    thing_to(prestige_up, "Start again at level 1"); face(P_I_STAR); tint_(PURPLE); value("%d of %d stars", prestige(), PRESTIGE_MOST);
    tip("From level %d on: your level starts at 1 again, and you get 10%% more coins and XP for ever, %s coins, 25 skill points and a star that others see. You keep everything else.", PRESTIGE_LEVEL, num(W_PRESTIGE));
    if (pr_level() >= PRESTIGE_LEVEL) again("Press again to go back to level 1"); else does("You need level %d", PRESTIGE_LEVEL);
    about(P_I_TASKS, "Quests and skills", "Quests give coins and XP. New ones come every day, and one every week.\n\nSkills help you in the dungeon. You have <color=" GOLD ">%d points</color> to spend.", skill_points() < 0 ? 0 : skill_points());
}

static void award_page(void)
{
    static const short p[10] = { P_I_BOSS, P_I_BUG, P_I_CROWN, P_I_AIM, P_I_SPARK, P_I_PLAY, P_I_RANK, P_I_BOOMERANG, P_I_SACK, P_I_CALENDAR };
    int group = -1;
    for (int i = 0; i < award_count; i++) {
        const Award *a = &awards[i];
        if (a->group != group) { tiles(1, 0); group = a->group; head("%s", groups[group]); tiles(2, 98); }
        int got = pr_award_got(a), v = pr_award_value(a), g = pr_award_goal(a);
        thing_to(0, "%s", a->name); face(p[group % 10]); sub("%s", a->how); last()->still = 1;
        if (got) { state(S_ON); value(" "); } else value("+%s", num(a->coins));
        if (!got && g > 1) part(v / (float)g);
        if (got) tip("%s.\n\n<color=" GREEN ">Done.</color> It gave you %s coins and as much XP.", a->how, num(a->coins)); else tip("%s.\n\nYou are at %s of %s. It gives %s coins and as much XP.", a->how, num(v < g ? v : g), num(g), num(a->coins));
    }
    tiles(1, 0);
    about(P_TROPHY, "Awards", "You have <color=" GOLD ">%d of %d</color>.\n\nThey give coins and XP, once, and some pets come only with them.", pr_awards_got(), award_count);
}
static void stat_page(void)
{
    static const struct { const char *name, *key; } s[] = {
        { "Titans killed", "kills" }, { "Normal titans", "normals" }, { "Abnormals", "abnormals" }, { "Crawlers", "crawlers" }, { "Bosses", "bosses" }, { "Solo kills", "solo" }, { "Multiplayer kills", "online" }, { "Best force", "best_force" },
        { "Most kills in one life", "best_life" }, { "Best combo", "best_combo" }, { "Most kills in 2 minutes", "best_rush" }, { "Most kills in one day", "best_day" }, { "Challenges done", "challenges" }, { "Coins earned", "earned" }, { "Coins spent", "spent" } };
    for (unsigned i = 0; i < sizeof s / sizeof *s; i++) fact(s[i].name, "%s", num(pr_get(s[i].key)));
    about(P_CHEST, "Where coins come from", "Coins and XP come together, the same number of both.\n\n"
        "- Titan %d, crawler %d, abnormal %d\n- Hard cut %d more, and 1 more for each kill in a row, up to %d\n- Boss %s to %s, twice that on hard\n"
        "- Game %d a minute, %d if you win\n- Dungeon %d to %d a room\n- Waves %d to %d\n- Challenge 250 to 650\n- Quest %d, of the week %s\n- Award 100 to 20,000\n- New level: ten times its number",
        W_TITAN, W_CRAWLER, W_ABNORMAL, W_HARD, W_ROW, num(W_GAMEBOSS), num(W_BIGBOSS), W_MINUTE, W_MINUTE * 2, worth_room(1), worth_room(30), worth_wave(1), worth_wave(20), W_QUEST, num(W_WEEKLY));
}

static int gift_pick, gift_size;
static const int gift_sizes[4] = { 100, 500, 1000, 5000 };
static int friends(int *out) { int n = 0; for (int i = 0; i < people_n; i++) if (!people[i].mine) out[n++] = people[i].actor; return n; }
static void gift_next(void) { gift_pick++; }
static void gift_more(void) { gift_size = (gift_size + 1) % 4; }
static void gift_give(void) { int who[24], n = friends(who); if (!n) note("Nobody is here"); else gift(who[gift_pick % n], gift_sizes[gift_size]); }
static void gift_page(void)
{
    int who[24], n = friends(who);
    head("Give coins");
    tiles(2, 74);
    thing_to(gift_next, "To"); face(P_I_ME); value("%s", n ? person_name(who[gift_pick % n]) : "nobody is here"); does("Press for the next player");
    thing_to(gift_more, "How much"); face(P_COIN); value("%s", num(gift_sizes[gift_size])); does("Press for more");
    tiles(1, 0);
    thing_to(gift_give, "Give them"); face(P_I_GIFT); loud(); if (n) again("Press again to give them");
    about(P_I_GIFT, "Give coins", "To someone in your server who has DoggoLeveling too.");
}

// ---- Settings ----

static void messages_switch(void) { pr_set_messages(!pr_messages()); }
static void fight_switch(void) { if (!fair_ready()) note("Not possible: %s", fair_why()); else pr_set_fight(!pr_fight_wanted()); }
static void quality_next(void) { quality_set((quality() + 1) % QUALITIES); }
static void sharp_switch(void) { pr_put("set_sharpmenu", pr_get("set_sharpmenu") == 1 ? 0 : 1); quality_sharp(pr_get("set_sharpmenu") == 1); }
static void tips_switch(void) { pr_put("set_tips", pr_get("set_tips") != 1); }
static void drift_switch(void) { pr_put("set_drift", !drift()); }
static void hud_switch(void) { pr_put("off_hud", !pr_get("off_hud")); }
static void next_dye(void) { pr_put("set_dye", (pr_get("set_dye") + 1) % board_dyes(0)); }
static void next_shine(void) { pr_put("set_shine", (pr_get("set_shine") + 1) % board_dyes(1)); }
static void settings(void)
{
    head("This menu");
    thing_to(next_dye, "Colour"); face(P_I_PALETTE); value("%s", board_dye_name(0, pr_get("set_dye"))); tip("The colour of the board."); does("Press for the next choice");
    thing_to(next_shine, "Colour of what shines"); face(P_I_PALETTE); value("%s", board_dye_name(1, pr_get("set_shine"))); tip("The signs, the prices and the frame."); does("Press for the next choice");
    thing_to(hud_switch, "Score in games"); face(P_I_TASKS); turned(!pr_get("off_hud")); tip("In a game you see its name, the time that is left, the score and who is it before you.\n\nThe count down and who won always show.");
    thing_to(drift_switch, "Stick drift"); face(P_I_HAND); turned(drift()); tip("On: the joysticks do nothing in this menu. Point and pull the trigger. Hold it on an arrow of the bar to scroll, and Y goes to the next page.\n\nOff: the joysticks move, turn pages and scroll.");
    head("While you play");
    thing_to(damage_next, "Size of the damage numbers"); face(P_I_SIZES); value("%d%%", damage_size()); tip("The number you see when you hit something, from very small to very big."); does("Press for the next choice");
    thing_to(tips_switch, "Tips while you play"); face(P_I_BOOK); turned(pr_get("set_tips") == 1); tip("Cards in front of you that say what to do: in a boss fight, with the flares and with the weapons.\n\nOff: they are only on the pages of the tutorial.");
    thing_to(messages_switch, "Levels, awards and results"); face(P_I_BELL); turned(pr_messages()); tip("A new level, an award, a boss that is beaten, who won.");
    thing_to(fight_switch, "Use my fight perks"); face(P_I_FIST); turned(pr_fight_wanted());
    if (!fair_ready()) sub("Not possible: %s", fair_why()); else if (pr_fight_wanted() && mods_locked()) sub("On, but locked now");
    tip("Off: you play as if you had none, and your kills count for the world leaderboard too.");
    thing_to(quality_next, "Graphics"); face(P_I_SCREEN); value("%s", quality_names[quality()]); tip("%s", quality_texts[quality()]); does("Press for the next choice");
    thing_to(sharp_switch, "Sharper while the menu is open"); face(P_I_EYE); turned(pr_get("set_sharpmenu") == 1); tip("The picture in the headset has a quarter more dots while you read. The screen can go black for a moment each time the menu opens and closes, and the game can crash from it: leave it off if that happens.");
    head("Flares in your flare gun");
    if (!bosspak_in()) words("They call the bosses of Doggo Bosses, which is not here yet: until then they are not in your gun. You can get it in Settings, Updates.");
    static const char *const flares_[] = { "Brown flare", "Golden flare", "Blue flare", "Pink flare", "Orange flare" };
    tiles(2, 74);
    for (int i = 0; i < 5; i++) { thing_n(flare_flip, i, "%s", flares_[i]); face(P_I_FIRE); turned(flare_ticked(i)); tip("Calls the %s.\n\nOff: B leaves it out when you go through the colours of your flare gun.", flare_calls(i)); }
    tiles(1, 0);
    thing_to(flares_kill_flip, "Die from flares"); face(P_I_SKULL2); turned(flares_kill()); tip("Hit by a flare: you are dead. Your own flare counts too: when you shoot at yourself, when it comes off the ground or a wall beside you, when it falls on you, and when it burns on the ground beside you.\n\nOnly for you. If all of you switch it on, you can fight with flares.");
    head("The boomerang fires with");
    static const char *const what[] = { "Boomerang", "Hold" };
    static const short p[] = { P_I_BOOMERANG, P_I_FIST };
    tiles(2, 74);
    for (int i = 0; i < 2; i++) { thing_n(weapon_next, i, "%s", what[i]); face(p[i]); value("%s", weapon_button(i / 2, i % 2)); does("Press for the next button"); }
    tiles(1, 0);
    head("The mod");
    thing_n(to_page, UPDATES, "Updates and Doggo Maps"); face(P_I_GET); value("%s", update_asks() ? "<color=" GREEN ">something new</color>" : MOD_VERSION); does("Press to open the page");
    thing_to(update_switch, "Look for new versions by itself"); face(P_I_AGAIN); turned(update_on()); tip("It looks when you start the game and every quarter of an hour. Nothing is loaded before you say yes.");
    thing_to(pr_reset, "Reset everything"); face(P_I_TRASH); tint_(RED_); again("Press again to lose everything"); tip("Your level, coins, awards and everything you bought. It can't be undone.");
    about(P_I_SETTINGS, "Settings", "Leaderboard: %s\n\nYour save is in DCIM/AoQMods/DoggoLeveling. The PC mod uses the same.\n\n<color=#8C94A6>DoggoLeveling " MOD_VERSION ". Letters: Fira Sans and Grenze. Icons: Font Awesome.</color>", fair_ready() ? fair_status() : "your kills count");
}

static void flip_part(int i) { update_flip(i); }
static void get_it(void) { update_get(); if (!update_asks()) note("It is loaded in the background. You can go on playing"); }
static void show_news(void) { news_open(1); }
static void updates_page(void)
{
    static const char *const name[3] = { "DoggoLeveling", "Doggo Maps", "Doggo Bosses" };
    static const int pic[3] = { P_I_PAW, P_I_MAPS, P_I_BOSS };
    head("What you have");
    fact(name[0], "%s", update_status());
    if (update_percent(0) >= 0) part(update_percent(0) / 100.f);
    fact(name[1], "%s", update_maps_status());
    if (update_percent(1) >= 0) part(update_percent(1) / 100.f);
    fact(name[2], "%s", update_bosses_status());
    if (update_percent(2) >= 0) part(update_percent(2) / 100.f);
    if (update_asks()) {
        head("Something new is out");
        for (int i = 0; i < 3; i++) if (update_offered(i)) { thing_n(flip_part, i, "%s %s", name[i], update_new(i)); face(pic[i]); turned(update_ticked(i)); sub("%d MB", update_mb(i)); does("Press to take or leave it"); }
        thing_to(get_it, "Update now"); face(P_I_GET); loud(); does("Press to load what is on");
        thing_to(show_news, "What is new"); face(P_I_BOOK); does("Press to read it");
        thing_to(update_not_now, "Not now"); face(P_I_CLOSE);
    } else { thing_to(update_look, "Look for something new"); face(P_I_AGAIN); does("Press to look now"); }
    about(P_I_GET, "Updates", "The mod looks by itself, and a window opens when something new is out. It is loaded while you play, and you get it the next time you start the game.\n\nDoggo Maps are the better Titan Forest, Foxwood Camp, Utgard, Greywatch, the new and the old Shiganshina and Crystal Caverns. The rest of the mod works without them.\n\nDoggo Bosses are the bosses that come with a flare: the Beast, Attack, Jaw and Colossal Titans, Rod Reiss, Ymir and the Founding Titan. Without it their flares are not in your gun.");
}

// ---- Tutorial ----

static void tutorial_page(void)
{
    static const struct { int pic; const char *name, *text; } l[] = {
        { P_I_MENU, "The menu", "Hold X to open it, hold X again to shut it. Or press both sticks in.\n\nPoint with a hand and pull the trigger. The groups are on the left, their pages at the top. To scroll, hold the trigger on an arrow of the bar, or use the right stick.\n\n<b>Does a joystick drift?</b> Switch on Stick drift in the settings: then the joysticks do nothing in the menu.\n\nPress on a boss, and everything about it is on the right side." },
        { P_I_FIRE, "The flares", "Take your flare gun and press B: the colour changes. Then shoot.\n\n- <color=#C08A55>Brown</color>: the Beast Titan\n- <color=#FFC83C>Golden</color>: the Attack Titan\n- <color=#3C96FF>Blue</color>: the Jaw Titan\n- <color=#FF5CA8>Pink</color>: the Colossal Titan\n- <color=#FF6A10>Orange</color>: Rod Reiss, Ymir or Eren: the host chooses\n- Green: sends them away\n\nOnly the host's flare calls a boss. You can leave a colour out: press on the boss, on the page Bosses." },
        { P_I_ROCKET, "Thunder spears", "Buy them in the shop.\n\nThey hang at your hips, 3 on each side. Press the grip with a hand at them: that hand takes one, and it hangs under its handle. Your blades stay. Press the grip of that hand twice to fire. Pull that hand back and it explodes, also while it flies. For the next one, reach to your hip again. A refill station fills them with your gas and blades, and when you die you have all six again.\n\n<b>Take one:</b> they hang beside the boxes of your blades. A hand that has one hangs it back with the same press at a hip.\n\n<b>Fire:</b> press the grip of that hand twice, quickly. The spear flies to the reticle of that hand and sticks where it hits. At the end of its cord, 110 metres, it explodes by itself: the shop has longer cords.\n\n<b>Explode:</b> pull that hand back, also while it still flies.\n\n<b>Only near the nape it hurts a titan.</b> The crystal legs of the Attack Titan break with two spears." },
        { P_I_BOOMERANG, "The boomerang", "Buy it in the shop. The buttons for it are in the settings. It flies, cuts and comes back." },
        { P_I_RANK, "Levels and coins", "Every titan gives XP and coins, and so do bosses, games and challenges. Each new level gives coins too." },
        { P_I_FIST, "Perks", "You buy them in the shop with coins. While they are on, your kills count for your own total, but not for the world leaderboard. You can switch them off in the settings." },
        { P_I_PEOPLE, "Playing with others", "Boomerang, spears and perks work while everyone in the server has DoggoLeveling. Bosses, games and chat need the mod too." },
        { P_I_CLOCK, "The clock on your handle", "In a boss fight it shows the time that is left. If you die it costs time." } };
    thing_to(tips_switch, "Tips while you play"); face(P_I_BELL); turned(pr_get("set_tips") == 1); tip("On: cards in front of you say what to do in a fight, with the flares and with the weapons.\n\nOff: nothing pops up, and you read it here.");
    head("How it works");
    for (unsigned i = 0; i < sizeof l / sizeof *l; i++) { thing_to(0, "%s", l[i].name); last()->still = 1; face(l[i].pic); tip("%s", l[i].text); }
    about(P_I_BOOK, "Tutorial", "Point at something to read about it.");
}
#include "healths.inc"
static int how_health;
static void how_health_flip(void) { how_health = !how_health; }
static void boss_how_page(void)
{
    tiles(5, 226);
    for (int i = 0; i < BOSSES; i++) {
        int long_ = i >= B_EREN;                             // too much for one side
        thing_to(long_ ? how_health_flip : 0, "%s", boss_name(i)); last()->still = !long_; face(P_BOSS_FROST + i);
        if (!long_) { value(" "); tip("%s\n\n%s", health_of(i), boss_texts[i]); continue; }
        value(how_health ? "health" : "how to"); tip("%s", how_health ? health_of(i) : boss_texts[i]); does(how_health ? "Press for how to beat him" : "Press for the health of each stage");
    }
    about(P_I_BOSS, "Beat the bosses", "Point at a boss to read how to beat it.\n\nIf the time runs out you still get up to half of the reward, by how much health it lost.");
}
static void game_how_page(void)
{
    tiles(2, 74);
    for (int g = 0; g < GAMES; g++) { thing_to(0, "%s", game_names[g]); last()->still = 1; face(game_pics[g]); tint_(kind_tints[game_kinds[g]]); game_tip(g); }
    about(P_I_PLAY, "Play the games", "Point at a game to read how it goes.");
}

static void chat_page(void);
static void quick_page(void);
static void (*const pages[PAGES])(void) = { home_page, play_page, elo_page, join_page, game_set_page, dungeon_page, arena_page, race_page, boss_page, boss_more_page, times_page, trophy_page, looks_page, level_page, forest_page, training_page, utgard_page, town_page, cavern_page, shop, fight_page, reward_page,
    pet_page, blade_page, handle_page, grip_page, style_page, gun_page, gear_page, quest_page, award_page, stat_page, friends_page, add_page, clan_page, clans_page, gift_page, settings, updates_page, chat_page, quick_page, tutorial_page, boss_how_page, game_how_page };
