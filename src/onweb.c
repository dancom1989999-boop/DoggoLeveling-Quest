// Friends and clans: the asking. online.c thinks on a thread of its own and waits there; here, in the frames of the game, its questions go out with the game's own web, and the answers go back.
// Who I am in the database is a number that it gives me the first time, without a name or an address. It stays in friends.txt beside the save, the same file as the PC mod has.
#include "online.h"
#include "extra.h"
#include "il2.h"
#include "menu.h"
#include "players.h"
#include "progress.h"
#include "vec.h"
#include "world.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Both are no secrets: they only say which database it is. What anyone may do in it is in its rules.
#define BASE "https://doggoleveling-default-rtdb.firebaseio.com/"
#define KEY "AIzaSyA3rtvBTHy7jZpv1kySqFgvUkdQx8qIe3I"
#define LOG_IN "https://identitytoolkit.googleapis.com/v1/accounts:"
#define AGAIN "https://securetoken.googleapis.com/v1/token?key=" KEY
#ifndef FRIENDS_FILE
#define FRIENDS_FILE "/sdcard/DCIM/AoQMods/DoggoLeveling/friends.txt"
#endif
#define JSON "application/json"
#define FORM "application/x-www-form-urlencoded"

static _Atomic int on, place = 1;
static int started, loaded;
static char refresh[2400], pass[2600];
static double pass_ends;
static Self self_;                                           // as the last frame saw me
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;        // around everything from here to the questions
static pthread_cond_t asked_c = PTHREAD_COND_INITIALIZER, answered_c = PTHREAD_COND_INITIALIZER;
static struct { int what; char arg[40]; } jobs[24];
static int job_n, busy;
static struct { char text[300]; int bad; } says[12];
static int say_n;
static int delete_done;

int online_on(void) { return on; }
int online_place(void) { return place; }
double web_clock(void) { struct timespec t; clock_gettime(CLOCK_REALTIME, &t); return t.tv_sec * 1000. + (double)(t.tv_nsec / 1000000); }

// ---- what stays on the headset ----

static void cut(char *s) { for (; *s; s++) if (*s == '\r' || *s == '\n') { *s = 0; return; } }
static void load(void)
{
    static char line[2600];
    FILE *f = fopen(FRIENDS_FILE, "rb");
    loaded = 1;
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        cut(line);
        char *v = strchr(line, '=');
        if (!v) continue;
        *v++ = 0;
        if (!strcmp(line, "on")) on = *v == '1';
        else if (!strcmp(line, "place")) place = *v != '0';
        else if (!strcmp(line, "id")) snprintf(online.uid, sizeof online.uid, "%.39s", v);
        else if (!strcmp(line, "code") && online_real(v)) snprintf(online.code, sizeof online.code, "%.7s", v);
        else if (!strcmp(line, "login")) snprintf(refresh, sizeof refresh, "%.2390s", v);
        else if (!strcmp(line, "asked") && online_fits(v)) snprintf(online.asked, sizeof online.asked, "%.4s", v);
        else if (!strcmp(line, "sent")) { snprintf(online_sent, sizeof online_sent, "%.2390s", v); char *e = strrchr(online_sent, ','); if (e) e[1] = 0; else *online_sent = 0; }
    }
    fclose(f);
}
void web_keep(void)                                          // first beside it, so that a file that was broken off never takes its place
{
    static pthread_mutex_t one = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&one);
    FILE *f = fopen(FRIENDS_FILE ".new", "wb");
    if (f) {
        int well = fprintf(f, "This file is your key to your friends and your clan. Give it to nobody.\non=%d\nplace=%d\nid=%s\ncode=%s\nlogin=%s\nasked=%s\nsent=%s\n", on, place, online.uid, online.code, refresh, online.asked, online_sent) > 0;
        if (!fclose(f) && well) rename(FRIENDS_FILE ".new", FRIENDS_FILE);
    }
    pthread_mutex_unlock(&one);
}

// ---- the questions: from its thread to the frames and back ----

