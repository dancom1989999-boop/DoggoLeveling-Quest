// Part of records.c: the best time anyone had for each boss. There is no server for this mod: every player keeps the whole list, and whenever two of them meet in a server they
// give each other what is better. So a record goes from player to player. A time has to be possible, and one that turns out to be false can be struck out with the list of
// versions on GitHub ("badtimes" in update.txt). The same as WorldTimes.cs of the PC version.
#define WORLD (BOSSES * 4)
#define WORLD_CHUNK 12
static int w_time[WORLD], w_bad[WORLD], w_ready, w_dirty;
static char w_name[WORLD][28];
static int w_at(int boss, int hard, int group) { return boss * 4 + (hard ? 2 : 0) + (group ? 1 : 0); }
static int w_possible(int k, int t) { return k >= 0 && k < WORLD && t >= 1000 && t <= limit_of(k / 4) * 100 && t >= w_bad[k]; }      // nobody does it in less than ten seconds
static void w_tidy(char *to, const char *s)
{
    int n = 0;
    for (; *s && n < 24; s++) if ((unsigned char)*s >= ' ' && !strchr(",;<>", *s)) to[n++] = *s;
    while (n && ((unsigned char)to[n - 1] & 0xC0) == 0x80 && !*s) break;
    to[n] = 0;
    if (!n) strcpy(to, "somebody");
}
/// Takes over what is better: "k,time,name;". better: which ones. Says how many.
static int w_read(char *text, unsigned char *better)
{
    int n = 0;
    for (char *one = text; one && *one;) {
        char *end = strpbrk(one, ";\n"), *a = strchr(one, ','), *b = a ? strchr(a + 1, ',') : 0;
        if (end) *end = 0;
        if (a && b && (!end || b < end)) {
            int k = atoi(one), t = atoi(a + 1);
            if (w_possible(k, t) && (!w_time[k] || t <= w_time[k] - 10)) { w_time[k] = t; w_tidy(w_name[k], b + 1); w_dirty = 1; n++; if (better) better[k] = 1; }      // less than a tenth of a second: the same fight, seen by two
        }
        one = end ? end + 1 : 0;
    }
    return n;
}
static void w_file(char *s, int size) { snprintf(s, size, "%s/worldtimes2.txt", pr_folder()); }
/// Version 2.2.1: everybody starts again. All boss times go, once: mine here, and the world's because the list has a new file and a new word between players ("wrec2").
static void w_wipe(void)
{
    static const char *const what[] = { "bt", "bn", "bl" };
    if (pr_get("times_wiped") == 1) return;
    for (int b = 0; b < BOSSES; b++) for (int k = 0; k < 4; k++) for (int i = 0; i < 3; i++) if (pr_get(key(what[i], b, k >> 1, k & 1))) pr_put(key(what[i], b, k >> 1, k & 1), 0);
    pr_put("times_wiped", 1);
    char p[300];
    snprintf(p, sizeof p, "%s/worldtimes.txt", pr_folder());
    remove(p);
}
static void w_load(void)
{
    if (w_ready) return;
    w_ready = 1;
    w_wipe();
    char p[300];
    w_file(p, sizeof p);
    FILE *f = fopen(p, "r");
    static char all[WORLD * 48];
    size_t n = f ? fread(all, 1, sizeof all - 1, f) : 0;
    if (f) fclose(f);
    all[n] = 0;
    w_read(all, 0);
    w_dirty = 0;
}
static void w_save(void)
{
    static double next;
    if (!w_dirty || now_s() < next) return;
    next = now_s() + 10; w_dirty = 0;
    char p[300], q[310];
    w_file(p, sizeof p); snprintf(q, sizeof q, "%s.tmp", p);
    FILE *f = fopen(q, "w");
    if (!f) return;
    for (int i = 0; i < WORLD; i++) if (w_time[i]) fprintf(f, "%d,%d,%s\n", i, w_time[i], w_name[i]);
    if (!fclose(f)) rename(q, p);
}
/// From the list on GitHub: "k:time k:time". Everything for this one that is faster is false.
void records_strike(const char *s)
{
    w_load();
    for (; *s && *s != '\n'; ) {
        int k, t, n = 0;
        if (sscanf(s, " %d:%d%n", &k, &t, &n) != 2 || !n) return;
        if (k >= 0 && k < WORLD) { w_bad[k] = t; if (w_time[k] && w_time[k] < t) { w_time[k] = 0; w_dirty = 1; } }
        s += n;
    }
}
static void w_send(int to, const unsigned char *which)
{
    char s[WORLD_CHUNK * 44];
    int n = 0, many = 0;
    for (int i = 0; i < WORLD; i++) {
        if (w_time[i] && (!which || which[i])) { n += snprintf(s + n, sizeof s - n, "%d,%d,%s;", i, w_time[i], w_name[i]); many++; }
        if (many == WORLD_CHUNK || (i == WORLD - 1 && many)) { net_msg(1, to, "wrec2", "s", s); n = many = 0; }
    }
}
static void w_me(char *to, int group_, int people_) { char s[40]; w_tidy(s, person_name(my_actor)); if (group_ && people_ > 1) snprintf(to, 28, "%.20s +%d", s, people_ - 1); else snprintf(to, 28, "%s", s); }
/// I beat a boss and the time counts. 1: nobody was faster, as far as anyone here has heard.
static int w_mine(int k, int t, int group_, int people_)
{
    w_load();
    if (!w_possible(k, t) || (w_time[k] && t > w_time[k] - 10)) return 0;
    unsigned char only[WORLD] = { 0 };
    w_time[k] = t; w_me(w_name[k], group_, people_); w_dirty = only[k] = 1;
    if (in_room) w_send(0, only);
    return 1;
}
void records_world_heard(int from, void *text)
{
    static char s[1300];
    unsigned char better[WORLD] = { 0 };
    if (!net_few(from, NET_RECORD, 12, 1)) return;
    w_load();
    text_plain(text, s, sizeof s);
    int n = w_read(s, better);
    if (n && n <= WORLD_CHUNK && am_host) w_send(0, better);      // for the others here
}
static void w_tick(void)
{
    static double next, since;
    static char was[64];
    static int told[24], told_n, seeded;
    if (now_s() < next) return;
    next = now_s() + 1;
    w_load(); w_save();
    if (strcmp(was, in_room ? room : "")) { snprintf(was, sizeof was, "%s", in_room ? room : ""); since = now_s(); told_n = 0; }
    if (!in_room || now_s() - since < 5) return;
    if (!seeded) {                                           // what I had before there was this list
        seeded = 1;
        for (int k = 0; k < WORLD; k++) { int t = pr_get(key("bt", k / 4, k >> 1 & 1, k & 1)); if (t && w_possible(k, t) && (!w_time[k] || t < w_time[k] - 10)) { w_time[k] = t; w_me(w_name[k], 0, 1); w_dirty = 1; } }
    }
    for (int i = 0; i < people_n; i++) {                     // the host tells everyone who comes, and everyone who comes tells the host
        if (people[i].mine || !people[i].has_mod || (!am_host && !people[i].master)) continue;
        int old = 0;
        for (int j = 0; j < told_n; j++) old |= told[j] == people[i].actor;
        if (old) continue;
        if (told_n == 24) told_n = 0;
        told[told_n++] = people[i].actor;
        w_send(people[i].actor, 0);
        return;
    }
}
const char *records_as_time(int t) { return as_time(t); }
/// One of the four ways to beat him: alone, together, and both on hard. The time of the world, and mine, if I did it without dying, whose the world's is, and if that is me.
int records_way(int boss, int k, int *b, int *star, const char **who, int *mine)
{
    w_load();
    int w = w_time[boss * 4 + k];
    *b = pr_get(key("bt", boss, k > 1, k & 1)); *star = pr_get(key("bn", boss, k > 1, k & 1)) == 1; *who = w_name[boss * 4 + k]; *mine = *b && *b <= w + 10;
    return w;
}
/// The best of the four ways, as text, or "". worlds: for how many of them the world record is mine.
const char *records_best(int boss, int *worlds)
{
    int m = 0;
    w_load();
    *worlds = 0;
    for (int k = 0; k < 4; k++) { int b = pr_get(key("bt", boss, k > 1, k & 1)), w = w_time[boss * 4 + k]; if (b && (!m || b < m)) m = b; *worlds += b && w && b <= w + 10; }
    return m ? as_time(m) : "";
}
