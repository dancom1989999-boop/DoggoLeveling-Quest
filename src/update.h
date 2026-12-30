// The mod keeps itself up to date. See update.c
#pragma once
void update_tick(void);
int  update_on(void);
void update_switch(void);
const char *update_status(void);
int  update_maps_on(void);                                   // did you want Doggo Maps
void update_look(void);                                      // look now
// the page Updates
int  update_waits(void);                                     // there is something new, and its window has not opened yet
int  update_window(void);                                    // it opens now: 1 once for each new thing
int  update_asks(void);                                      // it waits for your answer
int  update_offered(int i);                                  // 0 the mod, 1 the maps
int  update_ticked(int i);
void update_flip(int i);
const char *update_new(int i);                               // which version
int  update_mb(int i);
const char *update_news(void);
void update_get(void);
void update_not_now(void);
const char *update_maps_status(void);
int  update_percent(int i);                                  // so much of it is loaded, -1 = it is not being loaded
int  update_is_ready(int i);                                 // it is there for the next start
const char *update_trouble(void);                             // why the last one could not be loaded, or ""
int  update_came(void);                                      // the maps were fetched for the first time, and are used already
void update_seen(void);                                      // the window has said so
int  update_newer(const char *a, const char *b);             // is version a newer than b
void update_sha(const unsigned char *d, unsigned n, char *hex);   // SHA-256, 64 letters and a zero
