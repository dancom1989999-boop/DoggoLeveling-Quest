// Friends and clans over the internet. See online.h. The same as Online.cs of the PC mod.
#include "online.h"
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Online online;
char online_sent[2400];
int online_gone;
static pthread_mutex_t gate = PTHREAD_MUTEX_INITIALIZER;
void online_lock(void) { pthread_mutex_lock(&gate); }
void online_free(void) { pthread_mutex_unlock(&gate); }
static Self me;
static double ahead;
#define ON_FOR 200000.                                       // a bit more than two times that it tells it is here
double online_time(void) { return web_clock() + ahead; }
int online_is_on(const Mate *m) { return m->seen > 0 && online_time() - m->seen < ON_FOR; }
int online_real(const char *c) { int n = 0; for (; c[n]; n++) if ((c[n] < 'A' || c[n] > 'Z') && (c[n] < '2' || c[n] > '9')) return 0; return n == CODE_LONG; }
int online_fits(const char *t) { int n = 0; for (; t[n]; n++) if (t[n] < 'A' || t[n] > 'Z') return 0; return n >= 2 && n <= 4; }
static int in(int v, int most) { return v < 0 ? 0 : v > most ? most : v; }
static void copy(char *to, int size, const char *s) { snprintf(to, size, "%s", s ? s : ""); }

void online_nice(const char *s, char *out, int size)
{
    int n = 0, units = 0;
    while (*s == ' ') s++;
    while (*s) {
        unsigned char c = (unsigned char)*s;
        int l = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4, u = l == 4 ? 2 : 1, k = 1;
        while (k < l && ((unsigned char)s[k] & 0xC0) == 0x80) k++;
        if (k < l || c < ' ' || c == '<' || c == '>' || (c >= 0x80 && c < 0xC2)) { s += k; continue; }      // a broken letter, or one that the menu would read as an order
        if (units + u > 24 || n + l >= size) break;
        memcpy(out + n, s, l);
        n += l; units += u; s += l;
    }
    while (n && out[n - 1] == ' ') n--;
    out[n] = 0;
    if (!n) copy(out, size, "Player");
}

// ---- writing ----

