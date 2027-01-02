// Part of extra.c: the way to the servers of your friends and your clan. Who your friends are, and in which server they play, comes from online.c. Which clans are in a server
// writes its host's game into the list of servers: only the letters, and only of players who let themselves be found. When the multiplayer page is open and one of them plays in
// a server that is listed and has room, you go there by itself after five seconds. The same as Pals.cs of the PC version.
#define ROOMS_KEPT 160
#define PAL_WAIT 5
static struct { char name[64], who[1200]; int players, max, open; uint32_t h; } *rooms_;      // h: its name as the game has it.  the servers of the list
static int rooms_n;
static void rooms_drop(int i) { il2_drop(rooms_[i].h); rooms_[i] = rooms_[--rooms_n]; }
static void rooms_clear(void) { while (rooms_n) rooms_drop(rooms_n - 1); }
PalPlace pal_places[PAL_PLACES];
int pal_places_n;
static char went[64], left_[64], going[64];
static double go_at;
static void *pn, *m_lobby, *m_isconn, *m_offmode, *m_joinroom, *m_rname, *m_rcount, *m_rmax, *m_ropen, *f_removed, *m_rprops, *m_cur, *m_listed, *m_getlisted, *k_string;

int  pal_auto(void) { return pr_get("off_paljoin") != 1; }
void pal_auto_flip(void) { pr_put("off_paljoin", pal_auto()); }

// ---- the game's list of servers ----

/// I look at the list of servers and want to know where my friends are.
static int looking_;
int  pal_looking(void) { return looking_ && pal_auto(); }
static int pal_bool(void *m, void *o) { void *r = m ? il2_call(m, o, 0) : 0; return r && UNBOX(r, unsigned char); }
static int pal_setup(void)
{
    static int looked;
    if (looked) return pn != 0;
    looked = 1;
    void *info = il2_class("Photon.Realtime", "RoomInfo"), *room = il2_class("Photon.Realtime", "Room");
    pn = il2_class("Photon.Pun", "PhotonNetwork"); k_string = il2_class("System", "String");
    m_lobby = il2_method(pn, "get_InLobby", 0, 0); m_isconn = il2_method(pn, "get_IsConnected", 0, 0); m_offmode = il2_method(pn, "get_OfflineMode", 0, 0); m_joinroom = il2_method(pn, "JoinRoom", 2, 0); m_cur = il2_method(pn, "get_CurrentRoom", 0, 0);
    m_rname = il2_method(info, "get_Name", 0, 0); m_rcount = il2_method(info, "get_PlayerCount", 0, 0); m_rmax = il2_method(info, "get_MaxPlayers", 0, 0); m_ropen = il2_method(info, "get_IsOpen", 0, 0); m_rprops = il2_method(info, "get_CustomProperties", 0, 0);
    f_removed = il2_field(info, "RemovedFromList"); m_listed = il2_method(room, "SetPropertiesListedInLobby", 1, 0); m_getlisted = il2_method(room, "get_PropertiesListedInLobby", 0, 0);
    if (!m_lobby || !m_joinroom || !m_rname || !m_rcount || !m_rmax || !m_ropen || !m_rprops || !f_removed) { pn = 0; say("friends: this version of the game has no list of servers that the mod can read"); }
    return pn != 0;
}
static void (*old_rooms)(void *, void *, void *);
static void on_rooms(void *self, void *list, void *m)
{
    old_rooms(self, list, m);
    if (!list || !pal_setup()) return;
    if (!rooms_ && !(rooms_ = calloc(ROOMS_KEPT, sizeof *rooms_))) return;
    void *k = il2_class_of(list), *arr = il2_ref(list, il2_field(k, "_items"));
    int n = il2_int(list, il2_field(k, "_size"));
    for (int i = 0; i < n && arr && i < il2_count(arr); i++) {
        void *r = il2_items(arr)[i], *name = r ? il2_call(m_rname, r, 0) : 0;
        char s[64];
        if (!name) continue;
        text_plain(name, s, sizeof s);
        int at = 0;
        while (at < rooms_n && strcmp(rooms_[at].name, s)) at++;
        void *props = il2_call(m_rprops, r, 0), *who = props_get(props, "dgWho");
        if (il2_bool(r, f_removed) || il2_text_is(props_get(props, "m"), "d")) { if (at < rooms_n) rooms_drop(at); continue; }      // the game does not show those with a "d"
        if (at == rooms_n) { if (rooms_n == ROOMS_KEPT) continue; rooms_n++; rooms_[at].h = il2_hold(name); }
        void *c = il2_call(m_rcount, r, 0), *x = il2_call(m_rmax, r, 0), *o = il2_call(m_ropen, r, 0);
        snprintf(rooms_[at].name, sizeof rooms_[at].name, "%s", s);
        *rooms_[at].who = 0;
        if (who) text_plain(who, rooms_[at].who, sizeof rooms_[at].who);
        rooms_[at].players = c ? UNBOX(c, int32_t) : 0; rooms_[at].max = x ? UNBOX(x, unsigned char) : 0; rooms_[at].open = o && UNBOX(o, unsigned char);
    }
}
int pals_start(void) { return hook(il2_class("Photon.Realtime", "LobbyCallbacksContainer"), "OnRoomListUpdate", 1, on_rooms, &old_rooms); }

