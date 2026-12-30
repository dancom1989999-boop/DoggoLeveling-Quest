#include "races.h"
#include "game.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

#define MOST 30
#define WIDE 6.f
#define FOLDER "/sdcard/DCIM/AoQMods/DoggoLeveling/"
typedef struct { V3 p[MOST]; int n; } Course;
static Course mine, track, theirs[24];
static int theirs_of[24], shown, redraw, racing, alone, my_course, id, starter, at, count_, made, reached[24], reached_of[24], results_n, players_;
static float best, radius;
static double go_, next, resend;
static int again;
static char results[160], map[60];
static uint32_t drawn[110];
static int drawn_n;

int race_on(void) { return racing; }
int race_shown(void) { return shown; }
int race_can_end(void) { return racing && !alone && (starter == (in_room ? my_actor : 0) || am_host); }
static const char *course_file(void) { static char s[160]; snprintf(s, sizeof s, FOLDER "race_%s.txt", map); return s; }

static void save(void)
{
    FILE *f = *map ? fopen(course_file(), "w") : 0;
    if (!f) return;
    fprintf(f, "best %.2f\n", best);
    for (int i = 0; i < mine.n; i++) fprintf(f, "%.2f %.2f %.2f\n", mine.p[i].x, mine.p[i].y, mine.p[i].z);
    fclose(f);
}

void races_scene(void)
{
    racing = shown = redraw = drawn_n = results_n = 0;       // what was drawn went with the level
    memset(drawn, 0, sizeof drawn);
    memset(theirs_of, 0, sizeof theirs_of);
    memset(reached_of, 0, sizeof reached_of);
    results[0] = 0;
    mine.n = 0;
    best = 0;
    snprintf(map, sizeof map, "%s", map_name());
    FILE *f = *map ? fopen(course_file(), "r") : 0;
    if (!f) return;
    char l[120];
    while (fgets(l, sizeof l, f)) {
        V3 v;
        if (!strncmp(l, "best ", 5)) best = strtof(l + 5, 0);
        else if (mine.n < MOST && sscanf(l, "%f %f %f", &v.x, &v.y, &v.z) == 3 && vfine(v)) mine.p[mine.n++] = v;
    }
    fclose(f);
}

static void share(int to) { net_msg(1, to, "course", "F", (const float *)mine.p, shown ? mine.n * 3 : 0); }
static void changed(void) { best = 0; save(); shown = redraw = 1; share(0); }

void race_add(void)
{
    V3 p;
    if (!my_place(&p)) { note("Go into a level first"); return; }
    if (mine.n >= MOST) { note("%d checkpoints is the most", MOST); return; }
    mine.p[mine.n++] = p;
    changed();
    note("Checkpoint %d added", mine.n);
}
/// A course of rings in the air around me, to fly through with the hooks: over the houses and between the trees.
void race_rings(void)
{
    V3 p, at_;
    if (!my_place(&p) || inside()) { note("Go to the normal map first"); return; }
    mine.n = 0;
    float way = rnd(0, 360), near_ = p.y;
    at_ = p;
    for (int tries = 0; tries < 120 && mine.n < 14; tries++) {
        float turn = way + rnd(-55, 55), far_ = rnd(28, 48), y;
        V3 q = vadd(at_, vmul(qrot(qturn(0, turn, 0), (V3){ 0, 0, 1 }), far_));
        if (hypotf(q.x - p.x, q.z - p.z) > 170) { way = yaw_of(vsub(p, at_)); continue; }          // back towards the middle
        if (!ground((V3){ q.x, near_ + 120, q.z }, 300, near_ + 120, &y) || fabsf(y - near_) > 45) { way += 40; continue; }        // the highest thing there: a roof, a tree or the ground
        q.y = y + rnd(7, 15);
        mine.p[mine.n++] = q;
        way = turn;
        at_ = q;
    }
    if (mine.n < 4) { mine.n = 0; note("There is no room for a course here"); }
    changed();
    if (mine.n) note("%d rings are up. Start the race, alone or with everyone", mine.n);
}
void race_remove(void) { if (mine.n) { mine.n--; changed(); } }
void race_delete(void) { mine.n = 0; changed(); }
void race_show(void) { shown = !shown; redraw = 1; share(0); }

// ---- what you see ----