enum { FREE, NEW, OUT, DONE };
static struct { int state, code; const char *url, *body, *kind; char *text; } q;

/// body 0: only to read. Waits for the answer.
static int ask(const char *url, const char *body, const char *kind, char **text)
{
    pthread_mutex_lock(&m);
    q.url = url; q.body = body; q.kind = kind; q.text = 0; q.code = 0; q.state = NEW;
    while (q.state != DONE) pthread_cond_wait(&answered_c, &m);
    *text = q.text;
    q.state = FREE;
    int code = q.code;
    pthread_mutex_unlock(&m);
    return code;
}
/// The text of a name in an answer of the log in: "name": "text". These have no signs in them that are written in another way.
static int out_of(const char *t, const char *name, char *to, int size)
{
    char k[40];
    snprintf(k, sizeof k, "\"%s\"", name);
    const char *s = t ? strstr(t, k) : 0;
    if (!s) return 0;
    s += strlen(k);
    while (*s == ' ' || *s == ':') s++;
    if (*s++ != '"') return 0;
    int n = (int)strcspn(s, "\"");
    if (n < 1 || n >= size) return 0;
    memcpy(to, s, n);
    to[n] = 0;
    return 1;
}
static void problem(const char *s) { online_lock(); snprintf(online.problem, sizeof online.problem, "%s", s); online_free(); }
/// A pass for an hour.
static int log_in(void)
{
    static char body[2600], is[2400], uid[40], next[2400];
    char *t = 0;
    int first = !*refresh, r;
    *pass = 0;
    if (first) r = ask(LOG_IN "signUp?key=" KEY, "{\"returnSecureToken\":true}", JSON, &t);
    else {
        int n = snprintf(body, sizeof body, "grant_type=refresh_token&refresh_token=");
        for (const char *s = refresh; *s && n < (int)sizeof body - 4; s++)
            if ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || *s == '-' || *s == '_' || *s == '.') body[n++] = *s; else n += snprintf(body + n, sizeof body - n, "%%%02X", (unsigned char)*s);
        body[n] = 0;
        r = ask(AGAIN, body, FORM, &t);
    }
    int well = r == 200 && out_of(t, first ? "localId" : "user_id", uid, sizeof uid) && out_of(t, first ? "refreshToken" : "refresh_token", next, sizeof next) && out_of(t, first ? "idToken" : "id_token", is, sizeof is);
    if (well) {
        online_lock(); snprintf(online.uid, sizeof online.uid, "%s", uid); *online.problem = 0; online_free();
        snprintf(refresh, sizeof refresh, "%s", next);
        snprintf(pass, sizeof pass, "%s", is);
        pass_ends = now_s() + 3000;                          // it lasts 3600 seconds
        web_keep();
    } else {
        int out = t && strstr(t, "USER_DISABLED") != 0;
        say("friends: no pass (%d)", r);
        if (t && strstr(t, "USER_NOT_FOUND")) { online_forget(); *refresh = 0; web_keep(); }      // it is gone there: start again the next time
        problem(out ? "The maker of the mod has shut you out of the friends and clans" : "No connection to the friends and clans");
    }
    free(t);
    return well;
}
int web_ask(const char *what, const char *path, const char *body, char **text)
{
    *text = 0;
    if ((!*pass || now_s() > pass_ends) && !log_in()) return 0;
    int size = (int)(strlen(path) + strlen(pass) + 160), get = !strcmp(what, "GET");
    char *url = malloc(size);
    if (!url) return 0;
    snprintf(url, size, BASE "%s.json?auth=%s%s%s", path, pass, get ? "" : "&x-http-method-override=", get ? "" : what);      // the web of a headset only knows GET, POST and PUT
    int r = ask(url, get ? 0 : body, JSON, text);
    free(url);
    return r;
}
void web_say(const char *text, int bad)
{
    pthread_mutex_lock(&m);
    if (say_n < 12) { snprintf(says[say_n].text, sizeof says[0].text, "%s", text); says[say_n++].bad = bad; }
    pthread_mutex_unlock(&m);
}