// ---- in a server ----

static int word_order(const void *a, const void *b) { return strcmp(a, b); }
static void pal_in_room(void)
{
    static double next;
    static char listed[64];
    char now_room[64];
    rooms_clear(); pal_places_n = 0; *going = 0;
    text_plain(room_name(), now_room, sizeof now_room);
    snprintf(left_, sizeof left_, "%s", now_room);
    if (now_s() < next) return;
    next = now_s() + 3;
    char mine[6] = "";
    int n;
    if (online_on() && online_place()) { online_lock(); snprintf(mine, sizeof mine, "%s", online.clan); online_free(); }
    publish_text("dgFind", mine);                            // only who has switched friends and clans on, and lets himself be found
    if (!am_host) return;
    static char words_[24][6];
    int w = 0;
    for (int i = 0; i < people_n; i++) {
        const char *c = people[i].mine ? mine : people[i].find;
        int old = 0;
        if (!online_fits(c)) continue;
        for (int q = 0; q < w; q++) old |= !strcmp(words_[q], c);
        if (!old && w < 24) strcpy(words_[w++], c);
    }
    qsort(words_, w, sizeof *words_, word_order);
    static char all[1200], was[1200];
    n = 0; *all = 0;
    for (int i = 0; i < w; i++) n += snprintf(all + n, sizeof all - n, "%s%s|", i ? "" : "|", words_[i]);
    void *r = il2_call(m_cur, 0, 0);
    if (!r) return;
    if (strcmp(listed, now_room) && *all && m_listed && k_string) {
        void *old = m_getlisted ? il2_call(m_getlisted, r, 0) : 0;
        int k = old ? il2_count(old) : 0, has = 0, m = 0;
        for (int i = 0; i < k; i++) { has |= il2_text_is(il2_items(old)[i], "dgWho"); m |= il2_text_is(il2_items(old)[i], "m"); }      // what the game itself shows there stays
        if (!has) {
            void *l = il2_array(k_string, k + 1 + !m), *a[] = { l };
            if (!l) return;
            for (int i = 0; i < k; i++) il2_items(l)[i] = il2_items(old)[i];
            if (!m) il2_items(l)[k++] = il2_str("m");
            il2_items(l)[k] = il2_str("dgWho");
            il2_call(m_listed, r, a);
        }
        snprintf(listed, sizeof listed, "%s", now_room);
    }
    room_text("dgWho", was, sizeof was);
    if (strcmp(was, all)) room_put("dgWho", il2_str(all), 0, 0);
}

// ---- on the page with the servers ----

