// See gamehud.h. In the room: dgHud = "P|game|go|ends|mark|a,b|text" while it goes on, "E|number|how it ended" after it; times are the server's own, in thousandths of a second.
// dgLavaAt = "height in cm|when it began". The same as GameHud.cs of the PC version.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gamehud.h"
#include "arena.h"
#include "arenart.h"
#include "elo.h"
#include "game.h"
#include "games.h"
#include "models.h"
#include "net.h"
#include "players.h"
#include "progress.h"
#include "sfx.h"
#include "vec.h"
#include "world.h"
#define ITS 8
#define RISE .06f
static char was[300], sent[300], game_[40], text_[120], over[160];
static double next_put, over_at = -100, next_read, next_beat;
static int go_, ends_, mark_, its_[ITS], its_n_, playing, digit = -1, overs, over_seen = -1;
static uint32_t board, marks[ITS], lava_go, lava_mesh;
static char board_now[300], mark_now[ITS][40], level[64];
static V3 board_at;
static int lava_base, lava_from, lava_on;

static int server_ms(void) { static void *m; if (!m) m = il2_method(il2_class("Photon.Pun", "PhotonNetwork"), "get_ServerTimestamp", 0, 0); void *t = in_room && m ? il2_call(m, 0, 0) : 0; return t ? UNBOX(t, int32_t) : 0; }
static int since(int ms) { return (int)((uint32_t)server_ms() - (uint32_t)ms); }

void hud_say(const char *game, double go, double ends, int mark, const int *its, int its_n, const char *text)
{
    char s[300], who[90] = "";
    int n = 0, now = server_ms(), g = go > now_s() ? now + (int)((go - now_s()) * 1000) : 0, e = ends > now_s() && ends - now_s() < 3000 ? now + (int)((ends - now_s()) * 1000) : 0;
    // The times move a little each time they are worked out: only a real change counts.
    static int g0, e0;
    if (abs(g - g0) < 400) g = g0; else g0 = g;
    if (abs(e - e0) < 400) e = e0; else e0 = e;
    for (int i = 0; i < its_n && i < ITS; i++) n += snprintf(who + n, sizeof who - n, "%s%d", i ? "," : "", its[i]);
    snprintf(s, sizeof s, "P|%s|%d|%d|%c|%s|%.110s", game, g, e, mark ? mark : '-', who, text ? text : "");
    if (!strcmp(s, sent) || now_s() < next_put) return;
    next_put = now_s() + .9;
    snprintf(sent, sizeof sent, "%s", s);
    room_put("dgHud", il2_str(s), 0, 0);
}
void hud_over(const char *how)
{
    char s[300];
    if (!*sent && !(how && *how)) return;
    snprintf(s, sizeof s, "E|%d|%.150s", (server_ms() & 0xffffff), how ? how : "");
    *sent = 0;
    next_put = 0;
    room_put("dgHud", il2_str(s), 0, 0);
}
void hud_lava(int on, float base)
{
    char s[40] = "";
    if (on) snprintf(s, sizeof s, "%d|%d", (int)(base * 100), server_ms());
    if (on || lava_on) room_put("dgLavaAt", il2_str(s), 0, 0);
}
int hud_lava_level(float *y)
{
    if (!lava_on) return 0;
    *y = lava_base / 100.f + .1f + RISE * fmaxf(0, since(lava_from) / 1000.f);
    return 1;
}

