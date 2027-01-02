// Keeps the mod up to date. When the game starts it reads one small file from this mod's own GitHub page: the newest version of the mod, of Doggo Maps (maps.c) and of Doggo Bosses (bosspak.inc), what these files must look
// like (SHA-256), and a few lines about what is new. While you play it looks again every quarter of an hour. If there is something new, the page Updates of the menu opens: you tick what you want, or
// press Not now. Nothing is loaded before that. Then it comes in the background, in small pieces right to the disk, so that it needs no memory, and it goes on where it stopped when you leave the
// game before it is there. The game goes on with what it has, and the next time it starts it takes the new one. Only Doggo Maps and Doggo Bosses, if they were not there at all, are used at once.
// The list, update.txt: the first line is the mod (version, name of the file, SHA-256, size). Then a line "maps" and such a line for doggomaps.pak, a line "bosses" and such a line for
// doggobosses.pak, a line "news" and what is new. Every part is found by its word, so a version that does not know a part skips it: new parts go before "news".
// Nothing about you is sent, and a file that does not look exactly as it must is thrown away. The looking can be switched off in the menu. The same as Updater.cs of the PC version.
#include "records.h"
#include "update.h"
#include "il2.h"
#include "maps.h"
#include "bosspak.h"
#include "players.h"
#include "progress.h"
#include "vec.h"
#include "world.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define HOME "https://raw.githubusercontent.com/dancom1989999-boop/doggoleveling-quest/main/"
#ifndef PLACE
#define PLACE "/sdcard/DCIM/AoQMods/mods/libdoggoleveling.so"
#endif
#define PARTS 3
static int job;                                               // what is being fetched: 0 the mod, 1 the maps, 2 the bosses
static const char *const job_place[PARTS] = { PLACE, MAPS_PLACE, BOSSPAK_PLACE }, *const job_file[PARTS] = { "libdoggoleveling.so", "doggomaps.pak", "doggobosses.pak" };
static const char *const key[PARTS] = { "", "\nmaps\n", "\nbosses\n" }, *const called[PARTS] = { "Version", "Doggo Maps", "Doggo Bosses" }, *const whole[PARTS] = { "DoggoLeveling", "Doggo Maps", "Doggo Bosses" };
static const char *with(const char *end) { static char s[3][160]; static int k; k = (k + 1) % 3; snprintf(s[k], sizeof s[k], "%s%s", job_place[job], end); return s[k]; }
#define FRESH "https://api.github.com/repos/dancom1989999-boop/doggoleveling-quest/contents/"      // the page above shows an old list for up to five minutes, this one does not
#define PIECE (1 << 20)
enum { WAITING, ASKING, LOADING, WRITING, CHECKING, OVER };
static int state;
static double from;
static uint32_t request, bytes;
static unsigned have;                                        // so much of the new version is on the disk already
static int old_list, tries;
static char said[PARTS][120], ver[16], sha[65], ready[PARTS][16];     // ready: this one is there for the next start
static char list[2400];                                      // what is on the page: the mod, after it the maps, then the bosses
/// Where the line of this part is in the list, 0 = it is not there.
static const char *line_of(int i) { const char *t = i ? strstr(list, key[i]) : list; return t ? t + strlen(key[i]) : 0; }
static int here(int i) { return i == 1 ? maps_in() : i == 2 ? bosspak_in() : 1; }
static const char *mine(int i) { return !i ? MOD_VERSION : !here(i) ? "0.0.0" : i == 1 ? maps_version() : bosspak_version(); }
static int wanted(int i) { return !i || pr_get(i == 1 ? "off_maps" : "off_bosses") != 1; }
#define status said[job]
#define done_ ready[job]
static unsigned size;
static volatile int written;                                 // 1 well, -1 not
static void *k_web, *m_get, *m_send, *m_done, *m_bad, *m_bad2, *m_hand, *m_data, *m_free, *m_header;