static void clear(void) { for (int i = 0; i < drawn_n; i++) { void *g = il2_held(drawn[i]); if (il2_alive(g)) game_destroy(g); il2_drop(drawn[i]); } drawn_n = 0; }
static void ring(V3 p, float r, int model)
{
    if (drawn_n == 110) return;
    void *go = simple_thing(model);
    if (!go) return;
    V3 me;
    float yaw = my_place(&me) ? yaw_of(vsub(p, me)) : 0;
    game_place(go_transform(go), p, qturn(0, yaw, 0));
    game_scale(go_transform(go), (V3){ r, r, r });
    drawn[drawn_n++] = il2_hold(go);
}
static void draw(void)
{
    redraw = 0;
    clear();
    if (racing) {                                            // in a race only its own checkpoints
        for (int i = at; i < track.n; i++) ring(track.p[i], radius, i == at ? M_HOOPGREEN : M_HOOPBLUE);
        void *go = at < track.n && drawn_n < 110 ? simple_thing(M_COLUMN) : 0;       // so you can find the next one
        if (go) { game_place(go_transform(go), vup(track.p[at], 40), qturn(0, 0, 0)); drawn[drawn_n++] = il2_hold(go); }
        return;
    }
    if (shown) for (int i = 0; i < mine.n; i++) ring(mine.p[i], WIDE, M_HOOPBLUE);
    for (int k = 0; k < 24; k++) if (theirs_of[k]) for (int i = 0; i < theirs[k].n; i++) ring(theirs[k].p[i], WIDE, M_HOOPORANGE);
}

// ---- racing ----

static void begin(const Course *c, float size, int number, int by, float wait)
{
    track = *c;
    radius = size;
    id = number;
    starter = by;
    at = 0;
    count_ = 4;
    go_ = now_s() + wait;
    racing = 1;
    my_course = alone = 0;
    memset(reached_of, 0, sizeof reached_of);
    results[0] = 0;
    results_n = 0;
    draw();
}

void race_start(int everyone)
{
    V3 p;
    if (!my_place(&p)) { note("Go into a level first"); return; }
    if (mine.n < 2) { note("Add at least 2 checkpoints first"); return; }
    if (everyone && !in_room) { note("You are not in a server"); return; }
    if (racing) { note("Leave the race you are in first"); return; }
    int number = (in_room ? my_actor : 0) * 1000 + ++made % 1000;
    if (everyone) net_msg(1, 0, "race", "iFf", number, (const float *)mine.p, mine.n * 3, WIDE);
    begin(&mine, WIDE, number, in_room ? my_actor : 0, everyone ? 10 : 3);
    my_course = 1;
    alone = !everyone;
    tell(everyone ? "Race in 10 seconds! Go near the green checkpoint" : "Go near the green checkpoint");
}
void race_leave(void) { if (racing) { racing = 0; draw(); } }
/// The host of the server has left: a race for everyone is over too.
void race_host_left(void) { if (racing && !alone) { race_leave(); tell("The host has left. The race is over"); } }
void race_end_all(void) { if (!race_can_end()) return; net_msg(1, 0, "racestop", "i", id); race_leave(); note("Race ended for everyone"); }

