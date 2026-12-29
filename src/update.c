// Keeps the mod up to date by itself. When the game starts it reads one small file from this mod's own GitHub page: the newest version, its file, and what that file must look like
// (SHA-256). If there is a newer one, it is loaded in the background and put in the place of the old one in DCIM/AoQMods/mods. The game goes on with the one it has, and the next time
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
enum { WAITING, ASKING, LOADING, WRITING, OVER };
static int state;
static double from;
static uint32_t request, bytes;
static char status[120], ver[16], sha[65];
static unsigned size;
static volatile int written;                                 // 1 well, -1 not
static void *k_web, *m_get, *m_send, *m_done, *m_bad, *m_bad2, *m_hand, *m_data, *m_free;

int  update_on(void) { return pr_get("off_update") != 1; }
void update_switch(void) { pr_put("off_update", update_on()); if (update_on() && state == OVER && !written) { state = WAITING; from = now_s(); *status = 0; } }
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
void update_sha(const unsigned char *d, unsigned n, char *hex)
{
    uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    unsigned i = 0;
    for (; i + 64 <= n; i += 64) block(h, d + i);
    unsigned char last[128] = { 0 };
    unsigned left = n - i, all = left < 56 ? 64 : 128;
    memcpy(last, d + i, left);
    last[left] = 0x80;
    uint64_t bits = (uint64_t)n * 8;
    for (int k = 0; k < 8; k++) last[all - 1 - k] = (unsigned char)(bits >> k * 8);
    for (unsigned k = 0; k < all; k += 64) block(h, last + k);
    for (int k = 0; k < 8; k++) snprintf(hex + k * 8, 9, "%08x", h[k]);
}

static const unsigned char *data_;
static unsigned count_;
static void *write_it(void *none)                            // beside the game
{
    (void)none;
    char s[65];
    update_sha(data_, count_, s);
    int well = !strcmp(s, sha);
    FILE *f = well ? fopen(PLACE ".part", "wb") : 0;
    if (f) { well = fwrite(data_, 1, count_, f) == count_; well = !fflush(f) && well; fsync(fileno(f)); well = !fclose(f) && well; } else well = 0;
    if (well) well = !rename(PLACE ".part", PLACE);
    if (!well) remove(PLACE ".part");
    written = well ? 1 : -1;
    return 0;
}

static int ask(const char *file)
{
    char url[200];
    snprintf(url, sizeof url, HOME "%s", file);
    void *a[] = { il2_str(url) }, *r = il2_call(m_get, 0, a);
    if (!r) return 0;
    request = il2_hold(r);
    il2_call(m_send, r, 0);
    return 1;
}
static int yes(void *m) { void *r = il2_held(request), *b = r && m ? il2_call(m, r, 0) : 0; return b && UNBOX(b, unsigned char); }
static void *answer(void) { void *r = il2_held(request), *h = r ? il2_call(m_hand, r, 0) : 0; return h ? il2_call(m_data, h, 0) : 0; }
static void end(const char *why) { void *r = il2_held(request); if (r && m_free) il2_call(m_free, r, 0); il2_drop(request); request = 0; if (why) snprintf(status, sizeof status, "%s", why); }

void update_tick(void)
{
    if (state == OVER) return;
    if (!from) from = now_s();
    if (state == WAITING) {
        if (now_s() - from < 12 || !update_on()) return;
        state = OVER;
        k_web = il2_class("UnityEngine.Networking", "UnityWebRequest");
        void *b = il2_class("UnityEngine.Networking", "DownloadHandlerBuffer");
        if (!k_web || !b || access(PLACE, W_OK)) { snprintf(status, sizeof status, "It cannot update itself here"); return; }
        m_get = il2_method(k_web, "Get", 1, "String"); m_send = il2_method(k_web, "SendWebRequest", 0, 0); m_done = il2_method(k_web, "get_isDone", 0, 0); m_bad = il2_method(k_web, "get_isNetworkError", 0, 0);
        m_bad2 = il2_method(k_web, "get_isHttpError", 0, 0); m_hand = il2_method(k_web, "get_downloadHandler", 0, 0); m_free = il2_method(k_web, "Dispose", 0, 0); m_data = il2_method(b, "GetData", 0, 0);
        if (!m_get || !m_send || !m_done || !m_bad || !m_bad2 || !m_hand || !m_data) { snprintf(status, sizeof status, "It cannot update itself here"); return; }
        if (ask("update.txt")) { state = ASKING; from = now_s(); }
        return;
    }
    if (state == WRITING) {
        if (!written) return;
        il2_drop(bytes); bytes = 0;
        end(0);
        state = OVER;
        if (written > 0) { snprintf(status, sizeof status, "Version %s is ready. Start the game again", ver); note("DoggoLeveling %s is ready. You get it the next time you start the game", ver); }
        else snprintf(status, sizeof status, "Version %s could not be used", ver);
        say("update: %s", status);
        return;
    }
    if (!yes(m_done)) { if (state == ASKING && now_s() - from > 40) { state = OVER; end("GitHub could not be reached"); } return; }
    if (yes(m_bad) || yes(m_bad2)) { state = OVER; end(state == ASKING ? "GitHub could not be reached" : "The new version could not be loaded"); return; }
    void *d = answer();
    int n = il2_count(d);
    if (state == ASKING) {                                   // the version, the name of the file, its SHA-256, its size
        char t[300], file[60] = "";
        if (n > 299) n = 299;
        if (n > 0) memcpy(t, il2_items(d), n);
        t[n > 0 ? n : 0] = 0;
        state = OVER;
        int k = sscanf(t, "%15s %59s %64s %u", ver, file, sha, &size);
        end(0);
        if (k != 4 || strlen(sha) != 64 || strcmp(file, "libdoggoleveling.so")) { snprintf(status, sizeof status, "The list of versions could not be read"); return; }
        if (!update_newer(ver, MOD_VERSION)) { snprintf(status, sizeof status, "You have the newest version, " MOD_VERSION); return; }
        snprintf(status, sizeof status, "Version %s is being loaded..", ver);
        note("DoggoLeveling %s is out. It is being loaded in the background", ver);
        if (ask(file)) state = LOADING;
        return;
    }
    if (n <= 0 || (unsigned)n != size) { state = OVER; end("The new version did not arrive whole. The next start tries again"); return; }
    bytes = il2_hold(d);
    data_ = (const unsigned char *)il2_items(d);
    count_ = (unsigned)n;
    state = WRITING;
    pthread_t p;
    if (pthread_create(&p, 0, write_it, 0)) write_it(0); else pthread_detach(p);
}