int  update_on(void) { return pr_get("off_update") != 1; }
static struct { int on, tick; char ver[16]; unsigned size; } offer[PARTS];      // what is new: the mod, the maps, the bosses
static int asks, shown_it, go_;                              // the window waits for an answer; it has opened by itself; the answer was yes
static char trouble[200];                                     // why the last one could not be loaded, for the window
static int came;                                              // fetched for the first time and used already: 1 the maps, 2 the bosses, 3 both
static char refused[60];                                     // Not now: these are not asked for again before the next start
static void again(void) { if (state == OVER) { state = WAITING; from = now_s(); } }
void update_switch(void) { pr_put("off_update", update_on()); if (update_on()) again(); }
void update_look(void) { *refused = 0; if (state == OVER) { state = WAITING; from = now_s() - 12; snprintf(said[0], sizeof said[0], "Looking.."); } }
const char *update_status(void) { static char s[40]; if (*said[0]) return said[0]; snprintf(s, sizeof s, "%s", update_on() ? "You have " MOD_VERSION : "It never looks for new versions"); return s; }
int  update_maps_on(void) { return pr_get("off_maps") != 1; }
const char *update_maps_status(void)
{
    static char s[60];
    if (*said[1]) return said[1];
    if (maps_in()) { snprintf(s, sizeof s, "You have Doggo Maps %s", maps_version()); return s; }
    return "You can get it in the menu: Settings, Updates";
}
int  update_bosses_on(void) { return wanted(2); }
const char *update_bosses_status(void)
{
    static char s[60];
    if (*said[2]) return said[2];
    if (bosspak_in()) { snprintf(s, sizeof s, "You have Doggo Bosses %s", bosspak_version()); return s; }
    return "You can get it in the menu: Settings, Updates";
}
static const char *all_new(void) { static char s[60]; snprintf(s, sizeof s, "%s %s %s", offer[0].on ? offer[0].ver : "-", offer[1].on ? offer[1].ver : "-", offer[2].on ? offer[2].ver : "-"); return s; }
int  update_asks(void) { return asks; }
int  update_offered(int i) { return asks && offer[i].on; }
int  update_ticked(int i) { return offer[i].tick; }
const char *update_new(int i) { return offer[i].ver; }
int  update_mb(int i) { return (int)(offer[i].size / 1000000. + .5); }
void update_flip(int i)
{
    if (!update_offered(i)) return;
    offer[i].tick = !offer[i].tick;
    if (offer[0].on && (offer[1].tick || offer[2].tick) && !offer[0].tick) {     // the maps and the bosses are made for the mod they came out with
        int which = i ? i : offer[1].tick ? 1 : 2;
        if (i) offer[0].tick = 1; else offer[1].tick = offer[2].tick = 0;
        note("The new %s needs the new DoggoLeveling too", whole[which]);
    }
}
/// The lines about what is new, or "".
const char *update_news(void) { const char *n = asks ? strstr(list, "\nnews\n") : 0; return n ? n + 6 : ""; }
/// The window about it may open now: 1, once for each thing that is new.
int  update_waits(void) { return asks && !shown_it; }
int  update_window(void) { if (!asks || shown_it) return 0; shown_it = 1; return 1; }
void update_not_now(void)
{
    if (!asks) return;
    asks = 0;
    snprintf(refused, sizeof refused, "%s", all_new());
    state = OVER;
    from = now_s();
}
void update_get(void)
{
    if (!asks) return;
    if (!offer[0].tick && !offer[1].tick && !offer[2].tick) { note("Tick something first, or press Not now"); return; }
    if (offer[1].on) pr_put("off_maps", !offer[1].tick);     // without the maps: then it does not ask for them alone again
    if (offer[2].on) pr_put("off_bosses", !offer[2].tick);   // and the same for the bosses
    asks = 0;
    go_ = 1;
    *trouble = 0;
}

const char *update_trouble(void) { return trouble; }
int  update_came(void) { return came; }
void update_seen(void) { *trouble = 0; came = 0; }
int update_percent(int i) { return job == i && (state == LOADING || state == WRITING || state == CHECKING) && size ? (int)((uint64_t)have * 100 / size) : -1; }
int update_is_ready(int i) { return *ready[i] != 0; }

int update_newer(const char *a, const char *b)
{
    int x[3] = { 0, 0, 0 }, y[3] = { 0, 0, 0 };
    if (sscanf(a, "%d.%d.%d", x, x + 1, x + 2) != 3 || sscanf(b, "%d.%d.%d", y, y + 1, y + 2) != 3) return 0;
    for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] > y[i];
    return 0;
}