static void *thinks(void *none)
{
    (void)none;
    for (;;) {
        char arg[40];
        pthread_mutex_lock(&m);
        busy = 0;
        while (!job_n) pthread_cond_wait(&asked_c, &m);
        busy = 1;
        int what = jobs[0].what;
        snprintf(arg, sizeof arg, "%s", jobs[0].arg);
        memmove(jobs, jobs + 1, --job_n * sizeof *jobs);
        Self s = self_;
        pthread_mutex_unlock(&m);
        if ((!*pass || now_s() > pass_ends) && !log_in()) {   // everything needs to know who I am
            if (what == ON_BEAT || what == ON_FULL) { online_lock(); online.trouble = 1; online_free(); } else web_say("No connection to the friends and clans. Try again", 1);
            continue;
        }
        online_run(what, arg, &s);
        if (what == ON_DELETE && online_gone) {
            static char body[2700];
            char *t = 0;
            snprintf(body, sizeof body, "{\"idToken\":\"%s\"}", pass);
            ask(LOG_IN "delete?key=" KEY, body, JSON, &t);
            free(t);
            online_forget();
            *refresh = *pass = 0;
            on = 0;
            web_keep();
            pthread_mutex_lock(&m); job_n = 0; delete_done = 1; pthread_mutex_unlock(&m);
            web_say("Everything about you is out of the database", 0);
        }
    }
    return 0;
}
void online_do(int what, const char *arg)
{
    if (!started) { pthread_t p; if (pthread_create(&p, 0, thinks, 0)) { note("Not possible right now"); return; } pthread_detach(p); started = 1; }
    pthread_mutex_lock(&m);
    if (job_n < 24) { jobs[job_n].what = what; snprintf(jobs[job_n++].arg, sizeof jobs[0].arg, "%s", arg ? arg : ""); pthread_cond_signal(&asked_c); }
    pthread_mutex_unlock(&m);
}

// ---- the web of the game ----

