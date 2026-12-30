// Keeps the mod up to date by itself. When the game starts it reads one small file from this mod's own GitHub page: the newest version, its file, and what that file must look like
// (SHA-256). While you play it looks again every quarter of an hour. If there is a newer one, it is loaded in the background, in small pieces right to the disk, so that it needs no memory,
// and it goes on where it stopped when you leave the game before it is there. Then it is put in the place of the old one in DCIM/AoQMods/mods. The game goes on with the one it has, and the next time
// it starts it takes the new one. Nothing is sent, and a file that does not look exactly as it must is thrown away. It can be switched off in the menu.
// The same as Updater.cs of the PC version.
#include "update.h"
#include "il2.h"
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
#define PLACE "/sdcard/DCIM/AoQMods/mods/libdoggoleveling.so"
#define FRESH "https://api.github.com/repos/dancom1989999-boop/doggoleveling-quest/contents/"      // the page above shows an old list for up to five minutes, this one does not
#define PIECE (1 << 20)
enum { WAITING, ASKING, LOADING, WRITING, CHECKING, OVER };
static int state;
static double from;
static uint32_t request, bytes;
static unsigned have;                                        // so much of the new version is on the disk already
static int old_list, tries;
static char status[120], ver[16], sha[65], done_[16];         // done_: this one is ready for the next start
static unsigned size;
static volatile int written;                                 // 1 well, -1 not
static void *k_web, *m_get, *m_send, *m_done, *m_bad, *m_bad2, *m_hand, *m_data, *m_free, *m_header;

int  update_on(void) { return pr_get("off_update") != 1; }
void update_switch(void) { pr_put("off_update", update_on()); if (update_on() && state == OVER && !*done_) { state = WAITING; from = now_s(); *status = 0; } }
const char *update_status(void) { static char s[40]; if (*status) return status; snprintf(s, sizeof s, "%s", update_on() ? "You have " MOD_VERSION : "It never looks for new versions"); return s; }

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
    if (!have) { FILE *n = fopen(PLACE ".part.txt", "wb"); well = n && fwrite(sha, 1, 64, n) == 64; if (n) fclose(n); }
    FILE *f = well ? fopen(PLACE ".part", have ? "ab" : "wb") : 0;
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
    FILE *f = b ? fopen(PLACE ".part", "rb") : 0;
    if (f) { sha_begin(&h); for (size_t n; (n = fread(b, 1, 1 << 16, f)) > 0; ) sha_more(&h, b, (unsigned)n); sha_end(&h, s); fclose(f); }
    free(b);
    int well = !strcmp(s, sha);
    if (well) { f = fopen(PLACE ".part", "rb"); if (f) { fsync(fileno(f)); fclose(f); } well = !rename(PLACE ".part", PLACE); }
    if (!well) remove(PLACE ".part");
    remove(PLACE ".part.txt");
    written = well ? 1 : -1;
    return 0;
}
static unsigned found_part(void)                             // what an earlier start has loaded of this very version
{
    char was[65] = "";
    FILE *n = fopen(PLACE ".part.txt", "rb");
    if (!n) return 0;
    size_t k = fread(was, 1, 64, n);
    fclose(n);
    FILE *f = k == 64 && !strcmp(was, sha) ? fopen(PLACE ".part", "rb") : 0;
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
static int next_piece(void)
{
    char s[60];
    unsigned to = have + PIECE < size ? have + PIECE : size;
    snprintf(s, sizeof s, "bytes=%u-%u", have, to - 1);
    count_ = to - have;
    return ask(HOME, "libdoggoleveling.so", "Range", s);
}
static int yes(void *m) { void *r = il2_held(request), *b = r && m ? il2_call(m, r, 0) : 0; return b && UNBOX(b, unsigned char); }
static void *answer(void) { void *r = il2_held(request), *h = r ? il2_call(m_hand, r, 0) : 0; return h ? il2_call(m_data, h, 0) : 0; }
static void end(const char *why) { void *r = il2_held(request); if (r && m_free) il2_call(m_free, r, 0); il2_drop(request); request = 0; if (why) snprintf(status, sizeof status, "%s", why); }

static void over(const char *why)                            // for now: in a while it looks again
{
    state = OVER;
    from = now_s();
    end(why);
    say("update: %s", status);
}

void update_tick(void)
{
    if (!from) from = now_s();
    if (state == OVER) {
        if (*done_ || !m_get || !update_on() || now_s() - from < 900) return;
        state = WAITING;
        from = now_s() - 12;
    }
    if (state == WAITING) {
        if (now_s() - from < 12 || !update_on()) return;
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
        if (written < 0) { over("The new version could not be written on the headset"); return; }
        have += count_;
        snprintf(status, sizeof status, "Version %s is being loaded.. %d%%", ver, (int)((uint64_t)have * 100 / size));
        if (have < size) { if (next_piece()) { state = LOADING; from = now_s(); } else over("The new version could not be loaded"); return; }
        beside(check_it);
        state = CHECKING;
        return;
    }
    if (state == CHECKING) {
        if (!written) return;
        if (written < 0) { over("The new version did not arrive as it should. It tries again"); return; }
        snprintf(done_, sizeof done_, "%s", ver);
        snprintf(status, sizeof status, "Version %s is ready. Start the game again", ver);
        note("DoggoLeveling %s is ready. You get it the next time you start the game", ver);
        state = OVER;
        say("update: %s", status);
        return;
    }
    int bad = !yes(m_done) ? now_s() - from > 40 ? 1 : -1 : yes(m_bad) || yes(m_bad2);
    if (bad < 0) return;
    void *d = bad ? 0 : answer();
    int n = il2_count(d);
    if (state == ASKING) {                                   // the version, the name of the file, its SHA-256, its size
        char t[300], file[60] = "";
        if (n > 299) n = 299;
        if (n > 0) memcpy(t, il2_items(d), n);
        t[n > 0 ? n : 0] = 0;
        int k = bad ? 0 : sscanf(t, "%15s %59s %64s %u", ver, file, sha, &size);
        end(0);
        if (k != 4 || strlen(sha) != 64 || strcmp(file, "libdoggoleveling.so") || size < 1000) {
            if (!old_list++ && ask(HOME, "update.txt", 0, 0)) { from = now_s(); return; }      // then from the page itself
            over(bad ? "GitHub could not be reached" : "The list of versions could not be read");
            return;
        }
        if (!update_newer(ver, MOD_VERSION)) { over("You have the newest version, " MOD_VERSION); return; }
        have = found_part();
        tries = 0;
        snprintf(status, sizeof status, "Version %s is being loaded..", ver);
        note("DoggoLeveling %s is out. It is being loaded in the background", ver);
        say("update: %s is out, %u of %u bytes are here already", ver, have, size);
        if (have == size) { beside(check_it); state = CHECKING; return; }
        if (next_piece()) { state = LOADING; from = now_s(); } else over("The new version could not be loaded");
        return;
    }
    if (bad || n <= 0 || (unsigned)n != count_) {            // this piece once more, a few times
        end(0);
        if (++tries < 6 && next_piece()) { from = now_s(); return; }
        over("The new version could not be loaded. It goes on later");
        return;
    }
    bytes = il2_hold(d);
    data_ = (const unsigned char *)il2_items(d);
    state = WRITING;
    beside(write_piece);
}