static const char *place(int n)
{
    static char s[12];
    snprintf(s, sizeof s, "%d%s", n, n % 100 >= 11 && n % 100 <= 13 ? "th" : n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th");
    return s;
}
static void result(const char *who, float t) { int n = (int)strlen(results); snprintf(results + n, sizeof results - n, "%s%s %.2f s", n ? ", " : "", who, t); results_n++; }

const char *race_status(void)
{
    static char s[200];
    if (!racing) { if (!*results) return "No race running"; snprintf(s, sizeof s, "Last race: %s", results); }
    else if (now_s() < go_) snprintf(s, sizeof s, "Starts in %.0f", ceil(go_ - now_s()));
    else snprintf(s, sizeof s, "Checkpoint %d of %d, %.0f s", at, track.n, now_s() - go_);
    return s;
}
const char *race_course(void)
{
    static char s[80];
    int n = snprintf(s, sizeof s, "%d checkpoint%s", mine.n, mine.n == 1 ? "" : "s");
    if (best > 0) snprintf(s + n, sizeof s - n, ", best %.2f s", best);
    return s;
}

static void run(void)
{
    V3 p;
    double t = now_s() - go_;
    if (t < 0) { int n = (int)ceil(-t); if (n < count_) { count_ = n; sfx_me("beep", .5f); tell("%d", n); } return; }
    if (count_ > 0) { count_ = 0; sfx_me("go", .5f); tell("Go!"); }
    if (t > 600) { race_leave(); tell("The race took too long"); return; }
    if (!my_place(&p) || vdist(p, track.p[at]) > radius) return;
    at++;
    int before = 0;
    for (int i = 0; i < 24; i++) before += reached_of[i] && reached[i] >= at;
    if (at < track.n) {
        if (!alone) net_msg(1, 0, "racecp", "ii", id, at);
        sfx_me("beep", .5f);
        if (alone) tell("%d/%d  %.2f s", at, track.n, t); else tell("%d/%d  %.2f s  %s", at, track.n, t, place(before + 1));
        draw();
        return;
    }
    if (!alone) { net_msg(1, 0, "racedone", "if", id, t); result("You", (float)t); }
    int record = my_course && (best <= 0 || t < best);
    if (record) { best = (float)t; save(); }
    sfx_me("flagwin", .5f);
    tell("Finished%s%s: %.2f s%s", alone ? "" : " ", alone ? "" : place(results_n), t, record ? ". New best!" : "");
    int others = results_n > 1;
    for (int i = 0; i < 24; i++) others |= reached_of[i] != 0;
    if (!alone && others) pr_raced(t, results_n == 1);
    race_leave();
}

void races_tick(void)
{
    if (racing) run();
    if (now_s() < next) return;
    next = now_s() + .5;
    if (strcmp(map, map_name())) races_scene();
    int now = in_room ? people_n : 0;
    if (now != players_) {
        if (now > players_ && shown) { resend = now_s() + 4; again = 1; }      // someone new hasn't seen my checkpoints. Twice, as they may still be loading the level
        players_ = now;
        for (int i = 0; i < 24; i++) if (theirs_of[i] && person_of(theirs_of[i]) < 0) { theirs_of[i] = 0; redraw = 1; }
    }
    if (resend > 0 && now_s() > resend) { resend = again ? now_s() + 11 : 0; again = 0; if (shown) share(0); }
    if (redraw && !racing) draw();
}

// ---- from other players ----

static int unpack(void *arr, Course *c)
{
    if (!il2_is(arr, "Single[]") || il2_count(arr) % 3 || il2_count(arr) > MOST * 3) return 0;
    c->n = il2_count(arr) / 3;
    memcpy(c->p, il2_items(arr), c->n * sizeof(V3));
    for (int i = 0; i < c->n; i++) if (!vfine(c->p[i])) return 0;
    return 1;
}

int races_message(int from, int host, void **d, int n)
{
    static Course c;
    V3 p;
#define IS(i, t) (n > (i) && il2_is(d[i], t))
    if (il2_text_is(d[0], "course")) {
        if (n < 2 || !unpack(d[1], &c)) return 1;
        int k = -1;
        for (int i = 0; i < 24; i++) if (theirs_of[i] == from) k = i;
        for (int i = 0; i < 24 && k < 0; i++) if (!theirs_of[i]) k = i;
        if (k >= 0) { theirs[k] = c; theirs_of[k] = c.n ? from : 0; redraw = 1; }
        return 1;
    }
    if (il2_text_is(d[0], "race")) {
        if (!IS(1, "Int32") || !IS(3, "Single") || !unpack(d[2], &c) || c.n < 2 || racing || !my_place(&p) || !net_allowed(from, NET_RACE, 10)) return 1;
        begin(&c, clampf(UNBOX(d[3], float), 2, 25), UNBOX(d[1], int32_t), from, 10);
        tell("%s started a race! 10 seconds. Go near the green checkpoint", person_name(from));
        return 1;
    }
    int cp = il2_text_is(d[0], "racecp"), done = il2_text_is(d[0], "racedone"), stop = il2_text_is(d[0], "racestop");
    if (!cp && !done && !stop) return 0;
    if (!IS(1, "Int32") || UNBOX(d[1], int32_t) != id) return 1;
    if (stop) { if (racing && !alone && (from == starter || host)) { race_leave(); tell("%s ended the race", person_name(from)); } return 1; }
    if (done && (!IS(2, "Single") || !net_allowed(from, NET_DONE, 5))) return 1;
    if (cp && !IS(2, "Int32")) return 1;
    for (int i = 0; i < 24; i++) if (reached_of[i] == from || !reached_of[i]) { reached_of[i] = from; reached[i] = done ? 1000 : UNBOX(d[2], int32_t); break; }
    if (done) { float t = UNBOX(d[2], float); result(person_name(from), t); tell("%s finished %s: %.2f s", person_name(from), place(results_n), t); }
    return 1;
}