static void read_(void)
{
    char s[300];
    room_text("dgLavaAt", s, sizeof s);
    lava_on = in_room && sscanf(s, "%d|%d", &lava_base, &lava_from) == 2;
    room_text("dgHud", s, sizeof s);
    if (!in_room) { *s = 0; *was = 0; playing = 0; over_at = -100; over_seen = -1; *sent = 0; }
    if (!strcmp(s, was)) return;
    int first = !*was;
    snprintf(was, sizeof was, "%s", s);
    playing = 0;
    its_n_ = 0;
    if (s[0] == 'E' && s[1] == '|') {
        char *p = strchr(s + 2, '|');
        overs = atoi(s + 2);
        if (p && !first && overs != over_seen) { snprintf(over, sizeof over, "%s", p + 1); over_at = now_s(); }      // not one from before I came
        over_seen = overs;
        return;
    }
    char *f[7] = { s };
    int n = 1;
    for (char *p = s; *p && n < 7; p++) if (*p == '|') { *p = 0; f[n++] = p + 1; }
    if (n < 7 || strcmp(f[0], "P")) return;
    playing = 1;
    snprintf(game_, sizeof game_, "%s", f[1]);
    go_ = atoi(f[2]); ends_ = atoi(f[3]); mark_ = f[4][0];
    for (char *p = f[5]; *p && its_n_ < ITS;) { its_[its_n_++] = atoi(p); p = strchr(p, ','); if (!p) break; p++; }
    snprintf(text_, sizeof text_, "%s", f[6]);
}
static int is_it(int actor) { for (int i = 0; i < its_n_; i++) if (its_[i] == actor) return 1; return 0; }

static void words(char *s, int size)
{
    *s = 0;
    if (elo_on()) return;
    if (now_s() - over_at < 7 && *over) { snprintf(s, size, "<size=120%%><b><color=#FFD25A>%s</color></b></size>", over); return; }
    if (!playing || pr_get("off_hud")) return;
    int left = go_ ? (int)ceilf(-since(go_) / 1000.f) : 0;
    if (left != digit) { digit = left; if (left > 0 && left <= 5) sfx_me("beep", .7f); else if (!left && go_) sfx_me("go", .8f); }
    int me = is_it(my_actor);
    if (left > 5) { snprintf(s, size, "%s\n<size=75%%>%s <b>%d</b></size>", game_, mark_ == 'S' ? me ? "You seek! Close your eyes" : "Hide!" : "Starts in", left); return; }
    if (left > 0) { snprintf(s, size, "<size=180%%><b>%d</b></size>", left); return; }
    if (go_ && left > -1 && since(go_) < 1000) { snprintf(s, size, "<size=180%%><b>GO!</b></size>"); return; }
    char clock[24] = "";
    int t = ends_ ? -since(ends_) / 1000 : 0;
    if (t > 0) snprintf(clock, sizeof clock, t < 20 ? "  <color=#FF7A6B><b>%d:%02d</b></color>" : "  <b>%d:%02d</b>", t / 60, t % 60);
    const char *you = !me ? "" : mark_ == 'T' ? "\n<color=#FF7A6B><b>You are it! Touch someone</b></color>" : mark_ == 'S' ? "\n<color=#FFB84D><b>You seek</b></color>" : mark_ == 'L' ? "\n<color=#7CE38B><b>You are in the lead</b></color>" : "";
    snprintf(s, size, "<size=70%%>%s</size>%s\n<size=70%%>%s</size>%s", game_, clock, text_, you);
}

static void gone(uint32_t *h, char *now) { if (*h) sign_gone(*h); *h = 0; *now = 0; }
static void lava_tick(void)
{
    float y;
    void *o = il2_held(lava_go);
    if (!hud_lava_level(&y)) { if (lava_go) { if (il2_alive(o)) game_destroy(o); il2_drop(lava_go); lava_go = 0; } return; }
    if (!il2_alive(o)) {
        if (lava_go) { il2_drop(lava_go); lava_go = 0; }
        void *mat = arenart_melt();
        if (!mat) return;
        void *m = il2_held(lava_mesh);
        if (!il2_alive(m)) {
            enum { N = 12 };
            static V3 v[(N + 1) * (N + 1)];
            static float uv[(N + 1) * (N + 1) * 2];
            static int t[N * N * 6];
            int k = 0;
            for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) { int q = i * (N + 1) + j; v[q] = (V3){ (i - N / 2) * 100.f, 0, (j - N / 2) * 100.f }; uv[q * 2] = v[q].x / 14; uv[q * 2 + 1] = v[q].z / 14; }
            for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { int q = i * (N + 1) + j; int six[] = { q, q + 1, q + N + 2, q, q + N + 2, q + N + 1 }; memcpy(t + k, six, sizeof six); k += 6; }
            m = mesh_raw(v, 0, uv, (N + 1) * (N + 1), t, k);
            if (!m) return;
            lava_mesh = il2_hold(m);
        }
        o = thing("DoggoLeveling_Lava", 0, (V3){ 0, y, 0 }, m, mat);
        if (!o) return;
        lava_go = il2_hold(o);
    }
    game_place(go_transform(o), (V3){ 3 * sinf((float)fmod(now_s(), 628) * .11f), y + .06f * sinf((float)fmod(now_s(), 628) * 1.3f), 3 * cosf((float)fmod(now_s(), 628) * .09f) }, (Q4){ 0, 0, 0, 1 });
}

