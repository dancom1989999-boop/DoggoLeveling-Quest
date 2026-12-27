#include "config.h"
#include "progress.h"
#include "il2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "modapi.h"

#define SO "libdoggoleveling.so"
#ifndef CONFIG_FILE
#define CONFIG_FILE AOQMM_CFG_DIR "doggoleveling.json"
#endif
static const char defaults[] =
    "{\n  \"entries\": [\n"
    "    { \"key\": \"OpenMenu\", \"type\": \"bool\", \"value\": false, \"description\": \"Switch this ON: the DoggoLeveling menu opens in front of you. It switches itself off again.\" },\n"
    "    { \"key\": \"MenuButton\", \"type\": \"int\", \"value\": 0, \"description\": \"Opens the menu while you play: 0 = hold X or press both sticks, 1 = hold X, 2 = hold Y, 3 = press both sticks\" },\n"
    "    { \"key\": \"Loudness\", \"type\": \"float\", \"value\": 0.8, \"description\": \"How loud the sounds of this mod are, from 0 to 1.\" },\n"
    "    { \"key\": \"Messages\", \"type\": \"bool\", \"value\": true, \"description\": \"Pop-up messages while you play: levels, challenges, awards.\" }\n"
    "  ]\n}\n";

int config_open;
static int buttons, first = 1, had_messages = -1;
static float loud = .8f;
static double next;
static long long seen;

int config_buttons(void) { return buttons; }
float config_loud(void) { return loud; }

/// Where the value of a setting starts, in the text of the file.
static char *value_of(char *s, const char *key)
{
    char want[40];
    snprintf(want, sizeof want, "\"%s\"", key);
    for (char *p = strstr(s, want); p; p = strstr(p + 1, want)) {
        char *end = strchr(p, '}'), *v = strstr(p, "\"value\"");
        if (!v || (end && v > end)) continue;
        v += 7;
        while (*v == ' ' || *v == '\t' || *v == '\n' || *v == '\r' || *v == ':') v++;
        return v;
    }
    return 0;
}

static char *load(void)
{
    static char s[16000];
    FILE *f = fopen(CONFIG_FILE, "r");
    if (!f) return 0;
    size_t n = fread(s, 1, sizeof s - 1, f);
    fclose(f);
    s[n] = 0;
    return s;
}

static void switch_off(char *s)
{
    char *v = value_of(s, "OpenMenu");
    if (!v || strncmp(v, "true", 4)) return;
    FILE *f = fopen(CONFIG_FILE ".tmp", "w");
    if (!f) return;
    int ok = fwrite(s, 1, v - s, f) == (size_t)(v - s) && fputs("false", f) >= 0 && fputs(v + 4, f) >= 0;
    ok = fclose(f) == 0 && ok;
    if (!ok || rename(CONFIG_FILE ".tmp", CONFIG_FILE)) remove(CONFIG_FILE ".tmp");
}

void config_start(void)
{
    aoqmm_ensure_config(SO, defaults);
    say(load() ? "settings file ready: Mods, Configure Mods, DoggoLeveling" : "the settings file could not be made");
}

/// Twice a second: has the loader's menu changed something?
void config_tick(void)
{
    if (now_s() < next) return;
    next = now_s() + .5;
    struct stat st;
    if (stat(CONFIG_FILE, &st)) { if (first) { first = 0; aoqmm_ensure_config(SO, defaults); } return; }      // storage was not ready at the start
    long long now = (long long)st.st_mtime * 100000 + st.st_size;
    if (now == seen && !first) return;
    char *s = load(), *v;
    if (!s) return;
    seen = now;
    if ((v = value_of(s, "MenuButton"))) { buttons = atoi(v); if (buttons < 0 || buttons > 3) buttons = 0; }
    if ((v = value_of(s, "Loudness"))) { loud = strtof(v, 0); if (!(loud >= 0)) loud = 0; if (loud > 1) loud = 1; }
    if ((v = value_of(s, "Messages"))) {
        int on = !strncmp(v, "true", 4);
        if (had_messages >= 0 && on != had_messages) pr_set_messages(on);                // only when it was changed here
        had_messages = on;
    }
    if ((v = value_of(s, "OpenMenu")) && !strncmp(v, "true", 4)) {
        if (!first) { config_open = 1; say("OpenMenu was switched on in the loader's menu"); }
        switch_off(s);
        seen = -1;
    }
    first = 0;
}