static uint32_t rot(uint32_t v, int n) { return v >> n | v << (32 - n); }
static void block(uint32_t *h, const unsigned char *p)
{
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t w[64], v[8];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (rot(w[i - 15], 7) ^ rot(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (rot(w[i - 2], 17) ^ rot(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(v, h, 32);
    for (int i = 0; i < 64; i++) {
        uint32_t a = v[7] + (rot(v[4], 6) ^ rot(v[4], 11) ^ rot(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i], b = (rot(v[0], 2) ^ rot(v[0], 13) ^ rot(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
        memmove(v + 1, v, 28);
        v[4] += a; v[0] = a + b;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
}
typedef struct { uint32_t h[8]; uint64_t all; unsigned n; unsigned char b[64]; } Sha;
static void sha_begin(Sha *s) { static const uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 }; memcpy(s->h, h, 32); s->all = 0; s->n = 0; }
static void sha_more(Sha *s, const unsigned char *d, unsigned n)
{
    s->all += n;
    while (n) {
        if (!s->n && n >= 64) { block(s->h, d); d += 64; n -= 64; continue; }
        unsigned k = 64 - s->n < n ? 64 - s->n : n;
        memcpy(s->b + s->n, d, k);
        s->n += k; d += k; n -= k;
        if (s->n == 64) { block(s->h, s->b); s->n = 0; }
    }
}
static void sha_end(Sha *s, char *hex)
{
    uint64_t bits = s->all * 8;
    unsigned char last[72] = { 0x80 };
    unsigned pad = (s->n < 56 ? 56 : 120) - s->n;
    for (int k = 0; k < 8; k++) last[pad + k] = (unsigned char)(bits >> (56 - k * 8));
    sha_more(s, last, pad + 8);
    for (int k = 0; k < 8; k++) snprintf(hex + k * 8, 9, "%08x", s->h[k]);
}
void update_sha(const unsigned char *d, unsigned n, char *hex) { Sha s; sha_begin(&s); sha_more(&s, d, n); sha_end(&s, hex); }

static const unsigned char *data_;
static unsigned count_;
/// Beside the game: one more piece on the disk. With it a small file that says which version it is of.
static void *write_piece(void *none)
{
    (void)none;
    int well = 1;
    if (!have) { FILE *n = fopen(with(".part.txt"), "wb"); well = n && fwrite(sha, 1, 64, n) == 64; if (n) fclose(n); }
    FILE *f = well ? fopen(with(".part"), have ? "ab" : "wb") : 0;
    if (f) { well = fwrite(data_, 1, count_, f) == count_; well = !fclose(f) && well; } else well = 0;
    written = well ? 1 : -1;
    return 0;
}
/// All of it is there: is it what it should be? Then it takes the place of the old one.
static void *check_it(void *none)
{
    (void)none;
    char s[65] = "";
    Sha h;
    unsigned char *b = malloc(1 << 16);
    FILE *f = b ? fopen(with(".part"), "rb") : 0;
    if (f) { sha_begin(&h); for (size_t n; (n = fread(b, 1, 1 << 16, f)) > 0; ) sha_more(&h, b, (unsigned)n); sha_end(&h, s); fclose(f); }
    free(b);
    int well = !strcmp(s, sha);
    if (well) { f = fopen(with(".part"), "rb"); if (f) { fsync(fileno(f)); fclose(f); } well = !rename(with(".part"), job_place[job]); }
    if (!well) remove(with(".part"));
    remove(with(".part.txt"));
    written = well ? 1 : -1;
    return 0;
}
static unsigned found_part(void)                             // what an earlier start has loaded of this very version
{
    char was[65] = "";
    FILE *n = fopen(with(".part.txt"), "rb");
    if (!n) return 0;
    size_t k = fread(was, 1, 64, n);
    fclose(n);
    FILE *f = k == 64 && !strcmp(was, sha) ? fopen(with(".part"), "rb") : 0;
    long all = 0;
    if (f) { if (!fseek(f, 0, SEEK_END)) all = ftell(f); fclose(f); }
    return all > 0 && (unsigned long)all <= size ? (unsigned)all : 0;
}
static void beside(void *(*what)(void *)) { pthread_t p; written = 0; if (pthread_create(&p, 0, what, 0)) what(0); else pthread_detach(p); }

static int ask(const char *home, const char *file, const char *header, const char *value)
{
    char url[220];
    snprintf(url, sizeof url, "%s%s", home, file);
    void *a[] = { il2_str(url) }, *r = il2_call(m_get, 0, a);
    if (!r) return 0;
    request = il2_hold(r);
    if (header) { void *h[] = { il2_str(header), il2_str(value) }; il2_call(m_header, r, h); }
    il2_call(m_send, r, 0);
    return 1;
}
/// What the list has that is newer than what is here. 0: the list can't be read.
static int offers(void)
{
    int parts = 0;
    for (int i = 0; i < PARTS; i++) {
        char file[60] = "";
        const char *t = line_of(i);
        int k = t ? sscanf(t, "%15s %59s %64s %u", ver, file, sha, &size) : 0;
        offer[i].on = offer[i].tick = 0;
        if (k != 4 || strlen(sha) != 64 || strcmp(file, job_file[i]) || size < 1000) { if (!i) return 0; continue; }
        if (!update_newer(ver, *ready[i] ? ready[i] : mine(i))) continue;
        offer[i].on = 1; offer[i].tick = here(i) || wanted(i); offer[i].size = size;
        snprintf(offer[i].ver, sizeof offer[i].ver, "%s", ver);
        job = i;
        parts += offer[i].tick && found_part() > 0;
        job = 0;
    }
    const char *strike = strstr(list, "\nbadtimes\n");
    if (strike) records_strike(strike + 10);
    if (!*ready[0] && !offer[0].on) snprintf(said[0], sizeof said[0], "You have the newest version, " MOD_VERSION);
    for (int i = 1; i < PARTS; i++) if (!offer[0].on && !offer[i].tick) offer[i].on = 0;     // only the maps or the bosses, and you did not want them
    const char *both = all_new();
    if ((!offer[0].on && !offer[1].on && !offer[2].on) || !strcmp(both, refused)) { if (offer[0].on) snprintf(said[0], sizeof said[0], "Version %s is out", offer[0].ver); return 1; }
    if (parts) { go_ = 1; return 1; }      // you said yes in an earlier game: it goes on
    asks = 1; shown_it = 0;
    if (offer[0].on) snprintf(said[0], sizeof said[0], "Version %s is out", offer[0].ver);
    for (int i = 1; i < PARTS; i++) if (offer[i].on) { if (here(i)) snprintf(said[i], sizeof said[i], "%s %s is out", whole[i], offer[i].ver); else snprintf(said[i], sizeof said[i], "You can get it in the menu: Settings, Updates"); }
    say("update: something new, %s", both);
    return 1;
}
static int next_piece(void)
{
    char s[60];
    unsigned to = have + PIECE < size ? have + PIECE : size;
    snprintf(s, sizeof s, "bytes=%u-%u", have, to - 1);
    count_ = to - have;
    return ask(HOME, job_file[job], "Range", s);
}
static int yes(void *m) { void *r = il2_held(request), *b = r && m ? il2_call(m, r, 0) : 0; return b && UNBOX(b, unsigned char); }
static void *answer(void) { void *r = il2_held(request), *h = r ? il2_call(m_hand, r, 0) : 0; return h ? il2_call(m_data, h, 0) : 0; }
static void end(const char *why) { void *r = il2_held(request); if (r && m_free) il2_call(m_free, r, 0); il2_drop(request); request = 0; if (why) { snprintf(status, sizeof status, "%s", why); if (*status >= 'a' && *status <= 'z') *status -= 32; } }

static int look(int which);
static int offers(void);
static void over(const char *why)                            // this part is done, for now: in a while it looks again
{
    if (why && state != ASKING) snprintf(trouble, sizeof trouble, "%s %s: %s.", whole[job], ver, why);
    end(why);
    say("update: %s", job == 2 ? update_bosses_status() : job ? update_maps_status() : update_status());
    for (int next = job + 1; next < PARTS; next++) if (offer[next].tick && look(next)) return;      // now the maps, then the bosses
    job = 0;
    state = OVER;
    from = now_s();
}

/// One of the parts in the list: is there something to fetch? 1: it goes on by itself, 0: this part is not in the list, or there is nothing to do.
static int look(int which)
{
    char file[60] = "";
    const char *t = line_of(which);
    if (!t || !offer[which].tick) return 0;
    int k = sscanf(t, "%15s %59s %64s %u", ver, file, sha, &size);
    if (k != 4 || strlen(sha) != 64 || strcmp(file, job_file[which]) || size < 1000) return 0;
    job = which;
    have = found_part();
    tries = 0;
    snprintf(status, sizeof status, "%s %s is being loaded..", called[which], ver);
    say("update: %s %s, %u of %u bytes are here already", which ? whole[which] : "the mod", ver, have, size);
    if (have == size) { beside(check_it); state = CHECKING; return 1; }
    if (next_piece()) { state = LOADING; from = now_s(); } else { state = LOADING; over("it could not be loaded"); }
    return 1;
}

void update_tick(void)
{
    if (!from) from = now_s();
    if (asks) return;                                        // the window is open, or waits until you have left the server
    if (go_) { go_ = 0; if (look(0) || look(1) || look(2)) return; }
    static int was_in;
    int came_in = in_room && !was_in;                        // into a server: it looks again, if the last time was a while ago
    was_in = in_room;
    if (state == OVER) {
        if (!m_get || !update_on() || now_s() - from < (came_in ? 120 : 900)) return;
        state = WAITING;
        from = now_s() - 12;
    }
    if (state == WAITING) {
        if (now_s() - from < 4 || !update_on()) return;
        state = OVER;
        from = now_s();
        k_web = il2_class("UnityEngine.Networking", "UnityWebRequest");
        void *b = il2_class("UnityEngine.Networking", "DownloadHandlerBuffer");
        if (!k_web || !b || access(PLACE, W_OK)) { snprintf(status, sizeof status, "It cannot update itself here"); return; }
        m_send = il2_method(k_web, "SendWebRequest", 0, 0); m_done = il2_method(k_web, "get_isDone", 0, 0); m_bad = il2_method(k_web, "get_isNetworkError", 0, 0); m_header = il2_method(k_web, "SetRequestHeader", 2, "String,String");
        m_bad2 = il2_method(k_web, "get_isHttpError", 0, 0); m_hand = il2_method(k_web, "get_downloadHandler", 0, 0); m_free = il2_method(k_web, "Dispose", 0, 0); m_data = il2_method(b, "GetData", 0, 0);
        if (!m_send || !m_done || !m_bad || !m_bad2 || !m_hand || !m_data || !m_header || !(m_get = il2_method(k_web, "Get", 1, "String"))) { snprintf(status, sizeof status, "It cannot update itself here"); return; }
        old_list = 0;
        if (ask(FRESH, "update.txt", "Accept", "application/vnd.github.raw")) { state = ASKING; from = now_s(); }
        return;
    }
    if (state == WRITING) {
        if (!written) return;
        il2_drop(bytes); bytes = 0;
        end(0);
        if (written < 0) { over("it could not be written on the headset"); return; }
        have += count_;
        snprintf(status, sizeof status, "%s %s is being loaded.. %d%%", called[job], ver, (int)((uint64_t)have * 100 / size));
        if (have < size) { if (next_piece()) { state = LOADING; from = now_s(); } else over("it could not be loaded"); return; }
        beside(check_it);
        state = CHECKING;
        return;
    }
    if (state == CHECKING) {
        if (!written) return;
        if (written < 0) { over("it did not arrive as it should"); return; }
        snprintf(done_, sizeof done_, "%s", ver);
        snprintf(status, sizeof status, "%s %s is ready. Start the game again", called[job], ver);
        if (!job) note("DoggoLeveling %s is ready. You get it the next time you start the game", ver);
        else if (job == 1 && !maps_in() && !*ready[0] && maps_open()) { *status = 0; came |= 1; note("Doggo Maps is ready"); }      // the first time: they are there at once
        else if (job == 2 && !bosspak_in() && !*ready[0] && bosspak_open()) { bosspak_use(); *status = 0; came |= 2; note("Doggo Bosses is ready"); }
        over(0);
        return;
    }
    int bad = !yes(m_done) ? now_s() - from > 40 ? 1 : -1 : yes(m_bad) || yes(m_bad2);
    if (bad < 0) return;
    void *d = bad ? 0 : answer();
    int n = il2_count(d);
    if (state == ASKING) {                                   // the version, the name of the file, its SHA-256, its size
        if (n > (int)sizeof list - 1) n = sizeof list - 1;
        if (n > 0 && !bad) memcpy(list, il2_items(d), n); else n = 0;
        list[n] = 0;
        for (char *c = list, *to = list; ; c++) { if (*c != '\r') *to++ = *c; if (!*c) break; }
        end(0);
        if (offers()) { state = OVER; from = now_s(); return; }
        if (!old_list++ && ask(HOME, "update.txt", 0, 0)) { from = now_s(); return; }      // then from the page itself
        over(bad ? "GitHub could not be reached" : "The list of versions could not be read");
        return;
    }
    if (bad || n <= 0 || (unsigned)n != count_) {            // this piece once more, a few times
        end(0);
        if (++tries < 6 && next_piece()) { from = now_s(); return; }
        over("GitHub does not answer");
        return;
    }
    bytes = il2_hold(d);
    data_ = (const unsigned char *)il2_items(d);
    state = WRITING;
    beside(write_piece);
}
