// Loading ahead, part of forest.c: another core unpacks the pictures and shapes of a map before they are asked for, so the game does not have to stop for that.
// And while you play it goes through the bosses, their pictures and the sounds once, so that the headset has read them from its disk before they appear.
typedef struct { const unsigned char *from; int size, raw, state, order, tag; unsigned char *out; } Ahead;      // state: 0 free, 1 asked for, 2 being unpacked, 3 ready
#define AHEAD 200
#define AHEAD_MOST (10 << 20)                                // so much may lie there ready: not more, the headset has little memory
static Ahead ahead[AHEAD];
static struct { const unsigned char *at; size_t n; } ahead_read[40];
static int ahead_tag, ahead_order, ahead_reads, ahead_done;
static size_t ahead_ready;
static pthread_mutex_t ahead_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ahead_wake = PTHREAD_COND_INITIALIZER;
static volatile unsigned ahead_sum;                          // so that the reading is not left out

static void *ahead_worker(void *none)
{
    size_t step = 0;
    (void)none;
    pthread_mutex_lock(&ahead_lock);
    for (;;) {
        Ahead *a = 0;
        if (ahead_ready < AHEAD_MOST) for (int i = 0; i < AHEAD; i++) if (ahead[i].state == 1 && (!a || ahead[i].order < a->order)) a = &ahead[i];
        if (a) {
            a->state = 2;
            Ahead w = *a;
            pthread_mutex_unlock(&ahead_lock);
            w.out = malloc(w.raw);
            if (w.out && !unpack(w.from, w.size, w.out, w.raw)) { free(w.out); w.out = 0; }
            pthread_mutex_lock(&ahead_lock);
            a->out = w.out;
            a->state = 3;
            ahead_ready += w.raw;
            pthread_cond_broadcast(&ahead_wake);
            continue;
        }
        if (ahead_done < ahead_reads) {                      // nothing to unpack: a bit more of the big files, with a pause, so the disk stays free for the game
            const unsigned char *p = ahead_read[ahead_done].at;
            size_t n = ahead_read[ahead_done].n, end = step + (1 << 18);
            pthread_mutex_unlock(&ahead_lock);
            unsigned s = 0;
            for (; step < end && step < n; step += 4096) s += p[step];
            ahead_sum += s;
            struct timespec t = { 0, 30000000 };
            nanosleep(&t, 0);
            pthread_mutex_lock(&ahead_lock);
            if (step >= n) { ahead_done++; step = 0; }
            continue;
        }
        pthread_cond_wait(&ahead_wake, &ahead_lock);
    }
    return 0;
}
static int ahead_runs(void)
{
    static int runs;
    if (!runs) { pthread_t p; runs = pthread_create(&p, 0, ahead_worker, 0) ? -1 : 1; if (runs > 0) pthread_detach(p); }
    return runs > 0;
}
/// This will be needed soon.
static void ahead_ask(const unsigned char *from, int size, int raw)
{
    int free_ = -1;
    if (!ahead_runs()) return;
    pthread_mutex_lock(&ahead_lock);
    for (int i = 0; i < AHEAD; i++) if (!ahead[i].state) { if (free_ < 0) free_ = i; } else if (ahead[i].from == from) { ahead[i].tag = ahead_tag; free_ = -2; break; }
    if (free_ >= 0) { ahead[free_] = (Ahead){ from, size, raw, 1, ahead_order++, ahead_tag, 0 }; pthread_cond_broadcast(&ahead_wake); }
    pthread_mutex_unlock(&ahead_lock);
}
/// Now it is needed: from what is ready, or unpacked here and now. The caller frees it. 0 = it is broken.
static unsigned char *unpacked(const unsigned char *from, int size, int raw)
{
    unsigned char *d = 0;
    int found = 0;
    pthread_mutex_lock(&ahead_lock);
    for (int i = 0; i < AHEAD; i++) if (ahead[i].state && ahead[i].from == from) {
        while (ahead[i].state == 2) pthread_cond_wait(&ahead_wake, &ahead_lock);
        if (ahead[i].state == 3) { d = ahead[i].out; found = 1; ahead_ready -= ahead[i].raw; }
        ahead[i].state = 0;
        ahead[i].out = 0;
        pthread_cond_broadcast(&ahead_wake);
        break;
    }
    pthread_mutex_unlock(&ahead_lock);
    if (found) return d;
    d = malloc(raw);
    if (d && !unpack(from, size, d, raw)) { free(d); d = 0; }
    return d;
}
/// Another map: what it does not need goes. First ahead_tag gets one more, then everything that is needed is asked for, then this.
static void ahead_sweep(void)
{
    pthread_mutex_lock(&ahead_lock);
    for (int i = 0; i < AHEAD; i++) {
        if (ahead[i].tag == ahead_tag || (ahead[i].state != 1 && ahead[i].state != 3)) continue;
        if (ahead[i].state == 3) { free(ahead[i].out); ahead_ready -= ahead[i].raw; }
        ahead[i].state = 0;
        ahead[i].out = 0;
    }
    pthread_cond_broadcast(&ahead_wake);
    pthread_mutex_unlock(&ahead_lock);
}
void ahead_file(const void *at, size_t n)
{
    pthread_mutex_lock(&ahead_lock);
    if (ahead_reads < 40) { ahead_read[ahead_reads].at = at; ahead_read[ahead_reads++].n = n; pthread_cond_broadcast(&ahead_wake); }
    pthread_mutex_unlock(&ahead_lock);
}