static uint32_t request;
static double since;
static void *k_web, *m_get, *m_make, *m_up, *m_down, *m_header, *m_send, *m_isdone, *m_bad, *m_bad2, *m_code, *m_hand, *m_data, *m_free, *k_raw, *m_raw, *k_buffer, *m_buffer, *k_byte;
static int can;                                              // 1 yes, -1 this version of the game has no way to send something
static void look_for_it(void)
{
    k_web = il2_class("UnityEngine.Networking", "UnityWebRequest");
    k_raw = il2_class("UnityEngine.Networking", "UploadHandlerRaw");
    k_buffer = il2_class("UnityEngine.Networking", "DownloadHandlerBuffer");
    k_byte = il2_class("System", "Byte");
    m_get = il2_method(k_web, "Get", 1, "String");
    m_make = il2_method(k_web, ".ctor", 2, "String,String");
    m_up = il2_method(k_web, "set_uploadHandler", 1, 0);
    m_down = il2_method(k_web, "set_downloadHandler", 1, 0);
    m_header = il2_method(k_web, "SetRequestHeader", 2, "String,String");
    m_send = il2_method(k_web, "SendWebRequest", 0, 0);
    m_isdone = il2_method(k_web, "get_isDone", 0, 0);
    m_bad = il2_method(k_web, "get_isNetworkError", 0, 0);
    m_bad2 = il2_method(k_web, "get_isHttpError", 0, 0);
    m_code = il2_method(k_web, "get_responseCode", 0, 0);
    m_hand = il2_method(k_web, "get_downloadHandler", 0, 0);
    m_data = il2_method(k_buffer, "GetData", 0, 0);
    m_free = il2_method(k_web, "Dispose", 0, 0);
    m_raw = il2_method(k_raw, ".ctor", 1, "Byte[]");
    m_buffer = il2_method(k_buffer, ".ctor", 0, 0);
    can = m_get && m_make && m_up && m_down && m_header && m_send && m_isdone && m_bad && m_bad2 && m_hand && m_data && m_raw && m_buffer && k_byte ? 1 : -1;
    say("friends: the web of the game %s", can > 0 ? "can send" : "can't send here, see the missing ones above");
    if (can < 0) problem("This version of the game can't do friends and clans yet");
}
static int yes(void *what, void *r) { void *b = what && r ? il2_call(what, r, 0) : 0; return b && UNBOX(b, unsigned char); }
static int send_it(void)
{
    void *r;
    if (!q.body) { void *a[] = { il2_str(q.url) }; r = il2_call(m_get, 0, a); if (!r) return 0; request = il2_hold(r); }
    else {
        int n = (int)strlen(q.body);
        uint32_t h_up = 0, h_down = 0;
        if (!(r = il2_new(k_web))) return 0;
        request = il2_hold(r);
        void *a[] = { il2_str(q.url), il2_str("POST") };
        il2_call(m_make, r, a);
        void *up = il2_new(k_raw), *down;
        h_up = il2_hold(up);
        void *bytes = il2_array(k_byte, n);
        if (up && bytes) { memcpy(il2_items(bytes), q.body, n); void *b[] = { bytes }; il2_call(m_raw, up, b); void *c[] = { up }; il2_call(m_up, r, c); }
        down = il2_new(k_buffer);
        h_down = il2_hold(down);
        if (down) { il2_call(m_buffer, down, 0); void *c[] = { down }; il2_call(m_down, r, c); }
        void *h[] = { il2_str("Content-Type"), il2_str(q.kind) };
        il2_call(m_header, r, h);
        il2_drop(h_up); il2_drop(h_down);
        if (!up || !bytes || !down) { il2_drop(request); request = 0; return 0; }
    }
    il2_call(m_send, il2_held(request), 0);
    since = now_s();
    return 1;
}
static void answer(int code, void *bytes)
{
    int n = il2_count(bytes);
    q.code = code;
    if (n > 4000000) n = 0;
    if ((q.text = malloc(n + 1))) { if (n) memcpy(q.text, il2_items(bytes), n); q.text[n] = 0; }
    void *r = il2_held(request);
    if (r && m_free) il2_call(m_free, r, 0);
    il2_drop(request);
    request = 0;
    q.state = DONE;
    pthread_cond_signal(&answered_c);
}
static void web_tick(void)
{
    pthread_mutex_lock(&m);
    if (q.state == NEW) { if (can > 0 && send_it()) q.state = OUT; else answer(0, 0); }
    else if (q.state == OUT) {
        void *r = il2_held(request);
        int late = now_s() - since > 20;
        if (!r || late || yes(m_isdone, r)) {
            int bad = !r || (late && !yes(m_isdone, r)) || yes(m_bad, r), bad2 = !bad && yes(m_bad2, r), code = bad ? 0 : bad2 ? 401 : 200;
            void *c = !bad && m_code ? il2_call(m_code, r, 0) : 0, *h = bad ? 0 : il2_call(m_hand, r, 0);
            if (c && UNBOX(c, int64_t) > 0) code = (int)UNBOX(c, int64_t);
            static int told;
            if (code != 200 && code != 401 && told++ < 10) say("friends: the answer was %d", code);
            answer(code, h ? il2_call(m_data, h, 0) : 0);
        }
    }
    pthread_mutex_unlock(&m);
}

// ---- on and off ----

static double next_beat, last_full, clans_at;
static char letters[5];                                      // what I wore before there were real clans, to begin a new one with
const char *online_letters(void) { return letters; }
void online_switch(void)
{
    if (!on) { snprintf(letters, sizeof letters, "%s", clan_tag()); on = 1; next_beat = last_full = clans_at = 0; web_keep(); return; }
    online_do(ON_HIDE, 0);                                   // nobody sees where I am from now on
    on = 0;
    online_lock(); online.known = 0; online_free();
    if (in_room) publish_text("dgCode", "");
    web_keep();
}
void online_place_switch(void) { place = !place; next_beat = 0; web_keep(); }
void online_fresh_clans(int now) { online_lock(); int known = online.known; online_free(); if (!on || !known || (!now && clans_at && now_s() < clans_at + 60)) return; clans_at = now_s(); online_do(ON_CLANS, 0); }
int online_week(int *people_)
{
    int n = -1;
    online_lock();
    if (on && *online.clan && online.all_n) { n = online.all_week == week_is() ? online.others_week : 0; if (people_) *people_ = online.all_n; }
    online_free();
    return n;
}

