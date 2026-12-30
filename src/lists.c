// FindObjectsOfType goes through every single thing of the level: up to a millisecond or two on a Quest, and a dozen places in here want the titans, the hands or the name tags.
// So the lists are shared, and never more than one of them is made in a frame.
#include "lists.h"
#include "il2.h"
#include "progress.h"
#include <string.h>

#define LISTS 24
static struct { void *type; uint32_t list; double at, used; float old; int asked, due; } lists[LISTS];
static void *m_find;

static void look(int i)
{
    if (!m_find) m_find = il2_method(il2_class("UnityEngine", "Object"), "FindObjectsOfType", 1, "Type");
    void *a[] = { lists[i].type }, *l = il2_call(m_find, 0, a);
    il2_drop(lists[i].list);
    lists[i].list = l ? il2_hold(l) : 0;
    lists[i].at = now_s();
    lists[i].asked = lists[i].due = 0;
}

void *all_of(void *type, float old)
{
    if (!type) return 0;
    double now = now_s();
    int i = 0;
    while (i < LISTS && lists[i].type && lists[i].type != type) i++;
    if (i == LISTS) i = 0;                                   // there are not so many kinds
    if (lists[i].type != type) { lists[i].type = type; look(i); }
    else if (now - lists[i].used > 3 && (lists[i].due || now - lists[i].at > old)) look(i);      // nobody wanted it for a while, so nobody kept it up to date
    lists[i].old = lists[i].asked && lists[i].old < old ? lists[i].old : old;
    lists[i].asked = 1;
    lists[i].used = now;
    return il2_held(lists[i].list);
}

void lists_made(void *name)
{
    if (!il2_is(name, "String")) return;
    char s[48];
    int n = UNBOX(name, int32_t);
    const uint16_t *c = (const uint16_t *)((char *)name + 2 * sizeof(void *) + 4);
    if (n >= (int)sizeof s) n = sizeof s - 1;
    for (int i = 0; i < n; i++) s[i] = (char)c[i];
    s[n > 0 ? n : 0] = 0;
    if (!strstr(s, "Titan") && !strstr(s, "Player") && !strstr(s, "Multi")) return;      // hooks and flares are made all the time, and are in no list
    for (int i = 0; i < LISTS && lists[i].type; i++) lists[i].due = 1;
}

void lists_tick(void)
{
    double now = now_s(), most = 0;
    int k = -1;
    for (int i = 0; i < LISTS && lists[i].type; i++) {
        if (now - lists[i].used > 3) continue;
        double late = now - lists[i].at - lists[i].old * (il2_count(il2_held(lists[i].list)) ? 1 : 3);      // an empty list may get older: most kinds are not in this level at all
        if (lists[i].due) late += 1000; else if (!lists[i].asked) continue;
        if (late > most) { most = late; k = i; }
    }
    if (k >= 0) look(k);
}