static void pal_look(void)
{
    static struct { char name[100], room[100]; } f[MOST_FRIENDS];
    static char nice[ROOMS_KEPT][100];
    char clan[6];
    int fn = 0;
    pal_places_n = 0;
    if (!online_on()) return;
    online_lock();
    snprintf(clan, sizeof clan, "%s", online.clan);
    for (int i = 0; i < online.friend_n; i++) { const Mate *m = &online.friends[i]; if (!online_is_on(m) || !*m->room || !strcmp(m->room, "private")) continue; snprintf(f[fn].name, sizeof f->name, "%s", m->name); snprintf(f[fn++].room, sizeof f->room, "%s", m->room); }
    online_free();
    for (int i = 0; i < rooms_n; i++) online_nice(rooms_[i].name, nice[i], sizeof nice[i]);
    for (int k = 0; k < fn; k++) { int same = 0; for (int i = 0; i < rooms_n; i++) same += !strcmp(nice[i], f[k].room); if (same != 1) *f[k].room = 0; }      // friends tell the first 24 letters. Two servers that begin the same: nobody knows which one it is
    for (int pass = 0; pass < 2; pass++)                     // friends first, then the clan
        for (int i = 0; i < rooms_n && pal_places_n < PAL_PLACES; i++) {
            char who[90] = "", t[24];
            int n = 0;
            for (int k = 0; k < fn; k++) if (*f[k].room && !strcmp(nice[i], f[k].room) && n < 60) n += snprintf(who + n, sizeof who - n, "%s%.26s", n ? ", " : "", f[k].name);
            int friend_ = n > 0, mates;
            snprintf(t, sizeof t, "|%s|", clan);
            mates = *clan && strstr(rooms_[i].who, t);
            if (friend_ == pass || (!friend_ && !mates)) continue;
            if (mates) snprintf(who + n, sizeof who - n, "%syour clan %s", n ? ", " : "", clan);
            PalPlace *p = &pal_places[pal_places_n++];
            snprintf(p->room, sizeof p->room, "%s", rooms_[i].name); snprintf(p->who, sizeof p->who, "%s", who);
            p->players = rooms_[i].players; p->max = rooms_[i].max; p->full = !rooms_[i].open || (p->max > 0 && p->players >= p->max);
        }
}
static void pal_join(PalPlace *p)
{
    if (!pn || !pal_bool(m_lobby, 0) || p->full) { note("That server is full"); return; }
    *going = 0;
    snprintf(went, sizeof went, "%s", p->room);
    int at = 0;
    while (at < rooms_n && strcmp(rooms_[at].name, p->room)) at++;
    void *a[] = { at < rooms_n ? il2_held(rooms_[at].h) : 0, 0 }, *ok_ = a[0] ? il2_call(m_joinroom, 0, a) : 0;
    if (!ok_ || !UNBOX(ok_, unsigned char)) { note("That did not work"); return; }
    static void *f_net, *m_joined;
    if (!f_net) { f_net = il2_field(il2_class("", "PlayerManager"), "networkMenu"); m_joined = il2_method(il2_class("PhotonNetworkingAoQ", "NetworkMenu"), "JoinedGame", 0, 0); }
    void *menu = f_net ? il2_ref(game_player(), f_net) : 0;
    if (il2_alive(menu) && m_joined) il2_call(m_joined, menu, 0);
}
void pal_go(int i) { if (i >= 0 && i < pal_places_n) { PalPlace p = pal_places[i]; pal_join(&p); } }
void pal_stay(void) { if (!*going) return; strcpy(went, going); *going = 0; note("You stay here"); }
int  pal_seconds(void) { return *going ? imax(0, (int)ceil(go_at - now_s())) : -1; }
static void pals_tick(void)
{
    static double next;
    static int was_in;
    if (!pal_setup()) return;
    if (in_room && !pal_bool(m_offmode, 0)) { pal_in_room(); was_in = looking_ = 0; return; }
    if (now_s() < next) return;
    next = now_s() + .5;
    int lobby = looking_ = pal_bool(m_lobby, 0);
    if (!lobby) { if (!pal_bool(m_isconn, 0)) rooms_clear(); pal_places_n = 0; *going = 0; was_in = 0; return; }
    if (!was_in) { was_in = 1; *went = 0; }
    pal_look();
    PalPlace *to = 0;
    if (*going) {
        for (int i = 0; i < pal_places_n; i++) if (!strcmp(pal_places[i].room, going)) to = &pal_places[i];
        if (!to || to->full || !pal_auto()) { *going = 0; return; }
        if (menu_open()) { pal_stay(); return; }
        if (now_s() > go_at) { PalPlace p = *to; pal_join(&p); }
        return;
    }
    if (!pal_auto()) return;
    for (int i = 0; i < pal_places_n && !to; i++) if (!pal_places[i].full && strcmp(pal_places[i].room, went) && strcmp(pal_places[i].room, left_)) to = &pal_places[i];      // not back into the one I have just left
    if (!to) return;
    strcpy(going, to->room); go_at = now_s() + PAL_WAIT;
    char s[200];
    snprintf(s, sizeof s, "%s: %d of %d are playing. You join them in %d seconds. Open the menu to stay here", to->who, to->players, to->max, PAL_WAIT);
    tell_sure(s);
}