static void who_i_am(void)
{
    static void *m_nick;
    static int looked;
    static double next;
    static char name[100];
    if (now_s() < next) return;
    next = now_s() + 2;
    Self s = { 0 };
    if (in_room && person_of(my_actor) >= 0) snprintf(name, sizeof name, "%s", person_name(my_actor));
    else { if (!looked++) m_nick = il2_method(il2_class("Photon.Pun", "PhotonNetwork"), "get_NickName", 0, 0); void *n = m_nick ? il2_call(m_nick, 0, 0) : 0; if (n) { char t[100]; text_plain(n, t, sizeof t); if (*t) snprintf(name, sizeof name, "%s", t); } }
    snprintf(s.name, sizeof s.name, "%s", name);
    if (in_room && place && room_kind() != ROOM_ALONE) {
        if (room_kind() == ROOM_OPEN) text_plain(room_name(), s.room, sizeof s.room); else snprintf(s.room, sizeof s.room, "private");
        snprintf(s.map, sizeof s.map, "%.39s", map_name());
        for (char *c = s.map; *c; c++) if (*c == '_') *c = ' ';
    }
    s.level = pr_level(); s.kills = pr_get("kills"); s.awards = pr_awards_got(); s.week = week_is(); s.weekkills = week_mine();
    pthread_mutex_lock(&m); self_ = s; pthread_mutex_unlock(&m);
}

void online_tick(void)
{
    if (!loaded) load();
    if (!on && !started) return;
    if (!can) look_for_it();
    who_i_am();
    web_tick();
    // what it wants to tell
    for (;;) {
        char t[300];
        int bad;
        pthread_mutex_lock(&m);
        if (!say_n) { pthread_mutex_unlock(&m); break; }
        snprintf(t, sizeof t, "%s", says[0].text);
        bad = says[0].bad;
        memmove(says, says + 1, --say_n * sizeof *says);
        pthread_mutex_unlock(&m);
        say("friends: %s", t);
        if (menu_open() || bad) note("%s", t); else tell_sure(t);
    }
    pthread_mutex_lock(&m); int away = delete_done; delete_done = 0; pthread_mutex_unlock(&m);
    if (away) { if (in_room) publish_text("dgCode", ""); clan_is_now(""); }
    if (!on || can < 0) return;
    static double slow;
    double t = now_s();
    if (t > slow) {
        slow = t + 1;
        char tag[5], code[8];
        int known;
        online_lock(); known = online.known; snprintf(tag, sizeof tag, "%s", online.clan); snprintf(code, sizeof code, "%s", online.code); online_free();
        if (known) clan_is_now(tag);                         // the letters above my head follow the database
        if (in_room && known) publish_text("dgCode", code);
    }
    int watching = menu_at_friends(), looks = pal_looking();
    static int was_in;
    if (in_room != was_in) { was_in = in_room; if (next_beat > t + 4) next_beat = t + 4; }      // my friends should not look for me where I was
    if ((watching || looks) && next_beat > t + 20) next_beat = t + 1;   // you look at it: it has to be fresh
    if (t < next_beat) return;
    pthread_mutex_lock(&m); int waits = busy || job_n; pthread_mutex_unlock(&m);
    if (waits) return;
    online_lock(); int trouble = online.trouble; online_free();
    int full = watching || looks || !last_full || t > last_full + 300;
    if (full) last_full = t;
    next_beat = t + (watching ? 20 : looks ? 25 : trouble ? 60 : 85);
    online_do(full ? ON_FULL : ON_BEAT, 0);
}