typedef struct { char *s; int n, room, pairs; } Text;
static void put(Text *t, const char *s, int l)
{
    if (t->n + l + 1 > t->room) { int r = (t->n + l + 1) * 2 + 200; char *b = realloc(t->s, r); if (!b) return; t->s = b; t->room = r; }
    memcpy(t->s + t->n, s, l);
    t->s[t->n += l] = 0;
}
static void putf(Text *t, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void putf(Text *t, const char *fmt, ...) { char b[400]; va_list a; va_start(a, fmt); int n = vsnprintf(b, sizeof b, fmt, a); va_end(a); put(t, b, n < (int)sizeof b ? n : (int)sizeof b - 1); }
static void quoted(Text *t, const char *s)
{
    put(t, "\"", 1);
    for (; *s; s++) { if (*s == '"' || *s == '\\') put(t, "\\", 1); if ((unsigned char)*s < ' ') put(t, " ", 1); else put(t, s, 1); }
    put(t, "\"", 1);
}
/// One more of the places to change: its value comes after it.
static void at(Text *t, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void at(Text *t, const char *fmt, ...) { char b[200]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); putf(t, "%s\"%s\":", t->pairs++ ? "," : "{", b); }
#define NOTHING(t, ...) do { at(t, __VA_ARGS__); put(t, "null", 4); } while (0)
#define TIME "{\".sv\":\"timestamp\"}"
static void my_name(Text *t) { char n[100]; online_nice(me.name, n, sizeof n); quoted(t, n); }
static void my_user(Text *t) { putf(t, "{\"name\":"); my_name(t); putf(t, ",\"code\":\"%s\",\"level\":%d,\"kills\":%d,\"awards\":%d,\"on\":true,\"seen\":" TIME "}", online.code, in(me.level, 1000000), in(me.kills, 1000000000), in(me.awards, 10000)); }
static void my_part(Text *t) { putf(t, "{\"name\":"); my_name(t); putf(t, ",\"level\":%d,\"kills\":%d,\"week\":%d,\"weekkills\":%d,\"seen\":" TIME "}", in(me.level, 1000000), in(me.kills, 1000000000), in(me.week, 100000), in(me.weekkills, 1000000)); }
static void my_place(Text *t)
{
    if (!*me.room) { put(t, "null", 4); return; }
    char r[100], m[100];
    online_nice(me.room, r, sizeof r); online_nice(me.map, m, sizeof m);
    putf(t, "{\"room\":"); quoted(t, r); putf(t, ",\"map\":"); quoted(t, m); putf(t, "}");
}

// ---- reading ----

typedef struct { char kind; char *key, *text; double number; int child, next; } Node;      // kind: 0 nothing, n number, t text, b yes or no, o things with names, a a row
typedef struct { char *all; Node *n; int count, room; } Doc;
static int node(Doc *d) { if (d->count == d->room) { int r = d->room * 2 + 32; Node *n = realloc(d->n, r * sizeof *n); if (!n) return -1; d->n = n; d->room = r; } memset(&d->n[d->count], 0, sizeof(Node)); d->n[d->count].child = d->n[d->count].next = -1; return d->count++; }
static char *gap(char *s) { while (*s && (unsigned char)*s <= ' ') s++; return s; }
static int hex4(const char *s) { int v = 0; for (int i = 0; i < 4; i++) { char c = s[i]; int k = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; if (k < 0) return -1; v = v * 16 + k; } return v; }
static char *string(char *s, char **out)                     // from after the first ", and it becomes a text of its own there. 0 = broken
{
    char *to = s;
    *out = s;
    for (;;) {
        char c = *s++;
        if (!c) return 0;
        if (c == '"') { *to = 0; return s; }
        if (c != '\\') { *to++ = c; continue; }
        c = *s++;
        if (c == 'u') {
            int v = hex4(s);
            if (v < 0) return 0;
            s += 4;
            if (v >= 0xD800 && v < 0xDC00 && s[0] == '\\' && s[1] == 'u') { int w = hex4(s + 2); if (w >= 0xDC00 && w < 0xE000) { v = 0x10000 + ((v - 0xD800) << 10) + (w - 0xDC00); s += 6; } }
            if (v < 0x80) *to++ = (char)(v ? v : ' ');
            else if (v < 0x800) { *to++ = (char)(0xC0 | v >> 6); *to++ = (char)(0x80 | (v & 63)); }
            else if (v < 0x10000) { *to++ = (char)(0xE0 | v >> 12); *to++ = (char)(0x80 | (v >> 6 & 63)); *to++ = (char)(0x80 | (v & 63)); }
            else { *to++ = (char)(0xF0 | v >> 18); *to++ = (char)(0x80 | (v >> 12 & 63)); *to++ = (char)(0x80 | (v >> 6 & 63)); *to++ = (char)(0x80 | (v & 63)); }
        } else if (!c) return 0;
        else *to++ = c == 'n' || c == 'r' || c == 't' || c == 'b' || c == 'f' ? ' ' : c;
    }
}
static char *read_(Doc *d, char *s, int *out, int deep)
{
    int i = *out = node(d);
    s = gap(s);
    if (i < 0 || deep > 20) return 0;
    if (*s == '{' || *s == '[') {
        char end = *s == '{' ? '}' : ']';
        int before = -1;
        d->n[i].kind = end == '}' ? 'o' : 'a';
        s = gap(s + 1);
        if (*s == end) return s + 1;
        for (;;) {
            char *key = 0;
            int k;
            if (end == '}') { s = gap(s); if (*s != '"' || !(s = string(s + 1, &key))) return 0; s = gap(s); if (*s++ != ':') return 0; }
            if (!(s = read_(d, s, &k, deep + 1))) return 0;
            d->n[k].key = key;
            if (before < 0) d->n[i].child = k; else d->n[before].next = k;
            before = k;
            s = gap(s);
            if (*s == end) return s + 1;
            if (*s++ != ',') return 0;
        }
    }
    if (*s == '"') { d->n[i].kind = 't'; char *t; s = string(s + 1, &t); d->n[i].text = t; return s; }
    if (!strncmp(s, "null", 4)) return s + 4;
    if (!strncmp(s, "true", 4)) { d->n[i].kind = 'b'; d->n[i].number = 1; return s + 4; }
    if (!strncmp(s, "false", 5)) { d->n[i].kind = 'b'; return s + 5; }
    if (*s != '-' && (*s < '0' || *s > '9')) return 0;
    d->n[i].kind = 'n';
    d->n[i].number = atof(s);
    while (*s && strchr("+-.eE0123456789", *s)) s++;
    return s;
}
static void doc_free(Doc *d) { free(d->all); free(d->n); memset(d, 0, sizeof *d); }
static void doc_read(Doc *d, char *text) { int first; doc_free(d); d->all = text; if (!text || !read_(d, text, &first, 0)) { free(d->n); d->n = 0; d->count = d->room = 0; } }
static int child(const Doc *d, int i, const char *key) { if (i < 0 || i >= d->count) return -1; for (int k = d->n[i].child; k >= 0; k = d->n[k].next) if (d->n[k].key && !strcmp(d->n[k].key, key)) return k; return -1; }
static const char *text_of(const Doc *d, int i) { return i >= 0 && i < d->count && d->n[i].kind == 't' ? d->n[i].text : ""; }
static double number_of(const Doc *d, int i) { return i >= 0 && i < d->count && d->n[i].kind == 'n' ? d->n[i].number : 0; }
static int whole(const Doc *d, int i) { double v = number_of(d, i); return v < 0 ? 0 : v > 2e9 ? 2000000000 : (int)v; }
static int nothing(const Doc *d) { return !d->count || !d->n[0].kind; }
#define EACH(d, i, k) for (int k = (d)->count ? (d)->n[i].child : -1; k >= 0; k = (d)->n[k].next)
static void mate_of(const Doc *d, int i, Mate *m)
{
    memset(m, 0, sizeof *m);
    copy(m->uid, sizeof m->uid, d->n[i].key);
    online_nice(text_of(d, child(d, i, "name")), m->name, sizeof m->name);
    m->level = whole(d, child(d, i, "level")); m->kills = whole(d, child(d, i, "kills")); m->awards = whole(d, child(d, i, "awards"));
    m->week = whole(d, child(d, i, "week")); m->weekkills = whole(d, child(d, i, "weekkills")); m->seen = number_of(d, child(d, i, "seen"));
}
static int by_on(const void *a, const void *b) { const Mate *x = a, *y = b; int p = online_is_on(x), q = online_is_on(y); return p != q ? q - p : strcmp(x->name, y->name); }

static int get(Doc *d, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static int get(Doc *d, const char *fmt, ...)
{
    char path[200], *text = 0;
    va_list a;
    va_start(a, fmt); vsnprintf(path, sizeof path, fmt, a); va_end(a);
    int r = web_ask("GET", path, 0, &text);
    if (r == 200) doc_read(d, text); else { free(text); doc_free(d); }
    return r;
}
static int patch(Text *t) { if (!t->pairs) { free(t->s); return 200; } put(t, "}", 1); char *text = 0; int r = web_ask("PATCH", "", t->s, &text); free(text); free(t->s); memset(t, 0, sizeof *t); return r; }
static int set(const char *body, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static int set(const char *body, const char *fmt, ...)
{
    char path[200], *text = 0;
    va_list a;
    va_start(a, fmt); vsnprintf(path, sizeof path, fmt, a); va_end(a);
    int r = web_ask("PUT", path, body, &text);
    free(text);
    return r;
}
static void telling(int bad, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void telling(int bad, const char *fmt, ...) { char b[300]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); web_say(b, bad); }
static void lost(void) { telling(1, "No connection to the friends and clans. Try again"); }

// ---- who was told about already ----

static unsigned told[128];
static int told_n;
static unsigned mark(char kind, const char *uid) { unsigned h = 5381 * 33 + (unsigned char)kind; for (; *uid; uid++) h = h * 33 + (unsigned char)*uid; return h | 1; }
static int told_new(char kind, const char *uid) { unsigned h = mark(kind, uid); for (int i = 0; i < 128; i++) if (told[i] == h) return 0; told[told_n++ & 127] = h; return 1; }
static void told_not(char kind, const char *uid) { unsigned h = mark(kind, uid); for (int i = 0; i < 128; i++) if (told[i] == h) told[i] = 0; }

void online_forget(void) { online_lock(); memset(&online, 0, sizeof online); memset(told, 0, sizeof told); *online_sent = 0; online_free(); }

// ---- coming in, and telling that I am here ----

/// The first time: a friend code that nobody has. No I, O, 0 and 1 in it: they look the same.
static int enter(void)
{
    static const char signs[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    static unsigned dice;
    if (!dice) { dice = (unsigned)fmod(web_clock(), 4e9); for (const char *u = online.uid; *u; u++) dice = dice * 33 + (unsigned char)*u; }
    for (int tries = 0; tries < 6; tries++) {
        char code[8] = "";
        for (int i = 0; i < CODE_LONG; i++) { dice = dice * 1103515245u + 12345u; code[i] = signs[dice >> 16 & 31]; }
        online_lock(); copy(online.code, sizeof online.code, code); online_free();
        Text t = { 0 };
        at(&t, "users/%s", online.uid); my_user(&t);
        at(&t, "codes/%s", code); quoted(&t, online.uid);
        int r = patch(&t);
        if (r == 200) { web_keep(); return 1; }
        online_lock(); *online.code = 0; online_free();
        if (r != 401) return 0;
    }
    return 0;
}
static void clan_is(const char *tag)
{
    char was[5];
    int news = online.known && strcmp(tag, online.clan);
    copy(was, sizeof was, online.clan);
    online_lock();
    copy(online.clan, sizeof online.clan, tag);
    if (*tag) *online.asked = 0;
    else { *online.owner = 0; online.mate_n = online.all_n = online.all_on = online.others_week = online.join_n = 0; online.all_kills = online.all_level = 0; }
    online_free();
    if (news) { if (*tag) telling(0, "You are in the clan %s now", tag); else telling(0, "You are not in the clan %s any more", was); }
    web_keep();
}
/// Everyone in my clan, the leader first.
static void clan_mates(const Doc *d, const char *owner)
{
    Mate *l = calloc(MOST_MATES, sizeof *l), m, chief;
    int n = 0, all = 0, on = 0, week = 0, has = 0;
    long long kills = 0, level = 0;
    if (!l) return;
    EACH(d, 0, k) {
        mate_of(d, k, &m);
        all++; kills += m.kills; level += m.level; on += online_is_on(&m);
        if (m.week == me.week && strcmp(m.uid, online.uid)) week = in(week + in(m.weekkills, 1000000), 1000000000);
        if (!strcmp(m.uid, owner)) { chief = m; has = 1; } else if (n < MOST_MATES - 1) l[n++] = m;
    }
    qsort(l, n, sizeof *l, by_on);
    online_lock();
    online.mate_n = 0;
    if (has) online.mates[online.mate_n++] = chief;
    for (int i = 0; i < n; i++) online.mates[online.mate_n++] = l[i];
    copy(online.owner, sizeof online.owner, owner);
    online.all_n = all; online.all_on = on; online.others_week = week; online.all_week = me.week; online.all_kills = kills; online.all_level = level;
    online_free();
    free(l);
}
static int i_lead(void) { return *online.clan && !strcmp(online.owner, online.uid); }

static void load_friends(void)
{
    Doc ids = { 0 }, d = { 0 };
    Mate *l = calloc(MOST_FRIENDS, sizeof *l);
    int n = 0;
    if (l && get(&ids, "friends/%s", online.uid) == 200) {
        EACH(&ids, 0, k) {
            const char *id = ids.n[k].key;
            if (n >= MOST_FRIENDS || !id) break;
            int r = get(&d, "users/%s", id);
            if (r == 200 && nothing(&d)) { Text t = { 0 }; NOTHING(&t, "friends/%s/%s", online.uid, id); NOTHING(&t, "friends/%s/%s", id, online.uid); patch(&t); continue; }      // he has deleted himself
            if (r != 200) { for (int i = 0; i < online.friend_n; i++) if (!strcmp(online.friends[i].uid, id)) l[n++] = online.friends[i]; continue; }
            mate_of(&d, 0, &l[n]);
            copy(l[n].uid, sizeof l[n].uid, id);
            if (online_is_on(&l[n]) && get(&d, "where/%s", id) == 200 && !nothing(&d)) {
                char map[100];
                online_nice(text_of(&d, child(&d, 0, "room")), l[n].room, sizeof l[n].room);
                online_nice(text_of(&d, child(&d, 0, "map")), map, sizeof map);
                snprintf(l[n].map, sizeof l[n].map, "%.39s", map);
            }
            n++;
        }
        qsort(l, n, sizeof *l, by_on);
        online_lock(); memcpy(online.friends, l, n * sizeof *l); online.friend_n = n; online_free();
    }
    free(l); doc_free(&ids); doc_free(&d);
}
static int beat(int full)
{
    Doc d = { 0 }, c = { 0 };
    char tag[8];
    int good = 0;
    if (!*online.code && !enter()) return 0;
    if (get(&d, "clanof/%s", online.uid) != 200) goto out;
    copy(tag, sizeof tag, text_of(&d, 0));
    if (online_fits(tag)) {
        if (get(&d, "members/%s", tag) != 200) goto out;
        if (child(&d, 0, online.uid) < 0) { set("null", "clanof/%s", online.uid); clan_is(""); }      // the clan has ended
        else { if (get(&c, "clans/%s", tag) != 200) goto out; clan_mates(&d, text_of(&c, child(&c, 0, "owner"))); clan_is(tag); }
    } else clan_is("");
    Text t = { 0 };
    at(&t, "users/%s", online.uid); my_user(&t);
    at(&t, "where/%s", online.uid); my_place(&t);
    if (*online.clan) { at(&t, "members/%s/%s", online.clan, online.uid); my_part(&t); }
    put(&t, "}", 1);
    char *text = 0;
    int r = web_ask("PATCH", "", t.s, &text);
    free(t.s);
    if (r == 200) {                                          // it answers with the time it has there
        doc_read(&d, text);
        double seen = number_of(&d, child(&d, child(&d, child(&d, 0, "users"), online.uid), "seen"));
        if (seen > 1e12) ahead = seen - web_clock();
    } else free(text);
    if (r == 401) { online_lock(); *online.code = 0; online_free(); good = enter(); goto out; }      // the database has lost me
    if (r != 200) goto out;
    if (get(&d, "requests/%s", online.uid) == 200) {
        online_lock();
        online.want_n = 0;
        EACH(&d, 0, k) if (online.want_n < MOST_WANTS && d.n[k].key) { Mate *w = &online.wants[online.want_n++]; memset(w, 0, sizeof *w); copy(w->uid, sizeof w->uid, d.n[k].key); online_nice(text_of(&d, k), w->name, sizeof w->name); }
        online_free();
        for (int i = 0; i < online.want_n; i++) if (told_new('f', online.wants[i].uid)) telling(0, "%s wants to be your friend. Look on the page Friends", online.wants[i].name);
    }
    if (i_lead() && get(&d, "asks/%s", online.clan) == 200) {
        online_lock();
        online.join_n = 0;
        EACH(&d, 0, k) if (online.join_n < MOST_WANTS && d.n[k].key) mate_of(&d, k, &online.joins[online.join_n++]);
        online_free();
        for (int i = 0; i < online.join_n; i++) if (told_new('c', online.joins[i].uid)) telling(0, "%s wants to join your clan. Look on the page My clan", online.joins[i].name);
    } else if (!i_lead()) { online_lock(); online.join_n = 0; online_free(); }
    if (full) load_friends();
    good = 1;
out:
    doc_free(&d); doc_free(&c);
    return good;
}

// ---- friends ----

static int find(const Mate *l, int n, const char *uid) { for (int i = 0; i < n; i++) if (!strcmp(l[i].uid, uid)) return i; return -1; }
static void drop(Mate *l, int *n, const char *uid) { online_lock(); int i = find(l, *n, uid); if (i >= 0) { memmove(l + i, l + i + 1, (*n - i - 1) * sizeof *l); (*n)--; } online_free(); }

static void accept_(const char *id)
{
    int i = find(online.wants, online.want_n, id);
    char name[100];
    copy(name, sizeof name, i >= 0 ? online.wants[i].name : "the other one");
    Text t = { 0 };
    at(&t, "friends/%s/%s", online.uid, id); put(&t, "true", 4);
    at(&t, "friends/%s/%s", id, online.uid); put(&t, "true", 4);
    NOTHING(&t, "requests/%s/%s", online.uid, id);
    if (patch(&t) != 200) { lost(); return; }
    drop(online.wants, &online.want_n, id);
    told_not('f', id);
    telling(0, "You and %s are friends now", name);
    load_friends();
}
static void add_friend(const char *given)
{
    char code[12] = "", id[40];
    for (int i = 0; given[i] && i < 11; i++) code[i] = (char)(given[i] >= 'a' && given[i] <= 'z' ? given[i] - 32 : given[i]);
    if (!online_real(code)) { telling(1, "A friend code has 6 letters and numbers"); return; }
    if (!strcmp(code, online.code)) { telling(1, "That is your own code"); return; }
    Doc d = { 0 };
    int r = get(&d, "codes/%s", code);
    copy(id, sizeof id, text_of(&d, 0));
    doc_free(&d);
    if (r != 200) { lost(); return; }
    if (!*id) { telling(1, "Nobody has the code %s", code); return; }
    if (find(online.friends, online.friend_n, id) >= 0) { telling(0, "You are friends already"); return; }
    if (find(online.wants, online.want_n, id) >= 0) { accept_(id); return; }
    Text t = { 0 };
    my_name(&t);
    r = set(t.s, "requests/%s/%s", id, online.uid);
    free(t.s);
    if (r == 200 && !strstr(online_sent, id) && strlen(online_sent) + 42 < sizeof online_sent) { strcat(online_sent, id); strcat(online_sent, ","); web_keep(); }
    if (r == 200) telling(0, "Asked. You are friends when the other one says yes"); else if (r == 401) telling(1, "That player can't be asked"); else lost();
}
static void decline(const char *id, int block)
{
    Text t = { 0 };
    NOTHING(&t, "requests/%s/%s", online.uid, id);
    if (block) { at(&t, "blocks/%s/%s", online.uid, id); put(&t, "true", 4); }
    if (patch(&t) != 200) { lost(); return; }
    drop(online.wants, &online.want_n, id);
    told_not('f', id);
    telling(0, "%s", block ? "Blocked. This player can't ask you again" : "You said no");
}
static void unfriend(const char *id)
{
    Text t = { 0 };
    NOTHING(&t, "friends/%s/%s", online.uid, id);
    NOTHING(&t, "friends/%s/%s", id, online.uid);
    if (patch(&t) != 200) { lost(); return; }
    drop(online.friends, &online.friend_n, id);
    telling(0, "You are not friends any more");
}

// ---- clans ----

static int by_week(const void *a, const void *b) { const Band *x = a, *y = b; return x->weekly != y->weekly ? y->weekly > x->weekly ? 1 : -1 : strcmp(x->tag, y->tag); }
static void load_clans(void)
{
    Doc c = { 0 }, m = { 0 };
    Band *l = calloc(MOST_BANDS, sizeof *l);
    Mate one;
    int n = 0;
    if (l && get(&c, "clans") == 200 && get(&m, "members") == 200) {
        EACH(&c, 0, k) {
            Band b = { 0 };
            if (!c.n[k].key || !online_fits(c.n[k].key)) continue;
            copy(b.tag, sizeof b.tag, c.n[k].key);
            copy(b.owner, sizeof b.owner, text_of(&c, child(&c, k, "owner")));
            copy(b.chief, sizeof b.chief, "nobody");
            int in_ = child(&m, 0, b.tag);
            if (in_ >= 0) EACH(&m, in_, p) {
                mate_of(&m, p, &one);
                b.n++; b.on += online_is_on(&one); b.kills += one.kills;
                if (one.week == me.week) b.weekly = in(b.weekly + in(one.weekkills, 1000000), 1000000000);
                if (!strcmp(one.uid, b.owner)) copy(b.chief, sizeof b.chief, one.name);
                if (b.names < BAND_NAMES) { copy(b.who[b.names].name, sizeof b.who[0].name, one.name); b.who[b.names].level = one.level; b.who[b.names++].on = online_is_on(&one); }
            }
            if (n < MOST_BANDS) { l[n++] = b; continue; }
            int low = 0;                                     // the sixty best of them
            for (int i = 1; i < n; i++) if (l[i].weekly < l[low].weekly) low = i;
            if (b.weekly > l[low].weekly) l[low] = b;
        }
        qsort(l, n, sizeof *l, by_week);
        online_lock(); memcpy(online.bands, l, n * sizeof *l); online.band_n = n; online_free();
    }
    free(l); doc_free(&c); doc_free(&m);
}
static void make_clan(const char *tag)
{
    if (!online_fits(tag)) { telling(1, "A clan name has 2 to 4 letters, without gaps"); return; }
    if (*online.clan) { telling(1, "Leave your clan first"); return; }
    Doc d = { 0 };
    int r = get(&d, "clans/%s", tag), taken = !nothing(&d);
    doc_free(&d);
    if (r != 200) { lost(); return; }
    if (taken) { telling(1, "There is a clan %s already. Ask to join it, or take another name", tag); return; }
    Text t = { 0 };
    at(&t, "clans/%s", tag); putf(&t, "{\"owner\":\"%s\",\"made\":" TIME "}", online.uid);
    at(&t, "members/%s/%s", tag, online.uid); my_part(&t);
    at(&t, "clanof/%s", online.uid); quoted(&t, tag);
    r = patch(&t);
    if (r == 401) { telling(1, "Somebody was faster: the name %s is taken", tag); return; }
    if (r != 200) { lost(); return; }
    if (get(&d, "members/%s", tag) == 200) clan_mates(&d, online.uid);
    doc_free(&d);
    clan_is(tag);
    load_clans();
}
static void ask_in(const char *tag)
{
    if (*online.clan) { telling(1, "Leave your clan first"); return; }
    if (*online.asked && strcmp(online.asked, tag)) set("null", "asks/%s/%s", online.asked, online.uid);
    Text t = { 0 };
    putf(&t, "{\"name\":"); my_name(&t); putf(&t, ",\"level\":%d}", in(me.level, 1000000));
    int r = set(t.s, "asks/%s/%s", tag, online.uid);
    free(t.s);
    if (r == 200) { online_lock(); copy(online.asked, sizeof online.asked, tag); online_free(); web_keep(); telling(0, "Asked. You are in %s when its leader says yes", tag); }
    else if (r == 401) telling(1, "That clan is not there any more"); else lost();
}
static void ask_no_more(void) { if (!*online.asked) return; if (set("null", "asks/%s/%s", online.asked, online.uid) != 200) { lost(); return; } online_lock(); *online.asked = 0; online_free(); web_keep(); }
static void refuse(const char *id, int say_it)
{
    int i = find(online.joins, online.join_n, id);
    char name[100];
    copy(name, sizeof name, i >= 0 ? online.joins[i].name : "the player");
    if (set("null", "asks/%s/%s", online.clan, id) != 200) { lost(); return; }
    drop(online.joins, &online.join_n, id);
    told_not('c', id);
    if (say_it) telling(0, "You said no to %s", name);
}
static void let_in(const char *id)
{
    int i = find(online.joins, online.join_n, id);
    if (i < 0) return;
    Mate p = online.joins[i];
    Text t = { 0 };
    at(&t, "members/%s/%s", online.clan, id); putf(&t, "{\"name\":"); quoted(&t, p.name); putf(&t, ",\"level\":%d}", in(p.level, 1000000));
    at(&t, "clanof/%s", id); quoted(&t, online.clan);
    NOTHING(&t, "asks/%s/%s", online.clan, id);
    int r = patch(&t);
    if (r == 401) { telling(1, "%s is in another clan already", p.name); refuse(id, 0); return; }
    if (r != 200) { lost(); return; }
    drop(online.joins, &online.join_n, id);
    told_not('c', id);
    online_lock(); if (online.mate_n < MOST_MATES) online.mates[online.mate_n++] = p; online.all_n++; online_free();
    telling(0, "%s is in your clan now", p.name);
}
static const char *mate_name(const char *id) { int i = find(online.mates, online.mate_n, id); return i >= 0 ? online.mates[i].name : "The player"; }
static void kick(const char *id)
{
    Text t = { 0 };
    char name[100];
    copy(name, sizeof name, mate_name(id));
    NOTHING(&t, "members/%s/%s", online.clan, id);
    NOTHING(&t, "clanof/%s", id);
    if (patch(&t) != 200) { lost(); return; }
    drop(online.mates, &online.mate_n, id);
    online_lock(); online.all_n--; online_free();
    telling(0, "%s is out of your clan", name);
}
static void lead(const char *id)
{
    Text t = { 0 };
    quoted(&t, id);
    int r = set(t.s, "clans/%s/owner", online.clan);
    free(t.s);
    if (r != 200) { lost(); return; }
    online_lock(); copy(online.owner, sizeof online.owner, id); online.join_n = 0; online_free();
    telling(0, "%s leads the clan now", mate_name(id));
}
/// The leader hands the clan to the best of the others. Nobody left: the clan ends, and its name is free again.
static int leave(void)
{
    if (!*online.clan) return 1;
    Doc d = { 0 };
    Mate m, next = { 0 };
    if (get(&d, "members/%s", online.clan) != 200) { doc_free(&d); lost(); return 0; }
    EACH(&d, 0, k) { mate_of(&d, k, &m); if (strcmp(m.uid, online.uid) && (!*next.uid || m.kills > next.kills)) next = m; }
    doc_free(&d);
    Text t = { 0 };
    NOTHING(&t, "clanof/%s", online.uid);
    if (i_lead() && !*next.uid) { NOTHING(&t, "clans/%s", online.clan); NOTHING(&t, "members/%s", online.clan); NOTHING(&t, "asks/%s", online.clan); }
    else { NOTHING(&t, "members/%s/%s", online.clan, online.uid); if (i_lead()) { at(&t, "clans/%s/owner", online.clan); quoted(&t, next.uid); } }
    if (patch(&t) != 200) { lost(); return 0; }
    clan_is("");
    return 1;
}

// ---- everything of me away again ----

static int delete_all(void)
{
    Doc d = { 0 };
    Text t = { 0 };
    if (!leave() || get(&d, "friends/%s", online.uid) != 200) { doc_free(&d); return 0; }
    NOTHING(&t, "users/%s", online.uid);
    NOTHING(&t, "where/%s", online.uid);
    if (*online.code) NOTHING(&t, "codes/%s", online.code);
    if (*online.asked) NOTHING(&t, "asks/%s/%s", online.asked, online.uid);
    EACH(&d, 0, k) { NOTHING(&t, "friends/%s/%s", online.uid, d.n[k].key); NOTHING(&t, "friends/%s/%s", d.n[k].key, online.uid); }
    for (int i = 0; i < online.want_n; i++) NOTHING(&t, "requests/%s/%s", online.uid, online.wants[i].uid);
    char sent[sizeof online_sent];
    copy(sent, sizeof sent, online_sent);
    for (char *s = sent, *e; *s; s = e + 1) { if (!(e = strchr(s, ','))) break; *e = 0; if (*s) NOTHING(&t, "requests/%s/%s", s, online.uid); }
    if (get(&d, "blocks/%s", online.uid) == 200) EACH(&d, 0, k) NOTHING(&t, "blocks/%s/%s", online.uid, d.n[k].key);
    doc_free(&d);
    return patch(&t) == 200;
}

void online_run(int what, const char *arg, const Self *self)
{
    me = *self;
    switch (what) {
    case ON_BEAT: case ON_FULL: { int good = beat(what == ON_FULL); online_lock(); online.trouble = !good; if (good) online.known = 1; online_free(); web_keep(); break; }
    case ON_ADD: add_friend(arg); break;
    case ON_ACCEPT: accept_(arg); break;
    case ON_DECLINE: case ON_BLOCK: decline(arg, what == ON_BLOCK); break;
    case ON_UNFRIEND: unfriend(arg); break;
    case ON_MAKE: make_clan(arg); break;
    case ON_ASK_IN: ask_in(arg); break;
    case ON_ASK_NO_MORE: ask_no_more(); break;
    case ON_LET_IN: let_in(arg); break;
    case ON_REFUSE: refuse(arg, 1); break;
    case ON_KICK: kick(arg); break;
    case ON_LEAD: lead(arg); break;
    case ON_LEAVE: leave(); break;
    case ON_CLANS: load_clans(); break;
    case ON_DELETE: online_gone = delete_all(); if (!online_gone) lost(); break;
    case ON_HIDE: if (*online.uid) set("null", "where/%s", online.uid); break;
    }
}