void hud_tick(float dt)
{
    if (strcmp(level, map_name())) {                         // a new level: what stood there is gone
        snprintf(level, sizeof level, "%s", map_name());
        if (board) { il2_drop(board); board = 0; }
        for (int i = 0; i < ITS; i++) if (marks[i]) { il2_drop(marks[i]); marks[i] = 0; *mark_now[i] = 0; }
        *board_now = 0;
    }
    if (now_s() > next_read) { next_read = now_s() + .25; read_(); }
    lava_tick();
    char s[300];
    V3 eye;
    Q4 q;
    words(s, sizeof s);
    int see = my_eyes(&eye, &q);
    if (!*s || !see) { if (board) gone(&board, board_now); }
    else {
        V3 to = vadd(eye, qrot(q, (V3){ 0, .50f, 1.5f }));
        if (!board || !il2_alive(il2_held(board))) { if (board) il2_drop(board); board = sign("DoggoLeveling_Hud", board_at = to, 0, .62f); *board_now = 0; }
        if (board) {
            if (strcmp(s, board_now)) { snprintf(board_now, sizeof board_now, "%s", s); sign_text(board, s); }
            board_at = vdist(board_at, to) > 1 ? to : vadd(board_at, vmul(vsub(to, board_at), fmaxf(.5f, 1 - expf(-14 * dt))));
            game_place(game_transform(il2_held(board)), board_at, qlook(vsub(board_at, eye)));
        }
    }
    // who is it, over their heads. Seekers only from close by, and then the heart beats
    float nearest = 1e9f;
    for (int i = 0; i < ITS; i++) {
        V3 at;
        int k = playing && i < its_n_ && its_[i] != my_actor ? person_of(its_[i]) : -1, show = see && k >= 0 && people[k].seen && !pr_get("off_hud");
        if (show) { at = people[k].head; float d = vdist(at, eye); nearest = fminf(nearest, d); if (mark_ == 'S' && d > 45) show = 0; }
        if (!show) { if (marks[i]) gone(&marks[i], mark_now[i]); continue; }
        float d = vdist(at, eye), size = clampf(d * .32f, 1.6f, 22);
        at = vup(at, .55f + d * .022f);
        if (!marks[i] || !il2_alive(il2_held(marks[i]))) { if (marks[i]) il2_drop(marks[i]); marks[i] = sign("DoggoLeveling_Mark", at, 0, 1); *mark_now[i] = 0; }
        if (!marks[i]) continue;
        const char *t = mark_ == 'T' ? "<color=#FF4A3A><b>IT</b></color>" : mark_ == 'S' ? "<color=#FFB84D><b>SEEKS</b></color>" : "<color=#FFD25A><b>1st</b></color>";
        if (strcmp(t, mark_now[i])) { snprintf(mark_now[i], sizeof mark_now[i], "%s", t); sign_text(marks[i], t); }
        void *tr = game_transform(il2_held(marks[i]));
        game_place(tr, at, qlook(vsub(at, eye)));
        game_scale(tr, (V3){ size, size, size });
    }
    int go = !go_ || since(go_) > 0;
    if (playing && mark_ == 'S' && go && !is_it(my_actor) && nearest < 20 && now_s() > next_beat) { next_beat = now_s() + .28 + nearest * .045; sfx_me("thud", .28f * (1 - nearest / 24)); }
}
void rig_hud(void (*out)(const char *)) { char s[500]; float y = -999; hud_lava_level(&y); snprintf(s, sizeof s, "playing %d '%s' sign '%s' its %d mark %c lava %d %.2f", playing, game_, board_now, its_n_, mark_ ? mark_ : '-', lava_on, y); out(s); }
